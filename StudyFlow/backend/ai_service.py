import os
import re
from datetime import date, datetime
from genai_warnings import suppress_known_google_warnings

suppress_known_google_warnings()
import openrouter_genai as genai
import json
import time
from typing import List, Dict, Any, Optional, Tuple

from openrouter_genai import RequestOptions
from math_normalize import MATH_POWER_INSTRUCTIONS, heal_broken_unit_powers, normalize_math_powers
from model_router import (
    estimate_content_size,
    get_routing_tier,
    get_tokens_remaining,
    is_auto_model_preference,
    resolve_model_preference,
    route_model,
)
from material_profile import detect_material_profile

# Text models go through OpenRouter. The key is also read again on each request.
api_key = os.environ.get("OPENROUTER_API_KEY")
if api_key:
    genai.configure(api_key=api_key)


_PREFERRED_MODELS = [
    "gemini-3.8-flash",
    "gemini-3.7-flash",
    "claude-sonnet-5.5",
    "gpt-6.1-sol",
    "gemini-3.5-flash",
    "gemini-3-flash",
    "gemini-2.5-flash",  # aliased → 3.5-flash
    "gemini-2.5-flash-lite",
    "gemini-3.5-flash-lite",
    "gemini-3.1-pro",
    "gemini-2.5-pro",
    "gemini-2.0-flash",
    "gemini-1.5-flash",
    "gemini-1.5-flash-8b",
    "gemini-2.0-pro-exp",
    "gemini-1.5-pro",
    "gemini-pro",
]


def model_for_task(task: str, model_preference: str = None, content=None) -> str:
    """Explicit fixed UI/settings model wins. Auto modes use adaptive routing."""
    size = estimate_content_size(content) if content is not None else 0
    pref = (model_preference or "").strip()
    if pref and not is_auto_model_preference(pref):
        return resolve_model_preference(pref)
    return route_model(
        task,
        pref or None,
        get_routing_tier(),
        size,
        tokens_remaining=get_tokens_remaining(),
    )


def get_best_model(model_preference: str = None, content_size: int = 0) -> str:
    """Pick a model id. Explicit fixed choice wins; otherwise adaptive general routing."""
    pref = (model_preference or "").strip()
    if pref and not is_auto_model_preference(pref):
        return resolve_model_preference(pref)
    return route_model(
        "general",
        pref or None,
        get_routing_tier(),
        content_size,
        tokens_remaining=get_tokens_remaining(),
    )


# Safety Settings - Allow all content to prevent blocking of valid study materials
SAFETY_SETTINGS = [
    {"category": "HARM_CATEGORY_HARASSMENT", "threshold": "BLOCK_NONE"},
    {"category": "HARM_CATEGORY_HATE_SPEECH", "threshold": "BLOCK_NONE"},
    {"category": "HARM_CATEGORY_SEXUALLY_EXPLICIT", "threshold": "BLOCK_NONE"},
    {"category": "HARM_CATEGORY_DANGEROUS_CONTENT", "threshold": "BLOCK_NONE"},
]

# Große JSON-Storyboards brauchen oft >60s; sonst 504 / DeadlineExceeded vom API-Client.
LEARNING_VIDEO_STORYBOARD_TIMEOUT_SEC = 600.0


def _is_transient_storyboard_error(exc: BaseException) -> bool:
    raw = (repr(exc) + " " + str(exc)).lower()
    return (
        "504" in raw
        or "503" in raw
        or "timed out" in raw
        or "timeout" in raw
        or "deadline exceeded" in raw
        or "unavailable" in raw
    )


def _is_storyboard_model_fallback_error(exc: BaseException) -> bool:
    """Transient API issues or model unavailable (404, deprecated) — try next candidate."""
    if _is_transient_storyboard_error(exc):
        return True
    raw = (repr(exc) + " " + str(exc)).lower()
    return (
        "404" in raw
        or "not found" in raw
        or "no longer available" in raw
        or "not available for new users" in raw
    )


def _learning_video_storyboard_send_message(chat: Any, content: Any) -> Any:
    """Gemini chat.send_message mit langem Timeout; mehrere Retries bei 503/504/Timeout mit Backoff."""
    opts = RequestOptions(timeout=LEARNING_VIDEO_STORYBOARD_TIMEOUT_SEC)
    last_exc: Optional[BaseException] = None
    backoff_sec = (4.0, 12.0)
    for attempt in range(3):
        try:
            return chat.send_message(
                content,
                safety_settings=SAFETY_SETTINGS,
                request_options=opts,
            )
        except Exception as e:
            last_exc = e
            transient = _is_transient_storyboard_error(e)
            if attempt < 2 and transient:
                delay = backoff_sec[attempt]
                print(f"Learning video storyboard: retry after API error ({e}) in {delay:.0f}s")
                time.sleep(delay)
                continue
            raise
    if last_exc:
        raise last_exc
    raise RuntimeError("Learning video storyboard: send_message failed without exception")


def _learning_video_storyboard_model_candidates(
    model_preference: Optional[str],
    content_size: int = 0,
) -> List[str]:
    """Storyboard chain: env override, explicit user model, else adaptive primary + fallbacks."""
    env_first = os.environ.get("LEARNING_VIDEO_STORYBOARD_MODEL", "").strip()
    if env_first:
        resolved = resolve_model_preference(env_first)
        pool: List[str] = [resolved]
        for m in (
            "gemini-3.7-flash",
            "claude-sonnet-5.5",
            "gemini-3.5-flash",
        ):
            if m not in pool:
                pool.append(m)
        return pool

    mp = (model_preference or "").strip()
    if mp:
        primary = resolve_model_preference(mp)
        pool = [primary]
        for m in ("gemini-3.7-flash", "claude-sonnet-5.5", "gemini-3.5-flash"):
            if m not in pool:
                pool.append(m)
        return pool

    primary = route_model("learning_video", None, get_routing_tier(), content_size)
    pool = [primary]
    for m in ("gemini-3.7-flash", "claude-sonnet-5.5", "gemini-3.5-flash"):
        if m not in pool:
            pool.append(m)
    return pool


def _learning_video_storyboard_error_hint(exc: BaseException) -> str:
    """Deutschsprachiger Hinweis für typische API-Fehler (504, Timeout)."""
    if _is_transient_storyboard_error(exc):
        return (
            "Die KI-Anfrage für das Storyboard hat zu lange gedauert oder der Dienst war kurzüberlastet. "
            "Das Backend versucht automatisch schnellere Modelle; falls es weiterhin scheitert: weniger Szenen, "
            "kürzere Erzähltiefe oder später erneut versuchen."
        )
    return str(exc)


# In alle mathematisch/naturwissenschaftlich relevanten Prompts einfügen (Rechenfehler in Musterlösungen vermeiden).
MATH_LAYOUT_INSTRUCTIONS = """
MARKDOWN- UND LATEX-LAYOUT (verbindlich):
- Display-Mathe IMMER auf eigenen Zeilen: Leerzeile, dann $$, Formel, $$, Leerzeile. Niemals $$ mitten in einem Fließtext-Satz und niemals #### oder --- INNEN in einer $$...$$-Umgebung.
- Jede Display-Formel SOFORT mit $$ schließen. Niemals Fließtext, Markdown (**fett**), Aufgabenköpfe („Gegeben:“) oder Überschriften INNERHALB von $...$ / $$...$$.
- Sterne in Exponenten als ^{*}, niemals ^{**}. Markdown-Fett (**…**) gehört NUR außerhalb von Math.
- Überschriften (##, ###, ####) und Trennlinien (---) stehen allein am Zeilenanfang.
- Doppelbrüche, \\sum, \\oint, \\int IMMER als Blockformel $$...$$, nie inline $...$.
- Bevorzuge $...$ / $$...$$; wenn \\[ \\] / \\( \\) vorkommen, müssen sie korrekt geschlossen sein.
- KEINE ASCII-Kunst und kein PlantUML.
- PAPs / Flussdiagramme / Algorithmen: NUR als Mermaid:
  ```mermaid
  flowchart TD
    Start((Start)) --> Eingabe[/Eingabe/]
    Eingabe --> Entscheidung{Bedingung?}
    Entscheidung -->|ja| Prozess[Verarbeitung]
    Entscheidung -->|nein| Ende((Ende))
    Prozess --> Ende
  ```
- PAP-/Flowchart-Regeln: Fence-Label `mermaid` (oder `pap`); Header `flowchart TD` (lieber kompakt vertikal) oder `flowchart LR`; Kanten NUR als `-->` (nie einzelnes `->`); JEDE Kante in eigener Zeile (`A --> B`, nie `A --> B --> C`); Formeln/Klammern/Schrägstriche in Labels IMMER in Anführungszeichen, z. B. `CalcA["a = (a + b) / 2"]`, `D{"x < 0?"}`; Formen: `Start((Start))`, `P["Prozess"]`, `E{"Entscheidung?"}`, `IO[/"Eingabe"/]`; kein HTML/`<br>` in Labels — kurze einzeilige Texte; max. 10 Knoten pro Diagramm (sonst aufteilen); keine leeren Dummy-Knoten.
- Elektrische Schaltpläne / Netzwerke / Ersatzschaltbilder: NIEMALS als Mermaid-Flowchart-Kästchen (Uq/Ri als Boxen ist verboten). Stattdessen SVG-Fence mit echten Schaltsymbolen:
  ```svg
  <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 560 240" role="img">
    <!-- Beispiel: Realspannungsquelle Uq + Ri, Klemmen A/B, Last RL -->
    <rect x="40" y="40" width="160" height="160" fill="none" stroke="#94A3B8" stroke-dasharray="4 3"/>
    <text x="120" y="32" text-anchor="middle" fill="#CBD5E1" font-size="13">Realspannungsquelle</text>
    <circle cx="90" cy="120" r="22" fill="none" stroke="#E8EEF8" stroke-width="2"/>
    <text x="90" y="124" text-anchor="middle" fill="#E8EEF8" font-size="14">Uq</text>
    <line x1="112" y1="120" x2="150" y2="120" stroke="#E8EEF8" stroke-width="2"/>
    <rect x="150" y="108" width="40" height="24" fill="none" stroke="#E8EEF8" stroke-width="2"/>
    <text x="170" y="100" text-anchor="middle" fill="#E8EEF8" font-size="13">Ri</text>
    <line x1="190" y1="120" x2="260" y2="120" stroke="#E8EEF8" stroke-width="2"/>
    <circle cx="260" cy="120" r="4" fill="#E8EEF8"/>
    <text x="260" y="108" text-anchor="middle" fill="#9EC5FF" font-size="12">A</text>
    <line x1="260" y1="120" x2="340" y2="120" stroke="#E8EEF8" stroke-width="2"/>
    <rect x="340" y="70" width="28" height="100" fill="none" stroke="#E8EEF8" stroke-width="2"/>
    <text x="392" y="124" fill="#E8EEF8" font-size="13">RL</text>
    <line x1="354" y1="170" x2="354" y2="200" stroke="#E8EEF8" stroke-width="2"/>
    <line x1="90" y1="200" x2="354" y2="200" stroke="#E8EEF8" stroke-width="2"/>
    <line x1="90" y1="142" x2="90" y2="200" stroke="#E8EEF8" stroke-width="2"/>
    <circle cx="260" cy="200" r="4" fill="#E8EEF8"/>
    <text x="260" y="220" text-anchor="middle" fill="#9EC5FF" font-size="12">B</text>
  </svg>
  ```
- SVG-Regeln: viewBox setzen; stroke/fill hell (#E8EEF8 / #9EC5FF) auf dunklem Hintergrund; Spannungsquelle = Kreis mit ± oder Uq; Widerstand = Rechteck oder Zickzack mit Label; Klemmen als Punkte A/B; gestrichelter Rahmen nur für „ideale/reale Quelle“-Gruppierung; keine Scripts, kein Fremd-HTML.
"""

MATH_ACCURACY_INSTRUCTIONS = """
NUMERISCHE GENAUIGKEIT UND PLAUSIBILITÄT (verbindlich, sobald Zahlen, Funktionen, Ableitungen, Integrale oder Modelle vorkommen):
- Leite jede behauptete Zahl und jedes Näherungsergebnis Schritt für Schritt aus den gegebenen Formeln ab. Zeige explizite Zwischenergebnisse (z. B. Potenzen von $e$, Produkte, Summen im Nenner), bevor du dividierst oder rundest. Keine Endwerte raten oder „aus dem Gedächtnis“ erfinden.
- Wenn sich ein Zwischenwert ändert, müssen alle folgenden Werte (Differenzenquotient, Gleichungen, Lösungen von CAS-Aufgaben) konsistent neu berechnet werden — keine inkonsistente Kette.
- Nach dem Lösen von Gleichungen oder beim Nennen einer konkreten Stelle $x$: immer eine kurze PROBE — setze den Wert in die passende Originalfunktion, die Ableitung oder die Ausgangsgleichung ein und zeige, dass das Ergebnis (bis auf Rundung) stimmt. Beispiel: Bei „$f'(x) = k$“ das gefundene $x$ in $f'(x)$ einsetzen und mit $k$ vergleichen.
- Unterscheide streng: durchschnittliche Änderungsrate / Differenzenquotient über ein Intervall vs. momentane Änderungsrate / Ableitung an einem Punkt — nicht verwechseln und nicht dieselbe Zahl ohne Begründung für beides verwenden.
- Rundung transparent machen (Zwischenergebnisse mit ausreichend Stellen); wo sinnvoll, exakte Brüche oder algebraische Ausdrücke angeben.
- Wenn du dir bei einer komplexen Zahl nicht sicher bist: den exakten Ausdruck angeben und ausdrücklich zur Nachrechnung mit dem Taschenrechner auffordern — lieber ehrlich als falsch.
- Vor dem Abschluss: kurze Plausibilitätsprüfung (Größenordnung, Monotonie, Randwerte, ob das Ergebnis zum Modell passt).
""" + MATH_POWER_INSTRUCTIONS + MATH_LAYOUT_INSTRUCTIONS


_INLINE_TOC_RE = re.compile(
    r"(?im)^#{1,3}\s+inhaltsverzeichnis\s*\n(?:[ \t]*(?:[-*+]|\d+[.)])[ \t]+.*\n?)+",
)
_TRAILING_EMPTY_BULLET_RE = re.compile(r"\n\s*[-*+]\s*$")


def _strip_inline_toc_and_empty_bullets(text: str) -> str:
    """Drop LLM-written markdown TOCs and dangling list markers at EOF."""
    t = text or ""
    t = _INLINE_TOC_RE.sub("\n", t)
    t = _TRAILING_EMPTY_BULLET_RE.sub("", t)
    return t.strip()


_MATH_PROSE_LEAK_RE = re.compile(
    r"^(?:#{1,6}\s|\*\*[A-Za-zÄÖÜäöü]|\*\*(?:Task|Aufgabe|Gegeben|Gesucht|Ansatz|Lösung))"
    r"|\b(?:gegeben|gesucht|ansatz|lösung(?:sweg)?)\s*:",
    re.IGNORECASE | re.MULTILINE,
)


def _looks_like_math_prose_leak(body: str) -> bool:
    """True if a 'math' body clearly contains markdown/prose that broke KaTeX."""
    b = body or ""
    if len(b) > 800:
        return True
    if _MATH_PROSE_LEAK_RE.search(b):
        return True
    if b.count("**") >= 2:
        return True
    if b.count("\n") >= 8 and re.search(r"(?i)\b(und|oder|damit|somit|berechn)\b", b):
        return True
    return False


def _split_leaked_math_body(body: str) -> tuple[str, str]:
    """Keep a short leading formula; move leaked prose after the math close."""
    lines = (body or "").split("\n")
    keep: list[str] = []
    rest_start = len(lines)
    for i, line in enumerate(lines):
        if i > 0 and (
            _MATH_PROSE_LEAK_RE.search(line)
            or re.match(r"^\s*\*\*", line)
            or re.match(r"^\s*#{1,6}\s", line)
        ):
            rest_start = i
            break
        keep.append(line)
        # Cap kept formula lines
        if len("\n".join(keep)) > 400:
            rest_start = i + 1
            break
    formula = "\n".join(keep).strip()
    rest = "\n".join(lines[rest_start:]).strip()
    return formula, rest


def _repair_math_delimiters(text: str) -> str:
    """
    Heal common LLM math damage that makes KaTeX paint whole chapters red:
    \\[ \\] / \\( \\), odd $$, prose leaked into display math, ^{**} artifacts.
    """
    t = (text or "").replace("\r\n", "\n")

    # \[ ... \] → $$ ... $$  and  \( ... \) → $ ... $
    t = re.sub(r"\\\[([\s\S]*?)\\\]", lambda m: "\n$$\n" + m.group(1).strip() + "\n$$\n", t)
    t = re.sub(r"\\\(([\s\S]*?)\\\)", lambda m: "$" + m.group(1).strip() + "$", t)

    # Markdown-bold stars wrongly used as exponents: L^{**} → L^{*}
    t = re.sub(r"\^\{\*\*\}", "^{*}", t)
    t = re.sub(r"\^\*\*(?![*{])", "^{*}", t)
    # \text{mm$}^{2} → \text{mm}^{2} (KaTeX red-error source)
    t = heal_broken_unit_powers(t)
    # Simple \text{ers} → \mathrm{ers} (stabler in subscripts / with Markdown _)
    t = re.sub(r"\\text\{([A-Za-z0-9.,+\-]{1,24})\}", r"\\mathrm{\1}", t)

    # Close unclosed display math before a heading / task marker, else at EOF
    if t.count("$$") % 2 == 1:
        # Find last opener
        last = t.rfind("$$")
        after = t[last + 2 :]
        m = re.search(
            r"(?m)^(?:#{1,6}\s|\*\*(?:Task|Aufgabe|Gegeben|Gesucht)|\*\*[A-Za-zÄÖÜäöü])",
            after,
        )
        if m:
            cut = last + 2 + m.start()
            t = t[:cut].rstrip() + "\n$$\n\n" + t[cut:]
        else:
            t = t.rstrip() + "\n$$\n"

    def _fix_display(m: re.Match) -> str:
        body = m.group(1)
        body = re.sub(r"\^\{\*\*\}", "^{*}", body)
        if not _looks_like_math_prose_leak(body):
            return "\n$$\n" + body.strip() + "\n$$\n"
        formula, rest = _split_leaked_math_body(body)
        if formula and rest:
            return "\n$$\n" + formula + "\n$$\n\n" + rest + "\n"
        if formula:
            return "\n$$\n" + formula + "\n$$\n"
        # Entire body is prose — drop the math wrappers
        return "\n\n" + body.strip() + "\n\n"

    t = re.sub(r"\$\$([\s\S]*?)\$\$", _fix_display, t)

    # Pair single-line $...$; drop runaway math that swallowed **markdown**; escape leftover $
    parts: list[str] = []
    pos = 0
    while True:
        start = t.find("$$", pos)
        if start < 0:
            parts.append(_repair_inline_dollar_segment(t[pos:]))
            break
        parts.append(_repair_inline_dollar_segment(t[pos:start]))
        end = t.find("$$", start + 2)
        if end < 0:
            parts.append(_repair_inline_dollar_segment(t[start:]))
            break
        parts.append(t[start : end + 2])
        pos = end + 2
    return "".join(parts)


def _repair_inline_dollar_segment(segment: str) -> str:
    """Outside $$…$$: keep sane $…$, strip prose-leaked pairs, escape lone $."""
    kept: list[str] = []

    def _keep(m: re.Match) -> str:
        body = m.group(1)
        if (
            len(body) > 400
            or "**" in body
            or re.search(r"(?m)^\s*#{1,6}\s", body)
            or re.search(r"(?i)(gegeben|gesucht|ansatz)\s*:", body)
        ):
            return body
        fixed = re.sub(r"\\text\{([A-Za-z0-9.,+\-]{1,24})\}", r"\\mathrm{\1}", body)
        kept.append(f"${fixed}$")
        return f"\ue010{len(kept) - 1}\ue011"

    out = re.sub(r"\$([^$\n]+?)\$", _keep, segment)
    out = re.sub(r"(?<!\\)\$(?!\$)", r"\$", out)
    out = re.sub(r"\ue010(\d+)\ue011", lambda m: kept[int(m.group(1))], out)
    return out


def _normalize_markdown_math_layout(text: str) -> str:
    """Force $$ and headings onto their own lines so KaTeX does not swallow a whole chapter."""
    t = (text or "").replace("\r\n", "\n")
    fences: list[str] = []

    def _stash_fence(m: re.Match) -> str:
        fences.append(m.group(0))
        return f"\ue000{len(fences) - 1}\ue001"

    t = re.sub(r"```[\s\S]*?```", _stash_fence, t)
    t = _repair_math_delimiters(t)
    t = re.sub(r"\$\$([\s\S]*?)\$\$", lambda m: "\n$$\n" + m.group(1).strip() + "\n$$\n", t)
    t = re.sub(r"([^\n])\$\$", r"\1\n$$", t)
    t = re.sub(r"\$\$([^\n])", r"$$\n\1", t)
    fixed_lines: list[str] = []
    for line in t.split("\n"):
        if re.match(r"^\s*\|", line) or re.match(r"^\s*-{3,}\s*$", line):
            fixed_lines.append(line)
            continue
        line = re.sub(r"([^\n#])(#{2,4}\s)", r"\1\n\n\2", line)
        line = re.sub(r"(\S)(---)", r"\1\n\n\2", line)
        fixed_lines.append(line)
    t = "\n".join(fixed_lines)
    t = re.sub(r"\n{3,}", "\n\n", t)
    t = re.sub(r"\ue000(\d+)\ue001", lambda m: fences[int(m.group(1))], t)
    return t


_META_CONTINUATION_RE = re.compile(
    r"\.{0,3}\s*\(\s*seamless continuation from the cut[- ]?off point\s*\)",
    re.IGNORECASE,
)
_FORTSETZUNG_BRACKET_RE = re.compile(r"\[Fortsetzung[^\]]*\]", re.IGNORECASE)
_ENGLISH_META_LINE_RE = re.compile(
    r"^(?:"
    r"This is a series(?: circuit)?\.?"
    r"|Or two sources\?"
    r"|Replacing R\d+\.?"
    r"|I need to (?:think|check|recalculate|continue)\b.*"
    r"|Let me (?:think|check|recalculate|continue)\b.*"
    r"|Wait,? .*"
    r"|Looking at (?:the|this)\b.*"
    r"|Here(?:'s| is) (?:the )?seamless continuation\b.*"
    r")\s*$",
    re.IGNORECASE | re.MULTILINE,
)


def _strip_elaboration_meta(text: str) -> str:
    """Remove prompt echoes and leaked English reasoning notes from elaborations."""
    cleaned = _META_CONTINUATION_RE.sub("", text or "")
    cleaned = _FORTSETZUNG_BRACKET_RE.sub("", cleaned)
    cleaned = _ENGLISH_META_LINE_RE.sub("", cleaned)
    cleaned = re.sub(r"\n{3,}", "\n\n", cleaned)
    return cleaned.strip()


def _elaboration_looks_incomplete(text: str) -> bool:
    """Heuristic: truncated mid-task (Gesucht:, open math, trailing colon)."""
    t = (text or "").rstrip()
    if not t:
        return True
    if re.search(r"(?i)(gegeben|gesucht|ansatz|lösung|lösungsweg)\s*:\s*$", t):
        return True
    if t.endswith(":") or t.endswith("\\"):
        return True
    # Unclosed inline/display math at the very end
    if t.count("$$") % 2 == 1:
        return True
    # Strip display math then count single $
    without_display = re.sub(r"\$\$[\s\S]*?\$\$", "", t)
    if without_display.count("$") % 2 == 1:
        return True
    last = t.splitlines()[-1].strip() if t.splitlines() else ""
    if re.search(r"(?i)^(gegeben|gesucht|ansatz)\s*:\s*$", last):
        return True
    return False


