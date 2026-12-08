"""Adaptive OpenRouter model routing (no imports from ai_service)."""
from __future__ import annotations

import os
from contextvars import ContextVar
from typing import Any, Optional

_ROUTING_TIER: ContextVar[str] = ContextVar("studyflow_routing_tier", default="free")
_TOKENS_REMAINING: ContextVar[Optional[int]] = ContextVar(
    "studyflow_tokens_remaining", default=None
)

_DEPRECATED_MODEL_ALIASES = {
    "gemini-2.0-flash": "gemini-3.5-flash",
    "gemini-2.0-flash-lite": "gemini-2.5-flash-lite",
    # OpenRouter retired google/gemini-2.5-flash — keep saved preferences working.
    "gemini-2.5-flash": "gemini-3.5-flash",
    "google/gemini-2.5-flash": "gemini-3.5-flash",
}

# Settings / preferred_model values that mean "let the router pick".
_AUTO_MODES = frozenset({"", "auto", "auto:balanced", "auto:efficient", "auto:quality"})

_TASK_LOAD = {
    "chat": "light",
    "task_help": "light",
    "selection_edit": "light",
    "audio": "light",
    "handwriting": "light",
    "assistant": "light",
    "summary": "medium",
    "quiz": "medium",
    "flashcards": "medium",
    "podcast": "medium",
    "marketing": "medium",
    "image": "medium",
    "plan": "heavy",
    "smart_learning": "heavy",
    "elaboration": "heavy",
    "repetition": "heavy",
    "learning_video": "heavy",
    "document_patch": "heavy",
    "artifact_refine": "medium",
    "general": "medium",
}

# Study-token budgets for cost-aware picks.
_TOKENS_LOW = 800
_TOKENS_HIGH = 4000


def set_routing_tier(tier: Optional[str]) -> None:
    _ROUTING_TIER.set((tier or "free").strip().lower() or "free")


def get_routing_tier() -> str:
    return _ROUTING_TIER.get()


def set_tokens_remaining(tokens: Optional[int]) -> None:
    """Study-token balance for the current request (None = unknown)."""
    if tokens is None:
        _TOKENS_REMAINING.set(None)
        return
    try:
        _TOKENS_REMAINING.set(max(0, int(tokens)))
    except Exception:
        _TOKENS_REMAINING.set(None)


def get_tokens_remaining() -> Optional[int]:
    return _TOKENS_REMAINING.get()


def is_auto_model_preference(model_preference: Optional[str]) -> bool:
    raw = (model_preference or "").strip().lower()
    return raw in _AUTO_MODES


def normalize_auto_mode(model_preference: Optional[str]) -> str:
    """
    Return auto mode key: balanced | efficient | quality.
    Empty / auto / auto:balanced → balanced.
    """
    raw = (model_preference or "").strip().lower()
    if raw in ("", "auto", "auto:balanced"):
        return "balanced"
    if raw == "auto:efficient":
        return "efficient"
    if raw == "auto:quality":
        return "quality"
    return "balanced"


def resolve_model_preference(model_preference: str) -> str:
    raw = (model_preference or "").strip()
    if not raw:
        return raw
    if is_auto_model_preference(raw):
        return ""
    aliased = _DEPRECATED_MODEL_ALIASES.get(raw)
    if aliased:
        return aliased
    # OpenRouter slugs (provider/model) pass through unchanged
    if "/" in raw:
        return raw
    return raw


def estimate_content_size(content: Any) -> int:
    """Rough character / byte estimate for routing heuristics."""
    if content is None:
        return 0
    if isinstance(content, str):
        return len(content)
    if isinstance(content, (int, float, bool)):
        return len(str(content))
    if isinstance(content, bytes):
        return len(content)
    if isinstance(content, (list, tuple)):
        return sum(estimate_content_size(item) for item in content)
    if isinstance(content, dict):
        total = 0
        for key in ("text", "content", "data", "message", "body"):
            val = content.get(key)
            if isinstance(val, str):
                total += len(val)
        if total:
            return total
        try:
            import json

            return len(json.dumps(content, ensure_ascii=False))
        except Exception:
            return len(str(content))
    path = getattr(content, "path", None)
    if path:
        try:
            return os.path.getsize(path)
        except OSError:
            return 40_000
    return len(str(content))


