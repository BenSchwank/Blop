from fastapi import FastAPI, HTTPException, Body, UploadFile, File, BackgroundTasks, Request, Form, Query
from fastapi.middleware.cors import CORSMiddleware
from fastapi.encoders import jsonable_encoder
from fastapi.responses import JSONResponse, Response, StreamingResponse, HTMLResponse
from pydantic import BaseModel
from typing import Any, Dict, List, Optional, Tuple
import uvicorn
import os
import json
from datetime import datetime, timedelta, timezone
from pathlib import Path
import shutil
import tempfile
import threading
import time
import uuid
import requests
import re

try:
    from dotenv import load_dotenv
    load_dotenv(Path(__file__).resolve().parent / ".env")
except ImportError:
    pass

# Import local modules
# Import local modules
from data_manager import DataManager
from auth_manager import AuthManager
from subscription_manager import SubscriptionManager
import payment_manager
from email_notify import try_notify_document_ready
from genai_warnings import suppress_known_google_warnings

suppress_known_google_warnings()
import openrouter_genai as genai
import openrouter_catalog
from model_router import (
    is_auto_model_preference,
    set_routing_tier,
    set_tokens_remaining,
)

# Text models (chat, quiz, PDFs, …) go through OpenRouter.
api_key = os.environ.get("OPENROUTER_API_KEY")
if api_key:
    genai.configure(api_key=api_key)

app = FastAPI(title="Blop Study Backend")

# CORS (Allow Frontend to connect)
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    # True + "*" ist im Browser ungültig; Medien von blop-study.com → Render würden ohne korrektes ACAO scheitern
    allow_credentials=False,
    allow_methods=["*"],
    allow_headers=["*"],
)

@app.middleware("http")
async def native_entry_no_store_headers(request: Request, call_next):
    response = await call_next(request)
    native_hint = request.query_params.get("native")
    if native_hint == "1":
        response.headers["Cache-Control"] = "no-store, no-cache, must-revalidate, max-age=0"
        response.headers["Pragma"] = "no-cache"
        response.headers["Expires"] = "0"
    return response

# Lernvideo: lange ffmpeg/TTS-Pipeline — synchron würde Render/Proxy-Timeouts (502) auslösen
_LEARNING_VIDEO_JOBS: dict = {}
_LEARNING_VIDEO_JOBS_LOCK = threading.Lock()
_LEARNING_VIDEO_JOB_MAX = 256

# Podcast: KI-Skript + OpenAI TTS — asynchron wie Lernvideo (502 vermeiden)
_PODCAST_JOBS: dict = {}
_PODCAST_JOBS_LOCK = threading.Lock()
_PODCAST_JOB_MAX = 256
# Ausarbeitung: lange Gemini-Generierung — synchron würde Proxy-Timeouts (502) auslösen
_ELABORATION_JOBS: dict = {}
_ELABORATION_JOBS_LOCK = threading.Lock()
_ELABORATION_JOB_MAX = 256
# Marketing-Hub: temporäre Render-Ergebnisse im Speicher.
_MARKETING_EXPORTS: Dict[str, Dict[str, Any]] = {}
_MARKETING_EXPORTS_LOCK = threading.Lock()
_MARKETING_EXPORT_TTL_SEC = 60 * 30
# Multi-Instance: optional ai_background_jobs in Supabase (siehe supabase/migrations); Status-GET liest DB zuerst.


def _learning_video_prune_jobs_locked() -> None:
    if len(_LEARNING_VIDEO_JOBS) < _LEARNING_VIDEO_JOB_MAX:
        return
    finished = [
        (jid, j.get("created_at", 0))
        for jid, j in _LEARNING_VIDEO_JOBS.items()
        if j.get("status") in ("done", "error")
    ]
    finished.sort(key=lambda x: x[1])
    for jid, _ in finished[: max(32, len(finished) // 2)]:
        _LEARNING_VIDEO_JOBS.pop(jid, None)


def _learning_video_job_fail(job_id: str, detail: str) -> None:
    uname: Optional[str] = None
    with _LEARNING_VIDEO_JOBS_LOCK:
        if job_id in _LEARNING_VIDEO_JOBS:
            j = _LEARNING_VIDEO_JOBS[job_id]
            uname = j.get("username")
            j["status"] = "error"
            j["detail"] = detail
            j["finished_at"] = time.time()
    if uname:
        DataManager.save_background_job(
            job_id, "learning_video", uname, "error", detail=detail
        )


def _podcast_prune_jobs_locked() -> None:
    if len(_PODCAST_JOBS) < _PODCAST_JOB_MAX:
        return
    finished = [
        (jid, j.get("created_at", 0))
        for jid, j in _PODCAST_JOBS.items()
        if j.get("status") in ("done", "error")
    ]
    finished.sort(key=lambda x: x[1])
    for jid, _ in finished[: max(32, len(finished) // 2)]:
        _PODCAST_JOBS.pop(jid, None)


def _podcast_job_fail(job_id: str, detail: str) -> None:
    uname: Optional[str] = None
    with _PODCAST_JOBS_LOCK:
        if job_id in _PODCAST_JOBS:
            j = _PODCAST_JOBS[job_id]
            uname = j.get("username")
            j["status"] = "error"
            j["detail"] = detail
            j["finished_at"] = time.time()
    if uname:
        DataManager.save_background_job(job_id, "podcast", uname, "error", detail=detail)


def _elaboration_prune_jobs_locked() -> None:
    if len(_ELABORATION_JOBS) < _ELABORATION_JOB_MAX:
        return
    finished = [
        (jid, j.get("created_at", 0))
        for jid, j in _ELABORATION_JOBS.items()
        if j.get("status") in ("done", "error")
    ]
    finished.sort(key=lambda x: x[1])
    for jid, _ in finished[: max(32, len(finished) // 2)]:
        _ELABORATION_JOBS.pop(jid, None)


def _elaboration_job_fail(job_id: str, detail: str) -> None:
    uname: Optional[str] = None
    with _ELABORATION_JOBS_LOCK:
        if job_id in _ELABORATION_JOBS:
            j = _ELABORATION_JOBS[job_id]
            uname = j.get("username")
            j["status"] = "error"
            j["detail"] = detail
            j["finished_at"] = time.time()
    if uname:
        DataManager.save_background_job(job_id, "elaboration", uname, "error", detail=detail)


_CORE_AI_JOBS: dict = {}
_CORE_AI_JOBS_LOCK = threading.Lock()
_CORE_AI_JOB_MAX = 256
_CORE_AI_JOB_TYPES = ("quiz", "flashcards", "summary", "plan", "smart_learning")


def _core_ai_prune_locked() -> None:
    if len(_CORE_AI_JOBS) < _CORE_AI_JOB_MAX:
        return
    finished = [
        (jid, j.get("created_at", 0))
        for jid, j in _CORE_AI_JOBS.items()
        if j.get("status") in ("done", "error")
    ]
    finished.sort(key=lambda x: x[1])
    for jid, _ in finished[: max(32, len(finished) // 2)]:
        _CORE_AI_JOBS.pop(jid, None)


def _core_ai_fail(job_id: str, job_type: str, detail: str) -> None:
    uname: Optional[str] = None
    with _CORE_AI_JOBS_LOCK:
        if job_id in _CORE_AI_JOBS:
            j = _CORE_AI_JOBS[job_id]
            uname = j.get("username")
            j["status"] = "error"
            j["detail"] = detail
            j["finished_at"] = time.time()
    if uname:
        DataManager.save_background_job(job_id, job_type, uname, "error", detail=detail)


def _spawn_core_ai_job(job_type: str, username: str, fn):
    """Run fn() off the request thread. fn returns a JSON-serializable dict or raises."""
    job_id = str(uuid.uuid4())
    with _CORE_AI_JOBS_LOCK:
        _core_ai_prune_locked()
        _CORE_AI_JOBS[job_id] = {
            "status": "pending",
            "username": username,
            "job_type": job_type,
            "created_at": time.time(),
        }
    DataManager.save_background_job(job_id, job_type, username, "pending")

    def _run() -> None:
        try:
            payload = fn()
            if not isinstance(payload, dict):
                payload = {"status": "success"}
            with _CORE_AI_JOBS_LOCK:
                job = _CORE_AI_JOBS.get(job_id)
                if job is not None:
                    job.update({"status": "done", "finished_at": time.time(), "result": payload})
            DataManager.save_background_job(job_id, job_type, username, "done", result=payload)
        except HTTPException as e:
            _core_ai_fail(job_id, job_type, ai_detail_to_string(e.detail, username=username))
        except Exception as e:
            print(f"{job_type} job error: {e}")
            _core_ai_fail(job_id, job_type, sanitize_ai_provider_detail(e, username=username))

    threading.Thread(target=_run, daemon=True).start()
    return JSONResponse(status_code=202, content={"status": "accepted", "job_id": job_id})


@app.get("/api/ai/jobs/status/{job_id}")
def core_ai_job_status(job_id: str, username: str):
    row = DataManager.get_background_job(job_id, username)
    with _CORE_AI_JOBS_LOCK:
        job = _CORE_AI_JOBS.get(job_id)
    if job and job.get("username") == username and job.get("job_type") in _CORE_AI_JOB_TYPES:
        status = job.get("status")
        if status == "error":
            return {"status": "error", "detail": job.get("detail") or "Unbekannter Fehler."}
        if status == "done":
            result = job.get("result") if isinstance(job.get("result"), dict) else {}
            payload = {k: v for k, v in result.items() if k != "status"}
            return {"status": "done", **payload}
        return {"status": "pending"}
    if row and row.get("job_type") in _CORE_AI_JOB_TYPES:
        st = row.get("status")
        if st == "error":
            return {"status": "error", "detail": row.get("detail") or "Unbekannter Fehler."}
        if st == "done":
            result = row.get("result") if isinstance(row.get("result"), dict) else {}
            payload = {k: v for k, v in result.items() if k != "status"}
            return {"status": "done", **payload}
        if st == "pending":
            return {"status": "pending"}
    raise HTTPException(status_code=404, detail="Unbekannter oder abgelaufener Auftrag.")


def _elaboration_job_worker(
    job_id: str,
    username: str,
    folder_id: str,
    detail_level: str,
    custom_rules: str,
    model_preference: Optional[str],
    included_file_ids: Optional[List[str]] = None,
) -> None:
    from ai_service import AIService

    try:
        _configure_genai(username)
        model_pref = resolve_model_preference(username, model_preference)
        context, debug_log = _get_folder_context(
            username, folder_id, included_file_ids=included_file_ids
        )
        if not context:
            _elaboration_job_fail(
                job_id,
                f"Kein Material gefunden. Debug: {'; '.join(debug_log)}",
            )
            return
        elaboration_result = AIService.generate_elaboration(
            context,
            detail_level=detail_level,
            custom_rules=custom_rules or "",
            model_preference=model_pref,
            return_meta=True,
        )
        elaboration_text = elaboration_result["text"]
        file_id = f"elaboration_{int(datetime.now().timestamp())}"
        file_name = DataManager.unique_file_name("Ausarbeitung", username, folder_id)
        DataManager.save_file_metadata(
            {
                "id": file_id,
                "name": file_name,
                "type": "elaboration",
                "content": elaboration_text,
                "created_at": datetime.now().isoformat(),
            },
            username,
            folder_id,
        )
        try_notify_document_ready(username, folder_id, "Ausarbeitung")
        charge = deduct_tokens_by_usage(
            username,
            "elaboration",
            elaboration_result.get("used_model", model_pref or ""),
            elaboration_result.get("usage"),
        )
        with _ELABORATION_JOBS_LOCK:
            if job_id in _ELABORATION_JOBS:
                _ELABORATION_JOBS[job_id].update(
                    {
                        "status": "done",
                        "finished_at": time.time(),
                        "elaboration": elaboration_text,
                        "file_id": file_id,
                        "used_model": elaboration_result.get("used_model", model_pref or ""),
                        "usage": elaboration_result.get("usage", {}),
                        **charge,
                    }
                )
        DataManager.save_background_job(
            job_id,
            "elaboration",
            username,
            "done",
            result={
                "elaboration": elaboration_text,
                "file_id": file_id,
                "used_model": elaboration_result.get("used_model", model_pref or ""),
                "usage": elaboration_result.get("usage", {}),
                **charge,
            },
        )
    except HTTPException as e:
        detail = ai_detail_to_string(e.detail, username=username)
        _elaboration_job_fail(job_id, detail)
    except Exception as e:
        print(f"Elaboration job error: {e}")
        _elaboration_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))


def _elaboration_continue_job_worker(
    job_id: str,
    username: str,
    folder_id: str,
    file_id: str,
    model_preference: Optional[str],
) -> None:
    from ai_service import AIService

    try:
        _configure_genai(username)
        model_pref = resolve_model_preference(username, model_preference)
        target = DataManager.get_file(username, file_id)
        if not target:
            _elaboration_job_fail(job_id, "Datei für Fortsetzung nicht gefunden.")
            return
        if (target.get("type") or "").lower() != "elaboration":
            _elaboration_job_fail(job_id, "Nur Ausarbeitungen können fortgesetzt werden.")
            return
        existing = target.get("content") or ""
        if isinstance(existing, (dict, list)):
            existing = json.dumps(existing, ensure_ascii=False)
        existing = str(existing).strip()
        if not existing:
            _elaboration_job_fail(job_id, "Die Ausarbeitung hat keinen Inhalt zum Fortsetzen.")
            return
        context, debug_log = _get_folder_context(username, folder_id)
        if not context:
            context = []
            print(f"Elaboration continue: no folder context ({'; '.join(debug_log)})")
        continued = AIService.continue_elaboration(
            existing_content=existing,
            folder_material=context,
            model_preference=model_pref,
            return_meta=True,
        )
        full_text = continued["text"]
        if not DataManager.update_file_content(username, folder_id, file_id, full_text):
            _elaboration_job_fail(job_id, "Fortgesetzte Ausarbeitung konnte nicht gespeichert werden.")
            return
        try_notify_document_ready(username, folder_id, "Ausarbeitung")
        charge = deduct_tokens_by_usage(
            username,
            "elaboration",
            continued.get("used_model", model_pref or ""),
            continued.get("usage"),
        )
        with _ELABORATION_JOBS_LOCK:
            if job_id in _ELABORATION_JOBS:
                _ELABORATION_JOBS[job_id].update(
                    {
                        "status": "done",
                        "finished_at": time.time(),
                        "elaboration": full_text,
                        "file_id": file_id,
                        "used_model": continued.get("used_model", model_pref or ""),
                        "usage": continued.get("usage", {}),
                        **charge,
                    }
                )
        DataManager.save_background_job(
            job_id,
            "elaboration",
            username,
            "done",
            result={
                "elaboration": full_text,
                "file_id": file_id,
                "used_model": continued.get("used_model", model_pref or ""),
                "usage": continued.get("usage", {}),
                **charge,
            },
        )
    except HTTPException as e:
        detail = ai_detail_to_string(e.detail, username=username)
        _elaboration_job_fail(job_id, detail)
    except Exception as e:
        print(f"Elaboration continue job error: {e}")
        _elaboration_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))


def _podcast_job_worker(
    job_id: str,
    username: str,
    folder_id: str,
    model_preference: Optional[str],
    tts_voice: Optional[str] = None,
    tts_voice_b: Optional[str] = None,
    focus: str = "",
    included_file_ids: Optional[List[str]] = None,
) -> None:
    from ai_service import AIService
    from media_pipeline import synthesize_podcast_dialogue
    from podcast_dialogue import podcast_voice_pair

    try:
        _configure_genai(username)
        model_pref = resolve_model_preference(username, model_preference)
        context, debug_log = _get_folder_context(
            username, folder_id, included_file_ids=included_file_ids
        )
        if not context:
            _podcast_job_fail(
                job_id,
                f"Kein Material gefunden. Debug: {'; '.join(debug_log)}",
            )
            return
        script_result = AIService.generate_podcast_script(
            context, model_preference=model_pref, return_meta=True, focus=focus or ""
        )
        text = script_result["text"]
        voice_a, voice_b = podcast_voice_pair(tts_voice or "", tts_voice_b or "")
        mp3_bytes = synthesize_podcast_dialogue(text, voice_a, voice_b)
        fname = f"podcast_{int(datetime.now().timestamp())}.mp3"
        file_id = DataManager.save_audio(mp3_bytes, fname, username, folder_id)
        charge = deduct_tokens_by_usage(
            username,
            "podcast",
            script_result.get("used_model", model_pref or ""),
            script_result.get("usage"),
        )
        try_notify_document_ready(username, folder_id, "Podcast")
        with _PODCAST_JOBS_LOCK:
            if job_id in _PODCAST_JOBS:
                _PODCAST_JOBS[job_id].update(
                    {
                        "status": "done",
                        "finished_at": time.time(),
                        "file_id": file_id,
                        "filename": fname,
                        "tts_voice": voice_a,
                        "tts_voice_b": voice_b,
                        "used_model": script_result.get("used_model", model_pref or ""),
                        "usage": script_result.get("usage", {}),
                        **charge,
                    }
                )
        DataManager.save_background_job(
            job_id,
            "podcast",
            username,
            "done",
            result={
                "file_id": file_id,
                "filename": fname,
                "tts_voice": voice_a,
                "tts_voice_b": voice_b,
                "used_model": script_result.get("used_model", model_pref or ""),
                "usage": script_result.get("usage", {}),
                **charge,
            },
        )
    except HTTPException as e:
        detail = ai_detail_to_string(e.detail, username=username)
        _podcast_job_fail(job_id, detail)
    except RuntimeError as e:
        _podcast_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))
    except Exception as e:
        print(f"Podcast job error: {e}")
        _podcast_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))


def _normalize_learning_video_options(req: "LearningVideoRequest") -> dict:
    """Balanced low-memory defaults for 512MB-like instances."""
    ts = req.target_scenes
    if ts is None:
        ts = 5
    try:
        ts = int(ts)
    except (TypeError, ValueError):
        ts = 6
    ts = max(4, min(12, ts))
    depth = (req.narration_depth or "standard").strip().lower()
    if depth not in ("compact", "standard", "detailed", "deep"):
        depth = "standard"
    if depth == "deep":
        depth = "detailed"
    visual = (req.visual_style or "rich").strip().lower()
    if visual not in ("clean", "rich", "whiteboard"):
        visual = "rich"
    if req.use_stock_images is None:
        use_stock = False
    else:
        use_stock = bool(req.use_stock_images)
    if use_stock and not os.environ.get("PEXELS_API_KEY", "").strip():
        print("Lernvideo: Stock-Bilder gewünscht, aber PEXELS_API_KEY fehlt — Folien ohne Fotos.")
        use_stock = False
    voice = (req.tts_voice or "alloy").strip().lower()
    if req.slide_motion is not None:
        slide_motion = bool(req.slide_motion)
    elif os.environ.get("LEARNING_VIDEO_KEN_BURNS", "").strip() == "0":
        slide_motion = False
    else:
        slide_motion = False
    if req.slide_crossfade is not None:
        slide_crossfade = bool(req.slide_crossfade)
    else:
        slide_crossfade = os.environ.get("LEARNING_VIDEO_XFADE", "0").strip() == "1"
    if ts >= 10:
        # Guardrail: many scenes + effects tends to OOM on 512MB instances.
        slide_motion = False
        slide_crossfade = False
        if depth == "detailed":
            depth = "standard"
    return {
        "target_scenes": ts,
        "narration_depth": depth,
        "visual_style": visual,
        "use_stock_images": use_stock,
        "tts_voice": voice,
        "slide_motion": slide_motion,
        "slide_crossfade": slide_crossfade,
        "focus": (getattr(req, "focus", None) or "").strip(),
    }


def _learning_video_job_worker(
    job_id: str,
    username: str,
    folder_id: str,
    model_preference: Optional[str],
    lv_opts: Optional[dict] = None,
    included_file_ids: Optional[List[str]] = None,
) -> None:
    from ai_service import AIService
    from media_pipeline import (
        VIDEO_H,
        VIDEO_W,
        ffmpeg_slideshow_with_audio,
        openai_tts_speech_mp3,
        render_scene_slides_weighted,
    )

    opts = lv_opts or {}
    slide_root: Optional[str] = None
    work_tmp: Optional[str] = None
    try:
        _configure_genai(username)
        model_pref = resolve_model_preference(username, model_preference)
        context, debug_log = _get_folder_context(
            username, folder_id, included_file_ids=included_file_ids
        )
        if not context:
            _learning_video_job_fail(
                job_id,
                f"Kein Material gefunden. Debug: {'; '.join(debug_log)}",
            )
            return
        context = _truncate_for_learning_video_context(context)
        try:
            folder_files = DataManager.list_files(username, folder_id)
        except Exception:
            folder_files = []
        pdf_n = sum(1 for f in folder_files if f.get("type") == "pdf")
        text_n = sum(
            1
            for f in folder_files
            if f.get("type")
            in ("transcript", "summary", "repetition", "plan", "quiz", "flashcards")
        )
        other_n = max(0, len(folder_files) - pdf_n - text_n)
        material_summary = (
            f"Der Ordner enthält {pdf_n} PDF-Datei(en), {text_n} Text-/Lernquelle(n) und {other_n} weitere Einträge. "
            "Nutze die Szenen so, dass der Stoff breit und ausführlich abgedeckt wird — nicht nur oberflächliche Stichworte."
        )
        sb_result = AIService.generate_learning_video_storyboard(
            context,
            model_preference=model_pref,
            return_meta=True,
            storyboard_options={
                "target_scenes": opts.get("target_scenes", 6),
                "narration_depth": opts.get("narration_depth", "standard"),
                "include_image_queries": bool(opts.get("use_stock_images")),
                "material_summary": material_summary,
                "visual_style": opts.get("visual_style", "clean"),
            },
        )
        data = sb_result["data"]
        scenes = data.get("scenes") or []
        if not scenes:
            _learning_video_job_fail(job_id, "Storyboard ohne Szenen.")
            return
        opening = str(data.get("opening_narration") or "").strip()
        narr_parts: List[str] = []
        if opening:
            narr_parts.append(opening)
        narr_parts.extend(
            str(s.get("narration") or "").strip()
            for s in scenes
            if str(s.get("narration") or "").strip()
        )
        full_narration = "\n\n".join(narr_parts)
        if not full_narration.strip():
            full_narration = str(data.get("title") or "Kurzes Lernvideo zu deinem Material.")
        mp3_bytes = openai_tts_speech_mp3(full_narration, voice=opts.get("tts_voice") or "alloy")
        use_stock = bool(opts.get("use_stock_images"))
        vtitle = str(data.get("title") or "KI-Lernvideo")
        slide_scenes: List[dict] = [
            {
                "slide_kind": "title",
                "title": vtitle,
                "body": "KI-Lernvideo aus deinem Ordner",
            }
        ]
        n_content = len(scenes)
        for idx, s in enumerate(scenes):
            title = s.get("title") or ""
            body = s.get("body") or ""
            if isinstance(body, list):
                body = "\n".join(str(x) for x in body)
            item = {
                "title": str(title),
                "body": str(body),
                "chapter": f"{idx + 1}/{n_content}",
            }
            if use_stock:
                iq = str(s.get("image_query") or "").strip()
                if iq:
                    item["image_query"] = iq
            slide_scenes.append(item)
        img_weighted = render_scene_slides_weighted(
            slide_scenes,
            width=VIDEO_W,
            height=VIDEO_H,
            visual_style=opts.get("visual_style", "clean"),
            use_stock_images=use_stock,
        )
        if img_weighted:
            slide_root = os.path.dirname(img_weighted[0][0])
        work_tmp = tempfile.mkdtemp(prefix="blop_lv_")
        audio_path = os.path.join(work_tmp, "narration.mp3")
        with open(audio_path, "wb") as f:
            f.write(mp3_bytes)
        out_mp4 = os.path.join(work_tmp, "out.mp4")
        ffmpeg_slideshow_with_audio(
            img_weighted,
            audio_path,
            out_mp4,
            ken_burns=bool(opts.get("slide_motion", True)),
            crossfade=bool(opts.get("slide_crossfade", False)),
        )
        with open(out_mp4, "rb") as f:
            video_bytes = f.read()
        if not video_bytes:
            _learning_video_job_fail(job_id, "Lernvideo-Datei ist leer (ffmpeg/Encoding fehlgeschlagen).")
            return
        vfname = f"learning_video_{int(datetime.now().timestamp())}.mp4"
        file_id = DataManager.save_video(
            video_bytes, vfname, username, folder_id, display_name=vtitle
        )
        charge = deduct_tokens_by_usage(
            username,
            "learning_video",
            sb_result.get("used_model", model_pref or ""),
            sb_result.get("usage"),
        )
        try_notify_document_ready(username, folder_id, "Lernvideo")
        with _LEARNING_VIDEO_JOBS_LOCK:
            if job_id in _LEARNING_VIDEO_JOBS:
                _LEARNING_VIDEO_JOBS[job_id].update(
                    {
                        "status": "done",
                        "finished_at": time.time(),
                        "file_id": file_id,
                        "filename": vfname,
                        "title": vtitle,
                        "used_model": sb_result.get("used_model", model_pref or ""),
                        "usage": sb_result.get("usage", {}),
                        **charge,
                    }
                )
        DataManager.save_background_job(
            job_id,
            "learning_video",
            username,
            "done",
            result={
                "file_id": file_id,
                "filename": vfname,
                "title": vtitle,
                "used_model": sb_result.get("used_model", model_pref or ""),
                "usage": sb_result.get("usage", {}),
                **charge,
            },
        )
    except HTTPException as e:
        detail = ai_detail_to_string(e.detail, username=username)
        _learning_video_job_fail(job_id, detail)
    except RuntimeError as e:
        _learning_video_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))
    except Exception as e:
        print(f"Learning video error: {e}")
        _learning_video_job_fail(job_id, sanitize_ai_provider_detail(e, username=username))
    finally:
        if slide_root:
            shutil.rmtree(slide_root, ignore_errors=True)
        if work_tmp:
            shutil.rmtree(work_tmp, ignore_errors=True)


