"use client";

import React, { useCallback, useEffect, useMemo, useRef, useState } from "react";
import {
    BookOpen,
    BrainCircuit,
    CheckCircle2,
    ChevronDown,
    ChevronLeft,
    ChevronRight,
    ClipboardList,
    Flame,
    Heart,
    HelpCircle,
    Layers,
    Loader2,
    Lock,
    Pause,
    PenLine,
    Play,
    Settings2,
    SkipForward,
    Sparkles,
    Timer,
    Volume2,
    XCircle,
} from "lucide-react";
import MathMarkdown, {
    answerAccepted,
    answersMatch,
    classifyShortAnswerVerdict,
    keywordsAccepted,
    parseClozePrompt,
    splitAnswerAlternatives,
} from "@/components/MathMarkdown";
import { awardXp } from "@/lib/xpClient";
import DrawingAnswerPad, { type DrawingGradeResult } from "@/components/DrawingAnswerPad";

const HEARTS_MAX = 5;
const DAILY_GOAL_XP = 50;

const LEARN_VOICES = [
    { id: "charon", label: "Sam · ruhig erklärend" },
    { id: "aoede", label: "Alex · warm & neugierig" },
    { id: "kore", label: "Lea · nachdenklich & warm" },
    { id: "leda", label: "Mila · klar & jung" },
    { id: "puck", label: "Jonas · lebendig erzählend" },
    { id: "zephyr", label: "Nora · hell & direkt" },
] as const;