def _finalize_study_markdown(text: str) -> str:
    """Normalize powers so TipTap/KaTeX never show exponents as juxtaposition."""
    cleaned = _strip_inline_toc_and_empty_bullets((text or "").strip())
    cleaned = _strip_elaboration_meta(cleaned)
    cleaned = _normalize_markdown_math_layout(cleaned)
    return normalize_math_powers(cleaned)


TOC_HEADING_INSTRUCTIONS = """
STRUKTUR (verbindlich):
- Verwende echte Markdown-Überschriften: ein # für den Dokumenttitel, ## für Hauptabschnitte, ### für Unterabschnitte.
- Erstelle KEIN eigenes Inhaltsverzeichnis, keine Markdown-Liste „Inhaltsverzeichnis“ und KEINE Anker-Links der Form [Kapitel](#slug). Die App baut das klickbare TOC selbst aus den ##/###-Überschriften.
- Kein HTML, kein JavaScript, keine Anker-Links und keine <div>-Container.
- Beginne nach dem Titel direkt mit dem ersten Fachkapitel (z. B. ## 1. Einleitung) und schreibe den vollständigen, detaillierten fachlichen Inhalt aller Kapitel aus — inklusive Herleitungen, LaTeX-Formeln, Erklärungen und durchgerechneter Aufgaben. Nicht nur eine Gliederung.
"""


def _focus_block(focus: str, exam_date: str = "") -> str:
    focus = (focus or "").strip()
    exam = (exam_date or "").strip()
    if not focus and not exam:
        return ""
    lines = ["NUTZER-FOKUS (verbindlich, gewichte stärker als den Rest des Materials):"]
    if focus:
        lines.append(f"- Kapitel / Themen: {focus}")
        lines.append("- Decke diese Kapitel/Themen konkret ab. Keine vagen Aufgaben wie „lerne Kapitel X“ — nenne die Inhalte.")
    if exam:
        lines.append(f"- Prüfung / Zieltermin: {exam}")
    return "\n".join(lines) + "\n"

