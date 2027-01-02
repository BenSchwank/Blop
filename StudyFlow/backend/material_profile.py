"""Infer subject, language, and task mix from folder material text.

Detection runs locally on the aggregated source text (PDF extract, transcripts,
notes). It does not call a model and is not a fixed subject preset: scores come
from the actual wording, bilingual pairs, formula density, and topic markers.
"""
from __future__ import annotations

import re
from typing import Any, Dict, Iterable, List, Tuple

_WORD_RE = re.compile(r"[A-Za-zÀ-ÿÄÖÜäöüß]+", re.UNICODE)
_PAIR_RE = re.compile(
    r"(?m)^\s*([A-Za-zÀ-ÿ][A-Za-zÀ-ÿ'’\-]{1,40})\s*[-–—:=]\s*([A-Za-zÀ-ÿÄÖÜäöüß][A-Za-zÀ-ÿÄÖÜäöüß'’\-]{1,40})\s*$"
)
_CEFR_RE = re.compile(r"\b([ABC][12])\b")
_YEAR_RE = re.compile(r"\b(1[0-9]{3}|20[0-2][0-9])\b")

_STOPWORDS = {
    "en": {
        "the", "and", "of", "to", "in", "is", "that", "for", "with", "as", "on",
        "are", "this", "was", "be", "by", "from", "or", "an", "it", "at",
    },
    "de": {
        "der", "die", "das", "und", "ist", "nicht", "ein", "eine", "mit", "auf",
        "für", "den", "dem", "des", "im", "zu", "auch", "sich", "von", "als",
    },
    "fr": {
        "le", "la", "les", "des", "une", "est", "dans", "pour", "que", "pas",
        "qui", "sur", "avec", "aux", "du", "ce", "il", "elle",
    },
    "es": {
        "el", "la", "los", "las", "que", "de", "en", "y", "por", "una", "un",
        "del", "con", "para", "es", "se", "los",
    },
    "it": {
        "il", "la", "che", "di", "per", "una", "non", "sono", "del", "della",
        "gli", "nel", "con", "come",
    },
    "la": {
        "est", "sunt", "et", "in", "ad", "cum", "non", "qui", "quod", "sed",
        "ut", "ex", "atque", "autem",
    },
}

_LANG_LABEL = {
    "en": "Englisch",
    "de": "Deutsch",
    "fr": "Französisch",
    "es": "Spanisch",
    "it": "Italienisch",
    "la": "Latein",
}

_VOCAB_MARKERS = (
    "vocabulary", "vokabel", "vokabeln", "wortschatz", "word list", "wordlist",
    "glossary", "glossar", "phrase", "phrases", "übersetze", "translate",
    "translation", "unit ", "lesson ", "irregular verbs", "unregelmäßige",
)
_GRAMMAR_MARKERS = (
    "present perfect", "past simple", "past continuous", "going to",
    "conditional", "subjunctive", "konjunktiv", "passé composé", "imparfait",
    "pretérito", "coniug", "conjugat", "deklin", "ablative", "akkusativ",
    "dativ", "genitiv", "grammar", "grammatik",
)
_MATH_MARKERS = (
    "gleichung", "integral", "ableitung", "matrix", "vektor", "theorem",
    "satz des", "funktion", "polynom", "bruch", "wurzel", "sinus", "kosinus",
    "wahrscheinlichkeit", "ableiten", "stammfunktion", "eigenwert",
)
_SCIENCE_MARKERS = (
    "reaktion", "molekül", "atom", "zelle", "photosynthese", "kraft",
    "spannung", "stromstärke", "energie", "experiment", "hypothese",
    "organismus", "dna", "evolution",
)
_HISTORY_MARKERS = (
    "jahrhundert", "krieg", "revolution", "kaiser", "vertrag", "reich",
    "demokratie", "quelle", "epoche", "mittelalter",
)
_LIT_MARKERS = (
    "erzähl", "metapher", "lyrik", "drama", "roman", "protagonist",
    "motiv", "strophe", "autor", "interpretation",
)


