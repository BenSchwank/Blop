"""Local StudyFlow backend with an in-memory database.

Usage (from StudyFlow/backend):
  python3 local_run.py

Login: username `local` / password `local-study`
This is only for trying the UI on this machine. It is not the hosted database.
"""
from __future__ import annotations

import os
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "tests"))

os.environ.setdefault("SESSION_HMAC_SECRET", "local-study-session")
os.environ.setdefault("BLOP_ADMIN_PASSWORD", "local-admin-unused")

from fake_supabase import FakeSupabase  # noqa: E402
from data_manager import DataManager  # noqa: E402
from auth_manager import AuthManager  # noqa: E402
from subscription_manager import SubscriptionManager  # noqa: E402

NOW = datetime.now(timezone.utc).isoformat()
USERNAME = "local"
PASSWORD = "local-study"

ENGLISH = """Unit 4 Vocabulary
apple - Apfel
because - weil
enough - genug
through - durch
thought - Gedanke
although - obwohl
borrow - leihen
lend - verleihen
already - schon
quiet - ruhig
The pupils learn new English words and translate short sentences.
Present perfect: I have already finished the exercise.
CEFR B1 word list for the test.
"""

MATH = """Die Ableitung der Funktion f(x) = x^2 ist f'(x) = 2x.
Das Integral über [0,1] von 2x dx ergibt 1.
Satz des Pythagoras: a^2 + b^2 = c^2.
Löse die Gleichung 3x + 2 = 11.
"""

SMART = {
    "title": "Englisch Unit 4",
    "readiness": 0,
    "source_hint": "Lokales Vokabelmaterial",
    "settings": {
        "difficulty": "exam",
        "question_frequency": "standard",
        "focus_mode": "practice",
        "learn_content_mode": "flashcards",
        "material_profile": {
            "subject": "language",
            "subject_label": "Sprachlernen (Englisch)",
            "summary": "Das Material ist überwiegend Englisch-Sprachstoff mit Vokabellisten.",
        },
    },
    "chapters": [
        {
            "id": "ch1",
            "title": "Alltagswörter",
            "summary": "Grundwortschatz aus Unit 4.",
            "key_points": ["apple = Apfel", "because = weil", "Present perfect mit already"],
            "lessons": [
                {
                    "id": "ch1-l1",
                    "teach": "apple bedeutet Apfel. Beispiel: I eat an apple.",
                    "flashcards": [
                        {"front": "apple", "back": "Apfel"},
                        {"front": "because", "back": "weil"},
                        {"front": "enough", "back": "genug"},
                    ],
                    "check": {
                        "type": "matching",
                        "prompt": "Ordne zu",
                        "options": ["apple", "because", "enough"],
                        "blanks": ["Apfel", "weil", "genug"],
                        "answer": "Apfel | weil | genug",
                        "explanation": "Grundwortschatz Unit 4.",
                    },
                }
            ],
        }
    ],
    "progress": {
        "completed_chapter_ids": [],
        "completed_lesson_ids": [],
        "practice_sessions": 0,
        "exam_best_score": None,
        "exam_completed_at": None,
    },
}

QUIZ = [
    {
        "type": "short_answer",
        "question": "Was bedeutet apple auf Deutsch?",
        "answer": "Apfel",
        "accepted_answers": ["ein Apfel"],
        "explanation": "apple = Apfel",
    },
    {
        "type": "mc",
        "question": "Welche Übersetzung passt zu because?",
        "options": ["weil", "obwohl", "schon", "genug"],
        "answer": "weil",
        "explanation": "because = weil",
    },
]


def seed(db: FakeSupabase) -> None:
    db.tables["users"] = [
        {
            "username": USERNAME,
            "email": "local@study.local",
            "tokens": 500,
            "subscription_tier": "premium",
            "preferred_model": "",
            "is_admin": False,
            "xp": 0,
            "streak_days": 0,
            "daily_xp": 0,
            "password_hash": AuthManager._hash_password(PASSWORD),
            "created_at": NOW,
        }
    ]
    db.tables["sessions"] = []
    db.tables["subscriptions"] = [
        {"username": USERNAME, "tier": "premium", "status": "active", "provider": "none"}
    ]
    db.tables["subscription_tiers"] = list(SubscriptionManager.DEFAULT_TIERS)
    features = []
    for tier, mapping in SubscriptionManager.DEFAULT_FEATURE_MATRIX.items():
        for key, allowed in mapping.items():
            features.append({"tier_name": tier, "feature_key": key, "allowed": allowed})
    db.tables["subscription_features"] = features
    db.tables["folders"] = [
        {"id": "folder-en", "username": USERNAME, "name": "Englisch Unit 4", "parent_id": None, "created_at": NOW},
        {"id": "folder-math", "username": USERNAME, "name": "Analysis", "parent_id": None, "created_at": NOW},
    ]
    db.tables["files"] = [
        {
            "id": "en-notes",
            "username": USERNAME,
            "folder_id": "folder-en",
            "name": "Unit 4 Vocabulary",
            "type": "transcript",
            "content": ENGLISH,
            "archived": False,
            "created_at": NOW,
        },
        {
            "id": "en-smart",
            "username": USERNAME,
            "folder_id": "folder-en",
            "name": "Smart Learning",
            "type": "smart_learning",
            "content": SMART,
            "archived": False,
            "created_at": NOW,
        },
        {
            "id": "en-quiz",
            "username": USERNAME,
            "folder_id": "folder-en",
            "name": "AI Quiz",
            "type": "quiz",
            "content": QUIZ,
            "archived": False,
            "created_at": NOW,
        },
        {
            "id": "math-notes",
            "username": USERNAME,
            "folder_id": "folder-math",
            "name": "Ableitungen",
            "type": "summary",
            "content": MATH,
            "archived": False,
            "created_at": NOW,
        },
        {
            "id": "math-extra-1",
            "username": USERNAME,
            "folder_id": "folder-math",
            "name": "Übungsblatt 1",
            "type": "transcript",
            "content": MATH,
            "archived": False,
            "created_at": NOW,
        },
        {
            "id": "math-extra-2",
            "username": USERNAME,
            "folder_id": "folder-math",
            "name": "Formelsammlung",
            "type": "transcript",
            "content": "Formeln: $E=mc^2$, Ableitung, Integral.",
            "archived": False,
            "created_at": NOW,
        },
    ]
    db.tables["folder_ai_context"] = []


def main() -> None:
    db = FakeSupabase()
    seed(db)
    DataManager._supabase = db
    DataManager._supabase_signing = db
    import uvicorn

    print("Local StudyFlow backend on http://127.0.0.1:8000")
    print(f"Login: {USERNAME} / {PASSWORD}")
    uvicorn.run("main:app", host="0.0.0.0", port=int(os.environ.get("PORT", "8000")), reload=False)


if __name__ == "__main__":
    main()