# --- MODELS ---
class FolderCreate(BaseModel):
    name: str
    username: str


class RenameFolderRequest(BaseModel):
    name: str
    username: str


class FileModel(BaseModel):
    id: str
    name: str
    type: str # pdf, video, plan
    created_at: str

class LoginRequest(BaseModel):
    username: str
    password: str

class RegisterRequest(BaseModel):
    username: str
    email: str
    password: str

class ForgotPasswordRequest(BaseModel):
    email: str

class ResetPasswordConfirmRequest(BaseModel):
    access_token: str
    new_password: str

class ChatMessage(BaseModel):
    role: str
    content: str


class ChatImage(BaseModel):
    """Client-attached screenshot/image for multimodal chat (base64, no data: prefix)."""
    mime_type: str
    data_base64: str
    name: Optional[str] = None


class ChatRequest(BaseModel):
    username: str
    folder_id: str
    message: str
    history: List[ChatMessage]
    model_preference: Optional[str] = None
    active_file: Optional[dict] = None  # {id, name, type, content}
    images: Optional[List[ChatImage]] = None

class GoogleVerifyRequest(BaseModel):
    token: str
    client_id: Optional[str] = None


class GoogleDesktopCompleteRequest(BaseModel):
    state: str
    credential: str
    access_token: Optional[str] = None


class GoogleDesktopRefreshRequest(BaseModel):
    refresh_token: str
    client_id: Optional[str] = None


class GoogleDesktopExchangeRequest(BaseModel):
    code: str
    code_verifier: str
    redirect_uri: str
    client_id: Optional[str] = None


# Short-lived desktop GIS handoff (state -> id_token [+ optional access_token]).
# In-memory is enough on single-instance Render free tier; avoids Chrome
# blocking https→127.0.0.1.
_DESKTOP_GOOGLE_PENDING: dict = {}
_DESKTOP_GOOGLE_PENDING_LOCK = threading.Lock()
_DESKTOP_GOOGLE_PENDING_TTL_SEC = 300


def _desktop_google_pending_purge(now: Optional[float] = None) -> None:
    ts = time.time() if now is None else now
    dead = [
        k
        for k, v in _DESKTOP_GOOGLE_PENDING.items()
        if ts - float(v.get("ts", 0)) > _DESKTOP_GOOGLE_PENDING_TTL_SEC
    ]
    for k in dead:
        _DESKTOP_GOOGLE_PENDING.pop(k, None)


@app.get("/api/search")
def global_search(http_request: Request, username: str = "", q: str = "", session_id: str = ""):
    """Searches through all folders and files for the given user"""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    if not q:
        return []

    q_lower = q.lower()
    results = []
    
    # 1. Search Folders
    folders = DataManager.get_folders(user)
    for folder in folders:
        # Match folder name
        if q_lower in folder.get("name", "").lower():
            results.append({
                "type": "folder",
                "id": folder["id"],
                "name": folder["name"],
                "folder_id": folder["id"] # To navigate to it
            })
            
        # 2. Search Files inside this folder
        files = DataManager.get_files(user, folder["id"])
        for file in files:
            # We search by name or type
            file_name = file.get("name", "")
            file_type = file.get("type", "")
            if q_lower in file_name.lower() or q_lower in file_type.lower():
                results.append({
                    "type": "file",
                    "file_type": file_type,
                    "id": file["id"],
                    "name": file_name,
                    "folder_id": folder["id"],
                    "folder_name": folder.get("name", "Ordner")
                })
                
    return results

@app.get("/")
def read_root():
    return {"message": "Blop Study Backend Running", "version": "1.0.0"}

@app.get("/api/health")
@app.head("/api/health")
def health_check():
    """Schneller Liveness-Check für UptimeRobot/Render — ohne Netzwerk zu Supabase (vermeidet Timeouts/502 durch langsamen Ping)."""
    return {"status": "ok"}


@app.get("/api/health/ready")
def health_ready():
    """Optional: prüft Supabase-Konfiguration (kann langsamer sein; nicht als einziger Uptime-Ping nutzen)."""
    try:
        db = DataManager._init_supabase()
        return {"status": "ok", "database": "supabase" if db else "unconfigured"}
    except Exception as e:
        return {"status": "ok", "database": "error", "detail": str(e)[:200]}


@app.get("/api/health/db")
def health_db():
    """Diagnose SUPABASE_URL DNS/connectivity without exposing secrets."""
    import socket
    from urllib.parse import urlparse

    raw = (os.environ.get("SUPABASE_URL") or "").strip().strip('"').strip("'")
    if not raw:
        return {"ok": False, "error": "SUPABASE_URL fehlt"}
    try:
        host = urlparse(raw).hostname
    except Exception as e:
        return {"ok": False, "error": f"URL parse failed: {e}", "url_len": len(raw)}
    if not host:
        return {"ok": False, "error": "SUPABASE_URL hat keinen Host", "url_len": len(raw)}

    dns_ok = False
    dns_error = None
    resolved = []
    try:
        infos = socket.getaddrinfo(host, 443, type=socket.SOCK_STREAM)
        dns_ok = True
        for info in infos[:3]:
            resolved.append(info[4][0])
    except Exception as e:
        dns_error = str(e)

    db = None
    db_error = None
    try:
        db = DataManager._init_supabase()
        if db:
            db.table("users").select("username").limit(1).execute()
    except Exception as e:
        db_error = str(e)[:300]

    return {
        "ok": bool(dns_ok and db and not db_error),
        "host": host,
        "dns_ok": dns_ok,
        "dns_error": dns_error,
        "resolved": resolved,
        "client_ok": bool(db),
        "query_error": db_error,
    }


@app.get("/api/health/users-schema")
def health_users_schema():
    """Report which optional public.users columns exist (see migration 003)."""
    db = DataManager._init_supabase()
    if not db:
        return {"ok": False, "error": "Supabase nicht konfiguriert"}

    present = {}
    for column in ("email", "auth_id", "preferred_model", "created_at", "subscription_tier"):
        try:
            db.table("users").select(column).limit(1).execute()
            present[column] = True
        except Exception:
            present[column] = False

    missing = [c for c, ok in present.items() if not ok]
    return {
        "ok": not missing,
        "columns": present,
        "missing": missing,
        "hint": (
            "supabase/migrations/20260910130000_users_subscription_tier.sql (und ggf. migrations/003_users_email_auth_id.sql) im Supabase SQL-Editor ausführen"
            if missing
            else ""
        ),
        "service_role_key": bool(AuthManager._service_role_key()),
    }


@app.get("/api/health/share-tables")
def health_share_tables(token: str):
    """
    Ops-only: verify that PostgREST can see `public.share_requests` + `public.share_links`.

    Set env `BLOP_SHARE_TABLE_DIAG_TOKEN` on Render/localhost and call:
      GET /api/health/share-tables?token=...
    """
    expected = (os.environ.get("BLOP_SHARE_TABLE_DIAG_TOKEN") or "").strip()
    if not expected:
        raise HTTPException(
            status_code=503,
            detail="Diagnose deaktiviert: BLOP_SHARE_TABLE_DIAG_TOKEN ist nicht gesetzt.",
        )
    if token != expected:
        raise HTTPException(status_code=403, detail="Forbidden")

    result = DataManager.verify_share_tables_postgrest()
    if not result.get("ok"):
        raise HTTPException(status_code=500, detail=result)
    return {"status": "ok", **result}

@app.get("/api/ping")
def ping():
    return {"status": "pong", "message": "Backend is online!"}

# --- AUTH ENDPOINTS ---

def require_session_user(
    request: Request,
    session_id: Optional[str] = None,
    username: Optional[str] = None,
) -> str:
    """Validates the session from header, query param, or explicit arg; optionally verifies username."""
    sid = (
        request.headers.get("X-Session-Id")
        or session_id
        or request.query_params.get("session_id")
        or ""
    ).strip()
    user = AuthManager.validate_session(sid) if sid else None
    if not user:
        raise HTTPException(status_code=401, detail="Session ungültig oder abgelaufen")
    if username and username.strip() and username.strip() != user:
        raise HTTPException(status_code=403, detail="Session gehört nicht zu diesem Benutzer")
    return user


@app.post("/api/auth/login")
def login(request: LoginRequest):
    """Login endpoint - returns session token"""
    success, result_or_error = AuthManager.login(request.username, request.password)
    if success:
        try:
            session_id = AuthManager.create_session(result_or_error)
        except RuntimeError as exc:
            raise HTTPException(status_code=503, detail=str(exc))
        return {
            "success": True,
            "session_id": session_id,
            "username": result_or_error
        }
    raise HTTPException(status_code=401, detail=result_or_error)

@app.post("/api/auth/register")
def register(request: RegisterRequest):
    """Register new user via Email and Supabase Auth"""
    try:
        success, message = AuthManager.register(request.username, request.email, request.password)
        if success:
            return {"success": True, "message": message}
        raise HTTPException(status_code=400, detail=message)
    except HTTPException:
        raise
    except Exception:
        # Never leak raw stack traces / proxy HTML as "Internal Server Error"
        raise HTTPException(
            status_code=503,
            detail="Registrierung vorübergehend nicht möglich. Bitte später erneut versuchen.",
        )

@app.post("/api/auth/forgot-password")
def forgot_password(request: ForgotPasswordRequest):
    """Sends Supabase recovery email. Same response whether the address exists (no enumeration)."""
    AuthManager.request_password_reset(request.email)
    return {
        "success": True,
        "message": "Wenn diese E-Mail bei uns registriert ist, erhältst du gleich eine Nachricht mit einem Link zum Zurücksetzen.",
    }


@app.post("/api/auth/resend-confirmation")
def resend_confirmation(request: ForgotPasswordRequest):
    """Resend Supabase signup confirmation mail."""
    ok, msg = AuthManager.resend_confirmation_email(request.email)
    if ok:
        return {"success": True, "message": msg}
    raise HTTPException(status_code=400, detail=msg)

@app.post("/api/auth/reset-password-confirm")
def reset_password_confirm(request: ResetPasswordConfirmRequest):
    """Completes recovery: GoTrue updates password; local users.password_hash is synced."""
    ok, msg = AuthManager.complete_password_reset(request.access_token, request.new_password)
    if ok:
        return {"success": True, "message": msg}
    raise HTTPException(status_code=400, detail=msg)

@app.post("/api/auth/logout")
def logout(session_id: str = Body(..., embed=True)):
    if not session_id:
         raise HTTPException(status_code=400, detail="Keine Session ID")
    AuthManager.logout_session(session_id)
    return {"message": "Logged out successfully"}

@app.get("/api/auth/google/desktop/bridge")
def google_desktop_bridge(
    state: str = Query(..., min_length=8, max_length=128),
    port: Optional[int] = Query(None, ge=1024, le=65535),
    calendar: Optional[int] = Query(0, ge=0, le=1),
):
    """
    Desktop Google login bridge (GIS on authorized web origin).

    Flow (no localhost redirect — Chrome blocks https→127.0.0.1):
      1) Qt opens this page with ?state=... (&calendar=1 for Calendar API)
      2) GIS id_token (+ optional OAuth access_token) POSTed to /complete
      3) Qt polls /api/auth/google/desktop/claim?state=...
    `port` is accepted for older clients but ignored.
    """
    import html

    # Qt generateRandomString uses RFC 7636 unreserved (incl. . and ~).
    if not re.fullmatch(r"[A-Za-z0-9\-._~]+", state or ""):
        raise HTTPException(status_code=400, detail="Ungültiger state-Parameter")

    client_id = (
        (os.environ.get("NEXT_PUBLIC_GOOGLE_CLIENT_ID") or "").strip().strip('"').strip("'")
        or (os.environ.get("GOOGLE_CLIENT_ID") or "").strip().strip('"').strip("'")
        or "571766217-ruevgp3i4pj9t0imddardh6mnc3rqfah.apps.googleusercontent.com"
    )
    if "BITTE_WEB_CLIENT_ID" in client_id:
        client_id = "571766217-ruevgp3i4pj9t0imddardh6mnc3rqfah.apps.googleusercontent.com"

    want_calendar = bool(calendar)
    safe_client = html.escape(client_id, quote=True)
    # Full-page redirect (no GIS popup — the popup often looks like a blank/CMD window on Windows).
    # Authorized redirect URI in Google Cloud Console must be EXACTLY (no query):
    #   https://www.blop-study.com/api/auth/google/desktop/gis-login
    # Dynamic ?bridge=… causes redirect_uri_mismatch; reserved ?state=… is rejected by Google.
    # Handoff id rides in a SameSite=None cookie set by this page (and read by gis-login).
    login_uri = html.escape(
        "https://www.blop-study.com/api/auth/google/desktop/gis-login",
        quote=True,
    )
    safe_state_js = json.dumps(state)
    title = "Google Calendar verbinden" if want_calendar else "Mit Google anmelden"
    hint = (
        "Melde dich an und erlaube den Kalender-Zugriff. Danach übernimmt Blop "
        "automatisch — dieses Fenster kannst du schließen."
        if want_calendar
        else "Melde dich für Blop an. Der Login läuft im selben Browser-Tab "
             "(kein Extra-Fenster). Danach kehrst du zur App zurück."
    )

    page = f"""<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width, initial-scale=1"/>
  <title>Blop — {html.escape(title)}</title>
  <script src="https://accounts.google.com/gsi/client" async defer></script>
  <script>
    // Cross-site GIS POST from accounts.google.com needs SameSite=None.
    try {{
      document.cookie = "blop_desktop_bridge=" + encodeURIComponent({safe_state_js})
        + "; Max-Age=600; Path=/api/auth/google/desktop; Secure; SameSite=None";
    }} catch (e) {{}}
  </script>
  <style>
    :root {{ color-scheme: dark; }}
    body {{
      margin: 0; min-height: 100vh; display: flex; align-items: center; justify-content: center;
      font-family: Inter, Segoe UI, system-ui, sans-serif;
      background: radial-gradient(1200px 600px at 50% -10%, #1a2240 0%, #0f1115 55%, #0a0b0f 100%);
      color: #e8e4ff;
    }}
    .card {{
      width: min(420px, 92vw); padding: 28px 24px 22px; border-radius: 18px;
      background: rgba(28, 30, 40, 0.92); border: 1px solid rgba(255,255,255,0.08);
      box-shadow: 0 18px 50px rgba(0,0,0,0.45); text-align: center;
    }}
    h1 {{ margin: 0 0 8px; font-size: 22px; letter-spacing: -0.02em; }}
    p {{ margin: 0 0 20px; color: #a8aec2; font-size: 14px; line-height: 1.45; }}
    #g_id_signin {{ display: flex; justify-content: center; }}
  </style>
</head>
<body>
  <div class="card">
    <h1>{html.escape(title)}</h1>
    <p id="hint">{html.escape(hint)}</p>
    <div id="g_id_onload"
         data-client_id="{safe_client}"
         data-context="signin"
         data-ux_mode="redirect"
         data-login_uri="{login_uri}"
         data-auto_prompt="false">
    </div>
    <div class="g_id_signin" id="g_id_signin"
         data-type="standard"
         data-shape="rectangular"
         data-theme="outline"
         data-text="signin_with"
         data-size="large"
         data-logo_alignment="center">
    </div>
  </div>
</body>
</html>"""
    resp = HTMLResponse(content=page)
    resp.set_cookie(
        key="blop_desktop_bridge",
        value=state,
        max_age=600,
        httponly=False,  # JS also sets SameSite=None; keep readable for debugging
        secure=True,
        samesite="none",
        path="/api/auth/google/desktop",
    )
    return resp


@app.post("/api/auth/google/desktop/gis-login")
async def google_desktop_gis_login(
    request: Request,
    credential: Optional[str] = Form(None),
    g_csrf_token: Optional[str] = Form(None),
    bridge: Optional[str] = Query(None, min_length=8, max_length=128),
):
    """
    GIS redirect-mode login_uri (no query params — exact Console match).
    Bridge handoff id comes from cookie `blop_desktop_bridge` (set by /bridge).
    Qt keeps polling /claim with the same id.
    """
    import html as html_mod

    _ = g_csrf_token  # present on GIS form posts; not required for our pending store
    state = (request.cookies.get("blop_desktop_bridge") or bridge or "").strip()
    if not re.fullmatch(r"[A-Za-z0-9\-._~]+", state or ""):
        raise HTTPException(
            status_code=400,
            detail="Ungültiger oder fehlender Bridge-Cookie — bitte in Blop erneut anmelden",
        )
    cred = (credential or "").strip()
    if not cred or cred.count(".") < 2:
        raise HTTPException(status_code=400, detail="Ungültiges Google-Token")

    now = time.time()
    with _DESKTOP_GOOGLE_PENDING_LOCK:
        _desktop_google_pending_purge(now)
        _DESKTOP_GOOGLE_PENDING[state] = {"credential": cred, "ts": now}

    blop_url = html_mod.escape(
        f"blop://oauth/done?state={state}", quote=True
    )
    page = f"""<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width, initial-scale=1"/>
  <title>Blop — Angemeldet</title>
  <style>
    body {{
      margin:0; min-height:100vh; display:flex; align-items:center; justify-content:center;
      font-family:Segoe UI,system-ui,sans-serif;
      background:#0f1115; color:#e8e4ff;
    }}
    .card {{
      width:min(420px,92vw); padding:28px 24px; border-radius:18px;
      background:rgba(28,30,40,.92); border:1px solid rgba(255,255,255,.08);
      text-align:center;
    }}
    a {{
      display:inline-block; margin-top:18px; padding:12px 18px; border-radius:12px;
      background:#5B9DFF; color:#0b1020; font-weight:700; text-decoration:none;
    }}
  </style>
</head>
<body>
  <div class="card">
    <h1>Anmeldung übermittelt</h1>
    <p>Blop übernimmt automatisch. Falls nicht:</p>
    <a href="{blop_url}">Zurück zu Blop öffnen</a>
  </div>
  <script>
    try {{
      document.cookie = "blop_desktop_bridge=; Max-Age=0; Path=/api/auth/google/desktop; Secure; SameSite=None";
      setTimeout(function() {{
        var a = document.createElement('a');
        a.href = {json.dumps(f"blop://oauth/done?state={state}")};
        a.rel = 'noopener';
        document.body.appendChild(a);
        a.click();
        a.remove();
      }}, 400);
    }} catch (e) {{}}
  </script>
</body>
</html>"""
    resp = HTMLResponse(content=page)
    resp.delete_cookie(
        key="blop_desktop_bridge",
        path="/api/auth/google/desktop",
        secure=True,
        samesite="none",
    )
    return resp


@app.post("/api/auth/google/desktop/complete")
def google_desktop_complete(req: GoogleDesktopCompleteRequest):
    """Browser posts GIS credential (+ optional Calendar access_token); desktop claims via /claim."""
    state = (req.state or "").strip()
    credential = (req.credential or "").strip()
    access_token = (req.access_token or "").strip()
    if not re.fullmatch(r"[A-Za-z0-9\-._~]{8,128}", state):
        raise HTTPException(status_code=400, detail="Ungültiger state")
    if not credential or credential.count(".") < 2:
        raise HTTPException(status_code=400, detail="Ungültiges Google-Token")
    if access_token and (len(access_token) < 20 or len(access_token) > 8192):
        raise HTTPException(status_code=400, detail="Ungültiges access_token")
    now = time.time()
    with _DESKTOP_GOOGLE_PENDING_LOCK:
        _desktop_google_pending_purge(now)
        entry = {"credential": credential, "ts": now}
        if access_token:
            entry["access_token"] = access_token
        _DESKTOP_GOOGLE_PENDING[state] = entry
    return {"ok": True}


@app.get("/api/auth/google/desktop/claim")
def google_desktop_claim(state: str = Query(..., min_length=8, max_length=128)):
    """Desktop app polls until the browser has posted a credential for state."""
    if not re.fullmatch(r"[A-Za-z0-9\-._~]+", state or ""):
        raise HTTPException(status_code=400, detail="Ungültiger state")
    now = time.time()
    with _DESKTOP_GOOGLE_PENDING_LOCK:
        _desktop_google_pending_purge(now)
        item = _DESKTOP_GOOGLE_PENDING.pop(state, None)
    if not item:
        return {"ready": False}
    out = {"ready": True, "credential": item.get("credential", "")}
    tok = item.get("access_token") or ""
    if tok:
        out["access_token"] = tok
    return out


@app.post("/api/auth/google/desktop/exchange")
def google_desktop_exchange(req: GoogleDesktopExchangeRequest):
    """
    Exchange a desktop loopback auth code for tokens.
    The OAuth client used by Blop Desktop requires client_secret at the
    token endpoint; keep the secret on the server (Render env).
    """
    import requests as py_requests

    code = (req.code or "").strip()
    verifier = (req.code_verifier or "").strip()
    redirect_uri = (req.redirect_uri or "").strip()
    if not code or not verifier or not redirect_uri:
        raise HTTPException(status_code=400, detail="code, code_verifier und redirect_uri nötig")
    if not redirect_uri.startswith("http://127.0.0.1:"):
        raise HTTPException(status_code=400, detail="Ungültige redirect_uri")

    client_id = (
        (req.client_id or "").strip()
        or (os.environ.get("GOOGLE_DESKTOP_CLIENT_ID") or "").strip()
        or "571766217-omvcb33l9m0kr1bjk9ecdik6gcljpkf6.apps.googleusercontent.com"
    )
    secret = (
        (os.environ.get("GOOGLE_DESKTOP_CLIENT_SECRET") or "").strip()
        or (os.environ.get("GOOGLE_CLIENT_SECRET") or "").strip()
    )
    if not secret:
        raise HTTPException(
            status_code=503,
            detail="Server: GOOGLE_CLIENT_SECRET / GOOGLE_DESKTOP_CLIENT_SECRET fehlt",
        )

    try:
        resp = py_requests.post(
            "https://oauth2.googleapis.com/token",
            data={
                "grant_type": "authorization_code",
                "code": code,
                "redirect_uri": redirect_uri,
                "client_id": client_id,
                "client_secret": secret,
                "code_verifier": verifier,
            },
            timeout=20,
        )
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"Token-Request fehlgeschlagen: {e}") from e

    try:
        payload = resp.json()
    except Exception:
        payload = {"raw": (resp.text or "")[:500]}

    if resp.status_code >= 400:
        detail = payload.get("error_description") or payload.get("error") or payload
        raise HTTPException(status_code=400, detail=detail)

    access = payload.get("access_token") or ""
    if not access:
        raise HTTPException(status_code=400, detail="Antwort ohne access_token")
    return {
        "access_token": access,
        "id_token": payload.get("id_token") or "",
        "refresh_token": payload.get("refresh_token") or "",
        "expires_in": payload.get("expires_in"),
        "token_type": payload.get("token_type") or "Bearer",
        "scope": payload.get("scope") or "",
    }


@app.post("/api/auth/google/desktop/refresh")
def google_desktop_refresh(req: GoogleDesktopRefreshRequest):
    """Trade a desktop refresh token for a fresh access token (secret stays here)."""
    import requests as py_requests

    refresh = (req.refresh_token or "").strip()
    if not refresh:
        raise HTTPException(status_code=400, detail="refresh_token nötig")
    client_id = (
        (req.client_id or "").strip()
        or (os.environ.get("GOOGLE_DESKTOP_CLIENT_ID") or "").strip()
        or "571766217-omvcb33l9m0kr1bjk9ecdik6gcljpkf6.apps.googleusercontent.com"
    )
    secret = (
        (os.environ.get("GOOGLE_DESKTOP_CLIENT_SECRET") or "").strip()
        or (os.environ.get("GOOGLE_CLIENT_SECRET") or "").strip()
    )
    if not secret:
        raise HTTPException(status_code=503, detail="Server: Client-Secret fehlt")
    try:
        resp = py_requests.post(
            "https://oauth2.googleapis.com/token",
            data={
                "grant_type": "refresh_token",
                "refresh_token": refresh,
                "client_id": client_id,
                "client_secret": secret,
            },
            timeout=20,
        )
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"Token-Request fehlgeschlagen: {e}") from e
    try:
        payload = resp.json()
    except Exception:
        payload = {}
    if resp.status_code >= 400:
        # invalid_grant => token revoked; client clears it on 401.
        code = 401 if payload.get("error") == "invalid_grant" else 400
        raise HTTPException(status_code=code, detail=payload.get("error_description") or payload.get("error") or "refresh failed")
    access = payload.get("access_token") or ""
    if not access:
        raise HTTPException(status_code=400, detail="Antwort ohne access_token")
    return {"access_token": access, "expires_in": payload.get("expires_in"), "scope": payload.get("scope") or ""}