def content_to_text(content: Any) -> str:
    parts: List[str] = []

    def walk(node: Any) -> None:
        if node is None:
            return
        if isinstance(node, str):
            parts.append(node)
            return
        if isinstance(node, dict):
            for key in ("text", "content", "body", "teach", "summary", "name"):
                if key in node:
                    walk(node.get(key))
            return
        if isinstance(node, (list, tuple)):
            for item in node:
                walk(item)

    walk(content)
    return "\n".join(p for p in parts if str(p).strip())


def _tokens(text: str) -> List[str]:
    return [t.lower() for t in _WORD_RE.findall(text or "")]


def _language_scores(tokens: List[str]) -> Dict[str, float]:
    n = max(len(tokens), 1)
    scores = {}
    for lang, words in _STOPWORDS.items():
        hits = sum(1 for t in tokens if t in words)
        scores[lang] = hits / n
    return scores


def _count_markers(text_l: str, markers: Iterable[str]) -> int:
    return sum(text_l.count(m) for m in markers)


def _pair_stats(text: str) -> Tuple[int, int]:
    lines = [ln.strip() for ln in (text or "").splitlines() if ln.strip()]
    pairs = _PAIR_RE.findall(text or "")
    short_lines = sum(1 for ln in lines if 2 <= len(ln) <= 48)
    return len(pairs), short_lines


