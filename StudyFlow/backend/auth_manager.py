import base64
import hashlib
import hmac
import json
import os
import re
import secrets
import threading
import time
from datetime import datetime, timezone
import uuid

import requests

SESSION_DB_FILE = "user_data/sessions.json"

class AuthManager:
    _sessions_cache = None
    _sessions_mtime = 0
    _session_touch_at = {}
    _SESSION_TOUCH_MIN_SEC = 60
    # Short-lived username cache so bursty folder refreshes do not hit sessions once per request.
    _session_user_cache = {}
    _SESSION_USER_CACHE_TTL_SEC = 30
    _session_lookup_locks = {}
    _session_lookup_guard = threading.Lock()

    @staticmethod
    def _get_db():
        from data_manager import DataManager
        return DataManager._init_supabase()

    # --- Local file fallback (legacy / offline fallback) ---
    @staticmethod
    def _load_sessions():
        if os.path.exists(SESSION_DB_FILE):
             mtime = os.path.getmtime(SESSION_DB_FILE)
             if AuthManager._sessions_cache is not None and mtime == AuthManager._sessions_mtime:
                 return AuthManager._sessions_cache
             
             try:
                 with open(SESSION_DB_FILE, "r", encoding="utf-8") as f:
                     AuthManager._sessions_cache = json.load(f)
                     AuthManager._sessions_mtime = mtime
                     return AuthManager._sessions_cache
             except: pass
        return {}

    @staticmethod
    def _save_sessions(sessions):
        if not os.path.exists("user_data"):
            os.makedirs("user_data")
        with open(SESSION_DB_FILE, "w", encoding="utf-8") as f:
            json.dump(sessions, f, indent=4)
        AuthManager._sessions_cache = sessions
        AuthManager._sessions_mtime = os.path.getmtime(SESSION_DB_FILE)

    @staticmethod
    def _delete_local_session(session_id):
        sessions = AuthManager._load_sessions()
        if session_id in sessions:
            del sessions[session_id]
            AuthManager._save_sessions(sessions)

    @staticmethod
    def _migrate_local_session_to_db(session_id, session_data):
        """Best-effort migration of a legacy local session into Supabase."""
        db = AuthManager._get_db()
        if not db:
            return
        try:
            db.table("sessions").upsert({
                "id": session_id,
                "username": session_data["username"],
                "created_at": session_data.get("created_at", datetime.now(timezone.utc).isoformat()),
                "last_active": session_data.get("last_active", datetime.now(timezone.utc).isoformat()),
            }).execute()
        except Exception as exc:
            print(f"AuthManager: migrate local session failed: {exc}")

    @staticmethod
    def _session_signing_key():
        # Prefer a stable dedicated secret so rotating Supabase keys does not
        # invalidate every live browser session.
        dedicated = (os.environ.get("SESSION_HMAC_SECRET") or "").strip()
        if dedicated:
            return dedicated.encode("utf-8")
        key = (os.environ.get("SUPABASE_SERVICE_ROLE_KEY") or os.environ.get("SUPABASE_KEY") or "").strip()
        if key.startswith("sb_secret_"):
            return key.encode("utf-8")
        if key.count(".") == 2:
            try:
                encoded = key.split(".")[1]
                payload = json.loads(base64.urlsafe_b64decode(encoded + "=" * (-len(encoded) % 4)))
                if payload.get("role") == "service_role":
                    return key.encode("utf-8")
            except Exception:
                pass
        return None

    @staticmethod
    def _create_signed_session_id(username):
        """Opaque UUID session ids — PostgREST filters break on dotted v1.* tokens."""
        _ = username  # username is stored in the sessions row, not in the id
        return str(uuid.uuid4())

    @staticmethod
    def _peek_v1_username(session_id):
        """Read username from a legacy v1.* token without verifying the HMAC."""
        if not session_id.startswith("v1."):
            return None
        try:
            _, encoded, _supplied = session_id.split(".", 2)
            payload = json.loads(base64.urlsafe_b64decode(encoded + "=" * (-len(encoded) % 4)))
            username = (payload.get("username") or "").strip()
            return username or None
        except Exception:
            return None

    @staticmethod
    def _decode_signed_session_id(session_id):
        key = AuthManager._session_signing_key()
        if not key or not session_id.startswith("v1."):
            return None
        try:
            _, encoded, supplied = session_id.split(".", 2)
            expected = base64.urlsafe_b64encode(
                hmac.new(key, encoded.encode("ascii"), hashlib.sha256).digest()
            ).decode("ascii").rstrip("=")
            if not hmac.compare_digest(supplied, expected):
                return None
            payload = json.loads(base64.urlsafe_b64decode(encoded + "=" * (-len(encoded) % 4)))
            issued_at = int(payload.get("issued_at") or 0)
            if not payload.get("username") or datetime.now(timezone.utc).timestamp() - issued_at > 60 * 60 * 24 * 30:
                return None
            return payload
        except Exception:
            return None

    @staticmethod
    def _is_expired(last_active):
        """Returns True if the session has been inactive for 30 days.

        Parse failures must NOT count as expired — that previously deleted live
        sessions when Supabase returned an unexpected timestamp format.
        """
        if not last_active:
            return True
        try:
            if isinstance(last_active, str):
                # Supabase sometimes returns "+00" instead of "+00:00"
                cleaned = last_active.strip().replace("Z", "+00:00")
                if cleaned.endswith("+00"):
                    cleaned = cleaned + ":00"
                elif cleaned.endswith("-00"):
                    cleaned = cleaned + ":00"
                # Also normalize "+0000" / "-0000"
                if len(cleaned) >= 5 and cleaned[-5] in "+-" and cleaned[-4:].isdigit():
                    cleaned = cleaned[:-2] + ":" + cleaned[-2:]
                last_active = datetime.fromisoformat(cleaned)
            # Legacy local sessions were written without timezone; treat them as UTC.
            if last_active.tzinfo is None:
                last_active = last_active.replace(tzinfo=timezone.utc)
            return (datetime.now(timezone.utc) - last_active).total_seconds() > 60 * 60 * 24 * 30
        except Exception as exc:
            print(f"AuthManager._is_expired parse failed (keeping session): {exc!r} raw={last_active!r}")
            return False

    @staticmethod
    def _fetch_session_row(db, session_id):
        """Load a sessions row; fall back when PostgREST chokes on dotted v1 ids."""
        if not db or not session_id:
            return None
        try:
            res = db.table("sessions").select("*").eq("id", session_id).execute()
            if res.data:
                return res.data[0]
        except Exception as exc:
            print(f"AuthManager: session eq lookup failed: {exc}")

        # Legacy v1.* ids contain '.' which some PostgREST filters mishandle.
        # Scan by embedded username and match the full id in Python.
        username = AuthManager._peek_v1_username(session_id)
        if not username:
            return None
        try:
            res = (
                db.table("sessions")
                .select("*")
                .eq("username", username)
                .order("created_at", desc=True)
                .limit(100)
                .execute()
            )
            for row in (res.data or []):
                if row.get("id") == session_id:
                    return row
        except Exception as exc:
            print(f"AuthManager: session username scan failed: {exc}")
        return None

    @staticmethod
    def _touch_session_row(db, session_id, username=None):
        if not db or not session_id:
            return
        now_ts = time.time()
        last = AuthManager._session_touch_at.get(session_id, 0)
        if now_ts - last < AuthManager._SESSION_TOUCH_MIN_SEC:
            return
        AuthManager._session_touch_at[session_id] = now_ts
        if len(AuthManager._session_touch_at) > 4000:
            cutoff = now_ts - 3600
            AuthManager._session_touch_at = {
                sid: ts for sid, ts in AuthManager._session_touch_at.items() if ts >= cutoff
            }
        now = datetime.now(timezone.utc).isoformat()
        try:
            db.table("sessions").update({"last_active": now}).eq("id", session_id).execute()
            return
        except Exception as exc:
            print(f"AuthManager: session touch by id failed: {exc}")
        # Fallback for dotted ids: update via username + match is not expressible
        # in one filter; upsert the known primary key instead.
        if username:
            try:
                db.table("sessions").upsert({
                    "id": session_id,
                    "username": username,
                    "last_active": now,
                }).execute()
            except Exception as exc:
                print(f"AuthManager: session touch upsert failed: {exc}")

    @staticmethod
    def create_session(username):
        session_id = AuthManager._create_signed_session_id(username)
        now = datetime.now(timezone.utc).isoformat()

        # 1. Persist in Supabase (primary source of truth)
        db = AuthManager._get_db()
        if not db:
            raise RuntimeError("Supabase-Verbindung fehlt; Session kann nicht sicher gespeichert werden.")
        try:
            db.table("sessions").insert({
                "id": session_id,
                "username": username,
                "created_at": now,
                "last_active": now,
            }).execute()
            persisted = db.table("sessions").select("id").eq("id", session_id).execute()
            if not persisted.data:
                raise RuntimeError("Supabase hat die Session nicht gespeichert.")
        except Exception as exc:
            print(f"AuthManager: create_session DB write failed ({type(exc).__name__}): {exc}")
            raise RuntimeError(f"Session-Datenbankfehler: {exc}") from exc

        # 2. Keep local copy as fallback / migration bridge
        sessions = AuthManager._load_sessions()
        sessions[session_id] = {
            "username": username,
            "created_at": now,
            "last_active": now,
        }
        AuthManager._save_sessions(sessions)

        return session_id

    @staticmethod
    def _session_lock(session_id: str):
        with AuthManager._session_lookup_guard:
            lock = AuthManager._session_lookup_locks.get(session_id)
            if lock is None:
                lock = threading.Lock()
                AuthManager._session_lookup_locks[session_id] = lock
            if len(AuthManager._session_lookup_locks) > 4000:
                AuthManager._session_lookup_locks = {session_id: lock}
            return lock

    @staticmethod
    def _cached_session_user(session_id: str):
        cached = AuthManager._session_user_cache.get(session_id)
        if not cached:
            return None
        username, expires_at = cached
        if time.time() >= expires_at:
            AuthManager._session_user_cache.pop(session_id, None)
            return None
        return username

    @staticmethod
    def _store_session_user(session_id: str, username: str) -> None:
        if not session_id or not username:
            return
        AuthManager._session_user_cache[session_id] = (
            username,
            time.time() + AuthManager._SESSION_USER_CACHE_TTL_SEC,
        )
        if len(AuthManager._session_user_cache) > 4000:
            now = time.time()
            AuthManager._session_user_cache = {
                sid: value
                for sid, value in AuthManager._session_user_cache.items()
                if value[1] > now
            }

    @staticmethod
    def invalidate_session_cache(session_id: str) -> None:
        if session_id:
            AuthManager._session_user_cache.pop(session_id, None)

    @staticmethod
    def validate_session(session_id):
        if not session_id:
            return None

        cached_user = AuthManager._cached_session_user(session_id)
        if cached_user:
            return cached_user

        with AuthManager._session_lock(session_id):
            cached_user = AuthManager._cached_session_user(session_id)
            if cached_user:
                return cached_user
            username = AuthManager._validate_session_uncached(session_id)
            if username:
                AuthManager._store_session_user(session_id, username)
            return username

    @staticmethod
    def _validate_session_uncached(session_id):
        db = AuthManager._get_db()
        row = AuthManager._fetch_session_row(db, session_id) if db else None
        if row is not None:
            if AuthManager._is_expired(row.get("last_active")):
                if not session_id.startswith("v1."):
                    try:
                        if db:
                            db.table("sessions").delete().eq("id", session_id).execute()
                    except Exception as exc:
                        print(f"AuthManager: expired session delete failed: {exc}")
                    AuthManager._delete_local_session(session_id)
                return None
            # Never let a failed touch invalidate an otherwise valid session.
            AuthManager._touch_session_row(db, session_id, username=row.get("username"))
            return row.get("username")

        signed = AuthManager._decode_signed_session_id(session_id)
        if signed:
            username = signed["username"]
            now = datetime.now(timezone.utc).isoformat()
            if db:
                try:
                    db.table("sessions").upsert({
                        "id": session_id,
                        "username": username,
                        "created_at": datetime.fromtimestamp(signed["issued_at"], tz=timezone.utc).isoformat(),
                        "last_active": now,
                    }).execute()
                except Exception as exc:
                    print(f"AuthManager: signed session repair failed: {exc}")
            return username

        # Fallback to local file (legacy sessions, DB unreachable, etc.)
        sessions = AuthManager._load_sessions()
        if session_id not in sessions:
            return None

        session = sessions[session_id]
        if AuthManager._is_expired(session.get("last_active")):
            del sessions[session_id]
            AuthManager._save_sessions(sessions)
            return None

        if db:
            AuthManager._migrate_local_session_to_db(session_id, session)

        session["last_active"] = datetime.now(timezone.utc).isoformat()
        AuthManager._save_sessions(sessions)
        return session["username"]

    @staticmethod
    def logout_session(session_id):
        if not session_id:
            return
        AuthManager.invalidate_session_cache(session_id)

        # Delete from Supabase
        db = AuthManager._get_db()
        if db:
            try:
                if session_id.startswith("v1."):
                    # Invalidate rather than delete so dotted-id filters can still find it.
                    expired = "1970-01-01T00:00:00+00:00"
                    try:
                        db.table("sessions").update({"last_active": expired}).eq("id", session_id).execute()
                    except Exception:
                        pass
                    username = AuthManager._peek_v1_username(session_id)
                    if username:
                        db.table("sessions").upsert({
                            "id": session_id,
                            "username": username,
                            "last_active": expired,
                        }).execute()
                else:
                    db.table("sessions").delete().eq("id", session_id).execute()
            except Exception as exc:
                print(f"AuthManager: logout_session DB delete failed: {exc}")

        # Delete from local file
        AuthManager._delete_local_session(session_id)

    @staticmethod
    def _db_unreachable_message(exc: Exception = None) -> str:
        from urllib.parse import urlparse
        host = ""
        try:
            raw = (os.environ.get("SUPABASE_URL") or "").strip().strip('"').strip("'")
            host = urlparse(raw).hostname or ""
        except Exception:
            host = ""
        base = "Server kann die Datenbank nicht erreichen (DNS)."
        if host:
            base += f" Host: {host}."
        base += " Bitte SUPABASE_URL auf Render prüfen (keine Anführungszeichen, https://xxx.supabase.co)."
        if exc:
            print(f"AuthManager DB unreachable: {exc}")
        return base

    # Columns that older deployments of public.users may not have yet.
    _OPTIONAL_USER_COLUMNS = ("auth_id", "email", "preferred_model", "created_at")

    @staticmethod
    def _service_role_key() -> str:
        return (os.environ.get("SUPABASE_SERVICE_ROLE_KEY") or "").strip().strip('"').strip("'")

    @staticmethod
    def _supabase_base_url() -> str:
        return (os.environ.get("SUPABASE_URL") or "").strip().strip('"').strip("'").rstrip("/")

    @staticmethod
    def _missing_column(error_text: str) -> str:
        """PostgREST reports unknown columns as PGRST204 'Could not find the X column'."""
        m = re.search(r"Could not find the '([A-Za-z0-9_]+)' column", error_text or "")
        return m.group(1) if m else ""

    @staticmethod
    def _insert_user_row(db, row: dict):
        """Insert into public.users, dropping optional columns the schema lacks.

        Returns None on success, otherwise the last exception.
        """
        payload = dict(row)
        for _ in range(len(payload) + 1):
            try:
                db.table("users").insert(payload).execute()
                return None
            except Exception as exc:
                missing = AuthManager._missing_column(str(exc))
                if missing and missing in payload and missing in AuthManager._OPTIONAL_USER_COLUMNS:
                    print(
                        f"AuthManager: public.users has no '{missing}' column — "
                        "inserting without it (run migration 003)"
                    )
                    payload.pop(missing)
                    continue
                print(f"AuthManager: users insert failed: {exc}")
                return exc
        return None

    @staticmethod
    def _delete_auth_user(auth_id: str) -> None:
        """Best-effort cleanup so a failed registration can be retried."""
        key = AuthManager._service_role_key()
        url = AuthManager._supabase_base_url()
        if not key or not url or not auth_id:
            return
        try:
            requests.delete(
                f"{url}/auth/v1/admin/users/{auth_id}",
                headers={"apikey": key, "Authorization": f"Bearer {key}"},
                timeout=15,
            )
        except Exception as exc:
            print(f"AuthManager: auth user cleanup failed (non-fatal): {exc}")

    @staticmethod
    def _auth_email_confirmed(auth_id: str = "", email: str = "") -> bool:
        """True when Supabase Auth marks the address confirmed (or we cannot check)."""
        key = AuthManager._service_role_key()
        url = AuthManager._supabase_base_url()
        if not key or not url:
            return True
        headers = {
            "apikey": key,
            "Authorization": f"Bearer {key}",
        }
        try:
            if auth_id:
                r = requests.get(f"{url}/auth/v1/admin/users/{auth_id}", headers=headers, timeout=15)
                if r.status_code < 300:
                    data = r.json() or {}
                    return bool(data.get("email_confirmed_at") or data.get("confirmed_at"))
            if email:
                r = requests.get(
                    f"{url}/auth/v1/admin/users",
                    headers=headers,
                    params={"page": 1, "per_page": 50, "email": email},
                    timeout=15,
                )
                if r.status_code < 300:
                    users = (r.json() or {}).get("users") or []
                    for u in users:
                        if str(u.get("email") or "").lower() == email.lower():
                            return bool(u.get("email_confirmed_at") or u.get("confirmed_at"))
        except Exception as exc:
            print(f"AuthManager: email confirm check failed (non-fatal allow): {exc}")
            return True
        return False

    @staticmethod
    def resend_confirmation_email(email: str) -> tuple:
        email = (email or "").strip().lower()
        if "@" not in email:
            return False, "Bitte gib eine gültige E-Mail-Adresse ein"
        db = AuthManager._get_db()
        if not db:
            return False, "Dienst vorübergehend nicht erreichbar."
        try:
            # supabase-py: auth.resend
            db.auth.resend({"type": "signup", "email": email})
            return True, "Falls ein Konto mit dieser E-Mail existiert, wurde die Bestätigung erneut gesendet."
        except Exception as exc:
            err = str(exc).lower()
            if "rate" in err:
                return False, "Zu viele E-Mails. Bitte ein paar Minuten warten."
            print(f"AuthManager.resend_confirmation_email: {exc}")
            return False, "Bestätigung konnte nicht erneut gesendet werden. Bitte später versuchen."

    @staticmethod
    def _admin_create_confirmed_auth_user(email: str, password: str) -> str:
        """Create an already-confirmed auth user without sending mail (service role only).

        Used for OAuth sign-ups where Google already verified the address.
        Returns the auth user id, or "" when unavailable.
        """
        key = AuthManager._service_role_key()
        url = AuthManager._supabase_base_url()
        if not key or not url:
            return ""
        try:
            r = requests.post(
                f"{url}/auth/v1/admin/users",
                headers={
                    "apikey": key,
                    "Authorization": f"Bearer {key}",
                    "Content-Type": "application/json",
                },
                json={"email": email, "password": password, "email_confirm": True},
                timeout=20,
            )
            if r.status_code < 300:
                return str((r.json() or {}).get("id") or "")
            print(f"AuthManager: admin create_user HTTP {r.status_code}: {r.text[:200]}")
        except Exception as exc:
            print(f"AuthManager: admin create_user failed (non-fatal): {exc}")
        return ""

    @staticmethod
    def _hash_password(password: str) -> str:
        """Returns pbkdf2_sha256$120000$<salt_hex>$<dk_hex>."""
        salt = secrets.token_hex(16)
        dk = hashlib.pbkdf2_hmac("sha256", password.encode(), salt.encode(), 120000)
        return f"pbkdf2_sha256$120000${salt}${dk.hex()}"

    @staticmethod
    def _verify_password(password: str, stored: str) -> bool:
        """Verify password against stored hash. Supports PBKDF2 and legacy unsalted SHA-256."""
        if not stored:
            return False
        if stored.startswith("pbkdf2_sha256$"):
            parts = stored.split("$")
            if len(parts) != 4:
                return False
            _, iters_str, salt, stored_dk = parts
            try:
                iters = int(iters_str)
            except ValueError:
                return False
            dk = hashlib.pbkdf2_hmac("sha256", password.encode(), salt.encode(), iters)
            return hmac.compare_digest(dk.hex(), stored_dk)
        # Legacy: unsalted SHA-256 (64-char hex)
        if len(stored) == 64:
            candidate = hashlib.sha256(password.encode()).hexdigest()
            return hmac.compare_digest(candidate, stored)
        return False

    @staticmethod
    def _email_from_jwt_unverified(jwt_token: str) -> str:
        try:
            parts = jwt_token.split(".")
            if len(parts) < 2:
                return ""
            payload_b64 = parts[1]
            pad = "=" * (-len(payload_b64) % 4)
            payload = json.loads(base64.urlsafe_b64decode(payload_b64 + pad))
            return (payload.get("email") or "").strip().lower()
        except Exception:
            return ""

    @staticmethod
    def get_user(username):
        db = AuthManager._get_db()
        if not db:
            return None
        try:
            # Prefer an explicit column list so a single unknown/legacy column
            # cannot 500 the whole profile endpoint (select('*')).
            res = (
                db.table('users')
                .select('username, email, tokens, subscription_tier, preferred_model, is_admin, xp, streak_days, last_active_date, daily_xp, auth_id, created_at, password_hash')
                .eq('username', username)
                .execute()
            )
            if len(res.data) > 0:
                return res.data[0]
        except Exception as e:
            missing = AuthManager._missing_column(str(e))
            if missing:
                try:
                    res = db.table('users').select(
                        'username, email, tokens, subscription_tier, preferred_model, is_admin, xp, streak_days, auth_id, created_at, password_hash'
                    ).eq('username', username).execute()
                    if res.data:
                        row = dict(res.data[0])
                        row.setdefault('daily_xp', 0)
                        row.setdefault('last_active_date', None)
                        return row
                except Exception as fallback_exc:
                    print(f"AuthManager.get_user fallback failed: {fallback_exc}")
                    try:
                        res = db.table('users').select('username, tokens, is_admin').eq('username', username).execute()
                        if res.data:
                            row = dict(res.data[0])
                            row.setdefault('email', '')
                            row.setdefault('subscription_tier', 'free')
                            row.setdefault('preferred_model', '')
                            row.setdefault('xp', 0)
                            row.setdefault('streak_days', 0)
                            row.setdefault('daily_xp', 0)
                            return row
                    except Exception as inner_exc:
                        print(f"AuthManager.get_user inner fallback failed: {inner_exc}")
            print(f"AuthManager.get_user failed: {e}")
            return None
        return None

    @staticmethod
    def get_user_by_email(email):
        db = AuthManager._get_db()
        if not db:
            return None
        try:
            res = db.table('users').select('*').eq('email', email).execute()
            if len(res.data) > 0:
                return res.data[0]
        except Exception as e:
            print(f"AuthManager.get_user_by_email failed: {e}")
            raise
        return None

    @staticmethod
    def login(email_or_username, password):
        try:
            try:
                AuthManager.ensure_admin()
            except Exception as admin_err:
                # Never block login because admin bootstrap failed.
                print(f"AuthManager.ensure_admin (non-fatal): {admin_err}")

            db = AuthManager._get_db()
            if not db:
                return False, "Datenbank nicht erreichbar. Bitte später erneut versuchen."
            
            if '@' in email_or_username:
                # New Email-based flow via Supabase Auth
                try:
                    auth_res = db.auth.sign_in_with_password({
                        "email": email_or_username,
                        "password": password
                    })
                    if not auth_res.user:
                        return False, "Login fehlgeschlagen"
                    
                    # Found user, return associated username
                    user = AuthManager.get_user_by_email(email_or_username)
                    if user:
                        return True, user["username"]
                    return False, "Datenbank-Eintrag für diese E-Mail fehlt."
                except Exception as e:
                    err_msg = str(e).lower()
                    if "email not confirmed" in err_msg:
                        return False, "Bitte bestätige zuerst deine E-Mail Adresse über den Link in deinem Postfach."
                    if "name or service not known" in err_msg or "errno -2" in err_msg or "nodename nor servname" in err_msg:
                        return False, AuthManager._db_unreachable_message(e)
                    if "timed out" in err_msg or "connection" in err_msg:
                        return False, "Verbindung zur Anmeldung fehlgeschlagen. Bitte später erneut versuchen."
                    return False, "E-Mail oder Passwort falsch."
            else:
                # Old Username-based fallback
                try:
                    user = AuthManager.get_user(email_or_username)
                except Exception as e:
                    err_msg = str(e).lower()
                    if "name or service not known" in err_msg or "errno -2" in err_msg:
                        return False, AuthManager._db_unreachable_message(e)
                    print(f"AuthManager.login get_user crash: {e}")
                    return False, "Datenbankfehler bei der Anmeldung. Bitte später erneut versuchen."

                if not user:
                    return False, "Benutzer nicht gefunden"

                auth_id = str(user.get("auth_id") or "").strip()
                user_email = str(user.get("email") or "").strip()
                if auth_id and not AuthManager._auth_email_confirmed(auth_id=auth_id, email=user_email):
                    return False, "Bitte bestätige zuerst deine E-Mail Adresse über den Link in deinem Postfach."

                stored = user.get("password_hash") or ""
                if not isinstance(stored, str):
                    stored = str(stored)
                if AuthManager._verify_password(password, stored):
                    # Rehash legacy unsalted SHA-256 to PBKDF2 on successful login
                    if stored and not stored.startswith("pbkdf2_sha256$"):
                        try:
                            new_hash = AuthManager._hash_password(password)
                            db = AuthManager._get_db()
                            if db:
                                db.table("users").update({"password_hash": new_hash}).eq(
                                    "username", user["username"]
                                ).execute()
                        except Exception as _rehash_err:
                            print(f"AuthManager: rehash failed (non-fatal): {_rehash_err}")
                    return True, user["username"]
                return False, "Passwort falsch"
        except Exception as e:
            print(f"AuthManager.login crash: {e}")
            err_msg = str(e).lower()
            if "name or service not known" in err_msg or "errno -2" in err_msg:
                return False, AuthManager._db_unreachable_message(e)
            return False, "Ein interner Fehler ist aufgetreten."

    @staticmethod
    def register(username, email, password):
        username = (username or "").strip()
        email = (email or "").strip().lower()
        password = password or ""

        if len(username) < 3:
            return False, "Benutzername muss mindestens 3 Zeichen haben"
        if "@" not in email or "." not in email.split("@")[-1]:
            return False, "Bitte gib eine gültige E-Mail-Adresse ein"
        if len(password) < 6:
            return False, "Passwort muss mindestens 6 Zeichen haben"

        try:
            user = AuthManager.get_user(username)
            if user:
                return False, "Benutzername bereits vergeben"

            db = AuthManager._get_db()
            if not db:
                return False, "Registrierung vorübergehend nicht möglich. Bitte später erneut versuchen."

            existing_email = db.table('users').select('*').eq('email', email).execute()
            if existing_email.data and len(existing_email.data) > 0:
                return False, "Diese E-Mail Adresse ist bereits registriert"

            # 1. Register with Supabase Auth
            try:
                auth_res = db.auth.sign_up({
                    "email": email,
                    "password": password
                })
                if not auth_res or not auth_res.user:
                    return False, "Registrierung fehlgeschlagen. Bitte erneut versuchen."
            except Exception as e:
                err = str(e).lower()
                if "rate limit" in err or "email rate" in err or "over_email_send_rate_limit" in err:
                    return False, "Zu viele E-Mails in kurzer Zeit. Bitte ein paar Minuten warten und erneut versuchen."
                if "already registered" in err or "already been registered" in err or "user already exists" in err:
                    return False, "Diese E-Mail Adresse ist bereits registriert"
                if "password" in err and ("weak" in err or "least" in err or "characters" in err):
                    return False, "Passwort ist zu schwach. Bitte mindestens 6 Zeichen verwenden."
                return False, "Anmeldung beim Auth-Dienst fehlgeschlagen. Bitte später erneut versuchen."

            # 2. Store in our custom users table
            new_user = {
                "username": username,
                "email": email,
                "auth_id": auth_res.user.id,
                "password_hash": AuthManager._hash_password(password),
                "tokens": 500, # Initial tokens
                "preferred_model": "",
                "xp": 0,
                "streak_days": 1,
                "is_admin": False,
                "created_at": datetime.now().isoformat()
            }

            insert_error = AuthManager._insert_user_row(db, new_user)
            if insert_error is not None:
                err = str(insert_error).lower()
                # Roll the auth user back so the address is not permanently blocked.
                AuthManager._delete_auth_user(auth_res.user.id)
                if "duplicate" in err or "unique" in err or "already exists" in err:
                    return False, "Benutzername oder E-Mail ist bereits vergeben"
                return False, "Konto konnte nicht vollständig angelegt werden. Bitte Login versuchen oder Support kontaktieren."

            return True, "Registrierung erfolgreich! Bitte überprüfe dein E-Mail Postfach, um deinen Account zu aktivieren."
        except Exception:
            return False, "Registrierung vorübergehend nicht möglich. Bitte später erneut versuchen."

    @staticmethod
    def register_oauth_user(username, email):
        """Create a user whose e-mail was already verified by an OAuth provider.

        Never goes through Supabase Auth sign_up: that sends a confirmation mail and
        runs into the project's e-mail rate limit, which made Google sign-in fail for
        everybody who did not have an account yet.
        """
        username = (username or "").strip()
        email = (email or "").strip().lower()
        if len(username) < 3 or "@" not in email:
            return False, "Ungültige Google-Kontodaten"

        db = AuthManager._get_db()
        if not db:
            return False, "Registrierung vorübergehend nicht möglich. Bitte später erneut versuchen."

        try:
            if AuthManager.get_user(username):
                return False, "Benutzername bereits vergeben"
            existing_email = db.table("users").select("username").eq("email", email).execute()
            if existing_email.data:
                return False, "Diese E-Mail Adresse ist bereits registriert"
        except Exception as exc:
            print(f"AuthManager.register_oauth_user lookup failed: {exc}")
            return False, "Registrierung vorübergehend nicht möglich. Bitte später erneut versuchen."

        random_pw = secrets.token_urlsafe(32)
        auth_id = AuthManager._admin_create_confirmed_auth_user(email, random_pw)

        new_user = {
            "username": username,
            "email": email,
            "auth_id": auth_id or None,
            "password_hash": AuthManager._hash_password(random_pw),
            "tokens": 500,
            "preferred_model": "",
            "xp": 0,
            "streak_days": 1,
            "is_admin": False,
            "created_at": datetime.now().isoformat(),
        }
        insert_error = AuthManager._insert_user_row(db, new_user)
        if insert_error is not None:
            err = str(insert_error).lower()
            if auth_id:
                AuthManager._delete_auth_user(auth_id)
            if "duplicate" in err or "unique" in err or "already exists" in err:
                return False, "Diese E-Mail Adresse ist bereits registriert"
            return False, "Konto konnte nicht angelegt werden. Bitte später erneut versuchen."

        return True, "Registrierung erfolgreich"

    @staticmethod
    def get_tokens(username):
        user = AuthManager.get_user(username)
        if not user: return 0
        
        # Admins have infinite tokens implicitly
        if user.get("is_admin", False):
            return 999999
            
        return user.get("tokens", 0)

    @staticmethod
    def deduct_tokens(username, amount):
        user = AuthManager.get_user(username)
        if not user: return False
        
        if user.get("is_admin", False):
            return True # Admins don't pay
            
        current_tokens = user.get("tokens", 0)
        if current_tokens < amount:
            return False
            
        db = AuthManager._get_db()
        new_balance = current_tokens - amount
        db.table('users').update({"tokens": new_balance}).eq('username', username).execute()
        return True

    @staticmethod
    def get_preferred_model(username: str) -> str:
        user = AuthManager.get_user(username)
        if not user:
            return ""
        return str(user.get("preferred_model") or "").strip()

    @staticmethod
    def set_preferred_model(username: str, model_name: str) -> bool:
        db = AuthManager._get_db()
        if not db:
            return False
        cleaned = (model_name or "").strip()
        res = db.table("users").update({"preferred_model": cleaned}).eq("username", username).execute()
        return bool(res.data)

    @staticmethod
    def add_xp(username, amount):
        AuthManager.update_activity(username)
        user = AuthManager.get_user(username)
        if not user:
            return 0
        amount = max(0, int(amount or 0))
        if amount <= 0:
            return int(user.get("xp", 0) or 0)
        new_xp = int(user.get("xp", 0) or 0) + amount
        daily = int(user.get("daily_xp", 0) or 0) + amount
        db = AuthManager._get_db()
        payload = {"xp": new_xp}
        try:
            payload["daily_xp"] = daily
            db.table("users").update(payload).eq("username", username).execute()
        except Exception:
            try:
                db.table("users").update({"xp": new_xp}).eq("username", username).execute()
            except Exception as exc:
                print(f"AuthManager.add_xp failed: {exc}")
        return new_xp

    @staticmethod
    def update_activity(username):
        user = AuthManager.get_user(username)
        if not user:
            return
        db = AuthManager._get_db()
        if not db:
            return
        today = datetime.now(timezone.utc).date()
        last_raw = user.get("last_active_date")
        last = None
        if last_raw:
            try:
                last = datetime.fromisoformat(str(last_raw)[:10]).date()
            except Exception:
                last = None
        streak = int(user.get("streak_days", 0) or 0)
        payload = {}
        if last == today:
            return
        if last is None:
            streak = max(1, streak or 1)
        else:
            delta = (today - last).days
            if delta == 1:
                streak = max(1, streak) + 1
            elif delta > 1:
                streak = 1
            payload["daily_xp"] = 0
        payload["last_active_date"] = today.isoformat()
        payload["streak_days"] = streak
        try:
            db.table("users").update(payload).eq("username", username).execute()
        except Exception as exc:
            print(f"AuthManager.update_activity skipped: {exc}")

    @staticmethod
    def get_leaderboard_data(limit=5):
        db = AuthManager._get_db()
        if not db: return []
        res = db.table('users').select('username', 'xp', 'streak_days').eq('is_admin', False).order('xp', desc=True).limit(limit).execute()
        return res.data

    @staticmethod
    def get_all_users():
        db = AuthManager._get_db()
        if not db: return {}
        res = db.table('users').select('*').execute()
        
        # Convert to dictionary format for legacy API expectations
        users_dict = {}
        for r in res.data:
            users_dict[r['username']] = r
        return users_dict

    @staticmethod
    def delete_user(username):
        db = AuthManager._get_db()
        if not db: return False
        res = db.table('users').delete().eq('username', username).execute()
        return True

    @staticmethod
    def change_password(username, old_password, new_password):
        user = AuthManager.get_user(username)
        if not user:
            return False, "Benutzer nicht gefunden."

        stored = user.get("password_hash", "")
        if not AuthManager._verify_password(old_password, stored):
            return False, "Altes Passwort ist falsch."

        db = AuthManager._get_db()
        db.table("users").update({"password_hash": AuthManager._hash_password(new_password)}).eq(
            "username", username
        ).execute()
        return True, "Passwort erfolgreich geändert!"

    @staticmethod
    def _password_reset_redirect_url():
        explicit = os.environ.get("PASSWORD_RESET_REDIRECT_URL", "").strip()
        if explicit:
            return explicit.rstrip("/")
        base = os.environ.get("BLOP_APP_PUBLIC_URL", "").strip().rstrip("/")
        if base:
            return f"{base}/auth/reset-password"
        return "http://localhost:3000/auth/reset-password"

    @staticmethod
    def request_password_reset(email: str) -> None:
        """Triggers Supabase recovery email. Swallows errors (caller returns generic message)."""
        email = (email or "").strip().lower()
        if not email or "@" not in email:
            return
        db = AuthManager._get_db()
        if not db:
            return
        supabase_url = (os.environ.get("SUPABASE_URL") or "").rstrip("/")
        supabase_key = os.environ.get("SUPABASE_KEY") or ""
        if not supabase_url or not supabase_key:
            return
        redirect = AuthManager._password_reset_redirect_url()
        try:
            db.auth.reset_password_for_email(email, {"redirect_to": redirect})
        except Exception as e:
            # Fallback if method name/signature differs — raw GoTrue recover
            try:
                r = requests.post(
                    f"{supabase_url}/auth/v1/recover",
                    params={"redirect_to": redirect},
                    headers={
                        "apikey": supabase_key,
                        "Content-Type": "application/json",
                    },
                    json={"email": email},
                    timeout=30,
                )
                if r.status_code >= 400:
                    print(f"password reset recover HTTP {r.status_code}: {r.text[:200]}")
            except Exception as e2:
                print(f"password reset failed: {e} | fallback: {e2}")

    @staticmethod
    def complete_password_reset(access_token: str, new_password: str) -> tuple[bool, str]:
        """Sets new password via GoTrue using recovery JWT; syncs public.users.password_hash."""
        token = (access_token or "").strip()
        if not token:
            return False, "Ungültiger Link. Bitte fordere eine neue E-Mail an."
        if len(new_password) < 8:
            return False, "Passwort muss mindestens 8 Zeichen haben."
        supabase_url = (os.environ.get("SUPABASE_URL") or "").rstrip("/")
        supabase_key = os.environ.get("SUPABASE_KEY") or ""
        if not supabase_url or not supabase_key:
            return False, "Serverfehler: Supabase nicht konfiguriert."
        try:
            r = requests.put(
                f"{supabase_url}/auth/v1/user",
                headers={
                    "Authorization": f"Bearer {token}",
                    "apikey": supabase_key,
                    "Content-Type": "application/json",
                },
                json={"password": new_password},
                timeout=30,
            )
        except Exception as e:
            print(f"complete_password_reset request error: {e}")
            return False, "Verbindungsfehler. Bitte später erneut versuchen."
        if r.status_code not in (200, 201):
            detail = (r.text or "")[:300]
            print(f"complete_password_reset HTTP {r.status_code}: {detail}")
            return False, "Link abgelaufen oder ungültig. Bitte fordere eine neue E-Mail an."
        email = ""
        try:
            body = r.json()
            email = (body.get("email") or body.get("user", {}).get("email") or "").strip().lower()
        except Exception:
            pass
        if not email:
            email = AuthManager._email_from_jwt_unverified(token)
        if not email:
            return False, "Antwort der Anmeldung unvollständig."
        row = AuthManager.get_user_by_email(email)
        if row:
            db = AuthManager._get_db()
            if db:
                db.table("users").update(
                    {"password_hash": AuthManager._hash_password(new_password)}
                ).eq("username", row["username"]).execute()
        return True, "Passwort wurde geändert. Du kannst dich jetzt anmelden."

    @staticmethod
    def ensure_admin():
        """Ensure admin_ exists when BLOP_ADMIN_PASSWORD is configured.

        Never raises — login must not depend on admin bootstrap succeeding.
        Never force-resets an existing admin password.
        """
        try:
            admin_user = "admin_"
            admin_pw = os.environ.get("BLOP_ADMIN_PASSWORD", "").strip()

            db = AuthManager._get_db()
            if not db:
                return

            res = db.table("users").select("username").eq("username", admin_user).execute()
            if len(res.data) == 0:
                if not admin_pw:
                    print(
                        "WARNING: Admin user missing but BLOP_ADMIN_PASSWORD is not set "
                        "— skipping admin creation."
                    )
                    return
                row = {
                    "username": admin_user,
                    "password_hash": AuthManager._hash_password(admin_pw),
                    "tokens": 999999,
                    "is_admin": True,
                }
                # email is required in some schemas — use a stable placeholder
                row["email"] = os.environ.get(
                    "BLOP_ADMIN_EMAIL", "admin@localhost"
                ).strip() or "admin@localhost"
                db.table("users").insert(row).execute()
            # Never force-reset an existing admin's password
        except Exception as e:
            print(f"AuthManager.ensure_admin failed (non-fatal): {e}")