@app.post("/api/auth/google/verify")
def verify_google_oauth(req: GoogleVerifyRequest):
    try:
        from google.oauth2 import id_token
        from google.auth.transport import requests as google_requests
        import requests as py_requests
        import random
        import errno
        import time

        if not req.token or not req.token.strip():
            raise HTTPException(status_code=400, detail="Leerer Google Token")

        token = req.token.strip()

        def _dns_hint(exc: Exception) -> Optional[str]:
            msg = str(exc).lower()
            if "name or service not known" in msg or "errno -2" in msg or "nodename nor servname" in msg:
                return (
                    "DNS-Auflösung fehlgeschlagen. Prüfe auf dem Backend-Host "
                    "SUPABASE_URL und ausgehende Verbindungen zu googleapis.com."
                )
            return None

        def _fetch_userinfo_with_retry(access_token: str):
            last_exc = None
            for attempt in range(3):
                try:
                    resp = py_requests.get(
                        "https://www.googleapis.com/oauth2/v3/userinfo",
                        headers={"Authorization": f"Bearer {access_token}"},
                        timeout=10
                    )
                    return resp
                except OSError as oe:
                    # Transient socket/resource issue on host side (e.g. Errno 11).
                    if getattr(oe, "errno", None) == errno.EAGAIN and attempt < 2:
                        time.sleep(0.25 * (attempt + 1))
                        last_exc = oe
                        continue
                    raise
                except Exception as ex:
                    if attempt < 2:
                        time.sleep(0.25 * (attempt + 1))
                        last_exc = ex
                        continue
                    raise
            if last_exc:
                raise last_exc

        def _collect_audiences() -> list:
            found = []
            # Built-in Blop OAuth clients (Android + Desktop) so verify works
            # even when Render only has the Web client ID configured.
            defaults = [
                "571766217-5pcb10b1bgdv5g31vjgfvftdudufjc4s.apps.googleusercontent.com",  # Android
                "571766217-omvcb33l9m0kr1bjk9ecdik6gcljpkf6.apps.googleusercontent.com",  # Desktop (legacy)
                "571766217-ruevgp3i4pj9t0imddardh6mnc3rqfah.apps.googleusercontent.com",  # Web / GIS
            ]
            for raw in (
                req.client_id,
                os.environ.get("GOOGLE_CLIENT_ID"),
                os.environ.get("GOOGLE_CLIENT_IDS"),
                os.environ.get("NEXT_PUBLIC_GOOGLE_CLIENT_ID"),
                *defaults,
            ):
                if not raw:
                    continue
                for part in str(raw).split(","):
                    part = part.strip().strip('"').strip("'")
                    # Ignore placeholder from frontend fallback
                    if "BITTE_WEB_CLIENT_ID" in part:
                        continue
                    if part and part not in found:
                        found.append(part)
            return found

        def _audience_matches(tokeninfo_json: dict, allowed: list) -> bool:
            if not allowed:
                return True
            candidates = []
            aud = tokeninfo_json.get("aud")
            azp = tokeninfo_json.get("azp")
            if isinstance(aud, list):
                candidates.extend([str(x) for x in aud if x])
            elif aud:
                candidates.append(str(aud))
            if azp:
                candidates.append(str(azp))
            return any(c in allowed for c in candidates)

        audiences = _collect_audiences()

        # Check if the token is a JWT (id_token) or a plain access_token.
        # JWTs start with 'eyJ'
        if token.startswith("eyJ"):
            idinfo = None
            last_ve = None
            for aud in audiences:
                try:
                    idinfo = id_token.verify_oauth2_token(
                        token, google_requests.Request(), aud
                    )
                    break
                except ValueError as ve:
                    last_ve = ve
                    continue
            if idinfo is None:
                # Last resort: verify signature without audience pin (ops misconfig).
                try:
                    print(
                        "WARNING: Google id_token audience mismatch for all known "
                        "client IDs — verifying without audience pin"
                    )
                    idinfo = id_token.verify_oauth2_token(
                        token, google_requests.Request()
                    )
                except ValueError:
                    if last_ve is not None:
                        raise last_ve
                    raise
        else:
            # Access token path (Qt Desktop often sends access_token, not id_token).
            try:
                tokeninfo_resp = py_requests.get(
                    f"https://oauth2.googleapis.com/tokeninfo?access_token={token}",
                    timeout=10,
                )
            except Exception as net_exc:
                hint = _dns_hint(net_exc)
                if hint:
                    raise HTTPException(status_code=503, detail=hint)
                raise
            if tokeninfo_resp.status_code != 200:
                raise ValueError(
                    f"Google Access Token ungültig (tokeninfo {tokeninfo_resp.status_code})"
                )
            tokeninfo_json = tokeninfo_resp.json() if tokeninfo_resp.content else {}
            if audiences and not _audience_matches(tokeninfo_json, audiences):
                # Don't hard-fail: still accept if userinfo returns a verified email.
                # Audience env on Render is often only the Web client while Desktop/Android differ.
                print(
                    "WARNING: access_token audience not in allow-list; "
                    f"aud={tokeninfo_json.get('aud')!r} azp={tokeninfo_json.get('azp')!r} "
                    f"allowed={audiences!r} — continuing via userinfo"
                )
            resp = _fetch_userinfo_with_retry(token)
            if resp.status_code != 200:
                raise ValueError(f"Invalid Google Access Token. Status: {resp.status_code}, Response: {resp.text}")
            idinfo = resp.json()
        
        email = idinfo.get('email')
        if not email:
            raise HTTPException(status_code=400, detail="Keine Email in Google Token gefunden")

        # Generate a username from the email or use the email
        username = email.split('@')[0]
        name = idinfo.get('name', username)
        
        # Ensure user exists in our DB (lookup by e-mail first)
        try:
            user = AuthManager.get_user_by_email(email)
        except Exception as db_exc:
            hint = _dns_hint(db_exc)
            if hint:
                raise HTTPException(status_code=503, detail=hint)
            raise HTTPException(
                status_code=503,
                detail=f"Datenbank bei Google-Login nicht erreichbar: {db_exc}",
            )
        if not user:
            # Maybe the username from email is taken?
            try:
                existing = AuthManager.get_user(username)
            except Exception as db_exc:
                hint = _dns_hint(db_exc)
                if hint:
                    raise HTTPException(status_code=503, detail=hint)
                raise
            if existing: # Append numeric suffix if username exists
                username = f"{username}_{random.randint(100,999)}"
            
            # Google already verified the address: create the account directly instead
            # of going through Supabase Auth sign_up (confirmation mail + rate limit).
            ok, msg = AuthManager.register_oauth_user(username, email)
            if not ok:
                # If the email already exists, resolve canonical user and continue.
                if "bereits registriert" in str(msg).lower():
                    existing_email_user = AuthManager.get_user_by_email(email)
                    if existing_email_user:
                        username = existing_email_user["username"]
                    else:
                        raise HTTPException(status_code=409, detail=f"Google-Login Konflikt: {msg}")
                else:
                    raise HTTPException(status_code=400, detail=f"Google-Registrierung fehlgeschlagen: {msg}")
        else:
            username = user['username']

        # Ensure we don't accidentally log into admin_ via Google unless they somehow have the admin email
        if username == "admin_":
            raise HTTPException(status_code=403, detail="Google Login für admin_ gesperrt")

        try:
            session_id = AuthManager.create_session(username)
        except RuntimeError as exc:
            raise HTTPException(status_code=503, detail=str(exc))
        user_row = AuthManager.get_user(username) or {}
        return {
            "session_id": session_id,
            "username": username,
            "is_admin": bool(user_row.get("is_admin")),
            "email": user_row.get("email") or email,
        }

    except ValueError as ve:
        raise HTTPException(status_code=400, detail=f"Ungültiges Google Auth Token: {str(ve)}")
    except HTTPException:
        raise
    except Exception as e:
        msg = str(e)
        low = msg.lower()
        if "name or service not known" in low or "errno -2" in low:
            raise HTTPException(
                status_code=503,
                detail=(
                    "DNS-Auflösung fehlgeschlagen. Prüfe auf dem Backend-Host "
                    "SUPABASE_URL und ausgehende Verbindungen zu googleapis.com."
                ),
            )
        raise HTTPException(status_code=500, detail=f"Server Fehler: {msg}")

@app.get("/api/auth/validate")
def validate_session(http_request: Request, session_id: str = ""):
    """Validate session token (query or X-Session-Id header)."""
    sid = (
        (session_id or "").strip()
        or (http_request.headers.get("X-Session-Id") or "").strip()
        or (http_request.query_params.get("session_id") or "").strip()
    )
    username = AuthManager.validate_session(sid) if sid else None
    if username:
        return {"valid": True, "username": username}
    raise HTTPException(status_code=401, detail="Session ungültig oder abgelaufen")

class DeleteAccountRequest(BaseModel):
    username: str
    confirmation: str
    session_id: Optional[str] = None

@app.delete("/api/auth/user")
def delete_account(http_request: Request, request: DeleteAccountRequest):
    """Permanently deletes a user account after confirmation phrase."""
    # 1. Require valid session matching the username
    user = require_session_user(http_request, session_id=request.session_id or None, username=request.username or None)
    # 2. Verify confirmation phrase
    if request.confirmation.strip() != "Konto Löschen":
        raise HTTPException(status_code=400, detail="Bestätigung falsch. Bitte gib 'Konto Löschen' ein.")
    # 3. Delete
    if AuthManager.delete_user(user):
        return {"success": True, "message": "Account gelöscht."}
    raise HTTPException(status_code=500, detail="Fehler beim Löschen.")

# --- ADMIN ENDPOINTS ---
@app.get("/api/admin/users")
def get_all_users(http_request: Request, admin_username: str = "", session_id: str = ""):
    """Get all users (admin only)"""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    user_record = AuthManager.get_user(user)
    if not user_record or not user_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")

    users = AuthManager.get_all_users()
    user_list = []

    for uname, data in users.items():
        if uname == "config":
            continue

        user_list.append({
            "username": uname,
            "xp": data.get("xp", 0),
            "streak": data.get("streak_days", 0),
            "created_at": data.get("created_at", "Unknown"),
            "is_admin": data.get("is_admin", False)
        })

    return user_list

@app.get("/api/admin/leaderboard")
def get_leaderboard(limit: int = 10):
    """Get top users by XP"""
    return AuthManager.get_leaderboard_data(limit)


@app.get("/api/admin/debug/ai-keys")
def admin_debug_ai_keys(
    http_request: Request,
    admin_username: str = "",
    session_id: str = "",
):
    """
    Admin-only: fingerprints of server AI keys (suffix only) for matching
    against Google AI Studio / OpenAI dashboards.
    """
    user = require_session_user(
        http_request,
        session_id=session_id or None,
        username=admin_username or None,
    )
    user_record = AuthManager.get_user(user)
    if not user_record or not user_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return admin_ai_keys_debug_payload()


# --- FOLDER ENDPOINTS ---
@app.get("/api/folders")
def get_folders(http_request: Request, username: str = "", session_id: str = ""):
    """Returns list of root folders for a user."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    return DataManager.list_root_folders(user)


@app.get("/api/folders/tree")
def get_folders_tree(http_request: Request, username: str = "", session_id: str = ""):
    """Nested folder tree for the sidebar file navigator."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    return DataManager.list_folder_tree(user)


@app.get("/api/folders/{folder_id}")
def get_folder_meta(http_request: Request, folder_id: str, username: str = "", session_id: str = ""):
    """Folder display name + ancestors for breadcrumb."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    name = DataManager.get_folder_name(user, folder_id)
    if not name:
        raise HTTPException(status_code=404, detail="Ordner nicht gefunden")
    ancestors = DataManager.get_folder_ancestors(user, folder_id)
    return {"id": folder_id, "name": name, "ancestors": ancestors}

@app.delete("/api/folders/{folder_id}")
def delete_folder(http_request: Request, folder_id: str, username: str = "", session_id: str = ""):
    """Deletes a folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    if DataManager.delete_folder(folder_id, user):
        return {"status": "success", "message": "Ordner gelöscht"}
    raise HTTPException(status_code=404, detail="Ordner nicht gefunden")

@app.put("/api/folders/{folder_id}")
def rename_folder(http_request: Request, folder_id: str, body: RenameFolderRequest, session_id: str = ""):
    """Renames a folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    if DataManager.rename_folder(folder_id, body.name, user):
        return {"status": "success", "folder": body.name}
    raise HTTPException(status_code=404, detail="Ordner nicht gefunden")

class MoveFolderRequest(BaseModel):
    new_parent_id: Optional[str] = None
    username: str

@app.put("/api/folders/{folder_id}/move")
def move_folder(http_request: Request, folder_id: str, body: MoveFolderRequest, session_id: str = ""):
    """Moves a folder to a new parent."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    if DataManager.move_folder(folder_id, body.new_parent_id, user):
        return {"status": "success", "message": "Ordner verschoben"}
    raise HTTPException(status_code=404, detail="Ordner nicht gefunden")


class FolderAiContextRequest(BaseModel):
    username: str
    included_file_ids: Optional[List[str]] = None


@app.get("/api/folders/{folder_id}/material-profile")
def get_folder_material_profile(http_request: Request, folder_id: str, username: str = "", session_id: str = ""):
    """Detect subject/language/task mix from the folder's current AI source materials."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    from material_profile import detect_material_profile
    context, debug_log = _get_folder_context(user, folder_id, configure_ai=False)
    profile = detect_material_profile(context)
    profile["debug"] = debug_log[-8:]
    return profile


@app.get("/api/folders/{folder_id}/ai-context")
def get_folder_ai_context(http_request: Request, folder_id: str, username: str = "", session_id: str = ""):
    """Returns which file IDs are included for AI; null means source materials only (pdf, transcript)."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    ids = DataManager.get_ai_context_file_ids(user, folder_id)
    return {"included_file_ids": ids}


@app.put("/api/folders/{folder_id}/ai-context")
def put_folder_ai_context(http_request: Request, folder_id: str, body: FolderAiContextRequest, session_id: str = ""):
    """Sets AI context IDs. null = default pdf/transcript; [] = none; list = explicit."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    valid_ids = DataManager.list_file_ids(user, folder_id)
    if body.included_file_ids is None:
        if not DataManager.set_ai_context_file_ids(user, folder_id, None):
            raise HTTPException(status_code=404, detail="Ordner nicht gefunden")
        return {"status": "success", "included_file_ids": None}
    if len(body.included_file_ids) == 0:
        if not DataManager.set_ai_context_file_ids(user, folder_id, []):
            raise HTTPException(status_code=404, detail="Ordner nicht gefunden")
        return {"status": "success", "included_file_ids": []}
    # Soft-validate: drop unknown/stale IDs instead of 400 (race after new AI files).
    valid_str = {str(x) for x in valid_ids if x is not None}
    kept: List[str] = []
    dropped: List[str] = []
    for fid in body.included_file_ids:
        s = str(fid).strip()
        if not s:
            continue
        if s in valid_str:
            kept.append(s)
        else:
            dropped.append(s)
    if dropped:
        print(f"put_folder_ai_context: dropping unknown ids {dropped}")
    if not DataManager.set_ai_context_file_ids(user, folder_id, kept):
        raise HTTPException(status_code=404, detail="Ordner nicht gefunden")
    return {"status": "success", "included_file_ids": kept}


@app.post("/api/folders")
def create_folder(http_request: Request, folder: FolderCreate, session_id: str = ""):
    """Creates a new folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=folder.username or None)
    try:
        created = DataManager.create_folder(folder.name, user)
        return {"status": "success", "folder": created}
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))

class SubfolderCreate(BaseModel):
    name: str
    username: str

@app.post("/api/folders/{parent_id}/subfolders")
def create_subfolder(http_request: Request, parent_id: str, body: SubfolderCreate, session_id: str = ""):
    """Creates a subfolder inside a parent folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        subfolder = DataManager.create_subfolder(body.name, user, parent_id)
        return {"status": "success", "subfolder": subfolder}
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))

@app.get("/api/folders/{parent_id}/subfolders")
def get_subfolders(http_request: Request, parent_id: str, username: str = "", session_id: str = ""):
    """Returns subfolders inside a parent folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    return DataManager.list_subfolders(user, parent_id)

# --- FILE ENDPOINTS ---
class FileUpdateRequest(BaseModel):
    username: str
    folder_id: str
    file_id: str
    content: Any


class RenameFileRequest(BaseModel):
    username: str
    name: str


def _is_valid_flashcards_payload(content: Any) -> bool:
    if not isinstance(content, list):
        return False
    for row in content:
        if not isinstance(row, dict):
            return False
        if "front" not in row or "back" not in row:
            return False
        if row.get("front") is None or row.get("back") is None:
            return False
        if not isinstance(row.get("front"), str) or not isinstance(row.get("back"), str):
            return False
    return True

@app.put("/api/files/update")
def update_file(http_request: Request, request: FileUpdateRequest, session_id: str = ""):
    """Updates the content of an existing file."""
    user = require_session_user(http_request, session_id=session_id or None, username=request.username or None)
    if isinstance(request.content, list) and not _is_valid_flashcards_payload(request.content):
        raise HTTPException(status_code=400, detail="Ungültiges Flashcard-Format: erwartet Liste mit {front, back}.")
    if DataManager.update_file_content(user, request.folder_id, request.file_id, request.content):
        return {"status": "success", "message": "Datei gespeichert"}
    raise HTTPException(status_code=500, detail="Fehler beim Speichern der Datei")

@app.put("/api/files/{folder_id}/{file_id}/rename")
def rename_file(http_request: Request, folder_id: str, file_id: str, body: RenameFileRequest, session_id: str = ""):
    """Renames a generic file."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    if DataManager.rename_file(user, folder_id, file_id, body.name):
        return {"status": "success", "file": body.name}
    raise HTTPException(status_code=404, detail="Datei nicht gefunden oder Format (z.B. PDF) nicht unterstützt.")

class MoveFileRequest(BaseModel):
    target_folder_id: str
    username: str

class CopyFileRequest(BaseModel):
    target_folder_id: str
    username: str
    new_name: Optional[str] = None

@app.put("/api/files/{folder_id}/{file_id}/move")
def move_file(http_request: Request, folder_id: str, file_id: str, body: MoveFileRequest, session_id: str = ""):
    """Moves a file to a different folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    if DataManager.move_file(user, folder_id, file_id, body.target_folder_id):
        return {"status": "success", "message": "Datei verschoben"}
    raise HTTPException(status_code=404, detail="Fehler beim Verschieben der Datei")


class ArchiveFileRequest(BaseModel):
    username: str
    archived: bool = True


@app.put("/api/files/{folder_id}/{file_id}/archive")
def archive_file(http_request: Request, folder_id: str, file_id: str, body: ArchiveFileRequest, session_id: str = ""):
    """Soft-archive or restore a file (hidden from default KI sources / active tabs)."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    if not DataManager.set_file_archived(user, folder_id, file_id, bool(body.archived)):
        raise HTTPException(status_code=404, detail="Datei nicht gefunden")
    # Drop archived files from explicit AI context selection.
    if body.archived:
        ids = DataManager.get_ai_context_file_ids(user, folder_id)
        if ids is not None and file_id in ids:
            next_ids = [x for x in ids if x != file_id]
            DataManager.set_ai_context_file_ids(user, folder_id, next_ids)
    return {"status": "success", "archived": bool(body.archived)}

@app.post("/api/files/{file_id}/copy")
def copy_file(http_request: Request, file_id: str, body: CopyFileRequest, session_id: str = ""):
    """Copies a file to target folder, including storage object when needed."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        copied = DataManager.copy_file_to_folder(
            username=user,
            file_id=file_id,
            target_folder_id=body.target_folder_id,
            new_name=body.new_name,
        )
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Datei konnte nicht kopiert werden: {str(e)}")
    if not copied:
        raise HTTPException(status_code=404, detail="Datei nicht gefunden oder keine Berechtigung.")
    return {"status": "success", "file": copied}