def detect_material_profile(content: Any) -> Dict[str, Any]:
    text = content_to_text(content)
    text_l = text.lower()
    tokens = _tokens(text)
    lang_scores = _language_scores(tokens)
    ranked_langs = sorted(lang_scores.items(), key=lambda kv: kv[1], reverse=True)
    primary_lang = ranked_langs[0][0] if ranked_langs and ranked_langs[0][1] > 0 else "de"
    secondary_lang = ranked_langs[1][0] if len(ranked_langs) > 1 else "de"

    pair_count, short_lines = _pair_stats(text)
    vocab_hits = _count_markers(text_l, _VOCAB_MARKERS)
    grammar_hits = _count_markers(text_l, _GRAMMAR_MARKERS)
    math_hits = _count_markers(text_l, _MATH_MARKERS)
    science_hits = _count_markers(text_l, _SCIENCE_MARKERS)
    history_hits = _count_markers(text_l, _HISTORY_MARKERS)
    lit_hits = _count_markers(text_l, _LIT_MARKERS)
    formula_hits = text.count("$") + text.count("=") + len(re.findall(r"\d+\s*[+\-*/^]", text))
    cefr_hits = len(_CEFR_RE.findall(text))
    year_hits = len(_YEAR_RE.findall(text))
    token_n = max(len(tokens), 1)
    unique_ratio = len(set(tokens)) / token_n

    language_learning = 0.0
    language_learning += min(3.0, pair_count / 4.0)
    language_learning += min(2.0, vocab_hits * 0.7)
    language_learning += min(1.5, grammar_hits * 0.5)
    language_learning += min(1.0, cefr_hits * 0.4)
    if short_lines >= 8 and unique_ratio > 0.45:
        language_learning += 1.2
    # Foreign-language body text in a German study app is a strong vocab signal.
    foreign_langs = ("en", "fr", "es", "it", "la")
    foreign_best = max((lang_scores[k] for k in foreign_langs), default=0.0)
    if foreign_best >= 0.045 and lang_scores.get("de", 0) < foreign_best * 1.15:
        language_learning += 1.6
    if lang_scores.get("en", 0) >= 0.05 and lang_scores.get("de", 0) >= 0.02 and pair_count >= 3:
        language_learning += 1.4

    math_score = math_hits * 0.8 + min(3.0, formula_hits / 12.0)
    science_score = science_hits * 0.7
    history_score = history_hits * 0.7 + min(1.5, year_hits / 6.0)
    lit_score = lit_hits * 0.7

    subject = "general"
    target_language = primary_lang
    if language_learning >= 2.4 and language_learning >= math_score:
        subject = "language"
        if primary_lang == "de" and foreign_best >= 0.03:
            target_language = max(foreign_langs, key=lambda k: lang_scores.get(k, 0.0))
        elif primary_lang == "de":
            target_language = "en" if lang_scores.get("en", 0) >= 0.02 else secondary_lang
    elif math_score >= 2.0 and math_score >= science_score:
        subject = "math"
    elif science_score >= 1.8:
        subject = "science"
    elif history_score >= 1.8:
        subject = "history"
    elif lit_score >= 1.6:
        subject = "literature"

    vocab_heavy = subject == "language" and (pair_count >= 6 or vocab_hits >= 2 or short_lines >= 12)
    if subject == "language":
        learn_mode = "flashcards" if vocab_heavy else "mix"
        smart_checks = ["matching", "cloze", "short_answer", "mc"]
        quiz_tasks = ["short_answer", "mc", "cloze"]
        focus_mode = "practice"
    elif subject == "math":
        learn_mode = "concepts"
        smart_checks = ["short_answer", "mc", "cloze", "drawing"]
        quiz_tasks = ["mc", "short_answer"]
        focus_mode = "balanced"
    elif subject == "science":
        learn_mode = "mix"
        smart_checks = ["mc", "cloze", "matching", "drawing", "short_answer"]
        quiz_tasks = ["mc", "cloze", "short_answer"]
        focus_mode = "balanced"
    elif subject == "history":
        learn_mode = "concepts"
        smart_checks = ["mc", "short_answer", "matching", "cloze"]
        quiz_tasks = ["mc", "short_answer"]
        focus_mode = "theory"
    elif subject == "literature":
        learn_mode = "concepts"
        smart_checks = ["short_answer", "mc", "cloze"]
        quiz_tasks = ["mc", "short_answer"]
        focus_mode = "theory"
    else:
        learn_mode = "mix"
        smart_checks = ["mc", "true_false", "cloze", "short_answer", "matching"]
        quiz_tasks = ["mc"]
        focus_mode = "balanced"

    lang_label = _LANG_LABEL.get(target_language, target_language)
    if subject == "language":
        subject_label = f"Sprachlernen ({lang_label})"
        summary = (
            f"Das Material ist überwiegend {lang_label}-Sprachstoff"
            + (" mit Vokabellisten" if vocab_heavy else "")
            + ". Aufgaben zielen auf Wortschatz, Bedeutung und Anwendung."
        )
    elif subject == "math":
        subject_label = "Mathematik"
        summary = "Viele Formeln und Rechenbegriffe. Aufgaben prüfen Verständnis und kurze Rechen-/Erklärungsschritte."
    elif subject == "science":
        subject_label = "Naturwissenschaft"
        summary = "Fachbegriffe und Abläufe. Aufgaben mischen Begriffe, Lückentexte und kurze Erklärungen."
    elif subject == "history":
        subject_label = "Geschichte"
        summary = "Ereignisse und Zusammenhänge. Aufgaben prüfen Einordnung und kurze Erklärungen."
    elif subject == "literature":
        subject_label = "Literatur"
        summary = "Textverständnis. Aufgaben prüfen Deutung und zentrale Begriffe."
    else:
        subject_label = "Allgemeiner Stoff"
        summary = "Kein klares Einzelfach. Gemischte Verständnisaufgaben aus dem Material."

    prompt_block = _prompt_block(
        subject=subject,
        subject_label=subject_label,
        target_language=target_language,
        lang_label=lang_label,
        learn_mode=learn_mode,
        smart_checks=smart_checks,
        quiz_tasks=quiz_tasks,
        vocab_heavy=vocab_heavy,
        summary=summary,
    )

    return {
        "subject": subject,
        "subject_label": subject_label,
        "language": primary_lang,
        "target_language": target_language,
        "language_label": lang_label,
        "learn_content_mode": learn_mode,
        "focus_mode": focus_mode,
        "smart_check_types": smart_checks,
        "quiz_task_types": quiz_tasks,
        "vocab_heavy": vocab_heavy,
        "summary": summary,
        "prompt_block": prompt_block,
        "signals": {
            "chars": len(text),
            "tokens": len(tokens),
            "pair_count": pair_count,
            "short_lines": short_lines,
            "vocab_hits": vocab_hits,
            "grammar_hits": grammar_hits,
            "math_score": round(math_score, 3),
            "science_score": round(science_score, 3),
            "history_score": round(history_score, 3),
            "language_learning": round(language_learning, 3),
            "lang_scores": {k: round(v, 4) for k, v in lang_scores.items()},
        },
    }