class AIService:
    _REPETITION_CONTINUATION_PROMPT = """Die Ausgabe wurde wegen des Ausgabe-Tokenslimits abgebrochen.

Setze NAHTLOS im selben Dokument fort (keine Begrüßung; keine Wiederholung von „## Kurzüberblick“ oder bereits vollständig ausgearbeiteten Aufgaben).

Als Nächstes ausdrücklich den REST bearbeiten: fast immer fehlen dann noch Aufgaben, Teilaufgaben oder Projektphasen am **Ende** des Quellen-PDFs — diese jetzt vollständig und ausführlich (Konzepte/Lösungswege wie zuvor).

Wenn Hauptteil und Aufgaben komplett sind, aber die Struktur noch fehlt: ergänze nur die noch fehlenden Abschnitte „## Active Recall“, „## Häufige Stolpersteine“, „## Lösungsstrategien & Formeln“, „## Fazit & Themenzusammenhänge“ — jeweils nur soweit nach deiner bisherigen Ausgabe noch nicht vorhanden."""
    _ELABORATION_CONTINUATION_PROMPT = """Die Ausarbeitung wurde abgeschnitten. Setze AUSSCHLIESSLICH auf DEUTSCH den fehlenden fachlichen Text fort.

Regeln:
- keine neue Einleitung, keine Wiederholung bereits fertiger Abschnitte, KEIN Inhaltsverzeichnis
- KEINE Meta-Kommentare, KEINE englischen Überlegungen, KEINE Phrasen wie „seamless continuation“
- zuerst fehlende Themen/Teilaufgaben/Projektphasen am Dokumentende ergänzen
- für jede Aufgabe: (1) Gegeben & Gesucht, (2) Ansatz & Formeln, (3) Schritt-für-Schritt-Rechenweg mit Zahlen und Einheiten, (4) doppelt unterstrichenes Endergebnis
- danach ggf. noch fehlende Abschnitte (Praxisbeispiele, Transfer, Fazit) ergänzen
- bleibe in derselben Struktur und im gleichen Stil
- schreibe den fachlichen Inhalt vollständig aus (Herleitungen, LaTeX, durchgerechnete Aufgaben)"""

    _ALLOWED_CHAT_IMAGE_MIMES = {
        "image/png",
        "image/jpeg",
        "image/jpg",
        "image/webp",
        "image/gif",
    }
    _MAX_CHAT_IMAGES = 4
    _MAX_CHAT_IMAGE_BYTES = 5 * 1024 * 1024  # decoded size cap per image

    @staticmethod
    def _normalize_chat_images(images: Optional[List[Any]]) -> List[Dict[str, Any]]:
        """Turn client ChatImage payloads into OpenRouter image_url content blocks."""
        import base64

        parts: List[Dict[str, Any]] = []
        if not images:
            return parts
        for raw in list(images)[: AIService._MAX_CHAT_IMAGES]:
            if raw is None:
                continue
            if hasattr(raw, "mime_type"):
                mime = str(getattr(raw, "mime_type", "") or "").strip().lower()
                data_b64 = str(getattr(raw, "data_base64", "") or "").strip()
                name = str(getattr(raw, "name", "") or "") or None
            elif isinstance(raw, dict):
                mime = str(raw.get("mime_type") or "").strip().lower()
                data_b64 = str(raw.get("data_base64") or "").strip()
                name = str(raw.get("name") or "") or None
            else:
                continue
            if mime == "image/jpg":
                mime = "image/jpeg"
            if mime not in AIService._ALLOWED_CHAT_IMAGE_MIMES or not data_b64:
                continue
            # Strip accidental data-URL prefix
            if "," in data_b64 and data_b64.lower().startswith("data:"):
                data_b64 = data_b64.split(",", 1)[1]
            try:
                decoded = base64.b64decode(data_b64, validate=False)
            except Exception:
                continue
            if not decoded or len(decoded) > AIService._MAX_CHAT_IMAGE_BYTES:
                continue
            parts.append({
                "type": "image_url",
                "image_url": {"url": f"data:{mime};base64,{data_b64}"},
                **({"_name": name} if name else {}),
            })
        # Drop internal name key before sending (OpenRouter ignores unknown keys, but keep clean)
        clean: List[Dict[str, Any]] = []
        for p in parts:
            clean.append({"type": "image_url", "image_url": p["image_url"]})
        return clean

    @staticmethod
    def _user_message_parts(user_message: str, image_parts: Optional[List[Dict[str, Any]]] = None) -> Any:
        text = (user_message or "").strip() or ("Bitte analysiere das/die angehängte(n) Bild(er)." if image_parts else "")
        if not image_parts:
            return text
        return [text, *image_parts]

    @staticmethod
    def _generate_repetition_with_continuation(model, input_parts: List[Any], max_followups: int = 6) -> str:
        """Chat-based generation so we can continue after MAX_TOKENS (long repetitions)."""
        chat = model.start_chat(history=[])
        response = chat.send_message(input_parts, safety_settings=SAFETY_SETTINGS)
        if not response.candidates:
            raise Exception("Leere Kandidaten-Antwort vom Modell.")
        chunks: List[str] = []
        if response.text:
            chunks.append(response.text)
        fr = response.candidates[0].finish_reason
        follow = 0
        while fr == genai.protos.Candidate.FinishReason.MAX_TOKENS and follow < max_followups:
            follow += 1
            print(f"Repetition: finish_reason=MAX_TOKENS, continuation {follow}/{max_followups}")
            response = chat.send_message(
                AIService._REPETITION_CONTINUATION_PROMPT,
                safety_settings=SAFETY_SETTINGS,
            )
            if not response.candidates:
                break
            if response.text:
                chunks.append(response.text)
            fr = response.candidates[0].finish_reason
        return "\n\n".join(chunks) if chunks else ""

    @staticmethod
    def _generate_with_continuation(
        model,
        input_parts: List[Any],
        continuation_prompt: str,
        max_followups: int = 4,
        log_prefix: str = "Generation",
        return_meta: bool = False,
    ) -> Any:
        """Generic chat-based generation that continues when MAX_TOKENS is hit."""
        def _usage_to_dict(usage_obj: Any) -> Dict[str, int]:
            if not usage_obj:
                return {"prompt_tokens": 0, "output_tokens": 0, "total_tokens": 0}
            return {
                "prompt_tokens": int(getattr(usage_obj, "prompt_token_count", 0) or 0),
                "output_tokens": int(getattr(usage_obj, "candidates_token_count", 0) or 0),
                "total_tokens": int(getattr(usage_obj, "total_token_count", 0) or 0),
            }

        usage_sum = {"prompt_tokens": 0, "output_tokens": 0, "total_tokens": 0}
        chat = model.start_chat(history=[])
        response = chat.send_message(input_parts, safety_settings=SAFETY_SETTINGS)
        if not response.candidates:
            raise Exception("Leere Kandidaten-Antwort vom Modell.")
        chunks: List[str] = []
        first_piece = AIService._extract_response_text_safe(response)
        if first_piece:
            chunks.append(first_piece)
        first_usage = _usage_to_dict(getattr(response, "usage_metadata", None))
        usage_sum["prompt_tokens"] += first_usage["prompt_tokens"]
        usage_sum["output_tokens"] += first_usage["output_tokens"]
        usage_sum["total_tokens"] += first_usage["total_tokens"]
        finish_reason = response.candidates[0].finish_reason
        follow = 0
        max_tok = genai.protos.Candidate.FinishReason.MAX_TOKENS
        while follow < max_followups:
            joined = "\n\n".join(chunks).strip()
            needs_more = finish_reason == max_tok or (
                log_prefix == "Elaboration" and _elaboration_looks_incomplete(joined)
            )
            if not needs_more:
                break
            follow += 1
            reason = "MAX_TOKENS" if finish_reason == max_tok else "incomplete_tail"
            print(f"{log_prefix}: {reason}, continuation {follow}/{max_followups}")
            response = chat.send_message(continuation_prompt, safety_settings=SAFETY_SETTINGS)
            if not response.candidates:
                break
            piece = AIService._extract_response_text_safe(response)
            if piece:
                chunks.append(piece)
            elif finish_reason != max_tok:
                # Incomplete heuristic but model returned nothing — stop looping.
                break
            step_usage = _usage_to_dict(getattr(response, "usage_metadata", None))
            usage_sum["prompt_tokens"] += step_usage["prompt_tokens"]
            usage_sum["output_tokens"] += step_usage["output_tokens"]
            usage_sum["total_tokens"] += step_usage["total_tokens"]
            finish_reason = response.candidates[0].finish_reason
        text = "\n\n".join(chunks).strip()
        if not text and response.candidates:
            try:
                fr = getattr(response.candidates[0], "finish_reason", None)
                print(f"{log_prefix}: empty text after extraction; finish_reason={fr}")
            except Exception:
                pass
        if not return_meta:
            return text
        return {
            "text": text,
            "usage": usage_sum,
            "used_model": str(getattr(model, "model_name", "") or ""),
        }

    @staticmethod
    def _extract_usage(response: Any) -> Dict[str, int]:
        usage_obj = getattr(response, "usage_metadata", None)
        return {
            "prompt_tokens": int(getattr(usage_obj, "prompt_token_count", 0) or 0),
            "output_tokens": int(getattr(usage_obj, "candidates_token_count", 0) or 0),
            "total_tokens": int(getattr(usage_obj, "total_token_count", 0) or 0),
        }

    @staticmethod
    def _part_is_thought(part: Any) -> bool:
        if part is None:
            return False
        if isinstance(part, dict):
            kind = str(part.get("type") or "").lower()
            if kind in ("thinking", "reasoning", "thought"):
                return True
            if part.get("thought") is True:
                return True
            return False
        if getattr(part, "thought", False):
            return True
        if getattr(part, "thought_signature", None):
            # Signature-only thought markers still mark non-visible reasoning.
            if not getattr(part, "text", None):
                return True
        kind = str(getattr(part, "type", "") or "").lower()
        return kind in ("thinking", "reasoning", "thought")

    @staticmethod
    def _extract_response_text_safe(response: Any) -> str:
        """Return visible model text; skip thinking/reasoning parts."""
        if response is None:
            return ""

        candidates = getattr(response, "candidates", None) or []
        if candidates:
            content = getattr(candidates[0], "content", None)
            parts = getattr(content, "parts", None) or []
            if parts:
                chunks: List[str] = []
                for part in parts:
                    if AIService._part_is_thought(part):
                        continue
                    if isinstance(part, dict):
                        part_text = part.get("text") or part.get("content")
                    else:
                        part_text = getattr(part, "text", None)
                    if part_text:
                        chunks.append(str(part_text))
                if chunks:
                    return "".join(chunks).strip()

        try:
            txt = getattr(response, "text", None)
            if txt:
                return str(txt)
        except Exception:
            # Some SDK variants throw when quick-access text is unavailable.
            pass
        return ""

    @staticmethod
    def _document_patch_system_instruction() -> str:
        return (
            "Du bist ein Dokument-Editor für Blop. "
            "Erzeuge KEINEN Komplett-Text als Ersatz, sondern einen klaren Änderungsvorschlag als JSON.\n"
            "Du antwortest IMMER als JSON.\n"
            "In JSON-Stringwerten müssen doppelte Anführungszeichen als \\\" und Backslashes als \\\\ escaped werden "
            "(wichtig bei LaTeX und Zitaten).\n"
            "Nutze vorzugsweise apply_mode 'append' oder 'replace_section'.\n"
            "Für replace_section setze section_hint auf eine vorhandene Markdown-Überschrift (z. B. '## Fazit')."
        )

    @staticmethod
    def _collect_document_patch_response(chat: Any, prompt: Any, max_followups: int = 4) -> Tuple[str, Any]:
        """Send patch prompt; on MAX_TOKENS continue until JSON completes (Gemini finish_reason 2 = MAX_TOKENS)."""
        continuation = (
            "Die JSON-Antwort wurde wegen des Ausgabe-Tokenlimits abgeschnitten. "
            "Vervollständige NUR den fehlenden Rest (schließende Anführungszeichen, Klammern, restlicher new_text). "
            "Kein Markdown-Fence, keine Erklärung außerhalb von JSON."
        )
        response = chat.send_message(prompt, safety_settings=SAFETY_SETTINGS)
        last = response
        chunks: List[str] = []
        piece = AIService._extract_response_text_safe(response)
        if piece:
            chunks.append(piece)
        fr = None
        try:
            if getattr(response, "candidates", None):
                fr = response.candidates[0].finish_reason
        except Exception:
            fr = None
        follow = 0
        while fr == genai.protos.Candidate.FinishReason.MAX_TOKENS and follow < max_followups:
            follow += 1
            print(f"Document chat: finish_reason=MAX_TOKENS, continuation {follow}/{max_followups}")
            response = chat.send_message(continuation, safety_settings=SAFETY_SETTINGS)
            last = response
            if not getattr(response, "candidates", None):
                break
            fr = response.candidates[0].finish_reason
            piece = AIService._extract_response_text_safe(response)
            if piece:
                chunks.append(piece)
        return "".join(chunks).strip(), last

    @staticmethod
    def _humanize_empty_document_chat_response(response: Any) -> str:
        """User-facing German message when no text could be read from the model."""
        fr = None
        try:
            if getattr(response, "candidates", None):
                fr = getattr(response.candidates[0], "finish_reason", None)
        except Exception:
            fr = None
        if fr == genai.protos.Candidate.FinishReason.MAX_TOKENS:
            return (
                "Die Antwort wurde wegen des Ausgabe-Limits abgebrochen, ohne nutzbaren Text. "
                "Bitte erneut versuchen oder eine kürzere Ergänzung im Dokument anfordern."
            )
        if fr == genai.protos.Candidate.FinishReason.SAFETY:
            return (
                "Die Antwort wurde von den Sicherheitsfiltern zurückgehalten. "
                "Bitte die Frage anders formulieren."
            )
        if fr == genai.protos.Candidate.FinishReason.RECITATION:
            return (
                "Die Antwort wurde wegen möglicher Urheberrechts-Nähe zurückgehalten. "
                "Bitte mit eigenen Worten nachfragen."
            )
        return (
            "Keine nutzbare Antwort vom Modell. "
            "Bitte kurz warten und erneut versuchen oder die Anfrage kürzer halten."
        )

    @staticmethod
    def _pick_available_model(preferred: Optional[str] = None, fast_only: bool = False) -> str:
        """Return a model that exists for this API key; fallback safely."""
        if preferred:
            try:
                resolved = resolve_model_preference(preferred)
                available = []
                for m in genai.list_models():
                    name = m.name.replace("models/", "")
                    if hasattr(m, "supported_generation_methods") and "generateContent" in m.supported_generation_methods:
                        available.append(name)
                if resolved in available:
                    return resolved
                print(f"Preferred model '{preferred}' (resolved: '{resolved}') not available. Available: {available}")
            except Exception as e:
                print(f"Could not validate preferred model '{preferred}': {e}")

        if fast_only:
            for candidate in ("gemini-3.7-flash", "claude-sonnet-5.5", "gemini-3.5-flash", "gemini-2.5-flash-lite"):
                picked = get_best_model(candidate)
                if picked == candidate:
                    return picked
        return get_best_model(None)

    @staticmethod
    def _pick_strong_model(preferred: Optional[str] = None) -> str:
        """Prefer high-quality models first, then fallback to fast models."""
        if preferred:
            picked = AIService._pick_available_model(preferred=preferred, fast_only=False)
            if picked == resolve_model_preference(preferred):
                return picked
        strong_candidates = (
            "claude-sonnet-5.5",
            "gpt-6.1-sol",
            "gemini-3.1-pro",
            "gemini-2.5-pro",
        )
        for candidate in strong_candidates:
            picked = AIService._pick_available_model(preferred=candidate, fast_only=False)
            if picked == candidate:
                return candidate
        return AIService._pick_available_model(preferred=None, fast_only=True)

    @staticmethod
    def generate_summary(content: List[Any], detail_level: str = "Normal", model_preference: str = None, learning_mode: str = "normal", focus: str = "", return_meta: bool = False) -> Any:
        """Generates a comprehensive summary from text or multimodal content."""
        try:
            model = genai.GenerativeModel(model_for_task("summary", model_preference, content=content))

            # --- Learning Mode Preamble ---
            if learning_mode == "exercise":
                mode_preamble = """
DU BIST IM KONZEPTLERNEN-MODUS.
Das hochgeladene Material enthält Übungsaufgaben, Prüfungen oder Arbeitsblätter.
DEINE AUFGABE: Erkläre NICHT die Lösungen der Aufgaben direkt.
Erstelle stattdessen eine Zusammenfassung der KONZEPTE, METHODEN und STRATEGIEN
die ein Schüler beherrschen muss, um diese Art von Aufgaben selbst lösen zu können.
Denke: "Was muss ich WISSEN und KÖNNEN, um solche Aufgaben zu meistern?"
"""
            else:
                mode_preamble = ""

            prompt = f"""
Du bist ein erfahrener Tutor und Lernassistent. Deine Aufgabe ist es, eine UMFASSENDE und DETAILLIERTE Zusammenfassung des gesamten Lernmaterials auf Deutsch zu erstellen.
{mode_preamble}
Detailgrad: {detail_level}
{_focus_block(focus)}
{TOC_HEADING_INSTRUCTIONS}

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke.
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^{2}$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^{2}$$
- Potenzen nie als x2 oder x^2 ohne Dollars — immer $x^{2}$.

{MATH_ACCURACY_INSTRUCTIONS}

WICHTIGE ANFORDERUNGEN:
- Die Zusammenfassung muss VOLLSTÄNDIG sein – decke ALLE wichtigen Themen, Konzepte und Details ab
- Sei so detailliert wie möglich – ein Schüler soll nur mit dieser Zusammenfassung lernen können
- Erkläre Konzepte verständlich und präzise
- Verwende konkrete Beispiele wo vorhanden
- Hebe prüfungsrelevante Inhalte besonders hervor

STRUKTUR (Markdown-Format):

# 📚 Zusammenfassung: [Titel des Themas]

## 🎯 Überblick
[Kurze Einführung: Worum geht es? Was sind die Kernthemen?]

## 📖 Hauptthemen

### [Thema 1]
**Definition/Erklärung:** [Ausführliche Erklärung]
**Wichtige Punkte:**
- [Punkt 1 mit Erklärung]
- [Punkt 2 mit Erklärung]
**Beispiel:** [Konkretes Beispiel wenn vorhanden]

### [Thema 2]
[Gleiche Struktur...]

[Alle weiteren Themen...]

## 🔑 Schlüsselbegriffe & Definitionen
| Begriff | Definition |
|---------|-----------|
| [Begriff] | [Präzise Definition] |
[Alle wichtigen Begriffe...]

## ⚡ Formeln & Regeln
[Falls vorhanden – alle Formeln, Regeln, Gesetze mit Erklärung]

## 🔗 Zusammenhänge & Verbindungen
[Wie hängen die Themen zusammen? Welche Beziehungen gibt es?]

## ⭐ Prüfungsrelevante Kernpunkte
[Die absolut wichtigsten Punkte die man kennen muss, nummeriert]

## 💡 Tipps & Merkhilfen
[Eselsbrücken, Merktechniken, häufige Fehler vermeiden]

Erstelle jetzt die vollständige, detaillierte Zusammenfassung basierend auf dem folgenden Material:
"""

            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            text = _finalize_study_markdown(response.text)
            if not return_meta:
                return text
            return {
                "text": text,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Summary Error: {e}")
            raise Exception(f"Fehler bei der Zusammenfassung: {str(e)}")

    @staticmethod
    def generate_quiz(
        content: List[Any],
        model_preference: str = None,
        question_count: int = 10,
        difficulty: str = "gemischt",
        focus: str = "",
        return_meta: bool = False,
        material_profile: Optional[Dict[str, Any]] = None,
    ) -> Any:
        """Generates a comprehensive quiz from multimodal content."""
        try:
            profile = material_profile or detect_material_profile(content)
            quiz_tasks = profile.get("quiz_task_types") or ["mc"]
            model = genai.GenerativeModel(model_for_task("quiz", model_preference, content=content), generation_config={"response_mime_type": "application/json"})
            prompt = f"""
Du bist ein erfahrener Lehrer. Erstelle ein anspruchsvolles Quiz mit {question_count} Fragen basierend auf dem Lernmaterial.

{profile.get("prompt_block") or ""}
Erlaubte Quiz-Aufgabentypen für DIESES Material: {", ".join(quiz_tasks)}.
Mische die Typen passend zum Stoff. Nicht jeder Fragetyp muss vorkommen, aber weiche nicht auf ein festes Multiple-Choice-Preset aus, wenn das Profil andere Typen verlangt.


WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke in den Fragen und Antworten. 
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^2$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^2$$

""" + MATH_ACCURACY_INSTRUCTIONS + """
- Die als richtig markierte Antwort und die Erklärung müssen rechnerisch stimmig sein; falsche Zahlen in Erklärungen sind inakzeptabel.

Anforderungen:
{_focus_block(focus)}
- Decke ALLE wichtigen Themen des Materials ab (bei Fokus: diese Kapitel zuerst und gründlich)
- Schwierigkeitsprofil: {difficulty}
- Die Antwortoptionen sollen plausibel aber unterschiedlich sein
- Kurze, eindeutige Fragen (1–2 Sätze); Formeln NUR in $...$ / $$...$$
- Arbeits- und Erklärungssprache Deutsch; Zielsprachen-Wörter aus dem Material dürfen in der Frage stehen

Ausgabe-Format: JSON Array mit genau {question_count} Objekten. Jedes Objekt hat "type":
- "mc": question, options (4), answer, explanation
- "short_answer": question, answer, optional accepted_answers, explanation; KEINE options
- "cloze": question mit {{{{Lücke}}}}, answer, optional blanks, explanation; KEINE options

Beispiel:
[
    {
        "type": "mc",
        "question": "Präzise Frage?",
        "options": ["Option A", "Option B", "Option C", "Option D"],
        "answer": "Option A",
        "explanation": "Kurze Erklärung warum diese Antwort richtig ist"
    }
]

Erstelle das Quiz für das folgende Material:
            """

            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            parsed = json.loads(response.text)
            if isinstance(parsed, list):
                for row in parsed:
                    if not isinstance(row, dict):
                        continue
                    qtype = str(row.get("type") or ("mc" if row.get("options") else "short_answer")).strip().lower()
                    if qtype in ("translation", "vocab", "open", "short"):
                        qtype = "short_answer"
                    if qtype not in ("mc", "short_answer", "cloze"):
                        qtype = "mc" if row.get("options") else "short_answer"
                    row["type"] = qtype
                    for key in ("question", "answer", "explanation"):
                        if key in row:
                            row[key] = _finalize_study_markdown(str(row.get(key) or ""))
                    if isinstance(row.get("options"), list):
                        row["options"] = [_finalize_study_markdown(str(o)) for o in row["options"]]
                    if isinstance(row.get("accepted_answers"), list):
                        row["accepted_answers"] = [str(a).strip() for a in row["accepted_answers"] if str(a).strip()]
            if not return_meta:
                return parsed
            return {
                "data": parsed,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Quiz Error: {e}")
            raise Exception(f"Fehler beim Quiz-Generieren: {str(e)}")

    @staticmethod
    def generate_flashcards(
        content: List[Any],
        model_preference: str = None,
        cards_count: int = 20,
        max_text_per_card: int = 320,
        focus: str = "",
        return_meta: bool = False
    ) -> Any:
        """Generates comprehensive flashcards from multimodal content."""
        try:
            model = genai.GenerativeModel(model_for_task("flashcards", model_preference, content=content), generation_config={"response_mime_type": "application/json"})
            prompt = f"""
Du bist ein erfahrener Tutor. Erstelle {cards_count} hochwertige Karteikarten aus dem Lernmaterial.

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke. 
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^2$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^2$$

""" + MATH_ACCURACY_INSTRUCTIONS + """
- Auf der Rückseite bei Rechenaufgaben: nur Ergebnisse mit nachvollziehbarer Kette und Probe angeben.

Anforderungen:
{_focus_block(focus)}
- Decke ALLE wichtigen Konzepte, Begriffe und Fakten ab (bei Fokus: diese Kapitel zuerst)
- Vorderseite: präzise Frage oder Begriff (kurz)
- Rückseite: klare Antwort/Erklärung (maximal ca. {max_text_per_card} Zeichen); Formeln NUR in $...$ / $$...$$
- Variiere zwischen Definitionsfragen, Erklärungsfragen und Anwendungsfragen
- Deutsch

Format: JSON Array mit genau {cards_count} Objekten:
[
    {
        "front": "Präzise Frage oder Begriff?",
        "back": "Vollständige Antwort mit allen relevanten Details und Erklärungen"
    }
]

Erstelle die Karteikarten für das folgende Material:
"""
            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            parsed = json.loads(response.text)
            if isinstance(parsed, list):
                for row in parsed:
                    if not isinstance(row, dict):
                        continue
                    if "front" in row:
                        row["front"] = _finalize_study_markdown(str(row.get("front") or ""))
                    if "back" in row:
                        row["back"] = _finalize_study_markdown(str(row.get("back") or ""))
            if not return_meta:
                return parsed
            return {
                "data": parsed,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Flashcard Error: {e}")
            raise Exception(f"Fehler beim Karteikarten-Generieren: {str(e)}")

    @staticmethod
    def generate_study_plan(content: List[Any], duration_days: int, hours_per_day: float = 2.0, model_preference: str = None, active_days: list[int] = None, learning_mode: str = "normal", focus: str = "", exam_date: str = "", return_meta: bool = False) -> Any:
        """Generates a detailed, actionable study plan from multimodal content."""
        try:
            model = genai.GenerativeModel(model_for_task("plan", model_preference, content=content), generation_config={"response_mime_type": "application/json"})
            total_hours = duration_days * hours_per_day

            # Map the active_days array to a string of weekday names for the prompt
            weekday_map = {0: "Montag", 1: "Dienstag", 2: "Mittwoch", 3: "Donnerstag", 4: "Freitag", 5: "Samstag", 6: "Sonntag"}
            active_days_str = "Alle Tage"
            if active_days is not None and len(active_days) > 0:
                active_days_str = ", ".join([weekday_map.get(d, "") for d in active_days])

            # --- Learning Mode Preamble ---
            if learning_mode == "exercise":
                mode_preamble = """
KONZEPTLERNEN-MODUS AKTIV:
Das hochgeladene Material enthält Übungsaufgaben, Prüfungsaufgaben oder Arbeitsblätter.
Erstelle KEINEN Plan der die Aufgaben direkt löst oder abarbeitet.
Erstelle stattdessen einen LERNPLAN der Schritt für Schritt die KONZEPTE, METHODEN und LÖSUNGSSTRATEGIEN
vermittelt, die ein Schüler benötigt, um diese Art von Aufgaben eigenständig zu lösen.
Bei jedem Tag: "Was muss der Schüler VERSTEHEN und ÜBEN, damit er diese Aufgaben selbst meistern kann?"
Die Aufgaben im Plan sollen das ERLERNEN der Methoden beinhalten, z.B. "Lerne die Methode X anhand von Beispielen aus dem Material".
"""
            else:
                mode_preamble = ""

            prompt = f"""
Du bist ein persönlicher Lerncoach und erstellst einen DETAILLIERTEN, UMSETZBAREN Lernplan.
{mode_preamble}
RAHMENDATEN:
- Lernzeitraum: {duration_days} Tage
- Lernzeit pro Tag: {hours_per_day} Stunden
- Gesamtlernzeit: {total_hours} Stunden
- Aktive Lerntage: {active_days_str}
{_focus_block(focus, exam_date)}

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke in den Beschreibungen und Zusammenfassungen. 
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^2$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^2$$

{MATH_ACCURACY_INSTRUCTIONS}

ANCORDERUNGEN AN DEN LERNPLAN:
1. Teile den gesamten Stoff GLEICHMÄSSIG und SINNVOLL auf {duration_days} Tage auf. ACHTUNG: Plane NUR an den "Aktiven Lerntagen" Aufgaben ein. Wenn der Tag der Woche KEIN aktiver Lerntag ist, weise dem Tag KEINE Aufgaben zu und setze als Ziel/Summary "Ruhetag" oder "Pause".
   WICHTIGE REGEL: Tag 1 (der ERSTE Tag des Plans) darf unter keinen Umständen ein Ruhetag sein. Beginne den Plan IMMER an einem aktiven Lerntag.
2. Jede Aufgabe muss KONKRET und UMSETZBAR sein (keine vagen Anweisungen wie "lerne Kapitel X" — nenne den Stoff, z. B. "Kirchhoffsche Maschenregel an Zweipolen üben")
3. Gib GENAUE Zeitangaben für jede Aufgabe (Summe = {hours_per_day}h pro Tag)
4. Berücksichtige Lernpsychologie: Wiederholungen einbauen, Pausen vorschlagen
5. Erstelle für jeden Tag eine kurze INHALTLICHE ZUSAMMENFASSUNG (3-5 Sätze) des Tagesstoffs, sodass aus dem Lernplan direkt gelernt werden kann. (Mache dies nicht für Ruhetage).
6. Die Aufgaben sollen als ein JSON-Array von Objekten mit einem `description`-Feld und einem `completed`-Feld (immer auf false setzen) zurückgegeben werden. KEINE Häkchen-Emojis (✅ ☑️ ✔️) am Aufgabenanfang — die App hat eigene Checkboxen.

FÜR JEDE AUFGABE ANGEBEN:
- Was genau zu tun ist (spezifisch, nicht vage)
- Wie lange es dauert
- Welche Methode empfohlen wird (lesen, zusammenfassen, Karteikarten, Übungen lösen...)

Ausgabe: JSON Array mit genau {duration_days} Einträgen:
[
    {{
        "day": 1,
        "topic": "Prägnanter Titel des Tagesthemas",
        "goal": "Was soll der Lernende am Ende dieses Tages können/wissen?",
        "summary": "Die wichtigste Zusammenfassung / der zu lernende Inhalt für diesen Tag in 3-5 kompletten Sätzen (z.B. Definitionen, Kernkonzepte).",
        "tasks": [
            {{"description": "[Aufgabe 1] – Methode: [Methode] (ca. XX Min)", "completed": false}},
            {{"description": "[Aufgabe 2] – Methode: [Methode] (ca. XX Min)", "completed": false}}
        ],
        "focus": "⭐ Besonders wichtig: [Was ist der Kern dieses Tages?]",
        "tip": "💡 Lerntipp: [Spezifischer Tipp für diesen Tag]"
    }}
]

Analysiere das folgende Material und erstelle den vollständigen, detaillierten Lernplan:
"""
            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            print(f"Generating study plan with {len(input_parts)} input parts...")
            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            print(f"Plan response received: {response.text[:200] if response.text else 'EMPTY'}")

            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten. Prüfe ob die Sicherheitsfilter greifen.")

            result = json.loads(response.text)
            print(f"Parsed plan: {len(result)} days")
            if not return_meta:
                return result
            return {
                "data": result,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Plan Error: {e}")
            raise Exception(f"Fehler beim Lernplan-Generieren: {str(e)}")

    _EXAM_PRESETS = {
        # Fewer, heavier Aufgaben — more like a real written exam than a quiz drill.
        "short": {
            "target_q": 6,
            "time_limit_sec": 1200,
            "label": "Kurz (20 Min)",
            "total_points": 20,
            "pass_percent": 50,
        },
        "standard": {
            "target_q": 10,
            "time_limit_sec": 2700,
            "label": "Standard (45 Min)",
            "total_points": 40,
            "pass_percent": 50,
        },
        "full": {
            "target_q": 14,
            "time_limit_sec": 5400,
            "label": "Vollständig (90 Min)",
            "total_points": 80,
            "pass_percent": 50,
        },
    }

    _EXAM_DEFAULT_POINTS = {
        "mc": 2,
        "true_false": 1,
        "cloze": 3,
        "short_answer": 5,
        "matching": 4,
        "drawing": 6,
    }

    @staticmethod
    def _smart_learning_exam_preset(exam_preset: Optional[str]) -> Dict[str, Any]:
        key = str(exam_preset or "standard").strip().lower()
        if key not in AIService._EXAM_PRESETS:
            key = "standard"
        return {"key": key, **AIService._EXAM_PRESETS[key]}

    @staticmethod
    def _exam_default_points(qtype: str) -> int:
        return int(AIService._EXAM_DEFAULT_POINTS.get(str(qtype or "mc").strip().lower(), 3))

    @staticmethod
    def _normalize_one_exam_question(q: Dict[str, Any], qi: int) -> Optional[Dict[str, Any]]:
        """Normalize one Probeklausur item; returns None if unusable."""
        if not isinstance(q, dict):
            return None
        prompt_q = _finalize_study_markdown(str(q.get("prompt") or ""))
        answer = _finalize_study_markdown(str(q.get("answer") or ""))
        explanation = _finalize_study_markdown(str(q.get("explanation") or ""))
        ctype = str(q.get("type") or "mc").strip().lower()
        is_cloze = ctype in ("cloze", "fill", "lueckentext", "lückentext")
        is_short = ctype in ("short_answer", "short", "freitext", "code", "open")
        is_match = ctype in ("matching", "match", "zuordnen", "verbinden", "connect", "pairs")
        is_drawing = ctype in (
            "drawing", "draw", "sketch", "diagram", "pap", "flowchart", "bild", "zeichnen",
        )
        blanks_raw = q.get("blanks") if isinstance(q.get("blanks"), list) else []
        blanks = [_finalize_study_markdown(str(b)) for b in blanks_raw if str(b).strip()]
        options = q.get("options") if isinstance(q.get("options"), list) else []
        options = [_finalize_study_markdown(str(o)) for o in options if str(o).strip()]
        accepted_raw = q.get("accepted_answers") if isinstance(q.get("accepted_answers"), list) else []
        accepted_answers = [
            _finalize_study_markdown(str(a)).strip()
            for a in accepted_raw
            if str(a).strip()
        ][:8]
        rubric_raw = q.get("rubric") if isinstance(q.get("rubric"), list) else []
        rubric = [
            _finalize_study_markdown(str(r)).strip()
            for r in rubric_raw
            if str(r).strip()
        ][:8]
        pairs_raw = q.get("pairs") if isinstance(q.get("pairs"), list) else []
        if is_match and pairs_raw and (len(options) < 2 or len(blanks) < 2):
            lefts, rights = [], []
            for p in pairs_raw:
                if not isinstance(p, dict):
                    continue
                L = _finalize_study_markdown(str(p.get("left") or p.get("term") or ""))
                R = _finalize_study_markdown(
                    str(p.get("right") or p.get("def") or p.get("definition") or "")
                )
                if L and R:
                    lefts.append(L)
                    rights.append(R)
            if len(lefts) >= 2:
                options, blanks = lefts, rights
        chapter_id = str(q.get("chapter_id") or q.get("topic_id") or "").strip() or None
        if not prompt_q:
            return None
        qid = str(q.get("id") or f"ex-q{qi + 1}").strip() or f"ex-q{qi + 1}"
        task_label = str(q.get("task_label") or q.get("label") or "").strip()
        if not task_label:
            task_label = f"Aufgabe {qi + 1}"
        try:
            points = int(q.get("points") or 0)
        except Exception:
            points = 0

        row: Optional[Dict[str, Any]] = None
        if is_match:
            if len(options) < 2 or len(blanks) < 2 or len(options) != len(blanks):
                return None
            if not answer:
                answer = " | ".join(blanks)
            row = {
                "id": qid,
                "type": "matching",
                "prompt": prompt_q or "Ordne die Paare zu.",
                "options": options,
                "blanks": blanks,
                "answer": answer,
                "explanation": explanation,
            }
        elif is_cloze:
            brace_answers = [_finalize_study_markdown(m) for m in re.findall(r"\{\{([^}]*)\}\}", prompt_q)]
            if not blanks:
                blanks = [b for b in brace_answers if b]
            if not blanks and answer:
                blanks = [answer]
            if not blanks:
                return None
            if not answer:
                answer = " | ".join(blanks)
            row = {
                "id": qid,
                "type": "cloze",
                "prompt": prompt_q,
                "options": [],
                "blanks": blanks,
                "answer": answer,
                "explanation": explanation,
            }
            if accepted_answers:
                row["accepted_answers"] = accepted_answers
        elif is_short:
            if not answer:
                return None
            row = {
                "id": qid,
                "type": "short_answer",
                "prompt": prompt_q,
                "options": [],
                "blanks": blanks,
                "answer": answer,
                "explanation": explanation,
            }
            if accepted_answers:
                row["accepted_answers"] = accepted_answers
        elif is_drawing:
            if not answer:
                answer = "; ".join(rubric) if rubric else "Sinnvolle Skizze zur Aufgabenstellung"
            row = {
                "id": qid,
                "type": "drawing",
                "prompt": prompt_q,
                "options": [],
                "answer": answer,
                "explanation": explanation,
                "allow_upload": q.get("allow_upload") is not False,
            }
            if rubric:
                row["rubric"] = rubric
            if accepted_answers:
                row["accepted_answers"] = accepted_answers
        else:
            if not answer:
                return None
            if len(options) < 2:
                options = ["Richtig", "Falsch"] if answer in ("Richtig", "Falsch") else [answer, "Andere Antwort"]
            row = {
                "id": qid,
                "type": "true_false" if ctype in ("true_false", "truefalse", "tf") else "mc",
                "prompt": prompt_q,
                "options": options,
                "answer": answer,
                "explanation": explanation,
            }

        if chapter_id:
            row["chapter_id"] = chapter_id
        if points <= 0:
            points = AIService._exam_default_points(row["type"])
        row["points"] = max(1, min(20, points))
        row["task_label"] = task_label[:40]
        return row

    @staticmethod
    def _exam_prompt_rules(preset: Dict[str, Any]) -> str:
        """Shared realism rules for Probeklausur generation."""
        tq = int(preset["target_q"])
        tp = int(preset.get("total_points") or tq * 4)
        tls = int(preset["time_limit_sec"])
        return f"""
PROBEKLAUSUR — wie eine echte schriftliche Prüfung (KEIN Quiz-Drill):
- Genau {tq - 1}–{tq + 1} Aufgaben (nicht {tq * 2}+ Mini-Quizfragen).
- Summe der points ≈ {tp} (±10%). time_limit_sec = {tls}.
- Jede Aufgabe: id, task_label (z. B. "Aufgabe 1", "Aufgabe 2a"), points, type, prompt, answer, explanation, chapter_id.
- Typen-Mix (Pflicht): mind. 40% short_answer ODER cloze; höchstens 30% mc/true_false; mind. 1 matching; bei Diagramm-Stoff mind. 1 drawing.
- Schwierigkeit: Transfer & Anwendung, typische Klausur-Fallstricke, Mehrschritt-Aufgaben. VERBOTEN: reine Definitionswiederholung aus dem Lernpfad, „Was ist X?“-MC ohne Nachdenken, Copy der Lesson-Checks.
- short_answer: prüfungstypische Rechen-/Erklär-/Vergleichsaufgaben mit Musterlösung + accepted_answers (2–5 Varianten) + optional blanks (Keywords).
- mc: nur mit plausiblen Distraktoren (häufige Fehler), 4 Optionen.
- Titel prüfungsnah (Fach + „Probeklausur“). Feld instructions: 1–3 Sätze (Hilfsmittel, Hinweise, Bestehen ca. 50%).
- total_points: {tp}, pass_percent: 50.

SELBSTSTÄNDIGE AUFGABEN (kritisch — Probeklausur ≠ Übungsblatt):
- Jede Aufgabe muss ALLEINE lösbar sein. Der Schüler sieht in der Probeklausur KEIN Übungsblatt und KEINE anderen Materialien.
- VERBOTEN in prompt: Verweise wie „wie in Aufgabe 2a“, „siehe Aufgabe …“, „wie zuvor beschrieben“, „laut Übungsblatt“, „aus dem Skript Seite …“, „wie in der Vorlesung“.
- Wenn eine Teilaufgabe auf Wissen/Algorithmus/Definition aus einer Vorlage aufbaut: den nötigen Inhalt KURZ IN DIE AUFGABE selbst schreiben (z. B. Euklid-Schritte, Formel, Code-Snippet, Definition) — nicht nur darauf verweisen.
- Teilaufgaben (2a/2b) dürfen aufeinander aufbauen, aber dann muss 2a in DIESER Klausur existieren und 2b den Zwischenstand mitliefern ODER die Annahme klar nennen („Angenommen …“). Nie auf Aufgaben außerhalb dieser Klausur verweisen.
- drawing/PAP/Diagramm: Algorithmus, Ein-/Ausgabe und Randbedingungen vollständig in prompt + rubric; nichts „wie in Aufgabe X“ voraussetzen.

HOCHGELADENE ÜBUNGEN / TESTS / ALTKLAUSUREN (falls im Material):
- Wenn PDFs/Bilder/Texte Übungsblätter, Tests, Probeklausuren oder Altklausuren enthalten: ORIENTIERE die Probeklausur daran.
- Übernehme Stil, Aufgabentypen, Nummerierung (1 / 1a / 1b), Punktelogik und Schwierigkeitsniveau der Vorlagen.
- Baue PARALLEL-Varianten: gleiche Kompetenzziele und Struktur, aber andere Zahlen/Beispiele/Formulierungen — KEINE 1:1-Kopie.
- Beim Umbau aus Übungsblättern: Querverweise auflösen und fehlenden Kontext in die neue Aufgabenstellung einbetten.
- Reihenfolge wie in einer echten Klausur: Grundlagen → Anwendung → Transfer; decke die Themen der Vorlagen ab.
- Wenn mehrere Übungen/Tests vorhanden sind: mische typische Muster daraus statt nur aus dem Lernpfad-Quiz zu ziehen.
""".strip()

    @staticmethod
    def _smart_learning_scope(
        exam_date: str = "",
        difficulty: str = "exam",
        scope_intensity: Optional[str] = None,
    ) -> Dict[str, Any]:
        """Chapter/lesson density targets for Smart Learning (exam-week crunch vs compact)."""
        days_left: Optional[int] = None
        raw_date = (exam_date or "").strip()
        if raw_date:
            parsed = None
            for fmt in ("%Y-%m-%d", "%d.%m.%Y", "%d/%m/%Y"):
                try:
                    parsed = datetime.strptime(raw_date[:10] if fmt == "%Y-%m-%d" else raw_date, fmt).date()
                    break
                except ValueError:
                    continue
            if parsed is None:
                try:
                    parsed = date.fromisoformat(raw_date[:10])
                except ValueError:
                    parsed = None
            if parsed is not None:
                days_left = (parsed - date.today()).days

        intensity = str(scope_intensity or "").strip().lower()
        if intensity not in ("compact", "standard", "exam_week", "crash"):
            if days_left is not None and days_left <= 3:
                intensity = "crash"
            elif days_left is not None and days_left <= 7:
                intensity = "exam_week"
            elif (difficulty or "").strip().lower() in ("exam", "hard"):
                intensity = "exam_week"
            else:
                intensity = "standard"

        # crash shares exam_week UI label but denser mid-band
        bands = {
            "compact": {
                "key": "compact",
                "label": "Kompakt",
                "min_chapters": 3,
                "max_chapters": 5,
                "min_lessons": 3,
                "max_lessons": 4,
                "teach_words_min": 120,
                "teach_words_max": 220,
                "flashcards_per_lesson": "2–3",
            },
            "standard": {
                "key": "standard",
                "label": "Standard",
                "min_chapters": 5,
                "max_chapters": 7,
                "min_lessons": 4,
                "max_lessons": 5,
                "teach_words_min": 180,
                "teach_words_max": 320,
                "flashcards_per_lesson": "2–3",
            },
            "exam_week": {
                "key": "exam_week",
                "label": "Prüfungswoche",
                "min_chapters": 7,
                "max_chapters": 10,
                "min_lessons": 5,
                "max_lessons": 6,
                "teach_words_min": 220,
                "teach_words_max": 400,
                "flashcards_per_lesson": "3–4",
            },
            "crash": {
                "key": "exam_week",
                "label": "Prüfungswoche",
                "min_chapters": 6,
                "max_chapters": 8,
                "min_lessons": 5,
                "max_lessons": 6,
                "teach_words_min": 250,
                "teach_words_max": 400,
                "flashcards_per_lesson": "3–4",
            },
        }
        band = bands[intensity]
        return {
            **band,
            "days_until_exam": days_left,
            "unlock_all_chapters": band["key"] == "exam_week",
        }

    @staticmethod
    def generate_smart_learning(
        content: List[Any],
        focus: str = "",
        exam_date: str = "",
        model_preference: str = None,
        return_meta: bool = False,
        difficulty: str = None,
        question_frequency: str = None,
        focus_mode: str = None,
        custom_prompt: str = None,
        exam_preset: str = None,
        scope_intensity: str = None,
        material_profile: Optional[Dict[str, Any]] = None,
        learn_content_mode: str = None,
    ) -> Any:
        """Builds a Lumivara-style smart learning journey (chapters + readiness shell) from folder material."""
        try:
            profile = material_profile or detect_material_profile(content)
            model = genai.GenerativeModel(
                model_for_task("smart_learning", model_preference, content=content),
                generation_config={"response_mime_type": "application/json"},
            )
            focus_line = (focus or "").strip() or "Gesamtes Material prüfungsrelevant aufbereiten"
            exam_line = (exam_date or "").strip()
            exam_hint = f"- Geplante Prüfung / Zieltermin: {exam_line}\n" if exam_line else ""
            diff = str(difficulty or "exam").strip().lower()
            if diff not in ("basics", "exam", "hard"):
                diff = "exam"
            freq = str(question_frequency or "standard").strip().lower()
            if freq not in ("standard", "compact", "chapter_end"):
                freq = "standard"
            fmode = str(focus_mode or profile.get("focus_mode") or "balanced").strip().lower()
            if fmode not in ("theory", "balanced", "practice"):
                fmode = "balanced"
            custom_line = (custom_prompt or "").strip()
            custom_block = f"\nZUSÄTZLICHE NUTZERANWEISUNG:\n{custom_line}\n" if custom_line else ""
            preset = AIService._smart_learning_exam_preset(exam_preset)
            scope = AIService._smart_learning_scope(exam_date, diff, scope_intensity)
            days_hint = (
                f" ({scope['days_until_exam']} Tage bis zur Prüfung)"
                if scope.get("days_until_exam") is not None
                else ""
            )
            diff_hint = {
                "basics": "Erklärungen einfach und einsteigerfreundlich; Checks eher grundlegend.",
                "exam": "Prüfungsnahes Klausurniveau; typische Fallstricke abdecken.",
                "hard": "Anspruchsvoll, Transferaufgaben, knifflige Edge-Cases.",
            }[diff]
            focus_hint = {
                "theory": "Mehr Theorie/Erklärungen, etwas weniger reine Drill-Fragen.",
                "balanced": "Ausgewogen Theorie und Praxis.",
                "practice": "Kürzere Lehreinheiten, mehr und tiefere Übungsfragen.",
            }[fmode]

            prompt = f"""
Du bist ein KI-Lerncoach (Duolingo-Stil). Erstelle aus dem Material eine SMART-LEARNING-LERNREISE:
Kapitel mit kurzem Überblick PLUS Lehrbuch-Lektionen (erklären in Batches von 3–4, danach gebündelt testen), plus Lückentexte/Freitext und eine Probeklausur.

FOKUS: {focus_line}
{exam_hint}
{profile.get("prompt_block") or ""}
Passe Kapitel, Checks und Karteikarten an dieses Materialprofil an.
STOFFDICHTE: {scope["label"]}{days_hint} — Ziel {scope["min_chapters"]}–{scope["max_chapters"]} Kapitel, je {scope["min_lessons"]}–{scope["max_lessons"]} Lektionen, Teach {scope["teach_words_min"]}–{scope["teach_words_max"]} Wörter.
SCHWIERIGKEIT: {diff} — {diff_hint}
FOKUS-MODUS: {fmode} — {focus_hint}
FRAGEN-FREQUENZ (UI): {freq} (nur Hinweis; Checks pro Lesson trotzdem liefern)
PROBEKLAUSUR-ZIEL: ca. {preset["target_q"]} Aufgaben, ~{preset.get("total_points", preset["target_q"] * 4)} Punkte, time_limit_sec ≈ {preset["time_limit_sec"]}
{AIService._exam_prompt_rules(preset)}
{custom_block}
{MATH_ACCURACY_INSTRUCTIONS}

ANFORDERUNGEN:
1. {scope["min_chapters"]}–{scope["max_chapters"]} Kapitel in sinnvoller Lernreihenfolge (Fundament → Anwendung). IDs STABIL: "ch1"… "chN".
   Decke ALLE prüfungsrelevanten Themen aus dem Material ab — nicht auf wenige Oberkapitel kollabieren.
   Bei knapper Zeit: Tiefe und Übungsdichte erhöhen, Stoff NICHT weglassen. Dichte Kapitel aufteilen.
2. Jedes Kapitel: Titel, summary (2–4 Sätze), 3–5 key_points.
3. Pro Kapitel {scope["min_lessons"]}–{scope["max_lessons"]} lessons (Lehrbuch-Stil). Lesson-IDs STABIL: "ch1-l1", "ch1-l2", "ch1-l3", … Jede Lesson:
   - teach: Mini-Lehrbuchkapitel (ca. {scope["teach_words_min"]}–{scope["teach_words_max"]} Wörter), KEIN Karteikarten-Kurztext.
     Struktur: kurze Einleitung → Kernidee / Konzept erklären → optional anschauliche Alltags-/Strukturbeispiele OHNE Rechenweg → Formeln NUR als Definition in $...$ / $$...$$ → 1 Merksatz.
     VERBOTEN im teach: Berechnungsaufgaben, Übungsaufgaben, „Berechne…“, „Löse…“, Zahlenbeispiele zum Ausrechnen, Schritt-für-Schritt-Rechnungen. Nur Konzeptverständnis.
   - check: EINE spielerische Übungsfrage zur Lesson (wird später im Batch geprüft). Typen mischen — mind. 3 verschiedene Typen pro Kapitel:
     * "mc" oder "true_false": prompt, 2–4 options, answer, explanation
     * "cloze" (Lückentext): prompt mit genau einer oder zwei Lücken als {{{{Antwort}}}}, plus blanks-Array, explanation. KEINE options.
       Alternativen in blanks mit "|" (z. B. "Pointer|Zeiger") ODER accepted_answers: 2–5 Varianten.
     * "short_answer": kurze Verständnisfrage (KEINE reine Rechenaufgabe); prompt, answer (Musterlösung), optional blanks mit Keywords (Reihenfolge egal), accepted_answers mit 2–5 Synonymen/Pluralformen/Paraphrasen, explanation. KEINE options.
     * "matching" (Zuordnen / Verbinden): prompt (z. B. „Ordne zu“), options = linke Spalte (3–5 Begriffe), blanks = passende rechte Spalte in GLEICHER Reihenfolge wie options, answer = blanks mit " | " verbunden, explanation.
     * "drawing" (Zeichnen/Diagramm): wenn Material Abläufe, Programmablaufpläne, Flussdiagramme, Strukturen enthält — prompt fordert Skizze; answer = kurze Musterbeschreibung; rubric = 3–6 prüfbare Kriterien (Knoten, Reihenfolge, Bedingungen); allow_upload true; explanation. KEINE options.
   - flashcards: {scope["flashcards_per_lesson"]} kurze Karteikarten (front/back) zur Lesson — Begriff/Frage → kurze Antwort. KEINE Rechenaufgaben.
   - Bevorzugte Check-Typen laut Materialprofil: {", ".join(profile.get("smart_check_types") or [])}.
   - Pro Kapitel mindestens EINE Lesson mit type "cloze" und mindestens EINE mit type "matching", außer das Profil nennt matching nicht.
   - Wenn das Material Diagramme/Abläufe/PAPs nahelegt oder das Profil drawing enthält: mindestens EINE Lesson mit type "drawing" in der gesamten Reise.
   - Bei Sprachlernen: flashcards sind Vokabelkarten; Checks prüfen Bedeutung, Form und Satzlücke.
4. exam (Probeklausur): siehe PROBEKLAUSUR-Regeln oben. {preset["target_q"] - 1}–{preset["target_q"] + 1} Aufgaben mit points + task_label über ALLE Kapitel; jede mit chapter_id; time_limit_sec {preset["time_limit_sec"]}; instructions + total_points.
5. Titel der Lernreise: prüfungsnah und konkret.
6. source_hint: ein Satz zum Material.
7. readiness immer 0; progress.completed_chapter_ids=[], completed_lesson_ids=[], practice_sessions=0, exam_best_score=null, exam_completed_at=null.
8. IDs: Kapitel "ch1"…; Lessons "ch1-l1", "ch1-l2", …; Exam-Fragen "ex-q1"…
9. settings-Objekt: difficulty="{diff}", question_frequency="{freq}", focus_mode="{fmode}", exam_preset="{preset["key"]}", scope="{scope["key"]}"{f', custom_prompt={json.dumps(custom_line, ensure_ascii=False)}' if custom_line else ""}.
10. JSON streng gültig: in Strings Backslashes verdoppeln (LaTeX z. B. \\\\frac, \\\\alpha); keine rohen \\n außerhalb von Strings; keine Markdown-Codefences.

Ausgabe: EIN JSON-Objekt:
{{
  "title": "…",
  "readiness": 0,
  "source_hint": "…",
  "chapters": [
    {{
      "id": "ch1",
      "title": "…",
      "summary": "…",
      "key_points": ["…"],
      "lessons": [
        {{
          "id": "ch1-l1",
          "teach": "…",
          "check": {{
            "type": "mc",
            "prompt": "…?",
            "options": ["A", "B", "C", "D"],
            "answer": "A",
            "explanation": "…"
          }}
        }},
        {{
          "id": "ch1-l2",
          "teach": "…",
          "check": {{
            "type": "cloze",
            "prompt": "Strom ist Ladung pro Zeit: $I = {{{{Q/t}}}}$",
            "blanks": ["Q/t"],
            "answer": "Q/t",
            "explanation": "…"
          }}
        }}
      ]
    }}
  ],
  "exam": {{
    "title": "Probeklausur …",
    "time_limit_sec": {preset["time_limit_sec"]},
    "total_points": {preset.get("total_points", preset["target_q"] * 4)},
    "pass_percent": 50,
    "instructions": "Hilfsmittel: … . Bestehen ab ca. 50%.",
    "questions": [
      {{
        "id": "ex-q1",
        "task_label": "Aufgabe 1",
        "points": 5,
        "type": "short_answer",
        "chapter_id": "ch1",
        "prompt": "…?",
        "answer": "…",
        "accepted_answers": ["…"],
        "explanation": "…"
      }}
    ]
  }},
  "progress": {{
    "completed_chapter_ids": [],
    "completed_lesson_ids": [],
    "practice_sessions": 0,
    "exam_best_score": null,
    "exam_completed_at": null
  }}
}}

Analysiere das folgende Material und erstelle die Smart-Learning-Reise:
"""
            input_parts: List[Any] = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")

            try:
                result = AIService._loads_model_json(response.text, label="Smart-Learning-Antwort")
            except ValueError as parse_err:
                raise Exception(str(parse_err)) from parse_err
            if not isinstance(result, dict):
                raise Exception("Smart Learning Antwort muss ein JSON-Objekt sein.")
            chapters = result.get("chapters")
            if not isinstance(chapters, list) or len(chapters) == 0:
                raise Exception("Smart Learning braucht mindestens ein Kapitel.")

            # Normalize defaults
            result["title"] = str(result.get("title") or "Smart Learning").strip()
            result["readiness"] = 0
            result["source_hint"] = str(result.get("source_hint") or "").strip()
            old_progress = result.get("progress") if isinstance(result.get("progress"), dict) else {}
            result["progress"] = {
                "completed_chapter_ids": [],
                "completed_lesson_ids": [],
                "practice_sessions": int(old_progress.get("practice_sessions") or 0),
                "exam_best_score": None,
                "exam_completed_at": None,
            }
            normalized_chapters = []
            for i, ch in enumerate(chapters):
                if not isinstance(ch, dict):
                    continue
                cid = str(ch.get("id") or f"ch{i + 1}").strip() or f"ch{i + 1}"
                title = str(ch.get("title") or f"Kapitel {i + 1}").strip()
                summary = _finalize_study_markdown(str(ch.get("summary") or ""))
                kps = ch.get("key_points") or []
                if not isinstance(kps, list):
                    kps = [str(kps)]
                key_points = [_finalize_study_markdown(str(p)) for p in kps if str(p).strip()]
                lessons_raw = ch.get("lessons") or []
                if not isinstance(lessons_raw, list):
                    lessons_raw = []
                normalized_lessons = []
                for li, les in enumerate(lessons_raw):
                    if not isinstance(les, dict):
                        continue
                    teach = _finalize_study_markdown(str(les.get("teach") or ""))
                    check = les.get("check") if isinstance(les.get("check"), dict) else {}
                    prompt_q = _finalize_study_markdown(str(check.get("prompt") or ""))
                    answer = _finalize_study_markdown(str(check.get("answer") or ""))
                    explanation = _finalize_study_markdown(str(check.get("explanation") or ""))
                    ctype = str(check.get("type") or "mc").strip().lower()
                    is_cloze = ctype in ("cloze", "fill", "lueckentext", "lückentext")
                    is_short = ctype in ("short_answer", "short", "freitext", "code", "open")
                    is_match = ctype in ("matching", "match", "zuordnen", "verbinden", "connect", "pairs")
                    is_drawing = ctype in (
                        "drawing",
                        "draw",
                        "sketch",
                        "diagram",
                        "pap",
                        "flowchart",
                        "bild",
                        "zeichnen",
                    )
                    blanks_raw = check.get("blanks") if isinstance(check.get("blanks"), list) else []
                    blanks = [_finalize_study_markdown(str(b)) for b in blanks_raw if str(b).strip()]
                    options = check.get("options") if isinstance(check.get("options"), list) else []
                    options = [_finalize_study_markdown(str(o)) for o in options if str(o).strip()]
                    accepted_raw = check.get("accepted_answers") if isinstance(check.get("accepted_answers"), list) else []
                    accepted_answers = [
                        _finalize_study_markdown(str(a)).strip()
                        for a in accepted_raw
                        if str(a).strip()
                    ][:8]
                    rubric_raw = check.get("rubric") if isinstance(check.get("rubric"), list) else []
                    rubric = [
                        _finalize_study_markdown(str(r)).strip()
                        for r in rubric_raw
                        if str(r).strip()
                    ][:8]
                    # Optional pairs: [{left,right}, ...] → options/blanks
                    pairs_raw = check.get("pairs") if isinstance(check.get("pairs"), list) else []
                    if is_match and pairs_raw and (len(options) < 2 or len(blanks) < 2):
                        lefts, rights = [], []
                        for p in pairs_raw:
                            if not isinstance(p, dict):
                                continue
                            L = _finalize_study_markdown(str(p.get("left") or p.get("term") or ""))
                            R = _finalize_study_markdown(str(p.get("right") or p.get("def") or p.get("definition") or ""))
                            if L and R:
                                lefts.append(L)
                                rights.append(R)
                        if len(lefts) >= 2:
                            options, blanks = lefts, rights
                    if not teach or not prompt_q:
                        continue
                    if is_match:
                        if len(options) < 2 or len(blanks) < 2 or len(options) != len(blanks):
                            continue
                        if not answer:
                            answer = " | ".join(blanks)
                        check_obj = {
                            "type": "matching",
                            "prompt": prompt_q or "Ordne die Paare zu.",
                            "options": options,
                            "blanks": blanks,
                            "answer": answer,
                            "explanation": explanation,
                        }
                    elif is_cloze:
                        brace_answers = [_finalize_study_markdown(m) for m in re.findall(r"\{\{([^}]*)\}\}", prompt_q)]
                        if not blanks:
                            blanks = [b for b in brace_answers if b]
                        if not blanks and answer:
                            blanks = [answer]
                        if not blanks:
                            continue
                        if not answer:
                            answer = " | ".join(blanks)
                        check_obj = {
                            "type": "cloze",
                            "prompt": prompt_q,
                            "options": [],
                            "blanks": blanks,
                            "answer": answer,
                            "explanation": explanation,
                        }
                        if accepted_answers:
                            check_obj["accepted_answers"] = accepted_answers
                    elif is_short:
                        if not answer:
                            continue
                        check_obj = {
                            "type": "short_answer",
                            "prompt": prompt_q,
                            "options": [],
                            "blanks": blanks,
                            "answer": answer,
                            "explanation": explanation,
                        }
                        if accepted_answers:
                            check_obj["accepted_answers"] = accepted_answers
                    elif is_drawing:
                        if not prompt_q:
                            continue
                        if not answer:
                            answer = "; ".join(rubric) if rubric else "Sinnvolle Skizze zur Aufgabenstellung"
                        check_obj = {
                            "type": "drawing",
                            "prompt": prompt_q,
                            "options": [],
                            "answer": answer,
                            "explanation": explanation,
                            "allow_upload": check.get("allow_upload") is not False,
                        }
                        if rubric:
                            check_obj["rubric"] = rubric
                        if accepted_answers:
                            check_obj["accepted_answers"] = accepted_answers
                    else:
                        if not answer:
                            continue
                        if len(options) < 2:
                            options = ["Richtig", "Falsch"] if answer in ("Richtig", "Falsch") else [answer, "Andere Antwort"]
                        check_obj = {
                            "type": "true_false" if ctype == "true_false" else "mc",
                            "prompt": prompt_q,
                            "options": options,
                            "answer": answer,
                            "explanation": explanation,
                        }
                    lid = str(les.get("id") or f"{cid}-l{li + 1}").strip() or f"{cid}-l{li + 1}"
                    cards_raw = les.get("flashcards") if isinstance(les.get("flashcards"), list) else []
                    flashcards = []
                    for card in cards_raw:
                        if not isinstance(card, dict):
                            continue
                        front = _finalize_study_markdown(str(card.get("front") or "")).strip()
                        back = _finalize_study_markdown(str(card.get("back") or "")).strip()
                        if front and back:
                            flashcards.append({"front": front, "back": back})
                    lesson_row = {
                        "id": lid,
                        "teach": teach,
                        "check": check_obj,
                    }
                    if flashcards:
                        lesson_row["flashcards"] = flashcards[:4]
                    normalized_lessons.append(lesson_row)
                # Fallback: key points → mini lessons
                if not normalized_lessons and key_points:
                    for li, kp in enumerate(key_points[:4]):
                        normalized_lessons.append({
                            "id": f"{cid}-l{li + 1}",
                            "teach": kp,
                            "check": {
                                "type": "true_false",
                                "prompt": f"Stimmt das? {kp}",
                                "options": ["Richtig", "Falsch"],
                                "answer": "Richtig",
                                "explanation": kp,
                            },
                        })
                normalized_chapters.append({
                    "id": cid,
                    "title": title,
                    "summary": summary,
                    "key_points": key_points,
                    "lessons": normalized_lessons,
                })
            if not normalized_chapters:
                raise Exception("Keine gültigen Kapitel erzeugt.")
            result["chapters"] = normalized_chapters

            # Probeklausur / exam section
            exam_preset_info = AIService._smart_learning_exam_preset(
                (result.get("settings") or {}).get("exam_preset") if isinstance(result.get("settings"), dict) else None
            )
            exam_raw = result.get("exam") if isinstance(result.get("exam"), dict) else None
            normalized_exam_qs: List[Dict[str, Any]] = []
            if exam_raw:
                qs = exam_raw.get("questions") if isinstance(exam_raw.get("questions"), list) else []
                for qi, q in enumerate(qs):
                    if not isinstance(q, dict):
                        continue
                    row = AIService._normalize_one_exam_question(q, qi)
                    if row:
                        normalized_exam_qs.append(row)
            target_q = int(exam_preset_info["target_q"])
            # Only pad from lesson checks if the model delivered almost nothing —
            # recycled quiz checks make Probeklausuren feel unrealistic.
            min_keep = max(3, min(5, target_q // 2))
            if len(normalized_exam_qs) < min_keep:
                for ch in normalized_chapters:
                    cid = ch.get("id")
                    for les in ch.get("lessons") or []:
                        chk = les.get("check") or {}
                        if not isinstance(chk, dict) or not chk.get("prompt"):
                            continue
                        pad = AIService._normalize_one_exam_question(
                            {
                                **chk,
                                "id": f"ex-{les.get('id') or len(normalized_exam_qs) + 1}",
                                "chapter_id": cid,
                                "task_label": f"Aufgabe {len(normalized_exam_qs) + 1}",
                            },
                            len(normalized_exam_qs),
                        )
                        if pad:
                            normalized_exam_qs.append(pad)
                        if len(normalized_exam_qs) >= target_q:
                            break
                    if len(normalized_exam_qs) >= target_q:
                        break
            if normalized_exam_qs:
                try:
                    tls = int((exam_raw or {}).get("time_limit_sec") or exam_preset_info["time_limit_sec"])
                except Exception:
                    tls = int(exam_preset_info["time_limit_sec"])
                points_sum = sum(int(q.get("points") or 0) for q in normalized_exam_qs[: target_q + 2])
                try:
                    total_pts = int(
                        (exam_raw or {}).get("total_points")
                        or exam_preset_info.get("total_points")
                        or points_sum
                        or target_q * 4
                    )
                except Exception:
                    total_pts = int(exam_preset_info.get("total_points") or points_sum or target_q * 4)
                try:
                    pass_pct = int((exam_raw or {}).get("pass_percent") or exam_preset_info.get("pass_percent") or 50)
                except Exception:
                    pass_pct = 50
                instructions = str((exam_raw or {}).get("instructions") or "").strip()
                result["exam"] = {
                    "title": str((exam_raw or {}).get("title") or "Probeklausur").strip() or "Probeklausur",
                    "time_limit_sec": max(60, min(7200, tls)),
                    "total_points": max(1, min(200, total_pts)),
                    "pass_percent": max(0, min(100, pass_pct)),
                    "instructions": instructions[:800],
                    "questions": normalized_exam_qs[: max(target_q + 2, target_q)],
                }
            else:
                result["exam"] = None

            # Persist customization settings on the journey
            from material_profile import apply_profile_to_smart_settings
            result["settings"] = apply_profile_to_smart_settings(
                {
                    "difficulty": diff,
                    "question_frequency": freq,
                    "focus_mode": fmode,
                    "exam_preset": exam_preset_info["key"],
                    "scope": scope["key"],
                    "scope_label": scope["label"],
                    "days_until_exam": scope.get("days_until_exam"),
                    "unlock_all_chapters": bool(scope.get("unlock_all_chapters")),
                    "min_chapters": scope["min_chapters"],
                    "max_chapters": scope["max_chapters"],
                    **({"custom_prompt": custom_line} if custom_line else {}),
                },
                profile,
                requested_mode=str(learn_content_mode or ""),
            )
            if "session_awards" not in result or not isinstance(result.get("session_awards"), dict):
                result["session_awards"] = {"lesson_ids": [], "exam_runs": []}

            if not return_meta:
                return result
            return {
                "data": result,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Smart Learning Error: {e}")
            raise Exception(f"Fehler bei Smart Learning: {str(e)}")

    @staticmethod
    def generate_smart_learning_exam(
        content: List[Any],
        *,
        chapters: List[Dict[str, Any]],
        exam_preset: str = "standard",
        difficulty: str = None,
        custom_prompt: str = None,
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Generate/expand only the Probeklausur for an existing Smart Learning journey."""
        try:
            preset = AIService._smart_learning_exam_preset(exam_preset)
            diff = str(difficulty or "exam").strip().lower()
            if diff not in ("basics", "exam", "hard"):
                diff = "exam"
            custom_line = (custom_prompt or "").strip()
            chapter_lines = []
            for ch in chapters or []:
                if not isinstance(ch, dict):
                    continue
                cid = str(ch.get("id") or "")
                title = str(ch.get("title") or cid)
                chapter_lines.append(f"- {cid}: {title}")
            chapter_block = "\n".join(chapter_lines) if chapter_lines else "- (Kapitel aus Material ableiten)"
            model = genai.GenerativeModel(
                model_for_task("smart_learning", model_preference, content=content),
                generation_config={"response_mime_type": "application/json"},
            )
            diff_line = {
                "basics": "Grundlagen prüfen, aber trotzdem klausurähnlich formulieren.",
                "exam": "Prüfungsniveau: Transfer, typische Fallstricke, Mehrschritt.",
                "hard": "Anspruchsvoll: knifflige Edge-Cases, Transfer über Kapitel hinweg.",
            }.get(diff, "Prüfungsniveau.")
            prompt = f"""
Erstelle eine realistische schriftliche Probeklausur als JSON für Smart Learning.
Kapitel (chapter_id verwenden):
{chapter_block}

Schwierigkeit: {diff} — {diff_line}
{AIService._exam_prompt_rules(preset)}
Wenn im angehängten Material Übungsblätter, Tests oder Altklausuren vorkommen: baue die Probeklausur vorrangig nach deren Aufbau (Aufgabenfolge, Teilaufgaben, Punkte, Stil) — aber formuliere JEDE Aufgabe selbstständig lösbar (keine „siehe Aufgabe …“-Verweise aus den Vorlagen übernehmen).
{"Zusatz vom Nutzer: " + custom_line if custom_line else ""}
{MATH_ACCURACY_INSTRUCTIONS}

Ausgabe NUR ein JSON-Objekt:
{{
  "title": "Probeklausur …",
  "time_limit_sec": {preset["time_limit_sec"]},
  "total_points": {preset.get("total_points", preset["target_q"] * 4)},
  "pass_percent": 50,
  "instructions": "Hilfsmittel / Hinweise …",
  "questions": [
    {{
      "id": "ex-q1",
      "task_label": "Aufgabe 1",
      "points": 5,
      "type": "short_answer",
      "chapter_id": "ch1",
      "prompt": "…",
      "answer": "…",
      "accepted_answers": ["…"],
      "explanation": "…"
    }}
  ]
}}
"""
            input_parts: List[Any] = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)
            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Klausur-Antwort vom Modell.")
            try:
                raw = AIService._loads_model_json(response.text, label="Klausur-Antwort")
            except ValueError as parse_err:
                raise Exception(str(parse_err)) from parse_err
            if not isinstance(raw, dict):
                raise Exception("Klausur muss ein JSON-Objekt sein.")
            qs_out: List[Dict[str, Any]] = []
            for qi, q in enumerate(raw.get("questions") or []):
                if not isinstance(q, dict):
                    continue
                row = AIService._normalize_one_exam_question(q, qi)
                if row:
                    qs_out.append(row)
                if len(qs_out) >= preset["target_q"] + 2:
                    break
            try:
                tls = int(raw.get("time_limit_sec") or preset["time_limit_sec"])
            except Exception:
                tls = int(preset["time_limit_sec"])
            points_sum = sum(int(q.get("points") or 0) for q in qs_out)
            try:
                total_pts = int(raw.get("total_points") or preset.get("total_points") or points_sum or preset["target_q"] * 4)
            except Exception:
                total_pts = int(preset.get("total_points") or points_sum or preset["target_q"] * 4)
            try:
                pass_pct = int(raw.get("pass_percent") or preset.get("pass_percent") or 50)
            except Exception:
                pass_pct = 50
            exam = {
                "title": str(raw.get("title") or "Probeklausur").strip() or "Probeklausur",
                "time_limit_sec": max(60, min(7200, tls)),
                "total_points": max(1, min(200, total_pts)),
                "pass_percent": max(0, min(100, pass_pct)),
                "instructions": str(raw.get("instructions") or "").strip()[:800],
                "questions": qs_out[: max(int(preset["target_q"]) + 2, int(preset["target_q"]))],
            }
            if not return_meta:
                return exam
            return {
                "data": exam,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Smart Learning Exam Error: {e}")
            raise Exception(f"Fehler bei Probeklausur: {str(e)}")

    @staticmethod
    def generate_smart_learning_deep_session(
        content: List[Any],
        *,
        target_minutes: int = 60,
        focus: str = "",
        chapters_hint: Optional[List[Dict[str, Any]]] = None,
        lesson_ids: Optional[List[str]] = None,
        completed_lesson_ids: Optional[List[str]] = None,
        prefer_incomplete: bool = True,
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Guided multi-method deep learning session sized to target_minutes."""
        try:
            minutes = int(target_minutes or 60)
            minutes = max(20, min(120, minutes))
            model = genai.GenerativeModel(
                model_for_task("smart_learning", model_preference, content=content),
                generation_config={"response_mime_type": "application/json"},
            )
            focus_line = (focus or "").strip() or "Prüfungsrelevanten Stoff vertiefen"
            done_set = {str(x).strip() for x in (completed_lesson_ids or []) if str(x).strip()}
            want_set = {str(x).strip() for x in (lesson_ids or []) if str(x).strip()}

            chapter_lines: List[str] = []
            lesson_lines: List[str] = []
            selected_lessons: List[str] = []
            open_lessons: List[str] = []
            for ch in chapters_hint or []:
                if not isinstance(ch, dict):
                    continue
                cid = str(ch.get("id") or "").strip()
                title = str(ch.get("title") or "").strip()
                if cid or title:
                    chapter_lines.append(f"- {cid or '?'}: {title or 'Kapitel'}")
                lessons = ch.get("lessons") if isinstance(ch.get("lessons"), list) else []
                for les in lessons:
                    if not isinstance(les, dict):
                        continue
                    lid = str(les.get("id") or "").strip()
                    if not lid:
                        continue
                    teach = str(les.get("teach") or "").strip().replace("\n", " ")
                    preview = (teach[:90] + "…") if len(teach) > 90 else teach
                    status = "fertig" if lid in done_set else "offen"
                    check = les.get("check") if isinstance(les.get("check"), dict) else {}
                    cprompt = str((check or {}).get("prompt") or "").strip()
                    label = preview or cprompt or lid
                    row = f"- [{status}] {cid or '?'} / {lid}: {label}"
                    if want_set and lid not in want_set:
                        continue
                    lesson_lines.append(row)
                    if status == "offen":
                        open_lessons.append(lid)
                    if want_set and lid in want_set:
                        selected_lessons.append(lid)

            # If explicit ids were requested but none matched catalog, still list them
            if want_set and not selected_lessons:
                for lid in sorted(want_set):
                    lesson_lines.append(f"- [gewählt] {lid}")
                    selected_lessons.append(lid)

            chapter_block = "\n".join(chapter_lines) if chapter_lines else "- (Themen aus Material ableiten)"
            lesson_block = "\n".join(lesson_lines[:80]) if lesson_lines else "- (keine Lektionsliste — aus Material ableiten)"

            scope_rules: List[str] = []
            if want_set:
                scope_rules.append(
                    "SCOPE: Nutze NUR die gewählten Lektionen unten. Andere Kapitel nur kurz als Kontext, nicht als Hauptinhalt."
                )
                scope_rules.append(
                    "Gewählte Lektions-IDs: " + ", ".join(selected_lessons[:40] or sorted(want_set)[:40])
                )
            elif prefer_incomplete:
                if open_lessons:
                    scope_rules.append(
                        "SCOPE: Priorisiere OFFENE (noch nicht fertige) Lektionen. Fertige nur als kurze Wiederholung, falls Zeit bleibt."
                    )
                    scope_rules.append(
                        "Offene Lektions-IDs: " + ", ".join(open_lessons[:40])
                    )
                else:
                    scope_rules.append(
                        "SCOPE: Alle Lektionen sind fertig — baue eine Wiederholungs-/Vertiefungs-Session über den Kernstoff."
                    )
            else:
                scope_rules.append("SCOPE: Gesamter Lernpfad, aber Fokus-Text des Users gewichten.")
            if (focus or "").strip():
                scope_rules.append(
                    f"USER-BESCHREIBUNG was gelernt werden soll: {(focus or '').strip()[:800]}"
                )
            scope_block = "\n".join(scope_rules)

            # Rough step budget: ~5–8 min average per step
            min_steps = max(6, minutes // 8)
            max_steps = max(min_steps + 2, minutes // 4)

            prompt = f"""
Du bist ein KI-Lerncoach für TIEFES LERNEN. Erstelle EINE geführte Lernsession von ca. {minutes} Minuten.
Der Lernende soll OHNE Extra-Material nur mit dieser Session lernen können.

FOKUS: {focus_line}
{scope_block}

VORHANDENE KAPITEL (Orientierung):
{chapter_block}

LEKTIONEN MIT FORTSCHRITT ([offen] = noch nicht fertig, [fertig] = bereits abgeschlossen):
{lesson_block}

{MATH_ACCURACY_INSTRUCTIONS}

ANFORDERUNGEN:
1. target_minutes = {minutes}. Summe estimated_minutes aller steps ≈ {minutes} (±10 %).
2. {min_steps}–{max_steps} steps mit gemischten Typen:
   - teach: längerer Lehrtext (Markdown, 180–450 Wörter), KEINE Rechenaufgaben — an den gewählten/offenen Lektionen ausrichten
   - flashcards: 3–6 Karten front/back
   - exercise: eine Check-Frage (mc / cloze / short_answer / matching / drawing) mit explanation; bei Freitext/Lücke accepted_answers; bei drawing: rubric 3–6 Kriterien
   - note: note_prompt — Aufforderung, in eigenen Worten zu notieren
   - recall: aktive Abruf-Frage ohne Optionen (short_answer-ähnlich) + Musterlösung in answer + accepted_answers
   - break: kurze Pause / Atemzug (1–2 Min)
   - summary: Abschluss-Zusammenfassung der Session
3. Reihenfolge pädagogisch: Warm-up → Lehre → Notiz → Übung → … → Summary am Ende.
4. IDs stabil: session "ds1", steps "ds1-s1"…
5. JSON streng gültig (Backslashes in LaTeX verdoppeln).
6. Wurzel MUSS ein JSON-Objekt sein — KEIN Array. Keine Markdown-Fences.
7. Titel der Session soll den Fokus/die gewählten Themen widerspiegeln.

Ausgabe: EIN JSON-Objekt (nicht eine Liste):
{{
  "id": "ds1",
  "title": "…",
  "target_minutes": {minutes},
  "steps": [
    {{
      "id": "ds1-s1",
      "type": "teach",
      "title": "…",
      "estimated_minutes": 8,
      "body": "…"
    }},
    {{
      "id": "ds1-s2",
      "type": "note",
      "title": "…",
      "estimated_minutes": 4,
      "note_prompt": "Schreibe in eigenen Worten…"
    }},
    {{
      "id": "ds1-s3",
      "type": "exercise",
      "title": "…",
      "estimated_minutes": 5,
      "check": {{
        "type": "short_answer",
        "prompt": "…?",
        "answer": "…",
        "accepted_answers": ["…", "…"],
        "explanation": "…"
      }}
    }}
  ]
}}

Analysiere das Material und erstelle die Deep-Learning-Session:
"""
            input_parts: List[Any] = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Deep-Session-Antwort vom Modell.")
            try:
                parsed = AIService._loads_model_json(
                    response.text, label="Deep-Session-Antwort", prefer_object=True
                )
                raw = AIService._coerce_deep_session_payload(parsed, minutes=minutes)
            except ValueError as parse_err:
                raise Exception(str(parse_err)) from parse_err

            sid = str(raw.get("id") or "ds1").strip() or "ds1"
            title = str(raw.get("title") or f"Tiefes Lernen ({minutes} Min)").strip()
            steps_raw = raw.get("steps") if isinstance(raw.get("steps"), list) else []
            allowed_types = {"teach", "flashcards", "exercise", "note", "recall", "break", "summary"}
            steps_out: List[Dict[str, Any]] = []
            for i, st in enumerate(steps_raw):
                if not isinstance(st, dict):
                    continue
                stype = str(st.get("type") or "").strip().lower()
                if stype not in allowed_types:
                    continue
                try:
                    est = int(st.get("estimated_minutes") or 5)
                except Exception:
                    est = 5
                est = max(1, min(30, est))
                step: Dict[str, Any] = {
                    "id": str(st.get("id") or f"{sid}-s{i + 1}").strip() or f"{sid}-s{i + 1}",
                    "type": stype,
                    "title": str(st.get("title") or f"Schritt {i + 1}").strip(),
                    "estimated_minutes": est,
                }
                body = _finalize_study_markdown(str(st.get("body") or "")).strip()
                if body:
                    step["body"] = body
                note_prompt = str(st.get("note_prompt") or "").strip()
                if note_prompt:
                    step["note_prompt"] = note_prompt
                cards_raw = st.get("flashcards") if isinstance(st.get("flashcards"), list) else []
                cards = []
                for card in cards_raw:
                    if not isinstance(card, dict):
                        continue
                    front = _finalize_study_markdown(str(card.get("front") or "")).strip()
                    back = _finalize_study_markdown(str(card.get("back") or "")).strip()
                    if front and back:
                        cards.append({"front": front, "back": back})
                if cards:
                    step["flashcards"] = cards[:8]
                check_raw = st.get("check") if isinstance(st.get("check"), dict) else None
                if check_raw and stype in ("exercise", "recall"):
                    prompt_q = _finalize_study_markdown(str(check_raw.get("prompt") or "")).strip()
                    answer = _finalize_study_markdown(str(check_raw.get("answer") or "")).strip()
                    explanation = _finalize_study_markdown(str(check_raw.get("explanation") or "")).strip()
                    ctype = str(check_raw.get("type") or "short_answer").strip().lower()
                    blanks_raw = check_raw.get("blanks") if isinstance(check_raw.get("blanks"), list) else []
                    blanks = [_finalize_study_markdown(str(b)) for b in blanks_raw if str(b).strip()]
                    options = check_raw.get("options") if isinstance(check_raw.get("options"), list) else []
                    options = [_finalize_study_markdown(str(o)) for o in options if str(o).strip()]
                    accepted_raw = (
                        check_raw.get("accepted_answers")
                        if isinstance(check_raw.get("accepted_answers"), list)
                        else []
                    )
                    accepted_answers = [
                        _finalize_study_markdown(str(a)).strip() for a in accepted_raw if str(a).strip()
                    ][:8]
                    if stype == "recall":
                        ctype = "short_answer"
                    if ctype in ("cloze", "fill", "lückentext", "lueckentext"):
                        if not blanks and answer:
                            blanks = [answer]
                        if blanks:
                            step["check"] = {
                                "type": "cloze",
                                "prompt": prompt_q,
                                "options": [],
                                "blanks": blanks,
                                "answer": answer or " | ".join(blanks),
                                "explanation": explanation,
                                **({"accepted_answers": accepted_answers} if accepted_answers else {}),
                            }
                    elif ctype in ("matching", "match", "zuordnen"):
                        if len(options) >= 2 and len(blanks) >= 2 and len(options) == len(blanks):
                            step["check"] = {
                                "type": "matching",
                                "prompt": prompt_q or "Ordne zu.",
                                "options": options,
                                "blanks": blanks,
                                "answer": answer or " | ".join(blanks),
                                "explanation": explanation,
                            }
                    elif ctype in ("mc", "true_false", "truefalse", "tf"):
                        if answer:
                            if len(options) < 2:
                                options = (
                                    ["Richtig", "Falsch"]
                                    if answer in ("Richtig", "Falsch")
                                    else [answer, "Andere Antwort"]
                                )
                            step["check"] = {
                                "type": "true_false" if "true" in ctype or ctype == "tf" else "mc",
                                "prompt": prompt_q,
                                "options": options,
                                "answer": answer,
                                "explanation": explanation,
                            }
                    elif ctype in ("drawing", "draw", "sketch", "diagram", "pap", "flowchart", "zeichnen"):
                        rubric_raw = check_raw.get("rubric") if isinstance(check_raw.get("rubric"), list) else []
                        rubric = [
                            _finalize_study_markdown(str(r)).strip() for r in rubric_raw if str(r).strip()
                        ][:8]
                        if prompt_q:
                            step["check"] = {
                                "type": "drawing",
                                "prompt": prompt_q,
                                "options": [],
                                "answer": answer or ("; ".join(rubric) if rubric else "Sinnvolle Skizze"),
                                "explanation": explanation,
                                "allow_upload": check_raw.get("allow_upload") is not False,
                                **({"rubric": rubric} if rubric else {}),
                                **({"accepted_answers": accepted_answers} if accepted_answers else {}),
                            }
                    elif prompt_q and answer:
                        step["check"] = {
                            "type": "short_answer",
                            "prompt": prompt_q,
                            "options": [],
                            "blanks": blanks,
                            "answer": answer,
                            "explanation": explanation,
                            **({"accepted_answers": accepted_answers} if accepted_answers else {}),
                        }
                if stype == "teach" and not step.get("body"):
                    continue
                if stype == "note" and not step.get("note_prompt"):
                    step["note_prompt"] = "Fasse das Wichtigste in eigenen Worten zusammen."
                if stype in ("exercise", "recall") and not step.get("check"):
                    continue
                if stype == "flashcards" and not step.get("flashcards"):
                    continue
                steps_out.append(step)

            if len(steps_out) < 3:
                raise Exception("Deep Session hat zu wenige gültige Schritte.")

            total_est = sum(int(s.get("estimated_minutes") or 0) for s in steps_out)
            # Soft rescale toward target if wildly off
            if total_est > 0 and (total_est < minutes * 0.55 or total_est > minutes * 1.55):
                scale = minutes / float(total_est)
                for s in steps_out:
                    s["estimated_minutes"] = max(1, min(30, int(round(int(s["estimated_minutes"]) * scale))))

            session = {
                "id": sid,
                "title": title,
                "target_minutes": minutes,
                "steps": steps_out,
                "created_at": datetime.utcnow().isoformat() + "Z",
            }
            if not return_meta:
                return session
            return {
                "data": session,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Smart Learning Deep Session Error: {e}")
            raise Exception(f"Fehler bei Tiefem Lernen: {str(e)}")

    @staticmethod
    def grade_smart_learning_drawing(
        *,
        image_png_b64: str,
        prompt: str,
        answer: str = "",
        rubric: Optional[List[str]] = None,
        explanation: str = "",
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Vision-grade a student drawing / uploaded diagram against a rubric."""
        import base64
        from io import BytesIO

        try:
            raw_b64 = (image_png_b64 or "").strip()
            if raw_b64.startswith("data:"):
                raw_b64 = raw_b64.split(",", 1)[-1].strip()
            if not raw_b64:
                raise Exception("Kein Bild zur Auswertung übermittelt.")
            try:
                raw_bytes = base64.b64decode(raw_b64)
            except Exception as dec_err:
                raise Exception("Bild konnte nicht gelesen werden.") from dec_err
            if len(raw_bytes) > 4 * 1024 * 1024:
                raise Exception("Bild zu groß (max. 4 MB). Bitte Foto komprimieren oder Ausschnitt wählen.")

            from PIL import Image

            pil_img = Image.open(BytesIO(raw_bytes)).convert("RGB")
            # Cap long edge for cost/latency
            max_edge = 1280
            w, h = pil_img.size
            scale = min(1.0, max_edge / float(max(w, h, 1)))
            if scale < 1.0:
                pil_img = pil_img.resize((max(1, int(w * scale)), max(1, int(h * scale))))

            rubric_list = [str(r).strip() for r in (rubric or []) if str(r).strip()][:8]
            rubric_block = "\n".join(f"- {r}" for r in rubric_list) if rubric_list else "- (allgemeine fachliche Korrektheit zur Aufgabe)"
            q = (prompt or "").strip() or "Zeichne das geforderte Diagramm."
            model_answer = (answer or "").strip()
            expl = (explanation or "").strip()

            grade_prompt = f"""Du bewertest eine Schüler-Antwort als BILD: Handschrift, Skizze, Diagramm oder Foto einer handgeschriebenen/gezeichneten Lösung.

AUFGABE:
{q}

MUSTER / ERWARTUNG:
{model_answer or "(siehe Rubrik)"}

RUBRIK (jedes Kriterium prüfen):
{rubric_block}

{("Zusatz-Erklärung für dich: " + expl) if expl else ""}

STRIKTE REGELN — unbedingt einhalten:
1. Das Bild MUSS eine erkennbare fachliche Antwort zur AUFGABE enthalten (lesbare Handschrift, Formeln, Code, Diagramm, Stichpunkte zur Frage).
2. Zeigt das Bild etwas anderes (Tier, Hund, Katze, Person, Landschaft, Meme, Deko, leeres Blatt, unleserlicher Klecks, Screenshot ohne Antworttext) → contains_answer=false, score=0, correct=false.
3. Rate NIEMALS den Inhalt und erfinde KEINE gelesene Antwort. Wenn du die Lösung nicht klar erkennst → score 0 (oder höchstens 1 bei teilweise lesbar).
4. Vergleiche NUR das, was im Bild wirklich steht, mit Muster/Rubrik. Die Musterlösung im Prompt ist KEINE Schülerantwort.
5. Sei streng: bei Zweifel immer den niedrigeren Score wählen. Volle Punktzahl nur bei klar erkennbarer, inhaltlich passender Antwort.

Antworte NUR mit gültigem JSON (kein Markdown):
{{
  "contains_answer": false,
  "score": 0,
  "correct": false,
  "feedback": "kurze Begründung auf Deutsch (1–3 Sätze)",
  "matched_rubric": ["erfüllte Kriterien…"]
}}

Bewertung:
- contains_answer = true NUR wenn im Bild klar eine fachliche Antwort zur Aufgabe erkennbar ist
- wenn contains_answer false → score MUSS 0 und correct false
- score 2 = ausreichend richtig für „bestanden“ (Kern der Rubrik im Bild erkennbar, auch wenn unsauber)
- score 1 = teilweise (wichtige Teile fehlen, falsch oder kaum lesbar)
- score 0 = falsch / unleserlich / irrelevant / nicht zur Aufgabe
- correct = true nur wenn score == 2 UND contains_answer == true
- matched_rubric: nur Kriterien, die klar im Bild erfüllt sind (sonst [])
"""

            model = genai.GenerativeModel(
                model_for_task("handwriting", model_preference),
                generation_config={
                    "temperature": 0.2,
                    "max_output_tokens": 512,
                    "response_mime_type": "application/json",
                },
            )
            response = model.generate_content(
                [grade_prompt, pil_img],
                safety_settings=SAFETY_SETTINGS,
            )
            if not response.text:
                raise Exception("Leere Bewertungsantwort vom Modell.")
            try:
                parsed = AIService._loads_model_json(
                    response.text, label="Zeichnungs-Bewertung", prefer_object=True
                )
            except ValueError as parse_err:
                raise Exception(str(parse_err)) from parse_err
            if not isinstance(parsed, dict):
                raise Exception("Bewertung war kein JSON-Objekt.")

            try:
                score = int(parsed.get("score"))
            except Exception:
                score = 0
            score = max(0, min(2, score))

            contains_raw = parsed.get("contains_answer")
            if isinstance(contains_raw, str):
                low = contains_raw.strip().lower()
                if low in ("false", "0", "no", "nein"):
                    contains_answer = False
                elif low in ("true", "1", "yes", "ja"):
                    contains_answer = True
                else:
                    contains_answer = None
            elif contains_raw is None:
                contains_answer = None
            else:
                contains_answer = bool(contains_raw)

            # Irrelevant / non-answer images → always fail.
            if contains_answer is False:
                score = 0
            # Full credit requires an explicit contains_answer=true (blocks dog photos etc.).
            elif score >= 2 and contains_answer is not True:
                score = 0
                contains_answer = False

            correct = score >= 2 and contains_answer is True
            feedback = str(parsed.get("feedback") or "").strip()
            if contains_answer is False:
                feedback = feedback or (
                    "Das Bild enthält keine erkennbare Antwort zur Aufgabe "
                    "(z. B. Handschrift, Skizze oder Notizen). Bitte die Lösung fotografieren."
                )
            elif not feedback:
                feedback = "Gut erkennbar." if correct else "Noch nicht ausreichend."
            matched = parsed.get("matched_rubric") if isinstance(parsed.get("matched_rubric"), list) else []
            matched_out = (
                []
                if contains_answer is False
                else [str(x).strip() for x in matched if str(x).strip()][:8]
            )

            result = {
                "correct": correct,
                "score": score,
                "feedback": feedback,
                "matched_rubric": matched_out,
                "contains_answer": bool(contains_answer) if contains_answer is not None else score > 0,
            }
            if not return_meta:
                return result
            return {
                "data": result,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Smart Learning Drawing Grade Error: {e}")
            raise Exception(f"Fehler bei Zeichnungs-Auswertung: {str(e)}")

    @staticmethod
    def grade_smart_learning_text(
        *,
        prompt: str,
        answer: str = "",
        given: str = "",
        accepted_answers: Optional[List[str]] = None,
        keywords: Optional[List[str]] = None,
        explanation: str = "",
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Grade a free-text Smart Learning answer (semantic paraphrase tolerance)."""
        try:
            q = (prompt or "").strip() or "Beantworte die Frage."
            model_answer = (answer or "").strip()
            student = (given or "").strip()
            if not student:
                raise Exception("Keine Antwort übermittelt.")
            if len(student) > 4000:
                raise Exception("Antwort zu lang (max. 4000 Zeichen).")

            alts = [str(a).strip() for a in (accepted_answers or []) if str(a).strip()][:12]
            kws = [str(k).strip() for k in (keywords or []) if str(k).strip()][:12]
            alts_block = "\n".join(f"- {a}" for a in alts) if alts else "- (keine)"
            kws_block = "\n".join(f"- {k}" for k in kws) if kws else "- (keine)"
            expl = (explanation or "").strip()

            grade_prompt = f"""Du bewertest eine kurze Freitext-Antwort eines Lernenden (Informatik/Studium).

AUFGABE:
{q}

MUSTERANTWORT:
{model_answer or "(siehe Keywords)"}

AKZEPTIERTE ALTERNATIVEN:
{alts_block}

KEYWORDS (falls relevant, müssen sinngemäß vorkommen):
{kws_block}

SCHÜLERANTWORT:
{student}

{("Hinweis/Erklärung: " + expl) if expl else ""}

Antworte NUR mit gültigem JSON (kein Markdown):
{{
  "score": 0,
  "correct": false,
  "feedback": "kurze Begründung auf Deutsch (1–2 Sätze)"
}}

Bewertung:
- score 2 = inhaltlich ausreichend richtig (Paraphrase, Synonyme, leichte Tippfehler ok)
- score 1 = teilweise (Kern angerissen, Wichtiges fehlt/falsch)
- score 0 = falsch / am Thema vorbei
- correct = true nur wenn score == 2
- Sei großzügig bei Formulierungen, streng bei fachlich falschem Inhalt.
"""

            model = genai.GenerativeModel(
                model_for_task("quiz", model_preference),
                generation_config={
                    "temperature": 0.1,
                    "max_output_tokens": 256,
                    "response_mime_type": "application/json",
                },
            )
            response = model.generate_content(grade_prompt, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Bewertungsantwort vom Modell.")
            try:
                parsed = AIService._loads_model_json(
                    response.text, label="Freitext-Bewertung", prefer_object=True
                )
            except ValueError as parse_err:
                raise Exception(str(parse_err)) from parse_err
            if not isinstance(parsed, dict):
                raise Exception("Bewertung war kein JSON-Objekt.")

            try:
                score = int(parsed.get("score"))
            except Exception:
                score = 0
            score = max(0, min(2, score))
            correct = bool(parsed.get("correct")) if "correct" in parsed else score >= 2
            if score >= 2:
                correct = True
            elif score <= 0:
                correct = False
            feedback = str(parsed.get("feedback") or "").strip() or (
                "Passt." if correct else "Noch nicht ausreichend."
            )
            result = {"correct": correct, "score": score, "feedback": feedback}
            if not return_meta:
                return result
            return {
                "data": result,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Smart Learning Text Grade Error: {e}")
            raise Exception(f"Fehler bei Freitext-Auswertung: {str(e)}")

    @staticmethod
    def _validate_refined_quiz(obj: Any) -> None:
        if not isinstance(obj, list) or len(obj) == 0:
            raise ValueError("Quiz muss ein nicht-leeres JSON-Array sein.")
        for i, row in enumerate(obj):
            if not isinstance(row, dict):
                raise ValueError(f"Quiz-Eintrag {i} ist kein Objekt.")
            for k in ("question", "options", "answer", "explanation"):
                if k not in row:
                    raise ValueError(f"Quiz-Eintrag {i} fehlt Feld '{k}'.")
            if not isinstance(row.get("options"), list):
                raise ValueError(f"Quiz-Eintrag {i}: options muss eine Liste sein.")

    @staticmethod
    def _validate_refined_flashcards(obj: Any) -> None:
        if not isinstance(obj, list) or len(obj) == 0:
            raise ValueError("Karteikarten müssen ein nicht-leeres JSON-Array sein.")
        for i, row in enumerate(obj):
            if not isinstance(row, dict):
                raise ValueError(f"Karteikarte {i} ist kein Objekt.")
            if "front" not in row or "back" not in row:
                raise ValueError(f"Karteikarte {i} braucht front und back.")

    @staticmethod
    def _validate_refined_plan(obj: Any) -> None:
        if not isinstance(obj, list) or len(obj) == 0:
            raise ValueError("Lernplan muss ein nicht-leeres JSON-Array sein.")
        for i, day in enumerate(obj):
            if not isinstance(day, dict):
                raise ValueError(f"Lernplan-Tag {i} ist kein Objekt.")
            for k in ("day", "topic", "goal", "summary", "tasks", "focus", "tip"):
                if k not in day:
                    raise ValueError(f"Lernplan-Tag {i} fehlt Feld '{k}'.")
            if not isinstance(day.get("tasks"), list):
                raise ValueError(f"Lernplan-Tag {i}: tasks muss eine Liste sein.")

    @staticmethod
    def refine_json_artifact(
        artifact_type: str,
        base_content: Any,
        user_prompt: str,
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Refine quiz / flashcards / plan JSON using the same shapes as generate_*."""
        try:
            if isinstance(base_content, str):
                try:
                    data = json.loads(base_content)
                except json.JSONDecodeError as e:
                    raise Exception(f"Ungültiger JSON-Inhalt: {e}") from e
            else:
                data = base_content

            at = (artifact_type or "").lower()
            if at == "quiz":
                schema = """
Ausgabe: JSON-Array von Objekten (gleiche Struktur wie beim Erzeugen):
[
  {
    "question": "...",
    "options": ["A","B","C","D"],
    "answer": "exakte Option",
    "explanation": "..."
  }
]
"""
                AIService._validate_refined_quiz(data)
            elif at == "flashcards":
                schema = """
Ausgabe: JSON-Array von Objekten:
[
  { "front": "...", "back": "..." }
]
"""
                AIService._validate_refined_flashcards(data)
            elif at == "plan":
                schema = """
Ausgabe: JSON-Array von Tag-Objekten (gleiche Struktur wie generate_study_plan):
[
  {
    "day": 1,
    "topic": "...",
    "goal": "...",
    "summary": "...",
    "tasks": [ { "description": "...", "completed": false } ],
    "focus": "...",
    "tip": "..."
  }
]
"""
                AIService._validate_refined_plan(data)
            else:
                raise Exception(f"Unbekannter Artefakt-Typ für JSON-Anpassung: {artifact_type}")

            existing = json.dumps(data, ensure_ascii=False)
            model = genai.GenerativeModel(
                model_for_task("artifact_refine", model_preference, content=existing),
                generation_config={"response_mime_type": "application/json"},
            )
            prompt = f"""Du passt ein bestehendes Lern-Artefakt (Typ: {at}) an.

Nutzerwunsch (konkret umsetzen):
{user_prompt.strip()}

Regeln:
- Antworte NUR mit gültigem JSON (kein Markdown, kein Kommentar).
- Behalte die gleiche JSON-Struktur wie unten; Inhalte dürfen sich stark ändern.
- Sprache: Deutsch.
- Mathematik: LaTeX wie gewohnt ($inline$, $$block$$).

Bestehendes JSON:
{existing}

{schema}
"""
            response = model.generate_content(prompt, safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            parsed = json.loads(response.text)
            if at == "quiz":
                AIService._validate_refined_quiz(parsed)
            elif at == "flashcards":
                AIService._validate_refined_flashcards(parsed)
            elif at == "plan":
                AIService._validate_refined_plan(parsed)

            if not return_meta:
                return parsed
            return {
                "data": parsed,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Refine JSON artifact error ({artifact_type}): {e}")
            raise Exception(f"JSON-Anpassung fehlgeschlagen: {str(e)}")

    @staticmethod
    def generate_task_help(content: List[Any], task_description: str, model_preference: str = None, return_meta: bool = False) -> Any:
        """Generates a concise, context-aware explanation/help text for a specific study plan task."""
        try:
            model = genai.GenerativeModel(model_for_task("task_help", model_preference, content=content))
            
            prompt = f"""
Du bist ein hilfreicher Lern-Kompagnon. 
Der Student hat folgende Aufgabe in seinem Lernplan:
"{task_description}"

Erkläre KURZ, KONKRET und HILFREICH, was bei dieser Aufgabe zu tun ist und welche Inhalte aus dem beiliegenden Material relevant sind. 
Die Erklärung soll maximal 3-5 Sätze lang sein und direkt dabei helfen, die Aufgabe zu starten oder zu verstehen. Antworte in Markdown.

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke. 
- Für Inline-Formeln verwende ein einzelnes Dollarzeichen: $E = mc^2$
- Für Block-Formeln verwende doppelte Dollarzeichen: $$E = mc^2$$

{MATH_ACCURACY_INSTRUCTIONS}

Analysiere dazu folgendes Material aus dem Ordner des Studenten:
"""
            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            print(f"Generating task help for: {task_description[:50]}...")
            response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
            
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
                
            if not return_meta:
                return response.text
            return {
                "text": response.text,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Task Help Error: {e}")
            raise Exception(f"Fehler bei der Aufgaben-Hilfe: {str(e)}")

    @staticmethod
    def _affordable_output_tokens(error: BaseException, current: int) -> Optional[int]:
        """OpenRouter 402: request fewer max_tokens when the account cannot reserve `current`."""
        match = re.search(r"can only afford\s+(\d+)", str(error), re.IGNORECASE)
        if not match:
            return None
        # Leave a little headroom; still try when the balance is very low.
        affordable = int(match.group(1)) - 100
        if affordable >= current or affordable < 256:
            return None
        return affordable

    @staticmethod
    def _podcast_token_cap(error: BaseException, current: int) -> Optional[int]:
        return AIService._affordable_output_tokens(error, current)

    @staticmethod
    def _cap_podcast_material(content: Any, max_chars: int = 60_000) -> Any:
        parts = content if isinstance(content, list) else [content]
        kept = []
        used = 0
        for part in parts:
            if not isinstance(part, str):
                kept.append(part)
                continue
            room = max_chars - used
            if room <= 0:
                break
            chunk = part if len(part) <= room else part[:room] + "\n\n[… Material für den Podcast gekürzt …]"
            kept.append(chunk)
            used += len(chunk)
        return kept

    @staticmethod
    def generate_podcast_script(content: List[Any], model_preference: str = None, return_meta: bool = False, focus: str = "") -> Any:
        """German dialogue for two podcast speakers."""
        primary = model_for_task("podcast", model_preference, content=content)
        candidates = [primary]
        if "gemini-3.7-flash" not in candidates:
            candidates.append("gemini-3.7-flash")
        material = AIService._cap_podcast_material(content)
        material_parts = material if isinstance(material, list) else [material]
        material_chars = sum(len(part) for part in material_parts if isinstance(part, str))
        last_exc: Optional[BaseException] = None
        for model_name in candidates:
            token_cap = 12000
            for _attempt in range(2):
                try:
                    model = genai.GenerativeModel(
                        model_name,
                        generation_config={
                            "temperature": 0.85,
                            "max_output_tokens": token_cap,
                            "reasoning_effort": "low",
                        },
                    )
                    prompt = (_focus_block(focus) + "\n" if (focus or "").strip() else "") + """
Du schreibst einen echten Lern-Podcast auf Deutsch — wie zwei Menschen, die sich den Stoff wirklich erklären, nicht wie eine KI-Zusammenfassung.
Wenn ein Nutzer-Fokus gesetzt ist, dreht sich der Dialog vor allem um diese Kapitel/Themen.

Ziel-Länge (gesprochen):
- Wenig Stoff: etwa 10–14 Minuten (mindestens 40 Beiträge).
- Normales Kapitel: etwa 16–22 Minuten (48–72 Beiträge).
- Viel Stoff: bis etwa 28 Minuten (höchstens 88 Beiträge).
- Jedes wichtige Thema aus dem Material kommt vor, in sinnvoller Reihenfolge. Nichts Wesentliches nur antippen.

Gesprächsdynamik:
- Pro Thema mehrere echte Wechsel: Einstieg/Neugier → Erklärung → Nachfrage → Beispiel aus dem Alltag → häufiger Irrtum → „nochmal ganz einfach“ → kurzer Check („sitzt das?“).
- Ein Beitrag: 2–5 gesprochene Sätze. Manchmal ein kurzer Impuls (1 Satz), dann wieder länger — wie im echten Gespräch.
- Alex ist neugierig, unterbricht höflich, zweifelt laut, freut sich wenn’s klickt.
- Sam erklärt warm, mit Bildern/Vergleichen, räumt Missverständnisse aus, feiert kleine Aha-Momente mit.

Sprache — muss wie echte Menschen klingen:
- Gesprochenes Deutsch: „also“, „warte mal“, „ähm“, „genau“, „ach so“, „das ist der Punkt“, „okay, check“.
- Keine Lehrbuchsätze, keine Aufzählungsprosa, keine Meta-Ansagen („In diesem Podcast…“).
- Emotion und Regie NUR in eckigen Klammern am Zeilenanfang oder mitten im Satz, z. B. [lacht], [überrascht], [nachdenklich], [begeistert], [beruhigend], [seufzt].
  Diese Klammern werden später zur Stimme, nicht vorgelesen.
- Höchstens eine Pause-Marke <short pause> in einem längeren Beitrag.

Form:
- Jede Zeile beginnt genau mit „ALEX:“ oder „SAM:“.
- Alex beginnt, danach wechseln sie sich ab (kein langer Monolog).
- Kein Markdown, keine Überschriften, keine Nummerierung.

Antworte NUR mit dem Dialog.
"""
                    chat = model.start_chat(history=[])
                    response = chat.send_message([prompt, *material_parts], safety_settings=SAFETY_SETTINGS)
                    text = (response.text or "").strip()
                    if not text:
                        raise Exception("Leere Antwort vom Modell erhalten.")
                    usage = AIService._extract_usage(response)
                    from podcast_dialogue import parse_podcast_dialogue

                    turns = parse_podcast_dialogue(text)
                    min_turns = 40 if material_chars > 2500 else 32
                    if len(turns) < min_turns and token_cap >= 2500:
                        last_speaker = turns[-1][0] if turns else "SAM"
                        next_speaker = "SAM" if last_speaker == "ALEX" else "ALEX"
                        try:
                            follow = chat.send_message(
                                "Das Gespräch ist zu kurz und wirkt noch wie ein Überblick, nicht wie ein echtes Gespräch am Tisch. "
                                "Schreib NUR weitere Zeilen. Mindestens 24, höchstens 40. "
                                "Nichts vom bisherigen Dialog wiederholen. Fehlende Themen und Nachfragen nachziehen. "
                                f'Die nächste Zeile beginnt mit "{next_speaker}:". Danach wechseln ALEX und SAM. '
                                "Dieselbe gesprochene Sprache, Emotionen in [Klammern], 2–5 Sätze pro Beitrag. "
                                "Antworte NUR mit den neuen Zeilen."
                            )
                            extra = (follow.text or "").strip()
                            if extra:
                                text = text.rstrip() + "\n" + extra
                                usage = AIService._merge_usage_dict(usage, AIService._extract_usage(follow))
                        except Exception as follow_exc:
                            print(f"Podcast script continuation skipped: {follow_exc}")
                    if not return_meta:
                        return text
                    return {
                        "text": text,
                        "usage": usage,
                        "used_model": str(getattr(model, "model_name", "") or ""),
                    }
                except Exception as e:
                    smaller = AIService._podcast_token_cap(e, token_cap)
                    if smaller:
                        print(f"Podcast script {model_name} retry with max_output_tokens={smaller}")
                        token_cap = smaller
                        continue
                    last_exc = e
                    print(f"Podcast script {model_name} failed: {e}")
                    break
        raise Exception(f"Podcast-Skript fehlgeschlagen: {last_exc}")

    @staticmethod
    def edit_selected_text(
        selected_text: str,
        instruction: str,
        surrounding_context: str = "",
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Edits only the selected text span and returns replacement text."""
        try:
            model = genai.GenerativeModel(
                model_for_task("selection_edit", model_preference, content=selected_text),
                generation_config={"temperature": 0.25, "max_output_tokens": 2048},
            )
            prompt = f"""
Du bearbeitest NUR einen markierten Textausschnitt aus einem Lerndokument.

AUFGABE:
- Wende die Nutzeranweisung auf den markierten Ausschnitt an.
- Liefere AUSSCHLIESSLICH den neuen Ersatztext für genau diesen Ausschnitt.
- Keine Einleitung, keine Erklärungen, kein Markdown-Codeblock.
- Keine inhaltlichen Änderungen außerhalb der Anweisung.

Nutzeranweisung:
{instruction}

Kontext (nur zur Orientierung):
{surrounding_context[:2000]}

Markierter Ausschnitt (nur diesen ersetzen):
{selected_text}
"""
            response = model.generate_content([prompt], safety_settings=SAFETY_SETTINGS)
            if not response.text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            text = response.text.strip()
            if not return_meta:
                return text
            return {
                "text": text,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Selection edit error: {e}")
            raise Exception(f"Selektions-Bearbeitung fehlgeschlagen: {str(e)}")

    @staticmethod
    def _merge_usage_dict(a: Dict[str, int], b: Dict[str, int]) -> Dict[str, int]:
        return {
            "prompt_tokens": int(a.get("prompt_tokens", 0)) + int(b.get("prompt_tokens", 0)),
            "output_tokens": int(a.get("output_tokens", 0)) + int(b.get("output_tokens", 0)),
            "total_tokens": int(a.get("total_tokens", 0)) + int(b.get("total_tokens", 0)),
        }

    @staticmethod
    def _strip_json_fences(raw: str) -> str:
        text = (raw or "").strip()
        if text.startswith("```"):
            lines = text.splitlines()
            if lines and lines[0].startswith("```"):
                lines = lines[1:]
            if lines and lines[-1].strip().startswith("```"):
                lines = lines[:-1]
            text = "\n".join(lines).strip()
        return text

    @staticmethod
    def _fix_json_invalid_escapes(text: str) -> str:
        """Turn LaTeX-style \\alpha / \\( into valid JSON string escapes (\\\\alpha)."""
        out: List[str] = []
        i = 0
        n = len(text)
        while i < n:
            ch = text[i]
            if ch == "\\" and i + 1 < n:
                nxt = text[i + 1]
                if nxt in "\"\\/bfnrt":
                    out.append(ch)
                    out.append(nxt)
                    i += 2
                    continue
                if nxt == "u" and i + 5 < n and all(
                    c in "0123456789abcdefABCDEF" for c in text[i + 2 : i + 6]
                ):
                    out.append(text[i : i + 6])
                    i += 6
                    continue
                # Invalid JSON escape (common with TeX): keep as literal backslash
                out.append("\\\\")
                out.append(nxt)
                i += 2
                continue
            out.append(ch)
            i += 1
        return "".join(out)

    @staticmethod
    def _loads_model_json(raw: str, *, label: str = "Modellantwort", prefer_object: bool = False) -> Any:
        """json.loads with fence strip, LaTeX escape fix, and json_repair fallback."""
        text = AIService._strip_json_fences(raw)
        if not text:
            raise ValueError(f"Leere {label}.")
        candidates: List[str] = [text]
        start_obj = text.find("{")
        end_obj = text.rfind("}")
        obj_slice = ""
        if start_obj >= 0 and end_obj > start_obj:
            obj_slice = text[start_obj : end_obj + 1]
            if obj_slice != text:
                candidates.append(obj_slice)
        start_arr = text.find("[")
        end_arr = text.rfind("]")
        arr_slice = ""
        if start_arr >= 0 and end_arr > start_arr:
            arr_slice = text[start_arr : end_arr + 1]
            if arr_slice not in candidates:
                candidates.append(arr_slice)
        # Prefer object JSON when both shapes exist (Deep Session / journey payloads).
        if prefer_object and obj_slice:
            ordered = [obj_slice]
            for c in candidates:
                if c not in ordered:
                    ordered.append(c)
            candidates = ordered

        last_err: Optional[Exception] = None
        parsed_any: Any = None
        for cand in candidates:
            for attempt in (cand, AIService._fix_json_invalid_escapes(cand)):
                try:
                    parsed = json.loads(attempt)
                except json.JSONDecodeError as e:
                    last_err = e
                    continue
                if prefer_object and not isinstance(parsed, dict):
                    parsed_any = parsed if parsed_any is None else parsed_any
                    continue
                return parsed
            try:
                from json_repair import repair_json

                fixed = repair_json(AIService._fix_json_invalid_escapes(cand))
                parsed = json.loads(fixed)
                if prefer_object and not isinstance(parsed, dict):
                    parsed_any = parsed if parsed_any is None else parsed_any
                    continue
                return parsed
            except Exception as e:
                last_err = e
        if prefer_object and parsed_any is not None:
            return parsed_any
        raise ValueError(
            f"{label} war kein gültiges JSON (oft LaTeX-Backslash oder Anführungszeichen). "
            f"Bitte erneut generieren. Technischer Hinweis: {last_err}"
        ) from last_err

    @staticmethod
    def _coerce_deep_session_payload(raw: Any, *, minutes: int = 60) -> Dict[str, Any]:
        """Accept object, wrapper keys, single-item arrays, or bare step lists."""
        if isinstance(raw, dict):
            for key in ("deep_session", "session", "data", "result", "journey"):
                inner = raw.get(key)
                if isinstance(inner, dict) and (
                    isinstance(inner.get("steps"), list) or inner.get("title") or inner.get("id")
                ):
                    return inner
            if isinstance(raw.get("steps"), list) or raw.get("title") or raw.get("id"):
                return raw
            # Rare: {"0": step, "1": step} — ignore
        if isinstance(raw, list):
            if len(raw) == 1 and isinstance(raw[0], dict):
                return AIService._coerce_deep_session_payload(raw[0], minutes=minutes)
            stepish = [x for x in raw if isinstance(x, dict) and x.get("type")]
            if len(stepish) >= 3:
                total = 0
                for x in stepish:
                    try:
                        total += int(x.get("estimated_minutes") or 5)
                    except Exception:
                        total += 5
                return {
                    "id": "ds1",
                    "title": f"Tiefes Lernen ({minutes} Min)",
                    "target_minutes": minutes if total <= 0 else total,
                    "steps": stepish,
                }
        raise ValueError(
            "Deep Session hat kein gültiges Format (Objekt mit steps erwartet). Bitte erneut starten."
        )

    @staticmethod
    def _parse_json_storyboard(raw: str) -> dict:
        """Parse model JSON; repair common syntax issues (quotes, truncation artifacts)."""
        data = AIService._loads_model_json(raw, label="Storyboard-Antwort")
        if not isinstance(data, dict) or not isinstance(data.get("scenes"), list):
            raise ValueError("Ungültiges Storyboard-Format (title/scenes).")
        return data

    @staticmethod
    def _parse_document_patch_json(raw: str) -> dict:
        """Parse patch JSON from the model; repair quotes/LaTeX issues that break json.loads."""
        data = AIService._loads_model_json(raw, label="Patch-Antwort")
        if not isinstance(data, dict):
            raise ValueError("Patch-Antwort ist kein JSON-Objekt.")
        return data

    @staticmethod
    def _generate_learning_video_storyboard_raw(
        model: Any,
        input_parts: List[Any],
        max_followups: int = 4,
    ) -> Tuple[str, Dict[str, int], Any]:
        """Chat-based generation; join chunks with '' so JSON stays one document when MAX_TOKENS hits."""
        chat = model.start_chat(history=[])
        response = _learning_video_storyboard_send_message(chat, input_parts)
        if not response.candidates:
            raise Exception("Leere Kandidaten-Antwort vom Modell.")
        chunks: List[str] = []
        if response.text:
            chunks.append(response.text)
        usage_sum = AIService._extract_usage(response)
        last_response = response
        fr = response.candidates[0].finish_reason
        follow = 0
        cont = (
            "Das JSON wurde am Ende abgeschnitten. Vervollständige NUR den fehlenden Rest des JSON-Objekts, "
            "exakt an der Abbruchstelle. Keine Wiederholung des bereits Ausgegebenen, kein Markdown, "
            "keine Erklärung — nur gültiges JSON-Fragment, das sich nahtlos an den bisherigen Text anschließt."
        )
        while fr == genai.protos.Candidate.FinishReason.MAX_TOKENS and follow < max_followups:
            follow += 1
            print(f"Learning video storyboard: finish_reason=MAX_TOKENS, continuation {follow}/{max_followups}")
            response = _learning_video_storyboard_send_message(chat, cont)
            last_response = response
            if not response.candidates:
                break
            if response.text:
                chunks.append(response.text)
            usage_sum = AIService._merge_usage_dict(usage_sum, AIService._extract_usage(response))
            fr = response.candidates[0].finish_reason
        raw = "".join(chunks).strip()
        if not raw:
            raise Exception("Kein Storyboard-Text in der Modellantwort.")
        return raw, usage_sum, last_response

    @staticmethod
    def generate_learning_video_storyboard(
        content: List[Any],
        model_preference: str = None,
        return_meta: bool = False,
        storyboard_options: Optional[dict] = None,
    ) -> Any:
        """JSON storyboard with scenes for slideshow + narration."""
        try:
            opts = storyboard_options or {}
            lv_max = 22
            target = int(opts.get("target_scenes") or 6)
            target = max(4, min(lv_max, target))
            lo = max(4, target - 1)
            hi = min(lv_max, target + 1)
            depth = (opts.get("narration_depth") or "standard").strip().lower()
            if depth not in ("compact", "standard", "detailed", "deep"):
                depth = "standard"
            want_images = bool(opts.get("include_image_queries"))
            material_note = (opts.get("material_summary") or "").strip()

            if depth == "compact":
                narr_hint = (
                    "narration: 2-3 prägnante Sätze auf Deutsch — eine klare Kernaussage; "
                    "keine Füllfloskeln, keine Wiederholung der Folien-Stichworte"
                )
                body_max = "max 160 Zeichen"
            elif depth == "deep":
                narr_hint = (
                    "narration: 8-14 Sätze auf Deutsch: Definition, Zusammenhang, typische Fehler oder Beispiel; "
                    "Schluss mit Merkpunkt oder kurzer Zusammenfassung; nichts wortgleich von der Folie abschreiben"
                )
                body_max = "max 560 Zeichen"
            elif depth == "detailed":
                narr_hint = (
                    "narration: 5-10 Sätze auf Deutsch; ein konkretes Beispiel oder Kontrast wo sinnvoll; "
                    "Folie bleibt Stichwortkarte"
                )
                body_max = "max 360 Zeichen"
            else:
                narr_hint = (
                    "narration: 4-6 Sätze auf Deutsch; eine Hauptidee pro Szene klar aussprechen; "
                    "Folie nur als Anker, keine Absätze vorlesen"
                )
                body_max = "max 260 Zeichen"

            scene_fields = '''      "title": "Kurzer Szenentitel (max. 8 Worte)",
      "body": "NUR knappe Folien-Stütze auf Deutsch (%s): Stichpunkte mit − oder •, keine langen Absätze",
      "narration": "%s"''' % (body_max, narr_hint.replace('"', "'"))
            if want_images:
                scene_fields += ',\n      "image_query": "Required: 2-5 English keywords for Pexels stock photo — concrete object, place, or metaphor (no faces); e.g. solar system diagram, library books stack, mountain landscape"'

            schema_hint = """
Erzeuge EIN JSON-Objekt (kein Markdown) mit diesem Schema:
{
  "title": "Kurztitel des Videos",
  "opening_narration": "2-4 Sätze auf Deutsch: Thema nennen + in einem Satz das konkrete Lernziel (was der Zuschauer danach versteht/kann) + kurzer Aufbau der nächsten Szenen — ohne Floskeln wie ‚In diesem Video geht es um…‘ zu wiederholen.",
  "scenes": [
    {
%s
    }
  ]
}
Erzeuge zwischen %d und %d Szenen (Ziel: etwa %d). Logische Reihenfolge: vom Einfachen zum Komplexen oder chronologisch sinnvoll; keine inhaltliche Szene doppelt.
INHALTLICHE QUALITÄT:
- Pro Szene genau EIN Schwerpunkt (ein Konzept, eine Regel, ein Schritt) — Titel und Erzählung greifen dasselbe auf, ohne Neben-Themen zu vermischen.
- narration: lebendig erklären, nicht ablesen; wo passend: kurzes Beispiel, Gegenüberstellung (richtig/falsch) oder typischen Fehler nennen.
- Vermeide zwischen Szenen wortgleiche Wiederholungen und leere Phrasen (z. B. ‚Wichtig ist auch…‘ ohne neuen Gehalt).
WICHTIG — Lesbarkeit der FOLIEN (body):
- body ist NUR Stütze: höchstens 3-4 kurze Zeilen/Stichpunkte, KEINE langen Absätze.
- Definitionen, lange Beispiele und Ausführliches stehen in narration; body = Merk-Stichworte.
- title und body in wenigen Sekunden erfassbar.
Die gesprochene Gesamtfassung (opening_narration plus alle narration-Felder) soll wie ein roter Faden wirken.
""" % (
                scene_fields,
                lo,
                hi,
                target,
            )
            focus_note = _focus_block(str(opts.get("focus") or ""))
            if focus_note:
                schema_hint += "\n" + focus_note + "Gewichte diese Kapitel/Themen in den Szenen, kürze den Rest.\n"
            if material_note:
                schema_hint += "\nHinweis zum Umfang des Materials:\n" + material_note + "\n"
            if want_images:
                schema_hint += (
                    "\nSTOCK-FOTOS: Jede Inhalts-Szene MUSS ein ausgefülltes image_query haben (englische Suchbegriffe). "
                    "Wähle sachlich passende Motive (Objekte, Orte, Natur, abstrakte Symbole), keine Porträts.\n"
                )
            vis = (opts.get("visual_style") or "").strip().lower()
            if vis == "whiteboard":
                schema_hint += (
                    "\nVisueller Stil Whiteboard: body als sehr kurze Liste — ein Gedanke pro Zeile (Strich/Nummer), "
                    "Zeilen unter 70 Zeichen; wie am Brett. Mit Stock-Fotos (falls aktiv) erscheint ein dezentes "
                    "Hintergrundmotiv — Text bleibt kurz und lesbar.\n"
                )
            schema_hint += (
                "\nWichtig für gültiges JSON: In allen Textfeldern (title, opening_narration, body, narration) "
                "darf im Fließtext kein rohes doppeltes Anführungszeichen (ASCII 34) vorkommen — nutze typografische "
                "‚…‘ oder Umformulierung ohne Zitate, damit die JSON-Strings syntaktisch gültig bleiben.\n"
            )

            model_candidates = _learning_video_storyboard_model_candidates(
                model_preference, estimate_content_size(content)
            )

            input_parts = [schema_hint + "\n\nAnalysiere das Material und fülle das JSON sinnvoll."]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            last_err: Optional[BaseException] = None
            for model_name in model_candidates:
                try:
                    model = genai.GenerativeModel(
                        model_name,
                        generation_config={
                            "response_mime_type": "application/json",
                            "temperature": 0.4,
                            "max_output_tokens": 8192,
                        },
                    )
                    raw, usage_sum, _last_resp = AIService._generate_learning_video_storyboard_raw(
                        model, input_parts, max_followups=4
                    )
                    try:
                        data = AIService._parse_json_storyboard(raw)
                    except ValueError as ve:
                        raise Exception(str(ve)) from ve
                    if not return_meta:
                        return data
                    return {
                        "data": data,
                        "usage": usage_sum,
                        "used_model": model_name,
                    }
                except Exception as e:
                    last_err = e
                    if model_name != model_candidates[-1] and _is_storyboard_model_fallback_error(e):
                        print(f"Lernvideo storyboard: model {model_name} failed ({e}), trying fallback...")
                        continue
                    print(f"Learning video storyboard error: {e}")
                    raise
            if last_err:
                raise last_err
            raise RuntimeError("Lernvideo-Storyboard: keine Modellkandidaten")
        except Exception as e:
            print(f"Learning video storyboard error: {e}")
            raise Exception(f"Lernvideo-Storyboard fehlgeschlagen: {_learning_video_storyboard_error_hint(e)}") from e

    @staticmethod
    def transcribe_audio(audio_file_path: str, model_preference: str = None, return_meta: bool = False) -> Any:
        """Transcribes an audio file using Gemini's multimodal capabilities."""
        try:
            model = genai.GenerativeModel(model_for_task("audio", model_preference, content=audio_file_path), generation_config={"response_mime_type": "application/json"})
            
            # Upload the file to Gemini API temporarily
            print(f"Uploading audio to Gemini: {audio_file_path}")
            import time
            
            # Manually set mime_type because .webm defaults to video/webm
            # which fails Gemini's video frame processing for audio-only files!
            mime_type = None
            if audio_file_path.endswith('.webm'):
                mime_type = "audio/webm"
            elif audio_file_path.endswith('.mp3'):
                mime_type = "audio/mp3"
            elif audio_file_path.endswith('.wav'):
                mime_type = "audio/wav"
            elif audio_file_path.endswith('.m4a'):
                mime_type = "audio/mp4"

            uploaded_file = genai.upload_file(path=audio_file_path, mime_type=mime_type)
            
            while uploaded_file.state.name == "PROCESSING":
                print("Waiting for audio processing...")
                time.sleep(2)
                uploaded_file = genai.get_file(uploaded_file.name)
                
            if uploaded_file.state.name == "FAILED":
                raise Exception("Audio file processing failed on Gemini's servers.")
            prompt = """
Du bist ein professioneller Mitschriften-Assistent. Du hast Zugriff auf eine Audioaufnahme einer Vorlesung / eines Unterrichts.

Deine Aufgabe: Erstelle eine VOLLSTÄNDIGE, AUSFÜHRLICHE und DETAILLIERTE Mitschrift — so als ob ein sehr fleißiger Schüler mitgeschrieben hätte. Die Mitschrift soll LANG sein und den gesamten Inhalt des Audios abdecken.

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke. 
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^2$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^2$$

""" + MATH_ACCURACY_INSTRUCTIONS + """
WICHTIGE ANWEISUNG ZUR LÄNGE:
- Bei einem kurzen Audio (< 5 Min): Mindestens 300 Wörter Mitschrift.
- Bei einem mittleren Audio (5-20 Min): Mindestens 800 Wörter Mitschrift.
- Bei einem langen Audio (20+ Min): Mindestens 1500-3000 Wörter Mitschrift. Gehe durch das Audio CHRONOLOGISCH und lasse NICHTS aus!
- Wenn der Lehrer Beispiele nennt → schreibe sie auf.
- Wenn Formeln erklärt werden → schreibe sie auf.
- Wenn Definitionen gegeben werden → schreibe sie wörtlich auf.
- Lasse KEINE Inhalte weg — auch scheinbar unwichtige Erklärungen oder Wiederholungen.

Die Mitschrift MUSS folgende Struktur haben:

# [Passender Titel für das Thema der Stunde]

## 📝 Zusammenfassung (kurz)
[2-3 Sätze: Gesamteindruck der Stunde]

## 📖 Vollständige Mitschrift

### [Thema 1 / Abschnitt 1]
[Ausführliche, detaillierte Notizen zum ersten Thema]

### [Thema 2 / Abschnitt 2]
[Ausführliche, detaillierte Notizen zum zweiten Thema]

... [So viele Abschnitte wie nötig, um den gesamten Stoff abzubilden]

## 🎯 Wichtigste Konzepte & Definitionen
[Tabellarische oder aufgelistete, wichtige Definitionen, Formeln, Regeln aus dem Audio]

## 💡 Fazit / Lernziele
[Was ist das wichtigste Lernziel dieser Stunde?]

WICHTIG:
- Schreibe auf Deutsch.
- Lasse Füllwörter (ähm, öhm) weg.
- Gehe das Audio CHRONOLOGISCH durch — nichts auslassen!
- Die Mitschrift MUSS dem Umfang des Audios entsprechen. Ein 55-minütiges Audio → sehr lange, mehrseitige Mitschrift!

Gebe als Antwort AUSSCHLIESSLICH ein valides JSON-Objekt im folgenden Format zurück (KEIN Markdown-Code-Block drumherum):
{
  "title": "Der Titel der Stunde",
  "content": "Die vollständige Mitschrift als Markdown-Text"
}
"""
            model = genai.GenerativeModel(model_for_task("audio", model_preference, content=audio_file_path), generation_config={"response_mime_type": "application/json"})
            response = model.generate_content([prompt, uploaded_file], safety_settings=SAFETY_SETTINGS)
            
            # Cleanup the file from Google's servers
            genai.delete_file(uploaded_file.name)
            
            if not response.text:
                raise Exception("Leeres Transkript vom Modell erhalten.")
                
            result = json.loads(response.text)
            if not return_meta:
                return result
            return {
                "data": result,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Audio Transcription Error: {e}")
            raise Exception(f"Fehler bei der Audio-Transkription: {str(e)}")

    @staticmethod
    def generate_elaboration(
        content: List[Any],
        detail_level: str = "Normal",
        custom_rules: str = "",
        model_preference: str = None,
        return_meta: bool = False,
        substantive_check: bool = True,
    ) -> Any:
        """Generates a detailed elaboration/essay based on the material and user instructions."""
        level_key = (detail_level or "Normal").strip()
        # UI uses „Ausführlich“; backend historically used „Detailliert“.
        if level_key == "Ausführlich":
            level_key = "Detailliert"
        # Always allow multi-step completion — short token budgets previously left docs mid-„Gesucht:“.
        max_followups = 6 if level_key == "Sehr detailliert" else 3
        initial_cap = 16384
        detail_hint = {
            "Kurz": "Kompakt, aber immer noch substanziell. Nicht künstlich in die Länge ziehen.",
            "Normal": "Vollständig und klar, ohne Wiederholungen. Nicht künstlich in die Länge ziehen.",
            "Detailliert": "Sehr detailliert mit vielen Erklärungen, Beispielen und Transfer.",
            "Sehr detailliert": "Maximal ausführlich, mehrseitig und didaktisch aufgebaut.",
        }.get(level_key, f"Vom Nutzer gewünscht: {detail_level}. Interpretiere dies als hohe Detailtiefe.")
        compact = level_key in {"Kurz", "Normal"}
        umfang = (
            """UMFANG:
- Arbeite das Material vollständig durch, auch Schlussaufgaben und Anhänge.
- Zieh den Text nicht künstlich in die Länge. Lieber klar und prüfbar als seitenlang wiederholt.
- Hauptteil in wenige Unterkapitel gliedern."""
            if compact
            else """UMFANG (verbindlich):
- Schreibe eine lange, substanzielle Ausarbeitung (mindestens Umfang mehrerer DIN-A4-Seiten, wenn das Material groß ist).
- Hauptteil soll den größten Anteil haben und in mehrere Unterkapitel gegliedert sein."""
        )

        prompt = f"""
Du bist ein akademischer Autor und Tutor. Erstelle eine Ausarbeitung auf Deutsch, die als Lern- und Arbeitsdokument taugt.

WICHTIG: Schreibe die gesamte Ausarbeitung ausschließlich auf DEUTSCH. Gib KEINE internen englischen Überlegungen, Entwürfe oder Meta-Kommentare (wie 'seamless continuation') aus! Arbeite JEDE einzelne Aufgabe des hochgeladenen Übungsblatts/Skripts von Anfang bis Ende vollständig durch: Für jede Aufgabe müssen (1) Gegeben & Gesucht, (2) Physikalisch/Mathematischer Ansatz & Formeln, (3) Vollständiger Schritt-für-Schritt-Rechenweg mit eingesetzten Zahlenwerten und Einheiten sowie (4) das doppelt unterstrichene Endergebnis enthalten sein. Kürze NIEMALS Aufgaben ab und höre niemals nach 'Gesucht:' auf!

Detailgrad-Vorgabe: {detail_level}
Interpretation: {detail_hint}

{"Spezifische Anweisungen des Nutzers:" if custom_rules else "Generelle Anweisung:"}
{custom_rules if custom_rules else "Fasse die wichtigsten Aspekte des Materials in einem gut strukturierten Text zusammen."}

{_focus_block(custom_rules)}

{TOC_HEADING_INSTRUCTIONS}

VOLLSTÄNDIGKEIT (kritisch):
- Arbeite das Material vollständig durch, nicht nur den Anfang.
- Typischer Fehler: letzte Aufgaben/Projektteile werden ausgelassen. Das ist hier NICHT erlaubt.
- Decke ausdrücklich auch Schlussabschnitte, hohe Aufgabennummern und Anhänge ab, sofern relevant.

{umfang}

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke.
- Für Inline-Formeln (im Textfluss) verwende ein einzelnes Dollarzeichen: $E = mc^{2}$
- Für Block-Formeln (eigene Zeile) verwende doppelte Dollarzeichen: $$E = mc^{2}$$
- Potenzen nie als x2 oder x^2 ohne Dollars — immer $x^{2}$.

{MATH_ACCURACY_INSTRUCTIONS}

Erforderliche Struktur (Markdown) — direkt nach dem Titel, OHNE Inhaltsverzeichnis:
## 1. Einleitung
- Kontext, Problemstellung, Ziel der Ausarbeitung.

## Systematische Durcharbeitung
- Pro Thema/Aufgabenblock eigener Unterabschnitt.
- Bei aufgabenlastigem Material: Aufgabenlogik, Lösungsstrategie, Begründungen, typische Fehler.
- Bei Theorie-Material: Definitionen, Zusammenhänge, Argumentationslinien, Beispiele.

## Vertiefung & Transfer
- Vertiefte Beispiele, alternative Lösungsansätze, Transfer auf ähnliche Aufgaben.

## Fazit
- Kernergebnisse, Zusammenhänge, Lern-/Prüfungshinweise.

Schreibe im Fließtext auf Deutsch, verwende Absätze zur besseren Lesbarkeit und formatiere Zwischenüberschriften mit Markdown.

Hier ist das Quellenmaterial:
"""

        input_parts = [prompt]
        if isinstance(content, list):
            input_parts.extend(content)
        else:
            input_parts.append(content)

        primary = model_for_task("elaboration", model_preference, content=content)
        candidates = [primary]
        for fallback in ("gemini-3.7-flash", "gemini-3.5-flash"):
            if fallback not in candidates:
                candidates.append(fallback)

        last_exc: Optional[BaseException] = None
        for model_name in candidates:
            token_cap = initial_cap
            for _attempt in range(2):
                try:
                    model = genai.GenerativeModel(
                        model_name,
                        generation_config={
                            "max_output_tokens": token_cap,
                            "temperature": 0.4,
                        },
                    )
                    followups = max_followups
                    if token_cap < 2500:
                        followups = min(followups, 2)
                    try:
                        full_result = AIService._generate_with_continuation(
                            model=model,
                            input_parts=input_parts,
                            continuation_prompt=AIService._ELABORATION_CONTINUATION_PROMPT,
                            max_followups=followups,
                            log_prefix="Elaboration",
                            return_meta=return_meta,
                        )
                    except Exception as mt_err:
                        print(f"Elaboration multiturn failed ({mt_err}), falling back to single-shot generate_content")
                        response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
                        fb = AIService._extract_response_text_safe(response)
                        if not fb:
                            raise Exception("Leere Antwort vom Modell erhalten.")
                        if not return_meta:
                            full_result = fb
                        else:
                            full_result = {
                                "text": fb,
                                "usage": AIService._extract_usage(response),
                                "used_model": str(getattr(model, "model_name", "") or ""),
                            }
                    full_text = full_result["text"] if return_meta else full_result
                    ft = _finalize_study_markdown(full_text or "")
                    if not ft:
                        raise Exception("Leere Antwort vom Modell erhalten.")
                    # Verhindert „Erfolg“ mit nur Anführungszeichen / minimalem Müll (schnell fertig, kein Inhalt)
                    if substantive_check and (len(ft) < 80 or len(ft.split()) < 25):
                        raise Exception(
                            "Die Ausarbeitung ist zu kurz oder wurde nicht geliefert (Safety/Blockierung oder leeres Modell). "
                            "Bitte Ordner-Material prüfen, ggf. erneut versuchen oder ein anderes Modell wählen."
                        )
                    if return_meta:
                        full_result["text"] = ft
                        full_result["used_model"] = str(getattr(model, "model_name", "") or model_name)
                    else:
                        full_result = ft
                    return full_result
                except Exception as e:
                    smaller = AIService._affordable_output_tokens(e, token_cap)
                    if smaller:
                        # Prefer keeping at least 8192 when the balance allows.
                        if smaller >= 8192 or smaller >= token_cap:
                            print(f"Elaboration {model_name} retry with max_output_tokens={smaller}")
                            token_cap = smaller
                            continue
                        # Still retry with whatever we can afford.
                        print(f"Elaboration {model_name} retry with max_output_tokens={smaller}")
                        token_cap = smaller
                        continue
                    last_exc = e
                    print(f"Elaboration {model_name} failed: {e}")
                    break
        print(f"Elaboration Error: {last_exc}")
        raise Exception(f"Fehler bei der Ausarbeitung: {last_exc}")

    @staticmethod
    def continue_elaboration(
        existing_content: str,
        folder_material: List[Any],
        model_preference: str = None,
        return_meta: bool = False,
    ) -> Any:
        """Append a seamless German continuation onto an existing incomplete elaboration."""
        existing = (existing_content or "").strip()
        if not existing:
            raise Exception("Kein bestehender Ausarbeitungstext zum Fortsetzen.")

        tail = existing[-6000:] if len(existing) > 6000 else existing
        prompt = f"""Du setzt eine unvollständige deutsche Ausarbeitung fort.

WICHTIG: Schreibe AUSSCHLIESSLICH auf DEUTSCH. Gib KEINE englischen Überlegungen, Entwürfe oder Meta-Kommentare aus (kein „seamless continuation“, kein „Replacing …“)!
Hänge NUR den fehlenden Rest an. Wiederhole keinen bereits vorhandenen Text.
Für jede noch fehlende Aufgabe: (1) Gegeben & Gesucht, (2) Ansatz & Formeln, (3) vollständiger Rechenweg mit Zahlen/Einheiten, (4) doppelt unterstrichenes Endergebnis.
Höre niemals nach „Gesucht:“ auf.

Bisheriges Dokumentende (Kontext — NICHT wiederholen):
---
{tail}
---

Quellenmaterial (nur zur Orientierung):
"""
        input_parts: List[Any] = [prompt]
        if isinstance(folder_material, list):
            input_parts.extend(folder_material)
        else:
            input_parts.append(folder_material)
        input_parts.append(
            "\n\nSetze jetzt direkt mit dem fehlenden deutschen Fachtext fort (ohne Einleitung, ohne Meta)."
        )

        primary = model_for_task("elaboration", model_preference, content=input_parts)
        candidates = [primary]
        for fallback in ("gemini-3.7-flash", "gemini-3.5-flash"):
            if fallback not in candidates:
                candidates.append(fallback)

        last_exc: Optional[BaseException] = None
        for model_name in candidates:
            token_cap = 16384
            for _attempt in range(2):
                try:
                    model = genai.GenerativeModel(
                        model_name,
                        generation_config={
                            "max_output_tokens": token_cap,
                            "temperature": 0.4,
                        },
                    )
                    full_result = AIService._generate_with_continuation(
                        model=model,
                        input_parts=input_parts,
                        continuation_prompt=AIService._ELABORATION_CONTINUATION_PROMPT,
                        max_followups=3,
                        log_prefix="Elaboration",
                        return_meta=return_meta,
                    )
                    piece = full_result["text"] if return_meta else full_result
                    cleaned = _finalize_study_markdown(piece or "")
                    if not cleaned:
                        raise Exception("Leere Fortsetzung vom Modell erhalten.")
                    merged = existing + "\n\n" + cleaned
                    merged = _finalize_study_markdown(merged)
                    if return_meta:
                        full_result["text"] = merged
                        full_result["used_model"] = str(
                            getattr(model, "model_name", "") or model_name
                        )
                        return full_result
                    return merged
                except Exception as e:
                    smaller = AIService._affordable_output_tokens(e, token_cap)
                    if smaller:
                        print(f"Elaboration continue {model_name} retry with max_output_tokens={smaller}")
                        token_cap = smaller
                        continue
                    last_exc = e
                    print(f"Elaboration continue {model_name} failed: {e}")
                    break
        raise Exception(f"Fehler bei der Fortsetzung: {last_exc}")

    @staticmethod
    def refine_document_with_chat(
        *,
        document_content: str,
        user_message: str,
        history: List[Dict[str, str]],
        model_preference: str = None,
        images: Optional[List[Any]] = None,
        return_meta: bool = False,
    ) -> Dict[str, Any]:
        """Return a patch proposal for interactive document editing."""
        try:
            patch_ctx = (document_content or "") + "\n" + (user_message or "")
            selected_model = model_for_task("document_patch", model_preference, content=patch_ctx)
            doc_patch_gen_cfg = {
                "response_mime_type": "application/json",
                "max_output_tokens": 8192,
                "temperature": 0.25,
            }
            si = AIService._document_patch_system_instruction()
            model = genai.GenerativeModel(
                model_name=selected_model,
                generation_config=doc_patch_gen_cfg,
                system_instruction=si,
            )
            compact_history = []
            for msg in history[-8:]:
                role = "user" if msg.get("role") == "user" else "model"
                compact_history.append({"role": role, "parts": [msg.get("content", "")]})
            chat = model.start_chat(history=compact_history)
            image_parts = AIService._normalize_chat_images(images)
            prompt_text = f"""
Aktuelles Dokument (Ausschnitt):
{document_content[:12000]}

Nutzerwunsch:
{user_message}

{"Der Nutzer hat Screenshot(s)/Bild(er) angehängt — berücksichtige sie bei der Änderung." if image_parts else ""}

Antworte nur als JSON im Format:
{{
  "patch_description": "kurze Beschreibung",
  "apply_mode": "append" | "replace_section",
  "section_hint": "## Abschnittstitel oder leer",
  "new_text": "neuer Markdown-Text",
  "confidence": 0.0
}}
"""
            prompt = AIService._user_message_parts(prompt_text, image_parts)
            try:
                response_text, response = AIService._collect_document_patch_response(chat, prompt)
            except Exception as first_err:
                err_msg = str(first_err)
                if "model is not found" in err_msg.lower() or "404" in err_msg:
                    fallback_model = model_for_task("document_patch", None, content=patch_ctx)
                    print(f"Document chat model fallback: '{selected_model}' -> '{fallback_model}'")
                    model = genai.GenerativeModel(
                        model_name=fallback_model,
                        generation_config=doc_patch_gen_cfg,
                        system_instruction=si,
                    )
                    chat = model.start_chat(history=compact_history)
                    response_text, response = AIService._collect_document_patch_response(chat, prompt)
                else:
                    raise
            if not response_text:
                raise Exception(AIService._humanize_empty_document_chat_response(response))
            try:
                parsed = AIService._parse_document_patch_json(response_text)
            except ValueError as ve:
                raise Exception(str(ve)) from ve
            apply_mode = parsed.get("apply_mode")
            if apply_mode not in ("append", "replace_section"):
                parsed["apply_mode"] = "append"
            parsed["patch_description"] = str(parsed.get("patch_description", "Dokumentänderung"))
            parsed["section_hint"] = str(parsed.get("section_hint", "") or "")
            parsed["new_text"] = str(parsed.get("new_text", "") or "")
            if not parsed["new_text"].strip():
                raise Exception("Patch enthält keinen neuen Text.")
            if not return_meta:
                return parsed
            return {
                "patch": parsed,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
        except Exception as e:
            print(f"Document Chat Patch Error: {e}")
            raise Exception(f"Fehler bei der interaktiven Dokument-Bearbeitung: {str(e)}")

    @staticmethod
    def generate_repetition(content: List[Any], custom_rules: str = "", model_preference: str = None, learning_mode: str = "normal", return_meta: bool = False) -> Any:
        """Generates targeted spaced-repetition / review material."""
        try:
            # Lange, exam-taugliche Ausgaben (Default-Modell-Limit sonst oft zu knapp)
            repetition_generation_config = {
                "max_output_tokens": 16384,
                "temperature": 0.45,
            }
            model = genai.GenerativeModel(
                model_for_task("repetition", model_preference, content=content),
                generation_config=repetition_generation_config,
            )

            # --- Learning Mode Preamble ---
            if learning_mode == "exercise":
                mode_note = """KONZEPTLERNEN-MODUS:
Das Material enthält Übungs- oder Prüfungsaufgaben. Erkläre NICHT nur stichpunktartig, sondern UMFANGREICH die KONZEPTE, METHODEN und STANDARD-VERFAHREN,
die man braucht, um diese Aufgabentypen zu lösen.
- Beziehe dich auf ALLE erkennbaren Aufgabenbereiche/Themenblöcke aus dem Material (nicht nur ein paar Highlights). Pro größerem Abschnitt oder Aufgabentyp: eigener Unterabschnitt mit tiefer Erklärung, typischen Mustern und Merksätzen.
- Pflicht: Auch die **letzten** Aufgabenblöcke, Projektphasen oder Teilaufgaben am **Dokumentende** müssen in eigenen Unterabschnitten vorkommen. Viele Modelle lassen den Schluss weg — das ist hier unzulässig.
- Wenn es nummerierte Aufgaben oder „Teil A/B/C“ gibt: stelle sicher, dass die **höchsten Nummern** und der **Schlussteil** inhaltlich abgedeckt sind, nicht nur der Anfang.
- Die Active-Recall-Fragen am Ende prüfen Verständnis der Methoden (nicht reines Auswendiglernen von Endzahlen einer konkreten Aufgabe)."""
                if custom_rules.strip():
                    mode_note += f"\n\nZusätzliche Wünsche des Nutzers:\n{custom_rules.strip()}"
            else:
                if custom_rules.strip():
                    mode_note = f"""Nutzer-Schwerpunkte (gewichte diese stärker, bleibe aber gründlich):
{custom_rules.strip()}
Decke nach Möglichkeit weiterhin das gesamte Material sinnvoll ab. Nur wenn der Nutzer explizit nur ein einzelnes Thema will (z. B. „nur Aufgabe 3“), darfst du den Rest weglassen."""
                else:
                    mode_note = """STANDARD (keine Schwerpunkte vom Nutzer):
- Gehe das gesamte Quellenmaterial systematisch durch. Keine willkürliche Kurzfassung und keine Auswahl „nur der wichtigsten“ Aufgaben, wenn das Material eine Prüfung, Klausur oder Aufgabensammlung ist.
- Bei Prüfungen/Klausuren: arbeite JEDE erkennbare Aufgabe und Teilaufgabe in der Reihenfolge des Dokuments ab (z. B. Teil A/B, 1a, 1b, 2.1, 2.2 …). Überspringe nichts.
- Besonders oft fehlen die **letzten drei bis fünf** Aufgaben oder **Projekt-/Pflichtaufgaben am Ende** — diese sind genauso verpflichtend wie der Anfang. Arbeite das PDF/Heft **von der ersten bis zur letzten Seite** inhaltlich ab.
- Pro Aufgabe/Teilaufgabe: (1) Aufgabenidee kurz in eigenen Worten, (2) vollständiger Lösungsweg mit Begründungen — Schritt für Schritt, so ausführlich wie eine gute Musterlösung, (3) optional: typische Fehler oder Alternativweg.
- Gesamtlänge: Die Wiederholung soll DEUTLICH ausführlich sein (mindestens Umfang mehrerer DIN-A4-Seiten Fließtext). Kurz-TL;DR allein reicht nicht."""

            prompt = f"""
Du bist ein erfahrener Mathe-/Naturwissenschafts-Tutor. Erstelle eine SEHR AUSFÜHRLICHE Wiederholung (Review / Prüfungsvorbereitung) auf Deutsch.
Ziel: Ein Lernender soll mit diesem Dokument die Inhalte und Lösungswege wirklich vertiefen können — nicht nur oberflächlich wiederholen.

Fokus / Modus:
{mode_note}

{_focus_block(custom_rules)}

UMFANG (verbindlich):
- Schreibe lang und detailliert. Lieber zu ausführlich als zu kurz.
- Der mittlere Hauptteil (siehe Struktur unten) soll mindestens etwa 60–70 % der Gesamtlänge ausmachen.

VOLLSTÄNDIGKEIT (kritisch, häufiger Modellfehler):
- Nicht nur den Anfang des Materials ausarbeiten und dann „fertig“ wirken: **Dokumentende und letzte Aufgaben/Projektphasen** müssen inhaltlich behandelt sein.
- Wenn du merkst, dass der Platz knapp wird: kürze lieber Zwischenwiederholungen in der Mitte, aber **nicht** den Schluss des Quelldokuments.

WICHTIGE FORMATIERUNGSREGEL FÜR MATHEMATIK:
Verwende IMMER die LaTeX-Notation für mathematische Formeln und Ausdrücke.
- Inline: $E = mc^2$
- Block: $$E = mc^2$$
- Jede $$-Umgebung korrekt schließen. Keine einzelnen $ im normalen Text (Währung als Wort „Euro“ o. Ä.).

{MATH_ACCURACY_INSTRUCTIONS}
- In Musterlösungen zu Prüfungsaufgaben sind falsche Zahlen besonders schädlich: jede Teilaufgabe mindestens einmal logisch gegenprüfen (Zwischenwerte, Probe).

{TOC_HEADING_INSTRUCTIONS}

Struktur (sauberes Markdown, in dieser Reihenfolge):

## Kurzüberblick
8–12 prägnante, aber inhaltlich substanzielle Kernpunkte (nicht nur drei Sätze).

## Detaillierte Durcharbeitung
Hauptteil — hier die meiste Länge und Tiefe.
- **Normaler Modus:** Wie oben beschrieben: bei Klausur/Prüfung jede Teilaufgabe nacheinander; sonst das Material thematisch vollständig und tiefgehend durchgehen.
- **Konzepte-lernen-Modus:** Statt Einzelaufgaben „abzuschreiben“, pro Aufgabenblock/Thema die zugrundeliegenden Ideen, Standardalgorithmen und Beweis-/Rechenmuster sehr ausführlich erklären — aber so, dass alles Material abgedeckt ist.

## Active Recall
Mindestens 15 anspruchsvolle Fragen. Zu jeder Frage direkt darunter eine ausführliche Musterantwort (mit Rechenweg/LaTeX wo nötig).

## Häufige Stolpersteine
Konkrete typische Fehler, Missverständnisse und wie man sie vermeidet (ausführlich, nicht nur drei Bulletpoints).

## Lösungsstrategien & Formeln
Wo relevant (Mathe/NW): Sätze/Formeln und wann man welche Strategie wählt — als nachschlagbare Zusammenfassung zum obigen Hauptteil.

## Fazit & Themenzusammenhänge
Kurze Einordnung, wie die Teile zusammenhängen; optional Prüfungstipps.

Schreibe durchgehend verständlich, mit Absätzen und klarer Markdown-Gliederung (Zwischenüberschriften pro Aufgabe o. Ä.).

Hier ist das Quellenmaterial:
"""

            input_parts = [prompt]
            if isinstance(content, list):
                input_parts.extend(content)
            else:
                input_parts.append(content)

            try:
                if return_meta:
                    full_result = AIService._generate_with_continuation(
                        model=model,
                        input_parts=input_parts,
                        continuation_prompt=AIService._REPETITION_CONTINUATION_PROMPT,
                        max_followups=6,
                        log_prefix="Repetition",
                        return_meta=True,
                    )
                else:
                    full_text = AIService._generate_repetition_with_continuation(model, input_parts)
                    full_result = full_text
            except Exception as mt_err:
                print(f"Repetition multiturn failed ({mt_err}), falling back to single-shot generate_content")
                response = model.generate_content(input_parts, safety_settings=SAFETY_SETTINGS)
                if not response.text:
                    raise Exception("Leere Antwort vom Modell erhalten.")
                if return_meta:
                    full_result = {
                        "text": response.text,
                        "usage": AIService._extract_usage(response),
                        "used_model": str(getattr(model, "model_name", "") or ""),
                    }
                else:
                    full_result = response.text
            full_text = _finalize_study_markdown(
                full_result["text"] if return_meta else full_result
            )
            if not full_text:
                raise Exception("Leere Antwort vom Modell erhalten.")
            if return_meta:
                full_result["text"] = full_text
            else:
                full_result = full_text
            return full_result
        except Exception as e:
            print(f"Repetition Error: {e}")
            raise Exception(f"Fehler bei der Wiederholung: {str(e)}")

    @staticmethod
    def chat_stream(content: List[Any], user_message: str, history: List[Dict[str, str]], model_preference: str = None, active_file: dict = None, images: Optional[List[Any]] = None):
        """Like chat() but yields text chunks. Final item has type='done' with usage info."""
        system_instruction = (
            "Du bist der hilfreiche 'Blop KI-Assistent'. Beantworte Fragen zu den Lernmaterialien.\n"
            "Sei freundlich und klar. Antworte auf Deutsch, außer der Nutzer schreibt anders.\n"
            "Der Nutzer kann Screenshots/Bilder anhängen — beschreibe und nutze sichtbaren Inhalt (UI, Fehler, Diagramme, Notizen).\n"
            "FORMATIERUNG:\n"
            "- Nutze Markdown: kurze Absätze, Listen mit '-', Code in ```fences```.\n"
            "- Keine Unicode-Bullets wie ● oder Schmuckzeichen.\n"
            "- Mathematik nur als LaTeX: $x^{2}$ inline, $$...$$ als Block. Nie x2 oder x^2 ohne Dollars.\n"
            + MATH_ACCURACY_INSTRUCTIONS
            + "\n"
        )

        if active_file:
            file_name = active_file.get("name", "Unbekannt")
            file_type = active_file.get("type", "Unbekannt")
            file_content = active_file.get("content", "")
            if isinstance(file_content, (dict, list)):
                file_content_str = json.dumps(file_content, ensure_ascii=False, indent=2)
            else:
                file_content_str = str(file_content)
            if len(file_content_str) > 8000:
                file_content_str = file_content_str[:8000] + "\n[… gekürzt …]"
            system_instruction += (
                f"WICHTIGE OPERATION (DOKUMENTEN-BEARBEITUNG):\n"
                f"Der Nutzer hat aktuell folgende Datei geöffnet:\n"
                f"- Name: {file_name}\n- Typ: {file_type}\n- Inhalt:\n{file_content_str}\n\n"
                f"ANWEISUNG ZUM BEARBEITEN DER DATEI:\n"
                f"Wenn der Nutzer dich bittet, diese geöffnete Datei zu ändern, "
                f"antworte AUSSCHLIEßLICH mit einem JSON-Block:\n"
                f"```json\n{{\"blop_action\": \"update_file\", \"new_content\": <NEUER INHALT>}}\n```\n"
                f"Beachte: Wenn die Originaldatei ein JSON Array war, muss `new_content` wieder exakt so ein Array sein.\n"
                f"Wenn es nur normaler Chat ist, antworte ganz normal als Text."
            )

        model = genai.GenerativeModel(
            model_name=model_for_task("chat", model_preference, content=content),
            system_instruction=system_instruction,
        )

        context_parts = ["--- LERNMATERIAL KONTEXT ---\nBitte nutze dieses Material, um Anfragen darauf basierend zu beantworten.\n"]
        if isinstance(content, list):
            context_parts.extend(content)
        elif content:
            context_parts.append(content)

        image_parts = AIService._normalize_chat_images(images)
        outgoing = AIService._user_message_parts(user_message, image_parts)

        formatted_history = []
        if history:
            first_user_msg = True
            for msg in history:
                if not msg.get("content"):
                    continue
                role = "user" if msg.get("role") == "user" else "model"
                parts = [msg.get("content")]
                if role == "user" and first_user_msg:
                    parts = context_parts + parts
                    first_user_msg = False
                formatted_history.append({"role": role, "parts": parts})
            chat_session = model.start_chat(history=formatted_history)
            response = chat_session.send_message(outgoing, stream=True, safety_settings=SAFETY_SETTINGS)
        else:
            message_parts = context_parts + (outgoing if isinstance(outgoing, list) else [outgoing])
            chat_session = model.start_chat(history=[])
            response = chat_session.send_message(message_parts, stream=True, safety_settings=SAFETY_SETTINGS)

        for chunk in response:
            text = getattr(chunk, "text", None)
            if text:
                yield {"type": "chunk", "text": text}

        yield {
            "type": "done",
            "usage": AIService._extract_usage(response),
            "used_model": str(getattr(model, "model_name", "") or ""),
        }

    @staticmethod
    def chat(content: List[Any], user_message: str, history: List[Dict[str, str]], model_preference: str = None, active_file: dict = None, images: Optional[List[Any]] = None, return_meta: bool = False) -> Any:
        """Handles a conversational chat with the AI, given the folder content context and optionally the currently active file."""
        try:
            system_instruction = (
                "Du bist der hilfreiche 'Blop KI-Assistent'. Beantworte Fragen zu den Lernmaterialien.\n"
                "Sei freundlich und klar. Antworte auf Deutsch, außer der Nutzer schreibt anders.\n"
                "Der Nutzer kann Screenshots/Bilder anhängen — beschreibe und nutze sichtbaren Inhalt (UI, Fehler, Diagramme, Notizen).\n"
                "FORMATIERUNG:\n"
                "- Nutze Markdown: kurze Absätze, Listen mit '-', Code in ```fences```.\n"
                "- Keine Unicode-Bullets wie ● oder Schmuckzeichen.\n"
                "- Mathematik nur als LaTeX: $x^{2}$ inline, $$...$$ als Block. Nie x2 oder x^2 ohne Dollars.\n"
                + MATH_ACCURACY_INSTRUCTIONS
                + "\n"
            )

            if active_file:
                # Add context about the currently open file and instructions for editing
                file_name = active_file.get("name", "Unbekannt")
                file_type = active_file.get("type", "Unbekannt")
                file_content = active_file.get("content", "")
                
                # Make sure file content is a string if it's a JSON structure (like plans/flashcards)
                if isinstance(file_content, (dict, list)):
                    file_content_str = json.dumps(file_content, ensure_ascii=False, indent=2)
                else:
                    file_content_str = str(file_content)
                if len(file_content_str) > 8000:
                    file_content_str = file_content_str[:8000] + "\n[… gekürzt …]"

                system_instruction += (
                    f"WICHTIGE OPERATION (DOKUMENTEN-BEARBEITUNG):\n"
                    f"Der Nutzer hat aktuell folgende Datei geöffnet:\n"
                    f"- Name: {file_name}\n"
                    f"- Typ: {file_type}\n"
                    f"- Inhalt:\n{file_content_str}\n\n"
                    f"ANWEISUNG ZUM BEARBEITEN DER DATEI:\n"
                    f"Wenn der Nutzer dich bittet, diese geöffnete Datei zu ändern (z.B. 'Kürze die Zusammenfassung', 'Füge X zum Plan hinzu', 'Übersetze es'), "
                    f"dann MUSST DU die GANZ genaue und komplette NEUE Version dieser Datei generieren.\n"
                    f"Wenn du das Dokument bearbeitest, antworte AUSSCHLIEßLICH mit einem JSON-Block im folgenden Format (KEIN anderer Text!):\n"
                    f"```json\n"
                    f"{{\n"
                    f"  \"blop_action\": \"update_file\",\n"
                    f"  \"new_content\": <HIER DER KOMPLETTE NEUE INHALT_STR ODER DAS JSON ARRAY WIE VORHER>\n"
                    f"}}\n"
                    f"```\n"
                    f"Beachte: Wenn die Originaldatei ein JSON Array war (wie bei Lernplänen, Karteikarten oder Quizzes), muss `new_content` wieder exakt so ein Array sein.\n"
                    f"Wenn es nur normaler Chat ist (keine Änderung gefordert), antworte ganz normal als Text."
                )

            # Initialize model with the system instruction
            model = genai.GenerativeModel(
                model_name=model_for_task("chat", model_preference, content=content),
                system_instruction=system_instruction
            )

            # The context must be injected. Since we are stateless, we inject it into the VERY FIRST user message.
            context_parts = ["--- LERNMATERIAL KONTEXT ---\nBitte nutze dieses Material, um Anfragen darauf basierend zu beantworten.\n"]
            if isinstance(content, list):
                context_parts.extend(content)
            elif content:
                context_parts.append(content)
                
            image_parts = AIService._normalize_chat_images(images)
            outgoing = AIService._user_message_parts(user_message, image_parts)

            formatted_history = []
            if history:
                 first_user_msg = True
                 for msg in history:
                     if not msg.get("content"):
                         continue
                     role = "user" if msg.get("role") == "user" else "model"
                     
                     parts = [msg.get("content")]
                     if role == "user" and first_user_msg:
                         # Inject the folder materials into the very first message of the conversation
                         parts = context_parts + parts
                         first_user_msg = False
                         
                     formatted_history.append({"role": role, "parts": parts})
                     
                 # Start the chat with reconstructed history
                 chat_session = model.start_chat(history=formatted_history)
                 # Send the new incoming message
                 response = chat_session.send_message(outgoing, safety_settings=SAFETY_SETTINGS)
            else:
                 # No history, this is the very first message. Inject context directly into the new message.
                 message_parts = context_parts + (outgoing if isinstance(outgoing, list) else [outgoing])
                 chat_session = model.start_chat(history=[])
                 response = chat_session.send_message(message_parts, safety_settings=SAFETY_SETTINGS)
            
            if not response.text:
                raise Exception("Keine Antwort vom Modell erhalten.")
            if not return_meta:
                return response.text
            return {
                "text": response.text,
                "usage": AIService._extract_usage(response),
                "used_model": str(getattr(model, "model_name", "") or ""),
            }
            
        except Exception as e:
            import traceback
            traceback.print_exc()
            print(f"Chat Error: {e}")
            raise Exception(f"Fehler im Chatbot: {str(e)}")