@app.delete("/api/files/{file_id}")
def delete_file(http_request: Request, file_id: str, username: str = "", folder_id: str = "", session_id: str = ""):
    """Deletes a file from a folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    if DataManager.delete_file(user, folder_id, file_id):
        return {"status": "success", "message": "Datei gelöscht"}
    raise HTTPException(status_code=404, detail="Fehler beim Löschen der Datei")

# --- UPLOAD & AI ENDPOINTS ---

class UserModelPreferenceRequest(BaseModel):
    username: str
    preferred_model: str = ""

@app.get("/api/user/{username}")
def get_user_info(http_request: Request, username: str, session_id: str = ""):
    """Returns user profile info including tokens and subscription tier."""
    user_from_session = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        user = AuthManager.get_user(user_from_session)
    except Exception as exc:
        print(f"get_user_info failed for {user_from_session}: {exc!r}")
        raise HTTPException(status_code=503, detail="Benutzerprofil vorübergehend nicht erreichbar.")
    if not user:
        # Distinguish "DB blip / query failure" (None after error) from missing row.
        # A second lightweight probe avoids turning transient DB issues into 404/logout loops.
        try:
            probe = AuthManager._get_db()
            if probe:
                exists = probe.table("users").select("username").eq("username", user_from_session).limit(1).execute()
                if not exists.data:
                    raise HTTPException(status_code=404, detail="User not found")
        except HTTPException:
            raise
        except Exception as exc:
            print(f"get_user_info probe failed for {user_from_session}: {exc!r}")
        raise HTTPException(status_code=503, detail="Benutzerprofil vorübergehend nicht erreichbar.")

    # Prefer subscriptions table as source of truth when users.subscription_tier lags.
    tier = user.get("subscription_tier", "free") or "free"
    try:
        sub = SubscriptionManager.get_user_subscription(user_from_session)
        if sub.get("tier"):
            tier = sub.get("tier")
    except Exception:
        pass

    # Standardize output, default to "free" and set admin tokens to infinity visually
    tokens = user.get("tokens", 0)
    if user.get("is_admin", False):
        tokens = 999999

    return {
        "username": user.get("username"),
        "email": user.get("email", ""),
        "tokens": tokens,
        "subscription_tier": tier,
        "preferred_model": user.get("preferred_model", ""),
        "xp": user.get("xp", 0),
        "streak_days": user.get("streak_days", 0) or 0,
        "daily_xp": user.get("daily_xp", 0) or 0,
        "last_active_date": user.get("last_active_date"),
        "is_admin": user.get("is_admin", False)
    }

class XpAwardRequest(BaseModel):
    username: str = ""
    amount: int
    reason: str = ""


@app.get("/api/me")
def get_me(http_request: Request, username: str = "", session_id: str = ""):
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    row = AuthManager.get_user(user)
    if not row:
        raise HTTPException(status_code=404, detail="User not found")
    return {
        "username": row.get("username"),
        "xp": int(row.get("xp") or 0),
        "streak_days": int(row.get("streak_days") or 0),
        "daily_xp": int(row.get("daily_xp") or 0),
        "last_active_date": row.get("last_active_date"),
    }


@app.post("/api/me/xp")
def award_me_xp(http_request: Request, body: XpAwardRequest, session_id: str = ""):
    user = require_session_user(
        http_request,
        session_id=session_id or None,
        username=body.username or None,
    )
    amount = max(0, min(500, int(body.amount or 0)))
    new_xp = AuthManager.add_xp(user, amount)
    row = AuthManager.get_user(user) or {}
    return {
        "xp": int(new_xp or row.get("xp") or 0),
        "streak_days": int(row.get("streak_days") or 0),
        "daily_xp": int(row.get("daily_xp") or 0),
        "reason": body.reason or "",
    }


@app.put("/api/user/model-preference")
def update_user_model_preference(body: UserModelPreferenceRequest):
    user = AuthManager.get_user(body.username)
    if not user:
        raise HTTPException(status_code=404, detail="User not found")
    ok = AuthManager.set_preferred_model(body.username, body.preferred_model)
    if not ok:
        raise HTTPException(status_code=500, detail="Model preference could not be saved")
    return {"status": "success", "preferred_model": (body.preferred_model or "").strip()}

MODEL_TOKEN_RATES_PER_1K = {
    "claude-sonnet-5.5": {"in": 9.0, "out": 20.0},
    "gpt-6.1-sol": {"in": 9.0, "out": 20.0},
    "gemini-3.8-flash": {"in": 3.5, "out": 6.0},
    "gemini-3.7-flash": {"in": 3.5, "out": 6.0},
    "gemini-3.6-flash": {"in": 3.5, "out": 6.0},
    "gemini-3.5-flash": {"in": 1.4, "out": 4.0},
    "gemini-3.5-flash-lite": {"in": 0.8, "out": 2.2},
    "gemini-3.1-pro": {"in": 11.0, "out": 25.0},
    "gemini-3-flash": {"in": 2.3, "out": 4.8},
    "gemini-2.5-pro": {"in": 7.0, "out": 21.0},
    "gemini-2.0-pro-exp": {"in": 5.0, "out": 12.0},
    "gemini-1.5-pro": {"in": 3.5, "out": 10.0},
    "gemini-2.5-flash": {"in": 1.4, "out": 4.0},  # aliased → 3.5-flash
    "gemini-2.0-flash": {"in": 1.4, "out": 4.0},
    "gemini-1.5-flash": {"in": 1.0, "out": 3.0},
    "gemini-2.5-flash-lite": {"in": 0.7, "out": 2.0},
    "gemini-2.0-flash-lite": {"in": 0.7, "out": 2.0},
    "gemini-1.5-flash-8b": {"in": 0.6, "out": 1.5},
    "gemini-pro": {"in": 2.0, "out": 5.0},
}

FEATURE_MULTIPLIER = {
    "plan": 1.3,
    "quiz": 1.0,
    "flashcards": 1.1,
    "summary": 1.0,
    "elaboration": 1.4,
    "elaboration_refine": 1.2,
    "repetition": 1.5,
    "task_help": 0.7,
    "chat": 0.6,
    "document_chat": 0.8,
    "selection_edit": 0.7,
    "audio_transcribe": 1.0,
    "image_to_text": 1.0,
    "podcast": 1.2,
    "learning_video": 1.4,
    "smart_learning": 1.5,
    "assistant": 0.6,
}

def ensure_minimum_tokens(username: str, reserve: int = 1):
    tokens = AuthManager.get_tokens(username)
    if tokens < reserve:
        raise HTTPException(status_code=402, detail=f"Nicht genügend Tokens. Du hast {tokens}, mindestens {reserve} werden benötigt.")
    return tokens


AI_USER_UNAVAILABLE_MSG = (
    "Die KI ist gerade nicht verfügbar. Bitte versuche es später erneut."
)

# Known upstream failures → admin fix links (never shown to normal users).
_AI_FIX_GEMINI = {
    "url": "https://aistudio.google.com/app/apikey",
    "label": "Google AI Studio öffnen (API-Key / Credits)",
}
_AI_FIX_GEMINI_BILLING = {
    "url": "https://ai.studio/projects",
    "label": "AI Studio Projects / Billing öffnen",
}
_AI_FIX_OPENAI = {
    "url": "https://platform.openai.com/settings/organization/billing",
    "label": "OpenAI Billing öffnen",
}
_AI_FIX_OPENROUTER = {
    "url": "https://openrouter.ai/settings/credits",
    "label": "OpenRouter Credits öffnen",
}
_AI_FIX_OPENROUTER_KEYS = {
    "url": "https://openrouter.ai/keys",
    "label": "OpenRouter API-Keys öffnen",
}


def _api_key_fingerprint(env_name: str) -> Dict[str, Any]:
    """Safe fingerprint for admins: never returns the full secret."""
    raw = (os.environ.get(env_name) or "").strip()
    if not raw:
        return {
            "env": env_name,
            "configured": False,
            "suffix": None,
            "length": 0,
            "prefix": None,
        }
    suffix = raw[-4:] if len(raw) >= 4 else raw
    prefix = raw[:4] if len(raw) >= 8 else None
    return {
        "env": env_name,
        "configured": True,
        "suffix": suffix,
        "length": len(raw),
        "prefix": prefix,
        "display": f"…{suffix}",
    }


def admin_ai_keys_debug_payload() -> Dict[str, Any]:
    """Admin-only summary of which AI provider keys the server is using."""
    openrouter = _api_key_fingerprint("OPENROUTER_API_KEY")
    google = _api_key_fingerprint("GOOGLE_API_KEY")
    openai = _api_key_fingerprint("OPENAI_API_KEY")
    return {
        "openrouter_api_key": openrouter,
        "google_api_key": google,
        "openai_api_key": openai,
        "compare_hint": (
            "In OpenRouter die letzten 4 Zeichen des Keys mit "
            f"OPENROUTER_API_KEY={openrouter.get('display') or 'nicht gesetzt'} vergleichen. "
            "OPENAI_API_KEY bleibt für Sprachausgabe (Podcast/Video)."
        ),
        "fix_urls": {
            "openrouter_keys": "https://openrouter.ai/keys",
            "openrouter_credits": "https://openrouter.ai/settings/credits",
            "ai_studio_keys": "https://aistudio.google.com/app/apikey",
            "ai_studio_billing": "https://ai.studio/projects",
            "openai_billing": "https://platform.openai.com/settings/organization/billing",
        },
    }


def _user_is_admin(username: Optional[str] = None) -> bool:
    if not username:
        return False
    uname = str(username).strip()
    if uname == "admin_":
        return True
    try:
        row = AuthManager.get_user(uname)
        return bool(row and row.get("is_admin"))
    except Exception as exc:
        print(f"_user_is_admin failed for {uname!r}: {exc!r}")
        return False


def _classify_ai_provider_error(exc=None) -> Dict[str, Any]:
    msg = str(exc or "")
    low = msg.lower()
    kind = "generic"
    fix = None
    if "openrouter" in low and (
        "402" in msg
        or "credit" in low
        or "insufficient" in low
        or "billing" in low
        or "payment" in low
    ):
        kind = "openrouter_billing"
        fix = _AI_FIX_OPENROUTER
    elif "openrouter" in low and (
        "401" in msg or "api key" in low or "unauthorized" in low or "no_api_key" in low
    ):
        kind = "api_key"
        fix = _AI_FIX_OPENROUTER_KEYS
    elif (
        "credits are depleted" in low
        or "prepayment" in low
        or ("429" in msg and ("gemini" in low or "google" in low or "generativelanguage" in low))
        or ("billing" in low and ("gemini" in low or "google" in low or "ai studio" in low))
    ):
        kind = "gemini_billing"
        fix = _AI_FIX_GEMINI_BILLING
    elif (
        "resource_exhausted" in low
        or "quota" in low
        or "rate limit" in low
        or "exceeded your current quota" in low
        or "429" in msg
    ):
        kind = "provider_quota"
        if "openai" in low:
            fix = _AI_FIX_OPENAI
        elif "openrouter" in low:
            fix = _AI_FIX_OPENROUTER
        else:
            fix = _AI_FIX_GEMINI_BILLING
    elif "openai" in low and ("insufficient" in low or "billing" in low):
        kind = "openai_billing"
        fix = _AI_FIX_OPENAI
    elif (
        "api_key" in low
        or "api key" in low
        or "no_api_key" in low
        or "invalid api key" in low
        or "api key not valid" in low
    ):
        kind = "api_key"
        if "openai" in low:
            fix = _AI_FIX_OPENAI
        elif "openrouter" in low:
            fix = _AI_FIX_OPENROUTER_KEYS
        else:
            fix = _AI_FIX_GEMINI
    return {
        "kind": kind,
        "raw": msg[:2500],
        "fix_url": (fix or {}).get("url"),
        "fix_label": (fix or {}).get("label"),
    }


def format_ai_provider_detail(exc=None, username: Optional[str] = None):
    """
    Normal users: neutral string.
    Admins: structured dict with raw debug text + optional fix link + key suffix.
    """
    info = _classify_ai_provider_error(exc)
    if not _user_is_admin(username):
        return AI_USER_UNAVAILABLE_MSG
    openrouter_fp = _api_key_fingerprint("OPENROUTER_API_KEY")
    google_fp = _api_key_fingerprint("GOOGLE_API_KEY")
    openai_fp = _api_key_fingerprint("OPENAI_API_KEY")
    debug_text = info["raw"] or AI_USER_UNAVAILABLE_MSG
    key_line = (
        f"Server-Keys: OPENROUTER_API_KEY={openrouter_fp.get('display') or 'fehlt'}"
        f" · OPENAI_API_KEY={openai_fp.get('display') or 'fehlt'}"
        f" · GOOGLE_API_KEY={google_fp.get('display') or 'fehlt'}"
    )
    return {
        "message": AI_USER_UNAVAILABLE_MSG,
        "admin_debug": True,
        "kind": info["kind"],
        "debug": f"{debug_text}\n{key_line}",
        "fix_url": info.get("fix_url"),
        "fix_label": info.get("fix_label"),
        "openrouter_api_key_suffix": openrouter_fp.get("suffix"),
        "google_api_key_suffix": google_fp.get("suffix"),
        "openai_api_key_suffix": openai_fp.get("suffix"),
    }


def sanitize_ai_provider_detail(exc=None, username: Optional[str] = None) -> str:
    """String form for job workers / SSE (admins get debug + fix URL inline)."""
    detail = format_ai_provider_detail(exc, username=username)
    if isinstance(detail, str):
        return detail
    parts = [str(detail.get("debug") or detail.get("message") or AI_USER_UNAVAILABLE_MSG)]
    if detail.get("fix_url"):
        parts.append(f"{detail.get('fix_label') or 'Fix'}: {detail['fix_url']}")
    return "\n".join(parts)



def ai_detail_to_string(detail, username: Optional[str] = None) -> str:
    """Flatten HTTPException detail (str or admin dict) for job storage / toasts."""
    if isinstance(detail, dict) and detail.get("admin_debug"):
        parts = [str(detail.get("debug") or detail.get("message") or AI_USER_UNAVAILABLE_MSG)]
        if detail.get("fix_url"):
            parts.append(f"{detail.get('fix_label') or 'Fix'}: {detail['fix_url']}")
        return "\n".join(parts)
    if isinstance(detail, str):
        return detail
    return sanitize_ai_provider_detail(detail, username=username)


def raise_for_ai_provider_error(
    exc: Exception,
    prefix: str = "KI-Fehler",
    username: Optional[str] = None,
) -> None:
    """Map Gemini/provider failures to 503; admins see raw debug + fix links."""
    print(f"{prefix}: {exc!r}")
    raise HTTPException(
        status_code=503,
        detail=format_ai_provider_detail(exc, username=username),
    )

def resolve_model_preference(username: str, request_model: Optional[str]) -> Optional[str]:
    """
    Resolve per-request model preference.
    Auto modes (empty / auto / auto:efficient / auto:quality) are returned as-is
    so route_model can pick; fixed models are returned verbatim.
    Also refreshes Study-token balance for cost-aware auto routing.
    """
    uname = (username or "").strip()
    if uname:
        try:
            set_tokens_remaining(AuthManager.get_tokens(uname))
        except Exception:
            set_tokens_remaining(None)
    requested = (request_model or "").strip()
    if requested:
        if is_auto_model_preference(requested):
            return requested if requested else None
        return requested
    stored = (AuthManager.get_preferred_model(uname) or "").strip() if uname else ""
    if not stored or is_auto_model_preference(stored):
        return stored or None
    return stored

def _rates_for_model(model_name: str):
    return openrouter_catalog.rates_for_internal_model(
        (model_name or "").strip(),
        known_rates=MODEL_TOKEN_RATES_PER_1K,
    )

def deduct_tokens_by_usage(username: str, feature_key: str, used_model: str, usage: dict):
    usage = usage or {}
    prompt_tokens = int(usage.get("prompt_tokens", 0) or 0)
    output_tokens = int(usage.get("output_tokens", 0) or 0)
    total_tokens = int(usage.get("total_tokens", 0) or 0)
    usage_estimated = False
    if prompt_tokens <= 0 and output_tokens <= 0:
        usage_estimated = True
        # conservative fallback when provider usage is absent
        total_tokens = total_tokens or 700
        prompt_tokens = int(total_tokens * 0.5)
        output_tokens = total_tokens - prompt_tokens
    rates = _rates_for_model(used_model)
    multiplier = float(FEATURE_MULTIPLIER.get(feature_key, 1.0))
    raw_cost = ((prompt_tokens / 1000.0) * rates["in"] + (output_tokens / 1000.0) * rates["out"]) * multiplier
    tokens_charged = max(1, int(round(raw_cost)))
    before = AuthManager.get_tokens(username)
    if before < tokens_charged:
        raise HTTPException(status_code=402, detail=f"Nicht genügend Tokens. Benötigt: {tokens_charged}, verfügbar: {before}.")
    ok = AuthManager.deduct_tokens(username, tokens_charged)
    if not ok:
        raise HTTPException(status_code=500, detail="Token-Abzug fehlgeschlagen.")
    remaining = AuthManager.get_tokens(username)
    return {
        "tokens_charged": tokens_charged,
        "remaining_tokens": remaining,
        "usage_estimated": usage_estimated,
    }

def subscription_tier_for_user(username: Optional[str]) -> str:
    """Resolve subscription tier for adaptive model routing."""
    uname = (username or "").strip()
    if not uname:
        return "free"
    try:
        user = AuthManager.get_user(uname)
        if not user:
            return "free"
        tier = user.get("subscription_tier", "free") or "free"
        try:
            sub = SubscriptionManager.get_user_subscription(uname)
            if sub.get("tier"):
                tier = sub.get("tier")
        except Exception:
            pass
        return str(tier).strip().lower() or "free"
    except Exception as exc:
        print(f"subscription_tier_for_user failed for {uname!r}: {exc!r}")
        return "free"


def _configure_genai(username: str = None):
    """Points text models at OpenRouter and sets per-request routing tier."""
    env_key = (os.environ.get("OPENROUTER_API_KEY") or "").strip()

    if not env_key:
        raise HTTPException(status_code=503, detail=AI_USER_UNAVAILABLE_MSG)

    genai.configure(api_key=env_key)
    uname = (username or "").strip()
    set_routing_tier(subscription_tier_for_user(uname) if uname else "free")
    if uname:
        try:
            set_tokens_remaining(AuthManager.get_tokens(uname))
        except Exception:
            set_tokens_remaining(None)
    else:
        set_tokens_remaining(None)
    return env_key


@app.get("/api/ai/models")
def list_ai_models():
    """Public OpenRouter catalog with study-token rates (cached)."""
    try:
        models = openrouter_catalog.get_catalog_for_ui()
        return {"models": models}
    except Exception as exc:
        print(f"list_ai_models failed: {exc!r}")
        return {"models": []}


class AssistantCompleteRequest(BaseModel):
    system: str = ""
    user: str
    model: str = "openai/gpt-4o-mini"
    temperature: Optional[float] = 0


@app.post("/api/assistant/complete")
def assistant_complete(http_request: Request, body: AssistantCompleteRequest):
    """Assistent spricht über das Study-Konto. Der OpenRouter-Schlüssel bleibt auf dem Server."""
    user = require_session_user(http_request)
    prompt = (body.user or "").strip()
    system = (body.system or "").strip()
    if not prompt:
        raise HTTPException(status_code=400, detail="Leere Anfrage")
    if len(prompt) > 8000 or len(system) > 8000:
        raise HTTPException(status_code=400, detail="Anfrage ist zu lang")
    ensure_minimum_tokens(user, 1)
    key = (os.environ.get("OPENROUTER_API_KEY_FOR_ASSISTENT") or "").strip()
    if not key:
        raise HTTPException(status_code=503, detail=AI_USER_UNAVAILABLE_MSG)
    model = (body.model or "openai/gpt-4o-mini").strip()[:120] or "openai/gpt-4o-mini"
    payload = {
        "model": model,
        "messages": [
            {"role": "system", "content": system},
            {"role": "user", "content": prompt},
        ],
    }
    if body.temperature is not None:
        payload["temperature"] = body.temperature
    try:
        resp = requests.post(
            "https://openrouter.ai/api/v1/chat/completions",
            headers={
                "Authorization": f"Bearer {key}",
                "Content-Type": "application/json",
                "HTTP-Referer": "https://www.blop-study.com",
                "X-Title": "Blop Assistent",
            },
            json=payload,
            timeout=45,
        )
    except requests.RequestException:
        raise HTTPException(status_code=503, detail=AI_USER_UNAVAILABLE_MSG)
    if resp.status_code >= 400:
        raise HTTPException(status_code=503, detail=AI_USER_UNAVAILABLE_MSG)
    data = resp.json() if resp.content else {}
    choices = data.get("choices") or []
    content = ""
    if choices:
        content = ((choices[0].get("message") or {}).get("content") or "").strip()
    if not content:
        raise HTTPException(status_code=503, detail=AI_USER_UNAVAILABLE_MSG)
    charged = deduct_tokens_by_usage(user, "assistant", model, data.get("usage") or {})
    return {"content": content, **charged}


@app.post("/api/files/upload")
async def upload_file(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    session_id: str = "",
    file: UploadFile = File(...)
):
    """Uploads a file (PDF) to the folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        # Determine file type
        if file.filename.lower().endswith('.pdf'):
            content = await file.read()
            saved_name = DataManager.save_pdf(content, file.filename, user, folder_id)
            return {"status": "success", "filename": saved_name}
        else:
            raise HTTPException(status_code=400, detail="Nur PDFs werden aktuell unterstützt.")
    except HTTPException:
        raise
    except Exception as e:
        print(f"Upload Error: {e}")
        raise HTTPException(status_code=500, detail=str(e))

@app.post("/api/files/youtube")
def import_youtube(http_request: Request, username: str = "", folder_id: str = "", session_id: str = "", url: str = Body(..., embed=True)):
    """Imports a YouTube video transcript."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        import youtube_transcript_api
        
        # Extract Video ID
        video_id = ""
        if "v=" in url:
            video_id = url.split("v=")[1].split("&")[0]
        elif "youtu.be/" in url:
            video_id = url.split("youtu.be/")[1].split("?")[0]
            
        if not video_id:
            raise HTTPException(status_code=400, detail="Ungültige YouTube URL")
            
        # Get Transcript
        transcript_list = youtube_transcript_api.YouTubeTranscriptApi.get_transcript(video_id, languages=['de', 'en'])
        transcript_text = " ".join([t['text'] for t in transcript_list])
        
        # Get Video Title (Mock or requires API Key, using generic for now)
        video_title = f"YouTube: {video_id}"
        
        # Save as text file/transcript
        DataManager.save_transcript(video_title, transcript_text, user, folder_id)
        
        return {"status": "success", "message": "Transkript importiert"}
        
    except HTTPException:
        raise
    except Exception as e:
        print(f"YouTube Error: {e}")
        raise HTTPException(status_code=500, detail=f"Fehler beim Import: {str(e)}")

class DocumentRequest(BaseModel):
    title: str
    content: str = ""
    
@app.post("/api/files/document")
def create_document(http_request: Request, username: str = "", folder_id: str = "", session_id: str = "", request: DocumentRequest = None):
    """Creates a new custom text document."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        if not request or not str(request.title or "").strip():
             raise HTTPException(status_code=400, detail="Titel darf nicht leer sein.")
        if request.content is None:
             raise HTTPException(status_code=400, detail="Inhalt fehlt.")
             
        created = DataManager.save_transcript(
            request.title.strip(),
            request.content,
            user,
            folder_id,
            file_type="summary",
        )
        if not created:
            raise HTTPException(status_code=500, detail="Dokument konnte nicht gespeichert werden.")
        created["username"] = user
        created["folder_id"] = str(folder_id)
        created["archived"] = False
        return {"status": "success", "message": "Dokument erstellt", "file": created}
        
    except HTTPException:
        raise
    except Exception as e:
        print(f"Create Document Error: {e}")
        raise HTTPException(status_code=500, detail=f"Fehler beim Erstellen: {str(e)}")


@app.post("/api/files/audio")
async def upload_audio(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    session_id: str = "",
    file: UploadFile = File(...)
):
    """Uploads an audio file, transcribes it via Gemini, and saves the text."""
    from ai_service import AIService
    import tempfile
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        if not file.filename.lower().endswith(('.webm', '.wav', '.mp3', '.m4a')):
             raise HTTPException(status_code=400, detail="Nur unterstützte Audioformate (.webm, .wav, .mp3, .m4a)")

        SubscriptionManager.ensure_feature(user, "audio_transcribe")
        ensure_minimum_tokens(user, 1)
        _configure_genai(user)
        model_pref = resolve_model_preference(user, None)
        
        # Read the file content
        content = await file.read()
        
        # Save audio temporarily for Gemini
        with tempfile.NamedTemporaryFile(delete=False, suffix=Path(file.filename).suffix) as temp_audio:
            temp_audio.write(content)
            temp_audio_path = temp_audio.name
            
        try:
            # Transcribe via Gemini
            transcribe_result = AIService.transcribe_audio(temp_audio_path, model_preference=model_pref, return_meta=True)
            result_dict = transcribe_result["data"]
            
            transcript_text = result_dict.get("content", "")
            audio_title = result_dict.get("title", f"Audio Notiz {datetime.now().strftime('%d.%m.%Y %H:%M')}")
            
            # Persist original audio securely for downloading
            safe_filename = f"audio_{int(datetime.now().timestamp())}{Path(file.filename).suffix}"
            DataManager.save_audio(content, safe_filename, user, folder_id)

            # Save the transcript, linking it to the audio file if needed
            # We add a hidden markdown link or metadata so the frontend knows there's a file
            transcript_text = f"<!-- AUDIO_FILE:{safe_filename} -->\n{transcript_text}"
            
            DataManager.save_transcript(audio_title, transcript_text, user, folder_id)
            
            charge = deduct_tokens_by_usage(
                username,
                "audio_transcribe",
                transcribe_result.get("used_model", model_pref or ""),
                transcribe_result.get("usage"),
            )
            return {
                "status": "success",
                "message": "Audio transkribiert und als Notiz gespeichert",
                "used_model": transcribe_result.get("used_model", model_pref or ""),
                "usage": transcribe_result.get("usage", {}),
                **charge,
            }
        finally:
             if os.path.exists(temp_audio_path):
                 os.remove(temp_audio_path)
                 
    except HTTPException:
        raise
    except Exception as e:
        print(f"Audio Upload Error: {e}")
        raise_for_ai_provider_error(e, prefix="Audio-Verarbeitung", username=username)

@app.post("/api/files/image")
async def upload_image(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    session_id: str = "",
    file: UploadFile = File(...)
):
    """Stores an image in the folder. No AI step."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    filename = file.filename or "bild.jpg"
    lower = filename.lower()
    content_types = {
        ".jpg": "image/jpeg",
        ".jpeg": "image/jpeg",
        ".png": "image/png",
        ".webp": "image/webp",
        ".gif": "image/gif",
    }
    suffix = next((ext for ext in content_types if lower.endswith(ext)), "")
    if not suffix:
        raise HTTPException(status_code=400, detail="Nur JPG, PNG, WEBP oder GIF.")
    if not folder_id:
        raise HTTPException(status_code=400, detail="Ordner fehlt.")
    content = await file.read()
    if not content:
        raise HTTPException(status_code=400, detail="Die Bilddatei ist leer.")
    if len(content) > 15 * 1024 * 1024:
        raise HTTPException(status_code=400, detail="Bilder dürfen höchstens 15 MB groß sein.")
    try:
        saved = DataManager.save_image(content, filename, user, folder_id, content_types[suffix])
        return {"status": "success", "file": saved}
    except Exception as e:
        print(f"Image Upload Error: {e}")
        raise HTTPException(status_code=500, detail="Bild konnte nicht gespeichert werden.")

@app.get("/api/files/signed-media-url")
def signed_media_url(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    file_id: str = "",
    kind: str = "",
    expires_in: int = 3600,
    session_id: str = "",
):
    """Kurzlebige Supabase-URL für Video/Audio — Wiedergabe umgeht Vercel-Rewrite (große MP4)."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    ttl = max(60, min(int(expires_in), 7200))
    url = DataManager.create_signed_media_url(
        user, folder_id, file_id, kind, expires_in=ttl
    )
    if not url:
        raise HTTPException(
            status_code=404,
            detail=(
                "Signierte Medien-URL konnte nicht erstellt werden. "
                "Auf Render optional SUPABASE_SERVICE_ROLE_KEY setzen (Storage Sign-API)."
            ),
        )
    return {"url": url, "expires_in": ttl}


@app.get("/api/files/download_audio")
def download_audio(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    filename: str = "",
    file_id: Optional[str] = None,
    session_id: str = "",
):
    """Streams an audio file (MP3); use file_id after renames — DB file_url stays correct."""
    from fastapi.responses import Response
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        if not file_id and not (filename or "").strip():
            raise HTTPException(status_code=400, detail="file_id oder filename erforderlich")
        audio_bytes, download_name = DataManager.get_audio_bytes(
            filename or "", user, folder_id, file_id=file_id
        )
        if not audio_bytes:
            raise HTTPException(status_code=404, detail="Audiodatei nicht gefunden")
        safe_name = (download_name or "audio.mp3").replace('"', "")
        return Response(
            content=audio_bytes,
            media_type="audio/mpeg",
            headers={
                "Content-Disposition": f'inline; filename="{safe_name}"',
                "Cache-Control": "no-store",
            },
        )
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Audio-Download fehlgeschlagen: {str(e)}")


@app.get("/api/files/download_video")
def download_video(
    request: Request,
    username: str = "",
    folder_id: str = "",
    filename: str = "",
    file_id: Optional[str] = None,
    session_id: str = "",
):
    """Streams an MP4 learning video from storage (Range requests for browser players)."""
    user = require_session_user(request, session_id=session_id or None, username=username or None)

    from fastapi.responses import Response
    try:
        video_bytes, download_name = DataManager.get_video_bytes(filename, user, folder_id, file_id=file_id)
        if not video_bytes:
            raise HTTPException(status_code=404, detail="Video nicht gefunden")
        safe_name = (download_name or "video.mp4").replace('"', "")
        total = len(video_bytes)
        if total == 0:
            raise HTTPException(status_code=404, detail="Video-Datei ist leer")
        headers_base = {
            "Content-Disposition": f'inline; filename="{safe_name}"',
            "Accept-Ranges": "bytes",
            "Cache-Control": "no-store",
        }
        range_header = (request.headers.get("range") or request.headers.get("Range") or "").strip()
        if range_header.startswith("bytes="):
            try:
                spec = range_header[6:].strip()
                start_s, end_s = spec.split("-", 1)
                if not start_s and end_s:
                    n = int(end_s)
                    start = max(0, total - n)
                    end = total - 1
                else:
                    start = int(start_s) if start_s else 0
                    end = int(end_s) if end_s else total - 1
                start = max(0, min(start, total - 1))
                end = max(start, min(end, total - 1))
                chunk = video_bytes[start : end + 1]
                return Response(
                    content=chunk,
                    status_code=206,
                    media_type="video/mp4",
                    headers={
                        **headers_base,
                        "Content-Range": f"bytes {start}-{end}/{total}",
                        "Content-Length": str(len(chunk)),
                    },
                )
            except (ValueError, TypeError):
                pass
        return Response(
            content=video_bytes,
            media_type="video/mp4",
            headers={**headers_base, "Content-Length": str(total)},
        )
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Video-Download fehlgeschlagen: {str(e)}")