/** Strip markdown / LaTeX enough for natural TTS narration. */
function plainTextForTts(md: string): string {
    return String(md || "")
        .replace(/```[\s\S]*?```/g, " ")
        .replace(/\$\$([\s\S]*?)\$\$/g, " $1 ")
        .replace(/\$([^$\n]+)\$/g, " $1 ")
        .replace(/!\[[^\]]*\]\([^)]+\)/g, " ")
        .replace(/\[([^\]]+)\]\([^)]+\)/g, "$1")
        .replace(/[#>*_`~]/g, " ")
        .replace(/\s+/g, " ")
        .trim();
}

export type SmartLearningCheckType = "mc" | "true_false" | "cloze" | "short_answer" | "matching" | "drawing";

export type SmartLearningCheck = {
    type: SmartLearningCheckType;
    prompt: string;
    options: string[];
    answer: string;
    explanation?: string;
    blanks?: string[];
    /** Extra accepted forms (synonyms, plural, paraphrases). */
    accepted_answers?: string[];
    /** Grading criteria for drawing / diagram answers. */
    rubric?: string[];
    allow_upload?: boolean;
};

export type SmartLearningLesson = {
    id: string;
    teach: string;
    check: SmartLearningCheck;
    flashcards?: SmartLearningFlashcard[];
};

export type SmartLearningChapter = {
    id: string;
    title: string;
    summary: string;
    key_points: string[];
    lessons: SmartLearningLesson[];
};

export type SmartLearningExamQuestion = {
    id: string;
    type: SmartLearningCheckType;
    prompt: string;
    options: string[];
    answer: string;
    explanation?: string;
    blanks?: string[];
    accepted_answers?: string[];
    rubric?: string[];
    allow_upload?: boolean;
    chapter_id?: string;
    /** Weighted score for realistic Klausur grading. */
    points?: number;
    /** e.g. "Aufgabe 1", "Aufgabe 2a" */
    task_label?: string;
};

export type SmartLearningExam = {
    title: string;
    time_limit_sec?: number;
    total_points?: number;
    pass_percent?: number;
    instructions?: string;
    questions: SmartLearningExamQuestion[];
};

export type SmartLearningDifficulty = "basics" | "exam" | "hard";
export type SmartLearningFrequency = "standard" | "compact" | "chapter_end";
export type SmartLearningFocusMode = "theory" | "balanced" | "practice";
export type SmartLearningExamPreset = "short" | "standard" | "full";
/** What the learn path uses before the knowledge check. */
export type SmartLearningContentMode = "concepts" | "flashcards" | "mix";
export type SmartLearningScope = "compact" | "standard" | "exam_week";

export type SmartLearningFlashcard = { front: string; back: string };

export type SmartLearningSettings = {
    difficulty: SmartLearningDifficulty;
    question_frequency: SmartLearningFrequency;
    focus_mode: SmartLearningFocusMode;
    custom_prompt?: string;
    exam_preset?: SmartLearningExamPreset;
    learn_content_mode?: SmartLearningContentMode;
    scope?: SmartLearningScope;
    scope_label?: string;
    days_until_exam?: number | null;
    unlock_all_chapters?: boolean;
    min_chapters?: number;
    max_chapters?: number;
    material_profile?: {
        subject?: string;
        subject_label?: string;
        summary?: string;
        target_language?: string;
        language_label?: string;
    };
};

export type SmartLearningSessionAwards = {
    lesson_ids: string[];
    exam_runs: string[];
};

export type DeepSessionStepType =
    | "teach"
    | "flashcards"
    | "exercise"
    | "note"
    | "recall"
    | "break"
    | "summary";

export type DeepSessionStep = {
    id: string;
    type: DeepSessionStepType;
    title: string;
    estimated_minutes: number;
    body?: string;
    flashcards?: SmartLearningFlashcard[];
    check?: SmartLearningCheck;
    note_prompt?: string;
};

export type DeepLearningSession = {
    id: string;
    title: string;
    target_minutes: number;
    steps: DeepSessionStep[];
    created_at?: string;
};

export type DeepSessionProgressEntry = {
    completed_step_ids?: string[];
    notes?: Record<string, string>;
    started_at?: string;
};

export type SmartLearningLearnCheckpoint = {
    lesson_ids: string[];
    teach_idx: number;
    card_idx: number;
    learn_phase: "teach" | "cards" | "assess" | "review";
    assess_lesson_ids?: string[];
    assess_idx?: number;
    hearts?: number;
    saved_at?: string;
};

export type SmartLearningContent = {
    title: string;
    readiness: number;
    source_hint?: string;
    chapters: SmartLearningChapter[];
    exam?: SmartLearningExam | null;
    progress?: {
        completed_chapter_ids?: string[];
        completed_lesson_ids?: string[];
        /** Lessons postponed to later in the path (not completed). */
        deferred_lesson_ids?: string[];
        /** Mid-path resume point when leaving to overview. */
        learn_checkpoint?: SmartLearningLearnCheckpoint | null;
        practice_sessions?: number;
        exam_best_score?: number | null;
        exam_completed_at?: string | null;
    };
    settings?: SmartLearningSettings;
    session_awards?: SmartLearningSessionAwards;
    deep_sessions?: DeepLearningSession[];
    active_deep_session_id?: string | null;
    deep_session_progress?: Record<string, DeepSessionProgressEntry>;
};

type PracticeMode = "quiz" | "flashcards";

type Props = {
    content: SmartLearningContent;
    folderId: string;
    username: string;
    sessionId: string;
    busyPractice?: boolean;
    onContentUpdated?: (next: SmartLearningContent) => void;
    onStartPractice: (mode: PracticeMode) => void;
    onClose?: () => void;
    /** If set, kick off a deep session generation once after mount (e.g. 45). */
    autoStartDeepMinutes?: 30 | 45 | 60 | 90 | null;
};

const EXAM_PRESETS: Record<
    SmartLearningExamPreset,
    { label: string; targetQ: number; timeSec: number; totalPoints: number; hint: string }
> = {
    short: {
        label: "Kurz (20 Min)",
        targetQ: 6,
        timeSec: 1200,
        totalPoints: 20,
        hint: "~6 Aufgaben · 20 Punkte · klausurähnlich",
    },
    standard: {
        label: "Standard (45 Min)",
        targetQ: 10,
        timeSec: 2700,
        totalPoints: 40,
        hint: "~10 Aufgaben · 40 Punkte · Transfer & Anwendung",
    },
    full: {
        label: "Vollständige Klausur (90 Min)",
        targetQ: 14,
        timeSec: 5400,
        totalPoints: 80,
        hint: "~14 Aufgaben · 80 Punkte · wie eine echte Klausur",
    },
};

const EXAM_DEFAULT_POINTS: Record<SmartLearningCheckType, number> = {
    mc: 2,
    true_false: 1,
    cloze: 3,
    short_answer: 5,
    matching: 4,
    drawing: 6,
};

function examQuestionPoints(q: Pick<SmartLearningExamQuestion, "type" | "points">): number {
    const n = Number(q.points);
    if (Number.isFinite(n) && n > 0) return Math.max(1, Math.min(20, Math.round(n)));
    return EXAM_DEFAULT_POINTS[q.type] || 3;
}

function examTotalPoints(exam: SmartLearningExam): number {
    const fromQs = exam.questions.reduce((s, q) => s + examQuestionPoints(q), 0);
    const declared = Number(exam.total_points);
    if (Number.isFinite(declared) && declared > 0) return Math.max(fromQs, Math.round(declared));
    return fromQs || exam.questions.length;
}

const DEFAULT_SETTINGS: SmartLearningSettings = {
    difficulty: "exam",
    question_frequency: "standard",
    focus_mode: "balanced",
    exam_preset: "standard",
    learn_content_mode: "mix",
    scope: "standard",
    unlock_all_chapters: false,
};

function clampReadiness(n: number): number {
    if (!Number.isFinite(n)) return 0;
    return Math.max(0, Math.min(100, Math.round(n)));
}

function normalizeCheckType(raw: unknown): SmartLearningCheckType {
    const t = String(raw || "mc").trim().toLowerCase();
    if (t === "true_false" || t === "truefalse" || t === "tf") return "true_false";
    if (t === "cloze" || t === "fill" || t === "lueckentext" || t === "lückentext") return "cloze";
    if (t === "short_answer" || t === "short" || t === "freitext" || t === "code" || t === "open") return "short_answer";
    if (t === "matching" || t === "match" || t === "zuordnen" || t === "verbinden" || t === "connect" || t === "pairs")
        return "matching";
    if (
        t === "drawing" ||
        t === "draw" ||
        t === "sketch" ||
        t === "diagram" ||
        t === "pap" ||
        t === "flowchart" ||
        t === "bild" ||
        t === "zeichnen"
    )
        return "drawing";
    return "mc";
}

function normalizeSettings(raw: unknown): SmartLearningSettings {
    const o = raw && typeof raw === "object" && !Array.isArray(raw) ? (raw as Record<string, unknown>) : {};
    const difficulty = String(o.difficulty || "exam").toLowerCase();
    const frequency = String(o.question_frequency || "standard").toLowerCase();
    const focus = String(o.focus_mode || "balanced").toLowerCase();
    const preset = String(o.exam_preset || "standard").toLowerCase();
    const contentMode = String(o.learn_content_mode || "mix").toLowerCase();
    const scopeRaw = String(o.scope || "").toLowerCase();
    const scope = (["compact", "standard", "exam_week"].includes(scopeRaw)
        ? scopeRaw
        : "standard") as SmartLearningScope;
    const daysRaw = o.days_until_exam;
    const daysUntil =
        typeof daysRaw === "number" && Number.isFinite(daysRaw)
            ? Math.round(daysRaw)
            : daysRaw == null || daysRaw === ""
              ? null
              : Number.isFinite(Number(daysRaw))
                ? Math.round(Number(daysRaw))
                : null;
    const unlockAll =
        o.unlock_all_chapters === true ||
        scope === "exam_week" ||
        (daysUntil != null && daysUntil <= 7);
    const minCh = Number(o.min_chapters);
    const maxCh = Number(o.max_chapters);
    return {
        difficulty: (["basics", "exam", "hard"].includes(difficulty) ? difficulty : "exam") as SmartLearningDifficulty,
        question_frequency: (["standard", "compact", "chapter_end"].includes(frequency)
            ? frequency
            : "standard") as SmartLearningFrequency,
        focus_mode: (["theory", "balanced", "practice"].includes(focus) ? focus : "balanced") as SmartLearningFocusMode,
        custom_prompt: o.custom_prompt ? String(o.custom_prompt) : undefined,
        exam_preset: (["short", "standard", "full"].includes(preset) ? preset : "standard") as SmartLearningExamPreset,
        learn_content_mode: (["concepts", "flashcards", "mix"].includes(contentMode)
            ? contentMode
            : "mix") as SmartLearningContentMode,
        scope,
        scope_label: o.scope_label ? String(o.scope_label) : undefined,
        days_until_exam: daysUntil,
        unlock_all_chapters: unlockAll,
        min_chapters: Number.isFinite(minCh) ? minCh : undefined,
        max_chapters: Number.isFinite(maxCh) ? maxCh : undefined,
        material_profile: normalizeMaterialProfile(o.material_profile),
    };
}

function normalizeMaterialProfile(raw: unknown): SmartLearningSettings["material_profile"] {
    if (!raw || typeof raw !== "object" || Array.isArray(raw)) return undefined;
    const o = raw as Record<string, unknown>;
    const subjectLabel = o.subject_label ? String(o.subject_label) : undefined;
    const summary = o.summary ? String(o.summary) : undefined;
    if (!subjectLabel && !summary && !o.subject) return undefined;
    return {
        subject: o.subject ? String(o.subject) : undefined,
        subject_label: subjectLabel,
        summary,
        target_language: o.target_language ? String(o.target_language) : undefined,
        language_label: o.language_label ? String(o.language_label) : undefined,
    };
}

function normalizeFlashcards(raw: unknown): SmartLearningFlashcard[] {
    if (!Array.isArray(raw)) return [];
    const out: SmartLearningFlashcard[] = [];
    for (const row of raw) {
        if (!row || typeof row !== "object" || Array.isArray(row)) continue;
        const o = row as Record<string, unknown>;
        const front = String(o.front || "").trim();
        const back = String(o.back || "").trim();
        if (front && back) out.push({ front, back });
    }
    return out;
}

/** Prefer AI cards; otherwise a short concept card from the teach text. */
function cardsForLesson(lesson: SmartLearningLesson): SmartLearningFlashcard[] {
    if (lesson.flashcards && lesson.flashcards.length > 0) return lesson.flashcards;
    const teach = String(lesson.teach || "").trim();
    if (!teach) return [];
    const plain = teach
        .replace(/```[\s\S]*?```/g, " ")
        .replace(/\$\$[\s\S]*?\$\$/g, " ")
        .replace(/\$[^$\n]+\$/g, " ")
        .replace(/[#>*_`~]/g, " ")
        .replace(/\s+/g, " ")
        .trim();
    if (!plain) return [];
    const sentences = plain.split(/(?<=[.!?])\s+/).filter((s) => s.length > 12);
    if (sentences.length >= 2) {
        return [
            { front: "Was ist die Kernidee?", back: sentences.slice(0, 2).join(" ") },
            ...(sentences[2] ? [{ front: "Merksatz / Detail?", back: sentences.slice(2, 4).join(" ") }] : []),
        ];
    }
    return [{ front: "Zusammenfassung", back: plain.slice(0, 420) }];
}

function normalizeAwards(raw: unknown): SmartLearningSessionAwards {
    const o = raw && typeof raw === "object" && !Array.isArray(raw) ? (raw as Record<string, unknown>) : {};
    return {
        lesson_ids: Array.isArray(o.lesson_ids) ? o.lesson_ids.map((x) => String(x)) : [],
        exam_runs: Array.isArray(o.exam_runs) ? o.exam_runs.map((x) => String(x)) : [],
    };
}

function normalizeAcceptedAnswers(raw: unknown): string[] | undefined {
    if (!Array.isArray(raw)) return undefined;
    const out = raw.map((x) => String(x).trim()).filter(Boolean);
    return out.length > 0 ? out : undefined;
}

function normalizeCheck(checkRaw: Record<string, unknown>): SmartLearningCheck | null {
    const prompt = String(checkRaw.prompt || "").trim();
    const answer = String(checkRaw.answer || "").trim();
    if (!prompt) return null;
    const type = normalizeCheckType(checkRaw.type);
    let blanks = Array.isArray(checkRaw.blanks)
        ? checkRaw.blanks.map((x) => String(x).trim()).filter(Boolean)
        : undefined;
    let options = Array.isArray(checkRaw.options)
        ? checkRaw.options.map((x) => String(x).trim()).filter(Boolean)
        : [];
    const accepted = normalizeAcceptedAnswers(checkRaw.accepted_answers);

    if (type === "matching") {
        const pairsRaw = Array.isArray(checkRaw.pairs) ? checkRaw.pairs : [];
        if (pairsRaw.length >= 2 && (options.length < 2 || !blanks || blanks.length < 2)) {
            const lefts: string[] = [];
            const rights: string[] = [];
            for (const p of pairsRaw) {
                if (!p || typeof p !== "object" || Array.isArray(p)) continue;
                const pr = p as Record<string, unknown>;
                const L = String(pr.left || pr.term || "").trim();
                const R = String(pr.right || pr.def || pr.definition || "").trim();
                if (L && R) {
                    lefts.push(L);
                    rights.push(R);
                }
            }
            if (lefts.length >= 2) {
                options = lefts;
                blanks = rights;
            }
        }
        if (options.length < 2 || !blanks || blanks.length < 2 || options.length !== blanks.length) return null;
        return {
            type: "matching",
            prompt: prompt || "Ordne die Paare zu.",
            options,
            blanks,
            answer: answer || blanks.join(" | "),
            explanation: checkRaw.explanation ? String(checkRaw.explanation) : undefined,
            accepted_answers: accepted,
        };
    }

    if (type === "cloze") {
        const parsed = parseClozePrompt(prompt, blanks);
        const resolvedBlanks = parsed.answers.length > 0 ? parsed.answers : blanks || (answer ? [answer] : []);
        if (resolvedBlanks.length === 0) return null;
        return {
            type: "cloze",
            prompt,
            options: [],
            answer: answer || resolvedBlanks.join(" | "),
            blanks: resolvedBlanks,
            explanation: checkRaw.explanation ? String(checkRaw.explanation) : undefined,
            accepted_answers: accepted,
        };
    }

    if (type === "short_answer") {
        if (!answer) return null;
        return {
            type: "short_answer",
            prompt,
            options: [],
            answer,
            blanks,
            explanation: checkRaw.explanation ? String(checkRaw.explanation) : undefined,
            accepted_answers: accepted,
        };
    }

    if (type === "drawing") {
        const rubric = Array.isArray(checkRaw.rubric)
            ? checkRaw.rubric.map((x) => String(x).trim()).filter(Boolean).slice(0, 8)
            : undefined;
        const modelAnswer =
            answer ||
            (rubric && rubric.length ? rubric.join("; ") : "") ||
            "Sinnvolle Skizze / Diagramm zur Aufgabenstellung";
        return {
            type: "drawing",
            prompt,
            options: [],
            answer: modelAnswer,
            explanation: checkRaw.explanation ? String(checkRaw.explanation) : undefined,
            accepted_answers: accepted,
            rubric: rubric && rubric.length ? rubric : undefined,
            allow_upload: checkRaw.allow_upload === false ? false : true,
        };
    }

    if (!answer) return null;
    if (options.length < 2) {
        options =
            answer === "Richtig" || answer === "Falsch"
                ? ["Richtig", "Falsch"]
                : [answer, "Andere Antwort"];
    }
    return {
        type,
        prompt,
        options,
        answer,
        explanation: checkRaw.explanation ? String(checkRaw.explanation) : undefined,
        accepted_answers: accepted,
    };
}

function formatCorrectAnswerLabel(check: SmartLearningCheck): string {
    if (check.type === "cloze") {
        return (check.blanks || [])
            .map((b) => splitAnswerAlternatives(b)[0] || b)
            .filter(Boolean)
            .join(", ");
    }
    if (check.type === "matching") {
        return (check.options || [])
            .map((left, i) => `${left} → ${splitAnswerAlternatives(check.blanks?.[i] || "")[0] || "?"}`)
            .join("; ");
    }
    if (check.type === "drawing") {
        if (check.rubric?.length) return check.rubric.join("; ");
        return check.answer || "";
    }
    const primary = splitAnswerAlternatives(check.answer)[0] || check.answer;
    if (check.accepted_answers?.length) {
        const alts = check.accepted_answers
            .flatMap((a) => splitAnswerAlternatives(a))
            .filter((a) => a.toLowerCase() !== primary.toLowerCase())
            .slice(0, 3);
        if (alts.length) return `${primary} (auch: ${alts.join(", ")})`;
    }
    return primary;
}

function AnswerRevealBlock({
    check,
    correct,
    extraFeedback,
}: {
    check: SmartLearningCheck;
    correct: boolean;
    extraFeedback?: string;
}) {
    const solution = formatCorrectAnswerLabel(check);
    const solutionLabel = check.type === "drawing" ? "Muster / Kriterien" : "Richtige Antwort";
    return (
        <div className="text-sm text-gray-300 border border-[#333333] rounded-xl px-4 py-3 bg-[#1A1A1A] space-y-2">
            {extraFeedback ? (
                <div>
                    <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1">KI-Feedback</p>
                    <p className="text-sm text-gray-200 whitespace-pre-wrap">{extraFeedback}</p>
                </div>
            ) : null}
            {!correct && solution ? (
                <div>
                    <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1">{solutionLabel}</p>
                    <MathMarkdown compact>{solution}</MathMarkdown>
                </div>
            ) : null}
            {check.explanation ? (
                <div>
                    <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Erklärung</p>
                    <MathMarkdown compact>{check.explanation}</MathMarkdown>
                </div>
            ) : !correct && solution ? null : solution ? (
                <div>
                    <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1">{solutionLabel}</p>
                    <MathMarkdown compact>{solution}</MathMarkdown>
                </div>
            ) : null}
        </div>
    );
}

function fallbackLessonsFromKeyPoints(chapterId: string, keyPoints: string[]): SmartLearningLesson[] {
    return keyPoints.slice(0, 4).map((kp, i) => ({
        id: `${chapterId}-l${i + 1}`,
        teach: kp,
        check: {
            type: "true_false" as const,
            prompt: `Stimmt das? ${kp}`,
            options: ["Richtig", "Falsch"],
            answer: "Richtig",
            explanation: kp,
        },
    }));
}

function normalizeLesson(raw: unknown, chapterId: string, i: number): SmartLearningLesson | null {
    if (!raw || typeof raw !== "object" || Array.isArray(raw)) return null;
    const o = raw as Record<string, unknown>;
    const teach = String(o.teach || "").trim();
    const checkRaw =
        o.check && typeof o.check === "object" && !Array.isArray(o.check)
            ? (o.check as Record<string, unknown>)
            : null;
    if (!teach || !checkRaw) return null;
    const check = normalizeCheck(checkRaw);
    if (!check) return null;
    const flashcards = normalizeFlashcards(o.flashcards);
    return {
        id: String(o.id || `${chapterId}-l${i + 1}`).trim() || `${chapterId}-l${i + 1}`,
        teach,
        check,
        ...(flashcards.length ? { flashcards } : {}),
    };
}

function normalizeExam(raw: unknown): SmartLearningExam | null {
    if (!raw || typeof raw !== "object" || Array.isArray(raw)) return null;
    const o = raw as Record<string, unknown>;
    const questionsRaw = Array.isArray(o.questions) ? o.questions : [];
    const questions: SmartLearningExamQuestion[] = [];
    for (let i = 0; i < questionsRaw.length; i++) {
        const q = questionsRaw[i];
        if (!q || typeof q !== "object" || Array.isArray(q)) continue;
        const qr = q as Record<string, unknown>;
        const check = normalizeCheck(qr);
        if (!check) continue;
        const chapter_id = qr.chapter_id || qr.topic_id ? String(qr.chapter_id || qr.topic_id) : undefined;
        const ptsRaw = Number(qr.points);
        const taskLabel = String(qr.task_label || qr.label || "").trim();
        questions.push({
            id: String(qr.id || `ex-q${i + 1}`).trim() || `ex-q${i + 1}`,
            type: check.type,
            prompt: check.prompt,
            options: check.options,
            answer: check.answer,
            blanks: check.blanks,
            explanation: check.explanation,
            accepted_answers: check.accepted_answers,
            rubric: check.rubric,
            allow_upload: check.allow_upload,
            chapter_id,
            points: Number.isFinite(ptsRaw) && ptsRaw > 0 ? Math.round(ptsRaw) : EXAM_DEFAULT_POINTS[check.type],
            task_label: taskLabel || `Aufgabe ${i + 1}`,
        });
    }
    if (questions.length === 0) return null;
    const limit = Number(o.time_limit_sec);
    const totalPts = Number(o.total_points);
    const passPct = Number(o.pass_percent);
    return {
        title: String(o.title || "Probeklausur").trim() || "Probeklausur",
        time_limit_sec: Number.isFinite(limit) && limit > 0 ? Math.round(limit) : undefined,
        total_points:
            Number.isFinite(totalPts) && totalPts > 0
                ? Math.round(totalPts)
                : questions.reduce((s, q) => s + examQuestionPoints(q), 0),
        pass_percent: Number.isFinite(passPct) ? Math.max(0, Math.min(100, Math.round(passPct))) : 50,
        instructions: o.instructions ? String(o.instructions).trim() : undefined,
        questions,
    };
}

export function normalizeSmartLearningContent(raw: unknown, fallbackTitle = "Smart Learning"): SmartLearningContent {
    let data: unknown = raw;
    if (typeof data === "string") {
        try {
            data = JSON.parse(data);
        } catch {
            data = null;
        }
    }
    if (!data || typeof data !== "object" || Array.isArray(data)) {
        return {
            title: fallbackTitle,
            readiness: 0,
            chapters: [],
            exam: null,
            progress: {
                completed_chapter_ids: [],
                completed_lesson_ids: [],
                deferred_lesson_ids: [],
                practice_sessions: 0,
                exam_best_score: null,
                exam_completed_at: null,
            },
            settings: { ...DEFAULT_SETTINGS },
            session_awards: { lesson_ids: [], exam_runs: [] },
        };
    }
    const obj = data as Record<string, unknown>;
    const chaptersRaw = Array.isArray(obj.chapters) ? obj.chapters : [];
    const chapters: SmartLearningChapter[] = chaptersRaw
        .filter((ch): ch is Record<string, unknown> => !!ch && typeof ch === "object" && !Array.isArray(ch))
        .map((ch, i) => {
            const cid = String(ch.id || `ch${i + 1}`).trim() || `ch${i + 1}`;
            const kps = Array.isArray(ch.key_points)
                ? ch.key_points.map((p) => String(p).trim()).filter(Boolean)
                : [];
            const lessonsRaw = Array.isArray(ch.lessons) ? ch.lessons : [];
            let lessons = lessonsRaw
                .map((l, li) => normalizeLesson(l, cid, li))
                .filter((l): l is SmartLearningLesson => !!l);
            if (lessons.length === 0 && kps.length > 0) {
                lessons = fallbackLessonsFromKeyPoints(cid, kps);
            }
            return {
                id: cid,
                title: String(ch.title || `Kapitel ${i + 1}`).trim(),
                summary: String(ch.summary || "").trim(),
                key_points: kps,
                lessons,
            };
        });
    const progressObj =
        obj.progress && typeof obj.progress === "object" && !Array.isArray(obj.progress)
            ? (obj.progress as Record<string, unknown>)
            : {};
    const completed = Array.isArray(progressObj.completed_chapter_ids)
        ? progressObj.completed_chapter_ids.map((x) => String(x))
        : [];
    const completedLessons = Array.isArray(progressObj.completed_lesson_ids)
        ? progressObj.completed_lesson_ids.map((x) => String(x))
        : [];
    const deferredLessons = Array.isArray(progressObj.deferred_lesson_ids)
        ? progressObj.deferred_lesson_ids.map((x) => String(x))
        : [];
    const rawCheckpoint =
        progressObj.learn_checkpoint &&
        typeof progressObj.learn_checkpoint === "object" &&
        !Array.isArray(progressObj.learn_checkpoint)
            ? (progressObj.learn_checkpoint as Record<string, unknown>)
            : null;
    const learnCheckpoint: SmartLearningLearnCheckpoint | null = rawCheckpoint
        ? {
              lesson_ids: Array.isArray(rawCheckpoint.lesson_ids)
                  ? rawCheckpoint.lesson_ids.map((x) => String(x)).filter(Boolean)
                  : [],
              teach_idx: Math.max(0, Number(rawCheckpoint.teach_idx) || 0),
              card_idx: Math.max(0, Number(rawCheckpoint.card_idx) || 0),
              learn_phase:
                  rawCheckpoint.learn_phase === "cards" ||
                  rawCheckpoint.learn_phase === "assess" ||
                  rawCheckpoint.learn_phase === "review"
                      ? rawCheckpoint.learn_phase
                      : "teach",
              assess_lesson_ids: Array.isArray(rawCheckpoint.assess_lesson_ids)
                  ? rawCheckpoint.assess_lesson_ids.map((x) => String(x)).filter(Boolean)
                  : undefined,
              assess_idx: Math.max(0, Number(rawCheckpoint.assess_idx) || 0),
              hearts:
                  rawCheckpoint.hearts == null
                      ? undefined
                      : Math.max(0, Math.min(HEARTS_MAX, Number(rawCheckpoint.hearts) || 0)),
              saved_at: rawCheckpoint.saved_at ? String(rawCheckpoint.saved_at) : undefined,
          }
        : null;
    const best =
        progressObj.exam_best_score == null || progressObj.exam_best_score === ""
            ? null
            : Number(progressObj.exam_best_score);
    let exam = normalizeExam(obj.exam);
    if (!exam) {
        const qs: SmartLearningExamQuestion[] = [];
        for (const ch of chapters) {
            for (const les of ch.lessons) {
                qs.push({
                    id: `ex-${les.id}`,
                    type: les.check.type,
                    prompt: les.check.prompt,
                    options: les.check.options,
                    answer: les.check.answer,
                    blanks: les.check.blanks,
                    explanation: les.check.explanation,
                    chapter_id: ch.id,
                });
                if (qs.length >= 20) break;
            }
            if (qs.length >= 20) break;
        }
        if (qs.length > 0) {
            exam = { title: "Probeklausur", time_limit_sec: 900, questions: qs };
        }
    }

    const deepSessions = normalizeDeepSessions(obj.deep_sessions);
    const deepProgressRaw =
        obj.deep_session_progress && typeof obj.deep_session_progress === "object" && !Array.isArray(obj.deep_session_progress)
            ? (obj.deep_session_progress as Record<string, unknown>)
            : {};
    const deepProgress: Record<string, DeepSessionProgressEntry> = {};
    for (const [k, v] of Object.entries(deepProgressRaw)) {
        if (!v || typeof v !== "object" || Array.isArray(v)) continue;
        const row = v as Record<string, unknown>;
        const notesRaw = row.notes && typeof row.notes === "object" && !Array.isArray(row.notes) ? (row.notes as Record<string, unknown>) : {};
        const notes: Record<string, string> = {};
        for (const [nk, nv] of Object.entries(notesRaw)) notes[nk] = String(nv ?? "");
        deepProgress[k] = {
            completed_step_ids: Array.isArray(row.completed_step_ids) ? row.completed_step_ids.map((x) => String(x)) : [],
            notes,
            started_at: row.started_at ? String(row.started_at) : undefined,
        };
    }

    return {
        title: String(obj.title || fallbackTitle).trim() || fallbackTitle,
        readiness: clampReadiness(Number(obj.readiness) || 0),
        source_hint: obj.source_hint ? String(obj.source_hint) : undefined,
        chapters,
        exam,
        progress: {
            completed_chapter_ids: completed,
            completed_lesson_ids: completedLessons,
            deferred_lesson_ids: deferredLessons.filter((id) => !completedLessons.includes(id)),
            learn_checkpoint:
                learnCheckpoint && learnCheckpoint.lesson_ids.length > 0 ? learnCheckpoint : null,
            practice_sessions: Math.max(0, Number(progressObj.practice_sessions) || 0),
            exam_best_score: Number.isFinite(best as number) ? clampReadiness(best as number) : null,
            exam_completed_at: progressObj.exam_completed_at ? String(progressObj.exam_completed_at) : null,
        },
        settings: normalizeSettings(obj.settings),
        session_awards: normalizeAwards(obj.session_awards),
        deep_sessions: deepSessions,
        active_deep_session_id: obj.active_deep_session_id ? String(obj.active_deep_session_id) : null,
        deep_session_progress: deepProgress,
    };
}

function normalizeDeepSessions(raw: unknown): DeepLearningSession[] {
    if (!Array.isArray(raw)) return [];
    const allowed: DeepSessionStepType[] = ["teach", "flashcards", "exercise", "note", "recall", "break", "summary"];
    const out: DeepLearningSession[] = [];
    for (const row of raw) {
        if (!row || typeof row !== "object" || Array.isArray(row)) continue;
        const o = row as Record<string, unknown>;
        const stepsRaw = Array.isArray(o.steps) ? o.steps : [];
        const steps: DeepSessionStep[] = [];
        for (let i = 0; i < stepsRaw.length; i++) {
            const st = stepsRaw[i];
            if (!st || typeof st !== "object" || Array.isArray(st)) continue;
            const s = st as Record<string, unknown>;
            const type = String(s.type || "").toLowerCase() as DeepSessionStepType;
            if (!allowed.includes(type)) continue;
            const check =
                s.check && typeof s.check === "object" && !Array.isArray(s.check)
                    ? normalizeCheck(s.check as Record<string, unknown>)
                    : undefined;
            const est = Number(s.estimated_minutes);
            steps.push({
                id: String(s.id || `s${i + 1}`).trim() || `s${i + 1}`,
                type,
                title: String(s.title || `Schritt ${i + 1}`).trim(),
                estimated_minutes: Number.isFinite(est) ? Math.max(1, Math.min(30, Math.round(est))) : 5,
                body: s.body ? String(s.body) : undefined,
                note_prompt: s.note_prompt ? String(s.note_prompt) : undefined,
                flashcards: normalizeFlashcards(s.flashcards),
                ...(check ? { check } : {}),
            });
        }
        if (steps.length === 0) continue;
        const tm = Number(o.target_minutes);
        out.push({
            id: String(o.id || `ds${out.length + 1}`).trim() || `ds${out.length + 1}`,
            title: String(o.title || "Tiefes Lernen").trim() || "Tiefes Lernen",
            target_minutes: Number.isFinite(tm) ? Math.max(15, Math.min(120, Math.round(tm))) : 60,
            steps,
            created_at: o.created_at ? String(o.created_at) : undefined,
        });
    }
    return out;
}

function allLessonIds(content: SmartLearningContent): string[] {
    return content.chapters.flatMap((ch) => ch.lessons.map((l) => l.id));
}

function computeReadiness(content: SmartLearningContent): number {
    const lessons = allLessonIds(content);
    const completedLessons = new Set(content.progress?.completed_lesson_ids || []);
    const sessions = Number(content.progress?.practice_sessions || 0);
    const examBonus =
        content.progress?.exam_best_score != null
            ? Math.min(10, Math.round((content.progress.exam_best_score || 0) / 20))
            : 0;
    if (lessons.length > 0) {
        const base = (100 * [...completedLessons].filter((id) => lessons.includes(id)).length) / lessons.length;
        return clampReadiness(base + Math.min(15, sessions * 3) + examBonus);
    }
    const chapters = content.chapters;
    const completed = content.progress?.completed_chapter_ids || [];
    if (chapters.length === 0) return clampReadiness(content.readiness || 0);
    const base = (100 * new Set(completed).size) / chapters.length;
    return clampReadiness(base + Math.min(20, sessions * 5) + examBonus);
}

function formatApiDetail(detail: unknown): string {
    if (detail == null) return "";
    if (typeof detail === "string") return detail;
    if (typeof detail === "object") return JSON.stringify(detail);
    return String(detail);
}

function gradeCloze(
    prompt: string,
    blanks: string[] | undefined,
    values: string[],
    accepted?: string[] | null
): boolean {
    const { answers } = parseClozePrompt(prompt, blanks);
    if (answers.length === 0) return false;
    // Order-independent when ≥2 blanks: each expected blank must match some unused given value
    if (answers.length >= 2) {
        const used = new Set<number>();
        return answers.every((a) => {
            const idx = values.findIndex(
                (v, i) => !used.has(i) && answerAccepted(a, v || "", accepted)
            );
            if (idx < 0) return false;
            used.add(idx);
            return true;
        });
    }
    return answerAccepted(answers[0], values[0] || "", accepted);
}

function gradeShortAnswer(check: SmartLearningCheck, given: string): boolean {
    if (answerAccepted(check.answer, given, check.accepted_answers)) return true;
    const keywords = check.blanks?.length ? check.blanks : [];
    if (keywords.length === 0) return false;
    return keywordsAccepted(keywords, given, check.accepted_answers);
}

function shortAnswerIsCorrect(
    check: SmartLearningCheck,
    given: string,
    aiGrade: DrawingGradeResult | null
): boolean {
    if (aiGrade) return aiGrade.score >= 2 || aiGrade.correct;
    return gradeShortAnswer(check, given);
}

/** Detect prompts that lean on external exercise sheets (not self-contained). */
function examPromptNeedsExternalMaterial(prompt: string): boolean {
    const p = (prompt || "").toLowerCase();
    return (
        /wie in aufgabe\s*\d/i.test(p) ||
        /siehe aufgabe\s*\d/i.test(p) ||
        /laut aufgabe\s*\d/i.test(p) ||
        /wie zuvor beschrieben/i.test(p) ||
        /wie in der vorlesung/i.test(p) ||
        /laut übungsblatt/i.test(p) ||
        /laut uebungsblatt/i.test(p) ||
        /aus dem skript/i.test(p)
    );
}

function gradeMatching(check: SmartLearningCheck, assigned: string[]): boolean {
    const rights = check.blanks || [];
    if (rights.length === 0 || rights.length !== (check.options?.length || 0)) return false;
    return rights.every((r, i) => answerAccepted(r, assigned[i] || "", check.accepted_answers));
}

function shuffleInPlace<T>(arr: T[]): T[] {
    for (let i = arr.length - 1; i > 0; i--) {
        const j = Math.floor(Math.random() * (i + 1));
        [arr[i], arr[j]] = [arr[j], arr[i]];
    }
    return arr;
}

function pickBatchSize(
    frequency: SmartLearningFrequency,
    remainingInChapter: number,
    remainingTotal: number
): number {
    if (remainingTotal <= 0) return 0;
    if (frequency === "compact") return 1;
    if (frequency === "chapter_end") return Math.max(1, Math.min(remainingInChapter || remainingTotal, remainingTotal));
    const n = 3 + Math.floor(Math.random() * 2); // 3..4
    return Math.max(1, Math.min(n, remainingTotal));
}

type FlatStep = { chapterId: string; chapterTitle: string; lesson: SmartLearningLesson };

type AssessItem = FlatStep & { check: SmartLearningCheck };

function ClozeInputs({
    prompt,
    blanks,
    values,
    onChange,
    disabled,
    showResult,
}: {
    prompt: string;
    blanks?: string[];
    values: string[];
    onChange: (v: string[]) => void;
    disabled?: boolean;
    showResult?: boolean;
}) {
    const { segments, answers } = parseClozePrompt(prompt, blanks);
    useEffect(() => {
        if (values.length !== answers.length) {
            onChange(Array.from({ length: answers.length }, (_, i) => values[i] || ""));
        }
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [answers.length]);

    return (
        <div className="space-y-3">
            <div className="text-lg font-medium text-white leading-relaxed flex flex-wrap items-baseline gap-y-2">
                {segments.map((seg, i) => (
                    <React.Fragment key={i}>
                        {seg ? <MathMarkdown compact className="inline [&_p]:inline [&_p]:my-0">{seg}</MathMarkdown> : null}
                        {i < answers.length ? (
                            <span className="inline-flex mx-1 align-baseline">
                                <input
                                    type="text"
                                    value={values[i] || ""}
                                    disabled={disabled}
                                    onChange={(e) => {
                                        const next = [...values];
                                        next[i] = e.target.value;
                                        onChange(next);
                                    }}
                                    className={`min-w-[6rem] max-w-[12rem] mx-0.5 px-2 py-1 rounded-lg border text-sm text-white bg-[#1C1C1C] focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40 ${
                                        showResult
                                            ? answersMatch(answers[i], values[i] || "")
                                                ? "border-green-500/60"
                                                : "border-red-500/60"
                                            : "border-[#4A4A4A]"
                                    }`}
                                    placeholder={`Lücke ${i + 1}`}
                                    aria-label={`Lücke ${i + 1}`}
                                />
                            </span>
                        ) : null}
                    </React.Fragment>
                ))}
            </div>
            {showResult ? (
                <p className="text-xs text-gray-400">
                    Erwartet:{" "}
                    {answers.map((a, i) => (
                        <span key={i} className="inline-block mr-2">
                            <MathMarkdown compact>{a}</MathMarkdown>
                        </span>
                    ))}
                </p>
            ) : null}
        </div>
    );
}

/** Zuordnen / Verbinden: left column fixed, right column via shuffled selects. */
function MatchingExercise({
    prompt,
    lefts,
    rights,
    values,
    onChange,
    disabled,
    showResult,
}: {
    prompt: string;
    lefts: string[];
    rights: string[];
    values: string[];
    onChange: (v: string[]) => void;
    disabled?: boolean;
    showResult?: boolean;
}) {
    const shuffledRights = useMemo(() => {
        const copy = [...rights];
        shuffleInPlace(copy);
        return copy;
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [rights.join("\u0001")]);

    useEffect(() => {
        if (values.length !== lefts.length) {
            onChange(Array.from({ length: lefts.length }, (_, i) => values[i] || ""));
        }
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [lefts.length]);

    return (
        <div className="space-y-3">
            <MathMarkdown className="text-lg font-medium text-white">{prompt || "Ordne die Paare zu."}</MathMarkdown>
            <div className="space-y-2">
                {lefts.map((left, i) => {
                    const ok = showResult ? answersMatch(rights[i] || "", values[i] || "") : null;
                    return (
                        <div
                            key={`${i}-${left.slice(0, 24)}`}
                            className={`flex flex-col sm:flex-row sm:items-center gap-2 rounded-xl border px-3 py-2.5 ${
                                ok === true
                                    ? "border-green-500/40 bg-green-500/5"
                                    : ok === false
                                      ? "border-red-500/40 bg-red-500/5"
                                      : "border-[#333333] bg-[#1A1A1A]"
                            }`}
                        >
                            <div className="flex-1 min-w-0 text-sm text-white">
                                <MathMarkdown compact>{left}</MathMarkdown>
                            </div>
                            <span className="hidden sm:inline text-gray-600 shrink-0">→</span>
                            <select
                                value={values[i] || ""}
                                disabled={disabled}
                                onChange={(e) => {
                                    const next = [...values];
                                    next[i] = e.target.value;
                                    onChange(next);
                                }}
                                className="sm:w-[55%] rounded-lg border border-[#3E3E3E] bg-[#181818] px-2.5 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40 disabled:opacity-60"
                                aria-label={`Zuordnung für ${i + 1}`}
                            >
                                <option value="">— wählen —</option>
                                {shuffledRights.map((r) => (
                                    <option key={r} value={r}>
                                        {r.replace(/\$/g, "").slice(0, 80)}
                                    </option>
                                ))}
                            </select>
                        </div>
                    );
                })}
            </div>
            {showResult ? (
                <p className="text-xs text-gray-400">Richtige Paare: links ↔ rechts in der Listenreihenfolge.</p>
            ) : null}
        </div>
    );
}

function buildExamForPreset(
    base: SmartLearningExam | null | undefined,
    chapters: SmartLearningChapter[],
    preset: SmartLearningExamPreset
): SmartLearningExam {
    const cfg = EXAM_PRESETS[preset];
    const pool: SmartLearningExamQuestion[] = [];
    const seen = new Set<string>();
    const push = (q: SmartLearningExamQuestion) => {
        const key = `${q.type}|${q.prompt}`;
        if (seen.has(key)) return;
        seen.add(key);
        pool.push({
            ...q,
            points: examQuestionPoints(q),
            task_label: q.task_label || `Aufgabe ${pool.length + 1}`,
        });
    };
    for (const q of base?.questions || []) push(q);
    // Prefer dedicated exam tasks. Only pad with lesson checks if the Klausur is thin.
    const minKeep = Math.max(3, Math.min(5, Math.floor(cfg.targetQ / 2)));
    if (pool.length < minKeep) {
        for (const ch of chapters) {
            for (const les of ch.lessons) {
                push({
                    id: `ex-${les.id}`,
                    type: les.check.type,
                    prompt: les.check.prompt,
                    options: les.check.options,
                    answer: les.check.answer,
                    blanks: les.check.blanks,
                    explanation: les.check.explanation,
                    accepted_answers: les.check.accepted_answers,
                    rubric: les.check.rubric,
                    allow_upload: les.check.allow_upload,
                    chapter_id: ch.id,
                });
                if (pool.length >= cfg.targetQ) break;
            }
            if (pool.length >= cfg.targetQ) break;
        }
    }
    const sliced = pool.length > cfg.targetQ ? pool.slice(0, cfg.targetQ) : pool;
    const questions = sliced.length > 0 ? sliced : pool;
    const totalFromQs = questions.reduce((s, q) => s + examQuestionPoints(q), 0);
    return {
        title: base?.title || "Probeklausur",
        time_limit_sec: base?.time_limit_sec && base.time_limit_sec > 0 ? base.time_limit_sec : cfg.timeSec,
        total_points: base?.total_points && base.total_points > 0 ? base.total_points : Math.max(cfg.totalPoints, totalFromQs),
        pass_percent: base?.pass_percent ?? 50,
        instructions: base?.instructions,
        questions,
    };
}

const DEEP_BUDGETS = [30, 45, 60, 90] as const;
export type DeepBudgetMinutes = (typeof DEEP_BUDGETS)[number];

export default function SmartLearningView({
    content,
    folderId,
    username,
    sessionId,
    busyPractice = false,
    onContentUpdated,
    onStartPractice,
    onClose,
    autoStartDeepMinutes = null,
}: Props) {
    const [local, setLocal] = useState<SmartLearningContent>(() => normalizeSmartLearningContent(content));
    const [mode, setMode] = useState<"overview" | "learn" | "exam" | "exam_result" | "exam_picker" | "deep">("overview");
    const [deepBudget, setDeepBudget] = useState<DeepBudgetMinutes>(60);
    const [deepFocus, setDeepFocus] = useState("");
    const [deepScopeMode, setDeepScopeMode] = useState<"open" | "pick">("open");
    const [deepLessonIds, setDeepLessonIds] = useState<string[]>([]);
    const deepAutoStartedRef = useRef(false);
    const [deepBusy, setDeepBusy] = useState(false);
    const [deepStepIdx, setDeepStepIdx] = useState(0);
    const [deepNoteDraft, setDeepNoteDraft] = useState("");
    const [deepSelected, setDeepSelected] = useState<string | null>(null);
    const [deepCloze, setDeepCloze] = useState<string[]>([]);
    const [deepClozeDone, setDeepClozeDone] = useState(false);
    const [deepShort, setDeepShort] = useState("");
    const [deepCardIdx, setDeepCardIdx] = useState(0);
    const [deepCardFlipped, setDeepCardFlipped] = useState(false);
    const [learnPhase, setLearnPhase] = useState<"teach" | "cards" | "assess" | "review">("teach");
    const [teachQueue, setTeachQueue] = useState<FlatStep[]>([]);
    const [teachIdx, setTeachIdx] = useState(0);
    const [cardIdx, setCardIdx] = useState(0);
    const [cardFlipped, setCardFlipped] = useState(false);
    const [assessQueue, setAssessQueue] = useState<AssessItem[]>([]);
    const [assessIdx, setAssessIdx] = useState(0);
    const [batchTarget, setBatchTarget] = useState(0);
    const [reviewItem, setReviewItem] = useState<AssessItem | null>(null);
    const [deferCountByLessonId, setDeferCountByLessonId] = useState<Record<string, number>>({});
    const [learnMenuOpen, setLearnMenuOpen] = useState(false);
    const [highlightKeyPoint, setHighlightKeyPoint] = useState<string | null>(null);
    const [learnVoice, setLearnVoice] = useState<string>("charon");
    const [ttsBusy, setTtsBusy] = useState(false);
    const [ttsPlaying, setTtsPlaying] = useState(false);
    const ttsAudioRef = useRef<HTMLAudioElement | null>(null);
    const ttsUrlRef = useRef<string | null>(null);
    const [selected, setSelected] = useState<string | null>(null);
    const [clozeValues, setClozeValues] = useState<string[]>([]);
    const [clozeSubmitted, setClozeSubmitted] = useState(false);
    const [shortAnswer, setShortAnswer] = useState("");
    const [failCounts, setFailCounts] = useState<Record<string, number>>({});
    const [drawingGrade, setDrawingGrade] = useState<DrawingGradeResult | null>(null);
    const [drawingBusy, setDrawingBusy] = useState(false);
    /** Bump to ignore in-flight drawing/handwriting grade responses after skip/Später. */
    const drawingGenRef = useRef(0);
    const [textGrade, setTextGrade] = useState<DrawingGradeResult | null>(null);
    const [textGradeBusy, setTextGradeBusy] = useState(false);
    const [savingProgress, setSavingProgress] = useState(false);
    const [error, setError] = useState("");
    const MAX_DEFER_PER_LESSON = 2;
    const MAX_FAILS_BEFORE_REVEAL = 2;

    const [examIndex, setExamIndex] = useState(0);
    const [examSelected, setExamSelected] = useState<string | null>(null);
    const [examCloze, setExamCloze] = useState<string[]>([]);
    const [examClozeDone, setExamClozeDone] = useState(false);
    const [examShort, setExamShort] = useState("");
    const [examAnswers, setExamAnswers] = useState<
        Record<number, { correct: boolean; given: string; earned: number; max: number }>
    >({});
    const [examSecondsLeft, setExamSecondsLeft] = useState<number | null>(null);
    const [lastExamScore, setLastExamScore] = useState<number | null>(null);
    const [activeExam, setActiveExam] = useState<SmartLearningExam | null>(null);
    const [examOrder, setExamOrder] = useState<number[]>([]);
    const [examPreset, setExamPreset] = useState<SmartLearningExamPreset>("standard");
    const [readinessBeforeExam, setReadinessBeforeExam] = useState(0);
    const examFinishingRef = useRef(false);

    const [hearts, setHearts] = useState(HEARTS_MAX);
    const [failOpen, setFailOpen] = useState(false);
    const [celebrate, setCelebrate] = useState<{ title: string; xp: number } | null>(null);
    const [hudXp, setHudXp] = useState(0);
    const [hudStreak, setHudStreak] = useState(0);
    const [dailyXp, setDailyXp] = useState(0);

    const [customizeOpen, setCustomizeOpen] = useState(false);
    const [customizeBusy, setCustomizeBusy] = useState(false);
    const [examRegenBusy, setExamRegenBusy] = useState(false);
    const [draftSettings, setDraftSettings] = useState<SmartLearningSettings>(DEFAULT_SETTINGS);

    useEffect(() => {
        // Avoid mid-session overwrite from parent refresh
        if (mode !== "overview") return;
        setLocal(normalizeSmartLearningContent(content));
    }, [content, mode]);

    useEffect(() => {
        const loadMe = async () => {
            try {
                const res = await fetch(
                    `/api/me?session_id=${encodeURIComponent(sessionId)}&username=${encodeURIComponent(username)}`,
                    { headers: { "X-Session-Id": sessionId } }
                );
                if (!res.ok) return;
                const data = await res.json();
                setHudXp(Number(data.xp) || 0);
                setHudStreak(Number(data.streak_days) || 0);
                setDailyXp(Number(data.daily_xp) || 0);
            } catch {
                /* ignore */
            }
        };
        if (username) void loadMe();
    }, [sessionId, username]);

    const grantXp = async (amount: number, reason: string) => {
        const data = await awardXp(amount, reason);
        if (data?.xp != null) setHudXp(data.xp);
        if (data?.streak_days != null) setHudStreak(data.streak_days);
        if (data?.daily_xp != null) setDailyXp(data.daily_xp);
        return data;
    };

    const readiness = useMemo(() => computeReadiness(local), [local]);
    const settings = local.settings || DEFAULT_SETTINGS;
    const completedLessonSet = useMemo(
        () => new Set(local.progress?.completed_lesson_ids || []),
        [local.progress?.completed_lesson_ids]
    );
    const deferredLessonSet = useMemo(
        () => new Set(local.progress?.deferred_lesson_ids || []),
        [local.progress?.deferred_lesson_ids]
    );

    const flatSteps: FlatStep[] = useMemo(() => {
        const out: FlatStep[] = [];
        for (const ch of local.chapters) {
            for (const lesson of ch.lessons) {
                out.push({ chapterId: ch.id, chapterTitle: ch.title, lesson });
            }
        }
        return out;
    }, [local.chapters]);

    const exam = local.exam;

    useEffect(() => {
        if (mode !== "exam" || examSecondsLeft == null) return;
        if (examSecondsLeft <= 0) return;
        const t = window.setTimeout(() => setExamSecondsLeft((s) => (s == null ? s : Math.max(0, s - 1))), 1000);
        return () => clearTimeout(t);
    }, [mode, examSecondsLeft]);

    const persistProgress = useCallback(
        async (next: SmartLearningContent) => {
            setSavingProgress(true);
            setError("");
            try {
                const res = await fetch(
                    `/api/ai/smart-learning/progress?session_id=${encodeURIComponent(sessionId)}`,
                    {
                        method: "PATCH",
                        headers: {
                            "Content-Type": "application/json",
                            "X-Session-Id": sessionId,
                        },
                        body: JSON.stringify({
                            username,
                            folder_id: folderId,
                            completed_chapter_ids: next.progress?.completed_chapter_ids || [],
                            completed_lesson_ids: next.progress?.completed_lesson_ids || [],
                            deferred_lesson_ids: next.progress?.deferred_lesson_ids || [],
                            learn_checkpoint: next.progress?.learn_checkpoint ?? null,
                            practice_sessions: next.progress?.practice_sessions || 0,
                            exam_best_score: next.progress?.exam_best_score ?? null,
                            exam_completed_at: next.progress?.exam_completed_at ?? null,
                            readiness: computeReadiness(next),
                            settings: next.settings || DEFAULT_SETTINGS,
                            session_awards: next.session_awards || { lesson_ids: [], exam_runs: [] },
                            deep_session_progress: next.deep_session_progress || {},
                            active_deep_session_id: next.active_deep_session_id ?? null,
                        }),
                    }
                );
                const data = await res.json().catch(() => ({}));
                if (!res.ok) {
                    const detail = formatApiDetail(data.detail) || data.message || "";
                    throw new Error(
                        detail
                            ? `Fortschritt konnte nicht gespeichert werden: ${detail}`
                            : `Fortschritt konnte nicht gespeichert werden (HTTP ${res.status}).`
                    );
                }
                const updated = normalizeSmartLearningContent(data.smart_learning || next, next.title);
                setLocal(updated);
                onContentUpdated?.(updated);
            } catch (e: any) {
                // Keep local progress so learning is not blocked if the network/API hiccups.
                setLocal(next);
                onContentUpdated?.(next);
                setError(e?.message || "Fortschritt speichern fehlgeschlagen.");
            } finally {
                setSavingProgress(false);
            }
        },
        [folderId, onContentUpdated, sessionId, username]
    );

    const pollSmartJob = async (jobId: string): Promise<Record<string, unknown>> => {
        for (let i = 0; i < 120; i++) {
            await new Promise((r) => setTimeout(r, 2000));
            const pr = await fetch(
                `/api/ai/jobs/status/${encodeURIComponent(jobId)}?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sessionId)}`,
                { headers: { "X-Session-Id": sessionId } }
            );
            const pd = await pr.json().catch(() => ({}));
            if (!pr.ok) throw new Error(formatApiDetail(pd.detail) || `HTTP ${pr.status}`);
            if (pd.status === "done") return pd as Record<string, unknown>;
            if (pd.status === "error") throw new Error(formatApiDetail(pd.detail) || "Generierung fehlgeschlagen.");
        }
        throw new Error("Zeitüberschreitung — bitte später in den Dateien nachsehen.");
    };

    const markLessonsDone = async (items: FlatStep[]) => {
        const deferred = new Set(local.progress?.deferred_lesson_ids || []);
        const toMark = items.filter((it) => !deferred.has(it.lesson.id));
        const lessonsDone = new Set(local.progress?.completed_lesson_ids || []);
        for (const it of toMark) {
            lessonsDone.add(it.lesson.id);
            deferred.delete(it.lesson.id);
        }
        const chaptersDone = new Set(local.progress?.completed_chapter_ids || []);
        for (const ch of local.chapters) {
            if (ch.lessons.length > 0 && ch.lessons.every((l) => lessonsDone.has(l.id))) {
                chaptersDone.add(ch.id);
            }
        }
        const awards = normalizeAwards(local.session_awards);
        let xpGained = 0;
        for (const it of toMark) {
            if (!awards.lesson_ids.includes(it.lesson.id)) {
                awards.lesson_ids.push(it.lesson.id);
                await grantXp(25, "lesson");
                xpGained += 25;
            }
        }
        const next: SmartLearningContent = {
            ...local,
            progress: {
                ...local.progress,
                completed_chapter_ids: Array.from(chaptersDone),
                completed_lesson_ids: Array.from(lessonsDone),
                deferred_lesson_ids: Array.from(deferred),
                learn_checkpoint: null,
                practice_sessions: local.progress?.practice_sessions || 0,
                exam_best_score: local.progress?.exam_best_score ?? null,
                exam_completed_at: local.progress?.exam_completed_at ?? null,
            },
            session_awards: awards,
            settings: local.settings || DEFAULT_SETTINGS,
        };
        next.readiness = computeReadiness(next);
        setLocal(next);
        await persistProgress(next);
        return xpGained;
    };

    const clearLearnCheckpoint = async () => {
        if (!local.progress?.learn_checkpoint) return;
        const next: SmartLearningContent = {
            ...local,
            progress: {
                ...local.progress,
                learn_checkpoint: null,
            },
        };
        setLocal(next);
        await persistProgress(next);
    };

    const buildLearnCheckpoint = (): SmartLearningLearnCheckpoint | null => {
        if (mode !== "learn" || teachQueue.length === 0) return null;
        return {
            lesson_ids: teachQueue.map((t) => t.lesson.id),
            teach_idx: teachIdx,
            card_idx: cardIdx,
            learn_phase: learnPhase === "review" ? "assess" : learnPhase,
            assess_lesson_ids: assessQueue.map((a) => a.lesson.id),
            assess_idx: assessIdx,
            hearts,
            saved_at: new Date().toISOString(),
        };
    };

    const goToOverview = async () => {
        stopTeachTts();
        if (mode === "learn") {
            const cp = buildLearnCheckpoint();
            const next: SmartLearningContent = {
                ...local,
                progress: {
                    ...local.progress,
                    completed_chapter_ids: local.progress?.completed_chapter_ids || [],
                    completed_lesson_ids: local.progress?.completed_lesson_ids || [],
                    deferred_lesson_ids: local.progress?.deferred_lesson_ids || [],
                    learn_checkpoint: cp,
                    practice_sessions: local.progress?.practice_sessions || 0,
                    exam_best_score: local.progress?.exam_best_score ?? null,
                    exam_completed_at: local.progress?.exam_completed_at ?? null,
                },
                settings: local.settings || DEFAULT_SETTINGS,
            };
            next.readiness = computeReadiness(next);
            setLocal(next);
            setMode("overview");
            await persistProgress(next);
            return;
        }
        setMode("overview");
    };

    const resumeLearnCheckpoint = () => {
        const cp = local.progress?.learn_checkpoint;
        if (!cp?.lesson_ids?.length) return;
        const byId = new Map(flatSteps.map((s) => [s.lesson.id, s]));
        const queue = cp.lesson_ids.map((id) => byId.get(id)).filter(Boolean) as FlatStep[];
        if (!queue.length) {
            void clearLearnCheckpoint();
            return;
        }
        setTeachQueue(queue);
        setTeachIdx(Math.min(Math.max(0, cp.teach_idx), queue.length - 1));
        setBatchTarget(queue.length);
        setCardIdx(Math.max(0, cp.card_idx || 0));
        setCardFlipped(false);
        setHearts(cp.hearts == null ? HEARTS_MAX : Math.max(0, Math.min(HEARTS_MAX, cp.hearts)));
        setFailOpen(false);
        setCelebrate(null);
        setReviewItem(null);
        setDeferCountByLessonId({});
        setSelected(null);
        setClozeValues([]);
        setClozeSubmitted(false);
        setShortAnswer("");
        setDrawingGrade(null);
        setDrawingBusy(false);
        setTextGrade(null);
        setTextGradeBusy(false);
        const phase = cp.learn_phase || "teach";
        if (phase === "assess" || phase === "review") {
            const assessIds = cp.assess_lesson_ids?.length
                ? cp.assess_lesson_ids
                : queue.map((q) => q.lesson.id);
            const assess = assessIds
                .map((id) => {
                    const step = byId.get(id);
                    return step ? { ...step, check: step.lesson.check } : null;
                })
                .filter(Boolean) as AssessItem[];
            setAssessQueue(assess);
            setAssessIdx(Math.min(Math.max(0, cp.assess_idx || 0), Math.max(0, assess.length - 1)));
            setLearnPhase(assess.length ? "assess" : "teach");
        } else {
            setAssessQueue([]);
            setAssessIdx(0);
            setLearnPhase(phase === "cards" ? "cards" : "teach");
        }
        setMode("learn");
    };

    const contentMode = (): SmartLearningContentMode =>
        settings.learn_content_mode || DEFAULT_SETTINGS.learn_content_mode || "mix";

    const initialLearnPhase = (): "teach" | "cards" =>
        contentMode() === "flashcards" ? "cards" : "teach";

    const beginBatchFrom = (
        startIndex: number,
        opts?: { includeDeferred?: boolean; preferLessonId?: string; contentMode?: SmartLearningContentMode },
    ) => {
        const includeDeferred = opts?.includeDeferred === true;
        const incomplete = flatSteps
            .map((s, i) => ({ s, i }))
            .filter(({ s }) => !completedLessonSet.has(s.lesson.id));
        const primary = incomplete.filter(({ s }) => !deferredLessonSet.has(s.lesson.id));
        const deferredOnly = incomplete.filter(({ s }) => deferredLessonSet.has(s.lesson.id));
        const pool = includeDeferred || primary.length === 0 ? [...primary, ...deferredOnly] : primary;
        const resetLearnInputs = () => {
            setAssessQueue([]);
            setAssessIdx(0);
            setReviewItem(null);
            setDeferCountByLessonId({});
            setCardIdx(0);
            setCardFlipped(false);
            setHearts(HEARTS_MAX);
            setFailOpen(false);
            setCelebrate(null);
            setSelected(null);
            setClozeValues([]);
            setClozeSubmitted(false);
            setShortAnswer("");
            setDrawingGrade(null);
            setDrawingBusy(false);
            setTextGrade(null);
            setTextGradeBusy(false);
            setMode("learn");
        };
        if (pool.length === 0) {
            const fallback = flatSteps.slice(Math.max(0, startIndex), Math.max(0, startIndex) + 1);
            if (fallback.length === 0) return;
            setTeachQueue(fallback);
            setTeachIdx(0);
            setBatchTarget(1);
            setLearnPhase((opts?.contentMode || contentMode()) === "flashcards" ? "cards" : "teach");
            resetLearnInputs();
            return;
        }
        let ordered = pool.map((x) => x.s);
        if (opts?.preferLessonId) {
            const atPref = pool.findIndex(({ s }) => s.lesson.id === opts.preferLessonId);
            if (atPref >= 0) {
                ordered = [...pool.slice(atPref), ...pool.slice(0, atPref)].map((x) => x.s);
            }
        } else {
            const near = pool.find(({ i }) => i >= startIndex);
            if (near) {
                const at = pool.findIndex(({ i }) => i === near.i);
                ordered = [...pool.slice(at), ...pool.slice(0, at)].map((x) => x.s);
            }
        }
        const first = ordered[0];
        const remainingInChapter = ordered.filter((s) => s.chapterId === first.chapterId).length;
        const n = pickBatchSize(settings.question_frequency, remainingInChapter, ordered.length);
        const batch = ordered.slice(0, n);
        setTeachQueue(batch);
        setTeachIdx(0);
        setBatchTarget(batch.length);
        setLearnPhase((opts?.contentMode || contentMode()) === "flashcards" ? "cards" : "teach");
        resetLearnInputs();
        if (local.progress?.learn_checkpoint) {
            void clearLearnCheckpoint();
        }
    };

    const startLearnWithMode = (nextMode: SmartLearningContentMode) => {
        void saveSettingsOnly({ ...settings, learn_content_mode: nextMode });
        const firstPrimary = flatSteps.findIndex(
            (s) => !completedLessonSet.has(s.lesson.id) && !deferredLessonSet.has(s.lesson.id)
        );
        const firstAny = flatSteps.findIndex((s) => !completedLessonSet.has(s.lesson.id));
        beginBatchFrom(firstPrimary >= 0 ? firstPrimary : firstAny >= 0 ? firstAny : 0, {
            includeDeferred: firstPrimary < 0,
            contentMode: nextMode,
        });
    };

    const applyLearnMode = (nextMode: SmartLearningContentMode) => {
        void saveSettingsOnly({ ...settings, learn_content_mode: nextMode });
        setLearnMenuOpen(false);
        if (mode !== "learn") return;
        if (learnPhase === "assess" || learnPhase === "review") return;
        const lesson = teachQueue[teachIdx]?.lesson;
        const cards = lesson ? cardsForLesson(lesson) : [];
        if (nextMode === "flashcards" && cards.length > 0) {
            setLearnPhase("cards");
            setCardIdx(0);
            setCardFlipped(false);
            return;
        }
        if (nextMode === "concepts") {
            setLearnPhase("teach");
        }
    };

    const jumpToVocabCard = (idx: number) => {
        setLearnPhase("cards");
        setCardIdx(Math.max(0, idx));
        setCardFlipped(false);
        setLearnMenuOpen(false);
    };

    const advanceAfterLearnUnit = () => {
        stopTeachTts();
        const mode = contentMode();
        const atEnd = teachIdx + 1 >= teachQueue.length;

        if (learnPhase === "teach") {
            if (mode === "mix" && cardsForLesson(teachQueue[teachIdx].lesson).length > 0) {
                setCardIdx(0);
                setCardFlipped(false);
                setLearnPhase("cards");
                return;
            }
            if (atEnd) {
                enterAssessPhase(teachQueue);
                return;
            }
            setTeachIdx((i) => i + 1);
            return;
        }

        if (learnPhase === "cards") {
            const cards = cardsForLesson(teachQueue[teachIdx]?.lesson);
            if (cardIdx + 1 < cards.length) {
                setCardIdx((i) => i + 1);
                setCardFlipped(false);
                return;
            }
            if (atEnd) {
                enterAssessPhase(teachQueue);
                return;
            }
            setTeachIdx((i) => i + 1);
            setCardIdx(0);
            setCardFlipped(false);
            setLearnPhase(mode === "flashcards" ? "cards" : "teach");
        }
    };

    const canRetreatLearn = (): boolean => {
        if (learnPhase === "review") return true;
        if (learnPhase === "assess") return assessIdx > 0 || teachQueue.length > 0;
        if (learnPhase === "cards") {
            if (cardIdx > 0) return true;
            if (contentMode() === "mix") return true;
            return teachIdx > 0;
        }
        if (learnPhase === "teach") return teachIdx > 0;
        return false;
    };

    const retreatLearnUnit = () => {
        stopTeachTts();
        const mode = contentMode();

        if (learnPhase === "review") {
            setReviewItem(null);
            setLearnPhase("assess");
            resetAssessInputs();
            return;
        }

        if (learnPhase === "assess") {
            if (assessIdx > 0) {
                setAssessIdx((i) => i - 1);
                resetAssessInputs();
                return;
            }
            const lastIdx = Math.max(0, teachQueue.length - 1);
            setTeachIdx(lastIdx);
            const lastLesson = teachQueue[lastIdx]?.lesson;
            const cards = lastLesson ? cardsForLesson(lastLesson) : [];
            if (mode === "flashcards" || (mode === "mix" && cards.length > 0)) {
                setLearnPhase("cards");
                setCardIdx(Math.max(0, cards.length - 1));
                setCardFlipped(false);
            } else {
                setLearnPhase("teach");
            }
            resetAssessInputs();
            return;
        }

        if (learnPhase === "cards") {
            if (cardIdx > 0) {
                setCardIdx((i) => i - 1);
                setCardFlipped(false);
                return;
            }
            if (mode === "mix") {
                setLearnPhase("teach");
                return;
            }
            if (teachIdx > 0) {
                const prev = teachQueue[teachIdx - 1];
                const prevCards = cardsForLesson(prev.lesson);
                setTeachIdx((i) => i - 1);
                setCardIdx(Math.max(0, prevCards.length - 1));
                setCardFlipped(false);
                setLearnPhase("cards");
            }
            return;
        }

        if (learnPhase === "teach" && teachIdx > 0) {
            const prev = teachQueue[teachIdx - 1];
            const prevCards = cardsForLesson(prev.lesson);
            setTeachIdx((i) => i - 1);
            if (mode === "mix" && prevCards.length > 0) {
                setLearnPhase("cards");
                setCardIdx(Math.max(0, prevCards.length - 1));
                setCardFlipped(false);
            } else if (mode === "flashcards") {
                setLearnPhase("cards");
                setCardIdx(Math.max(0, prevCards.length - 1));
                setCardFlipped(false);
            } else {
                setLearnPhase("teach");
            }
        }
    };

    const setDeferredLessonIds = async (ids: string[]) => {
        const done = new Set(local.progress?.completed_lesson_ids || []);
        const unique = Array.from(new Set(ids)).filter((id) => !done.has(id));
        const next: SmartLearningContent = {
            ...local,
            progress: {
                ...local.progress,
                completed_chapter_ids: local.progress?.completed_chapter_ids || [],
                completed_lesson_ids: local.progress?.completed_lesson_ids || [],
                deferred_lesson_ids: unique,
                practice_sessions: local.progress?.practice_sessions || 0,
                exam_best_score: local.progress?.exam_best_score ?? null,
                exam_completed_at: local.progress?.exam_completed_at ?? null,
            },
            settings: local.settings || DEFAULT_SETTINGS,
        };
        next.readiness = computeReadiness(next);
        setLocal(next);
        await persistProgress(next);
    };

    const deferLessonIds = async (lessonIds: string[]) => {
        const current = new Set(local.progress?.deferred_lesson_ids || []);
        for (const id of lessonIds) current.add(id);
        await setDeferredLessonIds(Array.from(current));
    };

    const undeferLessonIds = async (lessonIds: string[]) => {
        const remove = new Set(lessonIds);
        const current = (local.progress?.deferred_lesson_ids || []).filter((id) => !remove.has(id));
        await setDeferredLessonIds(current);
    };

    const cancelDrawingGrade = () => {
        drawingGenRef.current += 1;
        setDrawingBusy(false);
        setDrawingGrade(null);
        setError("");
    };

    const deferCurrentLearnLesson = async () => {
        const current = teachQueue[teachIdx];
        if (!current) return;
        stopTeachTts();
        cancelDrawingGrade();
        setTextGradeBusy(false);
        setTextGrade(null);
        const lessonId = current.lesson.id;
        await deferLessonIds([lessonId]);
        const copy = teachQueue.filter((_, i) => i !== teachIdx);
        const assessCopy = assessQueue.filter((q) => q.lesson.id !== lessonId);
        setAssessQueue(assessCopy);
        setAssessIdx((i) => Math.min(i, Math.max(0, assessCopy.length - 1)));
        if (copy.length === 0) {
            setTeachQueue([]);
            setBatchTarget(0);
            setTeachIdx(0);
            setLearnPhase("teach");
            setMode("overview");
            void clearLearnCheckpoint();
            return;
        }
        const nextIdx = Math.min(teachIdx, copy.length - 1);
        setTeachQueue(copy);
        setTeachIdx(nextIdx);
        setBatchTarget(copy.length);
        setCardIdx(0);
        setCardFlipped(false);
        if (learnPhase === "assess" || learnPhase === "review") {
            if (assessCopy.length === 0) {
                setLearnPhase("assess");
            } else {
                setLearnPhase("assess");
                resetAssessInputs();
            }
            setReviewItem(null);
        } else {
            setLearnPhase(initialLearnPhase());
        }
    };

    const startLearn = () => {
        const firstPrimary = flatSteps.findIndex(
            (s) => !completedLessonSet.has(s.lesson.id) && !deferredLessonSet.has(s.lesson.id)
        );
        const firstAny = flatSteps.findIndex((s) => !completedLessonSet.has(s.lesson.id));
        beginBatchFrom(firstPrimary >= 0 ? firstPrimary : firstAny >= 0 ? firstAny : 0, {
            includeDeferred: firstPrimary < 0,
        });
    };

    const startChapter = (chapterId: string, opts?: { includeDeferred?: boolean; contentMode?: SmartLearningContentMode }) => {
        const idx = flatSteps.findIndex(
            (s) =>
                s.chapterId === chapterId &&
                !completedLessonSet.has(s.lesson.id) &&
                (opts?.includeDeferred || !deferredLessonSet.has(s.lesson.id))
        );
        const fallbackDeferred = flatSteps.findIndex(
            (s) => s.chapterId === chapterId && !completedLessonSet.has(s.lesson.id)
        );
        const fallback = flatSteps.findIndex((s) => s.chapterId === chapterId);
        beginBatchFrom(idx >= 0 ? idx : fallbackDeferred >= 0 ? fallbackDeferred : Math.max(0, fallback), {
            includeDeferred: opts?.includeDeferred || idx < 0,
            contentMode: opts?.contentMode,
        });
    };

    const startLesson = async (lessonId: string) => {
        if (deferredLessonSet.has(lessonId)) {
            await undeferLessonIds([lessonId]);
        }
        const idx = flatSteps.findIndex((s) => s.lesson.id === lessonId);
        beginBatchFrom(Math.max(0, idx), { includeDeferred: true, preferLessonId: lessonId });
    };

    const resetAssessInputs = () => {
        cancelDrawingGrade();
        setSelected(null);
        setClozeValues([]);
        setClozeSubmitted(false);
        setShortAnswer("");
        setTextGrade(null);
        setTextGradeBusy(false);
    };

    const gradeDrawingAnswer = async (
        check: SmartLearningCheck,
        payload: { ink_png_base64?: string; image_base64?: string },
        opts?: { rubricExtra?: string[] }
    ): Promise<DrawingGradeResult> => {
        const gen = ++drawingGenRef.current;
        setDrawingBusy(true);
        setError("");
        try {
            const rubric = [
                ...(check.rubric || []),
                ...(opts?.rubricExtra || []),
            ].filter(Boolean);
            const res = await fetch(
                `/api/ai/smart-learning/grade-drawing?session_id=${encodeURIComponent(sessionId)}`,
                {
                    method: "POST",
                    headers: {
                        "Content-Type": "application/json",
                        "X-Session-Id": sessionId,
                    },
                    body: JSON.stringify({
                        username,
                        folder_id: folderId,
                        prompt: check.prompt,
                        answer: check.answer,
                        rubric,
                        explanation: check.explanation || "",
                        ink_png_base64: payload.ink_png_base64,
                        image_base64: payload.image_base64,
                    }),
                }
            );
            let data: Record<string, unknown> = await res.json().catch(() => ({}));
            if (gen !== drawingGenRef.current) {
                throw new Error("__aborted__");
            }
            if (res.status === 202 && data.job_id) {
                data = await pollSmartJob(String(data.job_id));
            }
            if (gen !== drawingGenRef.current) {
                throw new Error("__aborted__");
            }
            if ((!res.ok && res.status !== 202) && !data.grade) {
                throw new Error(formatApiDetail(data.detail) || `HTTP ${res.status}`);
            }
            const gradeRaw = (data.grade && typeof data.grade === "object" ? data.grade : data) as Record<
                string,
                unknown
            >;
            if (
                gradeRaw.score == null &&
                gradeRaw.correct == null &&
                !String(gradeRaw.feedback || "").trim()
            ) {
                throw new Error(formatApiDetail(data.detail) || "Keine Bewertung erhalten.");
            }
            let score = Math.max(0, Math.min(2, Number(gradeRaw.score) || 0));
            const containsRaw = gradeRaw.contains_answer;
            const containsKnown = containsRaw !== undefined && containsRaw !== null && containsRaw !== "";
            const containsAnswer =
                containsRaw === true ||
                containsRaw === 1 ||
                String(containsRaw || "").toLowerCase() === "true";
            // Backend should already clamp; mirror here so a lone correct=true cannot pass a dog photo.
            if (containsKnown && !containsAnswer) score = 0;
            if (score >= 2 && containsKnown && !containsAnswer) score = 0;
            const passed = score >= 2;
            const result: DrawingGradeResult = {
                correct: passed,
                score,
                feedback:
                    String(gradeRaw.feedback || "").trim() ||
                    (passed
                        ? "Passt."
                        : containsKnown && !containsAnswer
                          ? "Das Bild enthält keine erkennbare Antwort zur Aufgabe."
                          : "Noch nicht ausreichend."),
                matched_rubric: Array.isArray(gradeRaw.matched_rubric)
                    ? gradeRaw.matched_rubric.map((x) => String(x))
                    : [],
            };
            if (gen !== drawingGenRef.current) {
                throw new Error("__aborted__");
            }
            setDrawingGrade(result);
            return result;
        } catch (err) {
            if (err instanceof Error && err.message === "__aborted__") {
                throw err;
            }
            const msg = err instanceof Error ? err.message : "Auswertung fehlgeschlagen.";
            if (gen === drawingGenRef.current) {
                setError(`${msg} Du kannst überspringen oder erneut versuchen.`);
            }
            throw err;
        } finally {
            if (gen === drawingGenRef.current) {
                setDrawingBusy(false);
            }
        }
    };

    const gradeTextAnswer = async (
        check: SmartLearningCheck,
        given: string
    ): Promise<DrawingGradeResult> => {
        setTextGradeBusy(true);
        setError("");
        try {
            const res = await fetch(
                `/api/ai/smart-learning/grade-text?session_id=${encodeURIComponent(sessionId)}`,
                {
                    method: "POST",
                    headers: {
                        "Content-Type": "application/json",
                        "X-Session-Id": sessionId,
                    },
                    body: JSON.stringify({
                        username,
                        folder_id: folderId,
                        prompt: check.prompt,
                        answer: check.answer,
                        given,
                        accepted_answers: check.accepted_answers || [],
                        keywords: check.blanks || [],
                        explanation: check.explanation || "",
                    }),
                }
            );
            let data: Record<string, unknown> = await res.json().catch(() => ({}));
            if (res.status === 202 && data.job_id) {
                data = await pollSmartJob(String(data.job_id));
            }
            if ((!res.ok && res.status !== 202) && !data.grade) {
                throw new Error(formatApiDetail(data.detail) || `HTTP ${res.status}`);
            }
            const gradeRaw = (data.grade && typeof data.grade === "object" ? data.grade : data) as Record<
                string,
                unknown
            >;
            if (
                gradeRaw.score == null &&
                gradeRaw.correct == null &&
                !String(gradeRaw.feedback || "").trim()
            ) {
                throw new Error(formatApiDetail(data.detail) || "Keine Bewertung erhalten.");
            }
            const score = Math.max(0, Math.min(2, Number(gradeRaw.score) || 0));
            const result: DrawingGradeResult = {
                correct: score >= 2 || gradeRaw.correct === true,
                score,
                feedback:
                    String(gradeRaw.feedback || "").trim() ||
                    (score >= 2 ? "Passt." : "Noch nicht ausreichend."),
            };
            setTextGrade(result);
            return result;
        } catch (err) {
            const msg = err instanceof Error ? err.message : "Auswertung fehlgeschlagen.";
            setError(`${msg} Bewertung lokal fortgesetzt.`);
            throw err;
        } finally {
            setTextGradeBusy(false);
        }
    };

    const evaluateShortAnswer = async (
        check: SmartLearningCheck,
        given: string
    ): Promise<{ ok: boolean; usedAi: boolean }> => {
        const verdict = classifyShortAnswerVerdict(
            check.answer,
            given,
            check.accepted_answers,
            check.blanks
        );
        if (verdict === "correct") {
            setTextGrade(null);
            return { ok: true, usedAi: false };
        }
        if (verdict === "wrong") {
            setTextGrade(null);
            return { ok: false, usedAi: false };
        }
        try {
            const grade = await gradeTextAnswer(check, given);
            return { ok: grade.score >= 2 || grade.correct, usedAi: true };
        } catch {
            setTextGrade({
                correct: false,
                score: 0,
                feedback: "KI-Prüfung fehlgeschlagen — als falsch gewertet.",
            });
            return { ok: false, usedAi: true };
        }
    };

    const stopTeachTts = () => {
        if (ttsAudioRef.current) {
            ttsAudioRef.current.pause();
            ttsAudioRef.current = null;
        }
        if (ttsUrlRef.current) {
            try {
                URL.revokeObjectURL(ttsUrlRef.current);
            } catch {
                /* ignore */
            }
            ttsUrlRef.current = null;
        }
        setTtsBusy(false);
        setTtsPlaying(false);
    };

    const playTeachTts = async (markdown: string) => {
        if (ttsBusy) return;
        const text = plainTextForTts(markdown);
        if (!text) {
            setError("Kein Text zum Vorlesen.");
            return;
        }
        stopTeachTts();
        setTtsBusy(true);
        setError("");
        try {
            const res = await fetch(`/api/ai/tts-preview?session_id=${encodeURIComponent(sessionId)}`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                    "X-Session-Id": sessionId,
                },
                body: JSON.stringify({
                    username,
                    voice: learnVoice || "charon",
                    text: text.slice(0, 3800),
                }),
            });
            if (!res.ok) {
                let msg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    msg = formatApiDetail(err.detail) || msg;
                } catch {
                    /* ignore */
                }
                throw new Error(msg);
            }
            const blob = await res.blob();
            const url = URL.createObjectURL(blob);
            ttsUrlRef.current = url;
            const audio = new Audio(url);
            ttsAudioRef.current = audio;
            audio.onended = () => {
                setTtsPlaying(false);
                setTtsBusy(false);
            };
            audio.onerror = () => {
                setTtsPlaying(false);
                setTtsBusy(false);
                setError("Audio konnte nicht abgespielt werden.");
            };
            setTtsPlaying(true);
            await audio.play();
        } catch (e: any) {
            setError(e?.message || "Vorlesen fehlgeschlagen.");
            setTtsPlaying(false);
        } finally {
            setTtsBusy(false);
        }
    };

    useEffect(() => {
        return () => {
            if (ttsAudioRef.current) ttsAudioRef.current.pause();
            if (ttsUrlRef.current) {
                try {
                    URL.revokeObjectURL(ttsUrlRef.current);
                } catch {
                    /* ignore */
                }
            }
        };
    }, []);

    const enterAssessPhase = (batch: FlatStep[]) => {
        stopTeachTts();
        const items: AssessItem[] = batch.map((b) => ({ ...b, check: b.lesson.check }));
        shuffleInPlace(items);
        setAssessQueue(items);
        setAssessIdx(0);
        setReviewItem(null);
        setDeferCountByLessonId({});
        setFailCounts({});
        setLearnPhase("assess");
        resetAssessInputs();
        setHearts(HEARTS_MAX);
    };

    const activeDeepSession = useMemo(() => {
        const sessions = local.deep_sessions || [];
        const aid = local.active_deep_session_id;
        if (aid) {
            const found = sessions.find((s) => s.id === aid);
            if (found) return found;
        }
        return sessions.length ? sessions[sessions.length - 1] : null;
    }, [local.active_deep_session_id, local.deep_sessions]);

    const resetDeepExerciseInputs = () => {
        setDeepSelected(null);
        setDeepCloze([]);
        setDeepClozeDone(false);
        setDeepShort("");
        setDeepCardIdx(0);
        setDeepCardFlipped(false);
        setDrawingGrade(null);
        setDrawingBusy(false);
        setTextGrade(null);
        setTextGradeBusy(false);
    };

    const startDeepSession = (session: DeepLearningSession) => {
        const prog = local.deep_session_progress?.[session.id];
        const done = new Set(prog?.completed_step_ids || []);
        let idx = session.steps.findIndex((s) => !done.has(s.id));
        if (idx < 0) idx = 0;
        setDeepStepIdx(idx);
        const note = prog?.notes?.[session.steps[idx]?.id || ""] || "";
        setDeepNoteDraft(note);
        resetDeepExerciseInputs();
        setMode("deep");
    };

    const incompleteLessonIds = useMemo(
        () => flatSteps.filter((s) => !completedLessonSet.has(s.lesson.id)).map((s) => s.lesson.id),
        [flatSteps, completedLessonSet]
    );

    const generateDeepSession = async (minutes?: DeepBudgetMinutes) => {
        const budget = minutes || deepBudget;
        setDeepBudget(budget);
        setDeepBusy(true);
        setError("");
        try {
            const picked =
                deepScopeMode === "pick"
                    ? deepLessonIds
                    : incompleteLessonIds.length > 0
                      ? incompleteLessonIds
                      : flatSteps.map((s) => s.lesson.id);
            if (deepScopeMode === "pick" && picked.length === 0) {
                throw new Error("Bitte mindestens eine Lektion auswählen.");
            }
            const focusText =
                deepFocus.trim() ||
                (deepScopeMode === "open"
                    ? incompleteLessonIds.length > 0
                        ? "Offene Lektionen vertiefen"
                        : "Wiederholung des Lernpfads"
                    : "Ausgewählte Lektionen vertiefen");
            const res = await fetch(
                `/api/ai/smart-learning/deep-session?session_id=${encodeURIComponent(sessionId)}`,
                {
                    method: "POST",
                    headers: {
                        "Content-Type": "application/json",
                        "X-Session-Id": sessionId,
                    },
                    body: JSON.stringify({
                        username,
                        folder_id: folderId,
                        target_minutes: budget,
                        focus: focusText,
                        lesson_ids: picked,
                        prefer_incomplete: deepScopeMode === "open",
                    }),
                }
            );
            let data: Record<string, unknown> = await res.json().catch(() => ({}));
            if (res.status === 202 && data.job_id) {
                data = await pollSmartJob(String(data.job_id));
            }
            if (!res.ok && !data.smart_learning && !data.deep_session) {
                throw new Error(formatApiDetail(data.detail) || `HTTP ${res.status}`);
            }
            const journeySource =
                data.smart_learning && typeof data.smart_learning === "object"
                    ? data.smart_learning
                    : data.deep_session && typeof data.deep_session === "object"
                      ? {
                            ...local,
                            deep_sessions: [...(local.deep_sessions || []), data.deep_session],
                            active_deep_session_id: (data.deep_session as { id?: string }).id,
                        }
                      : data;
            const updated = normalizeSmartLearningContent(journeySource, local.title);
            setLocal(updated);
            onContentUpdated?.(updated);
            const sessions = updated.deep_sessions || [];
            const sid = updated.active_deep_session_id || sessions[sessions.length - 1]?.id;
            const session = sessions.find((s) => s.id === sid) || sessions[sessions.length - 1];
            if (session) startDeepSession(session);
            else setError("Deep Session erzeugt, aber leer — bitte nochmal versuchen.");
        } catch (e: any) {
            setError(e?.message || "Tiefes Lernen fehlgeschlagen.");
        } finally {
            setDeepBusy(false);
        }
    };

    useEffect(() => {
        if (deepAutoStartedRef.current) return;
        let minutes: DeepBudgetMinutes | null = autoStartDeepMinutes || null;
        if (!minutes && typeof window !== "undefined") {
            const raw = sessionStorage.getItem("blop_smart_deep_minutes");
            const n = Number(raw);
            if (DEEP_BUDGETS.includes(n as DeepBudgetMinutes)) {
                minutes = n as DeepBudgetMinutes;
                sessionStorage.removeItem("blop_smart_deep_minutes");
            }
        }
        if (!minutes) return;
        deepAutoStartedRef.current = true;
        void generateDeepSession(minutes);
        // eslint-disable-next-line react-hooks/exhaustive-deps -- one-shot after open
    }, [autoStartDeepMinutes]);

    const persistDeepStep = async (sessionIdKey: string, stepId: string, noteText?: string) => {
        const prevEntry = local.deep_session_progress?.[sessionIdKey] || { completed_step_ids: [], notes: {} };
        const completed = Array.from(new Set([...(prevEntry.completed_step_ids || []), stepId]));
        const notes = { ...(prevEntry.notes || {}) };
        if (noteText != null) notes[stepId] = noteText;
        const next: SmartLearningContent = {
            ...local,
            active_deep_session_id: sessionIdKey,
            deep_session_progress: {
                ...(local.deep_session_progress || {}),
                [sessionIdKey]: {
                    ...prevEntry,
                    completed_step_ids: completed,
                    notes,
                },
            },
        };
        setLocal(next);
        await persistProgress(next);
    };

    const startIdkReview = (item: AssessItem) => {
        stopTeachTts();
        cancelDrawingGrade();
        setReviewItem(item);
        setLearnPhase("review");
        resetAssessInputs();
    };

    const finishIdkReviewAndDefer = () => {
        stopTeachTts();
        if (!reviewItem) {
            setLearnPhase("assess");
            return;
        }
        const lessonId = reviewItem.lesson.id;
        const prevCount = deferCountByLessonId[lessonId] || 0;
        const nextCount = prevCount + 1;
        setDeferCountByLessonId((m) => ({ ...m, [lessonId]: nextCount }));
        void deferLessonIds([lessonId]);

        let removeAt = assessIdx;
        if (removeAt < 0 || removeAt >= assessQueue.length || assessQueue[removeAt]?.lesson.id !== lessonId) {
            removeAt = assessQueue.findIndex((q) => q.lesson.id === lessonId);
        }
        if (removeAt < 0) {
            setReviewItem(null);
            resetAssessInputs();
            setLearnPhase("assess");
            return;
        }
        const copy = [...assessQueue];
        const [moved] = copy.splice(removeAt, 1);
        if (moved && nextCount <= MAX_DEFER_PER_LESSON) {
            copy.push(moved);
        } else {
            // Permanently skip this batch — keep lesson deferred for later path
            setTeachQueue((q) => {
                const nextQ = q.filter((s) => s.lesson.id !== lessonId);
                setBatchTarget(nextQ.length);
                return nextQ;
            });
        }
        setAssessQueue(copy);
        setAssessIdx(copy.length === 0 ? 0 : Math.min(removeAt, copy.length - 1));
        setReviewItem(null);
        resetAssessInputs();
        setLearnPhase("assess");
    };

    const openExamPicker = () => {
        setExamPreset(settings.exam_preset || "standard");
        setMode("exam_picker");
    };

    const startExamWithPreset = async (preset: SmartLearningExamPreset, preferRegen: boolean) => {
        setExamPreset(preset);
        const nextSettings = { ...(local.settings || DEFAULT_SETTINGS), exam_preset: preset };
        let journey: SmartLearningContent = { ...local, settings: nextSettings };
        setLocal(journey);
        void persistProgress(journey);

        let built = buildExamForPreset(journey.exam, journey.chapters, preset);
        const need = EXAM_PRESETS[preset].targetQ;
        if (preferRegen || built.questions.length < Math.min(need, 10)) {
            setExamRegenBusy(true);
            try {
                const res = await fetch(
                    `/api/ai/smart-learning/exam?session_id=${encodeURIComponent(sessionId)}`,
                    {
                        method: "POST",
                        headers: {
                            "Content-Type": "application/json",
                            "X-Session-Id": sessionId,
                        },
                        body: JSON.stringify({
                            username,
                            folder_id: folderId,
                            exam_preset: preset,
                            difficulty: nextSettings.difficulty,
                            custom_prompt: nextSettings.custom_prompt,
                        }),
                    }
                );
                let data: Record<string, unknown> = await res.json().catch(() => ({}));
                if (res.status === 202 && data.job_id) {
                    data = await pollSmartJob(String(data.job_id));
                }
                if (res.ok || data.smart_learning || data.exam) {
                    const updated = normalizeSmartLearningContent(data.smart_learning || data, journey.title);
                    journey = updated;
                    setLocal(updated);
                    onContentUpdated?.(updated);
                    built = buildExamForPreset(updated.exam, updated.chapters, preset);
                }
            } catch {
                /* use local pad */
            } finally {
                setExamRegenBusy(false);
            }
        }

        if (!built.questions.length) {
            setError("Keine Klausurfragen verfügbar.");
            setMode("overview");
            return;
        }
        setActiveExam(built);
        setExamOrder(built.questions.map((_, i) => i));
        setExamIndex(0);
        setExamSelected(null);
        setExamCloze([]);
        setExamClozeDone(false);
        setExamShort("");
        setExamAnswers({});
        setLastExamScore(null);
        setReadinessBeforeExam(computeReadiness(journey));
        examFinishingRef.current = false;
        setExamSecondsLeft(built.time_limit_sec ?? EXAM_PRESETS[preset].timeSec);
        setMode("exam");
    };

    const finishExam = useCallback(
        async (
            answers: Record<number, { correct: boolean; given: string; earned?: number; max?: number }>
        ) => {
            const currentExam = activeExam;
            if (!currentExam || examFinishingRef.current) return;
            examFinishingRef.current = true;
            let earned = 0;
            let maxPts = 0;
            currentExam.questions.forEach((q, i) => {
                const maxQ = examQuestionPoints(q);
                maxPts += maxQ;
                const row = answers[i];
                if (!row) return;
                if (typeof row.earned === "number" && Number.isFinite(row.earned)) {
                    earned += Math.max(0, Math.min(maxQ, row.earned));
                } else if (row.correct) {
                    earned += maxQ;
                }
            });
            if (maxPts <= 0) maxPts = examTotalPoints(currentExam) || currentExam.questions.length || 1;
            const score = clampReadiness((100 * earned) / maxPts);
            setLastExamScore(score);
            const prevBest = local.progress?.exam_best_score;
            const best = prevBest == null ? score : Math.max(prevBest, score);
            const awards = normalizeAwards(local.session_awards);
            const runKey = `exam-${new Date().toISOString().slice(0, 10)}-${examPreset}`;
            let awarded = false;
            if (!awards.exam_runs.includes(runKey)) {
                awards.exam_runs.push(runKey);
                awarded = true;
                await grantXp(50, "exam");
            }
            const next: SmartLearningContent = {
                ...local,
                progress: {
                    ...local.progress,
                    completed_chapter_ids: local.progress?.completed_chapter_ids || [],
                    completed_lesson_ids: local.progress?.completed_lesson_ids || [],
                    practice_sessions: (local.progress?.practice_sessions || 0) + 1,
                    exam_best_score: best,
                    exam_completed_at: new Date().toISOString(),
                },
                session_awards: awards,
                settings: { ...(local.settings || DEFAULT_SETTINGS), exam_preset: examPreset },
            };
            next.readiness = computeReadiness(next);
            setLocal(next);
            setMode("exam_result");
            setExamSecondsLeft(null);
            await persistProgress(next);
            if (!awarded) {
                /* XP already granted earlier today for this preset */
            }
        },
        [activeExam, examPreset, local, persistProgress]
    );

    useEffect(() => {
        if (mode === "exam" && examSecondsLeft === 0) {
            void finishExam(examAnswers);
        }
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [examSecondsLeft, mode]);

    const saveSettingsOnly = async (nextSettings: SmartLearningSettings) => {
        const next = { ...local, settings: nextSettings };
        setLocal(next);
        await persistProgress(next);
    };

    const regenerateWithSettings = async (nextSettings: SmartLearningSettings) => {
        setCustomizeBusy(true);
        setError("");
        try {
            await saveSettingsOnly(nextSettings);
            const res = await fetch(`/api/ai/smart-learning?session_id=${encodeURIComponent(sessionId)}`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                    "X-Session-Id": sessionId,
                },
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    focus: nextSettings.custom_prompt || undefined,
                    custom_prompt: nextSettings.custom_prompt || undefined,
                    difficulty: nextSettings.difficulty,
                    question_frequency: nextSettings.question_frequency,
                    focus_mode: nextSettings.focus_mode,
                    exam_preset: nextSettings.exam_preset || "standard",
                }),
            });
            let data: Record<string, unknown> = await res.json().catch(() => ({}));
            if (res.status === 202 && data.job_id) {
                data = await pollSmartJob(String(data.job_id));
            } else if (!res.ok) {
                throw new Error(formatApiDetail(data.detail) || "Lernpfad konnte nicht angepasst werden.");
            }
            const updated = normalizeSmartLearningContent(
                data.smart_learning || (data.file as any)?.content || data,
                local.title
            );
            updated.settings = { ...updated.settings, ...nextSettings };
            setLocal(updated);
            onContentUpdated?.(updated);
            setCustomizeOpen(false);
        } catch (e: any) {
            setError(e?.message || "Anpassung fehlgeschlagen.");
        } finally {
            setCustomizeBusy(false);
        }
    };

    const chapters = local.chapters;

    const renderMcOptions = (
        check: { options: string[]; answer: string },
        selectedOpt: string | null,
        onPick: (opt: string) => void
    ) => {
        const revealed = selectedOpt != null;
        return (
            <div className="space-y-2.5">
                {check.options.map((opt, i) => {
                    const isSel = selectedOpt === opt;
                    const isOk = opt === check.answer;
                    let styles = "border-[#4A4A4A] hover:bg-[#363636] text-gray-200 min-h-[48px]";
                    if (revealed) {
                        styles = "border-[#3E3E3E] opacity-60 min-h-[48px]";
                        if (isOk) styles = "border-green-500/50 bg-green-500/10 text-green-300 opacity-100 min-h-[48px]";
                        if (isSel && !isOk) styles = "border-red-500/50 bg-red-500/10 text-red-300 opacity-100 min-h-[48px]";
                    }
                    return (
                        <button
                            key={i}
                            type="button"
                            disabled={revealed}
                            onClick={() => onPick(opt)}
                            className={`w-full text-left px-4 py-3.5 rounded-xl border transition-colors ${styles}`}
                        >
                            <span className="flex items-center justify-between gap-3">
                                <MathMarkdown compact className="flex-1 text-left [&_p]:my-0">
                                    {opt}
                                </MathMarkdown>
                                {revealed && isOk ? <CheckCircle2 size={18} className="shrink-0 text-green-400" /> : null}
                                {revealed && isSel && !isOk ? <XCircle size={18} className="shrink-0 text-red-400" /> : null}
                            </span>
                        </button>
                    );
                })}
            </div>
        );
    };

    const spendHeart = () => {
        setHearts((h) => {
            const n = h - 1;
            if (n <= 0) setFailOpen(true);
            return Math.max(0, n);
        });
    };

    const currentLearnStep = teachQueue[teachIdx];
    const currentLearnCards = currentLearnStep ? cardsForLesson(currentLearnStep.lesson) : [];
    const currentChapter = currentLearnStep
        ? local.chapters.find((ch) => ch.id === currentLearnStep.chapterId)
        : undefined;

    const learnModeButtons = (
        <div className="flex flex-wrap gap-1.5">
            {(
                [
                    ["concepts", "Nur Zusammenhang"],
                    ["flashcards", "Nur Karteikarten"],
                    ["mix", "Zusammenhang + Karten"],
                ] as const
            ).map(([k, label]) => (
                <button
                    key={k}
                    type="button"
                    onClick={() => applyLearnMode(k)}
                    className={`px-2.5 py-1.5 rounded-lg text-[11px] border ${
                        contentMode() === k
                            ? "bg-[#5B9DFF] text-white border-[#5B9DFF]"
                            : "border-[#3E3E3E] text-gray-300 hover:bg-[#243044]"
                    }`}
                >
                    {label}
                </button>
            ))}
        </div>
    );

    const vocabChips = (cards: SmartLearningFlashcard[], activeIdx?: number) =>
        cards.length ? (
            <div className="flex flex-wrap gap-1.5">
                {cards.map((card, i) => (
                    <button
                        key={`${card.front}-${i}`}
                        type="button"
                        onClick={() => jumpToVocabCard(i)}
                        className={`max-w-full truncate px-2.5 py-1.5 rounded-lg text-[11px] border ${
                            activeIdx === i
                                ? "bg-[#5B9DFF]/20 border-[#5B9DFF]/50 text-[#E8F1FF]"
                                : "border-[#333333] text-gray-300 hover:bg-[#243044] hover:text-white"
                        }`}
                        title={card.front}
                    >
                        {card.front}
                    </button>
                ))}
            </div>
        ) : null;

    const keyPointChips = (points: string[]) =>
        points.length ? (
            <div className="flex flex-wrap gap-1.5">
                {points.map((point) => (
                    <button
                        key={point}
                        type="button"
                        onClick={() => setHighlightKeyPoint((cur) => (cur === point ? null : point))}
                        className={`max-w-full text-left px-2.5 py-1.5 rounded-lg text-[11px] border ${
                            highlightKeyPoint === point
                                ? "bg-amber-500/15 border-amber-400/40 text-amber-100"
                                : "border-[#333333] text-gray-300 hover:bg-[#243044] hover:text-white"
                        }`}
                    >
                        {point}
                    </button>
                ))}
            </div>
        ) : null;

    const hudBar = (
        <div className="space-y-2">
            <div className="flex items-center justify-between gap-3 text-xs text-gray-400">
                <button
                    type="button"
                    onClick={() => void goToOverview()}
                    className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg border border-[#333333] text-gray-200 hover:bg-[#243044] hover:text-white font-medium"
                >
                    <ChevronLeft size={14} />
                    Zur Übersicht
                </button>
                <div className="flex items-center gap-2">
                    <button
                        type="button"
                        onClick={() => setLearnMenuOpen((v) => !v)}
                        className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg border border-[#5B9DFF]/30 text-[#9EC5FF] hover:bg-[#5B9DFF]/10 font-medium"
                    >
                        Lernmenü
                        <ChevronDown size={12} />
                    </button>
                    <span className="inline-flex items-center gap-0.5 text-red-400">
                        {Array.from({ length: HEARTS_MAX }).map((_, i) => (
                            <Heart key={i} size={14} className={i < hearts ? "fill-red-400" : "opacity-25"} />
                        ))}
                    </span>
                    <span className="inline-flex items-center gap-1 text-[#9EC5FF]">
                        <Sparkles size={12} /> {hudXp}
                    </span>
                    <span className="inline-flex items-center gap-1 text-amber-200">
                        <Flame size={12} /> {hudStreak}
                    </span>
                </div>
            </div>
            {learnMenuOpen ? (
                <div className="rounded-xl border border-[#333333] bg-[#1A1A1A] p-3 space-y-2.5">
                    <p className="text-[11px] text-gray-500">
                        Lernmodus für diese Sitzung. „Nur Zusammenhang“ zeigt das Lehrbuch ohne Karteninhalt.
                    </p>
                    {learnModeButtons}
                    {learnPhase === "teach" || learnPhase === "cards" ? (
                        <div className="flex flex-wrap gap-1.5">
                            <button
                                type="button"
                                onClick={() => {
                                    setLearnPhase("teach");
                                    setLearnMenuOpen(false);
                                }}
                                className="px-2.5 py-1.5 rounded-lg text-[11px] border border-[#3E3E3E] text-gray-300 hover:bg-[#243044]"
                            >
                                Lehrbuch öffnen
                            </button>
                            <button
                                type="button"
                                disabled={currentLearnCards.length === 0}
                                onClick={() => jumpToVocabCard(cardIdx)}
                                className="px-2.5 py-1.5 rounded-lg text-[11px] border border-[#3E3E3E] text-gray-300 hover:bg-[#243044] disabled:opacity-40"
                            >
                                Karteikarten öffnen
                            </button>
                        </div>
                    ) : null}
                    {currentLearnCards.length ? (
                        <div className="space-y-1">
                            <p className="text-[11px] text-gray-500">Einzelne Begriffe antippen</p>
                            {vocabChips(currentLearnCards, learnPhase === "cards" ? cardIdx : undefined)}
                        </div>
                    ) : null}
                </div>
            ) : null}
        </div>
    );

    const BatchProgress = ({ phaseLabel }: { phaseLabel: string }) => {
        const teachDone = learnPhase === "assess" || learnPhase === "review" ? batchTarget : teachIdx;
        const phaseTitle =
            learnPhase === "teach"
                ? "Lehrbuch"
                : learnPhase === "cards"
                  ? "Karteikarten"
                  : learnPhase === "review"
                    ? "Nochmal"
                    : "Wissenstest";
        return (
            <div className="space-y-2">
                <div className="flex items-center justify-between text-xs text-gray-500">
                    <span>
                        {phaseLabel} · Themen-Sammlung{" "}
                        {Math.min(
                            teachDone + (learnPhase === "teach" || learnPhase === "cards" ? 1 : 0),
                            batchTarget
                        )}
                        /{batchTarget}
                    </span>
                    <span className="text-[#9EC5FF]">{phaseTitle}</span>
                </div>
                <div className="relative h-1.5 rounded-full bg-[#202020] border border-[#3E3E3E]">
                    <div
                        className="h-full bg-[#5B9DFF] transition-all rounded-full"
                        style={{
                            width: `${
                                learnPhase === "teach"
                                    ? (teachIdx / Math.max(batchTarget, 1)) * 70
                                    : 70 + (assessIdx / Math.max(assessQueue.length, 1)) * 30
                            }%`,
                        }}
                    />
                    <div className="absolute inset-0 flex justify-between px-0.5 pointer-events-none">
                        {Array.from({ length: Math.max(batchTarget, 1) }).map((_, i) => (
                            <span
                                key={i}
                                className={`mt-[-2px] h-2.5 w-2.5 rounded-full border ${
                                    i < teachDone ? "bg-[#5B9DFF] border-[#5B9DFF]" : "bg-[#1A1A1A] border-[#3E3E3E]"
                                }`}
                            />
                        ))}
                    </div>
                </div>
            </div>
        );
    };

    /* ——— Learn: review after „Ich weiß nicht“ ——— */
    if (mode === "learn" && learnPhase === "review" && reviewItem) {
        return (
            <div className="w-full max-w-3xl mx-auto space-y-5 pb-8">
                {hudBar}
                <BatchProgress phaseLabel={reviewItem.chapterTitle} />
                <div className="rounded-2xl border border-amber-500/30 bg-[#1A1F2A] p-6 sm:p-7 space-y-5 shadow-lg">
                    <div className="flex items-center gap-2">
                        <span className="inline-flex items-center gap-1.5 text-[11px] uppercase tracking-widest text-amber-300 font-semibold">
                            <BookOpen size={12} /> Nochmal erklären
                        </span>
                        <span className="text-[11px] text-gray-500">Frage kommt danach wieder</span>
                    </div>
                    <MathMarkdown className="text-white prose prose-invert prose-blop max-w-none leading-relaxed prose-p:my-3 prose-li:my-1">
                        {reviewItem.lesson.teach}
                    </MathMarkdown>
                    {reviewItem.check.explanation ? (
                        <div className="text-sm text-gray-300 border border-[#333333] rounded-xl px-4 py-3 bg-[#1A1A1A]">
                            <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Tipp zur Frage</p>
                            <MathMarkdown compact>{reviewItem.check.explanation}</MathMarkdown>
                        </div>
                    ) : null}
                    <div className="flex flex-wrap items-center gap-2">
                        <button
                            type="button"
                            onClick={() => retreatLearnUnit()}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] font-medium min-h-[48px]"
                        >
                            <ChevronLeft size={16} />
                            Zurück zur Frage
                        </button>
                        <select
                            value={learnVoice}
                            onChange={(e) => setLearnVoice(e.target.value)}
                            className="rounded-xl border border-[#333333] bg-[#181818] px-3 py-2.5 text-xs text-gray-300 focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40 min-h-[48px]"
                            aria-label="Vorlese-Stimme"
                        >
                            {LEARN_VOICES.map((v) => (
                                <option key={v.id} value={v.id}>
                                    {v.label}
                                </option>
                            ))}
                        </select>
                        <button
                            type="button"
                            disabled={ttsBusy && !ttsPlaying}
                            onClick={() => {
                                if (ttsPlaying) stopTeachTts();
                                else void playTeachTts(reviewItem.lesson.teach);
                            }}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#5B9DFF]/35 text-[#9EC5FF] hover:bg-[#5B9DFF]/10 font-medium min-h-[48px] disabled:opacity-50"
                        >
                            {ttsBusy && !ttsPlaying ? (
                                <Loader2 size={16} className="animate-spin" />
                            ) : ttsPlaying ? (
                                <Pause size={16} />
                            ) : (
                                <Volume2 size={16} />
                            )}
                            {ttsPlaying ? "Stoppen" : "Vorlesen"}
                        </button>
                        <button
                            type="button"
                            onClick={finishIdkReviewAndDefer}
                            className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white font-semibold min-h-[48px]"
                        >
                            Später nochmal fragen
                            <ChevronRight size={18} />
                        </button>
                    </div>
                </div>
            </div>
        );
    }

    /* ——— Learn: teach batch ——— */
    if (mode === "learn" && learnPhase === "teach" && teachQueue[teachIdx]) {
        const current = teachQueue[teachIdx];
        const remainingAfter = Math.max(0, batchTarget - teachIdx - 1);
        return (
            <div className="w-full max-w-3xl mx-auto space-y-5 pb-8">
                {hudBar}
                <BatchProgress phaseLabel={current.chapterTitle} />
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 sm:p-8 space-y-5 shadow-lg">
                    <div className="flex flex-wrap items-center gap-2 justify-between">
                        <div className="flex items-center gap-2">
                            <span className="inline-flex items-center gap-1.5 text-[11px] uppercase tracking-widest text-[#5B9DFF] font-semibold">
                                <BookOpen size={12} /> Lehrkapitel
                            </span>
                            <span className="text-[11px] text-gray-500">
                                Lektion {teachIdx + 1}/{batchTarget}
                            </span>
                        </div>
                        <p className="text-[11px] text-gray-500">
                            {remainingAfter > 0
                                ? `Noch ${remainingAfter} Thema${remainingAfter === 1 ? "" : "en"}, danach Wissenstest`
                                : batchTarget > 1
                                  ? "Letztes Thema — danach Wissenstest"
                                  : "Danach kurzer Wissenstest"}
                        </p>
                    </div>
                    {currentChapter?.key_points?.length ? (
                        <div className="space-y-1.5">
                            <p className="text-[11px] uppercase tracking-wide text-gray-500">Zusammenhang</p>
                            {keyPointChips(currentChapter.key_points)}
                            {highlightKeyPoint ? (
                                <p className="text-sm text-amber-100/90 rounded-lg border border-amber-500/25 bg-amber-500/10 px-3 py-2">
                                    {highlightKeyPoint}
                                </p>
                            ) : (
                                <p className="text-[11px] text-gray-500">Einen Kernpunkt antippen, um ihn hervorzuheben.</p>
                            )}
                        </div>
                    ) : null}
                    {cardsForLesson(current.lesson).length ? (
                        <div className="space-y-1.5">
                            <p className="text-[11px] uppercase tracking-wide text-gray-500">Begriffe dieser Lektion</p>
                            {vocabChips(cardsForLesson(current.lesson))}
                        </div>
                    ) : null}
                    <MathMarkdown className="text-white prose prose-invert prose-blop max-w-none leading-relaxed prose-p:my-3 prose-li:my-1 prose-headings:text-white">
                        {current.lesson.teach}
                    </MathMarkdown>
                    <div className="flex flex-wrap items-center gap-2">
                        <button
                            type="button"
                            disabled={!canRetreatLearn()}
                            onClick={() => retreatLearnUnit()}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] font-medium min-h-[48px] disabled:opacity-40"
                        >
                            <ChevronLeft size={16} />
                            Zurück
                        </button>
                        <select
                            value={learnVoice}
                            onChange={(e) => setLearnVoice(e.target.value)}
                            className="rounded-xl border border-[#333333] bg-[#181818] px-3 py-2.5 text-xs text-gray-300 focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40 min-h-[48px]"
                            aria-label="Vorlese-Stimme"
                        >
                            {LEARN_VOICES.map((v) => (
                                <option key={v.id} value={v.id}>
                                    {v.label}
                                </option>
                            ))}
                        </select>
                        <button
                            type="button"
                            disabled={ttsBusy && !ttsPlaying}
                            onClick={() => {
                                if (ttsPlaying) stopTeachTts();
                                else void playTeachTts(current.lesson.teach);
                            }}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#5B9DFF]/35 text-[#9EC5FF] hover:bg-[#5B9DFF]/10 font-medium min-h-[48px] disabled:opacity-50"
                        >
                            {ttsBusy && !ttsPlaying ? (
                                <Loader2 size={16} className="animate-spin" />
                            ) : ttsPlaying ? (
                                <Pause size={16} />
                            ) : (
                                <Volume2 size={16} />
                            )}
                            {ttsPlaying ? "Stoppen" : "Vorlesen"}
                        </button>
                        <button
                            type="button"
                            onClick={() => void deferCurrentLearnLesson()}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium min-h-[48px]"
                        >
                            <SkipForward size={16} />
                            Später
                        </button>
                        <button
                            type="button"
                            onClick={() => advanceAfterLearnUnit()}
                            className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white font-semibold min-h-[48px]"
                        >
                            {contentMode() === "mix" && cardsForLesson(current.lesson).length > 0
                                ? "Zu den Karteikarten"
                                : teachIdx + 1 >= teachQueue.length
                                  ? batchTarget > 1
                                      ? "Zum Wissenstest"
                                      : "Verstanden — jetzt testen"
                                  : "Nächstes Thema"}
                            <ChevronRight size={18} />
                        </button>
                    </div>
                </div>
                {error ? <p className="text-sm text-red-400">{error}</p> : null}
            </div>
        );
    }

    /* ——— Learn: flashcards for current lesson ——— */
    if (mode === "learn" && learnPhase === "cards" && teachQueue[teachIdx]) {
        const current = teachQueue[teachIdx];
        const cards = cardsForLesson(current.lesson);
        if (cards.length === 0) {
            return (
                <div className="w-full max-w-2xl mx-auto space-y-5 pb-8">
                    {hudBar}
                    <BatchProgress phaseLabel={current.chapterTitle} />
                    <p className="text-sm text-gray-400">Keine Karten fuer dieses Thema.</p>
                    <button
                        type="button"
                        onClick={() => advanceAfterLearnUnit()}
                        className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                    >
                        Weiter
                        <ChevronRight size={18} />
                    </button>
                </div>
            );
        }
        const card = cards[Math.min(cardIdx, cards.length - 1)];
        return (
            <div className="w-full max-w-2xl mx-auto space-y-5 pb-8">
                {hudBar}
                <BatchProgress phaseLabel={current.chapterTitle} />
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 sm:p-7 space-y-4 shadow-lg">
                    <div className="flex flex-wrap items-center justify-between gap-2">
                        <span className="inline-flex items-center gap-1.5 text-[11px] uppercase tracking-widest text-[#5B9DFF] font-semibold">
                            <Layers size={12} /> Karteikarten
                        </span>
                        <span className="text-[11px] text-gray-500">
                            Karte {cardIdx + 1}/{cards.length} · Lektion {teachIdx + 1}/{batchTarget}
                        </span>
                    </div>
                    {vocabChips(cards, cardIdx)}
                    <button
                        type="button"
                        onClick={() => setCardFlipped((f) => !f)}
                        className="w-full min-h-[180px] rounded-2xl border border-[#5B9DFF]/30 bg-[#1A1A1A] px-5 py-8 text-left hover:border-[#5B9DFF]/55 transition-colors"
                    >
                        <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-3">
                            {cardFlipped ? "Rückseite" : "Vorderseite"} · tippen zum Umdrehen
                        </p>
                        <MathMarkdown className="text-lg text-white leading-relaxed">
                            {cardFlipped ? card.back : card.front}
                        </MathMarkdown>
                    </button>
                    <div className="flex flex-wrap gap-2">
                        <button
                            type="button"
                            disabled={!canRetreatLearn()}
                            onClick={() => retreatLearnUnit()}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] min-h-[48px] disabled:opacity-40"
                        >
                            <ChevronLeft size={16} />
                            Zurück
                        </button>
                        <button
                            type="button"
                            onClick={() => setCardFlipped((f) => !f)}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] min-h-[48px]"
                        >
                            Umdrehen
                        </button>
                        <button
                            type="button"
                            onClick={() => void deferCurrentLearnLesson()}
                            className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium min-h-[48px]"
                        >
                            <SkipForward size={16} />
                            Später
                        </button>
                        <button
                            type="button"
                            onClick={() => advanceAfterLearnUnit()}
                            className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white font-semibold min-h-[48px]"
                        >
                            {cardIdx + 1 >= cards.length
                                ? teachIdx + 1 >= teachQueue.length
                                    ? "Zum Wissenstest"
                                    : contentMode() === "flashcards"
                                      ? "Nächste Lektion"
                                      : "Weiter lernen"
                                : "Nächste Karte"}
                            <ChevronRight size={18} />
                        </button>
                    </div>
                </div>
                {error ? <p className="text-sm text-red-400">{error}</p> : null}
            </div>
        );
    }

    /* ——— Learn: assess batch empty after defer ——— */
    if (mode === "learn" && learnPhase === "assess" && assessQueue.length === 0) {
        return (
            <div className="w-full max-w-2xl mx-auto space-y-5 pb-8">
                {hudBar}
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 text-center space-y-4">
                    <p className="text-sm text-gray-300">Keine offenen Fragen mehr in diesem Block.</p>
                    <button
                        type="button"
                        onClick={async () => {
                            const xp = await markLessonsDone(teachQueue);
                            setCelebrate({ title: "Block geschafft", xp: xp || 25 * teachQueue.length });
                        }}
                        className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                    >
                        Block abschließen
                    </button>
                </div>
            </div>
        );
    }

    /* ——— Learn: assess batch ——— */
    if (mode === "learn" && learnPhase === "assess" && assessQueue[assessIdx]) {
        const current = assessQueue[assessIdx];
        const check = current.check;
        const isCloze = check.type === "cloze";
        const isShort = check.type === "short_answer";
        const isMatch = check.type === "matching";
        const isDrawing = check.type === "drawing";
        const clozeOk =
            isCloze && clozeSubmitted
                ? gradeCloze(check.prompt, check.blanks, clozeValues, check.accepted_answers)
                : false;
        const shortOk =
            isShort && clozeSubmitted ? shortAnswerIsCorrect(check, shortAnswer, textGrade) : false;
        const matchOk = isMatch && clozeSubmitted ? gradeMatching(check, clozeValues) : false;
        const drawingOk = isDrawing && drawingGrade != null && (drawingGrade.score >= 2 || drawingGrade.correct);
        const drawingPartial = isDrawing && drawingGrade != null && drawingGrade.score === 1 && !drawingOk;
        const mcOk =
            !isCloze &&
            !isShort &&
            !isMatch &&
            !isDrawing &&
            selected != null &&
            answerAccepted(check.answer, selected, check.accepted_answers);
        const correct = isCloze
            ? clozeOk
            : isShort
              ? shortOk
              : isMatch
                ? matchOk
                : isDrawing
                  ? drawingOk
                  : mcOk;
        const revealed = isCloze || isShort || isMatch ? clozeSubmitted : isDrawing ? drawingGrade != null : selected != null;
        const fails = failCounts[current.lesson.id] || 0;
        const forceReveal = !correct && revealed && fails >= MAX_FAILS_BEFORE_REVEAL;

        const bumpFail = () => {
            setFailCounts((prev) => ({
                ...prev,
                [current.lesson.id]: (prev[current.lesson.id] || 0) + 1,
            }));
        };

        const resetAssessInputsLocal = () => {
            cancelDrawingGrade();
            setSelected(null);
            setClozeValues([]);
            setClozeSubmitted(false);
            setShortAnswer("");
            setTextGrade(null);
            setTextGradeBusy(false);
            setError("");
        };

        const onContinueAfterAssess = async () => {
            if (correct || forceReveal) {
                await undeferLessonIds([current.lesson.id]);
            }
            if (assessIdx + 1 < assessQueue.length) {
                setAssessIdx((i) => i + 1);
                resetAssessInputsLocal();
                return;
            }
            const xp = await markLessonsDone(teachQueue);
            const moreLeft = flatSteps.some((s) => !completedLessonSet.has(s.lesson.id) && !teachQueue.some((t) => t.lesson.id === s.lesson.id));
            // Also check after mark — use teachQueue ids
            const doneIds = new Set([...(local.progress?.completed_lesson_ids || []), ...teachQueue.map((t) => t.lesson.id)]);
            const stillLeft = flatSteps.some((s) => !doneIds.has(s.lesson.id));
            setCelebrate({
                title: stillLeft || moreLeft ? "Block geschafft" : "Lernreise abgeschlossen",
                xp: xp || 25 * teachQueue.length,
            });
        };

        return (
            <div className="w-full max-w-2xl mx-auto space-y-5 pb-8">
                {hudBar}
                <BatchProgress phaseLabel={current.chapterTitle} />
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 sm:p-7 space-y-4 shadow-lg">
                    <div className="flex items-center gap-2 flex-wrap">
                        <button
                            type="button"
                            disabled={!canRetreatLearn()}
                            onClick={() => retreatLearnUnit()}
                            className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg border border-[#333333] text-gray-300 hover:bg-[#243044] text-[11px] disabled:opacity-40"
                        >
                            <ChevronLeft size={12} />
                            Zurück
                        </button>
                        <span className="inline-flex items-center gap-1.5 text-[11px] uppercase tracking-widest text-amber-300/90 font-semibold">
                            {isCloze || isShort || isMatch || isDrawing ? <PenLine size={12} /> : <HelpCircle size={12} />}
                            {isCloze
                                ? "Lückentext"
                                : isShort
                                  ? "Freitext"
                                  : isMatch
                                    ? "Zuordnen"
                                    : isDrawing
                                      ? "Zeichnen"
                                      : "Quiz"}
                        </span>
                        <span className="text-[11px] text-gray-500">
                            Frage {assessIdx + 1}/{assessQueue.length}
                        </span>
                    </div>

                    {isCloze ? (
                        <ClozeInputs
                            prompt={check.prompt}
                            blanks={check.blanks}
                            values={clozeValues}
                            onChange={setClozeValues}
                            disabled={clozeSubmitted && clozeOk}
                            showResult={clozeSubmitted && clozeOk}
                        />
                    ) : isMatch ? (
                        <MatchingExercise
                            prompt={check.prompt}
                            lefts={check.options}
                            rights={check.blanks || []}
                            values={clozeValues}
                            onChange={setClozeValues}
                            disabled={clozeSubmitted && matchOk}
                            showResult={clozeSubmitted}
                        />
                    ) : isShort ? (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                            <textarea
                                value={shortAnswer}
                                disabled={textGradeBusy || drawingBusy || (clozeSubmitted && shortOk)}
                                onChange={(e) => setShortAnswer(e.target.value)}
                                rows={3}
                                className="w-full rounded-xl border border-[#333333] bg-[#181818] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                placeholder="Kurzantwort tippen … oder Foto unten"
                            />
                            {!clozeSubmitted && !drawingOk && !forceReveal ? (
                                <DrawingAnswerPad
                                    key={`assess-hand-${current.lesson.id}-${assessIdx}-${fails}`}
                                    allowUpload
                                    disabled={false}
                                    busy={drawingBusy}
                                    submitLabel="Zeichnung / Foto prüfen"
                                    uploadLabel="Foto der Handschrift"
                                    onSubmit={(payload) => {
                                        void (async () => {
                                            try {
                                                const result = await gradeDrawingAnswer(check, payload, {
                                                    rubricExtra: [
                                                        "Handschriftliche Freitext-Antwort zur Aufgabe",
                                                        check.answer ? `Musterlösung: ${check.answer}` : "",
                                                    ].filter(Boolean),
                                                });
                                                setClozeSubmitted(true);
                                                setTextGrade(result);
                                                if (result.score >= 2 || result.correct) {
                                                    void grantXp(8, "short");
                                                } else {
                                                    bumpFail();
                                                    spendHeart();
                                                }
                                            } catch (err) {
                                                if (err instanceof Error && err.message === "__aborted__") return;
                                            }
                                        })();
                                    }}
                                />
                            ) : null}
                        </>
                    ) : isDrawing ? (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                            {!drawingOk && !forceReveal ? (
                                <DrawingAnswerPad
                                    key={`assess-draw-${current.lesson.id}-${assessIdx}-${fails}`}
                                    allowUpload
                                    disabled={false}
                                    busy={drawingBusy}
                                    onSubmit={(payload) => {
                                        void (async () => {
                                            try {
                                                const result = await gradeDrawingAnswer(check, payload);
                                                if (result.score >= 2 || result.correct) {
                                                    void grantXp(10, "drawing");
                                                } else {
                                                    bumpFail();
                                                    spendHeart();
                                                }
                                            } catch (err) {
                                                if (err instanceof Error && err.message === "__aborted__") return;
                                            }
                                        })();
                                    }}
                                />
                            ) : null}
                        </>
                    ) : (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                            {renderMcOptions(check, selected, (opt) => {
                                if (mcOk || forceReveal) return;
                                setSelected(opt);
                                if (answerAccepted(check.answer, opt, check.accepted_answers)) {
                                    void grantXp(10, "check");
                                } else {
                                    bumpFail();
                                    spendHeart();
                                }
                            })}
                        </>
                    )}

                    {(isCloze || isShort || isMatch) && !clozeSubmitted ? (
                        <div className="flex flex-wrap gap-2">
                            <button
                                type="button"
                                onClick={() => {
                                    void (async () => {
                                        if (isShort) {
                                            const { ok } = await evaluateShortAnswer(check, shortAnswer);
                                            setClozeSubmitted(true);
                                            if (ok) void grantXp(8, "short");
                                            else {
                                                bumpFail();
                                                spendHeart();
                                            }
                                            return;
                                        }
                                        setClozeSubmitted(true);
                                        const ok = isCloze
                                            ? gradeCloze(
                                                  check.prompt,
                                                  check.blanks,
                                                  clozeValues,
                                                  check.accepted_answers
                                              )
                                            : gradeMatching(check, clozeValues);
                                        if (ok)
                                            void grantXp(
                                                isCloze ? 5 : 8,
                                                isCloze ? "cloze" : "matching"
                                            );
                                        else {
                                            bumpFail();
                                            spendHeart();
                                        }
                                    })();
                                }}
                                disabled={
                                    textGradeBusy ||
                                    (isShort
                                        ? !shortAnswer.trim()
                                        : clozeValues.length === 0 ||
                                          clozeValues.some((v) => !String(v || "").trim()))
                                }
                                className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50 min-h-[48px]"
                            >
                                {textGradeBusy ? <Loader2 size={16} className="animate-spin" /> : null}
                                {textGradeBusy ? "KI prüft…" : "Antwort prüfen"}
                            </button>
                            <button
                                type="button"
                                onClick={() => {
                                    cancelDrawingGrade();
                                    startIdkReview(current);
                                }}
                                className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium min-h-[48px]"
                            >
                                <SkipForward size={16} />
                                Überspringen
                            </button>
                        </div>
                    ) : null}

                    {!isCloze && !isShort && !isMatch && !revealed ? (
                        <button
                            type="button"
                            onClick={() => {
                                cancelDrawingGrade();
                                startIdkReview(current);
                            }}
                            className="inline-flex items-center gap-2 px-5 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium min-h-[48px]"
                        >
                            <SkipForward size={16} />
                            {drawingBusy ? "Abbrechen & überspringen" : "Überspringen — weiß ich nicht"}
                        </button>
                    ) : null}

                    {isDrawing && drawingBusy && !revealed ? (
                        <p className="text-xs text-gray-500">Auswertung läuft — du kannst jederzeit überspringen.</p>
                    ) : null}

                    {revealed ? (
                        <div className="space-y-3 pt-1">
                            <div
                                className={`rounded-xl px-3 py-2 text-sm border ${
                                    correct
                                        ? "border-green-500/40 bg-green-500/10 text-green-300"
                                        : drawingPartial
                                          ? "border-amber-500/40 bg-amber-500/10 text-amber-200"
                                          : "border-red-500/40 bg-red-500/10 text-red-300"
                                }`}
                            >
                                {correct
                                    ? "Richtig — gut gemacht."
                                    : drawingPartial && !forceReveal
                                      ? "Teilweise richtig — ergänze die fehlenden Teile."
                                      : forceReveal
                                        ? "Versuch vorbei — hier die richtige Antwort."
                                        : hearts > 0
                                          ? `Leider falsch — noch ${hearts} ${hearts === 1 ? "Herz" : "Herzen"}.`
                                          : "Keine Herzen mehr."}
                            </div>
                            <AnswerRevealBlock
                                check={check}
                                correct={correct}
                                extraFeedback={
                                    isDrawing
                                        ? drawingGrade?.feedback
                                        : isShort
                                          ? textGrade?.feedback
                                          : undefined
                                }
                            />
                            {correct || forceReveal || hearts <= 0 ? (
                                <button
                                    type="button"
                                    onClick={() => void onContinueAfterAssess()}
                                    disabled={savingProgress}
                                    className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50 min-h-[48px]"
                                >
                                    {savingProgress ? <Loader2 size={16} className="animate-spin" /> : null}
                                    {assessIdx + 1 >= assessQueue.length ? "Block abschließen" : "Weiter"}
                                    <ChevronRight size={18} />
                                </button>
                            ) : (
                                <div className="flex flex-wrap gap-2">
                                    <button
                                        type="button"
                                        onClick={resetAssessInputsLocal}
                                        className="inline-flex items-center gap-2 px-5 py-3 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] min-h-[48px]"
                                    >
                                        Nochmal versuchen
                                    </button>
                                    <button
                                        type="button"
                                        onClick={() => {
                                            cancelDrawingGrade();
                                            startIdkReview(current);
                                        }}
                                        className="inline-flex items-center gap-2 px-5 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium min-h-[48px]"
                                    >
                                        <SkipForward size={16} />
                                        Überspringen & später nochmal
                                    </button>
                                </div>
                            )}
                        </div>
                    ) : null}
                </div>
                {error ? <p className="text-sm text-red-400">{error}</p> : null}

                {failOpen ? (
                    <div className="fixed inset-0 z-[140] bg-black/70 flex items-center justify-center p-4">
                        <div className="w-full max-w-sm rounded-2xl border border-[#333333] bg-[#1A1A1A] p-6 text-center space-y-4">
                            <Heart className="mx-auto text-red-400" />
                            <h3 className="text-lg font-semibold text-white">Keine Herzen mehr</h3>
                            <p className="text-sm text-gray-400">Der Wissenstest bricht ab. Starte den Block neu.</p>
                            <div className="flex gap-2">
                                <button type="button" onClick={() => setMode("overview")} className="flex-1 py-2.5 rounded-xl border border-[#333333] text-gray-300">
                                    Übersicht
                                </button>
                                <button
                                    type="button"
                                    onClick={() => enterAssessPhase(teachQueue)}
                                    className="flex-1 py-2.5 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                                >
                                    Nochmal
                                </button>
                            </div>
                        </div>
                    </div>
                ) : null}

                {celebrate ? (
                    <div className="fixed inset-0 z-[140] bg-black/70 flex items-center justify-center p-4">
                        <div className="w-full max-w-sm rounded-2xl border border-[#5B9DFF]/40 bg-[#1A1A1A] p-6 text-center space-y-3">
                            <Sparkles className="mx-auto text-[#5B9DFF]" size={32} />
                            <h3 className="text-lg font-semibold text-white">{celebrate.title}</h3>
                            <p className="text-[#9EC5FF] font-medium">+{celebrate.xp} XP</p>
                            <button
                                type="button"
                                onClick={() => {
                                    setCelebrate(null);
                                    const doneIds = new Set([
                                        ...(local.progress?.completed_lesson_ids || []),
                                        ...teachQueue.map((t) => t.lesson.id),
                                    ]);
                                    const nextIdx = flatSteps.findIndex((s) => !doneIds.has(s.lesson.id));
                                    if (nextIdx < 0) {
                                        setMode("overview");
                                        return;
                                    }
                                    beginBatchFrom(nextIdx);
                                }}
                                className="w-full py-2.5 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                            >
                                Weiter
                            </button>
                        </div>
                    </div>
                ) : null}
            </div>
        );
    }

    /* ——— Exam picker ——— */
    if (mode === "exam_picker") {
        return (
            <div className="w-full max-w-xl mx-auto space-y-5 pb-10">
                <button type="button" onClick={() => setMode("overview")} className="text-xs text-gray-400 hover:text-white">
                    ← Übersicht
                </button>
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 space-y-4">
                    <h3 className="text-lg font-semibold text-white flex items-center gap-2">
                        <ClipboardList size={18} className="text-[#5B9DFF]" /> Probeklausur starten
                    </h3>
                    <p className="text-sm text-gray-400">
                        Wähle die Klausurlänge. Es werden echte Aufgaben mit Punkten generiert — jedes Prompt ist
                        allein lösbar (ohne Übungsblatt). Neu generieren empfiehlt sich, wenn alte Aufgaben noch
                        auf „Aufgabe 2a“ o.&nbsp;Ä. verweisen.
                    </p>
                    <div className="space-y-2">
                        {(Object.keys(EXAM_PRESETS) as SmartLearningExamPreset[]).map((key) => {
                            const p = EXAM_PRESETS[key];
                            const active = examPreset === key;
                            return (
                                <button
                                    key={key}
                                    type="button"
                                    onClick={() => setExamPreset(key)}
                                    className={`w-full text-left rounded-xl border px-4 py-3 transition-colors ${
                                        active
                                            ? "border-[#5B9DFF]/50 bg-[#5B9DFF]/10"
                                            : "border-[#333333] hover:border-[#5B9DFF]/30"
                                    }`}
                                >
                                    <p className="text-sm font-medium text-white">{p.label}</p>
                                    <p className="text-[11px] text-gray-500">{p.hint}</p>
                                </button>
                            );
                        })}
                    </div>
                    <button
                        type="button"
                        disabled={examRegenBusy}
                        onClick={() => void startExamWithPreset(examPreset, true)}
                        className="w-full inline-flex items-center justify-center gap-2 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50 min-h-[48px]"
                    >
                        {examRegenBusy ? <Loader2 size={16} className="animate-spin" /> : <Play size={16} />}
                        Klausur starten
                    </button>
                    {error ? <p className="text-sm text-red-400">{error}</p> : null}
                </div>
            </div>
        );
    }

    /* ——— Exam result ——— */
    if (mode === "exam_result" && activeExam) {
        const score = lastExamScore ?? 0;
        const passLine = activeExam.pass_percent ?? 50;
        const passed = score >= passLine;
        let earnedPts = 0;
        let maxPts = 0;
        const weak: { title: string; rate: number }[] = [];
        const byChapter: Record<string, { ok: number; total: number; title: string }> = {};
        activeExam.questions.forEach((q, i) => {
            const maxQ = examQuestionPoints(q);
            maxPts += maxQ;
            const ans = examAnswers[i];
            if (ans) {
                earnedPts += typeof ans.earned === "number" ? ans.earned : ans.correct ? maxQ : 0;
            }
            const cid = q.chapter_id || "all";
            const title = chapters.find((c) => c.id === cid)?.title || cid;
            if (!byChapter[cid]) byChapter[cid] = { ok: 0, total: 0, title };
            byChapter[cid].total += maxQ;
            if (ans) {
                byChapter[cid].ok += typeof ans.earned === "number" ? ans.earned : ans.correct ? maxQ : 0;
            }
        });
        if (maxPts <= 0) maxPts = examTotalPoints(activeExam) || 1;
        for (const row of Object.values(byChapter)) {
            const rate = row.total ? row.ok / row.total : 1;
            if (rate < 0.7) weak.push({ title: row.title, rate });
        }
        weak.sort((a, b) => a.rate - b.rate);
        const delta = readiness - readinessBeforeExam;

        return (
            <div className="w-full max-w-xl mx-auto space-y-6 pb-10">
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-8 text-center space-y-3">
                    <p className="text-[11px] uppercase tracking-widest text-[#5B9DFF]">Probeklausur</p>
                    <p className="text-5xl font-semibold text-white">{score}%</p>
                    <p className="text-[#9EC5FF] font-medium">
                        {earnedPts} / {maxPts} Punkte
                        <span className="text-gray-500 font-normal">
                            {" "}
                            · {Object.values(examAnswers).filter((a) => a.correct).length}/{activeExam.questions.length} Aufgaben
                        </span>
                    </p>
                    <p className={`text-sm font-medium ${passed ? "text-green-300" : "text-amber-200"}`}>
                        {passed ? `Bestanden (≥ ${passLine}%)` : `Nicht bestanden (Bestehen ab ${passLine}%)`}
                    </p>
                    <p className="text-sm text-gray-400">
                        Bereitschaft {readiness}%
                        {delta !== 0 ? ` (${delta > 0 ? "+" : ""}${delta})` : ""}
                        {local.progress?.exam_best_score != null ? ` · Klausur-Best ${local.progress.exam_best_score}%` : ""}
                    </p>
                    <div className="h-2 rounded-full bg-[#1A1A1A] overflow-hidden border border-[#333333]">
                        <div className="h-full bg-[#5B9DFF]" style={{ width: `${score}%` }} />
                    </div>
                </div>
                {weak.length > 0 ? (
                    <div className="rounded-xl border border-[#333333] bg-[#1A1F2A] p-4 space-y-2">
                        <p className="text-xs uppercase tracking-wide text-gray-500">Schwache Themen</p>
                        {weak.slice(0, 5).map((w) => (
                            <div key={w.title} className="flex justify-between text-sm text-gray-300">
                                <span className="truncate">{w.title}</span>
                                <span className="text-amber-200">{Math.round(w.rate * 100)}%</span>
                            </div>
                        ))}
                    </div>
                ) : (
                    <p className="text-center text-sm text-gray-500">Keine auffälligen Schwachstellen — stark!</p>
                )}
                <div className="flex flex-wrap gap-3 justify-center">
                    <button
                        type="button"
                        onClick={() => void startExamWithPreset(examPreset, false)}
                        className="px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                    >
                        Nochmal versuchen
                    </button>
                    <button
                        type="button"
                        onClick={() => setMode("overview")}
                        className="px-5 py-3 rounded-xl border border-[#333333] text-gray-300 hover:bg-[#243044]"
                    >
                        Zur Übersicht
                    </button>
                </div>
            </div>
        );
    }

    /* ——— Exam mode ——— */
    if (mode === "exam" && activeExam) {
        const order =
            examOrder.length === activeExam.questions.length
                ? examOrder
                : activeExam.questions.map((_, i) => i);
        const qRealIdx = order[examIndex] ?? examIndex;
        const q = activeExam.questions[qRealIdx];
        if (!q) {
            return (
                <div className="text-center text-gray-400 py-8">
                    Keine Fragen.
                    <button type="button" className="block mx-auto mt-3 text-[#5B9DFF]" onClick={() => setMode("overview")}>
                        Zurück
                    </button>
                </div>
            );
        }
        const isCloze = q.type === "cloze";
        const isShort = q.type === "short_answer";
        const isMatch = q.type === "matching";
        const isDrawing = q.type === "drawing";
        const revealed =
            isCloze || isShort || isMatch
                ? examClozeDone
                : isDrawing
                  ? drawingGrade != null
                  : examSelected != null;
        const mm = Math.floor((examSecondsLeft ?? 0) / 60);
        const ss = String((examSecondsLeft ?? 0) % 60).padStart(2, "0");
        const asCheck: SmartLearningCheck = {
            type: q.type,
            prompt: q.prompt,
            options: q.options,
            answer: q.answer,
            blanks: q.blanks,
            explanation: q.explanation,
            accepted_answers: q.accepted_answers,
            rubric: q.rubric,
            allow_upload: q.allow_upload,
        };
        const qPoints = examQuestionPoints(q);
        const examCorrect = revealed
            ? isCloze
                ? gradeCloze(q.prompt, q.blanks, examCloze, q.accepted_answers)
                : isMatch
                  ? gradeMatching(asCheck, examCloze)
                  : isShort
                    ? shortAnswerIsCorrect(asCheck, examShort, textGrade)
                    : isDrawing
                      ? !!(drawingGrade && (drawingGrade.score >= 2 || drawingGrade.correct))
                      : answerAccepted(q.answer, examSelected || "", q.accepted_answers)
            : false;
        const examEarned = revealed
            ? isDrawing && drawingGrade
                ? Math.round((qPoints * Math.max(0, Math.min(2, Number(drawingGrade.score) || 0))) / 2)
                : isShort && textGrade && typeof textGrade.score === "number"
                  ? Math.round((qPoints * Math.max(0, Math.min(2, Number(textGrade.score) || 0))) / 2)
                  : examCorrect
                    ? qPoints
                    : 0
            : 0;
        const resetExamInputs = () => {
            cancelDrawingGrade();
            setExamSelected(null);
            setExamCloze([]);
            setExamClozeDone(false);
            setExamShort("");
            setTextGrade(null);
            setTextGradeBusy(false);
            setError("");
        };

        const recordAndAdvance = (correct: boolean, given: string, earnedPts?: number) => {
            const earned = Math.max(0, Math.min(qPoints, earnedPts ?? (correct ? qPoints : 0)));
            const nextAnswers = {
                ...examAnswers,
                [qRealIdx]: { correct: correct || earned > 0, given, earned, max: qPoints },
            };
            setExamAnswers(nextAnswers);
            if (examIndex + 1 >= order.length) {
                void finishExam(nextAnswers);
                return;
            }
            setExamIndex((i) => i + 1);
            resetExamInputs();
        };

        const skipExamQuestion = () => {
            cancelDrawingGrade();
            if (examIndex >= order.length - 1) {
                // Last in queue: leave unanswered and finish if everything else done
                if (Object.keys(examAnswers).length >= order.length - 1) {
                    void finishExam({
                        ...examAnswers,
                        [qRealIdx]: { correct: false, given: "", earned: 0, max: qPoints },
                    });
                }
                return;
            }
            const next = [...order];
            const [moved] = next.splice(examIndex, 1);
            next.push(moved);
            setExamOrder(next);
            resetExamInputs();
        };

        return (
            <div className="w-full max-w-3xl mx-auto space-y-5 pb-10">
                <div className="flex items-center justify-between text-xs text-gray-400 gap-3">
                    <button type="button" onClick={() => setMode("overview")} className="hover:text-white">
                        ← Abbrechen
                    </button>
                    <span className="truncate">{activeExam.title}</span>
                    {examSecondsLeft != null ? (
                        <span className="inline-flex items-center gap-1 text-[#5B9DFF] shrink-0">
                            <Timer size={12} /> {mm}:{ss}
                        </span>
                    ) : (
                        <span>
                            {examIndex + 1}/{activeExam.questions.length}
                        </span>
                    )}
                </div>

                <div className="flex flex-wrap gap-1.5">
                    {order.map((realIdx, pos) => {
                        const answered = examAnswers[realIdx] != null;
                        const current = pos === examIndex;
                        return (
                            <button
                                key={`${realIdx}-${pos}`}
                                type="button"
                                onClick={() => {
                                    if (revealed) return;
                                    setExamIndex(pos);
                                    resetExamInputs();
                                }}
                                className={`h-7 min-w-[1.75rem] px-1.5 rounded-md text-[11px] border ${
                                    current
                                        ? "border-[#5B9DFF] bg-[#5B9DFF]/20 text-[#9EC5FF]"
                                        : answered
                                          ? "border-green-500/40 bg-green-500/10 text-green-300"
                                          : "border-[#333333] text-gray-500"
                                }`}
                            >
                                {pos + 1}
                            </button>
                        );
                    })}
                </div>

                <div className="h-1.5 rounded-full bg-[#202020] border border-[#3E3E3E] overflow-hidden">
                    <div
                        className="h-full bg-[#5B9DFF] transition-all"
                        style={{
                            width: `${(Object.keys(examAnswers).length / Math.max(activeExam.questions.length, 1)) * 100}%`,
                        }}
                    />
                </div>

                {examIndex === 0 && activeExam.instructions ? (
                    <div className="rounded-xl border border-[#333333] bg-[#12161F] px-4 py-3 text-sm text-gray-400">
                        <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1">Hinweise</p>
                        <p className="whitespace-pre-wrap">{activeExam.instructions}</p>
                    </div>
                ) : null}

                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 space-y-4">
                    <div className="flex flex-wrap items-center justify-between gap-2">
                        <p className="text-[11px] uppercase tracking-widest text-gray-500">
                            {q.task_label || `Aufgabe ${examIndex + 1}`}
                            {" · "}
                            {examIndex + 1}/{activeExam.questions.length}
                            {isCloze
                                ? " · Lückentext"
                                : isShort
                                  ? " · Freitext"
                                  : isMatch
                                    ? " · Zuordnen"
                                    : isDrawing
                                      ? " · Zeichnen"
                                      : q.type === "true_false"
                                        ? " · Richtig/Falsch"
                                        : " · MC"}
                        </p>
                        <span className="text-xs font-medium text-[#9EC5FF] tabular-nums">{qPoints} Pkt</span>
                    </div>

                    {examPromptNeedsExternalMaterial(q.prompt) ? (
                        <div className="rounded-xl border border-amber-500/35 bg-amber-500/10 px-3 py-2 text-xs text-amber-100">
                            Diese Aufgabenstellung verweist auf anderes Material (z.&nbsp;B. „wie in Aufgabe …“).
                            In der Probeklausur liegt das nicht vor — Klausur unter „Probeklausur“ neu generieren.
                        </div>
                    ) : null}

                    {isCloze ? (
                        <ClozeInputs
                            prompt={q.prompt}
                            blanks={q.blanks}
                            values={examCloze}
                            onChange={setExamCloze}
                            disabled={examClozeDone}
                            showResult={examClozeDone}
                        />
                    ) : isMatch ? (
                        <MatchingExercise
                            prompt={q.prompt}
                            lefts={q.options}
                            rights={q.blanks || []}
                            values={examCloze}
                            onChange={setExamCloze}
                            disabled={examClozeDone}
                            showResult={examClozeDone}
                        />
                    ) : isShort ? (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{q.prompt}</MathMarkdown>
                            <textarea
                                value={examShort}
                                disabled={examClozeDone || drawingBusy || textGradeBusy}
                                onChange={(e) => setExamShort(e.target.value)}
                                rows={3}
                                className="w-full rounded-xl border border-[#333333] bg-[#181818] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                placeholder="Antwort tippen … oder Foto unten"
                            />
                            {!examClozeDone ? (
                                <DrawingAnswerPad
                                    key={`exam-hand-${qRealIdx}-${examIndex}`}
                                    allowUpload
                                    disabled={false}
                                    busy={drawingBusy}
                                    submitLabel="Zeichnung / Foto prüfen"
                                    uploadLabel="Foto der Handschrift"
                                    onSubmit={(payload) => {
                                        void (async () => {
                                            try {
                                                const result = await gradeDrawingAnswer(asCheck, payload, {
                                                    rubricExtra: [
                                                        "Handschriftliche Freitext-Antwort zur Klausuraufgabe",
                                                        asCheck.answer ? `Musterlösung: ${asCheck.answer}` : "",
                                                    ].filter(Boolean),
                                                });
                                                setTextGrade(result);
                                                setExamClozeDone(true);
                                            } catch (err) {
                                                if (err instanceof Error && err.message === "__aborted__") return;
                                            }
                                        })();
                                    }}
                                />
                            ) : null}
                        </>
                    ) : isDrawing ? (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{q.prompt}</MathMarkdown>
                            {!drawingGrade ? (
                                <DrawingAnswerPad
                                    key={`exam-draw-${qRealIdx}-${examIndex}`}
                                    allowUpload
                                    disabled={false}
                                    busy={drawingBusy}
                                    onSubmit={(payload) => {
                                        void (async () => {
                                            try {
                                                await gradeDrawingAnswer(asCheck, payload);
                                            } catch (err) {
                                                if (err instanceof Error && err.message === "__aborted__") return;
                                            }
                                        })();
                                    }}
                                />
                            ) : null}
                        </>
                    ) : (
                        <>
                            <MathMarkdown className="text-lg font-medium text-white">{q.prompt}</MathMarkdown>
                            {renderMcOptions(q, examSelected, (opt) => {
                                if (examSelected) return;
                                setExamSelected(opt);
                            })}
                        </>
                    )}

                    {(isCloze || isShort || isMatch) && !examClozeDone ? (
                        <div className="flex flex-wrap gap-2">
                            <button
                                type="button"
                                onClick={() => {
                                    void (async () => {
                                        if (isShort) {
                                            await evaluateShortAnswer(asCheck, examShort);
                                        }
                                        setExamClozeDone(true);
                                    })();
                                }}
                                disabled={
                                    textGradeBusy ||
                                    (isShort
                                        ? !examShort.trim()
                                        : examCloze.length === 0 ||
                                          examCloze.some((v) => !String(v || "").trim()))
                                }
                                className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50"
                            >
                                {textGradeBusy ? <Loader2 size={16} className="animate-spin" /> : null}
                                {textGradeBusy ? "KI prüft…" : "Antwort prüfen"}
                            </button>
                            <button
                                type="button"
                                onClick={skipExamQuestion}
                                className="inline-flex items-center gap-2 px-5 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium"
                            >
                                <SkipForward size={16} />
                                Überspringen
                            </button>
                        </div>
                    ) : null}

                    {!isCloze && !isShort && !isMatch && !revealed ? (
                        <button
                            type="button"
                            onClick={skipExamQuestion}
                            className="inline-flex items-center gap-2 px-5 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 font-medium"
                        >
                            <SkipForward size={16} />
                            {drawingBusy ? "Abbrechen & überspringen" : "Überspringen — später"}
                        </button>
                    ) : null}

                    {revealed ? (
                        <div className="space-y-3">
                            <div
                                className={`rounded-xl px-3 py-2 text-sm border ${
                                    examCorrect
                                        ? "border-green-500/40 bg-green-500/10 text-green-300"
                                        : isDrawing && drawingGrade?.score === 1
                                          ? "border-amber-500/40 bg-amber-500/10 text-amber-200"
                                          : "border-red-500/40 bg-red-500/10 text-red-300"
                                }`}
                            >
                                {examCorrect
                                    ? "Richtig."
                                    : isDrawing && drawingGrade?.score === 1
                                      ? "Teilweise — Lösung unten."
                                      : "Leider falsch — Lösung unten."}
                            </div>
                            <AnswerRevealBlock
                                check={asCheck}
                                correct={examCorrect}
                                extraFeedback={
                                    isDrawing
                                        ? drawingGrade?.feedback
                                        : isShort
                                          ? textGrade?.feedback
                                          : undefined
                                }
                            />
                            <div className="flex flex-wrap gap-2">
                                <button
                                    type="button"
                                    onClick={() => {
                                        if (isCloze) {
                                            const ok = gradeCloze(q.prompt, q.blanks, examCloze, q.accepted_answers);
                                            recordAndAdvance(ok, examCloze.join(" | "), ok ? qPoints : 0);
                                        } else if (isMatch) {
                                            const ok = gradeMatching(asCheck, examCloze);
                                            recordAndAdvance(ok, examCloze.join(" | "), ok ? qPoints : 0);
                                        } else if (isShort) {
                                            const ok = shortAnswerIsCorrect(asCheck, examShort, textGrade);
                                            recordAndAdvance(ok, examShort, examEarned);
                                        } else if (isDrawing) {
                                            recordAndAdvance(
                                                examCorrect,
                                                drawingGrade?.feedback || (examCorrect ? "Zeichnung ok" : "Zeichnung"),
                                                examEarned
                                            );
                                        } else {
                                            recordAndAdvance(examCorrect, examSelected || "", examCorrect ? qPoints : 0);
                                        }
                                    }}
                                    className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold"
                                >
                                    {examIndex + 1 >= order.length ? "Ergebnis" : "Weiter"}
                                    <ChevronRight size={18} />
                                </button>
                                <button
                                    type="button"
                                    onClick={skipExamQuestion}
                                    className="inline-flex items-center gap-2 px-4 py-3 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 text-sm font-medium"
                                >
                                    <SkipForward size={16} />
                                    Überspringen
                                </button>
                                <button
                                    type="button"
                                    onClick={() =>
                                        void finishExam({
                                            ...examAnswers,
                                            [qRealIdx]: {
                                                correct: examCorrect,
                                                given: examSelected || examShort || examCloze.join(" | ") || "",
                                                earned: examEarned,
                                                max: qPoints,
                                            },
                                        })
                                    }
                                    className="px-4 py-3 rounded-xl border border-[#333333] text-gray-400 text-sm"
                                >
                                    Abgeben
                                </button>
                            </div>
                        </div>
                    ) : null}
                </div>
                {error ? <p className="text-sm text-red-400">{error}</p> : null}
            </div>
        );
    }

    /* ——— Deep learning session player ——— */
    if (mode === "deep" && activeDeepSession) {
        const session = activeDeepSession;
        const step = session.steps[deepStepIdx];
        const remainingMin = session.steps
            .slice(deepStepIdx)
            .reduce((sum, s) => sum + (s.estimated_minutes || 0), 0);
        const prog = local.deep_session_progress?.[session.id];
        const doneSet = new Set(prog?.completed_step_ids || []);

        const advanceDeep = async () => {
            if (!step) return;
            const noteVal = step.type === "note" ? deepNoteDraft : undefined;
            await persistDeepStep(session.id, step.id, noteVal);
            if (deepStepIdx + 1 >= session.steps.length) {
                setMode("overview");
                setCelebrate({ title: "Deep Session geschafft", xp: 40 });
                return;
            }
            const nextIdx = deepStepIdx + 1;
            setDeepStepIdx(nextIdx);
            const nextStep = session.steps[nextIdx];
            setDeepNoteDraft(prog?.notes?.[nextStep?.id || ""] || local.deep_session_progress?.[session.id]?.notes?.[nextStep?.id || ""] || "");
            resetDeepExerciseInputs();
        };

        if (!step) {
            return (
                <div className="text-center text-gray-400 py-10">
                    Keine Schritte.
                    <button type="button" className="block mx-auto mt-3 text-[#5B9DFF]" onClick={() => setMode("overview")}>
                        Zurück
                    </button>
                </div>
            );
        }

        const check = step.check;
        const isCloze = check?.type === "cloze";
        const isDrawing = check?.type === "drawing";
        const isShort =
            !isDrawing && (check?.type === "short_answer" || step.type === "recall");
        const isMatch = check?.type === "matching";
        const revealed =
            check &&
            (isCloze || isShort || isMatch
                ? deepClozeDone
                : isDrawing
                  ? drawingGrade != null
                  : deepSelected != null);
        const deepCorrect = revealed && check
            ? isCloze
                ? gradeCloze(check.prompt, check.blanks, deepCloze, check.accepted_answers)
                : isMatch
                  ? gradeMatching(check, deepCloze)
                  : isDrawing
                    ? !!(drawingGrade && (drawingGrade.score >= 2 || drawingGrade.correct))
                  : isShort
                    ? shortAnswerIsCorrect(check, deepShort, textGrade)
                    : answerAccepted(check.answer, deepSelected || "", check.accepted_answers)
            : false;

        return (
            <div className="w-full max-w-3xl mx-auto space-y-5 pb-10">
                {hudBar}
                <div className="flex items-center justify-between text-xs text-gray-400 gap-3">
                    <button type="button" onClick={() => setMode("overview")} className="hover:text-white">
                        ← Übersicht
                    </button>
                    <span className="truncate font-medium text-gray-300">{session.title}</span>
                    <span className="inline-flex items-center gap-1 text-[#5B9DFF] shrink-0">
                        <Timer size={12} /> ~{remainingMin} Min
                    </span>
                </div>
                <div className="h-1.5 rounded-full bg-[#202020] border border-[#3E3E3E] overflow-hidden">
                    <div
                        className="h-full bg-[#5B9DFF] transition-all"
                        style={{ width: `${((deepStepIdx + (doneSet.has(step.id) ? 1 : 0)) / Math.max(session.steps.length, 1)) * 100}%` }}
                    />
                </div>
                <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 sm:p-7 space-y-4">
                    <div className="flex items-center gap-2 flex-wrap">
                        <span className="text-[11px] uppercase tracking-widest text-[#9EC5FF] font-semibold">
                            {step.type} · Schritt {deepStepIdx + 1}/{session.steps.length}
                        </span>
                        <span className="text-[11px] text-gray-500">~{step.estimated_minutes} Min</span>
                    </div>
                    <h3 className="text-lg font-semibold text-white">{step.title}</h3>

                    {step.type === "teach" || step.type === "summary" || step.type === "break" ? (
                        <MathMarkdown className="text-white leading-relaxed">
                            {step.body || (step.type === "break" ? "Kurze Pause — atme durch, dann weiter." : "")}
                        </MathMarkdown>
                    ) : null}

                    {step.type === "note" ? (
                        <>
                            <p className="text-sm text-gray-300">{step.note_prompt || "Notiere in eigenen Worten."}</p>
                            <textarea
                                value={deepNoteDraft}
                                onChange={(e) => setDeepNoteDraft(e.target.value)}
                                rows={5}
                                className="w-full rounded-xl border border-[#333333] bg-[#181818] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                placeholder="Deine Notiz…"
                            />
                        </>
                    ) : null}

                    {step.type === "flashcards" && step.flashcards?.length ? (
                        <div className="space-y-3">
                            <p className="text-xs text-gray-500">
                                Karte {deepCardIdx + 1}/{step.flashcards.length}
                            </p>
                            <button
                                type="button"
                                onClick={() => setDeepCardFlipped((f) => !f)}
                                className="w-full min-h-[140px] rounded-xl border border-[#333333] bg-[#1A1A1A] p-5 text-left"
                            >
                                <MathMarkdown className="text-white">
                                    {deepCardFlipped
                                        ? step.flashcards[deepCardIdx]?.back || ""
                                        : step.flashcards[deepCardIdx]?.front || ""}
                                </MathMarkdown>
                                <p className="text-[11px] text-gray-500 mt-3">Tippen zum Umdrehen</p>
                            </button>
                            <div className="flex gap-2">
                                <button
                                    type="button"
                                    disabled={deepCardIdx <= 0}
                                    onClick={() => {
                                        setDeepCardIdx((i) => Math.max(0, i - 1));
                                        setDeepCardFlipped(false);
                                    }}
                                    className="px-3 py-2 rounded-lg border border-[#333333] text-gray-300 disabled:opacity-40"
                                >
                                    Zurück
                                </button>
                                <button
                                    type="button"
                                    disabled={deepCardIdx >= step.flashcards.length - 1}
                                    onClick={() => {
                                        setDeepCardIdx((i) => Math.min(step.flashcards!.length - 1, i + 1));
                                        setDeepCardFlipped(false);
                                    }}
                                    className="px-3 py-2 rounded-lg border border-[#333333] text-gray-300 disabled:opacity-40"
                                >
                                    Nächste Karte
                                </button>
                            </div>
                        </div>
                    ) : null}

                    {(step.type === "exercise" || step.type === "recall") && check ? (
                        <div className="space-y-3">
                            {isCloze ? (
                                <ClozeInputs
                                    prompt={check.prompt}
                                    blanks={check.blanks}
                                    values={deepCloze}
                                    onChange={setDeepCloze}
                                    disabled={deepClozeDone && deepCorrect}
                                    showResult={deepClozeDone && deepCorrect}
                                />
                            ) : isMatch ? (
                                <MatchingExercise
                                    prompt={check.prompt}
                                    lefts={check.options}
                                    rights={check.blanks || []}
                                    values={deepCloze}
                                    onChange={setDeepCloze}
                                    disabled={deepClozeDone && deepCorrect}
                                    showResult={deepClozeDone}
                                />
                            ) : isDrawing ? (
                                <>
                                    <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                                    {!drawingGrade ? (
                                        <DrawingAnswerPad
                                            key={`deep-draw-${step.id}`}
                                            allowUpload
                                            disabled={false}
                                            busy={drawingBusy}
                                            onSubmit={(payload) => {
                                                void (async () => {
                                                    try {
                                                        await gradeDrawingAnswer(check, payload);
                                                    } catch (err) {
                                                        if (err instanceof Error && err.message === "__aborted__") return;
                                                    }
                                                })();
                                            }}
                                        />
                                    ) : null}
                                </>
                            ) : isShort ? (
                                <>
                                    <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                                    <textarea
                                        value={deepShort}
                                        disabled={(deepClozeDone && deepCorrect) || drawingBusy}
                                        onChange={(e) => setDeepShort(e.target.value)}
                                        rows={3}
                                        className="w-full rounded-xl border border-[#333333] bg-[#181818] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                        placeholder="Antwort tippen … oder Foto unten"
                                    />
                                    {!deepClozeDone ? (
                                        <DrawingAnswerPad
                                            key={`deep-hand-${step.id}`}
                                            allowUpload
                                            disabled={false}
                                            busy={drawingBusy}
                                            submitLabel="Zeichnung / Foto prüfen"
                                            uploadLabel="Foto der Handschrift"
                                            onSubmit={(payload) => {
                                                void (async () => {
                                                    try {
                                                        const result = await gradeDrawingAnswer(check, payload, {
                                                            rubricExtra: [
                                                                "Handschriftliche Freitext-Antwort",
                                                                check.answer ? `Musterlösung: ${check.answer}` : "",
                                                            ].filter(Boolean),
                                                        });
                                                        setTextGrade(result);
                                                        setDeepClozeDone(true);
                                                    } catch (err) {
                                                        if (err instanceof Error && err.message === "__aborted__") return;
                                                    }
                                                })();
                                            }}
                                        />
                                    ) : null}
                                </>
                            ) : (
                                <>
                                    <MathMarkdown className="text-lg font-medium text-white">{check.prompt}</MathMarkdown>
                                    {renderMcOptions(check, deepSelected, (opt) => {
                                        if (deepSelected) return;
                                        setDeepSelected(opt);
                                    })}
                                </>
                            )}
                            {(isCloze || isShort || isMatch) && !deepClozeDone ? (
                                <button
                                    type="button"
                                    onClick={() => {
                                        void (async () => {
                                            if (isShort && check) {
                                                await evaluateShortAnswer(check, deepShort);
                                            }
                                            setDeepClozeDone(true);
                                        })();
                                    }}
                                    disabled={
                                        textGradeBusy ||
                                        (isShort
                                            ? !deepShort.trim()
                                            : deepCloze.length === 0 ||
                                              deepCloze.some((v) => !String(v || "").trim()))
                                    }
                                    className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50"
                                >
                                    {textGradeBusy ? <Loader2 size={16} className="animate-spin" /> : null}
                                    {textGradeBusy ? "KI prüft…" : "Antwort prüfen"}
                                </button>
                            ) : null}
                            {isDrawing && !revealed ? (
                                <button
                                    type="button"
                                    onClick={() =>
                                        setDrawingGrade({
                                            correct: false,
                                            score: 0,
                                            feedback: "Übersprungen.",
                                        })
                                    }
                                    className="inline-flex items-center gap-2 px-4 py-2 rounded-xl border border-amber-500/35 text-amber-100 hover:bg-amber-500/10 text-sm font-medium"
                                >
                                    <SkipForward size={14} />
                                    Überspringen
                                </button>
                            ) : null}
                            {revealed ? (
                                <AnswerRevealBlock
                                    check={check}
                                    correct={!!deepCorrect}
                                    extraFeedback={
                                    isDrawing
                                        ? drawingGrade?.feedback
                                        : isShort
                                          ? textGrade?.feedback
                                          : undefined
                                }
                                />
                            ) : null}
                        </div>
                    ) : null}

                    <div className="flex flex-wrap gap-2">
                        <button
                            type="button"
                            disabled={deepStepIdx <= 0}
                            onClick={() => {
                                const prevIdx = Math.max(0, deepStepIdx - 1);
                                setDeepStepIdx(prevIdx);
                                const prevStep = session.steps[prevIdx];
                                setDeepNoteDraft(prog?.notes?.[prevStep?.id || ""] || "");
                                resetDeepExerciseInputs();
                            }}
                            className="inline-flex items-center gap-2 px-4 py-3.5 rounded-xl border border-[#333333] text-gray-200 hover:bg-[#243044] min-h-[48px] disabled:opacity-40"
                        >
                            <ChevronLeft size={16} />
                            Zurück
                        </button>
                        <button
                            type="button"
                            onClick={() => void advanceDeep()}
                            disabled={
                                savingProgress ||
                                (step.type === "note" && !deepNoteDraft.trim()) ||
                                ((step.type === "exercise" || step.type === "recall") && check && !revealed)
                            }
                            className="inline-flex items-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50 min-h-[48px]"
                        >
                            {savingProgress ? <Loader2 size={16} className="animate-spin" /> : null}
                            {deepStepIdx + 1 >= session.steps.length ? "Session abschließen" : "Weiter"}
                            <ChevronRight size={18} />
                        </button>
                    </div>
                </div>
                {error ? <p className="text-sm text-red-400">{error}</p> : null}
            </div>
        );
    }

    /* ——— Overview ——— */
    return (
        <div className="w-full max-w-3xl mx-auto space-y-6 pb-8">
            <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 relative overflow-hidden">
                <div className="absolute inset-0 pointer-events-none bg-[radial-gradient(circle_at_30%_20%,rgba(91,157,255,0.14),transparent_55%)]" />
                <div className="relative">
                    <div className="flex items-start justify-between gap-4">
                        <div>
                            <p className="text-[11px] uppercase tracking-[0.2em] text-[#5B9DFF] mb-2 flex items-center gap-1.5">
                                <Sparkles size={12} />
                                Smart Learning
                            </p>
                            <h2 className="text-2xl font-semibold text-white leading-tight">
                                {local.title || "Smart Learning"}
                            </h2>
                            {local.source_hint ? (
                                <p className="text-sm text-gray-400 mt-2">{local.source_hint}</p>
                            ) : null}
                        </div>
                        <div className="flex items-center gap-2 shrink-0">
                            <button
                                type="button"
                                onClick={() => {
                                    setDraftSettings(settings);
                                    setCustomizeOpen(true);
                                }}
                                className="text-xs text-[#9EC5FF] hover:text-white px-3 py-1.5 rounded-lg border border-[#5B9DFF]/30 inline-flex items-center gap-1.5"
                            >
                                <Settings2 size={12} /> Mit KI anpassen
                            </button>
                            {onClose ? (
                                <button
                                    type="button"
                                    onClick={onClose}
                                    className="text-xs text-gray-400 hover:text-white px-3 py-1.5 rounded-lg border border-[#333333]"
                                >
                                    Schließen
                                </button>
                            ) : null}
                        </div>
                    </div>

                    <div className="mt-4 flex flex-wrap gap-2 text-xs">
                        <span className="inline-flex items-center gap-1 px-2 py-1 rounded-lg bg-[#5B9DFF]/10 text-[#9EC5FF]">
                            <Sparkles size={12} /> {hudXp.toLocaleString()} XP
                        </span>
                        <span className="inline-flex items-center gap-1 px-2 py-1 rounded-lg bg-amber-500/10 text-amber-200">
                            <Flame size={12} /> {hudStreak} Tage Streak
                        </span>
                        <span className="inline-flex items-center gap-1.5 px-2 py-1 rounded-lg border border-[#333333] text-gray-400">
                            Tagesziel {dailyXp}/{DAILY_GOAL_XP} XP
                            <span className="w-16 h-1.5 rounded-full bg-[#1A1A1A] overflow-hidden">
                                <span
                                    className="block h-full bg-[#5B9DFF]"
                                    style={{ width: `${Math.min(100, Math.round((100 * dailyXp) / DAILY_GOAL_XP))}%` }}
                                />
                            </span>
                        </span>
                    </div>

                    <div className="mt-6 flex flex-wrap items-end gap-4">
                        <div className="min-w-[140px]">
                            <p className="text-xs text-gray-500 mb-1">Bereitschaft</p>
                            <p className="text-3xl font-semibold text-[#5B9DFF]">{readiness}%</p>
                        </div>
                        <div className="flex-1 min-w-[180px]">
                            <div className="h-2 rounded-full bg-[#1A1A1A] overflow-hidden border border-[#333333]">
                                <div className="h-full bg-[#5B9DFF] transition-all duration-300" style={{ width: `${readiness}%` }} />
                            </div>
                            <p className="text-[11px] text-gray-500 mt-1">
                                {completedLessonSet.size}/{flatSteps.length} Lektionen ·{" "}
                                {local.progress?.practice_sessions || 0} Extra-Übungen
                                {local.progress?.exam_best_score != null
                                    ? ` · Klausur-Best ${local.progress.exam_best_score}%`
                                    : ""}
                                {savingProgress ? " · speichern…" : ""}
                            </p>
                        </div>
                    </div>

                    <div className="mt-5 rounded-xl border border-indigo-500/40 bg-indigo-500/10 p-4 space-y-3">
                        <div className="flex items-center gap-2">
                            <BrainCircuit size={18} className="text-indigo-300" />
                            <div>
                                <p className="text-sm font-semibold text-white">Intensive Lernsession</p>
                                <p className="text-[11px] text-indigo-200/80">Tiefes Lernen — halbe bis eineinhalb Stunden am Stück</p>
                            </div>
                        </div>
                        <p className="text-[11px] text-gray-400">
                            Standard: offene (noch nicht fertige) Lektionen. Alternativ Lektionen manuell wählen oder per
                            Text beschreiben, was du lernen willst.
                        </p>
                        <div className="flex flex-wrap gap-2">
                            <button
                                type="button"
                                onClick={() => setDeepScopeMode("open")}
                                className={`px-3 py-2 rounded-lg text-xs font-medium border min-h-[40px] ${
                                    deepScopeMode === "open"
                                        ? "bg-indigo-500 text-white border-indigo-500"
                                        : "border-[#3E3E3E] text-gray-300"
                                }`}
                            >
                                Offene Lektionen ({incompleteLessonIds.length})
                            </button>
                            <button
                                type="button"
                                onClick={() => {
                                    setDeepScopeMode("pick");
                                    if (deepLessonIds.length === 0) {
                                        setDeepLessonIds(
                                            incompleteLessonIds.length
                                                ? incompleteLessonIds
                                                : flatSteps.map((s) => s.lesson.id)
                                        );
                                    }
                                }}
                                className={`px-3 py-2 rounded-lg text-xs font-medium border min-h-[40px] ${
                                    deepScopeMode === "pick"
                                        ? "bg-indigo-500 text-white border-indigo-500"
                                        : "border-[#3E3E3E] text-gray-300"
                                }`}
                            >
                                Lektionen wählen
                            </button>
                        </div>
                        {deepScopeMode === "pick" ? (
                            <div className="max-h-48 overflow-y-auto rounded-lg border border-[#333333] bg-[#1A1A1A]/80 p-2 space-y-2">
                                {chapters.map((ch) => (
                                    <div key={ch.id} className="space-y-1">
                                        <p className="text-[11px] font-semibold text-indigo-200/90 px-1">{ch.title}</p>
                                        {ch.lessons.map((l, li) => {
                                            const done = completedLessonSet.has(l.id);
                                            const checked = deepLessonIds.includes(l.id);
                                            const preview =
                                                (l.teach || l.check?.prompt || `Blatt ${li + 1}`)
                                                    .replace(/\s+/g, " ")
                                                    .trim()
                                                    .slice(0, 64) || `Blatt ${li + 1}`;
                                            return (
                                                <label
                                                    key={l.id}
                                                    className="flex items-start gap-2 px-1.5 py-1 rounded-md hover:bg-[#1A1F2A] cursor-pointer text-xs text-gray-300"
                                                >
                                                    <input
                                                        type="checkbox"
                                                        checked={checked}
                                                        onChange={() => {
                                                            setDeepLessonIds((prev) =>
                                                                checked
                                                                    ? prev.filter((id) => id !== l.id)
                                                                    : [...prev, l.id]
                                                            );
                                                        }}
                                                        className="mt-0.5 accent-indigo-500"
                                                    />
                                                    <span className="min-w-0 flex-1">
                                                        <span className="text-gray-200">{li + 1}. {preview}</span>
                                                        {done ? (
                                                            <span className="text-gray-500"> · fertig</span>
                                                        ) : (
                                                            <span className="text-amber-200/80"> · offen</span>
                                                        )}
                                                    </span>
                                                </label>
                                            );
                                        })}
                                    </div>
                                ))}
                                {flatSteps.length === 0 ? (
                                    <p className="text-[11px] text-gray-500 px-1">Noch keine Lektionen im Pfad.</p>
                                ) : null}
                                <div className="flex flex-wrap gap-2 pt-1 px-1">
                                    <button
                                        type="button"
                                        onClick={() => setDeepLessonIds(incompleteLessonIds)}
                                        className="text-[11px] text-indigo-200 hover:text-white"
                                    >
                                        Nur offene
                                    </button>
                                    <button
                                        type="button"
                                        onClick={() => setDeepLessonIds(flatSteps.map((s) => s.lesson.id))}
                                        className="text-[11px] text-indigo-200 hover:text-white"
                                    >
                                        Alle
                                    </button>
                                    <button
                                        type="button"
                                        onClick={() => setDeepLessonIds([])}
                                        className="text-[11px] text-gray-400 hover:text-white"
                                    >
                                        Keine
                                    </button>
                                </div>
                            </div>
                        ) : (
                            <p className="text-[11px] text-indigo-100/70">
                                {incompleteLessonIds.length > 0
                                    ? `${incompleteLessonIds.length} offene Lektion${incompleteLessonIds.length === 1 ? "" : "en"} werden priorisiert.`
                                    : "Alles fertig — Session wird als Wiederholung gebaut."}
                            </p>
                        )}
                        <div>
                            <label className="text-[11px] text-gray-400">Was willst du lernen? (optional)</label>
                            <textarea
                                value={deepFocus}
                                onChange={(e) => setDeepFocus(e.target.value)}
                                rows={2}
                                placeholder='z. B. „Pointer und Speicher in C“ oder „nur die schwierigen Übungen“'
                                className="mt-1 w-full rounded-xl border border-[#333333] bg-[#181818] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-indigo-400/40"
                            />
                        </div>
                        <div className="flex flex-wrap gap-2">
                            {DEEP_BUDGETS.map((m) => (
                                <button
                                    key={m}
                                    type="button"
                                    onClick={() => setDeepBudget(m)}
                                    className={`px-3 py-2 rounded-lg text-xs font-medium border min-h-[40px] ${
                                        deepBudget === m
                                            ? "bg-indigo-500 text-white border-indigo-500"
                                            : "border-[#3E3E3E] text-gray-300"
                                    }`}
                                >
                                    {m === 30 ? "½ Std" : m === 45 ? "¾ Std" : m === 60 ? "1 Std" : "1½ Std"} ({m} Min)
                                </button>
                            ))}
                        </div>
                        <div className="flex flex-wrap gap-2">
                            <button
                                type="button"
                                onClick={() => void generateDeepSession()}
                                disabled={deepBusy}
                                className="inline-flex items-center gap-2 px-4 py-2.5 rounded-xl bg-indigo-500 hover:bg-indigo-600 text-white text-sm font-semibold disabled:opacity-50 min-h-[44px]"
                            >
                                {deepBusy ? <Loader2 size={16} className="animate-spin" /> : <Sparkles size={16} />}
                                {deepBusy ? "Session wird erstellt…" : `${deepBudget}-Min-Session starten`}
                            </button>
                            {activeDeepSession ? (
                                <button
                                    type="button"
                                    onClick={() => startDeepSession(activeDeepSession)}
                                    className="inline-flex items-center gap-2 px-4 py-2.5 rounded-xl border border-indigo-400/40 text-indigo-200 text-sm font-medium min-h-[44px]"
                                >
                                    <Play size={16} />
                                    Letzte fortsetzen ({activeDeepSession.target_minutes} Min)
                                </button>
                            ) : null}
                        </div>
                    </div>

                    <div className="mt-4 flex flex-wrap gap-2">
                        {local.progress?.learn_checkpoint?.lesson_ids?.length ? (
                            <button
                                type="button"
                                onClick={() => resumeLearnCheckpoint()}
                                disabled={busyPractice}
                                className="inline-flex items-center justify-center gap-2 px-5 py-3 rounded-xl bg-amber-500/20 border border-amber-400/40 text-amber-100 hover:bg-amber-500/30 font-semibold disabled:opacity-50 transition-colors min-h-[48px]"
                            >
                                <Play size={18} />
                                Weiterlernen
                            </button>
                        ) : null}
                        <button
                            type="button"
                            onClick={startLearn}
                            disabled={busyPractice || flatSteps.length === 0}
                            className="inline-flex items-center justify-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white font-semibold disabled:opacity-50 transition-colors min-h-[48px]"
                        >
                            <Play size={18} />
                            {local.progress?.learn_checkpoint?.lesson_ids?.length
                                ? "Neu starten"
                                : "Kurzer Lernpfad"}
                        </button>
                        {exam && exam.questions.length > 0 ? (
                            <button
                                type="button"
                                onClick={openExamPicker}
                                className="inline-flex items-center justify-center gap-2 px-5 py-3 rounded-xl border border-[#5B9DFF]/40 text-[#9EC5FF] hover:bg-[#5B9DFF]/10 font-semibold min-h-[48px]"
                            >
                                <ClipboardList size={18} />
                                Probeklausur
                            </button>
                        ) : null}
                    </div>

                    <div className="mt-4 space-y-2">
                        <p className="text-xs text-gray-500">Lernmenü — so starten:</p>
                        <div className="flex flex-wrap gap-2">
                            <button
                                type="button"
                                disabled={busyPractice || flatSteps.length === 0}
                                onClick={() => startLearnWithMode("concepts")}
                                className="px-3 py-2 rounded-lg text-sm border border-[#333333] text-gray-300 hover:bg-[#243044] inline-flex items-center gap-1.5 min-h-[40px] disabled:opacity-50"
                            >
                                <BookOpen size={14} /> Nur Zusammenhang
                            </button>
                            <button
                                type="button"
                                disabled={busyPractice || flatSteps.length === 0}
                                onClick={() => startLearnWithMode("flashcards")}
                                className="px-3 py-2 rounded-lg text-sm border border-[#333333] text-gray-300 hover:bg-[#243044] inline-flex items-center gap-1.5 min-h-[40px] disabled:opacity-50"
                            >
                                <Layers size={14} /> Nur Karteikarten
                            </button>
                            <button
                                type="button"
                                disabled={busyPractice || flatSteps.length === 0}
                                onClick={() => startLearnWithMode("mix")}
                                className="px-3 py-2 rounded-lg text-sm border border-[#333333] text-gray-300 hover:bg-[#243044] inline-flex items-center gap-1.5 min-h-[40px] disabled:opacity-50"
                            >
                                <Play size={14} /> Zusammenhang + Karten
                            </button>
                        </div>
                        <div className="flex flex-wrap gap-1.5">
                            {(
                                [
                                    ["theory", "Theorie"],
                                    ["balanced", "Ausgewogen"],
                                    ["practice", "Praxis"],
                                ] as const
                            ).map(([k, label]) => (
                                <button
                                    key={k}
                                    type="button"
                                    onClick={() => void saveSettingsOnly({ ...settings, focus_mode: k })}
                                    className={`px-2.5 py-1.5 rounded-lg text-[11px] border ${
                                        settings.focus_mode === k
                                            ? "bg-[#5B9DFF]/20 border-[#5B9DFF]/45 text-[#E8F1FF]"
                                            : "border-[#333333] text-gray-400 hover:text-white"
                                    }`}
                                >
                                    {label}
                                </button>
                            ))}
                        </div>
                    </div>

                    <div className="mt-4 flex flex-wrap gap-2 items-center">
                        <span className="text-xs text-gray-500 mr-1">Vorhandenes öffnen:</span>
                        <button
                            type="button"
                            onClick={() => onStartPractice("quiz")}
                            className="px-3 py-2 rounded-lg text-sm border border-[#333333] text-gray-300 hover:bg-[#243044] inline-flex items-center gap-1.5 min-h-[40px]"
                        >
                            <HelpCircle size={14} /> Quiz
                        </button>
                        <button
                            type="button"
                            onClick={() => onStartPractice("flashcards")}
                            className="px-3 py-2 rounded-lg text-sm border border-[#333333] text-gray-300 hover:bg-[#243044] inline-flex items-center gap-1.5 min-h-[40px]"
                        >
                            <Layers size={14} /> Karteikarten
                        </button>
                    </div>
                </div>
            </div>

            {error ? (
                <div className="rounded-xl border border-red-500/30 bg-red-500/10 text-red-300 text-sm px-4 py-3">{error}</div>
            ) : null}

            <div className="space-y-3">
                <h3 className="text-sm font-semibold text-gray-300 flex items-center gap-2">
                    <BookOpen size={16} /> Lernpfad
                </h3>
                {settings.material_profile?.subject_label ? (
                    <p className="text-[11px] text-indigo-200/90">
                        Material: {settings.material_profile.subject_label}
                        {settings.material_profile.summary ? ` — ${settings.material_profile.summary}` : ""}
                    </p>
                ) : null}
                <p className="text-[11px] text-gray-500">
                    {settings.learn_content_mode === "concepts"
                        ? "Nur Lehrbuch → Wissenstest"
                        : settings.learn_content_mode === "flashcards"
                          ? "Nur Karteikarten → Wissenstest"
                          : "Lehrbuch + Karteikarten → Wissenstest"}
                    {" · "}
                    {settings.question_frequency === "compact"
                        ? "Fragen nach jedem Thema"
                        : settings.question_frequency === "chapter_end"
                          ? "Wissenstest am Kapitelende"
                          : "Wissenstest nach 3–4 Themen (gebündelt)"}
                    {settings.scope === "exam_week" || settings.unlock_all_chapters ? (
                        <>
                            {" · "}
                            {settings.scope_label || "Prüfungswoche"}
                            {settings.min_chapters && settings.max_chapters
                                ? ` · ${settings.min_chapters}–${settings.max_chapters} Themenblöcke`
                                : ""}
                            {" · alle Kapitel offen"}
                        </>
                    ) : settings.scope === "compact" ? (
                        <>{" · "}Kompakt</>
                    ) : null}
                </p>
                {chapters.length === 0 ? (
                    <div className="rounded-xl border border-dashed border-[#333333] bg-[#1A1F2A] p-6 text-center text-gray-400 text-sm">
                        Noch keine Kapitel. Material hochladen und Smart Learning erneut generieren.
                    </div>
                ) : (
                    chapters.map((ch, chi) => {
                        const prevDone =
                            chi === 0 ||
                            chapters.slice(0, chi).every((p) => p.lessons.length > 0 && p.lessons.every((l) => completedLessonSet.has(l.id)));
                        const locked = settings.unlock_all_chapters ? false : !prevDone;
                        const doneLessons = ch.lessons.filter((l) => completedLessonSet.has(l.id)).length;
                        const chapterDone = ch.lessons.length > 0 && doneLessons === ch.lessons.length;
                        return (
                            <div
                                key={ch.id}
                                className={`w-full text-left rounded-xl border px-4 py-3.5 ${
                                    locked
                                        ? "border-[#333333] bg-[#1A1A1A] opacity-60"
                                        : "border-[#333333] bg-[#1A1F2A]"
                                }`}
                            >
                                <div className="flex items-start gap-3">
                                    {locked ? (
                                        <Lock size={16} className="text-gray-500 shrink-0 mt-0.5" />
                                    ) : (
                                        <BrainCircuit size={16} className="text-[#5B9DFF] shrink-0 mt-0.5" />
                                    )}
                                    <div className="flex-1 min-w-0 space-y-2">
                                        <div className="flex items-center gap-2 flex-wrap">
                                            <p className="text-sm font-medium text-white truncate flex-1 min-w-[8rem]">
                                                {ch.title}
                                            </p>
                                            <span className="flex items-center gap-1 shrink-0">
                                                {ch.lessons.map((l, li) => (
                                                    <span
                                                        key={l.id}
                                                        className={`h-1.5 w-1.5 rounded-full ${
                                                            completedLessonSet.has(l.id) ? "bg-[#5B9DFF]" : "bg-[#3E3E3E]"
                                                        }`}
                                                        title={`Blatt ${li + 1}`}
                                                    />
                                                ))}
                                            </span>
                                            {chapterDone ? <CheckCircle2 size={16} className="text-green-400 shrink-0" /> : null}
                                        </div>
                                        <p className="text-[11px] text-gray-500">
                                            {doneLessons}/{ch.lessons.length || 0} Lektionen
                                        </p>
                                        {ch.summary ? (
                                            <MathMarkdown compact className="text-xs text-gray-400 line-clamp-4">
                                                {ch.summary}
                                            </MathMarkdown>
                                        ) : null}
                                        {ch.key_points?.length ? keyPointChips(ch.key_points) : null}
                                        {!locked && !chapterDone ? (
                                            <div className="flex flex-wrap gap-2 pt-1">
                                                <button
                                                    type="button"
                                                    onClick={() => startChapter(ch.id)}
                                                    className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg bg-[#5B9DFF]/15 border border-[#5B9DFF]/35 text-[#9EC5FF] text-xs font-medium hover:bg-[#5B9DFF]/25"
                                                >
                                                    <Play size={12} /> Lernen
                                                </button>
                                                <button
                                                    type="button"
                                                    onClick={() => {
                                                        void saveSettingsOnly({ ...settings, learn_content_mode: "concepts" });
                                                        startChapter(ch.id, { contentMode: "concepts" });
                                                    }}
                                                    className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg border border-[#333333] text-gray-300 text-xs font-medium hover:bg-[#243044]"
                                                >
                                                    <BookOpen size={12} /> Nur Zusammenhang
                                                </button>
                                            </div>
                                        ) : null}
                                        {!locked && ch.lessons.length > 0 ? (
                                            <ul className="space-y-1 pt-1 border-t border-[#333333]/80">
                                                {ch.lessons.map((l, li) => {
                                                    const done = completedLessonSet.has(l.id);
                                                    const preview =
                                                        (l.teach || l.check?.prompt || `Blatt ${li + 1}`)
                                                            .replace(/\s+/g, " ")
                                                            .trim()
                                                            .slice(0, 90) || `Blatt ${li + 1}`;
                                                    return (
                                                        <li key={l.id}>
                                                            <button
                                                                type="button"
                                                                disabled={done}
                                                                onClick={() => void startLesson(l.id)}
                                                                className={`w-full flex items-center gap-2 text-left text-xs rounded-md px-1.5 py-1.5 ${
                                                                    done
                                                                        ? "text-gray-500 cursor-default"
                                                                        : "text-gray-300 hover:bg-[#243044] hover:text-white"
                                                                }`}
                                                            >
                                                                <span
                                                                    className={`h-1.5 w-1.5 rounded-full shrink-0 ${
                                                                        done ? "bg-[#5B9DFF]" : "bg-[#3E3E3E]"
                                                                    }`}
                                                                />
                                                                <span className="flex-1 min-w-0 truncate">
                                                                    {li + 1}. {preview}
                                                                    {done ? " · fertig" : ""}
                                                                </span>
                                                                {!done ? (
                                                                    <span className="text-[#9EC5FF] shrink-0">Öffnen</span>
                                                                ) : null}
                                                            </button>
                                                        </li>
                                                    );
                                                })}
                                            </ul>
                                        ) : null}
                                    </div>
                                </div>
                            </div>
                        );
                    })
                )}
            </div>

            {customizeOpen ? (
                <div className="fixed inset-0 z-[150] bg-black/70 backdrop-blur-sm flex items-center justify-center p-4">
                    <div className="w-full max-w-lg rounded-2xl border border-[#3E3E3E] bg-[#202020] shadow-2xl overflow-hidden">
                        <div className="p-5 border-b border-[#3E3E3E] flex items-center justify-between gap-3">
                            <div>
                                <h3 className="text-base font-semibold text-white flex items-center gap-2">
                                    <Sparkles size={16} className="text-[#5B9DFF]" /> Mit KI anpassen
                                </h3>
                                <p className="text-[11px] text-gray-500 mt-1">
                                    Einstellungen speichern oder Lernpfad neu generieren (längere Lehrbuch-Lektionen erst nach Neu-Generieren)
                                </p>
                            </div>
                            <button
                                type="button"
                                disabled={customizeBusy}
                                onClick={() => setCustomizeOpen(false)}
                                className="text-gray-400 hover:text-white text-sm"
                            >
                                Schließen
                            </button>
                        </div>
                        <div className="p-5 space-y-4 max-h-[70vh] overflow-y-auto">
                            <div>
                                <label className="text-[11px] uppercase tracking-wide text-gray-500">Freitext-Prompt</label>
                                <textarea
                                    value={draftSettings.custom_prompt || ""}
                                    onChange={(e) => setDraftSettings((s) => ({ ...s, custom_prompt: e.target.value }))}
                                    rows={3}
                                    placeholder='z. B. "Fokussiere mehr auf C-Pointer und Speicherverwaltung"'
                                    className="mt-1.5 w-full rounded-xl border border-[#3E3E3E] bg-[#2E2E2E] px-3 py-2 text-sm text-white focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                />
                            </div>
                            <div>
                                <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Schwierigkeit</p>
                                <div className="flex flex-wrap gap-2">
                                    {(
                                        [
                                            ["basics", "Grundlagen"],
                                            ["exam", "Klausurniveau"],
                                            ["hard", "Schwer"],
                                        ] as const
                                    ).map(([k, label]) => (
                                        <button
                                            key={k}
                                            type="button"
                                            onClick={() => setDraftSettings((s) => ({ ...s, difficulty: k }))}
                                            className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                draftSettings.difficulty === k
                                                    ? "bg-[#5B9DFF] text-white border-[#5B9DFF]"
                                                    : "border-[#3E3E3E] text-gray-300"
                                            }`}
                                        >
                                            {label}
                                        </button>
                                    ))}
                                </div>
                            </div>
                            <div>
                                <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Fragen-Frequenz</p>
                                <div className="flex flex-wrap gap-2">
                                    {(
                                        [
                                            ["standard", "Standard (3–4)"],
                                            ["compact", "Kompakt (jedes Thema)"],
                                            ["chapter_end", "Kapitelende"],
                                        ] as const
                                    ).map(([k, label]) => (
                                        <button
                                            key={k}
                                            type="button"
                                            onClick={() => setDraftSettings((s) => ({ ...s, question_frequency: k }))}
                                            className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                draftSettings.question_frequency === k
                                                    ? "bg-[#5B9DFF] text-white border-[#5B9DFF]"
                                                    : "border-[#3E3E3E] text-gray-300"
                                            }`}
                                        >
                                            {label}
                                        </button>
                                    ))}
                                </div>
                            </div>
                            <div>
                                <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Fokus</p>
                                <div className="flex flex-wrap gap-2">
                                    {(
                                        [
                                            ["theory", "Theorie-lastig"],
                                            ["balanced", "Ausgewogen"],
                                            ["practice", "Praxis-lastig"],
                                        ] as const
                                    ).map(([k, label]) => (
                                        <button
                                            key={k}
                                            type="button"
                                            onClick={() => setDraftSettings((s) => ({ ...s, focus_mode: k }))}
                                            className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                draftSettings.focus_mode === k
                                                    ? "bg-[#5B9DFF] text-white border-[#5B9DFF]"
                                                    : "border-[#3E3E3E] text-gray-300"
                                            }`}
                                        >
                                            {label}
                                        </button>
                                    ))}
                                </div>
                            </div>
                            <div>
                                <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1.5">Lerninhalt</p>
                                <div className="flex flex-wrap gap-2">
                                    {(
                                        [
                                            ["concepts", "Nur Lehrbuch"],
                                            ["flashcards", "Nur Karteikarten"],
                                            ["mix", "Lehrbuch + Karten"],
                                        ] as const
                                    ).map(([k, label]) => (
                                        <button
                                            key={k}
                                            type="button"
                                            onClick={() => setDraftSettings((s) => ({ ...s, learn_content_mode: k }))}
                                            className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                (draftSettings.learn_content_mode || "mix") === k
                                                    ? "bg-[#5B9DFF] text-white border-[#5B9DFF]"
                                                    : "border-[#3E3E3E] text-gray-300"
                                            }`}
                                        >
                                            {label}
                                        </button>
                                    ))}
                                </div>
                                <p className="text-[11px] text-gray-500 mt-1.5">
                                    Steuert „Jetzt lernen“: erst Konzepte und/oder Karten, danach der Wissenstest.
                                </p>
                            </div>
                        </div>
                        <div className="p-5 border-t border-[#3E3E3E] flex flex-col sm:flex-row gap-2">
                            <button
                                type="button"
                                disabled={customizeBusy}
                                onClick={async () => {
                                    await saveSettingsOnly(draftSettings);
                                    setCustomizeOpen(false);
                                }}
                                className="flex-1 py-2.5 rounded-xl border border-[#3E3E3E] text-gray-300 text-sm font-medium"
                            >
                                Nur speichern
                            </button>
                            <button
                                type="button"
                                disabled={customizeBusy}
                                onClick={() => void regenerateWithSettings(draftSettings)}
                                className="flex-1 py-2.5 rounded-xl bg-[#5B9DFF] text-white text-sm font-semibold inline-flex items-center justify-center gap-2 disabled:opacity-50"
                            >
                                {customizeBusy ? <Loader2 size={15} className="animate-spin" /> : <Sparkles size={15} />}
                                Lernpfad neu generieren
                            </button>
                        </div>
                    </div>
                </div>
            ) : null}
        </div>
    );
}