def _tier_flags(tier: Optional[str]) -> tuple[bool, bool]:
    t = (tier or get_routing_tier() or "free").strip().lower()
    paid = t in ("pro", "premium", "custom")
    premium = t in ("premium", "custom")
    return paid, premium


def _token_band(tokens_remaining: Optional[int]) -> str:
    """low | mid | high — unknown balance treated as mid (balanced defaults)."""
    if tokens_remaining is None:
        return "mid"
    t = max(0, int(tokens_remaining))
    if t < _TOKENS_LOW:
        return "low"
    if t >= _TOKENS_HIGH:
        return "high"
    return "mid"


def route_model(
    task: str,
    model_preference: Optional[str] = None,
    tier: Optional[str] = None,
    content_size: int = 0,
    tokens_remaining: Optional[int] = None,
) -> str:
    """
    Explicit fixed model wins (including OpenRouter slugs).
    Auto modes (empty / auto / auto:efficient / auto:quality) balance
    task complexity, material size, subscription tier, and Study-token budget.
    """
    pref_raw = (model_preference or "").strip()
    if pref_raw and not is_auto_model_preference(pref_raw):
        return resolve_model_preference(pref_raw)

    mode = normalize_auto_mode(pref_raw)

    env_override = (os.environ.get(f"TASK_MODEL_{(task or 'general').upper()}") or "").strip()
    if env_override and not is_auto_model_preference(env_override):
        return resolve_model_preference(env_override)

    paid, premium = _tier_flags(tier)
    size = max(0, int(content_size or 0))
    load = _TASK_LOAD.get(task or "general", "medium")
    if tokens_remaining is None:
        tokens_remaining = get_tokens_remaining()
    band = _token_band(tokens_remaining)

    # Hard budget: always stay on cheapest capable models.
    if band == "low":
        if load == "light" and size < 4000:
            return "gemini-2.5-flash-lite"
        return "gemini-3.5-flash"

    if mode == "efficient":
        if load == "light":
            if size < 5000:
                return "gemini-2.5-flash-lite"
            return "gemini-3.5-flash"
        if load == "heavy" and size > 80_000 and band == "high" and paid:
            return "gemini-3.7-flash"
        if load == "heavy" and size > 40_000:
            return "gemini-3.5-flash" if not paid else "gemini-3.7-flash"
        if size < 3000:
            return "gemini-2.5-flash-lite"
        return "gemini-3.5-flash"

    if mode == "quality":
        if band == "mid" and not paid:
            # Quality intent but limited tokens / free → still Flash family.
            if load == "light" and size < 2500:
                return "gemini-2.5-flash-lite"
            return "gemini-3.7-flash" if paid else "gemini-3.5-flash"
        if load == "heavy" and band == "high":
            if size > 90_000 and premium:
                return "claude-sonnet-5.5"
            if size > 40_000 and paid:
                return "gemini-3.8-flash" if paid else "gemini-3.7-flash"
            return "gemini-3.7-flash" if paid else "gemini-3.5-flash"
        if load == "light":
            return "gemini-3.7-flash" if paid else "gemini-3.5-flash"
        return "gemini-3.7-flash" if paid else "gemini-3.5-flash"

    # balanced (default Empfohlen)
    if load == "light":
        if size < 2500 and not paid:
            return "gemini-2.5-flash-lite"
        return "gemini-3.7-flash" if paid else "gemini-3.5-flash"

    if load == "heavy":
        if size > 90_000 and premium and band == "high":
            return "claude-sonnet-5.5"
        if size > 50_000 and paid:
            return "gemini-3.7-flash"
        if size > 20_000:
            return "gemini-3.7-flash" if paid else "gemini-3.5-flash"
        return "gemini-3.7-flash" if paid else "gemini-3.5-flash"

    # medium
    if size > 70_000 and paid and band == "high":
        return "gemini-3.7-flash"
    if size < 2000 and not paid:
        return "gemini-2.5-flash-lite"
    return "gemini-3.7-flash" if paid else "gemini-3.5-flash"