@app.get("/api/files/download_pdf")
def download_pdf(http_request: Request, username: str = "", folder_id: str = "",
                 filename: str = "", file_id: Optional[str] = None, session_id: str = ""):
    """Downloads or displays a PDF file."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)

    from fastapi.responses import Response
    try:
        pdf_bytes, download_name = DataManager.get_pdf_bytes(filename, user, folder_id, file_id=file_id)
        if not pdf_bytes:
            raise HTTPException(status_code=404, detail="PDF-Datei nicht gefunden oder Storage-Pfad ungültig")
        safe_name = (download_name or "dokument.pdf").replace('"', '')
        return Response(
            content=pdf_bytes,
            media_type="application/pdf",
            headers={
                "Content-Disposition": f'inline; filename="{safe_name}"',
                "Cache-Control": "no-store",
            },
        )
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"PDF-Download fehlgeschlagen: {str(e)}")


@app.get("/api/files/download_image")
def download_image(
    http_request: Request,
    username: str = "",
    folder_id: str = "",
    file_id: str = "",
    session_id: str = "",
):
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    image_bytes, download_name = DataManager.get_image_bytes(user, folder_id, file_id)
    if not image_bytes:
        raise HTTPException(status_code=404, detail="Bild nicht gefunden")
    safe_name = (download_name or "bild.jpg").replace('"', "")
    lower = safe_name.lower()
    media = "image/png" if lower.endswith(".png") else "image/webp" if lower.endswith(".webp") else "image/gif" if lower.endswith(".gif") else "image/jpeg"
    return Response(
        content=image_bytes,
        media_type=media,
        headers={
            "Content-Disposition": f'inline; filename="{safe_name}"',
            "Cache-Control": "no-store",
        },
    )


@app.get("/api/files/item/{file_id}")
def get_file_item(http_request: Request, file_id: str, username: str = "", session_id: str = ""):
    """Returns a single file including content (lazy load after metadata list)."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    row = DataManager.get_file(user, file_id)
    if not row:
        raise HTTPException(status_code=404, detail="Datei nicht gefunden")
    return row


@app.get("/api/files/{folder_id}")
def get_files(http_request: Request, folder_id: str, username: str = "", session_id: str = ""):
    """Returns files in a specific folder (metadata only; use /files/item/{id} for content)."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    files = DataManager.list_files(user, folder_id, include_content=False)
    return JSONResponse(content=jsonable_encoder(files), headers={"Cache-Control": "no-store"})


class ShareToUsernameRequest(BaseModel):
    username: str
    file_id: str
    target_username: str
    message: str = ""


class CreateShareLinkRequest(BaseModel):
    username: str
    file_id: str
    expires_in_days: int = 7
    max_uses: int = 1


class ImportShareLinkRequest(BaseModel):
    username: str
    folder_id: str


class AcceptShareRequestBody(BaseModel):
    username: str
    folder_id: str


@app.post("/api/shares/username")
def create_share_request_to_username(http_request: Request, body: ShareToUsernameRequest, session_id: str = ""):
    """Create a share request for another username."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        created = DataManager.create_share_request(
            source_username=user,
            target_username=body.target_username,
            file_id=body.file_id,
            message=body.message,
        )
        return {"status": "success", "share_request": created}
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e))
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Share-Request fehlgeschlagen: {str(e)}")


@app.get("/api/shares/requests")
def list_share_requests(http_request: Request, username: str = "", session_id: str = ""):
    """List incoming pending share requests for a user."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    try:
        return {"status": "success", "items": DataManager.list_incoming_share_requests(user)}
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Share-Requests konnten nicht geladen werden: {str(e)}")


@app.post("/api/shares/requests/{share_request_id}/accept")
def accept_share_request(http_request: Request, share_request_id: str, body: AcceptShareRequestBody, session_id: str = ""):
    """Accept pending share request and import file into target folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        imported = DataManager.accept_share_request(share_request_id, user, body.folder_id)
        return {"status": "success", "imported_file": imported}
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e))
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Share-Request konnte nicht akzeptiert werden: {str(e)}")


@app.post("/api/shares/link")
def create_share_link(http_request: Request, body: CreateShareLinkRequest, session_id: str = ""):
    """Create a link-based share token."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        created = DataManager.create_share_link(
            source_username=user,
            file_id=body.file_id,
            expires_in_days=body.expires_in_days,
            max_uses=body.max_uses,
        )
        token = created.pop("token", "")
        return {
            "status": "success",
            "share_link": created,
            "token": token,
            "url": f"https://www.blop-study.com/share/{token}",
        }
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e))
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Share-Link konnte nicht erstellt werden: {str(e)}")


@app.get("/api/shares/link/{token}")
def resolve_share_link(token: str):
    """Resolve share link metadata for preview before import (public, no auth required)."""
    info = DataManager.get_share_link_info(token)
    if not info:
        raise HTTPException(status_code=404, detail="Link ungültig oder abgelaufen")
    return {"status": "success", "share": info}


@app.post("/api/shares/link/{token}/import")
def import_share_link(http_request: Request, token: str, body: ImportShareLinkRequest, session_id: str = ""):
    """Import a shared file into user's folder."""
    user = require_session_user(http_request, session_id=session_id or None, username=body.username or None)
    try:
        imported = DataManager.import_share_link(token, user, body.folder_id)
        return {"status": "success", "imported_file": imported}
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e))
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Link-Import fehlgeschlagen: {str(e)}")


class GenRequest(BaseModel):
    username: str
    folder_id: str
    model_preference: str = None
    quiz_question_count: Optional[int] = None
    quiz_difficulty: Optional[str] = None
    flashcards_count: Optional[int] = None
    flashcards_max_text: Optional[int] = None
    focus: str = ""
    included_file_ids: Optional[List[str]] = None

class SummaryRequest(BaseModel):
    username: str
    folder_id: str
    detail_level: str = "Normal"
    model_preference: str = None
    learning_mode: str = "normal"
    focus: str = ""
    included_file_ids: Optional[List[str]] = None

class ElaborationRequest(BaseModel):
    username: str
    folder_id: str
    detail_level: str = "Normal"
    custom_rules: str = ""
    focus: str = ""
    model_preference: str = None
    included_file_ids: Optional[List[str]] = None

class ElaborationContinueRequest(BaseModel):
    username: str
    folder_id: str
    file_id: str
    model_preference: str = None

class ElaborationRefineRequest(BaseModel):
    username: str
    folder_id: str
    file_id: str
    prompt: str
    detail_level: str = "Sehr detailliert"
    save_mode: str = "new_file"  # new_file | replace
    model_preference: str = None

class RepetitionRequest(BaseModel):
    username: str
    folder_id: str
    custom_rules: str = ""
    focus: str = ""
    model_preference: str = None
    learning_mode: str = "normal"
    included_file_ids: Optional[List[str]] = None

class PlanRequest(BaseModel):
    username: str
    folder_id: str
    duration_days: int
    hours_per_day: float = 2.0  # Default 2 hours per day
    active_days: list[int] = None # List of active weekdays (0=Mo, 6=Su). If None, all days are active.
    model_preference: str = None
    learning_mode: str = "normal"
    focus: str = ""
    exam_date: str = ""
    included_file_ids: Optional[List[str]] = None

class SmartLearningRequest(BaseModel):
    username: str
    folder_id: str
    focus: str = ""
    exam_date: str = ""
    model_preference: str = None
    included_file_ids: Optional[List[str]] = None
    difficulty: Optional[str] = None  # basics | exam | hard
    question_frequency: Optional[str] = None  # standard | compact | chapter_end
    focus_mode: Optional[str] = None  # theory | balanced | practice
    custom_prompt: Optional[str] = None
    exam_preset: Optional[str] = None  # short | standard | full
    learn_content_mode: Optional[str] = None  # concepts | flashcards | mix
    scope_intensity: Optional[str] = None  # compact | standard | exam_week

class SmartLearningExamRequest(BaseModel):
    username: str
    folder_id: str
    exam_preset: str = "standard"  # short | standard | full
    model_preference: str = None
    included_file_ids: Optional[List[str]] = None
    custom_prompt: Optional[str] = None
    difficulty: Optional[str] = None

class SmartLearningDeepSessionRequest(BaseModel):
    username: str
    folder_id: str
    target_minutes: int = 60  # 25 | 45 | 60 | 90
    focus: str = ""
    # Explicit lesson ids to cover; empty = derive from progress / incomplete.
    lesson_ids: Optional[List[str]] = None
    prefer_incomplete: bool = True
    model_preference: str = None
    included_file_ids: Optional[List[str]] = None

class SmartLearningGradeDrawingRequest(BaseModel):
    username: str
    folder_id: str
    prompt: str = ""
    answer: str = ""
    rubric: Optional[List[str]] = None
    explanation: str = ""
    ink_png_base64: Optional[str] = None
    image_base64: Optional[str] = None  # uploaded photo (png/jpeg)
    model_preference: Optional[str] = None

class SmartLearningGradeTextRequest(BaseModel):
    username: str
    folder_id: str
    prompt: str = ""
    answer: str = ""
    given: str = ""
    accepted_answers: Optional[List[str]] = None
    keywords: Optional[List[str]] = None
    explanation: str = ""
    model_preference: Optional[str] = None

class SmartLearningProgressRequest(BaseModel):
    username: str
    folder_id: str
    completed_chapter_ids: Optional[List[str]] = None
    completed_lesson_ids: Optional[List[str]] = None
    deferred_lesson_ids: Optional[List[str]] = None
    learn_checkpoint: Optional[dict] = None
    practice_sessions: Optional[int] = None
    readiness: Optional[int] = None
    exam_best_score: Optional[int] = None
    exam_completed_at: Optional[str] = None
    settings: Optional[dict] = None
    session_awards: Optional[dict] = None
    deep_session_progress: Optional[dict] = None
    active_deep_session_id: Optional[str] = None

class TaskHelpRequest(BaseModel):
    username: str
    folder_id: str
    task_description: str
    model_preference: str = None

class DocumentChatPatchRequest(BaseModel):
    username: str
    folder_id: str
    file_id: str
    message: str
    history: List[ChatMessage]
    model_preference: Optional[str] = None
    images: Optional[List[ChatImage]] = None


class SelectionEditRequest(BaseModel):
    username: str
    selected_text: str
    instruction: str
    surrounding_context: Optional[str] = None
    model_preference: Optional[str] = None


class TtsPreviewRequest(BaseModel):
    username: str
    voice: str
    text: Optional[str] = None


class PodcastRequest(BaseModel):
    username: str
    folder_id: str
    model_preference: Optional[str] = None
    tts_voice: Optional[str] = None
    tts_voice_b: Optional[str] = None
    focus: str = ""
    included_file_ids: Optional[List[str]] = None


class LearningVideoRequest(BaseModel):
    username: str
    folder_id: str
    model_preference: Optional[str] = None
    target_scenes: Optional[int] = None
    narration_depth: Optional[str] = None
    visual_style: Optional[str] = None
    motion: Optional[str] = None
    use_stock_images: Optional[bool] = None
    tts_voice: Optional[str] = None
    slide_motion: Optional[bool] = None
    slide_crossfade: Optional[bool] = None
    focus: str = ""
    included_file_ids: Optional[List[str]] = None


class MathInkRecognizeRequest(BaseModel):
    strokes: List[List[List[float]]]
    hint: Optional[str] = ""
    current_expression: Optional[str] = None
    ink_png_base64: Optional[str] = None
    strokes_normalized: Optional[List[List[List[float]]]] = None


@app.post("/api/ai/math-ink/recognize")
def recognize_math_ink(request: MathInkRecognizeRequest):
    """
    Handwritten math for graph entry: stroke lists plus optional PNG and scale-normalized points.
    Output: {"expression": "..."} or empty on failure/uncertain.
    """
    import base64
    from io import BytesIO

    from ai_service import SAFETY_SETTINGS, model_for_task

    try:
        if not request.strokes and not (request.ink_png_base64 or "").strip():
            return {"expression": ""}
        if not api_key:
            return {"expression": ""}

        stroke_preview = []
        src_strokes = request.strokes or []
        for i, s in enumerate(src_strokes[:20]):
            if not s:
                continue
            pts = ", ".join([f"({round(p[0], 2)},{round(p[1], 2)})" for p in s[:36]])
            stroke_preview.append(f"stroke_{i}_px: {pts}")

        norm_preview = []
        if request.strokes_normalized:
            for i, s in enumerate(request.strokes_normalized[:20]):
                if not s:
                    continue
                pts = ", ".join([f"({int(p[0])},{int(p[1])})" for p in s[:36]])
                norm_preview.append(f"stroke_{i}_norm0_1000: {pts}")

        user_hint = (request.current_expression or "").strip()
        ctx = ""
        if user_hint:
            ctx = (
                "Bereits im Eingabefeld (vervollstaendigen oder korrigieren, wenn es passt): "
                f"{user_hint}\n"
            )

        prompt = (
            "Du siehst handschriftliche Mathematik fuer eine Funktion y = f(x) in einer Lern-App.\n"
            "Antworte NUR mit einem einzigen Ausdruck in x (kein y=, keine Erklaerung, keine Anfuehrungszeichen).\n"
            "Lies die GESAMTE Handschrift von links nach rechts: alle Symbole, Operatoren (+ - * /) und Ziffern "
            "gehoeren in EINEN Ausdruck. Beispiele: x+1, 2*x-3, x^2+1. "
            "Vermeide es, nur den ersten Buchstaben oder nur den ersten Term zu liefern, wenn mehrere Striche/Zeichen sichtbar sind.\n"
            "Erlaubt: Ziffern, + - * / ^ oder **, Klammern, pi, e, sin cos tan sqrt log ln exp abs; Dezimaltrenner als Punkt.\n"
            "Immer explizites * zwischen Zahl und Variable (2*x nicht 2x). Potenzen: x^2 oder x**2.\n"
            "Wenn mehrdeutig oder unleserlich: antworte mit exakt leerem String.\n\n"
            f"Kontext-Hinweis: {request.hint or ''}\n"
            + ctx
        )
        if norm_preview:
            prompt += (
                "\nZusaetzlich: Punktfolgen in normierten Koordinaten 0..1000 (gleiche Skalierung fuer x und y):\n"
                + "\n".join(norm_preview)
                + "\n"
            )
        if stroke_preview:
            prompt += "\nRohpunkte in Pixeln des Eingabefelds:\n" + "\n".join(stroke_preview) + "\n"
        if request.ink_png_base64:
            prompt += (
                "\nEs liegt ein Bild der Handschrift bei (schwarz auf weiss) — "
                "nutze es als primaere Quelle; die Zahlenlisten sind Fallback.\n"
            )

        model = genai.GenerativeModel(
            model_for_task("handwriting", None),
            generation_config={"temperature": 0.2, "max_output_tokens": 256},
        )
        parts: List[Any] = [prompt]
        raw_b64 = (request.ink_png_base64 or "").strip()
        if raw_b64:
            try:
                from PIL import Image

                raw = base64.b64decode(raw_b64)
                pil_img = Image.open(BytesIO(raw)).convert("RGB")
                parts.append(pil_img)
            except Exception:
                pass

        response = model.generate_content(parts, safety_settings=SAFETY_SETTINGS)
        expr = ""
        try:
            if response and getattr(response, "candidates", None):
                expr = (response.text or "").strip()
        except (ValueError, AttributeError):
            expr = ""
        expr = expr.replace("```", "").strip()
        if "\n" in expr:
            expr = expr.splitlines()[0].strip()
        # Strip common wrappers the model might add
        for prefix in ("$", "\\(", "\\["):
            if expr.startswith(prefix):
                expr = expr[len(prefix) :].strip()
        for suffix in ("$", "\\)", "\\]"):
            if expr.endswith(suffix):
                expr = expr[: -len(suffix)].strip()
        return {"expression": expr}
    except Exception:
        return {"expression": ""}