def _prompt_block(
    *,
    subject: str,
    subject_label: str,
    target_language: str,
    lang_label: str,
    learn_mode: str,
    smart_checks: List[str],
    quiz_tasks: List[str],
    vocab_heavy: bool,
    summary: str,
) -> str:
    checks = ", ".join(smart_checks)
    quiz = ", ".join(quiz_tasks)
    extra = ""
    if subject == "language":
        extra = f"""
SPRACHLERNEN:
- Zielsprache der Materialien: {lang_label} ({target_language}).
- Lerneinheiten drehen sich um Wortschatz, Wendungen, Bedeutung und kurze Anwendung — nicht um ein allgemeines Sachfach.
- teach: kurze Bedeutungserklärung plus 1–2 Beispielsätze in der Zielsprache mit deutscher Hilfe.
- flashcards: Vorderseite Zielsprache (Wort/Wendung), Rückseite deutsche Bedeutung; bei Bedarf umgekehrt.
- Checks bevorzugt: {checks}. matching = Wort↔Bedeutung. cloze = Lücke im Beispielsatz. short_answer = Übersetzung oder Formen.
- {"Sehr viele Vokabeln erkannt: mehr Karteikarten, kürzere Lehrtexte." if vocab_heavy else "Auch Grammatik/Kontext erklären, Vokabeln trotzdem sichtbar halten."}
- Quiz-Aufgaben: {quiz}. Übersetzungen als short_answer mit accepted_answers; Bedeutungsfragen als mc.
"""
    elif subject == "math":
        extra = f"""
MATHEMATIK:
- Checks bevorzugt: {checks}. short_answer darf einen kurzen Rechen- oder Begründungsschritt verlangen.
- Formeln weiter nur in $...$ / $$...$$.
- Quiz-Aufgaben: {quiz}.
"""
    else:
        extra = f"""
FACHLICHE AUFGABEN:
- Checks bevorzugt: {checks}.
- Quiz-Aufgaben: {quiz}.
"""
    return (
        "MATERIALPROFIL (automatisch aus dem Ordnerinhalt erkannt, kein festes Preset):\n"
        f"- Fach: {subject_label}\n"
        f"- Sprache des Materials: {lang_label}\n"
        f"- Empfohlener Lernmodus: {learn_mode}\n"
        f"- {summary}\n"
        f"{extra}"
    )


def apply_profile_to_smart_settings(settings: Dict[str, Any], profile: Dict[str, Any], requested_mode: str = "") -> Dict[str, Any]:
    out = dict(settings or {})
    mode = str(requested_mode or "").strip().lower()
    if mode not in ("concepts", "flashcards", "mix"):
        mode = str(profile.get("learn_content_mode") or "mix")
    out["learn_content_mode"] = mode
    if not out.get("focus_mode"):
        out["focus_mode"] = profile.get("focus_mode") or "balanced"
    out["material_profile"] = {
        "subject": profile.get("subject"),
        "subject_label": profile.get("subject_label"),
        "target_language": profile.get("target_language"),
        "language_label": profile.get("language_label"),
        "summary": profile.get("summary"),
        "learn_content_mode": profile.get("learn_content_mode"),
        "quiz_task_types": profile.get("quiz_task_types"),
        "smart_check_types": profile.get("smart_check_types"),
        "vocab_heavy": bool(profile.get("vocab_heavy")),
    }
    return out