@app.post("/api/ai/plan")
def create_study_plan(request: PlanRequest):
    """Generates a study plan from folder contents."""
    SubscriptionManager.ensure_feature(request.username, "plan")
    ensure_minimum_tokens(request.username, 2)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )

        if not context:
            error_msg = f"Kein Material gefunden. Debug: {'; '.join(debug_log)}"
            print(error_msg)
            raise HTTPException(status_code=400, detail=error_msg)

        # Generate Plan
        plan_result = AIService.generate_study_plan(
            context,
            request.duration_days,
            request.hours_per_day,
            model_preference=model_pref,
            active_days=request.active_days,
            learning_mode=request.learning_mode,
            focus=request.focus or "",
            exam_date=request.exam_date or "",
            return_meta=True,
        )
        plan = plan_result["data"]
        
        # Save Plan
        DataManager.save_plan(plan, request.username, request.folder_id)
        try_notify_document_ready(request.username, request.folder_id, "Lernplan")
        charge = deduct_tokens_by_usage(
            request.username,
            "plan",
            plan_result.get("used_model", model_pref or ""),
            plan_result.get("usage"),
        )
        return {
            "status": "success",
            "plan": plan,
            "used_model": plan_result.get("used_model", model_pref or ""),
            "usage": plan_result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("plan", request.username, work)


@app.post("/api/ai/smart-learning")
def create_smart_learning(request: SmartLearningRequest):
    """Generates a Smart Learning journey (chapters + readiness shell) from folder contents."""
    SubscriptionManager.ensure_feature(request.username, "smart_learning")
    ensure_minimum_tokens(request.username, 2)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)

        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            error_msg = f"Kein Material gefunden. Debug: {'; '.join(debug_log)}"
            print(error_msg)
            raise HTTPException(status_code=400, detail=error_msg)

        from material_profile import detect_material_profile
        profile = detect_material_profile(context)
        result = AIService.generate_smart_learning(
            context,
            focus=request.focus or "",
            exam_date=request.exam_date or "",
            model_preference=model_pref,
            return_meta=True,
            difficulty=request.difficulty,
            question_frequency=request.question_frequency,
            focus_mode=request.focus_mode,
            custom_prompt=request.custom_prompt,
            exam_preset=request.exam_preset,
            scope_intensity=request.scope_intensity,
            material_profile=profile,
            learn_content_mode=request.learn_content_mode,
        )
        journey = result["data"]
        file_id = f"smart_main_{request.folder_id}"
        # Explicit dialog choice wins; otherwise the material profile already set the mode.
        lcm = str(request.learn_content_mode or "").strip().lower()
        if lcm in ("concepts", "flashcards", "mix"):
            settings = journey.get("settings") if isinstance(journey.get("settings"), dict) else {}
            settings["learn_content_mode"] = lcm
            journey["settings"] = settings

        # Preserve chapter/practice progress across re-generation (Lumivara-like continuity).
        try:
            existing = DataManager.get_file(request.username, file_id)
            old_content = (existing or {}).get("content") if existing and existing.get("type") == "smart_learning" else None
            if isinstance(old_content, str):
                try:
                    old_content = json.loads(old_content)
                except Exception:
                    old_content = None
            if isinstance(old_content, dict):
                old_progress = old_content.get("progress") if isinstance(old_content.get("progress"), dict) else {}
                old_completed = old_progress.get("completed_chapter_ids") or []
                if not isinstance(old_completed, list):
                    old_completed = []
                old_lessons = old_progress.get("completed_lesson_ids") or []
                if not isinstance(old_lessons, list):
                    old_lessons = []
                old_awards = old_content.get("session_awards") if isinstance(old_content.get("session_awards"), dict) else {}
                new_chapters = [ch for ch in (journey.get("chapters") or []) if isinstance(ch, dict)]
                new_ids = {str(ch.get("id")) for ch in new_chapters if ch.get("id")}
                new_lesson_ids = set()
                new_title_by_id = {}
                new_lesson_by_title = {}
                for ch in new_chapters:
                    cid = str(ch.get("id") or "")
                    new_title_by_id[cid] = str(ch.get("title") or "").strip().lower()
                    for les in (ch.get("lessons") or []):
                        if isinstance(les, dict) and les.get("id"):
                            lid = str(les["id"])
                            new_lesson_ids.add(lid)
                            teach_key = str(les.get("teach") or "")[:80].strip().lower()
                            if teach_key:
                                new_lesson_by_title[teach_key] = lid
                # Fuzzy: map old chapter ids by matching titles when IDs churn
                old_chapters = [ch for ch in (old_content.get("chapters") or []) if isinstance(ch, dict)]
                old_to_new_ch = {}
                for och in old_chapters:
                    oid = str(och.get("id") or "")
                    if oid in new_ids:
                        old_to_new_ch[oid] = oid
                        continue
                    ot = str(och.get("title") or "").strip().lower()
                    for nid, nt in new_title_by_id.items():
                        if ot and nt and (ot == nt or ot in nt or nt in ot):
                            old_to_new_ch[oid] = nid
                            break
                kept = []
                for x in old_completed:
                    sx = str(x)
                    mapped = old_to_new_ch.get(sx, sx)
                    if mapped in new_ids:
                        kept.append(mapped)
                kept_lessons = []
                for x in old_lessons:
                    sx = str(x)
                    if sx in new_lesson_ids:
                        kept_lessons.append(sx)
                        continue
                    # try remap via old lesson teach text
                    for och in old_chapters:
                        for les in (och.get("lessons") or []):
                            if not isinstance(les, dict) or str(les.get("id")) != sx:
                                continue
                            teach_key = str(les.get("teach") or "")[:80].strip().lower()
                            mapped = new_lesson_by_title.get(teach_key)
                            if mapped:
                                kept_lessons.append(mapped)
                sessions = max(0, int(old_progress.get("practice_sessions") or 0))
                exam_best = old_progress.get("exam_best_score")
                exam_at = old_progress.get("exam_completed_at")
                readiness = 0
                exam_bonus = 0
                try:
                    if exam_best is not None:
                        exam_bonus = min(10, int(round(int(exam_best or 0) / 20)))
                except Exception:
                    exam_bonus = 0
                if new_lesson_ids:
                    readiness = int(round(100.0 * len(set(kept_lessons)) / max(len(new_lesson_ids), 1)))
                    readiness = min(100, readiness + min(15, sessions * 3) + exam_bonus)
                elif len(new_ids) > 0:
                    readiness = int(round(100.0 * len(set(kept)) / len(new_ids)))
                    readiness = min(100, readiness + min(20, sessions * 5) + exam_bonus)
                old_deferred = old_progress.get("deferred_lesson_ids") or []
                if not isinstance(old_deferred, list):
                    old_deferred = []
                kept_deferred = [
                    str(x)
                    for x in old_deferred
                    if str(x) in set(new_lesson_ids) and str(x) not in set(kept_lessons)
                ]
                old_cp = old_progress.get("learn_checkpoint")
                journey_progress = {
                    "completed_chapter_ids": list(dict.fromkeys(kept)),
                    "completed_lesson_ids": list(dict.fromkeys(kept_lessons)),
                    "deferred_lesson_ids": list(dict.fromkeys(kept_deferred))[:500],
                    "practice_sessions": sessions,
                    "exam_best_score": exam_best,
                    "exam_completed_at": exam_at,
                }
                if isinstance(old_cp, dict) and old_cp.get("lesson_ids"):
                    # Keep checkpoint only if lesson ids still exist after regen
                    kept_cp_ids = [str(x) for x in (old_cp.get("lesson_ids") or []) if str(x) in set(new_lesson_ids)]
                    if kept_cp_ids:
                        journey_progress["learn_checkpoint"] = {**old_cp, "lesson_ids": kept_cp_ids}
                journey["progress"] = journey_progress
                journey["readiness"] = readiness
                # Keep awards + merge settings preference with new generation settings
                journey["session_awards"] = {
                    "lesson_ids": list(dict.fromkeys([str(x) for x in (old_awards.get("lesson_ids") or [])]))[:500],
                    "exam_runs": list(dict.fromkeys([str(x) for x in (old_awards.get("exam_runs") or [])]))[:100],
                }
                old_settings = old_content.get("settings") if isinstance(old_content.get("settings"), dict) else {}
                new_settings = journey.get("settings") if isinstance(journey.get("settings"), dict) else {}
                journey["settings"] = {**old_settings, **new_settings}
        except Exception as merge_err:
            print(f"Smart Learning progress merge skipped: {merge_err}")

        DataManager.save_file_metadata(
            {
                "id": file_id,
                "name": journey.get("title") or "Smart Learning",
                "type": "smart_learning",
                "content": journey,
            },
            request.username,
            request.folder_id,
        )
        try_notify_document_ready(request.username, request.folder_id, "Smart Learning")
        charge = deduct_tokens_by_usage(
            request.username,
            "smart_learning",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "smart_learning": journey,
            "file": {
                "id": file_id,
                "name": journey.get("title") or "Smart Learning",
                "type": "smart_learning",
                "content": journey,
            },
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("smart_learning", request.username, work)


@app.patch("/api/ai/smart-learning/progress")
def update_smart_learning_progress(http_request: Request, body: SmartLearningProgressRequest, session_id: str = ""):
    """Persists chapter/readiness progress without charging tokens."""
    user = require_session_user(
        http_request,
        session_id=session_id or None,
        username=body.username or None,
    )
    if user != body.username:
        raise HTTPException(status_code=403, detail="Nicht berechtigt.")

    file_id = f"smart_main_{body.folder_id}"
    existing = DataManager.get_file(body.username, file_id)
    if not existing or existing.get("type") != "smart_learning":
        raise HTTPException(status_code=404, detail="Smart Learning nicht gefunden. Bitte zuerst generieren.")
    # File already exists → allow progress saves even if feature gate flickers.
    try:
        SubscriptionManager.ensure_feature(body.username, "smart_learning")
    except HTTPException:
        pass

    content = existing.get("content")
    if isinstance(content, str):
        try:
            content = json.loads(content)
        except Exception:
            content = {}
    if not isinstance(content, dict):
        content = {}

    progress = content.get("progress") if isinstance(content.get("progress"), dict) else {}
    if body.completed_chapter_ids is not None:
        progress["completed_chapter_ids"] = [str(x) for x in body.completed_chapter_ids]
    if body.completed_lesson_ids is not None:
        progress["completed_lesson_ids"] = [str(x) for x in body.completed_lesson_ids]
    if body.deferred_lesson_ids is not None:
        progress["deferred_lesson_ids"] = [str(x) for x in body.deferred_lesson_ids]
    dumped = body.model_dump(exclude_unset=True)
    if "learn_checkpoint" in dumped:
        cp = dumped.get("learn_checkpoint")
        if not cp or not isinstance(cp, dict) or not cp.get("lesson_ids"):
            progress.pop("learn_checkpoint", None)
        else:
            progress["learn_checkpoint"] = cp
    if body.practice_sessions is not None:
        progress["practice_sessions"] = max(0, int(body.practice_sessions))
    if body.exam_best_score is not None:
        progress["exam_best_score"] = max(0, min(100, int(body.exam_best_score)))
    if body.exam_completed_at is not None:
        progress["exam_completed_at"] = str(body.exam_completed_at) if body.exam_completed_at else None
    if body.settings is not None and isinstance(body.settings, dict):
        prev_settings = content.get("settings") if isinstance(content.get("settings"), dict) else {}
        content["settings"] = {**prev_settings, **body.settings}
    if body.session_awards is not None and isinstance(body.session_awards, dict):
        prev_awards = content.get("session_awards") if isinstance(content.get("session_awards"), dict) else {}
        lesson_ids = body.session_awards.get("lesson_ids", prev_awards.get("lesson_ids") or [])
        exam_runs = body.session_awards.get("exam_runs", prev_awards.get("exam_runs") or [])
        content["session_awards"] = {
            "lesson_ids": list(dict.fromkeys([str(x) for x in (lesson_ids or [])]))[:500],
            "exam_runs": list(dict.fromkeys([str(x) for x in (exam_runs or [])]))[:100],
        }
    if body.deep_session_progress is not None and isinstance(body.deep_session_progress, dict):
        prev_dsp = content.get("deep_session_progress") if isinstance(content.get("deep_session_progress"), dict) else {}
        content["deep_session_progress"] = {**prev_dsp, **body.deep_session_progress}
    if body.active_deep_session_id is not None:
        content["active_deep_session_id"] = str(body.active_deep_session_id) if body.active_deep_session_id else None

    chapter_count = len(content.get("chapters") or []) if isinstance(content.get("chapters"), list) else 0
    completed = progress.get("completed_chapter_ids") or []
    if not isinstance(completed, list):
        completed = []
    completed_lessons = progress.get("completed_lesson_ids") or []
    if not isinstance(completed_lessons, list):
        completed_lessons = []

    lesson_ids = []
    for ch in (content.get("chapters") or []):
        if not isinstance(ch, dict):
            continue
        for les in (ch.get("lessons") or []):
            if isinstance(les, dict) and les.get("id"):
                lesson_ids.append(str(les["id"]))

    exam_bonus = 0
    try:
        if progress.get("exam_best_score") is not None:
            exam_bonus = min(10, int(round(int(progress.get("exam_best_score") or 0) / 20)))
    except Exception:
        exam_bonus = 0

    if body.readiness is not None:
        readiness = max(0, min(100, int(body.readiness)))
    elif lesson_ids:
        done = len(set(str(x) for x in completed_lessons) & set(lesson_ids))
        readiness = int(round(100.0 * done / len(lesson_ids)))
        sessions = int(progress.get("practice_sessions") or 0)
        readiness = min(100, readiness + min(15, sessions * 3) + exam_bonus)
    elif chapter_count > 0:
        readiness = int(round(100.0 * len(set(completed)) / chapter_count))
        sessions = int(progress.get("practice_sessions") or 0)
        readiness = min(100, readiness + min(20, sessions * 5) + exam_bonus)
    else:
        readiness = int(content.get("readiness") or 0)

    deferred_lessons = progress.get("deferred_lesson_ids") or []
    if not isinstance(deferred_lessons, list):
        deferred_lessons = []
    done_set = set(str(x) for x in completed_lessons)
    deferred_clean = [str(x) for x in deferred_lessons if str(x) not in done_set]

    out_progress = {
        "completed_chapter_ids": list(dict.fromkeys(completed)),
        "completed_lesson_ids": list(dict.fromkeys([str(x) for x in completed_lessons])),
        "deferred_lesson_ids": list(dict.fromkeys(deferred_clean))[:500],
        "practice_sessions": int(progress.get("practice_sessions") or 0),
        "exam_best_score": progress.get("exam_best_score"),
        "exam_completed_at": progress.get("exam_completed_at"),
    }
    cp_keep = progress.get("learn_checkpoint")
    if isinstance(cp_keep, dict) and cp_keep.get("lesson_ids"):
        out_progress["learn_checkpoint"] = cp_keep
    content["progress"] = out_progress
    content["readiness"] = readiness

    DataManager.save_file_metadata(
        {
            "id": file_id,
            "name": content.get("title") or existing.get("name") or "Smart Learning",
            "type": "smart_learning",
            "content": content,
            "created_at": existing.get("created_at"),
        },
        body.username,
        body.folder_id,
    )
    return {"status": "success", "smart_learning": content}


@app.post("/api/ai/smart-learning/exam")
def create_smart_learning_exam(request: SmartLearningExamRequest):
    """Regenerate only the Probeklausur for an existing Smart Learning file; progress unchanged."""
    SubscriptionManager.ensure_feature(request.username, "smart_learning")
    ensure_minimum_tokens(request.username, 1)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        file_id = f"smart_main_{request.folder_id}"
        existing = DataManager.get_file(request.username, file_id)
        if not existing or existing.get("type") != "smart_learning":
            raise HTTPException(status_code=404, detail="Smart Learning nicht gefunden. Bitte zuerst generieren.")
        content = existing.get("content")
        if isinstance(content, str):
            try:
                content = json.loads(content)
            except Exception:
                content = {}
        if not isinstance(content, dict):
            content = {}
        chapters = content.get("chapters") if isinstance(content.get("chapters"), list) else []
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            # Fall back to chapter text as context
            context = [
                "\n\n".join(
                    f"## {ch.get('title')}\n{ch.get('summary')}"
                    for ch in chapters
                    if isinstance(ch, dict)
                )
                or "Smart Learning Material"
            ]
            if not any(str(x).strip() for x in context):
                raise HTTPException(status_code=400, detail=f"Kein Material. Debug: {'; '.join(debug_log)}")
        result = AIService.generate_smart_learning_exam(
            context,
            chapters=chapters,
            exam_preset=request.exam_preset or "standard",
            difficulty=request.difficulty,
            custom_prompt=request.custom_prompt,
            model_preference=model_pref,
            return_meta=True,
        )
        exam = result["data"]
        content["exam"] = exam
        settings = content.get("settings") if isinstance(content.get("settings"), dict) else {}
        settings["exam_preset"] = str(request.exam_preset or settings.get("exam_preset") or "standard")
        if request.difficulty:
            settings["difficulty"] = request.difficulty
        content["settings"] = settings
        DataManager.save_file_metadata(
            {
                "id": file_id,
                "name": content.get("title") or existing.get("name") or "Smart Learning",
                "type": "smart_learning",
                "content": content,
                "created_at": existing.get("created_at"),
            },
            request.username,
            request.folder_id,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "smart_learning",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "exam": exam,
            "smart_learning": content,
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("smart_learning", request.username, work)


@app.post("/api/ai/smart-learning/deep-session")
def create_smart_learning_deep_session(request: SmartLearningDeepSessionRequest):
    """Generate a timed deep-learning session and attach it to the Smart Learning file."""
    SubscriptionManager.ensure_feature(request.username, "smart_learning")
    ensure_minimum_tokens(request.username, 2)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        file_id = f"smart_main_{request.folder_id}"
        existing = DataManager.get_file(request.username, file_id)
        content: Dict[str, Any] = {}
        chapters: List[Any] = []
        if existing and existing.get("type") == "smart_learning":
            raw = existing.get("content")
            if isinstance(raw, str):
                try:
                    raw = json.loads(raw)
                except Exception:
                    raw = {}
            if isinstance(raw, dict):
                content = raw
                chapters = content.get("chapters") if isinstance(content.get("chapters"), list) else []
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            context = [
                "\n\n".join(
                    f"## {ch.get('title')}\n{ch.get('summary')}"
                    for ch in chapters
                    if isinstance(ch, dict)
                )
                or "Smart Learning Material"
            ]
            if not any(str(x).strip() for x in context):
                raise HTTPException(
                    status_code=400,
                    detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}",
                )
        progress = content.get("progress") if isinstance(content.get("progress"), dict) else {}
        completed_lesson_ids = [
            str(x)
            for x in (progress.get("completed_lesson_ids") or [])
            if str(x).strip()
        ]
        requested_ids = [
            str(x).strip()
            for x in (request.lesson_ids or [])
            if str(x).strip()
        ]
        result = AIService.generate_smart_learning_deep_session(
            context,
            target_minutes=request.target_minutes or 60,
            focus=request.focus or "",
            chapters_hint=[ch for ch in chapters if isinstance(ch, dict)],
            lesson_ids=requested_ids or None,
            completed_lesson_ids=completed_lesson_ids,
            prefer_incomplete=bool(request.prefer_incomplete),
            model_preference=model_pref,
            return_meta=True,
        )
        session = result["data"]
        sessions = content.get("deep_sessions") if isinstance(content.get("deep_sessions"), list) else []
        sessions = [s for s in sessions if isinstance(s, dict)]
        sessions.append(session)
        content["deep_sessions"] = sessions[-12:]
        content["active_deep_session_id"] = session.get("id")
        progress = content.get("deep_session_progress") if isinstance(content.get("deep_session_progress"), dict) else {}
        progress[str(session.get("id"))] = {
            "completed_step_ids": [],
            "notes": {},
            "started_at": session.get("created_at"),
        }
        content["deep_session_progress"] = progress
        if not content.get("title"):
            content["title"] = existing.get("name") if existing else "Smart Learning"
        if "chapters" not in content:
            content["chapters"] = chapters
        DataManager.save_file_metadata(
            {
                "id": file_id,
                "name": content.get("title") or (existing or {}).get("name") or "Smart Learning",
                "type": "smart_learning",
                "content": content,
                "created_at": (existing or {}).get("created_at"),
            },
            request.username,
            request.folder_id,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "smart_learning",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "deep_session": session,
            "smart_learning": content,
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("smart_learning", request.username, work)


@app.post("/api/ai/smart-learning/grade-text")
def grade_smart_learning_text(request: SmartLearningGradeTextRequest):
    """Semantic grade for uncertain free-text Smart Learning answers (cheap text model)."""
    SubscriptionManager.ensure_feature(request.username, "smart_learning")
    ensure_minimum_tokens(request.username, 1)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        given = (request.given or "").strip()
        if not given:
            raise HTTPException(status_code=400, detail="Bitte eine Antwort eingeben.")
        result = AIService.grade_smart_learning_text(
            prompt=request.prompt or "",
            answer=request.answer or "",
            given=given,
            accepted_answers=request.accepted_answers,
            keywords=request.keywords,
            explanation=request.explanation or "",
            model_preference=model_pref,
            return_meta=True,
        )
        grade = result["data"]
        charge = deduct_tokens_by_usage(
            request.username,
            "smart_learning",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "grade": grade,
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("smart_learning", request.username, work)


@app.post("/api/ai/smart-learning/grade-drawing")
def grade_smart_learning_drawing(request: SmartLearningGradeDrawingRequest):
    """Vision-grade a canvas drawing or uploaded diagram for Smart Learning."""
    SubscriptionManager.ensure_feature(request.username, "smart_learning")
    ensure_minimum_tokens(request.username, 1)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        image_b64 = (request.ink_png_base64 or request.image_base64 or "").strip()
        if not image_b64:
            raise HTTPException(status_code=400, detail="Bitte zeichnen oder ein Bild hochladen.")
        result = AIService.grade_smart_learning_drawing(
            image_png_b64=image_b64,
            prompt=request.prompt or "",
            answer=request.answer or "",
            rubric=request.rubric,
            explanation=request.explanation or "",
            model_preference=model_pref,
            return_meta=True,
        )
        grade = result["data"]
        charge = deduct_tokens_by_usage(
            request.username,
            "smart_learning",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "grade": grade,
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("smart_learning", request.username, work)


def _truncate_for_learning_video_context(parts: List[Any]) -> List[Any]:
    """Kürzt Text + begrenzt PDF-Anhänge, damit Gemini-Storyboard nicht bei großen Ordnern timeoutet."""
    MAX_TEXT_CHARS = 100_000
    MAX_PDF_FILES = 3
    if not parts:
        return parts
    texts: List[str] = []
    files: List[Any] = []
    for p in parts:
        if isinstance(p, str):
            texts.append(p)
        else:
            files.append(p)
    out: List[Any] = []
    if texts:
        merged = "\n\n".join(texts)
        if len(merged) > MAX_TEXT_CHARS:
            merged = (
                merged[:MAX_TEXT_CHARS]
                + "\n\n[… Material wurde automatisch gekürzt (Lernvideo-Storyboard, Timeout-Schutz). …]"
            )
        out.append(merged)
    out.extend(files[:MAX_PDF_FILES])
    if len(files) > MAX_PDF_FILES:
        print(
            f"Lernvideo: {len(files) - MAX_PDF_FILES} PDF(s) nicht mitgesendet (Limit {MAX_PDF_FILES} für Storyboard)."
        )
    return out if out else parts


def _file_matches_ai_context(f: dict, context_set: set) -> bool:
    """Tolerant match: compare against common id-ish fields (string-normalized)."""
    if not context_set:
        return False
    for key in ("id", "file_id", "_id", "storage_id", "name"):
        val = f.get(key)
        if val is None:
            continue
        if str(val).strip() in context_set:
            return True
    return False


def _get_folder_context(username: str, folder_id: str, included_file_ids: Optional[List[str]] = None, configure_ai: bool = True):
    """
    Aggregates material from the folder.
    If included_file_ids is passed, prefer it over DB. None = load DB filter.
    null DB filter = default pdf/transcript; [] = explicitly none; non-empty = explicit IDs.
    Returns (content_parts, debug_log)

    Loads metadata first, applies AI-context filter, then fetches content only for
    text-like files (PDFs use storage download — never DB content).
    """
    # Ensure GenAI is configured (redundant but safe for helper usage)
    if configure_ai:
        _configure_genai(username)
    
    debug_log = []
    try:
        files = DataManager.list_files(username, folder_id, include_content=False)
        debug_log.append(f"Found {len(files)} files (metadata)")
    except Exception as e:
        debug_log.append(f"ListFiles Error: {str(e)}")
        return [], debug_log

    # Soft-archived files never feed AI, even if still listed in ai_context_file_ids.
    before_arch = len(files)
    files = [f for f in files if not DataManager.coerce_archived_flag(f.get("archived"))]
    if before_arch != len(files):
        debug_log.append(f"Excluded {before_arch - len(files)} archived files")

    # Default (no saved selection): source materials only. Creations are included
    # only when the user explicitly checks them. [] = explicitly no sources.
    SOURCE_TYPES = ("pdf", "transcript", "image")
    all_non_archived = list(files)
    ids_filter = included_file_ids
    if ids_filter is None:
        ids_filter = DataManager.get_ai_context_file_ids(username, folder_id)
    if ids_filter is not None:
        if len(ids_filter) == 0:
            files = []
            debug_log.append("Explicit empty AI context — no source files")
        else:
            context_set = {str(x).strip() for x in ids_filter if x is not None and str(x).strip()}
            matched = [f for f in files if _file_matches_ai_context(f, context_set)]
            debug_log.append(f"Filtered to {len(matched)} files by ai_context_file_ids")
            if not matched:
                # Smart fallback: stale/mismatched IDs must not abort generation.
                source_fallback = [f for f in all_non_archived if f.get("type") in SOURCE_TYPES]
                if source_fallback:
                    debug_log.append(
                        f"AI context IDs matched 0 files — falling back to {len(source_fallback)} source materials"
                    )
                    files = source_fallback
                else:
                    files = []
            else:
                files = matched
    else:
        files = [f for f in files if f.get("type") in SOURCE_TYPES]
        debug_log.append("Using source materials only (pdf, transcript, image)")

    TEXT_TYPES = (
        "transcript",
        "summary",
        "repetition",
        "elaboration",
        "plan",
        "quiz",
        "flashcards",
        "smart_learning",
    )
        
    content_parts = []
    has_content = False
    
    for f in files:
        f_type = f.get("type", "unknown")
        f_name = f.get("name", "unnamed")
        f_id = f.get("id")
        debug_log.append(f"Processing {f_name} ({f_type})")
        
        # 1. YouTube Transcripts / text documents — content on demand
        if f_type in TEXT_TYPES:
            full = DataManager.get_file(username, f_id) if f_id else None
            raw = (full or {}).get("content") if full else None
            if raw is None:
                debug_log.append(f"{f_name} ({f_type}) has no content field")
                continue
            if isinstance(raw, (dict, list)):
                text = json.dumps(raw, ensure_ascii=False, indent=2)
            else:
                text = str(raw)
            if not text.strip():
                debug_log.append(f"{f_name} ({f_type}) empty content")
                continue
            label = "Transkript" if f_type == "transcript" else f_type
            content_parts.append(f"--- {f_name} ({label}) ---\n{text}\n\n")
            has_content = True
            debug_log.append(f"Added text context from {f_type} {f_name}")
        
        # 2. PDFs — local text, not OpenRouter's file parser (that returns 402).
        elif f_type == "pdf":
            try:
                debug_log.append(f"Fetching PDF path for {f_name}")
                pdf_path = DataManager.get_pdf_path(
                    f_name, username, folder_id, file_id=f.get("id")
                )
                if pdf_path and os.path.exists(pdf_path):
                    from openrouter_genai import extract_pdf_text
                    pdf_text = extract_pdf_text(pdf_path)
                    if pdf_text.strip():
                        name_l = (f_name or "").lower()
                        looks_like_exercise = any(
                            k in name_l
                            for k in (
                                "übung",
                                "uebung",
                                "ubung",
                                "aufgaben",
                                "blatt",
                                "test",
                                "klausur",
                                "exam",
                                "probe",
                                "quiz",
                                "homework",
                                "worksheet",
                            )
                        )
                        # Also sniff content for typical exercise markers.
                        sample = pdf_text[:2500].lower()
                        if not looks_like_exercise and any(
                            m in sample
                            for m in (
                                "aufgabe 1",
                                "aufgabe 2",
                                "a) ",
                                "b) ",
                                "punkte",
                                "teil a",
                                "klausur",
                            )
                        ):
                            looks_like_exercise = True
                        label = "PDF · Übung/Test/Klausur-Vorlage" if looks_like_exercise else "PDF"
                        hint = (
                            "\n[HINWEIS: Diese Datei ist eine Übungs-/Test-/Klausur-Vorlage. "
                            "Bei Probeklausuren Stil, Struktur und Schwierigkeit daran ausrichten — "
                            "Parallelvarianten, keine 1:1-Kopie. "
                            "Querverweise (z. B. „wie in Aufgabe 2a“) auflösen: nötigen Algorithmus/"
                            "Kontext in die neue Aufgabenstellung einbetten, damit jede Aufgabe allein lösbar ist.]\n"
                            if looks_like_exercise
                            else ""
                        )
                        content_parts.append(f"--- {f_name} ({label}) ---{hint}\n{pdf_text}\n\n")
                        has_content = True
                        debug_log.append(f"PDF-Text aus {f_name}: {len(pdf_text)} Zeichen ({label})")
                    else:
                        debug_log.append(
                            f"PDF {f_name} hat keinen lesbaren Text. Eingescannte Seiten kann die KI so nicht lesen."
                        )
                elif pdf_path:
                    debug_log.append(f"Path returned but file missing: {pdf_path}")
                else:
                    debug_log.append(f"DataManager returned None path for {f_name}")
            except Exception as e:
                debug_log.append(f"Error processing PDF {f_name}: {str(e)}")

        # 3. Images — vision parts (Prüfungsthemen-Fotos, Skizzen, Screenshots)
        elif f_type == "image":
            try:
                raw_bytes, _dl = DataManager.get_image_bytes(username, folder_id, str(f_id))
                if not raw_bytes:
                    debug_log.append(f"Image {f_name} empty/missing")
                    continue
                from io import BytesIO
                from PIL import Image

                pil = Image.open(BytesIO(raw_bytes)).convert("RGB")
                max_edge = 1600
                w, h = pil.size
                scale = min(1.0, max_edge / float(max(w, h, 1)))
                if scale < 1.0:
                    pil = pil.resize((max(1, int(w * scale)), max(1, int(h * scale))))
                content_parts.append(f"--- {f_name} (Bild / Prüfungsthemen-Anhang) ---")
                content_parts.append(pil)
                has_content = True
                debug_log.append(f"Added image context {f_name} ({pil.size[0]}x{pil.size[1]})")
            except Exception as e:
                debug_log.append(f"Error processing image {f_name}: {str(e)}")

    if not has_content:
        return [], debug_log

    return content_parts, debug_log


def _get_chat_context(username: str, folder_id: str):
    """Short text for chat. Full PDFs only if there is no text, and then at most one."""
    CHAT_TEXT_TYPES = ("transcript", "summary")
    CHAR_CAP = 12_000
    try:
        files = DataManager.list_files(username, folder_id, include_content=False)
    except Exception as e:
        print(f"Chat context list failed: {e}")
        return []

    ids_filter = DataManager.get_ai_context_file_ids(username, folder_id)
    if ids_filter:
        context_set = {str(x).strip() for x in ids_filter if x is not None and str(x).strip()}
        matched = [f for f in files if _file_matches_ai_context(f, context_set)]
        if matched:
            files = matched
        else:
            files = [f for f in files if f.get("type") in ("pdf", "transcript", "summary")]
    else:
        files = [f for f in files if f.get("type") in ("pdf", "transcript", "summary")]

    texts = []
    pdfs = []
    for f in files:
        f_type = f.get("type")
        if f_type in CHAT_TEXT_TYPES:
            full = DataManager.get_file(username, f.get("id")) if f.get("id") else None
            raw = (full or {}).get("content") if full else None
            if raw is None:
                continue
            text = json.dumps(raw, ensure_ascii=False) if isinstance(raw, (dict, list)) else str(raw)
            text = text.strip()
            if text:
                texts.append(f"--- {f.get('name') or 'Material'} ({f_type}) ---\n{text}")
        elif f_type == "pdf" and f.get("id"):
            pdfs.append(f)

    if texts:
        joined = "\n\n".join(texts)
        if len(joined) > CHAR_CAP:
            joined = joined[:CHAR_CAP] + "\n\n[… Kontext für den Chat gekürzt …]"
        return [joined]

    if pdfs:
        parts, _log = _get_folder_context(username, folder_id, included_file_ids=[str(pdfs[0]["id"])])
        return parts[:1] if parts else []
    return []


@app.post("/api/ai/quiz")
def create_quiz(request: GenRequest):
    SubscriptionManager.ensure_feature(request.username, "quiz")
    ensure_minimum_tokens(request.username, 1)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            raise HTTPException(status_code=400, detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}")
        quiz_count = max(3, min(30, int(request.quiz_question_count or 10)))
        quiz_difficulty = (request.quiz_difficulty or "gemischt").strip().lower()
        if quiz_difficulty not in {"leicht", "mittel", "schwer", "gemischt"}:
            quiz_difficulty = "gemischt"
        from material_profile import detect_material_profile
        profile = detect_material_profile(context)
        quiz_result = AIService.generate_quiz(
            context,
            model_preference=model_pref,
            question_count=quiz_count,
            difficulty=quiz_difficulty,
            focus=request.focus or "",
            return_meta=True,
            material_profile=profile,
        )
        quiz = quiz_result["data"]
        file_id = f"quiz_main_{request.folder_id}"
        DataManager.upsert_canonical_artifact(
            request.username,
            request.folder_id,
            file_id,
            "AI Quiz",
            "quiz",
            quiz,
            ("quiz_",),
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "quiz",
            quiz_result.get("used_model", model_pref or ""),
            quiz_result.get("usage"),
        )
        return {
            "status": "success",
            "quiz": quiz,
            "file_id": file_id,
            "material_profile": {
                "subject": profile.get("subject"),
                "subject_label": profile.get("subject_label"),
                "summary": profile.get("summary"),
                "quiz_task_types": profile.get("quiz_task_types"),
            },
            "used_model": quiz_result.get("used_model", model_pref or ""),
            "usage": quiz_result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("quiz", request.username, work)

@app.post("/api/ai/flashcards")
def create_flashcards(request: GenRequest):
    SubscriptionManager.ensure_feature(request.username, "flashcards")
    ensure_minimum_tokens(request.username, 1)

    def work():
        from ai_service import AIService
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            raise HTTPException(status_code=400, detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}")
        cards_count = max(5, min(60, int(request.flashcards_count or 20)))
        max_text = max(120, min(1200, int(request.flashcards_max_text or 320)))
        cards_result = AIService.generate_flashcards(
            context,
            model_preference=model_pref,
            cards_count=cards_count,
            max_text_per_card=max_text,
            focus=request.focus or "",
            return_meta=True,
        )
        cards = cards_result["data"]
        file_id = f"cards_main_{request.folder_id}"
        DataManager.upsert_canonical_artifact(
            request.username,
            request.folder_id,
            file_id,
            "Generierte Karteikarten",
            "flashcards",
            cards,
            ("cards_",),
        )
        try_notify_document_ready(request.username, request.folder_id, "Karteikarten")
        charge = deduct_tokens_by_usage(
            request.username,
            "flashcards",
            cards_result.get("used_model", model_pref or ""),
            cards_result.get("usage"),
        )
        return {
            "status": "success",
            "flashcards": cards,
            "file_id": file_id,
            "used_model": cards_result.get("used_model", model_pref or ""),
            "usage": cards_result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("flashcards", request.username, work)

@app.post("/api/ai/summary")
def create_summary(
    http_request: Request,
    request: SummaryRequest,
    session_id: str = "",
):
    sid = (
        (session_id or "").strip()
        or (http_request.headers.get("X-Session-Id") or "").strip()
        or (http_request.query_params.get("session_id") or "").strip()
    )
    if sid:
        user = require_session_user(
            http_request,
            session_id=sid,
            username=request.username or None,
        )
    else:
        user = (request.username or "").strip()
        if not user:
            raise HTTPException(status_code=401, detail="Session ungültig oder abgelaufen")
    SubscriptionManager.ensure_feature(user, "summary")
    ensure_minimum_tokens(user, 1)

    def work():
        from ai_service import AIService
        _configure_genai(user)
        model_pref = resolve_model_preference(user, request.model_preference)
        context, debug_log = _get_folder_context(
            user,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            raise HTTPException(status_code=400, detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}")
        summary_result = AIService.generate_summary(
            context,
            detail_level=request.detail_level,
            model_preference=model_pref,
            learning_mode=request.learning_mode,
            focus=request.focus or "",
            return_meta=True,
        )
        summary = summary_result["text"]
        DataManager.save_generated_summary(summary, user, request.folder_id)
        charge = deduct_tokens_by_usage(
            user,
            "summary",
            summary_result.get("used_model", model_pref or ""),
            summary_result.get("usage"),
        )
        return {
            "status": "success",
            "summary": summary,
            "file_id": f"summary_main_{request.folder_id}",
            "used_model": summary_result.get("used_model", model_pref or ""),
            "usage": summary_result.get("usage", {}),
            **charge,
        }

    return _spawn_core_ai_job("summary", user, work)

@app.post("/api/ai/elaboration")
def create_elaboration(request: ElaborationRequest):
    """Startet Ausarbeitung im Hintergrund (vermeidet HTTP-502 durch Proxy-Timeouts)."""
    try:
        SubscriptionManager.ensure_feature(request.username, "elaboration")
        ensure_minimum_tokens(request.username, 2)
    except HTTPException:
        raise
    job_id = str(uuid.uuid4())
    combined_rules = "\n\n".join(
        p for p in [(request.focus or "").strip(), (request.custom_rules or "").strip()] if p
    )
    with _ELABORATION_JOBS_LOCK:
        _elaboration_prune_jobs_locked()
        _ELABORATION_JOBS[job_id] = {
            "status": "pending",
            "username": request.username,
            "created_at": time.time(),
        }
    DataManager.save_background_job(job_id, "elaboration", request.username, "pending")
    thread = threading.Thread(
        target=_elaboration_job_worker,
        args=(
            job_id,
            request.username,
            request.folder_id,
            request.detail_level,
            combined_rules,
            request.model_preference,
            request.included_file_ids,
        ),
        daemon=True,
    )
    thread.start()
    return JSONResponse(
        status_code=202,
        content={
            "status": "accepted",
            "job_id": job_id,
        },
    )


@app.post("/api/ai/elaboration/continue")
def continue_elaboration(request: ElaborationContinueRequest):
    """Append onto an existing incomplete elaboration (same file_id)."""
    try:
        SubscriptionManager.ensure_feature(request.username, "elaboration")
        ensure_minimum_tokens(request.username, 2)
    except HTTPException:
        raise
    job_id = str(uuid.uuid4())
    with _ELABORATION_JOBS_LOCK:
        _elaboration_prune_jobs_locked()
        _ELABORATION_JOBS[job_id] = {
            "status": "pending",
            "username": request.username,
            "created_at": time.time(),
        }
    DataManager.save_background_job(job_id, "elaboration", request.username, "pending")
    thread = threading.Thread(
        target=_elaboration_continue_job_worker,
        args=(
            job_id,
            request.username,
            request.folder_id,
            request.file_id,
            request.model_preference,
        ),
        daemon=True,
    )
    thread.start()
    return JSONResponse(
        status_code=202,
        content={
            "status": "accepted",
            "job_id": job_id,
        },
    )


@app.get("/api/ai/elaboration/status/{job_id}")
def elaboration_job_status(job_id: str, username: str):
    row = DataManager.get_background_job(job_id, username)
    with _ELABORATION_JOBS_LOCK:
        job = _ELABORATION_JOBS.get(job_id)
    if job and job.get("username") == username:
        status = job.get("status")
        if status == "pending":
            return {"status": "pending"}
        if status == "error":
            return {"status": "error", "detail": job.get("detail") or "Unbekannter Fehler."}
        if status == "done":
            return {
                "status": "done",
                "elaboration": job.get("elaboration", ""),
                "file_id": job.get("file_id"),
                "used_model": job.get("used_model", ""),
                "usage": job.get("usage", {}),
                "tokens_charged": job.get("tokens_charged"),
                "remaining_tokens": job.get("remaining_tokens"),
                "usage_estimated": job.get("usage_estimated"),
            }
        return {"status": "pending"}
    if row and row.get("job_type") == "elaboration":
        st = row.get("status")
        if st == "error":
            return {
                "status": "error",
                "detail": row.get("detail") or "Unbekannter Fehler.",
            }
        if st == "done":
            r = row.get("result") or {}
            return {
                "status": "done",
                "elaboration": r.get("elaboration", ""),
                "file_id": r.get("file_id"),
                "used_model": r.get("used_model", ""),
                "usage": r.get("usage") or {},
                "tokens_charged": r.get("tokens_charged"),
                "remaining_tokens": r.get("remaining_tokens"),
                "usage_estimated": r.get("usage_estimated"),
            }
        if st == "pending":
            return {"status": "pending"}
    raise HTTPException(status_code=404, detail="Unbekannter oder abgelaufener Auftrag.")

@app.post("/api/ai/elaboration/refine")
def refine_elaboration(request: ElaborationRefineRequest):
    from ai_service import AIService
    from datetime import datetime
    try:
        SubscriptionManager.ensure_feature(request.username, "elaboration_refine")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        target = DataManager.get_file(request.username, request.file_id)
        if not target:
            raise HTTPException(status_code=404, detail="Datei für Anpassung nicht gefunden.")
        ftype = (target.get("type") or "summary").lower()
        json_types = ("quiz", "flashcards", "plan")
        base_content = target.get("content")
        if ftype in json_types:
            if base_content is None:
                raise HTTPException(status_code=400, detail="Die ausgewählte Datei hat keinen Inhalt.")
            refined_result = AIService.refine_json_artifact(
                ftype,
                base_content,
                request.prompt.strip(),
                model_pref,
                return_meta=True,
            )
            refined_payload = refined_result["data"]
            save_mode = (request.save_mode or "new_file").lower()
            if save_mode == "replace":
                if not DataManager.update_file_content(
                    request.username,
                    request.folder_id,
                    request.file_id,
                    refined_payload,
                ):
                    raise HTTPException(status_code=404, detail="Datei konnte nicht überschrieben werden.")
                charge = deduct_tokens_by_usage(
                    request.username,
                    "elaboration_refine",
                    refined_result.get("used_model", model_pref or ""),
                    refined_result.get("usage"),
                )
                return {
                    "status": "success",
                    "saved_as": "replace",
                    "content": refined_payload,
                    "used_model": refined_result.get("used_model", model_pref or ""),
                    "usage": refined_result.get("usage", {}),
                    **charge,
                }
            new_id = f"{ftype}_refined_{int(datetime.now().timestamp())}"
            base_name = target.get("name") or ftype
            refined_name = DataManager.unique_file_name(f"{base_name} (überarbeitet)", request.username, request.folder_id)
            DataManager.save_file_metadata(
                {
                    "id": new_id,
                    "name": refined_name,
                    "type": ftype,
                    "content": refined_payload,
                    "created_at": datetime.now().isoformat(),
                },
                request.username,
                request.folder_id,
            )
            charge = deduct_tokens_by_usage(
                request.username,
                "elaboration_refine",
                refined_result.get("used_model", model_pref or ""),
                refined_result.get("usage"),
            )
            return {
                "status": "success",
                "saved_as": "new_file",
                "new_file_id": new_id,
                "content": refined_payload,
                "used_model": refined_result.get("used_model", model_pref or ""),
                "usage": refined_result.get("usage", {}),
                **charge,
            }

        if isinstance(base_content, (dict, list)):
            base_content = json.dumps(base_content, ensure_ascii=False, indent=2)
        base_content = str(base_content or "")
        if not base_content.strip():
            raise HTTPException(status_code=400, detail="Die ausgewählte Datei hat keinen Inhalt.")
        combined_rules = (
            "Passe das bestehende Dokument gezielt an.\n"
            "Behalte den vorhandenen Stil bei, verbessere Struktur/Tiefe, "
            "und setze den Nutzerwunsch konkret um.\n\n"
            f"Nutzerwunsch:\n{request.prompt.strip()}\n\n"
            "Bestehendes Dokument:\n"
            f"{base_content}"
        )
        refined_result = AIService.generate_elaboration(
            content=[base_content],
            detail_level=request.detail_level,
            custom_rules=combined_rules,
            model_preference=model_pref,
            return_meta=True,
            substantive_check=False,
        )
        refined_text = refined_result["text"]
        save_mode = (request.save_mode or "new_file").lower()
        if save_mode == "replace":
            if not DataManager.update_file_content(
                request.username,
                request.folder_id,
                request.file_id,
                refined_text,
            ):
                raise HTTPException(status_code=404, detail="Datei konnte nicht überschrieben werden.")
            charge = deduct_tokens_by_usage(
                request.username,
                "elaboration_refine",
                refined_result.get("used_model", model_pref or ""),
                refined_result.get("usage"),
            )
            return {
                "status": "success",
                "saved_as": "replace",
                "content": refined_text,
                "used_model": refined_result.get("used_model", model_pref or ""),
                "usage": refined_result.get("usage", {}),
                **charge,
            }
        new_id = f"elaboration_refined_{int(datetime.now().timestamp())}"
        base_name = target.get("name") or "Ausarbeitung"
        refined_name = DataManager.unique_file_name(f"{base_name} (überarbeitet)", request.username, request.folder_id)
        DataManager.save_file_metadata(
            {
                "id": new_id,
                "name": refined_name,
                "type": target.get("type", "summary"),
                "content": refined_text,
                "created_at": datetime.now().isoformat(),
            },
            request.username,
            request.folder_id,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "elaboration_refine",
            refined_result.get("used_model", model_pref or ""),
            refined_result.get("usage"),
        )
        return {
            "status": "success",
            "saved_as": "new_file",
            "new_file_id": new_id,
            "content": refined_text,
            "used_model": refined_result.get("used_model", model_pref or ""),
            "usage": refined_result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Elaboration refine error: {e}")
        raise_for_ai_provider_error(e, prefix="Ausarbeitung-Anpassung", username=getattr(request, "username", None))

@app.post("/api/ai/repetition")
def create_repetition(request: RepetitionRequest, background_tasks: BackgroundTasks):
    from ai_service import AIService
    from datetime import datetime
    try:
        SubscriptionManager.ensure_feature(request.username, "repetition")
        ensure_minimum_tokens(request.username, 2)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context, debug_log = _get_folder_context(
            request.username,
            request.folder_id,
            included_file_ids=request.included_file_ids,
        )
        if not context:
            raise HTTPException(status_code=400, detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}")
        
        combined_rules = "\n\n".join(
            p for p in [(request.focus or "").strip(), (request.custom_rules or "").strip()] if p
        )
        repetition_result = AIService.generate_repetition(
            context,
            custom_rules=combined_rules,
            model_preference=model_pref,
            learning_mode=request.learning_mode,
            return_meta=True,
        )
        repetition_text = repetition_result["text"]
        repetition_name = DataManager.unique_file_name("Wiederholungsbogen", request.username, request.folder_id)
        
        DataManager.save_file_metadata({
            "id": f"repetition_{int(datetime.now().timestamp())}",
            "name": repetition_name,
            "type": "repetition", 
            "content": repetition_text,
            "created_at": datetime.now().isoformat()
        }, request.username, request.folder_id)
        background_tasks.add_task(try_notify_document_ready, request.username, request.folder_id, "Wiederholungsbogen")
        charge = deduct_tokens_by_usage(
            request.username,
            "repetition",
            repetition_result.get("used_model", model_pref or ""),
            repetition_result.get("usage"),
        )
        return {
            "status": "success",
            "repetition": repetition_text,
            "used_model": repetition_result.get("used_model", model_pref or ""),
            "usage": repetition_result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Repetition error: {e}")
        raise_for_ai_provider_error(e, prefix="Wiederholungs-Fehler", username=getattr(request, "username", None))

@app.post("/api/ai/task-help")
def get_task_help(request: TaskHelpRequest):
    from ai_service import AIService
    try:
        SubscriptionManager.ensure_feature(request.username, "task_help")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context, debug_log = _get_folder_context(request.username, request.folder_id)
        if not context:
            raise HTTPException(status_code=400, detail=f"Kein Material gefunden. Debug: {'; '.join(debug_log)}")
        
        help_result = AIService.generate_task_help(context, request.task_description, model_pref, return_meta=True)
        charge = deduct_tokens_by_usage(
            request.username,
            "task_help",
            help_result.get("used_model", model_pref or ""),
            help_result.get("usage"),
        )
        return {
            "status": "success",
            "help_text": help_result["text"],
            "used_model": help_result.get("used_model", model_pref or ""),
            "usage": help_result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Task Help error: {e}")
        raise_for_ai_provider_error(e, prefix="Aufgabenhilfe-Fehler", username=getattr(request, "username", None))

@app.post("/api/ai/chat/stream")
def chat_endpoint_stream(request: ChatRequest):
    from ai_service import AIService
    try:
        SubscriptionManager.ensure_feature(request.username, "chat")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context = _get_chat_context(request.username, request.folder_id)
        if not context:
            context = []
        history_dicts = [{"role": msg.role, "content": msg.content} for msg in request.history]

        def generate():
            try:
                for event in AIService.chat_stream(
                    content=context,
                    user_message=request.message,
                    history=history_dicts,
                    model_preference=model_pref,
                    active_file=request.active_file,
                    images=request.images,
                ):
                    if event["type"] == "chunk":
                        yield f"data: {json.dumps({'text': event['text']}, ensure_ascii=False)}\n\n"
                    elif event["type"] == "done":
                        charge = deduct_tokens_by_usage(
                            request.username, "chat",
                            event.get("used_model", ""),
                            event.get("usage"),
                        )
                        yield f"data: {json.dumps({'done': True, 'used_model': event.get('used_model', ''), **charge}, ensure_ascii=False)}\n\n"
            except Exception as e:
                yield f"data: {json.dumps({'error': sanitize_ai_provider_detail(e, username=getattr(request, 'username', None))}, ensure_ascii=False)}\n\n"

        return StreamingResponse(
            generate(),
            media_type="text/event-stream; charset=utf-8",
            headers={"Cache-Control": "no-cache", "X-Accel-Buffering": "no"},
        )
    except HTTPException:
        raise
    except Exception as e:
        print(f"Chat stream error: {e}")
        raise_for_ai_provider_error(e, prefix="Chatbot-Fehler", username=getattr(request, "username", None))


@app.post("/api/ai/chat")
def chat_endpoint(request: ChatRequest):
    from ai_service import AIService
    try:
        SubscriptionManager.ensure_feature(request.username, "chat")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        context = _get_chat_context(request.username, request.folder_id)
        if not context:
            context = []
        
        # Convert history
        history_dicts = [{"role": msg.role, "content": msg.content} for msg in request.history]
        
        reply_result = AIService.chat(
            content=context, 
            user_message=request.message, 
            history=history_dicts, 
            model_preference=model_pref,
            active_file=request.active_file,
            images=request.images,
            return_meta=True,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "chat",
            reply_result.get("used_model", model_pref or ""),
            reply_result.get("usage"),
        )
        return {
            "status": "success",
            "reply": reply_result["text"],
            "used_model": reply_result.get("used_model", model_pref or ""),
            "usage": reply_result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Chat error: {e}")
        raise_for_ai_provider_error(e, prefix="Chatbot-Fehler", username=getattr(request, "username", None))

@app.post("/api/ai/document-chat")
def document_chat_patch(request: DocumentChatPatchRequest):
    from ai_service import AIService
    try:
        SubscriptionManager.ensure_feature(request.username, "chat")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        target = DataManager.get_file(request.username, request.file_id)
        if not target:
            raise HTTPException(status_code=404, detail="Datei nicht gefunden.")
        content = target.get("content")
        if isinstance(content, (dict, list)):
            content = json.dumps(content, ensure_ascii=False, indent=2)
        content = str(content or "")
        history_dicts = [{"role": msg.role, "content": msg.content} for msg in request.history]
        patch_result = AIService.refine_document_with_chat(
            document_content=content,
            user_message=request.message,
            history=history_dicts,
            model_preference=model_pref,
            images=request.images,
            return_meta=True,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "document_chat",
            patch_result.get("used_model", model_pref or ""),
            patch_result.get("usage"),
        )
        return {
            "status": "success",
            "patch": patch_result["patch"],
            "used_model": patch_result.get("used_model", model_pref or ""),
            "usage": patch_result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Document chat error: {e}")
        raise_for_ai_provider_error(e, prefix="Dokument-Chat-Fehler", username=getattr(request, "username", None))


@app.post("/api/ai/edit-selection")
def edit_selection(request: SelectionEditRequest):
    from ai_service import AIService
    try:
        SubscriptionManager.ensure_feature(request.username, "chat")
        ensure_minimum_tokens(request.username, 1)
        _configure_genai(request.username)
        model_pref = resolve_model_preference(request.username, request.model_preference)
        selected = (request.selected_text or "").strip()
        instruction = (request.instruction or "").strip()
        if not selected:
            raise HTTPException(status_code=400, detail="Keine Textauswahl übergeben.")
        if not instruction:
            raise HTTPException(status_code=400, detail="Keine Anweisung übergeben.")
        result = AIService.edit_selected_text(
            selected_text=selected,
            instruction=instruction,
            surrounding_context=(request.surrounding_context or ""),
            model_preference=model_pref,
            return_meta=True,
        )
        charge = deduct_tokens_by_usage(
            request.username,
            "selection_edit",
            result.get("used_model", model_pref or ""),
            result.get("usage"),
        )
        return {
            "status": "success",
            "replacement_text": result["text"],
            "used_model": result.get("used_model", model_pref or ""),
            "usage": result.get("usage", {}),
            **charge,
        }
    except HTTPException:
        raise
    except Exception as e:
        print(f"Selection edit error: {e}")
        raise_for_ai_provider_error(e, prefix="Selektions-Bearbeitung", username=getattr(request, "username", None))


@app.post("/api/ai/tts-preview")
def tts_preview(request: TtsPreviewRequest):
    from media_pipeline import openai_tts_speech_mp3
    try:
        ensure_minimum_tokens(request.username, 1)
        voice = (request.voice or "alloy").strip().lower()
        text = (request.text or "").strip()
        instructions = None
        from podcast_dialogue import (
            PODCAST_VOICES,
            spoken_podcast_line,
            style_for_voice,
            tts_instructions_for_turn,
        )
        instructions = None
        if voice in PODCAST_VOICES:
            speaker = "ALEX" if voice in {"aoede", "leda", "zephyr"} else "SAM"
            if not text:
                text = (
                    "Warte mal… [lacht leise] also genau, man merkt sich das am besten "
                    "an einem kleinen Beispiel aus dem Alltag. "
                    "Soll ich das nochmal ganz einfach erklären?"
                )
            instructions = tts_instructions_for_turn(speaker, voice, text)
            text = spoken_podcast_line(text)
        else:
            if not text:
                text = (
                    "Hallo, das ist eine kurze Stimmprobe. "
                    "So klingt diese Stimme in Blop Study."
                )
            instructions = style_for_voice(voice, "ALEX")
        mp3 = openai_tts_speech_mp3(text, voice=voice, instructions=instructions)
        return Response(content=mp3, media_type="audio/mpeg")
    except HTTPException:
        raise
    except Exception as e:
        print(f"TTS preview error: {e}")
        raise_for_ai_provider_error(e, prefix="TTS-Vorschau", username=getattr(request, "username", None))


@app.post("/api/ai/podcast")
def create_podcast(request: PodcastRequest):
    """Startet Podcast-Erstellung im Hintergrund (vermeidet HTTP-502 durch Proxy-Timeouts)."""
    try:
        SubscriptionManager.ensure_feature(request.username, "podcast")
        ensure_minimum_tokens(request.username, 2)
    except HTTPException:
        raise
    job_id = str(uuid.uuid4())
    with _PODCAST_JOBS_LOCK:
        _podcast_prune_jobs_locked()
        _PODCAST_JOBS[job_id] = {
            "status": "pending",
            "username": request.username,
            "created_at": time.time(),
        }
    DataManager.save_background_job(
        job_id, "podcast", request.username, "pending"
    )
    thread = threading.Thread(
        target=_podcast_job_worker,
        args=(
            job_id,
            request.username,
            request.folder_id,
            request.model_preference,
            request.tts_voice,
            request.tts_voice_b,
            request.focus or "",
            request.included_file_ids,
        ),
        daemon=True,
    )
    thread.start()
    return JSONResponse(
        status_code=202,
        content={
            "status": "accepted",
            "job_id": job_id,
        },
    )


@app.get("/api/ai/podcast/status/{job_id}")
def podcast_job_status(job_id: str, username: str):
    row = DataManager.get_background_job(job_id, username)
    with _PODCAST_JOBS_LOCK:
        job = _PODCAST_JOBS.get(job_id)
    if job and job.get("username") == username:
        status = job.get("status")
        if status == "pending":
            return {"status": "pending"}
        if status == "error":
            return {"status": "error", "detail": job.get("detail") or "Unbekannter Fehler."}
        if status == "done":
            return {
                "status": "done",
                "file_id": job["file_id"],
                "filename": job["filename"],
                "tts_voice": job.get("tts_voice", "alloy"),
                "used_model": job.get("used_model", ""),
                "usage": job.get("usage", {}),
                "tokens_charged": job.get("tokens_charged"),
                "remaining_tokens": job.get("remaining_tokens"),
                "usage_estimated": job.get("usage_estimated"),
            }
        return {"status": "pending"}
    if row and row.get("job_type") == "podcast":
        st = row.get("status")
        if st == "error":
            return {
                "status": "error",
                "detail": row.get("detail") or "Unbekannter Fehler.",
            }
        if st == "done":
            r = row.get("result") or {}
            return {
                "status": "done",
                "file_id": r.get("file_id"),
                "filename": r.get("filename"),
                "tts_voice": r.get("tts_voice", "alloy"),
                "used_model": r.get("used_model", ""),
                "usage": r.get("usage") or {},
                "tokens_charged": r.get("tokens_charged"),
                "remaining_tokens": r.get("remaining_tokens"),
                "usage_estimated": r.get("usage_estimated"),
            }
        if st == "pending":
            return {"status": "pending"}
    raise HTTPException(status_code=404, detail="Unbekannter oder abgelaufener Auftrag.")


@app.post("/api/ai/learning-video")
def create_learning_video(request: LearningVideoRequest):
    """Startet Lernvideo-Erstellung im Hintergrund (vermeidet HTTP-502 durch Proxy-Timeouts)."""
    try:
        SubscriptionManager.ensure_feature(request.username, "learning_video")
        ensure_minimum_tokens(request.username, 3)
    except HTTPException:
        raise
    job_id = str(uuid.uuid4())
    lv_opts = _normalize_learning_video_options(request)
    with _LEARNING_VIDEO_JOBS_LOCK:
        _learning_video_prune_jobs_locked()
        _LEARNING_VIDEO_JOBS[job_id] = {
            "status": "pending",
            "username": request.username,
            "created_at": time.time(),
        }
    DataManager.save_background_job(
        job_id, "learning_video", request.username, "pending"
    )
    thread = threading.Thread(
        target=_learning_video_job_worker,
        args=(
            job_id,
            request.username,
            request.folder_id,
            request.model_preference,
            lv_opts,
            request.included_file_ids,
        ),
        daemon=True,
    )
    thread.start()
    return JSONResponse(
        status_code=202,
        content={
            "status": "accepted",
            "job_id": job_id,
        },
    )


@app.get("/api/ai/learning-video/status/{job_id}")
def learning_video_job_status(job_id: str, username: str):
    row = DataManager.get_background_job(job_id, username)
    with _LEARNING_VIDEO_JOBS_LOCK:
        job = _LEARNING_VIDEO_JOBS.get(job_id)
    if job and job.get("username") == username:
        status = job.get("status")
        if status == "pending":
            return {"status": "pending"}
        if status == "error":
            return {"status": "error", "detail": job.get("detail") or "Unbekannter Fehler."}
        if status == "done":
            return {
                "status": "done",
                "file_id": job["file_id"],
                "filename": job["filename"],
                "title": job["title"],
                "used_model": job.get("used_model", ""),
                "usage": job.get("usage", {}),
                "tokens_charged": job.get("tokens_charged"),
                "remaining_tokens": job.get("remaining_tokens"),
                "usage_estimated": job.get("usage_estimated"),
            }
        return {"status": "pending"}
    if row and row.get("job_type") == "learning_video":
        st = row.get("status")
        if st == "error":
            return {
                "status": "error",
                "detail": row.get("detail") or "Unbekannter Fehler.",
            }
        if st == "done":
            r = row.get("result") or {}
            return {
                "status": "done",
                "file_id": r.get("file_id"),
                "filename": r.get("filename"),
                "title": r.get("title"),
                "used_model": r.get("used_model", ""),
                "usage": r.get("usage") or {},
                "tokens_charged": r.get("tokens_charged"),
                "remaining_tokens": r.get("remaining_tokens"),
                "usage_estimated": r.get("usage_estimated"),
            }
        if st == "pending":
            return {"status": "pending"}
    raise HTTPException(status_code=404, detail="Unbekannter oder abgelaufener Auftrag.")


def _marketing_prune_exports() -> None:
    now_ts = time.time()
    stale_ids = []
    with _MARKETING_EXPORTS_LOCK:
        for export_id, payload in _MARKETING_EXPORTS.items():
            if now_ts - float(payload.get("created_at", now_ts)) > _MARKETING_EXPORT_TTL_SEC:
                stale_ids.append(export_id)
        for export_id in stale_ids:
            _MARKETING_EXPORTS.pop(export_id, None)


def _marketing_copy_for_language(language: str) -> Dict[str, str]:
    lang = (language or "de").strip().lower()
    if lang == "en":
        return {
            "name": "English",
            "intro": "Welcome to the Blop devlog! Stay tuned to see which awesome feature we shipped today!",
            "outro": "What do you think about this feature? Got more ideas for Blop? Drop them in the comments!",
        }
    if lang == "tr":
        return {
            "name": "Turkish",
            "intro": "Blop gelistirici gunlugune hos geldiniz! Bugun hangi harika ozelligi ekledigimizi gormek icin takipte kalin!",
            "outro": "Bu ozellik hakkinda ne dusunuyorsunuz? Blop icin baska fikirleriniz var mi? Yorumlara yazin!",
        }
    if lang == "es":
        return {
            "name": "Spanish",
            "intro": "Bienvenidos al devlog de Blop! Quedate para ver que funcion brutal agregamos hoy!",
            "outro": "Que opinas de esta funcion? Tienes mas ideas para Blop? Dejalas en los comentarios!",
        }
    return {
        "name": "Deutsch",
        "intro": "Willkommen zum Blop-Devlog! Bleibt dran, wenn ihr sehen wollt, welches krasse Feature heute dazugekommen ist!",
        "outro": "Was haltet ihr von diesem Feature? Habt ihr noch weitere Ideen fuer Blop? Schreibt es mir in die Kommentare!",
    }


def _marketing_generate_script(bulletpoints: str, language: str) -> str:
    copy = _marketing_copy_for_language(language)
    intro = copy["intro"]
    outro = copy["outro"]
    if not genai.api_key_configured():
        return f"{intro}\n\nHeute im Devlog:\n{bulletpoints.strip()}\n\n{outro}"

    prompt = (
        f"Schreibe ein kurzes Devlog-Skript fuer Social Media in {copy['name']}.\n"
        "Schreibstil: natuerlich gesprochen, wie ein echter Creator — kurze Saetze, leichte Umgangssprache, "
        "keine steifen Formulierungen wie 'es soll'/'man soll'. Vermeide KI-Floskeln.\n"
        "Nutze exakt diese Struktur:\n"
        "1) Intro-Hook als erste Zeile\n"
        "2) Hauptteil auf Basis der Stichpunkte\n"
        "3) Community-CTA als letzte Zeile\n\n"
        "INTRO (muss woertlich enthalten sein):\n"
        f"{intro}\n\n"
        "OUTRO (muss woertlich enthalten sein):\n"
        f"{outro}\n\n"
        f"Stichpunkte:\n{bulletpoints.strip()}\n"
    )
    try:
        text = genai.complete_chat(
            messages=[{"role": "user", "content": prompt}],
            model="claude-sonnet-5.5",
            temperature=0.7,
            timeout=120,
        ).strip()
    except Exception as exc:
        raise HTTPException(status_code=502, detail=f"OpenRouter Script-Fehler: {exc}") from exc
    if intro not in text:
        text = f"{intro}\n\n{text}"
    if outro not in text:
        text = f"{text}\n\n{outro}"
    return text


def _marketing_split_script_for_tts(script: str, max_segments: int = 10) -> List[str]:
    text = (script or "").strip()
    if not text:
        return []
    parts = re.split(r"(?<=[.!?])\s+", text)
    cleaned = [p.strip() for p in parts if p.strip()]
    if not cleaned:
        return [text]
    if len(cleaned) <= max_segments:
        return cleaned
    merged: List[str] = []
    bucket = ""
    for p in cleaned:
        if not bucket:
            bucket = p
            continue
        if len(bucket) + 1 + len(p) < 420:
            bucket = f"{bucket} {p}"
        else:
            merged.append(bucket)
            bucket = p
    if bucket:
        merged.append(bucket)
    return merged[:max_segments]


def _marketing_tts_segment_instructions(emotion: str, idx: int, total: int) -> str:
    emotion_map = {
        "energetic": "Male voice, conversational creator tone, energetic but still human, micro-variations in emphasis.",
        "confident": "Male voice, confident and friendly, natural pacing, subtle smile in the voice.",
        "calm": "Male voice, calm and warm, natural pauses, intimate podcast vibe.",
        "dramatic": "Male voice, dramatic but still believable, cinematic emphasis without sounding robotic.",
    }
    base = emotion_map.get((emotion or "energetic").strip().lower(), emotion_map["energetic"])
    hooks = [
        "Start slightly excited, then settle into clear storytelling.",
        "Lean into curiosity on key words; keep it punchy.",
        "Use a tiny pause before the biggest claim.",
        "Sound like you are talking to a friend, not reading a script.",
    ]
    tail = [
        "End this segment with forward momentum into the next idea.",
        "Keep consonants crisp but not over-articulated.",
        "Avoid monotone; vary energy slightly across the sentence.",
    ]
    return f"{base} {hooks[idx % len(hooks)]} {tail[(idx + total) % len(tail)]}"


@app.post("/api/ai/marketing-short")
async def create_marketing_short(
    media_files: List[UploadFile] = File(...),
    bulletpoints: str = Form(...),
    video_length_sec: int = Form(30),
    language: str = Form("de"),
    emotion: str = Form("energetic"),
    marketing_auto_mode: str = Form("1"),
):
    from media_pipeline import (
        _has_video_stream,
        combine_media_sequence_with_audio_and_hormozi_subtitles,
        openai_tts_speech_mp3_concat_segments,
        render_marketing_whiteboard_short,
    )

    if not bulletpoints.strip():
        raise HTTPException(status_code=400, detail="Stichpunkte fehlen.")
    if not media_files:
        raise HTTPException(status_code=400, detail="Keine Medien-Dateien erhalten.")
    normalized_length = max(10, min(45, int(video_length_sec or 20)))
    normalized_language = (language or "de").strip().lower()
    if normalized_language not in {"de", "en", "tr", "es"}:
        normalized_language = "de"
    normalized_emotion = (emotion or "energetic").strip().lower()
    if normalized_emotion not in {"energetic", "confident", "calm", "dramatic"}:
        normalized_emotion = "energetic"
    auto_raw = (marketing_auto_mode or "1").strip().lower()
    auto_mode = auto_raw not in {"0", "false", "no", "off"}
    for media in media_files:
        if not (media.content_type or "").startswith(("image/", "video/")):
            raise HTTPException(status_code=400, detail="Nur Bild/Video Upload erlaubt.")

    _marketing_prune_exports()
    with tempfile.TemporaryDirectory(prefix="blop_marketing_") as work_tmp:
        source_paths: List[str] = []
        for idx, media in enumerate(media_files):
            source_name = Path(media.filename or f"upload_{idx}.bin").name
            source_path = os.path.join(work_tmp, f"{idx:02d}_{source_name}")
            with open(source_path, "wb") as f:
                f.write(await media.read())
            source_paths.append(source_path)

        script = _marketing_generate_script(bulletpoints, normalized_language)
        voice = "onyx"
        segments = _marketing_split_script_for_tts(script)
        tts_pairs: List[Tuple[str, str]] = []
        total_seg = len(segments) or 1
        for i, seg in enumerate(segments or [script]):
            tts_pairs.append((seg, _marketing_tts_segment_instructions(normalized_emotion, i, total_seg)))
        audio_bytes = openai_tts_speech_mp3_concat_segments(tts_pairs, voice=voice)
        audio_path = os.path.join(work_tmp, "narration.mp3")
        with open(audio_path, "wb") as f:
            f.write(audio_bytes)

        output_path = os.path.join(work_tmp, "marketing_short.mp4")
        all_images = all(not _has_video_stream(p) for p in source_paths)
        if len(source_paths) <= 2 and all_images and auto_mode:
            render_marketing_whiteboard_short(
                image_paths=source_paths,
                bulletpoints=bulletpoints,
                script_text=script,
                audio_path=audio_path,
                output_mp4_path=output_path,
                target_duration_sec=normalized_length,
                emotion=normalized_emotion,
            )
        else:
            combine_media_sequence_with_audio_and_hormozi_subtitles(
                media_paths=source_paths,
                audio_path=audio_path,
                script_text=script,
                output_mp4_path=output_path,
                target_duration_sec=normalized_length,
                emotion=normalized_emotion,
            )
        with open(output_path, "rb") as f:
            video_bytes = f.read()
        export_id = str(uuid.uuid4())
        with _MARKETING_EXPORTS_LOCK:
            _MARKETING_EXPORTS[export_id] = {
                "video_bytes": video_bytes,
                "script": script,
                "created_at": time.time(),
            }
    return {
        "script": script,
        "video_url": f"/api/ai/marketing-short/video/{export_id}",
        "subtitles_url": f"/api/ai/marketing-short/video/{export_id}",
    }


@app.get("/api/ai/marketing-short/video/{export_id}")
def get_marketing_short_video(export_id: str):
    _marketing_prune_exports()
    with _MARKETING_EXPORTS_LOCK:
        payload = _MARKETING_EXPORTS.get(export_id)
    if not payload:
        raise HTTPException(status_code=404, detail="Video nicht gefunden oder abgelaufen.")
    if payload.get("kind") == "pack_zip":
        raise HTTPException(status_code=404, detail="Ungueltige Video-ID.")
    data = payload.get("video_bytes")
    if not data:
        raise HTTPException(status_code=404, detail="Video nicht gefunden oder abgelaufen.")
    return Response(
        content=data,
        media_type="video/mp4",
        headers={"Content-Disposition": f'inline; filename="marketing_short_{export_id}.mp4"'},
    )


@app.post("/api/ai/marketing-pack")
async def create_marketing_pack(
    media_files: List[UploadFile] = File(...),
    bulletpoints: str = Form(""),
    language: str = Form("de"),
    emotion: str = Form("energetic"),
):
    from marketing_pack import build_marketing_pack

    if not media_files:
        raise HTTPException(status_code=400, detail="Keine Medien-Dateien erhalten.")
    normalized_language = (language or "de").strip().lower()
    if normalized_language not in {"de", "en", "tr", "es"}:
        normalized_language = "de"
    normalized_emotion = (emotion or "energetic").strip().lower()
    if normalized_emotion not in {"energetic", "confident", "calm", "dramatic"}:
        normalized_emotion = "energetic"
    for media in media_files:
        if not (media.content_type or "").startswith(("image/", "video/")):
            raise HTTPException(status_code=400, detail="Nur Bild/Video Upload erlaubt.")

    _marketing_prune_exports()
    try:
        with tempfile.TemporaryDirectory(prefix="blop_marketing_pack_") as work_tmp:
            source_paths: List[str] = []
            for idx, media in enumerate(media_files[:6]):
                source_name = Path(media.filename or f"upload_{idx}.bin").name
                source_path = os.path.join(work_tmp, f"{idx:02d}_{source_name}")
                with open(source_path, "wb") as f:
                    f.write(await media.read())
                source_paths.append(source_path)

            plan_out, zip_bytes, clip_exports = build_marketing_pack(
                source_paths=source_paths,
                bulletpoints=bulletpoints or "",
                language=normalized_language,
                emotion=normalized_emotion,
                work_tmp=work_tmp,
            )

            pack_id = str(uuid.uuid4())
        now_ts = time.time()
        clips_list = plan_out.get("clips", [])
        with _MARKETING_EXPORTS_LOCK:
            for i, (eid, vid_bytes) in enumerate(clip_exports):
                clip_meta = clips_list[i] if i < len(clips_list) and isinstance(clips_list[i], dict) else {}
                script_snip = (clip_meta.get("script") or clip_meta.get("title") or "")[:2000]
                _MARKETING_EXPORTS[eid] = {
                    "video_bytes": vid_bytes,
                    "script": script_snip,
                    "created_at": now_ts,
                }
            _MARKETING_EXPORTS[pack_id] = {
                "kind": "pack_zip",
                "zip_bytes": zip_bytes,
                "created_at": now_ts,
            }

        return {
            "material_summary": plan_out.get("material_summary", ""),
            "extracted_elements": plan_out.get("extracted_elements", []),
            "clips": plan_out.get("clips", []),
            "pack_download_url": f"/api/ai/marketing-pack/download/{pack_id}",
        }
    except HTTPException:
        raise
    except Exception as e:
        msg = str(e).strip() or type(e).__name__
        raise HTTPException(status_code=500, detail=f"Marketing-Pack Fehler: {msg[:1200]}")


@app.get("/api/ai/marketing-pack/download/{pack_id}")
def download_marketing_pack_zip(pack_id: str):
    _marketing_prune_exports()
    with _MARKETING_EXPORTS_LOCK:
        payload = _MARKETING_EXPORTS.get(pack_id)
    if not payload or payload.get("kind") != "pack_zip":
        raise HTTPException(status_code=404, detail="Pack nicht gefunden oder abgelaufen.")
    zb = payload.get("zip_bytes") or b""
    if not zb:
        raise HTTPException(status_code=404, detail="Pack leer oder abgelaufen.")
    return Response(
        content=zb,
        media_type="application/zip",
        headers={"Content-Disposition": f'attachment; filename="marketing_pack_{pack_id}.zip"'},
    )


# ---------------------------------------------------------------------------
# Subscription & Payment endpoints
# ---------------------------------------------------------------------------

class CheckoutRequest(BaseModel):
    tier: str
    interval: str = "month"  # "month" or "year"


class PayPalCreateRequest(BaseModel):
    tier: str
    interval: str = "month"


class AdminSetSubscriptionRequest(BaseModel):
    tier: str
    status: str = "active"
    provider: str = "admin"
    months: int = 1


class AdminSetTierRequest(BaseModel):
    display_name: str
    price_monthly_eur: float
    price_yearly_eur: float
    tokens_monthly: int
    is_admin_only: bool = False
    is_default: bool = False


class AdminSetFeatureRequest(BaseModel):
    allowed: bool


class AdminStripeReconcileRequest(BaseModel):
    apply: bool = False


class AdminStripeRepairRequest(BaseModel):
    username: str
    subscription_id: str


@app.get("/api/subscription/tiers")
def list_subscription_tiers():
    """Public list of available tiers and their features."""
    tiers = SubscriptionManager.get_tiers()
    all_features = SubscriptionManager.get_all_features()
    out = []
    for tier in tiers:
        if tier.get("is_admin_only"):
            continue
        name = tier.get("name")
        out.append({
            **tier,
            "features": all_features.get(name, {}),
        })
    return {"tiers": out}


@app.get("/api/subscription/status")
def get_subscription_status(http_request: Request, username: str, session_id: str = ""):
    """Returns current subscription status and publishable payment keys."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    sub = SubscriptionManager.get_user_subscription(user)
    return {
        "username": user,
        "subscription": sub,
        "stripe_publishable_key": payment_manager.stripe_publishable_key(),
        "paypal_client_id": payment_manager.paypal_client_id(),
    }


@app.post("/api/subscription/checkout")
def create_subscription_checkout(http_request: Request, request: CheckoutRequest, session_id: str = ""):
    """Creates a Stripe Checkout session for Pro/Premium."""
    user = require_session_user(http_request, session_id=session_id or None)
    user_record = AuthManager.get_user(user)
    email = user_record.get("email") if user_record else ""
    return payment_manager.create_checkout_session(
        username=user,
        email=email or "",
        tier=request.tier,
        interval=request.interval,
    )


@app.post("/api/subscription/sync")
def sync_subscription(http_request: Request, session_id: str = ""):
    """Synchronize the authenticated account with active Stripe subscriptions by email."""
    user = require_session_user(http_request, session_id=session_id or None)
    user_record = AuthManager.get_user(user)
    email = (user_record or {}).get("email") or ""
    return payment_manager.sync_stripe_subscription(user, email)


@app.post("/api/subscription/cancel")
def cancel_subscription(http_request: Request, session_id: str = ""):
    """Cancel the authenticated Stripe subscription at the end of its billing period."""
    user = require_session_user(http_request, session_id=session_id or None)
    return payment_manager.cancel_stripe_subscription(user)


@app.post("/api/subscription/confirm-checkout")
def confirm_subscription_checkout(
    http_request: Request,
    checkout_session_id: str = Body(..., embed=True),
    session_id: str = "",
):
    """Synchronize a paid Stripe checkout even if webhook delivery is delayed."""
    user = require_session_user(http_request, session_id=session_id or None)
    return payment_manager.reconcile_checkout_session(user, checkout_session_id)


@app.post("/api/subscription/portal")
def create_subscription_portal(http_request: Request, username: str, session_id: str = ""):
    """Creates a Stripe Customer Portal session."""
    user = require_session_user(http_request, session_id=session_id or None, username=username or None)
    sub = SubscriptionManager.get_user_subscription(user)
    customer_id = sub.get("provider_customer_id")
    if not customer_id:
        raise HTTPException(status_code=400, detail="Kein Stripe-Kundenkonto vorhanden.")
    return payment_manager.create_portal_session(user, customer_id)


@app.post("/api/subscription/webhook")
async def stripe_webhook(request: Request):
    """Stripe webhook for subscription lifecycle events."""
    payload = await request.body()
    sig_header = request.headers.get("stripe-signature", "")
    return payment_manager.handle_stripe_webhook(payload, sig_header)


@app.post("/api/subscription/paypal/create")
def create_paypal_subscription_order(http_request: Request, request: PayPalCreateRequest, session_id: str = ""):
    """Creates a one-time PayPal order for a subscription period."""
    user = require_session_user(http_request, session_id=session_id or None)
    return payment_manager.create_paypal_order(
        username=user,
        tier=request.tier,
        interval=request.interval,
    )


@app.post("/api/subscription/paypal/capture")
def capture_paypal_subscription_order(http_request: Request, order_id: str = Body(..., embed=True), session_id: str = ""):
    """Captures a PayPal order and activates the subscription."""
    user = require_session_user(http_request, session_id=session_id or None)
    return payment_manager.capture_paypal_order(order_id, user)


# --- Admin endpoints ---

@app.get("/api/admin/subscriptions/health")
def admin_subscription_health(http_request: Request, admin_username: str, session_id: str = ""):
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return payment_manager.stripe_subscription_health()


@app.post("/api/admin/subscriptions/reconcile")
def admin_reconcile_subscriptions(
    http_request: Request,
    request: AdminStripeReconcileRequest,
    admin_username: str = "",
    session_id: str = "",
):
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return payment_manager.admin_reconcile_stripe_subscriptions(request.apply)


@app.post("/api/admin/subscriptions/repair")
def admin_repair_subscription(
    http_request: Request,
    request: AdminStripeRepairRequest,
    admin_username: str = "",
    session_id: str = "",
):
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    if not AuthManager.get_user(request.username):
        raise HTTPException(status_code=404, detail="Blop-Nutzer nicht gefunden.")
    return payment_manager.admin_repair_stripe_subscription(request.username, request.subscription_id)


@app.get("/api/admin/tiers")
def admin_list_tiers(http_request: Request, admin_username: str, session_id: str = ""):
    """Admin: list all tiers including admin-only ones."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    all_features = SubscriptionManager.get_all_features()
    tiers = SubscriptionManager.get_tiers()
    # include admin-only tiers as well
    db = SubscriptionManager._get_db()
    if db:
        try:
            res = db.table("subscription_tiers").select("*").execute()
            tiers = sorted(
                res.data,
                key=lambda t: (not t.get("is_default", False), t.get("price_monthly_eur", 0), t.get("name")),
            )
        except Exception as exc:
            print(f"admin_list_tiers error: {exc}")
    return {
        "tiers": [{**tier, "features": all_features.get(tier.get("name"), {})} for tier in tiers]
    }

@app.get("/api/admin/subscriptions")
def admin_list_subscriptions(http_request: Request, admin_username: str, session_id: str = ""):
    """Admin: list all subscriptions."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    db = SubscriptionManager._get_db()
    if not db:
        raise HTTPException(status_code=500, detail="Datenbank nicht erreichbar")
    try:
        users_res = db.table("users").select("username").execute()
        subscriptions_res = db.table("subscriptions").select("*").execute()
        subscriptions_by_user = {row["username"]: row for row in subscriptions_res.data}
        rows = []
        for account in users_res.data:
            username = account["username"]
            rows.append(subscriptions_by_user.get(username) or {
                "username": username,
                "tier": "free",
                "status": "active",
                "provider": "none",
                "current_period_start": None,
                "current_period_end": None,
                "cancel_at_period_end": False,
            })
        return {"subscriptions": rows}
    except Exception as exc:
        print(f"admin_list_subscriptions error: {exc}")
        raise HTTPException(status_code=500, detail="Fehler beim Laden der Abos.")


@app.put("/api/admin/subscriptions/{username}")
def admin_set_subscription(
    http_request: Request,
    username: str,
    request: AdminSetSubscriptionRequest,
    admin_username: str = "",
    session_id: str = "",
):
    """Admin: change a user's subscription tier/period."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")

    now = datetime.now(timezone.utc)
    period_end = now + timedelta(days=30 * request.months)
    return SubscriptionManager.set_user_subscription(
        username=username,
        tier=request.tier,
        status=request.status,
        provider=request.provider,
        current_period_start=now,
        current_period_end=period_end,
        reset_tokens=True,
    )


@app.post("/api/admin/subscriptions/{username}/custom")
def admin_grant_custom_subscription(
    http_request: Request,
    username: str,
    request: AdminSetSubscriptionRequest,
    admin_username: str = "",
    session_id: str = "",
):
    """Admin: grant a custom subscription (admin-only tier) to a user."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")

    now = datetime.now(timezone.utc)
    period_end = now + timedelta(days=30 * request.months)
    return SubscriptionManager.set_user_subscription(
        username=username,
        tier=request.tier,
        status=request.status,
        provider="admin",
        current_period_start=now,
        current_period_end=period_end,
        reset_tokens=True,
    )


@app.put("/api/admin/tiers/{name}")
def admin_upsert_tier(
    http_request: Request,
    name: str,
    request: AdminSetTierRequest,
    admin_username: str = "",
    session_id: str = "",
):
    """Admin: create or update a subscription tier."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return SubscriptionManager.upsert_tier(
        name=name,
        display_name=request.display_name,
        price_monthly_eur=request.price_monthly_eur,
        price_yearly_eur=request.price_yearly_eur,
        tokens_monthly=request.tokens_monthly,
        is_admin_only=request.is_admin_only,
        is_default=request.is_default,
    )


@app.put("/api/admin/features/{tier_name}/{feature_key}")
def admin_set_feature(
    http_request: Request,
    tier_name: str,
    feature_key: str,
    request: AdminSetFeatureRequest,
    admin_username: str = "",
    session_id: str = "",
):
    """Admin: allow/disallow a feature for a tier."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return SubscriptionManager.set_feature(tier_name, feature_key, request.allowed)


@app.delete("/api/admin/tiers/{name}")
def admin_delete_tier(
    http_request: Request,
    name: str,
    admin_username: str = "",
    session_id: str = "",
):
    """Admin: delete a custom tier."""
    user = require_session_user(http_request, session_id=session_id or None, username=admin_username or None)
    admin_record = AuthManager.get_user(user)
    if not admin_record or not admin_record.get("is_admin"):
        raise HTTPException(status_code=403, detail="Nur für Admins")
    return SubscriptionManager.delete_tier(name)


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    port = int(os.environ.get("PORT", 8000))
    uvicorn.run("main:app", host="0.0.0.0", port=port, reload=True)
