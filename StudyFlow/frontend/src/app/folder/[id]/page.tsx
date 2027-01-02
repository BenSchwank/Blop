"use client";

import React, { useState, useEffect, useRef, useCallback } from "react";
import { useRouter, useParams } from "next/navigation";
import { ArrowLeft, FileText, MoreVertical, Plus, Loader2, Youtube, Upload, BrainCircuit, X, HelpCircle, Layers, FileOutput, Calendar, Clock, BookOpen, Repeat, Maximize2, Edit, Download, ImageIcon, CheckCircle2, XCircle, ChevronDown, ChevronUp, ListTodo, ExternalLink, Shuffle, Mic, Video, Send, Link2, Inbox, Copy, ClipboardPaste, Trash2, Sparkles, RefreshCw } from "lucide-react";
import ReactMarkdown from 'react-markdown';
import remarkGfm from 'remark-gfm';
import remarkMath from 'remark-math';
import rehypeKatex from 'rehype-katex';
import 'katex/dist/katex.min.css';
import RichTextEditor from "@/components/RichTextEditor";
import MarkdownSplitEditor from "@/components/MarkdownSplitEditor";
import SmartLearningView, { normalizeSmartLearningContent } from "@/components/SmartLearningView";
import QuizSession, { type QuizQuestion as QuizSessionQuestion } from "@/components/QuizSession";
import FlashcardSession from "@/components/FlashcardSession";
import DocumentMarkdown from "@/components/DocumentMarkdown";
import DocumentToc from "@/components/DocumentToc";
import MathMarkdown from "@/components/MathMarkdown";
import FocusTopicsField, {
    buildFocusWithAttachments,
    type FocusTopicAttachment,
} from "@/components/FocusTopicsField";
import MarkdownPrintPortal from "@/components/MarkdownPrintPortal";
import FolderPageHeader from "@/components/folder/FolderPageHeader";
import FolderAiStudioBar, { type AiToolKey } from "@/components/folder/FolderAiStudioBar";
import SubfolderChipGrid from "@/components/folder/SubfolderChipGrid";
import FolderFileManager from "@/components/folder/FolderFileManager";
import {
    activeAiContextIds,
    defaultAiContextIds,
    isAiContextEligible,
    isArchived,
    materialCount as countActiveMaterials,
    thisWeekEligibleIds,
} from "@/lib/folderFileUtils";
import { extractMarkdownHeadings, isThinDocument, sanitizeDocumentMarkdown, splitTaskTime, stripLeadingTaskEmoji } from "@/lib/markdownHeadings";
import { awardXp } from "@/lib/xpClient";
import { registerAiJobAbort, unregisterAiJobAbort, abortAiJob, isAbortError } from "@/lib/aiJobAbortRegistry";
import { getSessionId, sessionHeaders } from "@/lib/session";
import { OVERLAY_FOLDER_KI_PANEL } from "@/constants/overlayLayout";
import { expireStaleActiveJobs, formatQueueAge, readQueueSnapshot, QUEUE_CANCEL_NOTE } from "@/lib/globalQueueStorage";
import FloatingChat from "@/components/FloatingChat";
import SelectionAiPanel from "@/components/SelectionAiPanel";
import { AiModelOptions } from "@/lib/aiModelOptions";
import { motion, AnimatePresence } from 'framer-motion';
import { marked } from 'marked';
import { DndContext, DragOverlay, closestCenter, DragStartEvent, DragEndEvent, useSensor, useSensors, MouseSensor } from '@dnd-kit/core';

interface FileData {
    id: string;
    name: string;
    type: string;
    created_at: string;
    content?: unknown;
    file_url?: string;
    archived?: boolean;
}

type FolderAncestor = { id: string; name: string };

function openYoutubeVideoInNewTab(videoId: string) {
    window.open(
        `https://www.youtube.com/watch?v=${encodeURIComponent(videoId)}`,
        "_blank",
        "noopener,noreferrer"
    );
}

/** AI POSTs must carry the session so long jobs don't look "logged out" afterwards. */
function aiFetchInit(body: Record<string, unknown>, signal?: AbortSignal): RequestInit {
    return {
        method: "POST",
        headers: sessionHeaders({ "Content-Type": "application/json" }),
        body: JSON.stringify(body),
        signal,
    };
}

function aiUrl(path: string): string {
    const sid = getSessionId();
    if (!sid) return path;
    const sep = path.includes("?") ? "&" : "?";
    return `${path}${sep}session_id=${encodeURIComponent(sid)}`;
}

/** YouTube imports are saved with display name `YouTube: {videoId}` (see backend main.py). */
function youtubeVideoIdFromTranscriptFile(file: Pick<FileData, "name" | "type">): string | null {
    if (file.type !== "transcript") return null;
    const name = (file.name || "").trim();
    const colon = /^YouTube:\s*([a-zA-Z0-9_-]{11})\s*$/i.exec(name);
    if (colon) return colon[1];
    const underscored = /^YouTube_([a-zA-Z0-9_-]{11})(?:\.txt)?$/i.exec(name);
    if (underscored) return underscored[1];
    return null;
}

function formatDateTime(value?: string): string {
    if (!value) return "Unbekannt";
    const date = new Date(value);
    if (Number.isNaN(date.getTime())) return value;
    return new Intl.DateTimeFormat("de-DE", {
        day: "2-digit",
        month: "2-digit",
        year: "numeric",
        hour: "2-digit",
        minute: "2-digit",
    }).format(date);
}

interface QuizQuestion {
    question: string;
    options?: string[];
    answer: string;
    explanation?: string;
    type?: string;
    accepted_answers?: string[];
    blanks?: string[];
}

type MaterialProfile = {
    subject?: string;
    subject_label?: string;
    summary?: string;
    learn_content_mode?: string;
    quiz_task_types?: string[];
    smart_check_types?: string[];
};

const AI_CREATION_TYPES = new Set([
    "summary",
    "repetition",
    "elaboration",
    "plan",
    "quiz",
    "flashcards",
    "smart_learning",
    "podcast",
]);

function isAiCreationFile(file: { type: string; name?: string }): boolean {
    if (AI_CREATION_TYPES.has(file.type)) return true;
    // KI-Lernvideos landen als type "video" mit typischem Namen
    if (file.type === "video" && /lernvideo|learning.?video/i.test(file.name || "")) return true;
    return false;
}

function partitionFolderFiles<T extends { type: string; name?: string }>(all: T[]): { materials: T[]; creations: T[] } {
    const materials: T[] = [];
    const creations: T[] = [];
    for (const f of all) {
        if (isAiCreationFile(f)) creations.push(f);
        else materials.push(f);
    }
    return { materials, creations };
}

interface SubfolderRow {
    id: string;
    name: string;
    created_at?: string;
    file_count?: number;
    parent_id?: string | null;
}

interface IncomingShareRequest {
    id: string;
    sender_username: string;
    file_id: string;
    file?: {
        id: string;
        name: string;
        type: string;
    };
}

type PlanTask = string | { description: string; completed?: boolean };

interface PlanDayRow {
    day: number | string;
    topic: string;
    goal: string;
    summary?: string;
    focus?: string;
    tasks?: PlanTask[];
}

interface FlashcardRow {
    front: string;
    back: string;
}

type FlashcardRating = 'leicht' | 'mittel' | 'schwer';

interface DocumentPatch {
    patch_description: string;
    apply_mode: 'append' | 'replace_section';
    section_hint?: string;
    new_text: string;
}

/** Normalizes FastAPI `detail` for toasts; admins get debug + optional fix link. */
function formatFastApiDetail(detail: unknown): string {
    const parsed = parseAiApiDetail(detail);
    return parsed.text;
}

function parseAiApiDetail(detail: unknown): {
    text: string;
    linkUrl?: string;
    linkLabel?: string;
} {
    const isAdmin =
        typeof window !== 'undefined' &&
        (localStorage.getItem('is_admin') === 'true' ||
            localStorage.getItem('username') === 'admin_');

    if (detail == null) return { text: '' };

    if (typeof detail === 'object' && !Array.isArray(detail)) {
        const d = detail as Record<string, unknown>;
        if (d.admin_debug && isAdmin) {
            const debug = String(d.debug || d.message || '');
            return {
                text: debug,
                linkUrl: typeof d.fix_url === 'string' ? d.fix_url : undefined,
                linkLabel: typeof d.fix_label === 'string' ? d.fix_label : undefined,
            };
        }
        if (typeof d.message === 'string') {
            return { text: d.message };
        }
        return { text: JSON.stringify(detail) };
    }

    const text = typeof detail === 'string' ? detail : String(detail);
    if (
        !isAdmin &&
        /429|quota|billing|credits are depleted|resource_exhausted|prepayment|AI Studio|platform\.openai|NO_API_KEY|api[_ ]?key/i.test(
            text
        )
    ) {
        return { text: 'Die KI ist gerade nicht verfügbar. Bitte versuche es später erneut.' };
    }
    // Admin: pull trailing "Label: https://..." into a clickable link
    if (isAdmin) {
        const m = text.match(/\n([^\n]+):\s*(https?:\/\/\S+)\s*$/);
        if (m) {
            return {
                text: text.slice(0, m.index).trim() || text,
                linkLabel: m[1].trim(),
                linkUrl: m[2].trim(),
            };
        }
    }
    return { text };
}


/** Keys used in isGenerating + API paths for quiz/flashcards/plan */
const AI_JOB_LABELS: Record<string, string> = {
    plan: 'Lernplan',
    quiz: 'Quiz',
    flashcards: 'Karteikarten',
    summary: 'Zusammenfassung',
    elaboration: 'Ausarbeitung',
    repetition: 'Wiederholung',
    podcast: 'Podcast',
    'learning-video': 'Lernvideo',
    'smart-learning': 'Smart Learning',
};

const LEARNING_VIDEO_SETTINGS_KEY = "blop_study_learning_video_settings_v1";
const PODCAST_SETTINGS_KEY = "blop_study_podcast_settings_v1";
const PODCAST_VOICES = [
    { id: "aoede", label: "Alex · warm & neugierig" },
    { id: "leda", label: "Mila · klar & jung" },
    { id: "zephyr", label: "Nora · hell & direkt" },
    { id: "puck", label: "Jonas · lebendig erzählend" },
    { id: "charon", label: "Sam · ruhig erklärend" },
    { id: "kore", label: "Lea · nachdenklich & warm" },
] as const;
const LEGACY_PODCAST_VOICE: Record<string, string> = {
    alloy: "aoede",
    echo: "charon",
    fable: "leda",
    onyx: "kore",
    nova: "zephyr",
    shimmer: "puck",
};

function normalizePodcastVoice(value: string, fallback: string) {
    const key = value.trim().toLowerCase();
    const mapped = LEGACY_PODCAST_VOICE[key] || key;
    return PODCAST_VOICES.some((voice) => voice.id === mapped) ? mapped : fallback;
}
const OPENAI_TTS_VOICES = ["alloy", "echo", "fable", "onyx", "nova", "shimmer"] as const;

function isAiContextSourceFile(f: Pick<FileData, "type" | "archived">): boolean {
    return isAiContextEligible(f);
}

function fileTypeSupportsPromptRefine(t: string): boolean {
    return ['summary', 'repetition', 'elaboration', 'plan', 'quiz', 'flashcards', 'transcript'].includes(t);
}

function getRefineModalCopy(type: string): { title: string; placeholder: string } {
    const map: Record<string, { title: string; placeholder: string }> = {
        quiz: {
            title: 'Quiz mit Prompt anpassen',
            placeholder: 'z. B. mehr Rechenaufgaben, andere Schwierigkeit, kürzere Fragen …',
        },
        flashcards: {
            title: 'Karteikarten mit Prompt anpassen',
            placeholder: 'z. B. mehr Definitionen, kürzere Antworten, anderer Fokus …',
        },
        plan: {
            title: 'Lernplan mit Prompt anpassen',
            placeholder: 'z. B. mehr Zeit für bestimmte Tage, andere Aufteilung, Ruhetage …',
        },
        transcript: {
            title: 'Transkript mit Prompt anpassen',
            placeholder: 'z. B. Abschnitte kürzen, Fachbegriffe klären, Struktur verbessern …',
        },
        summary: {
            title: 'Zusammenfassung mit Prompt anpassen',
            placeholder: 'z. B. mehr Beispiele, klarere Struktur, kürzer fassen …',
        },
        repetition: {
            title: 'Wiederholung mit Prompt anpassen',
            placeholder: 'z. B. mehr Übungen, anderer Aufbau …',
        },
        elaboration: {
            title: 'Ausarbeitung mit Prompt anpassen',
            placeholder: 'z. B. Abschnitt ausführlicher, mehr Beispiele, Sprache klarer …',
        },
    };
    return map[type] || { title: 'Inhalt mit Prompt anpassen', placeholder: 'Beschreibe, was geändert werden soll …' };
}

const QuizViewer = ({ questions }: { questions: QuizQuestion[] }) => (
    <QuizSession
        questions={questions as QuizSessionQuestion[]}
        onComplete={(correct) => {
            const xp = 10 + Math.max(0, correct) * 2;
            void awardXp(xp, "quiz");
        }}
    />
);

async function pollCoreAiJob(jobId: string, username: string, signal: AbortSignal): Promise<any> {
    const pollMs = 2000;
    const maxPolls = 450;
    for (let i = 0; i < maxPolls; i++) {
        if (signal.aborted) throw new DOMException("Aborted", "AbortError");
        await new Promise((r) => setTimeout(r, pollMs));
        if (signal.aborted) throw new DOMException("Aborted", "AbortError");
        const sid = typeof window !== "undefined" ? localStorage.getItem("session_id") || "" : "";
        const st = await fetch(
            `/api/ai/jobs/status/${encodeURIComponent(jobId)}?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`,
            { signal, headers: sid ? { "X-Session-Id": sid } : undefined }
        );
        if (!st.ok) {
            let msg = `HTTP ${st.status}`;
            try {
                const err = await st.json();
                msg = formatFastApiDetail(err.detail) || msg;
            } catch {
                /* ignore */
            }
            throw new Error(msg);
        }
        const j = (await st.json()) as { status?: string; detail?: string };
        if (j.status === "done") return j;
        if (j.status === "error") throw new Error(j.detail || "Fehler bei der Erstellung.");
    }
    throw new Error("Zeitüberschreitung — bitte später in den Dateien nachsehen.");
}

async function readGeneratedAiPayload(
    res: Response,
    username: string,
    signal: AbortSignal
): Promise<any | null> {
    if (res.status === 202) {
        const start = await res.json().catch(() => ({} as { job_id?: string }));
        const jid = start?.job_id;
        if (!jid) throw new Error("Keine Job-ID vom Server.");
        return pollCoreAiJob(String(jid), username, signal);
    }
    if (!res.ok) return null;
    return res.json();
}

export default function FolderPage() {
    const router = useRouter();
    const params = useParams();
    const folderId = params?.id as string;
    const [files, setFiles] = useState<FileData[]>([]);
    const [folderName, setFolderName] = useState("");
    const [folderAncestors, setFolderAncestors] = useState<FolderAncestor[]>([]);
    const [selectedFileIds, setSelectedFileIds] = useState<Set<string>>(new Set());
    const [loading, setLoading] = useState(true);
    const [filesLoadError, setFilesLoadError] = useState<string | null>(null);

    // Upload / Action States
    const [isUploadOpen, setIsUploadOpen] = useState(false);
    const [uploadType, setUploadType] = useState<'pdf' | 'youtube' | 'audio' | 'image' | 'document'>('pdf');
    const [filesToUpload, setFilesToUpload] = useState<File[]>([]);
    const [youtubeUrl, setYoutubeUrl] = useState("");
    const [isProcessing, setIsProcessing] = useState(false);

    // Audio Recording State
    const [isRecording, setIsRecording] = useState(false);
    const [mediaRecorder, setMediaRecorder] = useState<MediaRecorder | null>(null);
    const [recordingTime, setRecordingTime] = useState(0);
    const audioTimerRef = useRef<ReturnType<typeof setTimeout> | null>(null);
    const [audioBlob, setAudioBlob] = useState<Blob | null>(null);

    // AI Generation States (parallel: each job type may run once at a time; different types in parallel)
    const [isGenerating, setIsGenerating] = useState<string[]>([]);
    /** null = all context-source files included */
    const [aiContextIncludedIds, setAiContextIncludedIds] = useState<string[] | null>(null);
    const [savingAiContext, setSavingAiContext] = useState(false);
    const [completedAiJobs, setCompletedAiJobs] = useState<
        { id: string; jobKey: string; label: string; ok: boolean; fileId?: string }[]
    >([]);
    const [aiJobsPanelExpanded, setAiJobsPanelExpanded] = useState(true);
    const [queueNow, setQueueNow] = useState(() => Date.now());
    const [isEditingFile, setIsEditingFile] = useState(false);

    // Toast notification (replaces all showToast() calls)
    const [toast, setToast] = useState<{
        msg: string;
        type: 'error' | 'info' | 'success';
        linkUrl?: string;
        linkLabel?: string;
    } | null>(null);
    const showToast = (
        msg: string,
        type: 'error' | 'info' | 'success' = 'error',
        extra?: { linkUrl?: string; linkLabel?: string }
    ) => {
        setToast({ msg, type, linkUrl: extra?.linkUrl, linkLabel: extra?.linkLabel });
        setTimeout(() => setToast(null), extra?.linkUrl ? 20000 : 6000);
    };
    const showApiErrorToast = (detail: unknown, fallback = 'Ein Fehler ist aufgetreten.') => {
        const parsed = parseAiApiDetail(detail);
        showToast(parsed.text || fallback, 'error', {
            linkUrl: parsed.linkUrl,
            linkLabel: parsed.linkLabel,
        });
    };

    const registerAiJobFinished = useCallback((jobKey: string, ok: boolean, fileId?: string) => {
        const label = AI_JOB_LABELS[jobKey] || jobKey;
        const id = `${jobKey}_${Date.now()}_${Math.random().toString(36).slice(2, 9)}`;
        setCompletedAiJobs((prev) => [{ id, jobKey, label, ok, fileId }, ...prev].slice(0, 12));
        window.setTimeout(() => {
            setCompletedAiJobs((prev) => prev.filter((j) => j.id !== id));
        }, 45000);
    }, []);

    const upsertGeneratedFile = (file: FileData) => {
        setFiles((prev) => {
            const next = [...prev];
            const byId = next.findIndex((f) => f.id === file.id);
            if (byId >= 0) {
                next[byId] = file;
                return next;
            }
            if (file.type === 'quiz' || file.type === 'flashcards' || file.type === 'smart_learning') {
                const byType = next.findIndex((f) => f.type === file.type);
                if (byType >= 0) {
                    next[byType] = file;
                    return next;
                }
            }
            return [file, ...next];
        });
    };

    const publishGlobalQueueSnapshot = (
        activeJobs: { id: string; label: string; folderId: string; startedAt: number }[],
        recentJobs: { id: string; label: string; folderId: string; ok: boolean; finishedAt: number; errorMessage?: string }[]
    ) => {
        if (typeof window === 'undefined') return;
        const snapshot = {
            updatedAt: Date.now(),
            active: activeJobs,
            recent: recentJobs.slice(0, 15),
        };
        localStorage.setItem('blop_global_queue', JSON.stringify(snapshot));
        window.dispatchEvent(new Event('blop_global_queue_updated'));
    };

    const queueStart = (jobKey: string) => {
        if (typeof window === 'undefined') return;
        const id = `${folderId}:${jobKey}`;
        let snapshot: any = { active: [], recent: [] };
        try {
            snapshot = JSON.parse(localStorage.getItem('blop_global_queue') || '{"active":[],"recent":[]}');
        } catch {
            snapshot = { active: [], recent: [] };
        }
        const active = (snapshot.active || []).filter((j: any) => j.id !== id);
        active.push({ id, label: AI_JOB_LABELS[jobKey] || jobKey, folderId, startedAt: Date.now() });
        const recentFiltered = (snapshot.recent || []).filter(
            (j: any) => typeof j?.id === 'string' && !j.id.startsWith(`${id}:`)
        );
        publishGlobalQueueSnapshot(active, recentFiltered);
    };

    const queueFinish = (jobKey: string, ok: boolean, errorMessage?: string) => {
        if (typeof window === 'undefined') return;
        const id = `${folderId}:${jobKey}`;
        let snapshot: any = { active: [], recent: [] };
        try {
            snapshot = JSON.parse(localStorage.getItem('blop_global_queue') || '{"active":[],"recent":[]}');
        } catch {
            snapshot = { active: [], recent: [] };
        }
        const active = (snapshot.active || []).filter((j: any) => j.id !== id);
        const trimmed =
            ok || !errorMessage
                ? undefined
                : errorMessage === "Abgebrochen"
                  ? QUEUE_CANCEL_NOTE
                  : errorMessage.length > 280
                    ? `${errorMessage.slice(0, 277)}...`
                    : errorMessage;
        const entry: {
            id: string;
            label: string;
            folderId: string;
            ok: boolean;
            finishedAt: number;
            errorMessage?: string;
        } = {
            id: `${id}:${Date.now()}`,
            label: AI_JOB_LABELS[jobKey] || jobKey,
            folderId,
            ok,
            finishedAt: Date.now(),
        };
        if (trimmed) entry.errorMessage = trimmed;
        const recent = [entry, ...(snapshot.recent || [])];
        publishGlobalQueueSnapshot(active, recent);
    };

    useEffect(() => {
        expireStaleActiveJobs();
    }, []);

    useEffect(() => {
        if (isGenerating.length === 0) return;
        const timer = window.setInterval(() => setQueueNow(Date.now()), 15000);
        return () => window.clearInterval(timer);
    }, [isGenerating.length]);

    const prevGeneratingCountRef = useRef(0);
    useEffect(() => {
        if (isGenerating.length > prevGeneratingCountRef.current) {
            setAiJobsPanelExpanded(true);
        }
        prevGeneratingCountRef.current = isGenerating.length;
    }, [isGenerating.length]);

    const prevProcessingRef = useRef(false);
    useEffect(() => {
        if (isProcessing && !prevProcessingRef.current) {
            setAiJobsPanelExpanded(true);
        }
        prevProcessingRef.current = isProcessing;
    }, [isProcessing]);

    // Plan Config Modal State
    const [isPlanConfigOpen, setIsPlanConfigOpen] = useState(false);
    const [targetGrade, setTargetGrade] = useState(10); // Default to a solid "Gut" (10 Pkt)
    const [planDays, setPlanDays] = useState(7);
    const [planHoursPerDay, setPlanHoursPerDay] = useState(2);
    const [planEndDate, setPlanEndDate] = useState('');
    const [planUseDate, setPlanUseDate] = useState(false);
    const [planActiveDays, setPlanActiveDays] = useState<number[]>([0, 1, 2, 3, 4, 5, 6]); // 0=Mo, 6=Su
    const [planFocus, setPlanFocus] = useState('');

    // Smart Learning Config Modal State
    const [isSmartLearningConfigOpen, setIsSmartLearningConfigOpen] = useState(false);
    const [smartLearningFocus, setSmartLearningFocus] = useState('');
    const [smartLearningExamDate, setSmartLearningExamDate] = useState('');
    const [smartLearningContentMode, setSmartLearningContentMode] = useState<'auto' | 'concepts' | 'flashcards' | 'mix'>('auto');
    const [materialProfile, setMaterialProfile] = useState<MaterialProfile | null>(null);
    const [smartLearningScopeIntensity, setSmartLearningScopeIntensity] = useState<'compact' | 'standard' | 'exam_week'>('exam_week');
    const [smartLearningDeepBudget, setSmartLearningDeepBudget] = useState<30 | 45 | 60 | 90>(45);
    const [smartLearningStartDeepAfter, setSmartLearningStartDeepAfter] = useState(false);
    const smartLearningPracticeBumpRef = useRef(false);

    // Handler for changing target grade and auto-calculating realistic study times
    const handleTargetGradeChange = (grade: number) => {
        setTargetGrade(grade);

        // Base realistic calculations:
        // 0-4 Pkt: Minimal effort (~3 days, 1h/day)
        // 5-9 Pkt: Average effort (~5 days, 2h/day)
        // 10-12 Pkt: Good effort (~7-10 days, 3h/day)
        // 13-15 Pkt: Excellent effort (~14-21 days, 4-5h/day)

        let recommendedDays = 7;
        let recommendedHours = 2;

        if (grade <= 4) {
            recommendedDays = 3;
            recommendedHours = 1;
        } else if (grade <= 9) {
            // Scale linearly between 5 and 9
            recommendedDays = 4 + (grade - 5);
            recommendedHours = 2;
        } else if (grade <= 12) {
            recommendedDays = 7 + (grade - 10) * 2; // 7, 9, 11
            recommendedHours = 3;
        } else {
            recommendedDays = 14 + (grade - 13) * 3; // 14, 17, 20
            recommendedHours = 4 + (grade - 13) * 0.5; // 4, 4.5, 5
        }

        setPlanDays(recommendedDays);
        setPlanHoursPerDay(recommendedHours);

        // Ensure "Anzahl Tage" mode is active because we calculate relative days
        setPlanUseDate(false);
    };

    // Summary Config Modal State
    const [isSummaryConfigOpen, setIsSummaryConfigOpen] = useState(false);
    const [summaryDetailLevel, setSummaryDetailLevel] = useState('Normal');
    const [summaryFocus, setSummaryFocus] = useState('');

    // Shared PDF/image attachments for „Kapitel / Themen / Fokus“ across generate modals
    const [focusTopicFiles, setFocusTopicFiles] = useState<FocusTopicAttachment[]>([]);
    const [focusTopicUploading, setFocusTopicUploading] = useState(false);

    // Elaboration (Ausarbeitung) Config Modal State
    const [isElaborationConfigOpen, setIsElaborationConfigOpen] = useState(false);
    const [elaborationDetailLevel, setElaborationDetailLevel] = useState('Normal');
    const [elaborationRules, setElaborationRules] = useState('');
    const [isRefineModalOpen, setIsRefineModalOpen] = useState(false);
    const [fileToRefine, setFileToRefine] = useState<FileData | null>(null);
    const [refinePrompt, setRefinePrompt] = useState('');
    const [refineSaveMode, setRefineSaveMode] = useState<'new_file' | 'replace'>('new_file');
    const [isRefining, setIsRefining] = useState(false);

    // Repetition (Wiederholung) Config Modal State
    const [isRepetitionConfigOpen, setIsRepetitionConfigOpen] = useState(false);
    const [repetitionRules, setRepetitionRules] = useState('');
    const [isQuizConfigOpen, setIsQuizConfigOpen] = useState(false);
    const [quizQuestionCount, setQuizQuestionCount] = useState(10);
    const [quizDifficulty, setQuizDifficulty] = useState<'gemischt' | 'leicht' | 'mittel' | 'schwer'>('gemischt');
    const [quizFocus, setQuizFocus] = useState('');
    const [isFlashcardsConfigOpen, setIsFlashcardsConfigOpen] = useState(false);
    const [flashcardsCount, setFlashcardsCount] = useState(20);
    const [flashcardsMaxText, setFlashcardsMaxText] = useState(320);
    const [flashcardsFocus, setFlashcardsFocus] = useState('');

    const practiceIntentRef = useRef<string | null>(null);
    useEffect(() => {
        if (typeof window === "undefined") return;
        const practice = new URLSearchParams(window.location.search).get("practice");
        if (practice !== "quiz" && practice !== "flashcards") return;
        practiceIntentRef.current = practice;
        router.replace(`/folder/${folderId}`, { scroll: false });
    }, [folderId, router]);

    const [isLearningVideoConfigOpen, setIsLearningVideoConfigOpen] = useState(false);
    const [lvTargetScenes, setLvTargetScenes] = useState(5);
    const [lvNarrationDepth, setLvNarrationDepth] = useState<"compact" | "standard" | "detailed" | "deep">("standard");
    const [lvVisualStyle, setLvVisualStyle] = useState<"clean" | "rich" | "whiteboard">("rich");
    const [lvUseStockImages, setLvUseStockImages] = useState(false);
    const [lvSlideMotion, setLvSlideMotion] = useState(false);
    const [lvSlideCrossfade, setLvSlideCrossfade] = useState(false);
    const [lvTtsVoice, setLvTtsVoice] = useState<string>("alloy");
    const [isPodcastConfigOpen, setIsPodcastConfigOpen] = useState(false);
    const [podcastTtsVoice, setPodcastTtsVoice] = useState<string>("aoede");
    const [podcastTtsVoiceB, setPodcastTtsVoiceB] = useState<string>("charon");
    const [podcastFocus, setPodcastFocus] = useState('');
    const [lvFocus, setLvFocus] = useState('');
    const [ttsPreviewLoadingVoice, setTtsPreviewLoadingVoice] = useState<string | null>(null);
    const ttsPreviewAudioRef = useRef<HTMLAudioElement | null>(null);
    const ttsPreviewUrlRef = useRef<string | null>(null);

    // Learning Mode (shared across plan/summary/repetition modals)
    const [learningMode, setLearningMode] = useState<'normal' | 'exercise'>('normal');

    // File context menu state
    const [openMenuFileId, setOpenMenuFileId] = useState<string | null>(null);
    const [isHeaderMenuOpen, setIsHeaderMenuOpen] = useState(false);

    // Share UI overlays
    const [isShareOverlayOpen, setIsShareOverlayOpen] = useState(false);
    const [shareFile, setShareFile] = useState<FileData | null>(null);
    const [isShareByUsernameOpen, setIsShareByUsernameOpen] = useState(false);
    const [shareTargetUsername, setShareTargetUsername] = useState("");
    const [shareMessage, setShareMessage] = useState("");
    const [isShareLinkCreateOpen, setIsShareLinkCreateOpen] = useState(false);
    const [shareExpiresDays, setShareExpiresDays] = useState(7);
    const [shareMaxUses, setShareMaxUses] = useState(1);
    const [generatedShareLink, setGeneratedShareLink] = useState("");
    const [isShareLinkImportOpen, setIsShareLinkImportOpen] = useState(false);
    const [importShareLinkValue, setImportShareLinkValue] = useState("");
    const [isShareRequestsOpen, setIsShareRequestsOpen] = useState(false);
    const [incomingShareRequests, setIncomingShareRequests] = useState<IncomingShareRequest[]>([]);
    const [isShareActionBusy, setIsShareActionBusy] = useState(false);

    // File rename state
    const [isRenameFileOpen, setIsRenameFileOpen] = useState(false);
    const [fileToRename, setFileToRename] = useState<FileData | null>(null);
    const [renameFileValue, setRenameFileValue] = useState("");
    const [isRenamingFile, setIsRenamingFile] = useState(false);

    // Subfolder state
    const [subfolders, setSubfolders] = useState<{ id: string; name: string; created_at: string }[]>([]);
    const [isCreateSubfolderOpen, setIsCreateSubfolderOpen] = useState(false);
    const [newSubfolderName, setNewSubfolderName] = useState('');
    const [isRenameSubfolderOpen, setIsRenameSubfolderOpen] = useState(false);
    const [subfolderToRename, setSubfolderToRename] = useState<SubfolderRow | null>(null);
    const [renameSubfolderValue, setRenameSubfolderValue] = useState("");
    const [subfolderToDelete, setSubfolderToDelete] = useState<SubfolderRow | null>(null);
    const [isDeleteSubfolderOpen, setIsDeleteSubfolderOpen] = useState(false);
    const [copiedFile, setCopiedFile] = useState<{ id: string; name: string } | null>(null);

    // Native Drag and Drop State (OS to Browser)
    const [isDraggingOverBase, setIsDraggingOverBase] = useState(false);
    const [isUploadingFromDrop, setIsUploadingFromDrop] = useState(false);
    const [uploadDropMessage, setUploadDropMessage] = useState("");

    // Task Help Overlay State
    const [isTaskHelpOpen, setIsTaskHelpOpen] = useState(false);
    const [taskHelpContent, setTaskHelpContent] = useState('');
    const [isTaskHelpLoading, setIsTaskHelpLoading] = useState(false);
    const [activeTaskTitle, setActiveTaskTitle] = useState('');

    // Fullscreen Flashcard State
    const [fullscreenCard, setFullscreenCard] = useState<{ front: string, back: string } | null>(null);
    const [isFullscreenCardFlipped, setIsFullscreenCardFlipped] = useState(false);
    const [flashcardFlipMap, setFlashcardFlipMap] = useState<Record<number, boolean>>({});
    const [isEditFlashcardOpen, setIsEditFlashcardOpen] = useState(false);
    const [editFlashcardIndex, setEditFlashcardIndex] = useState<number | null>(null);
    const [editFlashcardFront, setEditFlashcardFront] = useState('');
    const [editFlashcardBack, setEditFlashcardBack] = useState('');
    const [isSavingFlashcards, setIsSavingFlashcards] = useState(false);
    const [isLearnModeActive, setIsLearnModeActive] = useState(false);
    const [learnQueue, setLearnQueue] = useState<number[]>([]);
    const [learnProgress, setLearnProgress] = useState(0);
    const [learnMastery, setLearnMastery] = useState<Record<number, number>>({});
    const [pdfLoadFailed, setPdfLoadFailed] = useState(false);

    // Global AI Model Override State (for all AI generation overlays)
    const [aiModelPreference, setAiModelPreference] = useState<string>('');
    const [globalPreferredModel, setGlobalPreferredModel] = useState<string>('');

    // Drag & Drop State
    const [activeDragFile, setActiveDragFile] = useState<FileData | null>(null);

    const sensors = useSensors(
        useSensor(MouseSensor, {
            activationConstraint: {
                distance: 25, // Require 25px of movement to start dragging. This allows clicks to fire.
            },
        })
    );

    // Viewer State
    const [selectedFile, setSelectedFile] = useState<FileData | null>(null);
    const [chatDockOpen, setChatDockOpen] = useState(false);
    const [, setChatDockExpanded] = useState(false);
    const [printMarkdownJob, setPrintMarkdownJob] = useState<{ md: string; title: string } | null>(null);
    const [documentUndoStack, setDocumentUndoStack] = useState<Record<string, string[]>>({});
    const [expandedDay, setExpandedDay] = useState<number | null>(0);
    const [signedMediaUrl, setSignedMediaUrl] = useState<string | null>(null);
    const [signedMediaStatus, setSignedMediaStatus] = useState<'idle' | 'loading' | 'ready' | 'error'>('idle');
    const [mediaReloadToken, setMediaReloadToken] = useState(0);
    const [chatPatchJumpToken, setChatPatchJumpToken] = useState(0);
    const [chatPatchJumpText, setChatPatchJumpText] = useState<string>('');
    const [readSelectionText, setReadSelectionText] = useState('');
    const [readSelectionOpen, setReadSelectionOpen] = useState(false);
    const [readSelectionInstruction, setReadSelectionInstruction] = useState('');
    const [readSelectionBusy, setReadSelectionBusy] = useState(false);
    const [readSelectionError, setReadSelectionError] = useState('');
    const readSelectionRangeRef = useRef<Range | null>(null);
    const readModeContentRef = useRef<HTMLDivElement | null>(null);
    const docScrollRef = useRef<HTMLDivElement | null>(null);
    const readSelectionPanelRef = useRef<HTMLDivElement | null>(null);
    const readSelectionRafRef = useRef<number | null>(null);
    const readSelectionSigRef = useRef<string>('');

    const closeReadSelectionPanel = useCallback(() => {
        readSelectionSigRef.current = '';
        setReadSelectionOpen(false);
        setReadSelectionText('');
        setReadSelectionInstruction('');
        setReadSelectionError('');
        readSelectionRangeRef.current = null;
    }, []);

    const API_BASE = '/api';
    const backendOrigin =
        typeof process !== 'undefined' && process.env.NEXT_PUBLIC_BACKEND_ORIGIN
            ? String(process.env.NEXT_PUBLIC_BACKEND_ORIGIN).replace(/\/$/, '')
            : '';
    const effectiveModelPreference = aiModelPreference || globalPreferredModel || undefined;

    useEffect(() => {
        if (typeof window === "undefined") return;
        try {
            const raw = localStorage.getItem(LEARNING_VIDEO_SETTINGS_KEY);
            if (!raw) return;
            const p = JSON.parse(raw) as Record<string, unknown>;
            if (typeof p.targetScenes === "number" && Number.isFinite(p.targetScenes)) {
                setLvTargetScenes(Math.min(22, Math.max(4, Math.round(p.targetScenes))));
            }
            if (
                p.narrationDepth === "compact" ||
                p.narrationDepth === "standard" ||
                p.narrationDepth === "detailed" ||
                p.narrationDepth === "deep"
            ) {
                setLvNarrationDepth(p.narrationDepth);
            }
            if (p.visualStyle === "clean" || p.visualStyle === "rich" || p.visualStyle === "whiteboard") {
                setLvVisualStyle(p.visualStyle);
            }
            if (typeof p.useStockImages === "boolean") {
                setLvUseStockImages(p.useStockImages);
            }
            if (typeof p.slideMotion === "boolean") {
                setLvSlideMotion(p.slideMotion);
            }
            if (typeof p.slideCrossfade === "boolean") {
                setLvSlideCrossfade(p.slideCrossfade);
            }
            if (typeof p.ttsVoice === "string" && p.ttsVoice.trim()) {
                setLvTtsVoice(p.ttsVoice.trim().toLowerCase());
            }
        } catch {
            /* ignore */
        }
    }, []);

    useEffect(() => {
        if (typeof window === "undefined") return;
        try {
            const raw = localStorage.getItem(PODCAST_SETTINGS_KEY);
            if (!raw) return;
            const p = JSON.parse(raw) as Record<string, unknown>;
            if (typeof p.ttsVoice === "string" && p.ttsVoice.trim()) {
                setPodcastTtsVoice(normalizePodcastVoice(p.ttsVoice, "aoede"));
            }
            if (typeof p.ttsVoiceB === "string" && p.ttsVoiceB.trim()) {
                setPodcastTtsVoiceB(normalizePodcastVoice(p.ttsVoiceB, "charon"));
            }
        } catch {
            /* ignore */
        }
    }, []);

    useEffect(() => {
        if (!selectedFile || !['video', 'audio', 'image', 'pdf'].includes(selectedFile.type)) {
            setSignedMediaUrl((prev) => {
                if (prev?.startsWith('blob:')) URL.revokeObjectURL(prev);
                return null;
            });
            setSignedMediaStatus('idle');
            return;
        }
        const ac = new AbortController();
        const kind = selectedFile.type;
        setSignedMediaStatus('loading');
        setSignedMediaUrl(null);
        const run = async () => {
            try {
                const username = localStorage.getItem('username');
                if (!username) {
                    setSignedMediaStatus('error');
                    showToast('Nicht angemeldet.', 'error');
                    return;
                }
                const q = `username=${encodeURIComponent(username)}&folder_id=${encodeURIComponent(String(folderId))}&file_id=${encodeURIComponent(selectedFile.id)}&session_id=${encodeURIComponent(getSessionId())}&filename=${encodeURIComponent(selectedFile.name || "")}`;
                if (kind === 'image' || kind === 'audio' || kind === 'pdf') {
                    const path =
                        kind === 'image' ? 'download_image' : kind === 'audio' ? 'download_audio' : 'download_pdf';
                    const res = await fetch(`${API_BASE}/files/${path}?${q}`, {
                        signal: ac.signal,
                        cache: 'no-store',
                        headers: sessionHeaders(),
                    });
                    if (!res.ok) throw new Error(kind);
                    const raw = await res.blob();
                    if (ac.signal.aborted) return;
                    // Force PDF MIME so Chrome/Edge open the built-in viewer in <embed>/<iframe>.
                    const blob =
                        kind === 'pdf' && raw.type !== 'application/pdf'
                            ? new Blob([raw], { type: 'application/pdf' })
                            : raw;
                    const url = URL.createObjectURL(blob);
                    setSignedMediaUrl((prev) => {
                        if (prev?.startsWith('blob:')) URL.revokeObjectURL(prev);
                        return url;
                    });
                    setSignedMediaStatus('ready');
                    setPdfLoadFailed(false);
                    return;
                }
                const res = await fetch(`${API_BASE}/files/signed-media-url?${q}&kind=${kind}`, {
                    signal: ac.signal,
                    cache: 'no-store',
                    headers: sessionHeaders(),
                });
                if (res.ok) {
                    const data = (await res.json()) as { url?: string };
                    if (data.url && !ac.signal.aborted) {
                        setSignedMediaUrl(data.url);
                        setSignedMediaStatus('ready');
                        return;
                    }
                }
                if (backendOrigin) {
                    const direct =
                        kind === 'video'
                            ? `${backendOrigin}/api/files/download_video?${q}`
                            : `${backendOrigin}/api/files/download_audio?${q}`;
                    if (!ac.signal.aborted) {
                        setSignedMediaUrl(direct);
                        setSignedMediaStatus('ready');
                        return;
                    }
                }
                throw new Error('no-media-url');
            } catch {
                if (!ac.signal.aborted) {
                    setSignedMediaStatus('error');
                    showToast('Medien konnten nicht geladen werden.', 'error');
                }
            }
        };
        void run();
        return () => ac.abort();
    }, [selectedFile?.id, selectedFile?.type, selectedFile?.name, folderId, backendOrigin, mediaReloadToken]);

    useEffect(() => {
        return () => {
            if (ttsPreviewAudioRef.current) {
                ttsPreviewAudioRef.current.pause();
                ttsPreviewAudioRef.current = null;
            }
            if (ttsPreviewUrlRef.current) {
                URL.revokeObjectURL(ttsPreviewUrlRef.current);
                ttsPreviewUrlRef.current = null;
            }
        };
    }, []);

    useEffect(() => {
        const isTextDoc =
            !!selectedFile &&
            (selectedFile.type === 'summary' ||
                selectedFile.type === 'repetition' ||
                selectedFile.type === 'elaboration' ||
                selectedFile.type === 'transcript');
        const contentStr = isTextDoc
            ? (typeof selectedFile.content === 'string'
                ? selectedFile.content
                : JSON.stringify(selectedFile.content || ''))
            : '';
        const isHtml = /<p>|<h[1-6]>|<ul>|<ol>|<blockquote|<img/i.test(contentStr);
        const active = isTextDoc && !isEditingFile && !isHtml;

        if (!active) {
            closeReadSelectionPanel();
            return;
        }
        const focusedInsidePanel = () =>
            !!readSelectionPanelRef.current &&
            !!document.activeElement &&
            readSelectionPanelRef.current.contains(document.activeElement);

        const flushReadSelection = () => {
            const sel = window.getSelection();
            if (!sel || sel.rangeCount === 0 || sel.isCollapsed) {
                if (focusedInsidePanel() || readSelectionBusy) return;
                if (readSelectionSigRef.current !== '') closeReadSelectionPanel();
                return;
            }
            const range = sel.getRangeAt(0);
            const root = readModeContentRef.current;
            if (!root || !root.contains(range.commonAncestorContainer)) {
                if (focusedInsidePanel() || readSelectionBusy) return;
                if (readSelectionSigRef.current !== '') closeReadSelectionPanel();
                return;
            }
            const txt = sel.toString().trim();
            if (!txt) {
                if (focusedInsidePanel() || readSelectionBusy) return;
                if (readSelectionSigRef.current !== '') closeReadSelectionPanel();
                return;
            }
            const sig = `${txt.slice(0, 120)}|${range.startOffset}|${range.endOffset}|${range.toString().length}`;
            if (sig === readSelectionSigRef.current) return;
            readSelectionSigRef.current = sig;
            readSelectionRangeRef.current = range.cloneRange();
            setReadSelectionText(txt);
            setReadSelectionOpen(true);
            setReadSelectionError('');
        };
        const scheduleReadSelection = () => {
            if (readSelectionRafRef.current != null) return;
            readSelectionRafRef.current = window.requestAnimationFrame(() => {
                readSelectionRafRef.current = null;
                flushReadSelection();
            });
        };
        document.addEventListener('selectionchange', scheduleReadSelection);
        return () => {
            document.removeEventListener('selectionchange', scheduleReadSelection);
            if (readSelectionRafRef.current != null) {
                cancelAnimationFrame(readSelectionRafRef.current);
                readSelectionRafRef.current = null;
            }
        };
    }, [selectedFile, isEditingFile, readSelectionBusy, closeReadSelectionPanel]);

    useEffect(() => {
        if (!readSelectionOpen) return;
        const onPointerDown = (ev: PointerEvent) => {
            const target = ev.target as Node | null;
            const inPanel = !!(target && readSelectionPanelRef.current?.contains(target));
            const inContent = !!(target && readModeContentRef.current?.contains(target));
            if (inPanel || inContent || readSelectionBusy) return;
            closeReadSelectionPanel();
        };
        document.addEventListener('pointerdown', onPointerDown, true);
        return () => document.removeEventListener('pointerdown', onPointerDown, true);
    }, [readSelectionOpen, readSelectionBusy, closeReadSelectionPanel]);

    const collapseAiContextToDefault = (ids: string[] | null): string[] | null => {
        if (ids === null) return null;
        const sourceIds = defaultAiContextIds(files);
        const sourceSet = new Set(sourceIds);
        const isDefault =
            ids.length === sourceIds.length &&
            ids.every((id) => sourceSet.has(id)) &&
            sourceIds.every((id) => ids.includes(id));
        return isDefault ? null : ids;
    };

    const persistAiContext = async (next: string[] | null) => {
        const username = localStorage.getItem("username");
        if (!username) return;
        const payload = collapseAiContextToDefault(next);
        // Optimistic UI — apply immediately, persist in background.
        setAiContextIncludedIds(payload);
        setSavingAiContext(true);
        try {
            const res = await fetch(`${API_BASE}/folders/${folderId}/ai-context`, {
                method: "PUT",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    included_file_ids: payload,
                }),
            });
            if (res.ok) {
                const data = await res.json();
                setAiContextIncludedIds(
                    data.included_file_ids === undefined ? null : data.included_file_ids
                );
            } else {
                try {
                    const err = await res.json();
                    showToast(formatFastApiDetail(err.detail) || "Materialauswahl konnte nicht gespeichert werden.");
                } catch {
                    showToast("Materialauswahl konnte nicht gespeichert werden.");
                }
            }
        } catch {
            showToast("Netzwerkfehler beim Speichern der Materialauswahl.");
        } finally {
            setSavingAiContext(false);
        }
    };

    const resolveAiSourceIds = () => activeAiContextIds(files, aiContextIncludedIds);

    /** Persist current UI selection, then return IDs for the generate POST body (incl. Fokus-Anhänge). */
    const syncAiContextBeforeGenerate = async (): Promise<string[]> => {
        const ids = resolveAiSourceIds();
        const focusIds = focusTopicFiles.map((f) => f.id);
        const merged = [...new Set([...ids, ...focusIds])];
        await persistAiContext(merged);
        return merged;
    };

    const uploadFocusTopicFiles = async (picked: File[]) => {
        if (!picked.length) return;
        const username = localStorage.getItem("username");
        const sid = getSessionId();
        setFocusTopicUploading(true);
        try {
            for (const file of picked) {
                const isImage = file.type.startsWith("image/");
                const isPdf =
                    file.type === "application/pdf" || /\.pdf$/i.test(file.name);
                if (!isImage && !isPdf) {
                    showToast(`${file.name}: nur PDF oder Bild.`, "error");
                    continue;
                }
                const formData = new FormData();
                formData.append("file", file);
                const authQs = `username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`;
                const endpoint = isImage
                    ? `${API_BASE}/files/image?${authQs}`
                    : `${API_BASE}/files/upload?${authQs}`;
                const res = await fetch(endpoint, {
                    method: "POST",
                    headers: sessionHeaders(),
                    body: formData,
                });
                const data = await res.json().catch(() => ({}));
                if (!res.ok) {
                    showToast(
                        `${file.name}: ${typeof data.detail === "string" ? data.detail : "Upload fehlgeschlagen"}`,
                        "error"
                    );
                    continue;
                }
                const saved = data.file;
                if (saved?.id) {
                    setFiles((prev) => [saved, ...prev.filter((item) => item.id !== saved.id)]);
                    setFocusTopicFiles((prev) => {
                        if (prev.some((p) => p.id === saved.id)) return prev;
                        return [
                            ...prev,
                            {
                                id: String(saved.id),
                                name: String(saved.name || file.name),
                                type: String(saved.type || (isImage ? "image" : "pdf")),
                            },
                        ];
                    });
                    showToast(`${file.name} als Themen-Anhang hinzugefügt`, "success");
                }
            }
            await fetchFiles();
        } catch (e) {
            console.error(e);
            showToast("Upload fehlgeschlagen.", "error");
        } finally {
            setFocusTopicUploading(false);
        }
    };

    const toggleAiContextFile = (fileId: string, wantChecked: boolean) => {
        const target = files.find((f) => f.id === fileId);
        if (!target || !isAiContextEligible(target)) return;

        const sourceIds = defaultAiContextIds(files);
        const current = aiContextIncludedIds === null ? sourceIds : aiContextIncludedIds;
        const next = wantChecked
            ? [...new Set([...current, fileId])]
            : current.filter((id) => id !== fileId);
        void persistAiContext(next);
    };

    const isFileInAiContext = (file: Pick<FileData, "id" | "type" | "archived">) => {
        return activeAiContextIds(files, aiContextIncludedIds).includes(file.id);
    };

    const notifyFoldersChanged = () => {
        if (typeof window !== "undefined") {
            window.dispatchEvent(new Event("blop_folders_changed"));
        }
    };

    const announceUsage = (data: any) => {
        if (!data) return;
        if (typeof data.tokens_charged === 'number') {
            const model = data.used_model || 'auto';
            showToast(`Modell: ${model} · -${data.tokens_charged} Tokens`, 'info');
            if (typeof window !== 'undefined') {
                window.dispatchEvent(new Event('blop_tokens_updated'));
            }
        }
    };

    const folderShellLoadedRef = useRef(false);

    const loadMaterialProfile = useCallback(async () => {
        const username = localStorage.getItem("username");
        const sid = localStorage.getItem("session_id") || "";
        if (!username || !folderId) return;
        try {
            const res = await fetch(
                `${API_BASE}/folders/${folderId}/material-profile?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`,
                { headers: sessionHeaders() },
            );
            if (!res.ok) return;
            const data = await res.json();
            setMaterialProfile(data);
        } catch {
            /* profile is advisory */
        }
    }, [folderId]);

    useEffect(() => {
        if (isQuizConfigOpen || isSmartLearningConfigOpen) void loadMaterialProfile();
    }, [isQuizConfigOpen, isSmartLearningConfigOpen, loadMaterialProfile]);

    const fetchFiles = useCallback(async (options?: { includeShell?: boolean }) => {
        setFilesLoadError(null);
        try {
            const username = localStorage.getItem("username");
            const sid = localStorage.getItem("session_id") || "";
            if (!username) {
                setFilesLoadError("Bitte melde dich an, um Ordnerinhalte zu laden.");
                return;
            }
            const includeShell = options?.includeShell ?? !folderShellLoadedRef.current;
            const q = `username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`;
            const filesPromise = fetch(`${API_BASE}/files/${folderId}?${q}`, { cache: "no-store", headers: sessionHeaders() });
            const subfoldersPromise = fetch(`${API_BASE}/folders/${folderId}/subfolders?${q}`, { cache: "no-store", headers: sessionHeaders() });
            const contextPromise = fetch(`${API_BASE}/folders/${folderId}/ai-context?${q}`, { cache: "no-store", headers: sessionHeaders() });
            const userPromise = includeShell
                ? fetch(`${API_BASE}/user/${username}?session_id=${encodeURIComponent(sid)}`, { cache: "no-store", headers: sessionHeaders() })
                : Promise.resolve(null);
            const folderPromise = includeShell
                ? fetch(`${API_BASE}/folders/${folderId}?${q}`, { cache: "no-store", headers: sessionHeaders() })
                : Promise.resolve(null);
            const [filesRes, subfoldersRes, contextRes, userRes, folderRes] = await Promise.all([
                filesPromise,
                subfoldersPromise,
                contextPromise,
                userPromise,
                folderPromise,
            ]);

            if (filesRes.ok) {
                setFiles(await filesRes.json());
            } else {
                setFilesLoadError(`Dateien konnten nicht geladen werden (HTTP ${filesRes.status}).`);
                if (filesRes.status >= 500) {
                    await new Promise((r) => setTimeout(r, 500));
                    const retry = await fetch(`${API_BASE}/files/${folderId}?${q}`, { cache: "no-store", headers: sessionHeaders() });
                    if (retry.ok) {
                        setFiles(await retry.json());
                        setFilesLoadError(null);
                    }
                }
            }

            if (subfoldersRes.ok) {
                setSubfolders(await subfoldersRes.json());
            } else {
                setSubfolders([]);
            }
            if (contextRes.ok) {
                const data = await contextRes.json();
                setAiContextIncludedIds(data.included_file_ids ?? null);
            }
            if (userRes?.ok) {
                const data = await userRes.json();
                setGlobalPreferredModel(data.preferred_model || "");
            }
            if (folderRes?.ok) {
                const data = await folderRes.json();
                setFolderName(typeof data.name === "string" ? data.name : "");
                setFolderAncestors(Array.isArray(data.ancestors) ? data.ancestors : []);
            } else if (includeShell && folderRes && !folderRes.ok) {
                setFolderAncestors([]);
            }
            if (includeShell) {
                folderShellLoadedRef.current = true;
                setSelectedFileIds(new Set());
            }
        } catch (error) {
            console.error("Failed to fetch files:", error);
            setFilesLoadError(error instanceof Error ? error.message : "Netzwerkfehler beim Laden.");
        } finally {
            setLoading(false);
        }
    }, [folderId]);

    const selectFileWithContent = useCallback(async (file: FileData) => {
        const needsContent = !['pdf', 'audio', 'video', 'image', 'youtube'].includes(file.type || '');
        if (!needsContent || (file.content !== undefined && file.content !== null)) {
            setSelectedFile(file);
            return;
        }
        setSelectedFile(file);
        try {
            const username = localStorage.getItem("username") || "";
            const sid = getSessionId();
            const res = await fetch(
                `${API_BASE}/files/item/${encodeURIComponent(file.id)}?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`,
                { headers: sessionHeaders() }
            );
            if (!res.ok) return;
            const full = await res.json();
            setSelectedFile(full);
            setFiles((prev) =>
                prev.map((f) => (f.id === full.id ? { ...f, content: full.content } : f))
            );
        } catch (err) {
            console.error("Failed to hydrate file content:", err);
        }
    }, []);

    const openCompletedJobFile = useCallback(
        async (fileId?: string) => {
            if (!fileId) {
                await fetchFiles();
                return;
            }
            const local = files.find((f) => f.id === fileId);
            if (local) {
                await selectFileWithContent(local as FileData);
                return;
            }
            await fetchFiles();
            try {
                const username = localStorage.getItem("username") || "";
                const sid = getSessionId();
                const res = await fetch(
                    `${API_BASE}/files/item/${encodeURIComponent(fileId)}?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`,
                    { headers: sessionHeaders() },
                );
                if (!res.ok) {
                    showToast(`Datei nicht gefunden: ${fileId}`, "info");
                    setCompletedAiJobs((prev) => prev.filter((j) => j.fileId !== fileId));
                    return;
                }
                const full = (await res.json()) as FileData;
                upsertGeneratedFile(full);
                await selectFileWithContent(full);
            } catch {
                showToast(`Datei nicht gefunden: ${fileId}`, "info");
            }
        },
        [files, fetchFiles, selectFileWithContent],
    );

    useEffect(() => {
        const practice = practiceIntentRef.current;
        if (!practice || loading) return;
        practiceIntentRef.current = null;
        const existing = files.find((f) => f.type === practice);
        if (existing) {
            void selectFileWithContent(existing);
            return;
        }
        showToast(
            practice === "quiz"
                ? "Noch kein Quiz in diesem Ordner. Erstelle eines über Quiz."
                : "Noch keine Karteikarten in diesem Ordner. Erstelle welche über Karteikarten."
        );
    }, [loading, files, selectFileWithContent]);

    useEffect(() => {
        setFiles([]);
        setSubfolders([]);
        setFolderName("");
        setFilesLoadError(null);
        setSelectedFileIds(new Set());
        folderShellLoadedRef.current = false;
        setLoading(true);
    }, [folderId]);

    useEffect(() => {
        void fetchFiles();
    }, [fetchFiles]);

    useEffect(() => {
        setFlashcardFlipMap({});
        setIsLearnModeActive(false);
        setLearnQueue([]);
        setLearnProgress(0);
        setLearnMastery({});
        setPdfLoadFailed(false);
    }, [selectedFile?.id]);

    // Setup global drag and drop event listeners
    useEffect(() => {
        const handleDragOver = (e: DragEvent) => {
            e.preventDefault();
            e.stopPropagation();
            // Check if the dragged item is a file (not a dnd-kit element)
            if (e.dataTransfer?.types.includes('Files')) {
                setIsDraggingOverBase(true);
            }
        };

        const handleDragLeave = (e: DragEvent) => {
            e.preventDefault();
            e.stopPropagation();
            setIsDraggingOverBase(false);
        };

        const handleDrop = async (e: DragEvent) => {
            e.preventDefault();
            e.stopPropagation();
            setIsDraggingOverBase(false);

            const filesToUpload = e.dataTransfer?.files;
            if (filesToUpload && filesToUpload.length > 0) {
                // Handle the first dropped file
                const file = filesToUpload[0];
                await processNativeFileUpload(file);
            }
        };

        // We bind to document body so the whole page acts as a drop zone
        document.body.addEventListener('dragover', handleDragOver);
        document.body.addEventListener('dragleave', handleDragLeave);
        document.body.addEventListener('drop', handleDrop);

        return () => {
            document.body.removeEventListener('dragover', handleDragOver);
            document.body.removeEventListener('dragleave', handleDragLeave);
            document.body.removeEventListener('drop', handleDrop);
        };
    // processNativeFileUpload is defined below; folderId keeps drop target in sync
    // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [folderId]);

    // Shared upload processing logic for both Modal and Drag & Drop
    const processNativeFileUpload = async (file: File) => {
        const isAudio = file.type.startsWith('audio/') || file.name.match(/\.(mp3|wav|m4a|webm)$/i);
        const username = localStorage.getItem("username");
        const sid = getSessionId();
        const formData = new FormData();
        formData.append("file", file);

        setIsUploadingFromDrop(true);
        setUploadDropMessage(isAudio ? "Verarbeite Audio..." : "Lade Datei hoch...");

        try {
            const authQs = `username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`;
            const endpoint = isAudio
                ? `${API_BASE}/files/audio?${authQs}`
                : `${API_BASE}/files/upload?${authQs}`;

            const res = await fetch(endpoint, {
                method: "POST",
                headers: sessionHeaders(),
                body: formData
            });

            if (res.ok) {
                showToast(isAudio ? "Audio erfolgreich transkribiert!" : "Datei hochgeladen!", "success");
                if (isUploadOpen) setIsUploadOpen(false); // Close modal if it was open
                setFilesToUpload([]);
                await fetchFiles();
            } else {
                const err = await res.json();
                if (res.status === 402 || (err.detail && err.detail.includes("Nicht genügend Tokens"))) {
                    showToast(err.detail || "Nicht genügend Tokens für diese Aktion.");
                } else if (err.detail && err.detail.includes("API_KEY")) {
                    showToast("Serverfehler: Kein Google Gemini API Key auf dem Server konfiguriert.");
                } else {
                    showToast(`Fehler beim Upload: ${err.detail || "Server Error"}`);
                }
            }
        } catch (error) {
            console.error("Upload Error:", error);
            showToast("Netzwerkfehler beim Upload.");
        } finally {
            setIsUploadingFromDrop(false);
            if (isProcessing) setIsProcessing(false); // Clear parent modal loading state if used there
        }
    };

    const handleFileUpload = async (e: React.FormEvent) => {
        e.preventDefault();
        if (filesToUpload.length === 0) return;
        setIsProcessing(true); // Let the processNativeFileUpload handle the actual requests
        
        await Promise.all(filesToUpload.map(file => processNativeFileUpload(file)));
        setIsProcessing(false);
    };

    const handleYoutubeImport = async (e: React.FormEvent) => {
        e.preventDefault();
        if (!youtubeUrl) return;

        setIsProcessing(true);
        try {
            const username = localStorage.getItem("username");
            const sid = getSessionId();
            const res = await fetch(
                `${API_BASE}/files/youtube?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({ url: youtubeUrl })
            });

            if (res.ok) {
                setYoutubeUrl("");
                setIsUploadOpen(false);
                await fetchFiles();
            } else {
                const err = await res.json();
                if (res.status === 402 || (err.detail && err.detail.includes("Nicht genügend Tokens"))) {
                    showToast(err.detail || "Nicht genügend Tokens.");
                } else if (err.detail && err.detail.includes("API_KEY")) {
                    showToast("Serverfehler: Kein Google Gemini API Key auf dem Server konfiguriert.");
                } else {
                    showToast(`Fehler: ${err.detail || "Ungültige URL oder kein Transkript verfügbar."}`);
                }
            }
        } catch (error) {
            console.error(error);
            showToast("Konnte YouTube-Video nicht importieren.");
        } finally {
            setIsProcessing(false);
        }
    };

    const handleImageUpload = async (e: React.FormEvent) => {
        e.preventDefault();
        if (filesToUpload.length === 0) return;
        setIsProcessing(true);
        let saved = 0;
        try {
            const username = localStorage.getItem("username");
            const sid = getSessionId();
            for (const file of filesToUpload) {
                const formData = new FormData();
                formData.append("file", file);
                const res = await fetch(
                    `${API_BASE}/files/image?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                    {
                        method: "POST",
                        headers: sessionHeaders(),
                        body: formData,
                    }
                );
                if (!res.ok) {
                    let detail = "Unbekannter Fehler";
                    try {
                        const err = await res.json();
                        detail = typeof err.detail === "string" ? err.detail : detail;
                    } catch {
                        /* ignore */
                    }
                    showToast(`Bild ${file.name}: ${detail}`, "error");
                    continue;
                }
                const data = await res.json();
                if (data.file?.id) {
                    setFiles((prev) => [data.file, ...prev.filter((item) => item.id !== data.file.id)]);
                }
                saved += 1;
            }
            if (saved > 0) {
                setFilesToUpload([]);
                setIsUploadOpen(false);
                await fetchFiles();
                showToast(saved === 1 ? "Bild hochgeladen." : `${saved} Bilder hochgeladen.`, "success");
            }
        } catch (error) {
            console.error("Image upload error:", error);
            showToast("Konnte Bilder nicht hochladen.", "error");
        } finally {
            setIsProcessing(false);
        }
    };

    const handleDocumentCreate = async (e: React.FormEvent) => {
        e.preventDefault();
        const titleElement = document.getElementById('new-document-title') as HTMLInputElement;
        const title = titleElement?.value;
        if (!title) {
            showToast("Bitte gib einen Titel für das Dokument ein.");
            return;
        }

        setIsProcessing(true);
        try {
            const username = localStorage.getItem("username");
            const sid = getSessionId();
            const res = await fetch(
                `${API_BASE}/files/document?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({ title: title, content: "<h1>" + title + "</h1>\n<p>Start typing...</p>" })
            });

            if (res.ok) {
                const data = await res.json().catch(() => ({}));
                setIsUploadOpen(false);
                if (data?.file?.id) {
                    setFiles((prev) => [data.file, ...prev.filter((item) => item.id !== data.file.id)]);
                    setSelectedFile(data.file);
                    setIsEditingFile(true);
                } else {
                    await fetchFiles();
                }
            } else {
                const err = await res.json();
                showToast(`Fehler beim Erstellen: ${err.detail || 'Unbekannt'}`);
            }
        } catch (error) {
            console.error("Create document error:", error);
            showToast("Netzwerkfehler beim Erstellen.");
        } finally {
            setIsProcessing(false);
        }
    };

    // --- Audio Recording Logic ---
    const startRecording = async () => {
        try {
            const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
            const recorder = new MediaRecorder(stream);
            const chunks: Blob[] = [];

            recorder.ondataavailable = (e) => {
                if (e.data.size > 0) chunks.push(e.data);
            };

            recorder.onstop = () => {
                const blob = new Blob(chunks, { type: 'audio/webm' });
                setAudioBlob(blob);
                stream.getTracks().forEach(track => track.stop());
            };

            recorder.start();
            setMediaRecorder(recorder);
            setIsRecording(true);
            setRecordingTime(0);

            // Safely clear old intervals
            if (audioTimerRef.current) clearInterval(audioTimerRef.current);
            audioTimerRef.current = setInterval(() => {
                setRecordingTime(prev => prev + 1);
            }, 1000);

            // Cleanup interval when recording stops
            recorder.addEventListener('stop', () => {
                if (audioTimerRef.current) {
                    clearInterval(audioTimerRef.current);
                    audioTimerRef.current = null;
                }
            });

        } catch (err) {
            console.error("Error accessing microphone:", err);
            showToast("Fehler beim Zugriff auf das Mikrofon. Bitte Berechtigungen prüfen.");
        }
    };

    const stopRecording = () => {
        if (mediaRecorder && isRecording) {
            mediaRecorder.stop();
            setIsRecording(false);
        }
    };

    const handleAudioUpload = async () => {
        if (!audioBlob) return;
        setIsProcessing(true);
        try {
            const username = localStorage.getItem("username");
            const sid = getSessionId();
            const formData = new FormData();
            formData.append("file", audioBlob, `audio_${Date.now()}.webm`);

            const res = await fetch(
                `${API_BASE}/files/audio?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                {
                method: "POST",
                headers: sessionHeaders(),
                body: formData
            });

            if (res.ok) {
                const data = await res.json();
                announceUsage(data);
                setAudioBlob(null);
                setRecordingTime(0);
                setIsUploadOpen(false);
                await fetchFiles();
            } else {
                const err = await res.json();
                if (res.status === 402 || (err.detail && err.detail.includes("Nicht genügend Tokens"))) {
                    showToast(err.detail || "Nicht genügend Tokens für diese Aktion.");
                } else if (err.detail && err.detail.includes("API_KEY")) {
                    showToast("Serverfehler: Kein Google Gemini API Key konfiguriert.");
                } else {
                    showToast(`Fehler beim Audio-Upload: ${err.detail || "Unbekannter Fehler"}`);
                }
            }
        } catch (error) {
            console.error(error);
            showToast("Konnte Sprachmemo nicht hochladen.");
        } finally {
            setIsProcessing(false);
        }
    };
    // ----------------------------

    // Helper for AI Actions — jobs of different types may run in parallel
    const handleAIAction = async (endpoint: string, stateSetter: React.Dispatch<React.SetStateAction<string[]>>) => {
        stateSetter((prev) => (prev.includes(endpoint) ? prev : [...prev, endpoint]));
        queueStart(endpoint);
        const jobId = `${folderId}:${endpoint}`;
        const ac = new AbortController();
        registerAiJobAbort(jobId, ac);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const res = await fetch(aiUrl(`${API_BASE}/ai/${endpoint}`), aiFetchInit({
                username,
                folder_id: folderId,
                duration_days: 7,
                model_preference: effectiveModelPreference,
            }, ac.signal));

            if (res.ok) {
                ok = true;
                const data = await res.json();
                announceUsage(data);

                // Open the result immediately from the response (no race condition)
                if (endpoint === 'plan' && data.plan) {
                    setSelectedFile({ id: 'plan_main', name: 'Aktueller Lernplan', type: 'plan', created_at: new Date().toISOString(), content: data.plan });
                } else if (endpoint === 'quiz' && data.quiz) {
                    const generated = { id: `quiz_main_${folderId}`, name: 'AI Quiz', type: 'quiz', created_at: new Date().toISOString(), content: data.quiz };
                    setSelectedFile(generated);
                    upsertGeneratedFile(generated);
                } else if (endpoint === 'flashcards' && data.flashcards) {
                    const generated = { id: `cards_main_${folderId}`, name: 'Generierte Karteikarten', type: 'flashcards', created_at: new Date().toISOString(), content: data.flashcards };
                    setSelectedFile(generated);
                    upsertGeneratedFile(generated);
                } else if (endpoint === 'summary' && data.summary) {
                    setSelectedFile({ id: 'summary_main', name: 'Zusammenfassung', type: 'summary', created_at: new Date().toISOString(), content: data.summary });
                }

                // Also refresh the file list in background
                fetchFiles();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    
                    if (res.status === 402 || (typeof err.detail === 'string' && err.detail.includes("Nicht genügend Tokens"))) {
                        lastError = formatFastApiDetail(err.detail) || errorMsg;
                        showToast(err.detail || "Nicht genügend Tokens. Bitte lade dein Abo in den Einstellungen auf!");
                        return;
                    }

                    if (err.detail === "NO_API_KEY_FOUND" || (typeof err.detail === 'string' && err.detail.includes("API Key"))) {
                        lastError = formatFastApiDetail(err.detail) || "NO_API_KEY_FOUND";
                        showToast("Serverfehler: Der AI Key wurde vom Administrator nicht konfiguriert.");
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Fehler: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch {
                    // Response not JSON — use status code
                    lastError = errorMsg;
                }
                showToast(`Fehler: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobId, ac);
            stateSetter((prev) => prev.filter((t) => t !== endpoint));
            registerAiJobFinished(endpoint, ok);
            queueFinish(endpoint, ok, ok ? undefined : lastError);
        }
    };

    const ensureAiSourcesOrToast = (): boolean => {
        const n = resolveAiSourceIds().length;
        if (n > 0) return true;
        showToast("Bitte wähle unten mindestens eine Datei als KI-Quelle aus.", "info");
        return false;
    };

    const overlayBlocksBulkBar =
        Boolean(selectedFile) ||
        chatDockOpen ||
        isElaborationConfigOpen ||
        isPlanConfigOpen ||
        isQuizConfigOpen ||
        isFlashcardsConfigOpen ||
        isSummaryConfigOpen ||
        isRepetitionConfigOpen ||
        isSmartLearningConfigOpen ||
        isPodcastConfigOpen ||
        isLearningVideoConfigOpen ||
        isUploadOpen ||
        isRefineModalOpen ||
        isCreateSubfolderOpen;

    const handleGenerate = async (type: 'plan' | 'quiz' | 'flashcards' | 'summary' | 'elaboration' | 'repetition') => {
        if (!ensureAiSourcesOrToast()) return;

        if (type === 'plan') {
            setIsPlanConfigOpen(true);
            return;
        }

        if (type === 'quiz') {
            smartLearningPracticeBumpRef.current = false;
            setIsQuizConfigOpen(true);
            return;
        }

        if (type === 'flashcards') {
            smartLearningPracticeBumpRef.current = false;
            setIsFlashcardsConfigOpen(true);
            return;
        }

        if (type === 'summary') {
            setIsSummaryConfigOpen(true);
            return;
        }

        if (type === 'elaboration') {
            setIsElaborationConfigOpen(true);
            return;
        }

        if (type === 'repetition') {
            setIsRepetitionConfigOpen(true);
            return;
        }

        await handleAIAction(type, setIsGenerating);
    };

    const handleAiStudioTool = (key: AiToolKey) => {
        if (key === "smart-learning") {
            if (!ensureAiSourcesOrToast()) return;
            const existing = files.find((f) => f.type === "smart_learning");
            if (existing) {
                void selectFileWithContent(existing);
                return;
            }
            setIsSmartLearningConfigOpen(true);
            return;
        }
        if (key === "podcast") {
            if (!ensureAiSourcesOrToast()) return;
            setIsPodcastConfigOpen(true);
            return;
        }
        if (key === "learning-video") {
            if (!ensureAiSourcesOrToast()) return;
            setIsLearningVideoConfigOpen(true);
            return;
        }
        void handleGenerate(key);
    };

    const handleAiPreset = (preset: "all" | "sources" | "week" | "clear") => {
        if (preset === "sources") {
            void persistAiContext(null);
            return;
        }
        if (preset === "clear") {
            void persistAiContext([]);
            return;
        }
        if (preset === "week") {
            void persistAiContext(thisWeekEligibleIds(files));
            return;
        }
        void persistAiContext(files.filter(isAiContextEligible).map((f) => f.id));
    };

    const moveFileToFolder = async (fileId: string, targetFolderId: string) => {
        try {
            const username = localStorage.getItem("username");
            const sid = localStorage.getItem("session_id") || "";
            const res = await fetch(`${API_BASE}/files/${folderId}/${fileId}/move?session_id=${encodeURIComponent(sid)}`, {
                method: "PUT",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ target_folder_id: targetFolderId, username }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Fehler beim Verschieben: ${err.detail || "Unbekannt"}`);
                return false;
            }
            setFiles((prev) => prev.filter((f) => f.id !== fileId));
            setSelectedFileIds((prev) => {
                if (!prev.has(fileId)) return prev;
                const next = new Set(prev);
                next.delete(fileId);
                return next;
            });
            return true;
        } catch {
            showToast("Netzwerkfehler beim Verschieben der Datei.");
            return false;
        }
    };

    const archiveFile = async (file: FileData, archived: boolean, options?: { skipToast?: boolean }) => {
        const previous = file.archived;
        setFiles((prev) => prev.map((f) => (f.id === file.id ? { ...f, archived } : f)));
        if (archived && aiContextIncludedIds) {
            setAiContextIncludedIds(aiContextIncludedIds.filter((id) => id !== file.id));
        }
        try {
            const username = localStorage.getItem("username");
            const sid = localStorage.getItem("session_id") || "";
            const res = await fetch(`${API_BASE}/files/${folderId}/${file.id}/archive?session_id=${encodeURIComponent(sid)}`, {
                method: "PUT",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, archived }),
            });
            if (!res.ok) {
                setFiles((prev) => prev.map((f) => (f.id === file.id ? { ...f, archived: previous } : f)));
                const err = await res.json().catch(() => ({}));
                showToast(
                    archived
                        ? `Archivieren fehlgeschlagen: ${err.detail || "Unbekannt"}`
                        : `Wiederherstellen fehlgeschlagen: ${err.detail || "Unbekannt"}`,
                );
                return false;
            }
            if (!options?.skipToast) {
                showToast(archived ? "Datei archiviert." : "Datei wiederhergestellt.", "success");
            }
            return true;
        } catch {
            setFiles((prev) => prev.map((f) => (f.id === file.id ? { ...f, archived: previous } : f)));
            showToast(archived ? "Netzwerkfehler beim Archivieren." : "Netzwerkfehler beim Wiederherstellen.");
            return false;
        }
    };

    const renameFileInline = async (file: FileData, newName: string) => {
        try {
            const username = localStorage.getItem("username");
            const sid = localStorage.getItem("session_id") || "";
            const res = await fetch(`${API_BASE}/files/${folderId}/${file.id}/rename?session_id=${encodeURIComponent(sid)}`, {
                method: "PUT",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, name: newName }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Umbenennen fehlgeschlagen: ${err.detail || "Unbekannt"}`);
                return;
            }
            setFiles((prev) => prev.map((f) => (f.id === file.id ? { ...f, name: newName } : f)));
        } catch {
            showToast("Netzwerkfehler beim Umbenennen.");
        }
    };

    const handleQuizGenerate = async () => {
        setIsQuizConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('quiz') ? prev : [...prev, 'quiz']));
        queueStart('quiz');
        const jobId = `${folderId}:quiz`;
        const ac = new AbortController();
        registerAiJobAbort(jobId, ac);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/quiz`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    model_preference: effectiveModelPreference,
                    quiz_question_count: quizQuestionCount,
                    quiz_difficulty: quizDifficulty,
                    focus: buildFocusWithAttachments(quizFocus, focusTopicFiles),
                    included_file_ids,
                }),
                signal: ac.signal,
            });

            const data = await readGeneratedAiPayload(res, username || "", ac.signal);
            if (data) {
                ok = true;
                announceUsage(data);
                const generated: FileData = {
                    id: typeof data.file_id === "string" ? data.file_id : `quiz_main_${folderId}`,
                    name: 'AI Quiz',
                    type: 'quiz',
                    created_at: new Date().toISOString(),
                    content: data.quiz
                };
                upsertGeneratedFile(generated);
                setSelectedFile(generated);
                fetchFiles();
                void bumpSmartLearningPracticeSession();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                let linkUrl: string | undefined;
                let linkLabel: string | undefined;
                try {
                    const err = await res.json();
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    linkUrl = parsed.linkUrl;
                    linkLabel = parsed.linkLabel;
                    lastError = errorMsg;
                } catch {
                    // ignore parse errors
                    lastError = errorMsg;
                }
                showToast(`Quiz-Fehler: ${errorMsg}`, 'error', { linkUrl, linkLabel });
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobId, ac);
            setIsGenerating((prev) => prev.filter((t) => t !== 'quiz'));
            registerAiJobFinished('quiz', ok);
            queueFinish('quiz', ok, ok ? undefined : lastError);
        }
    };

    const handleFlashcardsGenerate = async () => {
        setIsFlashcardsConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('flashcards') ? prev : [...prev, 'flashcards']));
        queueStart('flashcards');
        const jobIdFc = `${folderId}:flashcards`;
        const acFc = new AbortController();
        registerAiJobAbort(jobIdFc, acFc);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/flashcards`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    model_preference: effectiveModelPreference,
                    flashcards_count: flashcardsCount,
                    flashcards_max_text: flashcardsMaxText,
                    focus: buildFocusWithAttachments(flashcardsFocus, focusTopicFiles),
                    included_file_ids,
                }),
                signal: acFc.signal,
            });

            const data = await readGeneratedAiPayload(res, username || "", acFc.signal);
            if (data) {
                ok = true;
                announceUsage(data);
                const generated: FileData = {
                    id: typeof data.file_id === "string" ? data.file_id : `cards_main_${folderId}`,
                    name: 'Generierte Karteikarten',
                    type: 'flashcards',
                    created_at: new Date().toISOString(),
                    content: data.flashcards
                };
                upsertGeneratedFile(generated);
                setSelectedFile(generated);
                fetchFiles();
                void bumpSmartLearningPracticeSession();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                let linkUrl: string | undefined;
                let linkLabel: string | undefined;
                try {
                    const err = await res.json();
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    linkUrl = parsed.linkUrl;
                    linkLabel = parsed.linkLabel;
                    lastError = errorMsg;
                } catch {
                    // ignore parse errors
                    lastError = errorMsg;
                }
                showToast(`Karteikarten-Fehler: ${errorMsg}`, 'error', { linkUrl, linkLabel });
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobIdFc, acFc);
            setIsGenerating((prev) => prev.filter((t) => t !== 'flashcards'));
            registerAiJobFinished('flashcards', ok);
            queueFinish('flashcards', ok, ok ? undefined : lastError);
        }
    };

    const handleSummaryGenerate = async () => {
        setIsSummaryConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('summary') ? prev : [...prev, 'summary']));
        queueStart('summary');
        const jobIdSum = `${folderId}:summary`;
        const acSum = new AbortController();
        registerAiJobAbort(jobIdSum, acSum);
        let ok = false;
        let lastError: string | undefined;
        // Pass detailLevel to backend (Need to update ai/summary endpoint to accept this optionally, 
        // or just append it to a prompt. If backend doesn't accept it yet, we just generate standard for now.
        // I will add `detail_level` to the POST body.)
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/summary`), aiFetchInit({
                    username,
                    folder_id: folderId,
                    detail_level: summaryDetailLevel,
                    model_preference: effectiveModelPreference,
                    learning_mode: learningMode,
                    focus: buildFocusWithAttachments(summaryFocus, focusTopicFiles),
                    included_file_ids,
            }, acSum.signal));

            const data = await readGeneratedAiPayload(res, username || "", acSum.signal);
            if (data && typeof data.summary === "string") {
                ok = true;
                announceUsage(data);
                setSelectedFile({
                    id: typeof data.file_id === "string" ? data.file_id : `summary_main_${folderId}`,
                    name: 'Automatische Zusammenfassung',
                    type: 'summary',
                    created_at: new Date().toISOString(),
                    content: data.summary
                });
                fetchFiles();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    if (err.detail === "NO_API_KEY_FOUND" || (typeof err.detail === 'string' && err.detail.includes("API Key"))) {
                        lastError = formatFastApiDetail(err.detail) || "NO_API_KEY_FOUND";
                        const goToSettings = confirm("⚠️ Kein AI Key gefunden!\n\nDu musst erst deinen Google Gemini API Key in den Einstellungen hinterlegen, um AI-Features zu nutzen.\n\nJetzt zu den Einstellungen?");
                        if (goToSettings) router.push("/settings");
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Zusammenfassungs-Fehler: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch { /* not JSON */ lastError = errorMsg; }
                showToast(`Zusammenfassungs-Fehler: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobIdSum, acSum);
            setIsGenerating((prev) => prev.filter((t) => t !== 'summary'));
            registerAiJobFinished('summary', ok);
            queueFinish('summary', ok, ok ? undefined : lastError);
        }
    };

    const mapElaborationDetailLevel = (level: string) =>
        level === "Ausführlich" ? "Detailliert" : level;

    const pollElaborationJob = async (
        jid: string,
        username: string,
        signal: AbortSignal,
    ): Promise<{ data: Record<string, unknown> | null; lastError?: string }> => {
        const pollMs = 2000;
        const maxPolls = 600;
        let lastError: string | undefined;
        for (let i = 0; i < maxPolls; i++) {
            if (signal.aborted) break;
            await new Promise((r) => setTimeout(r, pollMs));
            const st = await fetch(
                `${API_BASE}/ai/elaboration/status/${encodeURIComponent(jid)}?username=${encodeURIComponent(username || "")}`,
                { signal },
            );
            if (!st.ok) {
                lastError = `HTTP ${st.status}`;
                try {
                    const err = await st.json();
                    lastError = formatFastApiDetail(err.detail) || lastError;
                } catch {
                    /* ignore */
                }
                return { data: null, lastError };
            }
            const j = (await st.json()) as { status: string; detail?: string };
            if (j.status === "done") {
                return { data: j as Record<string, unknown> };
            }
            if (j.status === "error") {
                return { data: null, lastError: j.detail || "Fehler bei der Erstellung." };
            }
        }
        return { data: null, lastError: lastError };
    };

    const handleElaborationContinue = async () => {
        if (!selectedFile || selectedFile.type !== "elaboration") return;
        setIsGenerating((prev) => (prev.includes("elaboration") ? prev : [...prev, "elaboration"]));
        queueStart("elaboration");
        const jobIdElab = `${folderId}:elaboration-continue`;
        const acElab = new AbortController();
        registerAiJobAbort(jobIdElab, acElab);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const res = await fetch(aiUrl(`${API_BASE}/ai/elaboration/continue`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    file_id: selectedFile.id,
                    model_preference: effectiveModelPreference,
                }),
                signal: acElab.signal,
            });
            if (res.status === 202) {
                const start = await res.json();
                const jid = start.job_id as string | undefined;
                if (!jid) {
                    lastError = "Keine Job-ID vom Server.";
                    showToast(`Fortsetzung: ${lastError}`);
                } else {
                    const { data, lastError: pollErr } = await pollElaborationJob(jid, username || "", acElab.signal);
                    if (pollErr) {
                        lastError = pollErr;
                        showApiErrorToast(lastError, `Fortsetzung: ${String(lastError)}`);
                    } else if (data && typeof data.elaboration === "string") {
                        const elab = (data.elaboration as string).trim();
                        if (!elab || elab.length < 40) {
                            lastError = "Die Fortsetzung kam ohne nutzbaren Text zurück.";
                            showToast(lastError);
                        } else {
                            ok = true;
                            announceUsage(data);
                            const fid =
                                typeof data.file_id === "string" ? data.file_id : selectedFile.id;
                            setSelectedFile({
                                ...selectedFile,
                                id: fid,
                                content: data.elaboration,
                            });
                            await fetchFiles();
                        }
                    } else if (!acElab.signal.aborted) {
                        lastError =
                            "Zeitüberschreitung — die Fortsetzung dauert ungewöhnlich lange. Bitte später prüfen.";
                        showToast(lastError);
                    }
                }
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Fortsetzung-Fehler: ${errorMsg}`, "error", {
                        linkUrl: parsed.linkUrl,
                        linkLabel: parsed.linkLabel,
                    });
                } catch {
                    lastError = errorMsg;
                    showToast(`Fortsetzung-Fehler: ${errorMsg}`);
                }
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobIdElab, acElab);
            setIsGenerating((prev) => prev.filter((t) => t !== "elaboration"));
            registerAiJobFinished("elaboration", ok);
            queueFinish("elaboration", ok, ok ? undefined : lastError);
        }
    };

    const handleElaborationGenerate = async () => {
        setIsElaborationConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('elaboration') ? prev : [...prev, 'elaboration']));
        queueStart('elaboration');
        const jobIdElab = `${folderId}:elaboration`;
        const acElab = new AbortController();
        registerAiJobAbort(jobIdElab, acElab);
        let ok = false;
        let lastError: string | undefined;
        let resultFileId: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/elaboration`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    detail_level: mapElaborationDetailLevel(elaborationDetailLevel),
                    custom_rules: buildFocusWithAttachments(elaborationRules, focusTopicFiles) || "",
                    focus: buildFocusWithAttachments(elaborationRules, focusTopicFiles),
                    model_preference: effectiveModelPreference,
                    included_file_ids,
                }),
                signal: acElab.signal,
            });

            if (res.status === 202) {
                const start = await res.json();
                const jid = start.job_id as string | undefined;
                if (!jid) {
                    lastError = "Keine Job-ID vom Server.";
                    showToast(`Ausarbeitung: ${lastError}`);
                } else {
                    const { data, lastError: pollErr } = await pollElaborationJob(
                        jid,
                        username || "",
                        acElab.signal,
                    );
                    if (pollErr) {
                        lastError = pollErr;
                        showApiErrorToast(lastError, `Ausarbeitung: ${String(lastError)}`);
                    } else if (data && typeof data.elaboration === "string") {
                        const elab = (data.elaboration as string).trim();
                        if (!elab || elab.length < 40) {
                            lastError =
                                "Die Ausarbeitung kam ohne nutzbaren Text zurück. Bitte erneut versuchen oder Material prüfen.";
                            showToast(lastError);
                        } else if (typeof data.file_id !== "string" || !data.file_id) {
                            lastError = "Server lieferte keine Datei-ID für die Ausarbeitung.";
                            showToast(lastError);
                        } else {
                            ok = true;
                            announceUsage(data);
                            resultFileId = data.file_id;
                            const generated: FileData = {
                                id: data.file_id,
                                name: "Ausarbeitung",
                                type: "elaboration",
                                created_at: new Date().toISOString(),
                                content: data.elaboration,
                            };
                            upsertGeneratedFile(generated);
                            setSelectedFile(generated);
                            await fetchFiles();
                            setSelectedFile((prev) => {
                                if (!prev || prev.id === data.file_id) return prev;
                                return { ...prev, id: data.file_id as string };
                            });
                        }
                    } else if (!lastError && !acElab.signal.aborted) {
                        lastError =
                            "Zeitüberschreitung — die Ausarbeitung dauert ungewöhnlich lange. Bitte später in den Dateien prüfen oder erneut versuchen.";
                        showToast(lastError);
                    }
                }
            } else if (res.ok) {
                const data = await res.json();
                if (typeof data.file_id === "string" && data.file_id && typeof data.elaboration === "string") {
                    ok = true;
                    announceUsage(data);
                    resultFileId = data.file_id;
                    const generated: FileData = {
                        id: data.file_id,
                        name: "Ausarbeitung",
                        type: "elaboration",
                        created_at: new Date().toISOString(),
                        content: data.elaboration,
                    };
                    upsertGeneratedFile(generated);
                    setSelectedFile(generated);
                    await fetchFiles();
                } else {
                    lastError = "Server lieferte keine gültige Ausarbeitung.";
                    showToast(lastError);
                }
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    if (err.detail === "NO_API_KEY_FOUND" || (typeof err.detail === 'string' && err.detail.includes("API Key"))) {
                        lastError = formatFastApiDetail(err.detail) || "NO_API_KEY_FOUND";
                        const goToSettings = confirm("⚠️ Kein AI Key gefunden!\n\nJetzt zu den Einstellungen?");
                        if (goToSettings) router.push("/settings");
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Ausarbeitungs-Fehler: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch { /* ignore */ lastError = errorMsg; }
                showToast(`Ausarbeitungs-Fehler: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobIdElab, acElab);
            setIsGenerating((prev) => prev.filter((t) => t !== 'elaboration'));
            registerAiJobFinished('elaboration', ok, resultFileId);
            queueFinish('elaboration', ok, ok ? undefined : lastError);
        }
    };

    const handleRepetitionGenerate = async () => {
        setIsRepetitionConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('repetition') ? prev : [...prev, 'repetition']));
        queueStart('repetition');
        const jobIdRep = `${folderId}:repetition`;
        const acRep = new AbortController();
        registerAiJobAbort(jobIdRep, acRep);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/repetition`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    custom_rules: repetitionRules,
                    focus: buildFocusWithAttachments(repetitionRules, focusTopicFiles),
                    model_preference: effectiveModelPreference,
                    learning_mode: learningMode,
                    included_file_ids,
                }),
                signal: acRep.signal,
            });

            if (res.ok) {
                ok = true;
                const data = await res.json();
                announceUsage(data);
                setSelectedFile({
                    id: `repetition_${Date.now()}`,
                    name: 'Wiederholungsbogen',
                    type: 'repetition',
                    created_at: new Date().toISOString(),
                    content: data.repetition
                });
                fetchFiles();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    if (err.detail === "NO_API_KEY_FOUND" || (typeof err.detail === 'string' && err.detail.includes("API Key"))) {
                        lastError = formatFastApiDetail(err.detail) || "NO_API_KEY_FOUND";
                        const goToSettings = confirm("⚠️ Kein AI Key gefunden!\n\nJetzt zu den Einstellungen?");
                        if (goToSettings) router.push("/settings");
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Fehler: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch { /* ignore */ lastError = errorMsg; }
                showToast(`Fehler: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Ein Fehler ist aufgetreten.");
            }
        } finally {
            unregisterAiJobAbort(jobIdRep, acRep);
            setIsGenerating((prev) => prev.filter((t) => t !== 'repetition'));
            registerAiJobFinished('repetition', ok);
            queueFinish('repetition', ok, ok ? undefined : lastError);
        }
    };

    const handlePodcastGenerate = async () => {
        setIsPodcastConfigOpen(false);
        try {
            localStorage.setItem(
                PODCAST_SETTINGS_KEY,
                JSON.stringify({
                    ttsVoice: podcastTtsVoice,
                    ttsVoiceB: podcastTtsVoiceB,
                })
            );
        } catch {
            /* ignore */
        }
        setIsGenerating((prev) => (prev.includes('podcast') ? prev : [...prev, 'podcast']));
        queueStart('podcast');
        const jobId = `${folderId}:podcast`;
        const ac = new AbortController();
        registerAiJobAbort(jobId, ac);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/podcast`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    model_preference: effectiveModelPreference,
                    tts_voice: podcastTtsVoice,
                    tts_voice_b: podcastTtsVoiceB,
                    focus: buildFocusWithAttachments(podcastFocus, focusTopicFiles),
                    included_file_ids,
                }),
                signal: ac.signal,
            });
            if (res.status === 202) {
                const start = await res.json();
                const jid = start.job_id as string | undefined;
                if (!jid) {
                    lastError = "Keine Job-ID vom Server.";
                    showToast(`Podcast: ${lastError}`);
                } else {
                    const pollMs = 2000;
                    const maxPolls = 600;
                    let data: Record<string, unknown> | null = null;
                    for (let i = 0; i < maxPolls; i++) {
                        if (ac.signal.aborted) break;
                        await new Promise((r) => setTimeout(r, pollMs));
                        const st = await fetch(
                            `${API_BASE}/ai/podcast/status/${encodeURIComponent(jid)}?username=${encodeURIComponent(username || "")}`,
                            { signal: ac.signal }
                        );
                        if (!st.ok) {
                            lastError = `HTTP ${st.status}`;
                            try {
                                const err = await st.json();
                                lastError = formatFastApiDetail(err.detail) || lastError;
                            } catch {
                                /* ignore */
                            }
                            showToast(`Podcast: ${lastError}`);
                            break;
                        }
                        const j = (await st.json()) as { status: string; detail?: string };
                        if (j.status === "done") {
                            data = j as Record<string, unknown>;
                            break;
                        }
                        if (j.status === "error") {
                            lastError = j.detail || "Fehler bei der Erstellung.";
                            showApiErrorToast(
                                lastError,
                                lastError.includes("OPENAI") ? String(lastError) : `Podcast: ${String(lastError)}`
                            );
                            break;
                        }
                    }
                    if (data && data.file_id) {
                        ok = true;
                        announceUsage(data);
                        await fetchFiles();
                        const generated: FileData = {
                            id: String(data.file_id),
                            name: (data.filename as string) || "Podcast.mp3",
                            type: "audio",
                            created_at: new Date().toISOString(),
                        };
                        upsertGeneratedFile(generated);
                        setSelectedFile(generated);
                    } else if (!lastError && !ac.signal.aborted) {
                        lastError =
                            "Zeitüberschreitung — der Podcast dauert ungewöhnlich lange. Bitte später in den Dateien prüfen oder erneut versuchen.";
                        showToast(lastError);
                    }
                }
            } else if (res.ok) {
                ok = true;
                const data = await res.json();
                announceUsage(data);
                await fetchFiles();
                const generated: FileData = {
                    id: data.file_id,
                    name: data.filename || "Podcast.mp3",
                    type: "audio",
                    created_at: new Date().toISOString(),
                };
                upsertGeneratedFile(generated);
                setSelectedFile(generated);
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    if (res.status === 503 || (typeof err.detail === "string" && err.detail.includes("OPENAI"))) {
                        const parsed = parseAiApiDetail(err.detail);
                        lastError = parsed.text || errorMsg;
                        showToast(parsed.text || "OpenAI TTS nicht konfiguriert.", 'error', {
                            linkUrl: parsed.linkUrl,
                            linkLabel: parsed.linkLabel,
                        });
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Podcast: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch {
                    lastError = errorMsg;
                }
                showToast(`Podcast: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Podcast konnte nicht erstellt werden.");
            }
        } finally {
            unregisterAiJobAbort(jobId, ac);
            setIsGenerating((prev) => prev.filter((t) => t !== "podcast"));
            registerAiJobFinished("podcast", ok);
            queueFinish("podcast", ok, ok ? undefined : lastError);
        }
    };

    const handleLearningVideoGenerate = async () => {
        setIsLearningVideoConfigOpen(false);
        try {
            localStorage.setItem(
                LEARNING_VIDEO_SETTINGS_KEY,
                JSON.stringify({
                    targetScenes: lvTargetScenes,
                    narrationDepth: lvNarrationDepth,
                    visualStyle: lvVisualStyle,
                    useStockImages: lvUseStockImages,
                    slideMotion: lvSlideMotion,
                    slideCrossfade: lvSlideCrossfade,
                    ttsVoice: lvTtsVoice,
                })
            );
        } catch {
            /* ignore */
        }
        setIsGenerating((prev) => (prev.includes("learning-video") ? prev : [...prev, "learning-video"]));
        queueStart("learning-video");
        const jobId = `${folderId}:learning-video`;
        const ac = new AbortController();
        registerAiJobAbort(jobId, ac);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/learning-video`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    model_preference: effectiveModelPreference,
                    target_scenes: lvTargetScenes,
                    narration_depth: lvNarrationDepth,
                    visual_style: lvVisualStyle,
                    use_stock_images: lvUseStockImages,
                    slide_motion: lvSlideMotion,
                    slide_crossfade: lvSlideCrossfade,
                    tts_voice: lvTtsVoice,
                    focus: buildFocusWithAttachments(lvFocus, focusTopicFiles),
                    included_file_ids,
                }),
                signal: ac.signal,
            });
            if (res.status === 202) {
                const start = await res.json();
                const jid = start.job_id as string | undefined;
                if (!jid) {
                    lastError = "Keine Job-ID vom Server.";
                    showToast(`Lernvideo: ${lastError}`);
                } else {
                    const pollMs = 2000;
                    const maxPolls = 600;
                    let data: Record<string, unknown> | null = null;
                    for (let i = 0; i < maxPolls; i++) {
                        if (ac.signal.aborted) break;
                        await new Promise((r) => setTimeout(r, pollMs));
                        const st = await fetch(
                            `${API_BASE}/ai/learning-video/status/${encodeURIComponent(jid)}?username=${encodeURIComponent(username || "")}`,
                            { signal: ac.signal }
                        );
                        if (!st.ok) {
                            lastError = `HTTP ${st.status}`;
                            try {
                                const err = await st.json();
                                lastError = formatFastApiDetail(err.detail) || lastError;
                            } catch {
                                /* ignore */
                            }
                            showToast(`Lernvideo: ${lastError}`);
                            break;
                        }
                        const j = (await st.json()) as { status: string; detail?: string };
                        if (j.status === "done") {
                            data = j as Record<string, unknown>;
                            break;
                        }
                        if (j.status === "error") {
                            lastError = j.detail || "Fehler bei der Erstellung.";
                            showApiErrorToast(
                                lastError,
                                lastError.includes("OPENAI") ? String(lastError) : `Lernvideo: ${String(lastError)}`
                            );
                            break;
                        }
                    }
                    if (data && data.file_id) {
                        ok = true;
                        announceUsage(data);
                        await fetchFiles();
                        const generated: FileData = {
                            id: String(data.file_id),
                            name: (data.title as string) || (data.filename as string) || "Lernvideo.mp4",
                            type: "video",
                            created_at: new Date().toISOString(),
                        };
                        upsertGeneratedFile(generated);
                        setSelectedFile(generated);
                    } else if (!lastError && !ac.signal.aborted) {
                        lastError = "Zeitüberschreitung — das Lernvideo dauert ungewöhnlich lange. Bitte später in den Dateien prüfen oder erneut versuchen.";
                        showToast(lastError);
                    }
                }
            } else if (res.ok) {
                ok = true;
                const data = await res.json();
                announceUsage(data);
                await fetchFiles();
                const generated: FileData = {
                    id: data.file_id,
                    name: data.title || data.filename || "Lernvideo.mp4",
                    type: "video",
                    created_at: new Date().toISOString(),
                };
                upsertGeneratedFile(generated);
                setSelectedFile(generated);
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    if (res.status === 503 || (typeof err.detail === "string" && err.detail.includes("OPENAI"))) {
                        const parsed = parseAiApiDetail(err.detail);
                        lastError = parsed.text || errorMsg;
                        showToast(parsed.text || "OpenAI TTS nicht konfiguriert.", 'error', {
                            linkUrl: parsed.linkUrl,
                            linkLabel: parsed.linkLabel,
                        });
                        return;
                    }
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    lastError = errorMsg;
                    showToast(`Lernvideo: ${errorMsg}`, 'error', { linkUrl: parsed.linkUrl, linkLabel: parsed.linkLabel });
                    return;
                } catch {
                    lastError = errorMsg;
                }
                showToast(`Lernvideo: ${errorMsg}`);
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error(error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast("Lernvideo konnte nicht erstellt werden.");
            }
        } finally {
            unregisterAiJobAbort(jobId, ac);
            setIsGenerating((prev) => prev.filter((t) => t !== "learning-video"));
            registerAiJobFinished("learning-video", ok);
            queueFinish("learning-video", ok, ok ? undefined : lastError);
        }
    };

    const handlePlanGenerate = async () => {
        setIsPlanConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('plan') ? prev : [...prev, 'plan']));
        queueStart('plan');
        const jobIdPlan = `${folderId}:plan`;
        const acPlan = new AbortController();
        registerAiJobAbort(jobIdPlan, acPlan);
        let ok = false;
        let lastError: string | undefined;
        // Calculate duration from end date if selected
        let days = planDays;
        if (planUseDate && planEndDate) {
            const end = new Date(planEndDate);
            const today = new Date();
            today.setHours(0, 0, 0, 0);
            const diff = Math.ceil((end.getTime() - today.getTime()) / (1000 * 60 * 60 * 24));
            days = Math.max(1, diff);
        }

        try {
            const username = localStorage.getItem("username");
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(aiUrl(`${API_BASE}/ai/plan`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    duration_days: days,
                    hours_per_day: planHoursPerDay,
                    active_days: planActiveDays.length < 7 ? planActiveDays : undefined,
                    model_preference: effectiveModelPreference,
                    learning_mode: learningMode,
                    focus: buildFocusWithAttachments(planFocus, focusTopicFiles),
                    exam_date: planUseDate && planEndDate ? planEndDate : undefined,
                    included_file_ids,
                }),
                signal: acPlan.signal,
            });

            const data = await readGeneratedAiPayload(res, username || "", acPlan.signal);
            if (data) {
                announceUsage(data);
                if (data.plan && Array.isArray(data.plan) && data.plan.length > 0) {
                    ok = true;
                    setSelectedFile({
                        id: 'plan_main',
                        name: 'Aktueller Lernplan',
                        type: 'plan',
                        created_at: new Date().toISOString(),
                        content: data.plan
                    });
                } else {
                    showToast("Lernplan wurde generiert, ist aber leer. Bitte prüfe ob Material im Ordner vorhanden ist.");
                }
                fetchFiles();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                let linkUrl: string | undefined;
                let linkLabel: string | undefined;
                try {
                    const err = await res.json();
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    linkUrl = parsed.linkUrl;
                    linkLabel = parsed.linkLabel;
                    lastError = errorMsg;
                } catch { /* ignore */ lastError = errorMsg; }
                showToast(`Lernplan-Fehler: ${errorMsg}`, 'error', { linkUrl, linkLabel });
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error("Plan error:", error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast(`Netzwerk-Fehler: ${String(error)}`);
            }
        } finally {
            unregisterAiJobAbort(jobIdPlan, acPlan);
            setIsGenerating((prev) => prev.filter((t) => t !== 'plan'));
            registerAiJobFinished('plan', ok);
            queueFinish('plan', ok, ok ? undefined : lastError);
        }
    };

    const handleSmartLearningGenerate = async () => {
        setIsSmartLearningConfigOpen(false);
        setIsGenerating((prev) => (prev.includes('smart-learning') ? prev : [...prev, 'smart-learning']));
        queueStart('smart-learning');
        const jobId = `${folderId}:smart-learning`;
        const ac = new AbortController();
        registerAiJobAbort(jobId, ac);
        let ok = false;
        let lastError: string | undefined;
        try {
            const username = localStorage.getItem("username");
            const sid = getSessionId();
            const included_file_ids = await syncAiContextBeforeGenerate();
            const res = await fetch(
                `${API_BASE}/ai/smart-learning?session_id=${encodeURIComponent(sid)}`,
                {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    focus: buildFocusWithAttachments(smartLearningFocus, focusTopicFiles),
                    exam_date: smartLearningExamDate || undefined,
                    model_preference: effectiveModelPreference,
                    included_file_ids,
                    learn_content_mode: smartLearningContentMode === "auto" ? undefined : smartLearningContentMode,
                    scope_intensity: smartLearningScopeIntensity,
                }),
                signal: ac.signal,
            });

            const data = await readGeneratedAiPayload(res, username || "", ac.signal);
            if (data) {
                announceUsage(data);
                const journey = normalizeSmartLearningContent(
                    data.smart_learning || data.file?.content,
                    data.file?.name || 'Smart Learning'
                );
                journey.settings = {
                    ...(journey.settings || {
                        difficulty: "exam",
                        question_frequency: "standard",
                        focus_mode: "balanced",
                        exam_preset: "standard",
                    }),
                    learn_content_mode: (smartLearningContentMode === "auto"
                        ? journey.settings?.learn_content_mode || materialProfile?.learn_content_mode || "mix"
                        : smartLearningContentMode) as "concepts" | "flashcards" | "mix",
                    scope: journey.settings?.scope || smartLearningScopeIntensity,
                    unlock_all_chapters:
                        journey.settings?.unlock_all_chapters ??
                        smartLearningScopeIntensity === "exam_week",
                };
                if (journey.chapters.length > 0 || journey.title) {
                    ok = true;
                    const generated: FileData = {
                        id: data.file?.id || `smart_main_${folderId}`,
                        name: data.file?.name || journey.title || 'Smart Learning',
                        type: 'smart_learning',
                        created_at: new Date().toISOString(),
                        content: journey,
                    };
                    if (smartLearningStartDeepAfter) {
                        try {
                            sessionStorage.setItem("blop_smart_deep_minutes", String(smartLearningDeepBudget));
                        } catch { /* ignore */ }
                    }
                    upsertGeneratedFile(generated);
                    setSelectedFile(generated);
                    showToast(
                        smartLearningStartDeepAfter
                            ? `Smart Learning bereit — starte ${smartLearningDeepBudget}-Min Intensive Session…`
                            : "Smart Learning bereit.",
                        "success"
                    );
                } else {
                    showToast("Smart Learning wurde generiert, ist aber leer. Bitte prüfe ob Material im Ordner vorhanden ist.");
                }
                fetchFiles();
            } else {
                let errorMsg = `HTTP ${res.status}`;
                let linkUrl: string | undefined;
                let linkLabel: string | undefined;
                try {
                    const err = await res.json();
                    const parsed = parseAiApiDetail(err.detail);
                    errorMsg = parsed.text || errorMsg;
                    linkUrl = parsed.linkUrl;
                    linkLabel = parsed.linkLabel;
                    lastError = errorMsg;
                } catch { /* ignore */ lastError = errorMsg; }
                showToast(`Smart-Learning-Fehler: ${errorMsg}`, 'error', { linkUrl, linkLabel });
            }
        } catch (error) {
            if (isAbortError(error)) {
                lastError = "Abgebrochen";
                showToast("Vorgang abgebrochen.", "info");
            } else {
                console.error("Smart Learning error:", error);
                lastError = error instanceof Error ? error.message : String(error);
                showToast(`Netzwerk-Fehler: ${String(error)}`);
            }
        } finally {
            unregisterAiJobAbort(jobId, ac);
            setIsGenerating((prev) => prev.filter((t) => t !== 'smart-learning'));
            registerAiJobFinished('smart-learning', ok);
            queueFinish('smart-learning', ok, ok ? undefined : lastError);
        }
    };

    const bumpSmartLearningPracticeSession = async () => {
        if (!smartLearningPracticeBumpRef.current) return;
        smartLearningPracticeBumpRef.current = false;
        try {
            const username = localStorage.getItem("username") || "";
            const sid = localStorage.getItem("session_id") || "";
            if (!username || !sid) return;
            const existing = files.find((f) => f.type === "smart_learning" || f.id === `smart_main_${folderId}`);
            let journeySource = existing?.content;
            if (existing && (journeySource === undefined || journeySource === null)) {
                const itemRes = await fetch(
                    `${API_BASE}/files/item/${encodeURIComponent(existing.id)}?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`,
                    { headers: { "X-Session-Id": sid } }
                );
                if (itemRes.ok) {
                    const full = await itemRes.json();
                    journeySource = full.content;
                    setFiles((prev) =>
                        prev.map((f) => (f.id === existing.id ? { ...f, content: full.content } : f))
                    );
                }
            }
            const journey = normalizeSmartLearningContent(journeySource, existing?.name || "Smart Learning");
            const nextSessions = (journey.progress?.practice_sessions || 0) + 1;
            const res = await fetch(
                `${API_BASE}/ai/smart-learning/progress?session_id=${encodeURIComponent(sid)}`,
                {
                    method: "PATCH",
                    headers: {
                        "Content-Type": "application/json",
                        "X-Session-Id": sid,
                    },
                    body: JSON.stringify({
                        username,
                        folder_id: folderId,
                        completed_chapter_ids: journey.progress?.completed_chapter_ids || [],
                        completed_lesson_ids: journey.progress?.completed_lesson_ids || [],
                        practice_sessions: nextSessions,
                    }),
                }
            );
            if (!res.ok) return;
            const data = await res.json().catch(() => ({}));
            const updated = normalizeSmartLearningContent(data.smart_learning || {
                ...journey,
                progress: { ...journey.progress, practice_sessions: nextSessions },
            }, journey.title);
            setFiles((prev) =>
                prev.map((f) =>
                    f.type === "smart_learning" || f.id === `smart_main_${folderId}`
                        ? { ...f, content: updated, name: updated.title || f.name }
                        : f
                )
            );
        } catch {
            /* non-blocking */
        }
    };

    const handleTaskHelp = async (taskDescription: string) => {
        setActiveTaskTitle(taskDescription.substring(0, 60) + (taskDescription.length > 60 ? '...' : ''));
        setTaskHelpContent('');
        setIsTaskHelpOpen(true);
        setIsTaskHelpLoading(true);

        try {
            const username = localStorage.getItem("username");
            const res = await fetch(aiUrl(`${API_BASE}/ai/task-help`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    task_description: taskDescription,
                    model_preference: effectiveModelPreference
                })
            });

            if (res.ok) {
                const data = await res.json();
                announceUsage(data);
                setTaskHelpContent(data.help_text || "Keine Erklärung generiert.");
            } else {
                let errorMsg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    errorMsg = err.detail || errorMsg;
                } catch { /* ignore */ }
                setTaskHelpContent(`Fehler beim Laden der Hilfe: ${errorMsg}`);
            }
        } catch (error) {
            console.error("Task Help Error:", error);
            setTaskHelpContent("Netzwerkfehler beim Laden der Hilfe.");
        } finally {
            setIsTaskHelpLoading(false);
        }
    };
    const handleRenameFile = async () => {
        if (!renameFileValue.trim() || !fileToRename) return;

        setIsRenamingFile(true);
        try {
            const username = localStorage.getItem("username");
            const sid = localStorage.getItem("session_id") || "";
            const res = await fetch(`${API_BASE}/files/${folderId}/${fileToRename.id}/rename?session_id=${encodeURIComponent(sid)}`, {
                method: "PUT",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ name: renameFileValue, username }),
            });

            if (res.ok) {
                const nextName = renameFileValue;
                const renamedId = fileToRename.id;
                setFiles((prev) => prev.map((f) => (f.id === renamedId ? { ...f, name: nextName } : f)));
                if (selectedFile?.id === renamedId) {
                    setSelectedFile({ ...selectedFile, name: nextName });
                }
                setIsRenameFileOpen(false);
                setFileToRename(null);
                setRenameFileValue("");
            } else {
                const err = await res.json();
                showToast(`Fehler beim Umbenennen: ${err.detail || 'Unbekannt'}`);
            }
        } catch (error) {
            console.error("Error renaming file:", error);
            showToast("Netzwerkfehler beim Umbenennen.");
        } finally {
            setIsRenamingFile(false);
        }
    };

    const handleDeleteFile = async (file: FileData, options?: { skipConfirm?: boolean }) => {
        if (!options?.skipConfirm && !confirm(`"${file.name}" wirklich löschen?`)) return;
        const username = localStorage.getItem('username');
        const sid = localStorage.getItem('session_id') || '';
        const previous = files;
        setFiles((prev) => prev.filter((item) => item.id !== file.id));
        setSelectedFileIds((prev) => {
            if (!prev.has(file.id)) return prev;
            const next = new Set(prev);
            next.delete(file.id);
            return next;
        });
        if (selectedFile?.id === file.id) {
            setSelectedFile(null);
            setIsEditingFile(false);
        }
        const res = await fetch(
            `${API_BASE}/files/${file.id}?username=${encodeURIComponent(username || '')}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
            { method: 'DELETE', headers: { 'X-Session-Id': sid } }
        );
        if (!res.ok) {
            setFiles(previous);
            showToast('Fehler beim Löschen.');
        }
    };

    const handleCopyFile = (file: FileData) => {
        setCopiedFile({ id: file.id, name: file.name });
        showToast(`"${file.name}" kopiert.`, "success");
    };

    const handlePasteCopiedFile = async () => {
        if (!copiedFile) {
            showToast("Keine Datei im Kopier-Buffer.");
            return;
        }
        const username = localStorage.getItem("username");
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        try {
            const res = await fetch(`${API_BASE}/files/${encodeURIComponent(copiedFile.id)}/copy?session_id=${encodeURIComponent(sid)}`, {
                method: "POST",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({
                    username,
                    target_folder_id: folderId,
                }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Einfügen fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            await fetchFiles();
            showToast(`"${copiedFile.name}" eingefügt.`, "success");
        } catch {
            showToast("Netzwerkfehler beim Einfügen.");
        }
    };

    const openRenameSubfolder = (sf: SubfolderRow) => {
        setSubfolderToRename(sf);
        setRenameSubfolderValue(sf.name);
        setIsRenameSubfolderOpen(true);
    };

    const submitRenameSubfolder = async () => {
        if (!subfolderToRename || !renameSubfolderValue.trim()) return;
        const username = localStorage.getItem("username");
        const sid = localStorage.getItem("session_id") || "";
        try {
            const res = await fetch(`${API_BASE}/folders/${encodeURIComponent(subfolderToRename.id)}?session_id=${encodeURIComponent(sid)}`, {
                method: "PUT",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, name: renameSubfolderValue.trim() }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Unterordner umbenennen fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            setIsRenameSubfolderOpen(false);
            setSubfolderToRename(null);
            setRenameSubfolderValue("");
            await fetchFiles();
        } catch {
            showToast("Netzwerkfehler beim Umbenennen des Unterordners.");
        }
    };

    const openDeleteSubfolder = (sf: SubfolderRow) => {
        setSubfolderToDelete(sf);
        setIsDeleteSubfolderOpen(true);
    };

    const submitDeleteSubfolder = async () => {
        if (!subfolderToDelete) return;
        const username = localStorage.getItem("username");
        const sid = localStorage.getItem("session_id") || "";
        try {
            const res = await fetch(`${API_BASE}/folders/${encodeURIComponent(subfolderToDelete.id)}?username=${encodeURIComponent(username || "")}&session_id=${encodeURIComponent(sid)}`, {
                method: "DELETE",
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Unterordner löschen fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            setSubfolders((prev) => prev.filter((sf) => sf.id !== subfolderToDelete.id));
            setIsDeleteSubfolderOpen(false);
            setSubfolderToDelete(null);
            notifyFoldersChanged();
        } catch {
            showToast("Netzwerkfehler beim Löschen des Unterordners.");
        }
    };

    const openShareOverlay = (file: FileData) => {
        setShareFile(file);
        setGeneratedShareLink("");
        setShareTargetUsername("");
        setShareMessage("");
        setIsShareOverlayOpen(true);
    };

    const openImportByLinkOverlay = () => {
        setImportShareLinkValue("");
        setIsShareLinkImportOpen(true);
        setIsHeaderMenuOpen(false);
    };

    const loadIncomingShareRequests = async () => {
        const username = localStorage.getItem("username") || "";
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        setIsShareActionBusy(true);
        try {
            const listRes = await fetch(`${API_BASE}/shares/requests?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`);
            if (!listRes.ok) {
                const err = await listRes.json().catch(() => ({}));
                showToast(`Requests laden fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${listRes.status}`)}`);
                return;
            }
            const data = await listRes.json();
            setIncomingShareRequests(Array.isArray(data?.items) ? data.items : []);
            setIsShareRequestsOpen(true);
            setIsHeaderMenuOpen(false);
        } catch {
            showToast("Netzwerkfehler beim Laden der Requests.");
        } finally {
            setIsShareActionBusy(false);
        }
    };

    const submitShareByUsername = async () => {
        const username = localStorage.getItem("username") || "";
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        if (!shareFile) {
            showToast("Keine Datei ausgewählt.");
            return;
        }
        if (!shareTargetUsername.trim()) {
            showToast("Bitte Ziel-Username eingeben.");
            return;
        }
        setIsShareActionBusy(true);
        try {
            const res = await fetch(`${API_BASE}/shares/username?session_id=${encodeURIComponent(sid)}`, {
                method: "POST",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({
                    username,
                    file_id: shareFile.id,
                    target_username: shareTargetUsername.trim(),
                    message: shareMessage.trim(),
                }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Share fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            showToast("Share-Request wurde gesendet.", "success");
            setIsShareByUsernameOpen(false);
            setIsShareOverlayOpen(false);
        } catch {
            showToast("Netzwerkfehler beim Teilen.");
        } finally {
            setIsShareActionBusy(false);
        }
    };

    const submitCreateShareLink = async () => {
        const username = localStorage.getItem("username") || "";
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        if (!shareFile) {
            showToast("Keine Datei ausgewählt.");
            return;
        }
        const expires_in_days = Math.min(30, Math.max(1, Math.round(shareExpiresDays)));
        const max_uses = Math.min(100, Math.max(1, Math.round(shareMaxUses)));
        setIsShareActionBusy(true);
        try {
            const res = await fetch(`${API_BASE}/shares/link?session_id=${encodeURIComponent(sid)}`, {
                method: "POST",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, file_id: shareFile.id, expires_in_days, max_uses }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Link-Erstellung fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            const data = await res.json();
            const url = String(data?.url || "").trim();
            setGeneratedShareLink(url);
            if (url && navigator?.clipboard?.writeText) {
                await navigator.clipboard.writeText(url);
                showToast("Share-Link erstellt und kopiert.", "success");
            } else {
                showToast("Share-Link erstellt.", "success");
            }
        } catch {
            showToast("Netzwerkfehler beim Link-Erstellen.");
        } finally {
            setIsShareActionBusy(false);
        }
    };

    const submitImportByLink = async () => {
        const username = localStorage.getItem("username") || "";
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        if (!importShareLinkValue.trim()) {
            showToast("Bitte Link oder Token eingeben.");
            return;
        }
        let token = importShareLinkValue.trim();
        if (token.includes("/")) {
            const marker = "/share/";
            const pos = token.lastIndexOf(marker);
            token = pos >= 0 ? token.slice(pos + marker.length) : token.split("/").pop() || token;
        }
        setIsShareActionBusy(true);
        try {
            const res = await fetch(`${API_BASE}/shares/link/${encodeURIComponent(token)}/import?session_id=${encodeURIComponent(sid)}`, {
                method: "POST",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, folder_id: folderId }),
            });
            if (!res.ok) {
                const err = await res.json().catch(() => ({}));
                showToast(`Import fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${res.status}`)}`);
                return;
            }
            await fetchFiles();
            setIsShareLinkImportOpen(false);
            setImportShareLinkValue("");
            showToast("Datei wurde per Link importiert.", "success");
        } catch {
            showToast("Netzwerkfehler beim Link-Import.");
        } finally {
            setIsShareActionBusy(false);
        }
    };

    const acceptIncomingShare = async (requestId: string) => {
        const username = localStorage.getItem("username") || "";
        const sid = localStorage.getItem("session_id") || "";
        if (!username) {
            showToast("Bitte zuerst anmelden.");
            return;
        }
        setIsShareActionBusy(true);
        try {
            const acceptRes = await fetch(`${API_BASE}/shares/requests/${encodeURIComponent(requestId)}/accept?session_id=${encodeURIComponent(sid)}`, {
                method: "POST",
                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                body: JSON.stringify({ username, folder_id: folderId }),
            });
            if (!acceptRes.ok) {
                const err = await acceptRes.json().catch(() => ({}));
                showToast(`Request annehmen fehlgeschlagen: ${formatFastApiDetail(err?.detail || `HTTP ${acceptRes.status}`)}`);
                return;
            }
            setIncomingShareRequests((prev) => prev.filter((it) => it.id !== requestId));
            await fetchFiles();
            showToast("Share-Request angenommen, Datei importiert.", "success");
        } catch {
            showToast("Netzwerkfehler beim Annehmen von Requests.");
        } finally {
            setIsShareActionBusy(false);
        }
    };

    // Drag & Drop Handlers
    const handleDragStart = (event: DragStartEvent) => {
        const { active } = event;
        const file = active.data.current?.file as FileData;
        if (file) {
            setActiveDragFile(file);
        }
    };

    const handleDragEnd = async (event: DragEndEvent) => {
        setActiveDragFile(null);
        const { active, over } = event;
        if (!over) return;

        const sourceFile = active.data.current?.file as FileData | undefined;
        const targetSubfolder = over.data.current?.subfolder as { id: string } | undefined;
        const treeFolderId = over.data.current?.folderId as string | undefined;
        const targetId = targetSubfolder?.id || treeFolderId;
        if (!sourceFile || !targetId) return;

        const ok = await moveFileToFolder(sourceFile.id, targetId);
        if (ok) {
            notifyFoldersChanged();
            void fetchFiles();
        }
    };

    const normalizeFlashcards = (cards: unknown): FlashcardRow[] => {
        if (!Array.isArray(cards)) return [];
        return cards.map((card) => {
            const row = (card || {}) as Partial<FlashcardRow>;
            return {
                front: String(row.front ?? '').trim(),
                back: String(row.back ?? '').trim(),
            };
        });
    };

    const shuffleIndices = (size: number): number[] => {
        const arr = Array.from({ length: size }, (_, idx) => idx);
        for (let i = arr.length - 1; i > 0; i -= 1) {
            const j = Math.floor(Math.random() * (i + 1));
            [arr[i], arr[j]] = [arr[j], arr[i]];
        }
        return arr;
    };

    const persistFileContent = async (fileId: string, newContent: unknown) => {
        const username = localStorage.getItem("username");
        const sid = localStorage.getItem("session_id") || "";
        const res = await fetch(`${API_BASE}/files/update?session_id=${encodeURIComponent(sid)}`, {
            method: 'PUT',
            headers: { 'Content-Type': 'application/json', 'X-Session-Id': sid },
            body: JSON.stringify({
                username,
                folder_id: folderId,
                file_id: fileId,
                content: newContent
            })
        });
        if (!res.ok) {
            let detail = 'Unbekannt';
            try {
                const err = await res.json();
                detail = err.detail || detail;
            } catch {
                // ignored
            }
            throw new Error(`Fehler beim Speichern: ${detail}`);
        }
    };

    const saveFlashcardsForFile = async (file: FileData, nextCards: FlashcardRow[]) => {
        const normalized = normalizeFlashcards(nextCards);
        await persistFileContent(file.id, normalized);
        const updatedFiles = files.map((entry) => entry.id === file.id ? { ...entry, content: normalized } : entry);
        setFiles(updatedFiles);
        setSelectedFile({ ...file, content: normalized });
    };

    const startLearnMode = (cards: FlashcardRow[]) => {
        const queue = shuffleIndices(cards.length);
        setIsLearnModeActive(true);
        setLearnQueue(queue);
        setLearnProgress(0);
        setLearnMastery({});
    };

    const applyLearnRating = (cardIndex: number, rating: FlashcardRating) => {
        const currentScore = learnMastery[cardIndex] ?? 0;
        const nextScore = rating === 'leicht'
            ? Math.min(3, currentScore + 2)
            : rating === 'mittel'
                ? Math.min(3, currentScore + 1)
                : 0;
        const nextMastery = { ...learnMastery, [cardIndex]: nextScore };

        const rest = learnQueue.slice(1);
        if (nextScore < 3) {
            if (rating === 'schwer') {
                const insertAt = Math.min(1, rest.length);
                rest.splice(insertAt, 0, cardIndex);
                rest.push(cardIndex);
            } else if (rating === 'mittel') {
                rest.push(cardIndex);
            }
        }

        setLearnMastery(nextMastery);
        setLearnQueue(rest);
        setLearnProgress((prev) => prev + 1);
    };

    const exportFlashcardsToCsv = (filename: string, cards: FlashcardRow[]) => {
        const esc = (value: string) => `"${String(value ?? '').replace(/"/g, '""')}"`;
        const rows = cards.map((card) => `${esc(card.front)},${esc(card.back)}`);
        const csvText = `\uFEFF${rows.join('\r\n')}`;
        const blob = new Blob([csvText], { type: 'text/csv;charset=utf-8;' });
        const url = URL.createObjectURL(blob);
        const link = document.createElement("a");
        link.setAttribute("href", url);
        link.setAttribute("download", `${filename || 'Flashcards'}.csv`);
        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);
        URL.revokeObjectURL(url);
    };

    const applyPatchToContent = (baseContent: string, patch: DocumentPatch): string => {
        const isBaseHtml = /<p>|<h[1-6]>|<ul>|<ol>|<blockquote>/i.test(baseContent);
        const newText = patch.new_text.trim();

        // --- Markdown path (current elaborations / summaries) ---
        if (!isBaseHtml) {
            if (patch.apply_mode === 'append') {
                return `${baseContent.trimEnd()}\n\n${newText}\n`;
            }
            const hint = (patch.section_hint || '').trim();
            const plainHint = hint.replace(/^#+\s*/, '').trim().toLowerCase();
            if (!plainHint) {
                // Full rewrite when the model sends a substantial body, else append
                if (newText.length >= Math.max(80, Math.floor(baseContent.length * 0.35))) {
                    return newText.endsWith('\n') ? newText : `${newText}\n`;
                }
                return `${baseContent.trimEnd()}\n\n${newText}\n`;
            }
            const lines = baseContent.split(/\r?\n/);
            let start = -1;
            let startLevel = 0;
            for (let i = 0; i < lines.length; i++) {
                const m = /^(#{1,6})\s+(.+?)\s*$/.exec(lines[i]);
                if (!m) continue;
                const title = m[2].replace(/[*_`~]/g, '').trim().toLowerCase();
                if (title.includes(plainHint) || plainHint.includes(title)) {
                    start = i;
                    startLevel = m[1].length;
                    break;
                }
            }
            if (start < 0) {
                return `${baseContent.trimEnd()}\n\n${newText}\n`;
            }
            let end = lines.length;
            for (let i = start + 1; i < lines.length; i++) {
                const m = /^(#{1,6})\s+/.exec(lines[i]);
                if (m && m[1].length <= startLevel) {
                    end = i;
                    break;
                }
            }
            const replacement = newText.split(/\r?\n/);
            // Keep original heading line if new_text doesn't start with a heading
            const keepHeading = !/^#{1,6}\s/.test(newText);
            const before = lines.slice(0, keepHeading ? start + 1 : start);
            const after = lines.slice(end);
            return [...before, ...replacement, ...after].join('\n').replace(/\n{3,}/g, '\n\n');
        }

        // --- Legacy HTML (TipTap) path ---
        const newHtml = (marked.parse(newText, { async: false }) as string).trim();

        if (patch.apply_mode === 'append') {
            return `${baseContent.trimEnd()}\n${newHtml}\n`;
        }

        const hint = (patch.section_hint || '').trim();
        if (!hint) {
            return `${baseContent.trimEnd()}\n${newHtml}\n`;
        }

        const plainHint = hint.replace(/^#+\s*/, '').trim();
        const escapedHint = plainHint.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
        const headingRegex = new RegExp(`<h([1-6])[^>]*>[^<]*${escapedHint}[^<]*</h\\1>`, 'i');
        const headingMatch = baseContent.match(headingRegex);

        if (!headingMatch || headingMatch.index === undefined) {
            return `${baseContent.trimEnd()}\n${newHtml}\n`;
        }

        const headingEnd = headingMatch.index + headingMatch[0].length;
        const afterHeading = baseContent.slice(headingEnd);
        const nextHeadingMatch = afterHeading.match(/<h[1-6][^>]*>/i);
        if (!nextHeadingMatch || nextHeadingMatch.index === undefined) {
            return `${baseContent.slice(0, headingEnd)}\n${newHtml}\n`;
        }

        const before = baseContent.slice(0, headingEnd);
        const after = afterHeading.slice(nextHeadingMatch.index);
        return `${before}\n${newHtml}\n${after}`;
    };

    const handleApplyChatPatch = async (patch: DocumentPatch) => {
        if (!selectedFile || typeof selectedFile.content !== 'string') {
            throw new Error("Kein bearbeitbares Textdokument geöffnet.");
        }
        const currentContent = selectedFile.content;
        const nextContent = applyPatchToContent(currentContent, patch);
        setDocumentUndoStack((prev) => {
            const stack = prev[selectedFile.id] || [];
            return {
                ...prev,
                [selectedFile.id]: [...stack, currentContent].slice(-20),
            };
        });
        await persistFileContent(selectedFile.id, nextContent);
        const updatedFiles = files.map(f => f.id === selectedFile.id ? { ...f, content: nextContent } : f);
        setFiles(updatedFiles);
        setSelectedFile({ ...selectedFile, content: nextContent });
        const jumpHint = (patch.section_hint || '').trim();
        const jumpText = jumpHint || patch.new_text.trim().slice(0, 140);
        setChatPatchJumpText(jumpText);
        setChatPatchJumpToken((v) => v + 1);
        showToast("Änderung angewendet.", "success");
    };

    const handleApplyReadSelectionAiEdit = async () => {
        if (!selectedFile || typeof selectedFile.content !== 'string') return;
        if (!readSelectionText.trim() || !readSelectionInstruction.trim() || readSelectionBusy) return;
        try {
            setReadSelectionBusy(true);
            setReadSelectionError('');
            const username = localStorage.getItem("username") || "";
            if (!username) {
                setReadSelectionError("Nicht angemeldet.");
                return;
            }
            const range = readSelectionRangeRef.current;
            const surrounding = range?.commonAncestorContainer?.textContent || "";
            const res = await fetch(aiUrl(`${API_BASE}/ai/edit-selection`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({
                    username,
                    selected_text: readSelectionText,
                    instruction: readSelectionInstruction.trim(),
                    surrounding_context: surrounding.slice(0, 2000),
                    model_preference: effectiveModelPreference,
                }),
            });
            const data = await res.json();
            if (!res.ok) {
                throw new Error(formatFastApiDetail(data?.detail) || `HTTP ${res.status}`);
            }
            const replacement = String(data?.replacement_text || "").trim();
            if (!replacement) {
                throw new Error("Leere KI-Antwort.");
            }
            const currentContent = selectedFile.content;
            const pos = currentContent.indexOf(readSelectionText);
            if (pos < 0) {
                throw new Error("Markierte Stelle wurde im Text nicht gefunden. Bitte erneut markieren.");
            }
            const nextContent = currentContent.slice(0, pos) + replacement + currentContent.slice(pos + readSelectionText.length);
            await persistFileContent(selectedFile.id, nextContent);
            const updatedFiles = files.map((f) => (f.id === selectedFile.id ? { ...f, content: nextContent } : f));
            setFiles(updatedFiles);
            setSelectedFile({ ...selectedFile, content: nextContent });
            closeReadSelectionPanel();
            showToast("Markierte Stelle mit KI bearbeitet.", "success");
        } catch (e) {
            const msg = e instanceof Error ? e.message : String(e);
            setReadSelectionError(msg || "KI-Bearbeitung fehlgeschlagen.");
        } finally {
            setReadSelectionBusy(false);
        }
    };

    const playTtsVoicePreview = async (voice: string) => {
        if (ttsPreviewLoadingVoice) return;
        try {
            setTtsPreviewLoadingVoice(voice);
            const username = localStorage.getItem("username") || "";
            if (!username) {
                showToast("Nicht angemeldet.");
                return;
            }
            const res = await fetch(aiUrl(`${API_BASE}/ai/tts-preview`), {
                method: "POST",
                headers: sessionHeaders({ "Content-Type": "application/json" }),
                body: JSON.stringify({ username, voice }),
            });
            if (!res.ok) {
                let msg = `HTTP ${res.status}`;
                try {
                    const err = await res.json();
                    msg = formatFastApiDetail(err.detail) || msg;
                } catch {
                    /* ignore */
                }
                throw new Error(msg);
            }
            const blob = await res.blob();
            if (ttsPreviewAudioRef.current) {
                ttsPreviewAudioRef.current.pause();
                ttsPreviewAudioRef.current = null;
            }
            if (ttsPreviewUrlRef.current) {
                URL.revokeObjectURL(ttsPreviewUrlRef.current);
                ttsPreviewUrlRef.current = null;
            }
            const url = URL.createObjectURL(blob);
            ttsPreviewUrlRef.current = url;
            const audio = new Audio(url);
            ttsPreviewAudioRef.current = audio;
            audio.onended = () => setTtsPreviewLoadingVoice(null);
            audio.onerror = () => setTtsPreviewLoadingVoice(null);
            await audio.play();
        } catch (e) {
            const msg = e instanceof Error ? e.message : String(e);
            showToast(`Stimmen-Test fehlgeschlagen: ${msg}`);
        } finally {
            setTtsPreviewLoadingVoice(null);
        }
    };

    const handleUndoLastPatch = async () => {
        if (!selectedFile || typeof selectedFile.content !== 'string') {
            throw new Error("Kein bearbeitbares Textdokument geöffnet.");
        }
        const stack = documentUndoStack[selectedFile.id] || [];
        if (stack.length === 0) {
            throw new Error("Keine Änderung zum Rückgängig machen vorhanden.");
        }
        const previousContent = stack[stack.length - 1];
        await persistFileContent(selectedFile.id, previousContent);
        setDocumentUndoStack((prev) => ({
            ...prev,
            [selectedFile.id]: (prev[selectedFile.id] || []).slice(0, -1),
        }));
        const updatedFiles = files.map(f => f.id === selectedFile.id ? { ...f, content: previousContent } : f);
        setFiles(updatedFiles);
        setSelectedFile({ ...selectedFile, content: previousContent });
        showToast("Letzte Änderung rückgängig gemacht.", "info");
    };

    const handleRefineFile = (file: FileData) => {
        setFileToRefine(file);
        setRefinePrompt('');
        setRefineSaveMode('new_file');
        setIsRefineModalOpen(true);
    };

    const submitRefineFile = async () => {
        if (!fileToRefine || !refinePrompt.trim()) return;
        setIsRefining(true);
        try {
            const username = localStorage.getItem('username') || '';
            const res = await fetch(aiUrl(`${API_BASE}/ai/elaboration/refine`), {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    username,
                    folder_id: folderId,
                    file_id: fileToRefine.id,
                    prompt: refinePrompt.trim(),
                    save_mode: refineSaveMode,
                    detail_level: "Sehr detailliert",
                }),
            });
            const data = await res.json();
            if (!res.ok) {
                throw new Error(data.detail || 'Anpassung fehlgeschlagen');
            }
            setIsRefineModalOpen(false);
            setFileToRefine(null);
            setRefinePrompt('');
            await fetchFiles();
            showToast(refineSaveMode === 'replace' ? 'Datei wurde angepasst.' : 'Neue überarbeitete Datei wurde erstellt.', 'success');
        } catch (e: any) {
            showToast(e?.message || 'Fehler bei der Anpassung.');
        } finally {
            setIsRefining(false);
        }
    };


    // --- VIEWER COMPONENTS ---
    const renderViewer = () => {
        if (!selectedFile) return null;

        if (selectedFile.type === 'audio') {
            const canPlay = signedMediaStatus === 'ready' && !!signedMediaUrl;
            return (
                <div className="print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300">
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full">
                        <div className="flex items-center gap-3">
                            <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                                <X size={20} />
                            </button>
                            <div className="p-2 rounded-lg bg-blue-500/10 text-blue-300">
                                <Mic size={20} />
                            </div>
                            <h3 className="text-lg font-semibold text-white truncate max-w-[min(80vw,28rem)]">{selectedFile.name}</h3>
                        </div>
                        <a
                            href={canPlay ? signedMediaUrl! : undefined}
                            download={selectedFile.name}
                            className={`flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold ${!canPlay ? 'pointer-events-none opacity-50' : ''}`}
                        >
                            <Download size={14} />
                            Download
                        </a>
                    </div>
                    <div className="flex-1 flex items-center justify-center p-8 w-full">
                        {signedMediaStatus === 'loading' && (
                            <Loader2 className="h-12 w-12 animate-spin text-blue-300" aria-label="Lädt" />
                        )}
                        {signedMediaStatus === 'error' && (
                            <p className="text-gray-400 text-sm text-center px-4">Wiedergabe nicht möglich. Bitte erneut öffnen oder Seite aktualisieren.</p>
                        )}
                        {canPlay && (
                            <audio
                                controls
                                className="w-full max-w-xl min-h-[54px]"
                                src={signedMediaUrl!}
                                onError={() => showToast("Audio konnte nicht geladen werden.", "error")}
                            >
                                <track kind="captions" />
                            </audio>
                        )}
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'video') {
            const canPlay = signedMediaStatus === 'ready' && !!signedMediaUrl;
            const dlName = selectedFile.name.endsWith('.mp4') ? selectedFile.name : `${selectedFile.name}.mp4`;
            return (
                <div className="print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300">
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full">
                        <div className="flex items-center gap-3">
                            <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                                <X size={20} />
                            </button>
                            <div className="p-2 rounded-lg bg-cyan-500/10 text-cyan-300">
                                <Video size={20} />
                            </div>
                            <h3 className="text-lg font-semibold text-white truncate max-w-[min(80vw,28rem)]">{selectedFile.name}</h3>
                        </div>
                        <a
                            href={canPlay ? signedMediaUrl! : undefined}
                            download={dlName}
                            className={`flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold ${!canPlay ? 'pointer-events-none opacity-50' : ''}`}
                        >
                            <Download size={14} />
                            Download
                        </a>
                    </div>
                    <div className="flex-1 flex items-center justify-center p-3 sm:p-4 bg-black w-full min-h-0 min-w-0 overflow-hidden">
                        <div className="w-full max-w-4xl min-h-0 min-w-0 max-h-[min(80vh,720px)] aspect-video rounded-xl border border-[#3E3E3E] bg-black overflow-hidden flex items-center justify-center">
                            {signedMediaStatus === 'loading' && (
                                <Loader2 className="h-14 w-14 animate-spin text-cyan-300" aria-label="Lädt" />
                            )}
                            {signedMediaStatus === 'error' && (
                                <p className="text-gray-400 text-sm text-center px-4">Wiedergabe nicht möglich. Bitte erneut öffnen oder Seite aktualisieren.</p>
                            )}
                            {canPlay && (
                                <video
                                    controls
                                    playsInline
                                    className="block max-w-full max-h-full w-full h-full object-contain object-center"
                                    onError={() => showToast("Video konnte nicht geladen werden.", "error")}
                                >
                                    <source src={signedMediaUrl!} type="video/mp4" />
                                    <track kind="captions" />
                                </video>
                            )}
                        </div>
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'summary' || selectedFile.type === 'repetition' || selectedFile.type === 'elaboration' || selectedFile.type === 'transcript') {
            const contentStr = typeof selectedFile.content === 'string' ? selectedFile.content : JSON.stringify(selectedFile.content || '');
            const isHtml = /<p>|<h[1-6]>|<ul>|<ol>|<blockquote|<img/i.test(contentStr);
            const ytId = youtubeVideoIdFromTranscriptFile(selectedFile);

            const saveDocContent = async (newContent: string, opts?: { close?: boolean }) => {
                try {
                    const username = localStorage.getItem("username");
                    const sid = localStorage.getItem("session_id") || "";

                    if (String(selectedFile.id).startsWith("draft_")) {
                        const createdRes = await fetch(
                            `${API_BASE}/files/document?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                            {
                                method: "POST",
                                headers: { "Content-Type": "application/json", "X-Session-Id": sid },
                                body: JSON.stringify({
                                    title: selectedFile.name || "Neues Dokument",
                                    content: newContent,
                                }),
                            }
                        );
                        if (!createdRes.ok) {
                            const err = await createdRes.json().catch(() => ({}));
                            showToast(`Fehler beim Speichern: ${err.detail || "Unbekannt"}`);
                            throw new Error("save failed");
                        }
                        const created = await createdRes.json().catch(() => ({}));
                        const saved = created?.file;
                        if (!saved?.id) {
                            showToast("Dokument wurde gespeichert, konnte aber nicht geladen werden.");
                            throw new Error("save failed");
                        }
                        const nextFile = { ...saved, content: newContent };
                        setFiles((prev) => [nextFile, ...prev.filter((f) => f.id !== saved.id && f.id !== selectedFile.id)]);
                        setSelectedFile(nextFile);
                        if (opts?.close) setIsEditingFile(false);
                        return;
                    }

                    const res = await fetch(`${API_BASE}/files/update?session_id=${encodeURIComponent(sid)}`, {
                        method: 'PUT',
                        headers: { 'Content-Type': 'application/json', 'X-Session-Id': sid },
                        body: JSON.stringify({
                            username,
                            folder_id: folderId,
                            file_id: selectedFile.id,
                            content: newContent
                        })
                    });

                    if (res.ok) {
                        const updatedFiles = files.map(f => f.id === selectedFile.id ? { ...f, content: newContent } : f);
                        setFiles(updatedFiles);
                        setSelectedFile({ ...selectedFile, content: newContent });
                        if (opts?.close) setIsEditingFile(false);
                    } else {
                        const err = await res.json();
                        showToast(`Fehler beim Speichern: ${err.detail || 'Unbekannt'}`);
                        throw new Error("save failed");
                    }
                } catch (e) {
                    if (!(e instanceof Error && e.message === "save failed")) {
                        showToast("Netzwerkfehler beim Speichern.");
                    }
                    throw e;
                }
            };

            // Markdown docs: raw-source split editor (never TipTap HTML→MD roundtrip).
            if (isEditingFile && !isHtml) {
                return (
                    <MarkdownSplitEditor
                        initialContent={contentStr}
                        title={selectedFile.name}
                        youtubeVideoId={selectedFile.type === 'transcript' ? ytId : null}
                        onClose={() => { setSelectedFile(null); setIsEditingFile(false); }}
                        onSave={saveDocContent}
                    />
                );
            }

            // Legacy HTML-only content still uses TipTap.
            if (isHtml) {
                return (
                    <RichTextEditor
                        initialContent={contentStr}
                        title={selectedFile.name}
                        youtubeVideoId={selectedFile.type === 'transcript' ? ytId : null}
                        externalUpdateToken={chatPatchJumpToken}
                        jumpToText={chatPatchJumpText}
                        username={typeof window !== 'undefined' ? localStorage.getItem("username") || "" : ""}
                        modelPreference={effectiveModelPreference}
                        onClose={() => { setSelectedFile(null); setIsEditingFile(false); }}
                        onSave={saveDocContent}
                    />
                );
            }

            const typeLabel = AI_JOB_LABELS[selectedFile.type] || selectedFile.type;
            const crumbLabel = (selectedFile.name && selectedFile.name.trim()) || typeLabel;
            return (
                <div className="study-document-view print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden min-h-0 animate-in fade-in slide-in-from-bottom-4 duration-300">
                    <div className="study-top-toolbar relative z-20 flex items-center justify-between h-14 px-4 border-b border-white/[0.08] bg-[#202020] shrink-0 w-full gap-3 no-print">
                        <div className="flex items-center gap-2 min-w-0">
                            <button onClick={() => { setSelectedFile(null); setIsEditingFile(false); }} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors shrink-0" aria-label="Schließen">
                                <X size={18} />
                            </button>
                            <p className="min-w-0 truncate text-[13px] text-gray-400">
                                <span className="text-gray-300">{folderName || "Ordner"}</span>
                                <span className="mx-1.5 text-gray-600">/</span>
                                <span className="text-white">{crumbLabel}</span>
                            </p>
                        </div>
                        <div className="flex items-center gap-2 no-print shrink-0">
                            {selectedFile.type === 'elaboration' ? (
                                <button
                                    type="button"
                                    onClick={() => handleGenerate('elaboration')}
                                    disabled={isGenerating.includes('elaboration')}
                                    className="inline-flex items-center gap-1.5 h-[34px] px-3 rounded-lg text-[13px] text-gray-300 hover:text-white hover:bg-white/5 disabled:opacity-50"
                                >
                                    <RefreshCw size={14} className={isGenerating.includes('elaboration') ? 'animate-spin' : ''} />
                                    <span className="hidden sm:inline">Neu generieren</span>
                                </button>
                            ) : null}
                            <button onClick={() => setIsEditingFile(true)} className="inline-flex items-center gap-1.5 h-[34px] px-3 rounded-lg text-[13px] text-white bg-[#27272A] border border-white/10 hover:bg-[#323232]">
                                <Edit size={14} />
                                <span className="hidden sm:inline">Bearbeiten</span>
                            </button>
                            {selectedFile.type === 'transcript' && ytId && (
                                <button
                                    type="button"
                                    onClick={() => openYoutubeVideoInNewTab(ytId)}
                                    className="inline-flex items-center gap-1.5 h-[34px] px-3 rounded-lg text-[13px] text-white bg-[#27272A] border border-white/10"
                                    title="Video auf YouTube im Browser öffnen"
                                >
                                    <ExternalLink size={14} />
                                    <span className="hidden sm:inline">YouTube</span>
                                </button>
                            )}
                            {selectedFile.type === 'transcript' && /<!--\s*AUDIO_FILE:/.test(contentStr) && (
                                <button
                                    onClick={async () => {
                                        const username = localStorage.getItem("username") || "";
                                        const match = contentStr.match(/<!-- AUDIO_FILE:(.*?) -->/);
                                        if (match && match[1]) {
                                            const filename = match[1];
                                            const url = `${API_BASE}/files/download_audio?username=${username}&folder_id=${folderId}&filename=${filename}`;
                                            const a = document.createElement('a');
                                            a.href = url;
                                            a.download = filename;
                                            document.body.appendChild(a);
                                            a.click();
                                            a.remove();
                                        } else {
                                            alert("Keine Audio-Datei für diesen Eintrag gefunden.");
                                        }
                                    }}
                                    className="inline-flex items-center gap-1.5 h-[34px] px-3 rounded-lg text-[13px] text-white bg-[#27272A] border border-white/10"
                                    title="Original-Audio (MP3) herunterladen"
                                >
                                    <Download size={14} />
                                    <span className="hidden sm:inline">MP3 Download</span>
                                </button>
                            )}
                            <button
                                onClick={() => setPrintMarkdownJob({ md: contentStr, title: selectedFile.name || typeLabel })}
                                className="inline-flex items-center gap-1.5 h-[34px] px-3 rounded-lg text-[13px] font-medium text-white bg-[#5B9DFF] hover:bg-[#4C8FEF]"
                                title="Als PDF exportieren"
                            >
                                <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><polyline points="6 9 6 2 18 2 18 9"></polyline><path d="M6 18H4a2 2 0 0 1-2-2v-5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2"></path><rect x="6" y="14" width="12" height="8"></rect></svg>
                                <span className="hidden sm:inline">PDF Export</span>
                            </button>
                        </div>
                    </div>
                    <div
                        ref={docScrollRef}
                        className={`study-scroll-content flex-1 min-h-0 overflow-y-auto bg-[#1a1a1a] p-6 sm:p-8 transition-[padding] duration-200 ${
                            readSelectionOpen ? 'pr-[min(100vw-1.5rem,22rem)] sm:pr-[calc(min(100vw-1.5rem,22rem)+1rem)]' : ''
                        }`}
                    >
                        {(() => {
                            const sanitized = sanitizeDocumentMarkdown(contentStr);
                            const tocHeadings = extractMarkdownHeadings(sanitized);
                            const incomplete = selectedFile.type === 'elaboration' && isThinDocument(contentStr);
                            return (
                                <div className="max-w-6xl mx-auto flex flex-col lg:flex-row gap-12 items-start">
                                    <DocumentToc headings={tocHeadings} scrollRootRef={docScrollRef} />
                                    <div ref={readModeContentRef} className="flex-1 min-w-0 max-w-[760px] prose prose-invert prose-blop prose-pre:bg-[#2E2E2E] prose-pre:border prose-pre:border-[#3E3E3E] [&_.katex-display]:max-w-full">
                                        {ytId ? (
                                            <div className="not-prose mb-8 aspect-video w-full max-h-[min(50vh,420px)] rounded-xl overflow-hidden border border-[#3E3E3E] bg-black shadow-lg">
                                                <iframe
                                                    title="YouTube"
                                                    className="h-full w-full"
                                                    src={`https://www.youtube-nocookie.com/embed/${ytId}`}
                                                    allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture; web-share"
                                                    allowFullScreen
                                                />
                                            </div>
                                        ) : null}
                                        <DocumentMarkdown>{sanitized}</DocumentMarkdown>
                                        {incomplete ? (
                                            <div className="not-prose mt-10 rounded-xl border border-amber-500/25 bg-amber-500/[0.08] p-4 space-y-3">
                                                <p className="text-sm text-amber-100">Diese Ausarbeitung scheint unvollständig zu sein.</p>
                                                <button
                                                    type="button"
                                                    onClick={() => void handleElaborationContinue()}
                                                    disabled={isGenerating.includes('elaboration')}
                                                    className="inline-flex items-center gap-2 h-[34px] px-3 rounded-lg text-[13px] font-medium text-white bg-[#5B9DFF] hover:bg-[#4C8FEF] disabled:opacity-50"
                                                >
                                                    <RefreshCw size={14} className={isGenerating.includes('elaboration') ? 'animate-spin' : ''} />
                                                    Ausarbeitung vollständig generieren
                                                </button>
                                            </div>
                                        ) : null}
                                    </div>
                                </div>
                            );
                        })()}
                        <SelectionAiPanel
                            open={readSelectionOpen}
                            selectedText={readSelectionText}
                            instruction={readSelectionInstruction}
                            busy={readSelectionBusy}
                            error={readSelectionError}
                            onInstructionChange={setReadSelectionInstruction}
                            onClose={closeReadSelectionPanel}
                            onApply={() => void handleApplyReadSelectionAiEdit()}
                            panelRef={readSelectionPanelRef}
                        />
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'smart_learning') {
            const journey = normalizeSmartLearningContent(
                selectedFile.content,
                selectedFile.name || 'Smart Learning'
            );
            const username = typeof window !== 'undefined' ? localStorage.getItem("username") || "" : "";
            const sessionId = typeof window !== 'undefined' ? localStorage.getItem("session_id") || "" : "";
            const busyPractice = isGenerating.includes('quiz') || isGenerating.includes('flashcards');
            return (
                <div className={`print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300`}>
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full no-print">
                        <div className="flex items-center gap-3">
                            <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                                <X size={20} />
                            </button>
                            <div className="h-6 w-px bg-[#363636] mx-2"></div>
                            <div className="p-2 rounded-lg bg-indigo-500/10 text-indigo-300">
                                <Sparkles size={20} />
                            </div>
                            <h3 className="text-lg font-semibold text-white">{selectedFile.name || 'Smart Learning'}</h3>
                        </div>
                        <div className="flex items-center gap-2">
                            <button
                                type="button"
                                onClick={() => router.push(`/folder/${folderId}/smart-learning`)}
                                className="text-xs text-gray-300 hover:text-white px-3 py-1.5 rounded-lg border border-[#3E3E3E]"
                            >
                                Vollbild
                            </button>
                            <button
                                type="button"
                                onClick={() => setIsSmartLearningConfigOpen(true)}
                                disabled={isGenerating.includes('smart-learning')}
                                className="text-xs text-gray-300 hover:text-white px-3 py-1.5 rounded-lg border border-[#3E3E3E] disabled:opacity-50"
                            >
                                Neu generieren
                            </button>
                        </div>
                    </div>
                    <div className="flex-1 overflow-y-auto p-6">
                        <SmartLearningView
                            content={journey}
                            folderId={folderId}
                            username={username}
                            sessionId={sessionId}
                            busyPractice={busyPractice}
                            onClose={() => setSelectedFile(null)}
                            onContentUpdated={(next) => {
                                const updated: FileData = { ...selectedFile, content: next, name: next.title || selectedFile.name };
                                setSelectedFile(updated);
                                setFiles((prev) => prev.map((f) => (f.id === selectedFile.id ? updated : f)));
                            }}
                            onStartPractice={(mode) => {
                                smartLearningPracticeBumpRef.current = true;
                                setSelectedFile(null);
                                if (mode === "quiz") setIsQuizConfigOpen(true);
                                else setIsFlashcardsConfigOpen(true);
                            }}
                        />
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'plan') {
            const plan = (Array.isArray(selectedFile.content) ? selectedFile.content : []) as PlanDayRow[];
            if (!Array.isArray(plan) || plan.length === 0) {
                return (
                    <div className="fixed inset-0 z-[100] bg-[#202020] flex flex-col items-center justify-center p-4">
                        <div className="text-center">
                            <p className="text-gray-400 text-lg mb-2">⚠️ Lernplan ist leer</p>
                            <button onClick={() => setSelectedFile(null)} className="mt-4 px-4 py-2 bg-[#363636] hover:bg-[#4A4A4A] rounded-lg text-white">Zurück</button>
                        </div>
                    </div>
                );
            }

            const allTasks = plan.flatMap((d) => d.tasks || []);
            const doneCount = allTasks.filter((t) => typeof t === "object" && t !== null && Boolean((t as { completed?: boolean }).completed)).length;
            const totalCount = allTasks.length;
            const pct = totalCount ? Math.round((doneCount / totalCount) * 100) : 0;
            const studyTarget = files.find((f) => f.type === "elaboration") || files.find((f) => f.type === "flashcards");
            const openStudyTarget = () => {
                if (studyTarget) setSelectedFile(studyTarget);
                else handleGenerate("elaboration");
            };

            return (
                <div className={`print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300`}>
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full no-print">
                        <div className="flex items-center gap-3">
                            <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                                <X size={20} />
                            </button>
                            <div className="h-6 w-px bg-[#363636] mx-2"></div>
                            <div className="p-2 rounded-lg bg-blue-500/10 text-blue-400">
                                <Calendar size={20} />
                            </div>
                            <h3 className="text-lg font-semibold text-white">{selectedFile.name || 'Persönlicher Lernplan'}</h3>
                        </div>
                        <div className="flex items-center gap-2 no-print">
                            <button
                                onClick={() => setPrintMarkdownJob({
                                    md: plan.map((d) => `## Tag ${d.day}: ${d.topic}\n\n${d.goal || ""}\n\n${d.summary || ""}\n\n${(d.tasks || []).map((t) => `- ${typeof t === "object" ? t.description : t}`).join("\n")}`).join("\n\n"),
                                    title: selectedFile.name || "Lernplan",
                                })}
                                className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors"
                                title="Lernplan als PDF drucken"
                            >
                                <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><polyline points="6 9 6 2 18 2 18 9"></polyline><path d="M6 18H4a2 2 0 0 1-2-2v-5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2"></path><rect x="6" y="14" width="12" height="8"></rect></svg>
                                <span className="hidden sm:inline">PDF Export</span>
                            </button>
                        </div>
                    </div>

                    <div className="flex-1 overflow-y-auto bg-[#1a1a1a] p-6">
                        <div className="max-w-4xl mx-auto space-y-4">
                            <div className="bg-[#2E2E2E] rounded-2xl border border-[#3E3E3E] p-5">
                                <div className="flex flex-wrap items-center justify-between gap-3 mb-3">
                                    <p className="text-sm text-gray-200">
                                        {doneCount} von {totalCount} Aufgaben ({pct}%)
                                    </p>
                                    <button
                                        type="button"
                                        onClick={() => handleGenerate("plan")}
                                        className="text-xs font-medium text-[#93C5FD] hover:text-white px-3 py-1.5 rounded-lg border border-[#3E3E3E] hover:bg-[#363636]"
                                    >
                                        Lernplan anpassen / Neu generieren
                                    </button>
                                </div>
                                <div className="h-2 rounded-full bg-[#202020] overflow-hidden">
                                    <div className="h-full rounded-full bg-[#5B9DFF] transition-all" style={{ width: `${pct}%` }} />
                                </div>
                            </div>
                            {plan.map((day: PlanDayRow, i: number) => {
                                const isExpanded = expandedDay === i;

                                return (
                                    <div key={i} className={`bg-[#2E2E2E] rounded-2xl border transition-all duration-200 overflow-hidden ${isExpanded ? 'border-blue-500/50 shadow-lg shadow-[#5B9DFF]/5' : 'border-[#3E3E3E] hover:border-[#4A4A4A]'}`}>
                                        <button
                                            onClick={() => setExpandedDay(isExpanded ? null : i)}
                                            className="w-full text-left p-5 flex items-center justify-between focus:outline-none group"
                                        >
                                            <div className="flex items-center gap-4 min-w-0">
                                                <div className={`w-10 h-10 rounded-xl flex items-center justify-center font-bold text-sm transition-colors shrink-0 ${isExpanded ? 'bg-blue-500 text-white' : 'bg-[#363636] text-gray-400 group-hover:bg-[#4A4A4A]'}`}>
                                                    {day.day}
                                                </div>
                                                <div className="min-w-0">
                                                    <h3 className={`text-lg transition-colors font-semibold ${isExpanded ? 'text-white' : 'text-gray-300 group-hover:text-white'}`}>{day.topic}</h3>
                                                    {!isExpanded && <p className="text-sm text-gray-500 truncate max-w-md">{stripLeadingTaskEmoji(day.goal || "")}</p>}
                                                </div>
                                            </div>
                                            <div className={`p-2 rounded-full transition-transform duration-200 shrink-0 ${isExpanded ? 'rotate-180 bg-blue-500/10 text-blue-400' : 'bg-[#202020] text-gray-500 group-hover:text-white'}`}>
                                                <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><polyline points="6 9 12 15 18 9"></polyline></svg>
                                            </div>
                                        </button>

                                        <div className={`transition-all duration-300 ease-in-out ${isExpanded ? 'max-h-[2000px] opacity-100' : 'max-h-0 opacity-0'}`}>
                                            <div className="p-5 pt-0 ml-14 space-y-4">
                                                <div className="text-sm text-gray-300 bg-[#202020] p-4 rounded-xl border border-[#3E3E3E] shadow-inner">
                                                    <div className="flex items-center gap-2 mb-2">
                                                        <span className="text-blue-400 font-semibold text-xs uppercase tracking-wider">Tagesziel</span>
                                                    </div>
                                                    <MathMarkdown>{stripLeadingTaskEmoji(day.goal || "")}</MathMarkdown>
                                                    {day.summary && (
                                                        <div className="mt-3 pt-3 border-t border-[#3E3E3E]">
                                                            <span className="text-blue-400 font-semibold text-xs uppercase tracking-wider mb-2 block">Zusammenfassung (Lernstoff)</span>
                                                            <MathMarkdown>{day.summary}</MathMarkdown>
                                                        </div>
                                                    )}
                                                </div>

                                                <div className="bg-[#202020] p-4 rounded-xl border border-[#3E3E3E]">
                                                    <div className="flex items-center justify-between gap-2 mb-3">
                                                        <span className="text-gray-400 font-semibold text-xs uppercase tracking-wider">Aufgaben</span>
                                                        <button
                                                            type="button"
                                                            onClick={openStudyTarget}
                                                            className="text-[11px] text-[#93C5FD] hover:text-white"
                                                        >
                                                            {studyTarget ? "Zur Ausarbeitung / Karten" : "Material generieren"}
                                                        </button>
                                                    </div>
                                                    <ul className="space-y-3">
                                                        {day.tasks?.map((task: PlanTask, idx: number) => {
                                                            const isCompleted = typeof task === 'object' && task !== null ? Boolean((task as { completed?: boolean }).completed) : false;
                                                            const description = typeof task === 'object' && task !== null ? String((task as { description?: string }).description ?? '') : String(task);
                                                            const { body, minutes } = splitTaskTime(description);
                                                            return (
                                                                <li key={idx} className="flex items-start gap-3 group/task">
                                                                    <button
                                                                        onClick={async (e) => {
                                                                            e.stopPropagation();
                                                                            if (typeof task !== 'object') return;
                                                                            const newPlan = JSON.parse(JSON.stringify(plan));
                                                                            newPlan[i].tasks[idx].completed = !isCompleted;
                                                                            setSelectedFile({ ...selectedFile, content: newPlan });
                                                                            try {
                                                                                const username = localStorage.getItem("username");
                                                                                const sid = localStorage.getItem("session_id") || "";
                                                                                await fetch(`${API_BASE}/files/update?session_id=${encodeURIComponent(sid)}`, {
                                                                                    method: 'PUT',
                                                                                    headers: { 'Content-Type': 'application/json', 'X-Session-Id': sid },
                                                                                    body: JSON.stringify({
                                                                                        username,
                                                                                        folder_id: folderId,
                                                                                        file_id: selectedFile.id,
                                                                                        content: newPlan
                                                                                    })
                                                                                });
                                                                                setFiles(files.map(f => f.id === selectedFile.id ? { ...f, content: newPlan } : f));
                                                                            } catch (e) {
                                                                                console.error("Failed to save checkbox state", e);
                                                                            }
                                                                        }}
                                                                        className={`mt-0.5 w-5 h-5 rounded-md flex items-center justify-center shrink-0 transition-colors focus:outline-none focus:ring-2 focus:ring-blue-500/50 ${isCompleted ? 'bg-blue-500 border-blue-500 text-white' : 'border-2 border-[#4A4A4A] group-hover/task:border-blue-500 text-transparent hover:bg-white/5'
                                                                            }`}
                                                                    >
                                                                        <svg width="12" height="12" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="3" strokeLinecap="round" strokeLinejoin="round"><polyline points="20 6 9 17 4 12"></polyline></svg>
                                                                    </button>

                                                                    <div className={`flex-1 min-w-0 flex items-start gap-2 ${isCompleted ? 'opacity-60' : ''}`}>
                                                                        <button
                                                                            onClick={() => handleTaskHelp(description)}
                                                                            className={`flex-1 text-left text-sm transition-colors focus:outline-none rounded px-2 -ml-2 py-0.5 hover:bg-[#363636] ${isCompleted ? 'text-gray-500 line-through' : 'text-gray-300 group-hover/task:text-white'}`}
                                                                            title="Klicke für KI-Erklärung dieser Aufgabe"
                                                                        >
                                                                            <MathMarkdown compact>{body}</MathMarkdown>
                                                                        </button>
                                                                        {minutes != null ? (
                                                                            <span className="shrink-0 mt-0.5 rounded-full bg-[#1E3A5F] text-[#93C5FD] text-[11px] font-medium px-2 py-0.5">
                                                                                {minutes} Min
                                                                            </span>
                                                                        ) : null}
                                                                    </div>
                                                                </li>
                                                            );
                                                        })}
                                                    </ul>
                                                </div>

                                                <div className="grid grid-cols-1 md:grid-cols-2 gap-4 mt-4">
                                                    {day.focus && (
                                                        <div className="text-sm bg-amber-500/10 border border-amber-500/20 p-4 rounded-xl">
                                                            <div className="text-amber-500 font-semibold text-xs uppercase tracking-wider mb-2">Fokus</div>
                                                            <MathMarkdown className="text-amber-200/90">{day.focus}</MathMarkdown>
                                                        </div>
                                                    )}
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                );
                            })}
                        </div>
                        <div className="max-w-4xl mx-auto mt-8 flex justify-center pb-12">
                            <button
                                disabled={isGenerating.includes('quiz')}
                                onClick={() => {
                                    setSelectedFile(null);
                                    handleGenerate('quiz');
                                }}
                                className="bg-gradient-to-r from-orange-500 to-amber-500 hover:from-orange-600 hover:to-amber-600 disabled:opacity-50 disabled:pointer-events-none text-white font-medium py-3 px-6 rounded-xl shadow-lg transition-all flex items-center justify-center gap-2 group"
                            >
                                <BrainCircuit className="group-hover:rotate-12 transition-transform duration-300" size={18} />
                                Quiz aus Lernplan generieren
                            </button>
                        </div>
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'image') {
            return (
                <div className="print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden">
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020]">
                        <div className="flex items-center gap-3 min-w-0">
                            <button onClick={() => setSelectedFile(null)} className="min-h-10 min-w-10 flex items-center justify-center text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl">
                                <X size={20} />
                            </button>
                            <h3 className="text-lg font-semibold text-white truncate">{selectedFile.name || 'Bild'}</h3>
                        </div>
                    </div>
                    <div className="flex-1 overflow-auto flex items-center justify-center p-4">
                        {signedMediaStatus === 'loading' || !signedMediaUrl ? (
                            <Loader2 className="animate-spin text-[#5B9DFF]" size={28} />
                        ) : (
                            <img src={signedMediaUrl} alt={selectedFile.name || 'Bild'} className="max-w-full max-h-full object-contain rounded-xl" />
                        )}
                    </div>
                </div>
            );
        }

        if (selectedFile.type === 'pdf') {
            const username = typeof window !== 'undefined' ? localStorage.getItem("username") || "" : "";
            const sid = typeof window !== 'undefined' ? getSessionId() : "";
            // Auth URL for open/download fallbacks (iframe alone cannot send X-Session-Id).
            const pdfAuthUrl = `${API_BASE}/files/download_pdf?username=${encodeURIComponent(username)}&folder_id=${encodeURIComponent(folderId)}&file_id=${encodeURIComponent(selectedFile.id || "")}&filename=${encodeURIComponent(selectedFile.name || "")}&session_id=${encodeURIComponent(sid)}`;
            const pdfViewUrl = signedMediaUrl || pdfAuthUrl;
            const pdfBusy = signedMediaStatus === 'loading' || (signedMediaStatus === 'idle' && !signedMediaUrl);
            const pdfFailed = pdfLoadFailed || signedMediaStatus === 'error';
            return (
                <div className="print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300">
                    <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full">
                        <div className="flex items-center gap-3">
                            <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                                <X size={20} />
                            </button>
                            <div className="h-6 w-px bg-[#363636] mx-2"></div>
                            <div className="p-2 rounded-lg bg-red-500/10 text-red-400">
                                <FileText size={20} />
                            </div>
                            <h3 className="text-lg font-semibold text-white">{selectedFile.name || 'PDF'}</h3>
                        </div>
                        <div className="flex items-center gap-2 no-print">
                            <a
                                href={pdfViewUrl}
                                target="_blank"
                                rel="noreferrer"
                                className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors"
                                title="PDF in neuem Tab öffnen"
                            >
                                <ExternalLink size={14} />
                                <span className="hidden sm:inline">Neuer Tab</span>
                            </a>
                            <a
                                href={pdfViewUrl}
                                download={selectedFile.name || "dokument.pdf"}
                                className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors"
                                title="PDF herunterladen"
                            >
                                <Download size={14} />
                                <span className="hidden sm:inline">Download</span>
                            </a>
                        </div>
                    </div>
                    <div className="flex-1 bg-[#202020] p-3 min-h-0">
                        {pdfBusy && !pdfFailed ? (
                            <div className="w-full h-full rounded-xl border border-[#3E3E3E] bg-[#111] flex items-center justify-center gap-2 text-gray-400">
                                <Loader2 size={18} className="animate-spin" />
                                PDF wird geladen…
                            </div>
                        ) : pdfFailed ? (
                            <div className="w-full h-full rounded-xl border border-red-500/30 bg-[#111] flex items-center justify-center p-6">
                                <div className="max-w-lg text-center">
                                    <p className="text-red-300 font-semibold mb-2">PDF konnte nicht geladen werden.</p>
                                    <p className="text-sm text-gray-400 mb-4">Bitte versuche es im neuen Tab oder lade die Datei herunter.</p>
                                    <div className="flex items-center justify-center gap-2">
                                        <a href={pdfAuthUrl} target="_blank" rel="noreferrer" className="px-3 py-2 rounded-lg bg-[#363636] hover:bg-[#3E3E3E] text-white text-sm">Im neuen Tab öffnen</a>
                                        <button
                                            type="button"
                                            onClick={() => {
                                                setPdfLoadFailed(false);
                                                setSignedMediaStatus('idle');
                                                setMediaReloadToken((n) => n + 1);
                                            }}
                                            className="px-3 py-2 rounded-lg bg-[#363636] hover:bg-[#3E3E3E] text-white text-sm"
                                        >
                                            Erneut versuchen
                                        </button>
                                    </div>
                                </div>
                            </div>
                        ) : (
                            <embed
                                title={selectedFile.name || "PDF"}
                                src={`${pdfViewUrl}#toolbar=1&navpanes=0`}
                                type="application/pdf"
                                className="w-full h-full rounded-xl border border-[#3E3E3E] bg-[#111]"
                            />
                        )}
                    </div>
                </div>
            );
        }

        const contentStrGeneric =
            typeof selectedFile.content === "string"
                ? selectedFile.content
                : JSON.stringify(selectedFile.content ?? "");
        const ytIdGeneric = youtubeVideoIdFromTranscriptFile(selectedFile);

        return (
                <div className={`print-friendly-viewer fixed inset-0 z-[100] bg-[#202020] flex flex-col overflow-hidden animate-in fade-in slide-in-from-bottom-4 duration-300`}>
                <div className="flex items-center justify-between p-4 border-b border-[#3E3E3E] bg-[#202020] sticky top-0 z-10 w-full no-print">
                    <div className="flex items-center gap-3">
                        <button onClick={() => setSelectedFile(null)} className="p-2 text-gray-400 hover:text-white hover:bg-[#363636] rounded-xl transition-colors">
                            <X size={20} />
                        </button>
                        <div className="h-6 w-px bg-[#363636] mx-2"></div>
                        <div className={`p-2 rounded-lg ${selectedFile.type === 'quiz' ? 'bg-orange-500/10 text-orange-400' :
                            selectedFile.type === 'flashcards' ? 'bg-green-500/10 text-green-400' :
                                selectedFile.type === 'summary' ? 'bg-blue-500/10 text-blue-400' :
                                    'bg-[#363636] text-gray-400'
                            }`}>
                            {getFileIcon(selectedFile.type)}
                        </div>
                        <h3 className="text-lg font-semibold text-white">{selectedFile.name}</h3>
                    </div>
                    <div className="flex items-center gap-2 no-print">
                        {selectedFile.type === 'transcript' && ytIdGeneric && (
                            <button
                                type="button"
                                onClick={() => openYoutubeVideoInNewTab(ytIdGeneric)}
                                className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors h-full"
                                title="Video auf YouTube im Browser öffnen"
                            >
                                <ExternalLink size={14} />
                                <span className="hidden sm:inline">YouTube</span>
                            </button>
                        )}
                        {selectedFile.type === 'transcript' && /<!--\s*AUDIO_FILE:/.test(contentStrGeneric) && (
                            <button
                                onClick={async () => {
                                    const username = localStorage.getItem("username") || "";
                                    const match = contentStrGeneric.match(/<!-- AUDIO_FILE:(.*?) -->/);
                                    if (match && match[1]) {
                                        const filename = match[1];
                                        const url = `${API_BASE}/files/download_audio?username=${username}&folder_id=${folderId}&filename=${filename}`;
                                        const a = document.createElement('a');
                                        a.href = url;
                                        a.download = filename;
                                        document.body.appendChild(a);
                                        a.click();
                                        a.remove();
                                    } else {
                                        alert("Keine Audio-Datei für diesen Eintrag gefunden.");
                                    }
                                }}
                                className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors h-full"
                                title="Original-Audio (MP3) herunterladen"
                            >
                                <Download size={14} />
                                <span className="hidden sm:inline">MP3 Download</span>
                            </button>
                        )}
                        <button
                            onClick={() => setPrintMarkdownJob({ md: contentStrGeneric, title: selectedFile.name || "Dokument" })}
                            className="flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] border border-[#333] text-white px-3 py-1.5 rounded-lg text-sm font-semibold transition-colors"
                            title="Als PDF exportieren"
                        >
                            <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><polyline points="6 9 6 2 18 2 18 9"></polyline><path d="M6 18H4a2 2 0 0 1-2-2v-5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2"></path><rect x="6" y="14" width="12" height="8"></rect></svg>
                            <span className="hidden sm:inline">PDF Export</span>
                        </button>
                    </div>
                </div>

                <div className="flex-1 overflow-y-auto bg-[#1a1a1a] p-6 text-gray-300">
                    {renderFileContent(selectedFile)}
                </div>
            </div>
        );
    };

    const renderFileContent = (file: FileData) => {
        if (file.type === 'quiz') {
            const questions = file.content;
            if (!Array.isArray(questions)) return <p>Fehlerhaftes Quiz-Format.</p>;
            return <QuizViewer questions={questions as QuizQuestion[]} />;
        }
        if (file.type === 'flashcards') {
            const cardRows = normalizeFlashcards(file.content);
            if (cardRows.length === 0) return <p>Fehlerhaftes oder leeres Karteikarten-Format.</p>;
            return (
                <FlashcardSession
                    cards={cardRows}
                    onSessionComplete={() => void awardXp(15, "flashcards")}
                    onExportCsv={() => exportFlashcardsToCsv(file.name, cardRows)}
                    onEditCard={(i) => {
                        const c = cardRows[i];
                        if (!c) return;
                        setEditFlashcardIndex(i);
                        setEditFlashcardFront(c.front);
                        setEditFlashcardBack(c.back);
                        setIsEditFlashcardOpen(true);
                    }}
                    onFullscreen={(c) => {
                        setFullscreenCard(c);
                        setIsFullscreenCardFlipped(false);
                    }}
                />
            );
        }
        if (file.type === 'repetition') {
            // Note: Repetition is now handled by the generic RichTextEditor block at the top of renderViewer
            return null;
        }
        return <p className="text-center text-gray-500 mt-10">Vorschau für diesen Datentyp nicht verfügbar.</p>;
    };

    const getFileIcon = (type: string) => {
        switch (type) {
            case 'plan': return <BrainCircuit size={20} />;
            case 'smart_learning': return <Sparkles size={20} />;
            case 'transcript': return <Youtube size={20} />;
            case 'quiz': return <HelpCircle size={20} />;
            case 'flashcards': return <Layers size={20} />;
            case 'summary': return <FileOutput size={20} />;
            case 'audio': return <Mic size={20} />;
            case 'video': return <Video size={20} />;
            case 'image': return <ImageIcon size={20} />;
            default: return <FileText size={20} />;
        }
    };

    return (
        <div className="bg-transparent min-h-screen">
            {/* Global Toast */}
            {toast && (
                <div className={`fixed top-4 left-4 right-4 z-[9999] p-4 rounded-xl shadow-2xl flex items-start gap-3 animate-in fade-in slide-in-from-top-2 border md:left-auto md:max-w-md ${toast.type === 'error' ? 'bg-red-500/10 border-red-500/20 text-red-500' :
                    toast.type === 'success' ? 'bg-green-500/10 border-green-500/20 text-green-400' :
                        'bg-blue-500/10 border-blue-500/20 text-blue-400'
                    }`}>
                    {toast.type === 'error' ? <X size={20} className="shrink-0 mt-0.5" /> : <HelpCircle size={20} className="shrink-0 mt-0.5" />}
                    <div className="flex-1 min-w-0">
                        <span className="font-medium whitespace-pre-wrap block">{toast.msg}</span>
                        {toast.linkUrl ? (
                            <a
                                href={toast.linkUrl}
                                target="_blank"
                                rel="noopener noreferrer"
                                className="mt-2 inline-flex items-center gap-1 text-sm font-semibold underline underline-offset-2 text-[#8B89F0] hover:text-white"
                            >
                                {toast.linkLabel || 'Lösung öffnen'}
                                <ExternalLink size={14} />
                            </a>
                        ) : null}
                    </div>
                    <button onClick={() => setToast(null)} className="ml-2 hover:opacity-75 shrink-0">
                        <X size={16} />
                    </button>
                </div>
            )}

            <div className="max-w-6xl mx-auto px-4 py-6 md:px-6 md:py-10 min-w-0">

                <FolderPageHeader
                    folderName={folderName}
                    ancestors={folderAncestors}
                    subfolderCount={subfolders.length}
                    materialCount={countActiveMaterials(files)}
                    isHeaderMenuOpen={isHeaderMenuOpen}
                    setIsHeaderMenuOpen={setIsHeaderMenuOpen}
                    onBack={() => router.back()}
                    onUpload={() => setIsUploadOpen(true)}
                    onCreateSubfolder={() => setIsCreateSubfolderOpen(true)}
                    onNewDocument={() => {
                        setSelectedFile({
                            id: `draft_${Date.now()}`,
                            name: "Neues Dokument",
                            type: "summary",
                            created_at: new Date().toISOString(),
                            content: ""
                        });
                        setIsEditingFile(true);
                    }}
                    onLoadShareRequests={() => void loadIncomingShareRequests()}
                    onImportByLink={openImportByLinkOverlay}
                />

                <FolderAiStudioBar
                    activeCount={activeAiContextIds(files, aiContextIncludedIds).length}
                    eligibleCount={files.filter(isAiContextEligible).length}
                    isGenerating={isGenerating}
                    savingAiContext={savingAiContext}
                    onPreset={handleAiPreset}
                    onTool={handleAiStudioTool}
                />

                {/* Content */}
                {loading ? (
                    <div className="flex justify-center py-20">
                        <Loader2 className="animate-spin text-[#5B9DFF]" size={32} />
                    </div>
                ) : (
                    <DndContext
                        sensors={sensors}
                        onDragStart={handleDragStart}
                        onDragEnd={handleDragEnd}
                        collisionDetection={closestCenter}
                    >
                        <div className="space-y-5">
                            {filesLoadError && (
                                <div className="rounded-2xl border border-amber-500/30 bg-amber-500/10 px-4 py-3 flex flex-col sm:flex-row sm:items-center sm:justify-between gap-3">
                                    <p className="text-sm text-amber-100/90">{filesLoadError}</p>
                                    <button
                                        type="button"
                                        onClick={() => {
                                            setLoading(true);
                                            void fetchFiles();
                                        }}
                                        className="shrink-0 px-4 py-2 rounded-xl text-sm font-medium bg-amber-600/80 hover:bg-amber-500 text-white transition-colors"
                                    >
                                        Erneut laden
                                    </button>
                                </div>
                            )}

                            <SubfolderChipGrid
                                subfolders={subfolders}
                                onOpen={(sf) => router.push(`/folder/${sf.id}`)}
                                onRename={openRenameSubfolder}
                                onDelete={openDeleteSubfolder}
                            />
                            <div className="flex flex-wrap items-center gap-2 -mt-2 mb-1">
                                <button
                                    onClick={() => void handlePasteCopiedFile()}
                                    disabled={!copiedFile}
                                    className="flex items-center gap-1 text-xs text-gray-300 hover:text-white bg-[#2E2E2E] hover:bg-[#363636] px-3 py-1.5 rounded-lg border border-[#3E3E3E] transition-colors disabled:opacity-50 disabled:cursor-not-allowed"
                                    title={copiedFile ? `"${copiedFile.name}" hier einfügen` : "Erst eine Datei kopieren"}
                                >
                                    <ClipboardPaste size={13} /> Einfügen
                                </button>
                            </div>

                            {files.length === 0 && !filesLoadError ? (
                                <div className="bg-[#2E2E2E] border border-[#3E3E3E] rounded-2xl p-16 text-center border-dashed">
                                    <div className="flex justify-center mb-6">
                                        <div className="w-16 h-16 bg-[#202020] rounded-2xl flex items-center justify-center border border-[#3E3E3E]">
                                            <FileText size={24} className="text-gray-500" />
                                        </div>
                                    </div>
                                    <h3 className="text-xl font-medium text-white mb-2">Dieser Ordner ist noch leer</h3>
                                    <p className="text-base text-gray-400 mb-8">
                                        Lade Skripte (PDF) hoch oder füge YouTube-Videos hinzu,<br />damit die AI einen Lernplan erstellen kann.
                                    </p>
                                    <button onClick={() => setIsUploadOpen(true)} className="inline-flex items-center gap-2 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white px-5 py-2.5 rounded-xl text-sm font-medium transition-all"><Plus size={18} /><span>Material hinzufügen</span></button>
                                </div>
                            ) : (
                                <FolderFileManager
                                    files={files}
                                    subfolders={subfolders}
                                    aiContextIncludedIds={aiContextIncludedIds}
                                    selectedIds={selectedFileIds}
                                    openMenuFileId={openMenuFileId}
                                    setOpenMenuFileId={setOpenMenuFileId}
                                    getFileIcon={getFileIcon}
                                    youtubeIdFor={(f) => youtubeVideoIdFromTranscriptFile(f)}
                                    onOpenYoutube={(id) => openYoutubeVideoInNewTab(id)}
                                    onToggleSelect={(id, checked) => {
                                        setSelectedFileIds((prev) => {
                                            const next = new Set(prev);
                                            if (checked) next.add(id);
                                            else next.delete(id);
                                            return next;
                                        });
                                    }}
                                    onSelectMany={(ids, checked) => {
                                        setSelectedFileIds((prev) => {
                                            const next = new Set(prev);
                                            for (const id of ids) {
                                                if (checked) next.add(id);
                                                else next.delete(id);
                                            }
                                            return next;
                                        });
                                    }}
                                    onClearSelection={() => setSelectedFileIds(new Set())}
                                    onToggleAi={(id, checked) => toggleAiContextFile(id, checked)}
                                    onOpen={(f) => void selectFileWithContent(f as FileData)}
                                    onRename={(f, name) => renameFileInline(f as FileData, name)}
                                    onArchive={(f, archived) => void archiveFile(f as FileData, archived)}
                                    onDelete={(f) => handleDeleteFile(f as FileData)}
                                    onBulkArchive={async () => {
                                        const selected = files.filter((f) => selectedFileIds.has(f.id));
                                        const restoring = selected.length > 0 && selected.every((f) => isArchived(f));
                                        const targets = restoring
                                            ? selected.filter((f) => isArchived(f))
                                            : selected.filter((f) => !isArchived(f));
                                        setSelectedFileIds(new Set());
                                        const results = await Promise.all(
                                            targets.map((f) => archiveFile(f, !restoring, { skipToast: true })),
                                        );
                                        const ok = results.filter(Boolean).length;
                                        if (ok) {
                                            showToast(
                                                restoring
                                                    ? `${ok} Datei(en) wiederhergestellt.`
                                                    : `${ok} Datei(en) archiviert.`,
                                                "success",
                                            );
                                        }
                                    }}
                                    onBulkDelete={async () => {
                                        const ids = [...selectedFileIds];
                                        if (!ids.length) return;
                                        if (!window.confirm(`${ids.length} Dateien wirklich löschen?`)) return;
                                        const previous = files;
                                        const idSet = new Set(ids);
                                        setFiles((prev) => prev.filter((item) => !idSet.has(item.id)));
                                        setSelectedFileIds(new Set());
                                        if (selectedFile && idSet.has(selectedFile.id)) {
                                            setSelectedFile(null);
                                            setIsEditingFile(false);
                                        }
                                        const username = localStorage.getItem("username");
                                        const sid = localStorage.getItem("session_id") || "";
                                        const results = await Promise.all(
                                            ids.map(async (id) => {
                                                try {
                                                    const res = await fetch(
                                                        `${API_BASE}/files/${id}?username=${encodeURIComponent(username || "")}&folder_id=${encodeURIComponent(folderId)}&session_id=${encodeURIComponent(sid)}`,
                                                        { method: "DELETE", headers: { "X-Session-Id": sid } },
                                                    );
                                                    return { id, ok: res.ok };
                                                } catch {
                                                    return { id, ok: false };
                                                }
                                            }),
                                        );
                                        const failed = new Set(results.filter((r) => !r.ok).map((r) => r.id));
                                        if (failed.size) {
                                            setFiles((prev) => {
                                                const restored = previous.filter((f) => failed.has(f.id));
                                                const keep = prev.filter((f) => !failed.has(f.id));
                                                return [...restored, ...keep];
                                            });
                                            showToast(`${failed.size} Datei(en) konnten nicht gelöscht werden.`);
                                        }
                                    }}
                                    onBulkUseAsAi={() => {
                                        void persistAiContext([...selectedFileIds]);
                                        showToast("KI-Quellen aktualisiert.", "success");
                                    }}
                                    onBulkMove={async (targetFolderId) => {
                                        const ids = [...selectedFileIds];
                                        setSelectedFileIds(new Set());
                                        const results = await Promise.all(ids.map((id) => moveFileToFolder(id, targetFolderId)));
                                        const ok = results.filter(Boolean).length;
                                        notifyFoldersChanged();
                                        if (ok) showToast(`${ok} Datei(en) verschoben.`, "success");
                                    }}
                                    onMoveFile={async (fileId, targetFolderId) => {
                                        if (await moveFileToFolder(fileId, targetFolderId)) {
                                            notifyFoldersChanged();
                                            showToast("Datei verschoben.", "success");
                                        }
                                    }}
                                    onCreateSubfolder={() => setIsCreateSubfolderOpen(true)}
                                    suppressBulkActions={overlayBlocksBulkBar}
                                    onRefine={(f) => handleRefineFile(f as FileData)}
                                    onDownload={(f) => {
                                        const raw = (f as FileData).content;
                                        const text =
                                            typeof raw === "string"
                                                ? raw
                                                : raw != null
                                                  ? JSON.stringify(raw, null, 2)
                                                  : "";
                                        if (!text) {
                                            showToast("Kein Inhalt zum Herunterladen.", "info");
                                            return;
                                        }
                                        const blob = new Blob([text], {
                                            type: "text/plain;charset=utf-8",
                                        });
                                        const a = document.createElement("a");
                                        a.href = URL.createObjectURL(blob);
                                        a.download = f.name || "download.txt";
                                        a.click();
                                        URL.revokeObjectURL(a.href);
                                    }}
                                />
                            )}
                        </div>

                        <DragOverlay dropAnimation={{ duration: 250, easing: 'cubic-bezier(0.18, 0.67, 0.6, 1.22)' }}>
                            {activeDragFile ? (
                                <div className="bg-[#363636] border border-[#5B9DFF] p-4 rounded-xl shadow-2xl flex items-center gap-4 opacity-90 scale-105 pointer-events-none">
                                    <div className="p-3 rounded-lg bg-[#363636] text-[#5B9DFF]">
                                        {getFileIcon(activeDragFile.type)}
                                    </div>
                                    <div>
                                        <h4 className="text-sm font-medium text-white">{activeDragFile.name}</h4>
                                        <p className="text-xs text-gray-500 capitalize">{activeDragFile.type}</p>
                                    </div>
                                </div>
                            ) : null}
                        </DragOverlay>
                    </DndContext>
                )}

                {/* Upload Modal */}
                {isUploadOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-3xl p-6 shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center mb-6">
                                <h3 className="text-lg font-semibold text-white">Material hinzufügen</h3>
                                <button onClick={() => setIsUploadOpen(false)} className="text-gray-400 hover:text-white"><X size={20} /></button>
                            </div>
                            <div className="flex flex-wrap gap-2 p-1 bg-[#2E2E2E] rounded-xl mb-6">
                                <button onClick={() => setUploadType('pdf')} className={`flex-1 min-w-[120px] flex items-center justify-center gap-2 py-2 text-sm font-medium rounded-lg transition-all ${uploadType === 'pdf' ? 'bg-[#363636] text-white shadow-sm' : 'text-gray-400 hover:text-gray-200'}`}><Upload size={16} /> PDF Upload</button>
                                <button onClick={() => setUploadType('image')} className={`flex-1 min-w-[100px] flex items-center justify-center gap-2 py-2 text-sm font-medium rounded-lg transition-all ${uploadType === 'image' ? 'bg-[#363636] text-green-400 shadow-sm' : 'text-gray-400 hover:text-gray-200'}`}><ImageIcon size={16} /> Bild</button>
                                <button onClick={() => setUploadType('youtube')} className={`flex-1 min-w-[110px] flex items-center justify-center gap-2 py-2 text-sm font-medium rounded-lg transition-all ${uploadType === 'youtube' ? 'bg-[#363636] text-red-400 shadow-sm' : 'text-gray-400 hover:text-gray-200'}`}><Youtube size={16} /> YouTube</button>
                                <button onClick={() => setUploadType('audio')} className={`flex-1 min-w-[100px] flex items-center justify-center gap-2 py-2 text-sm font-medium rounded-lg transition-all ${uploadType === 'audio' ? 'bg-[#363636] text-blue-400 shadow-sm' : 'text-gray-400 hover:text-gray-200'}`}>
                                    <svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="M12 2a3 3 0 0 0-3 3v7a3 3 0 0 0 6 0V5a3 3 0 0 0-3-3Z" /><path d="M19 10v2a7 7 0 0 1-14 0v-2" /><line x1="12" x2="12" y1="19" y2="22" /></svg> Audio
                                </button>
                                <button onClick={() => setUploadType('document')} className={`flex-1 min-w-[100px] flex items-center justify-center gap-2 py-2 text-sm font-medium rounded-lg transition-all ${uploadType === 'document' ? 'bg-[#363636] text-orange-400 shadow-sm' : 'text-gray-400 hover:text-gray-200'}`} title="Leeres Dokument erstellen">
                                    <FileText size={16} /> Text
                                </button>
                            </div>
                            {uploadType === 'pdf' ? (
                                <form onSubmit={handleFileUpload} className="space-y-4">
                                    <div className="border-2 border-dashed border-[#3E3E3E] rounded-xl p-8 text-center hover:border-[#5B9DFF] transition-colors cursor-pointer relative">
                                        <input type="file" accept=".pdf,audio/*" multiple onChange={(e) => setFilesToUpload(Array.from(e.target.files || []))} className="absolute inset-0 w-full h-full opacity-0 cursor-pointer" />
                                        <div className="flex flex-col items-center gap-2 text-gray-400">
                                            <Upload size={24} />
                                            <span className="text-sm">
                                                {filesToUpload.length > 0 
                                                    ? `${filesToUpload.length} Datei(en) ausgewählt` 
                                                    : "Klicken zum Auswählen (mehrere möglich)"}
                                            </span>
                                        </div>
                                    </div>
                                    <button type="submit" disabled={filesToUpload.length === 0 || isProcessing} className="w-full bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white py-2.5 rounded-xl text-sm font-medium transition-all disabled:opacity-50 flex justify-center items-center gap-2">{isProcessing && <Loader2 size={16} className="animate-spin" />} Hochladen</button>
                                </form>
                            ) : uploadType === 'image' ? (
                                <form onSubmit={handleImageUpload} className="space-y-4">
                                    <div className="border-2 border-dashed border-[#3E3E3E] rounded-xl p-8 text-center hover:border-green-500 transition-colors cursor-pointer relative">
                                        <input type="file" accept="image/jpeg,image/png,image/webp,image/gif,.jpg,.jpeg,.png,.webp,.gif" multiple onChange={(e) => setFilesToUpload(Array.from(e.target.files || []))} className="absolute inset-0 w-full h-full opacity-0 cursor-pointer" />
                                        <div className="flex flex-col items-center gap-2 text-gray-400">
                                            <ImageIcon size={24} />
                                            <span className="text-sm">
                                                {filesToUpload.length > 0
                                                    ? `${filesToUpload.length} Bild(er) ausgewählt`
                                                    : "Bild auswählen"}
                                            </span>
                                        </div>
                                    </div>
                                    <p className="text-xs text-gray-500">Das Bild wird gespeichert und erscheint direkt in der Liste.</p>
                                    <button type="submit" disabled={filesToUpload.length === 0 || isProcessing} className="w-full bg-green-600 hover:bg-green-700 text-white py-2.5 rounded-xl text-sm font-medium transition-all disabled:opacity-50 flex justify-center items-center gap-2">{isProcessing && <Loader2 size={16} className="animate-spin" />} Hochladen</button>
                                </form>
                            ) : uploadType === 'youtube' ? (
                                <form onSubmit={handleYoutubeImport} className="space-y-4">
                                    <div><label className="block text-xs font-medium text-gray-400 mb-1.5 ml-1">YouTube URL</label><input type="url" placeholder="https://youtube.com/watch?v=..." value={youtubeUrl} onChange={(e) => setYoutubeUrl(e.target.value)} className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-red-500/50 focus:border-red-500 outline-none placeholder:text-gray-600 transition-all font-sans" /></div>
                                    <button type="submit" disabled={!youtubeUrl || isProcessing} className="w-full bg-red-600 hover:bg-red-700 text-white py-2.5 rounded-xl text-sm font-medium transition-all disabled:opacity-50 flex justify-center items-center gap-2">{isProcessing && <Loader2 size={16} className="animate-spin" />} Importieren</button>
                                </form>
                            ) : uploadType === 'document' ? (
                                <form onSubmit={handleDocumentCreate} className="space-y-4">
                                    <div>
                                        <label className="block text-xs font-medium text-gray-400 mb-1.5 ml-1">Dokumenten-Titel</label>
                                        <input id="new-document-title" type="text" placeholder="Mein neues Dokument..." className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-orange-500/50 focus:border-orange-500 outline-none placeholder:text-gray-600 transition-all font-sans" required />
                                    </div>
                                    <button type="submit" disabled={isProcessing} className="w-full bg-orange-600 hover:bg-orange-700 text-white py-2.5 rounded-xl text-sm font-medium transition-all disabled:opacity-50 flex justify-center items-center gap-2">
                                        {isProcessing && <Loader2 size={16} className="animate-spin" />} Dokument erstellen
                                    </button>
                                </form>
                            ) : (
                                <div className="space-y-6">
                                    <div className="flex flex-col items-center justify-center p-8 bg-[#2E2E2E] border border-[#3E3E3E] rounded-xl relative">
                                        {!audioBlob ? (
                                            <>
                                                {/* Hidden File Input for Audio */}
                                                <input
                                                    type="file"
                                                    accept="audio/webm,audio/mpeg,audio/wav,audio/mp4,audio/m4a"
                                                    onChange={(e) => {
                                                        const file = e.target.files?.[0];
                                                        if (file) setAudioBlob(file);
                                                    }}
                                                    className="absolute inset-0 w-full h-full opacity-0 cursor-pointer z-10"
                                                    title="Klicken, um eine Audio-Datei hochzuladen"
                                                />
                                                <button
                                                    onClick={isRecording ? stopRecording : startRecording}
                                                    className={`w-20 h-20 rounded-full flex items-center justify-center mb-4 transition-all z-20 relative ${isRecording ? 'bg-red-500/20 text-red-500 border-4 border-red-500 animate-pulse' : 'bg-[#363636] text-gray-400 hover:bg-[#4A4A4A] hover:text-white'}`}
                                                    title="Aufnahme starten/stoppen"
                                                >
                                                    {isRecording ? <div className="w-6 h-6 bg-red-500 rounded-sm"></div> : <svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="M12 2a3 3 0 0 0-3 3v7a3 3 0 0 0 6 0V5a3 3 0 0 0-3-3Z" /><path d="M19 10v2a7 7 0 0 1-14 0v-2" /><line x1="12" x2="12" y1="19" y2="22" /></svg>}
                                                </button>
                                                <div className="text-xl font-mono text-white tracking-widest z-20 relative">
                                                    {Math.floor(recordingTime / 60).toString().padStart(2, '0')}:{(recordingTime % 60).toString().padStart(2, '0')}
                                                </div>
                                                <p className="text-sm text-gray-500 mt-3 text-center z-20 relative pointer-events-none">
                                                    {isRecording ? "Aufnahme läuft..." : "Klicke das Mikrofon zum Aufnehmen\noder ziehe eine Audio-Datei (.mp3, .webm) hierher"}
                                                </p>
                                            </>
                                        ) : (
                                            <div className="z-20 relative w-full flex flex-col items-center">
                                                <div className="w-16 h-16 bg-blue-500/10 text-blue-400 rounded-full flex items-center justify-center mb-4 border border-blue-500/30">
                                                    <svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="M2 10v3" /><path d="M6 6v11" /><path d="M10 3v18" /><path d="M14 8v7" /><path d="M18 5v13" /><path d="M22 10v3" /></svg>
                                                </div>
                                                <h4 className="text-white font-medium mb-1">Audio bereit</h4>
                                                <p className="text-sm text-gray-400 mb-6 truncate max-w-full">
                                                    {audioBlob instanceof File ? audioBlob.name : `Dauer: ${Math.floor(recordingTime / 60)}:${(recordingTime % 60).toString().padStart(2, '0')}`}
                                                </p>
                                                <div className="flex gap-2 w-full mt-2">
                                                    <button onClick={() => { setAudioBlob(null); setRecordingTime(0); }} className="flex-1 px-4 py-2 border border-[#3E3E3E] hover:bg-[#363636] text-gray-300 rounded-lg transition-colors text-sm font-medium text-center">Neu starten</button>
                                                    <button onClick={() => {
                                                        if (audioBlob) {
                                                            const url = URL.createObjectURL(audioBlob);
                                                            const a = document.createElement("a");
                                                            a.href = url;
                                                            a.download = `audio_${Date.now()}.webm`;
                                                            a.click();
                                                            URL.revokeObjectURL(url);
                                                        }
                                                    }} className="flex-1 px-4 py-2 border border-[#3E3E3E] hover:bg-[#363636] text-blue-400 rounded-lg transition-colors text-sm font-medium flex items-center justify-center gap-2"><Download size={14} /> Speichern</button>
                                                    <button onClick={handleAudioUpload} disabled={isProcessing} className="flex-2 bg-blue-600 hover:bg-blue-700 text-white px-4 py-2 rounded-lg transition-colors text-sm font-medium flex justify-center items-center gap-2 min-w-[40%]">
                                                        {isProcessing ? <><Loader2 size={16} className="animate-spin" /> ...</> : "Als AI Notiz speichern"}
                                                    </button>
                                                </div>
                                            </div>
                                        )}
                                    </div>
                                </div>
                            )}
                        </div>
                    </div>
                )}

                {/* File Viewer Modal */}
                {renderViewer()}

                {/* Quiz Config Modal */}
                {isQuizConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-yellow-500/10 text-yellow-400">
                                        <HelpCircle size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Quiz erstellen</h3>
                                        <p className="text-xs text-gray-400">Stelle Anzahl und Schwierigkeit ein</p>
                                    </div>
                                </div>
                                <button onClick={() => { smartLearningPracticeBumpRef.current = false; setIsQuizConfigOpen(false); }} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-5">
                                {materialProfile?.subject_label ? (
                                    <div className="rounded-xl border border-yellow-500/25 bg-yellow-500/5 px-3 py-2.5">
                                        <p className="text-xs font-medium text-yellow-200">Erkannt aus dem Material: {materialProfile.subject_label}</p>
                                        <p className="text-[11px] text-gray-400 mt-1">{materialProfile.summary}</p>
                                        {materialProfile.quiz_task_types?.length ? (
                                            <p className="text-[11px] text-gray-500 mt-1">
                                                Aufgabentypen: {materialProfile.quiz_task_types.join(", ")}
                                            </p>
                                        ) : null}
                                    </div>
                                ) : null}
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">
                                        Fragenanzahl
                                        <span className="ml-2 text-yellow-400 font-bold">{quizQuestionCount}</span>
                                    </label>
                                    <input
                                        type="range"
                                        min={3}
                                        max={30}
                                        step={1}
                                        value={quizQuestionCount}
                                        onChange={(e) => setQuizQuestionCount(Number(e.target.value))}
                                        className="w-full accent-yellow-500"
                                    />
                                </div>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Schwierigkeit</label>
                                    <div className="grid grid-cols-2 gap-2">
                                        {['gemischt', 'leicht', 'mittel', 'schwer'].map((level) => (
                                            <button
                                                key={level}
                                                onClick={() => setQuizDifficulty(level as 'gemischt' | 'leicht' | 'mittel' | 'schwer')}
                                                className={`py-2 px-3 rounded-lg text-sm border transition-colors ${quizDifficulty === level ? 'bg-yellow-500/20 text-yellow-300 border-yellow-500/40' : 'bg-[#2E2E2E] text-gray-300 border-[#3E3E3E] hover:border-[#4A4A4A]'}`}
                                            >
                                                {level[0].toUpperCase() + level.slice(1)}
                                            </button>
                                        ))}
                                    </div>
                                </div>
                                <FocusTopicsField
                                    value={quizFocus}
                                    onChange={setQuizFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5 oder nur Kirchhoff — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-yellow-500/40"
                                    rowsClassName="h-20"
                                />
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => { smartLearningPracticeBumpRef.current = false; setIsQuizConfigOpen(false); }} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button onClick={handleQuizGenerate} className="flex-1 py-2.5 bg-yellow-500 hover:bg-yellow-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2">
                                    <HelpCircle size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Flashcards Config Modal */}
                {isFlashcardsConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-green-500/10 text-green-400">
                                        <Layers size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Karteikarten erstellen</h3>
                                        <p className="text-xs text-gray-400">Passe Menge und Antwortlänge an</p>
                                    </div>
                                </div>
                                <button onClick={() => { smartLearningPracticeBumpRef.current = false; setIsFlashcardsConfigOpen(false); }} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-5">
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">
                                        Anzahl Karten
                                        <span className="ml-2 text-green-400 font-bold">{flashcardsCount}</span>
                                    </label>
                                    <input
                                        type="range"
                                        min={5}
                                        max={60}
                                        step={1}
                                        value={flashcardsCount}
                                        onChange={(e) => setFlashcardsCount(Number(e.target.value))}
                                        className="w-full accent-green-500"
                                    />
                                </div>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">
                                        Max. Zeichen pro Rückseite
                                        <span className="ml-2 text-green-400 font-bold">{flashcardsMaxText}</span>
                                    </label>
                                    <input
                                        type="range"
                                        min={120}
                                        max={1200}
                                        step={20}
                                        value={flashcardsMaxText}
                                        onChange={(e) => setFlashcardsMaxText(Number(e.target.value))}
                                        className="w-full accent-green-500"
                                    />
                                </div>
                                <FocusTopicsField
                                    value={flashcardsFocus}
                                    onChange={setFlashcardsFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. nur Formeln aus Kapitel 4 — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-green-500/40"
                                    rowsClassName="h-20"
                                />
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => { smartLearningPracticeBumpRef.current = false; setIsFlashcardsConfigOpen(false); }} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button onClick={handleFlashcardsGenerate} className="flex-1 py-2.5 bg-green-500 hover:bg-green-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2">
                                    <Layers size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Podcast config */}
                {isPodcastConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200 max-h-[90vh] flex flex-col">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E] shrink-0">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-blue-500/10 text-blue-300">
                                        <Mic size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Podcast</h3>
                                        <p className="text-xs text-gray-400">Zwei Stimmen wie echte Menschen — etwa 10–22 Minuten, mit Nachfragen, Beispielen und Aha-Momenten.</p>
                                    </div>
                                </div>
                                <button
                                    type="button"
                                    onClick={() => setIsPodcastConfigOpen(false)}
                                    className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors"
                                >
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-4 overflow-y-auto flex-1">
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Alex, fragt nach</label>
                                    <div className="flex items-center gap-2">
                                        <select
                                            className="flex-1 min-w-0 bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-blue-500/40 focus:border-blue-500/50 outline-none transition-all appearance-none"
                                            value={podcastTtsVoice}
                                            onChange={(e) => setPodcastTtsVoice(e.target.value)}
                                        >
                                            {PODCAST_VOICES.map((voice) => (
                                                <option key={voice.id} value={voice.id}>
                                                    {voice.label}
                                                </option>
                                            ))}
                                        </select>
                                        <button
                                            type="button"
                                            className="shrink-0 min-h-10 px-3 py-2.5 rounded-xl bg-[#363636] hover:bg-[#3E3E3E] border border-[#3E3E3E] text-gray-200 text-sm disabled:opacity-50"
                                            onClick={() => void playTtsVoicePreview(podcastTtsVoice)}
                                            disabled={ttsPreviewLoadingVoice !== null}
                                            title="Stimme von Alex testen"
                                        >
                                            {ttsPreviewLoadingVoice === podcastTtsVoice ? "..." : "Test"}
                                        </button>
                                    </div>
                                </div>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Sam, erklärt</label>
                                    <div className="flex items-center gap-2">
                                        <select
                                            className="flex-1 min-w-0 bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-blue-500/40 focus:border-blue-500/50 outline-none transition-all appearance-none"
                                            value={podcastTtsVoiceB}
                                            onChange={(e) => setPodcastTtsVoiceB(e.target.value)}
                                        >
                                            {PODCAST_VOICES.map((voice) => (
                                                <option key={voice.id} value={voice.id}>
                                                    {voice.label}
                                                </option>
                                            ))}
                                        </select>
                                        <button
                                            type="button"
                                            className="shrink-0 min-h-10 px-3 py-2.5 rounded-xl bg-[#363636] hover:bg-[#3E3E3E] border border-[#3E3E3E] text-gray-200 text-sm disabled:opacity-50"
                                            onClick={() => void playTtsVoicePreview(podcastTtsVoiceB)}
                                            disabled={ttsPreviewLoadingVoice !== null}
                                            title="Stimme von Sam testen"
                                        >
                                            {ttsPreviewLoadingVoice === podcastTtsVoiceB ? "..." : "Test"}
                                        </button>
                                    </div>
                                    <p className="text-xs text-gray-500 mt-2">
                                        Abwechselnd, mit Emotion und Pausen — nicht wie eine Vorlese-Zusammenfassung. Test spielt eine kurze, natürliche Probe.
                                    </p>
                                </div>
                                <FocusTopicsField
                                    value={podcastFocus}
                                    onChange={setPodcastFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. nur Kirchhoff und Zweipole — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-blue-500/40"
                                    rowsClassName="h-20"
                                />
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E] shrink-0">
                                <button
                                    type="button"
                                    onClick={() => setIsPodcastConfigOpen(false)}
                                    className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors"
                                >
                                    Abbrechen
                                </button>
                                <button
                                    type="button"
                                    onClick={() => void handlePodcastGenerate()}
                                    className="flex-1 py-2.5 bg-blue-600 hover:bg-blue-500 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <Mic size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Learning video config */}
                {isLearningVideoConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200 max-h-[90vh] flex flex-col">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E] shrink-0">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-cyan-500/10 text-cyan-300">
                                        <Video size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Lernvideo</h3>
                                        <p className="text-xs text-gray-400">Folien knapp, Erklärung gesprochen — optional Stock-Fotos (Pexels)</p>
                                    </div>
                                </div>
                                <button
                                    type="button"
                                    onClick={() => setIsLearningVideoConfigOpen(false)}
                                    className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors"
                                >
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-4 overflow-y-auto flex-1">
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">
                                        Anzahl Szenen (ca.)
                                        <span className="ml-2 text-cyan-400 font-bold">{lvTargetScenes}</span>
                                    </label>
                                    <input
                                        type="range"
                                        min={4}
                                        max={22}
                                        step={1}
                                        value={lvTargetScenes}
                                        onChange={(e) => setLvTargetScenes(Number(e.target.value))}
                                        className="w-full accent-cyan-500"
                                    />
                                    <div className="flex justify-between text-xs text-gray-500 mt-1">
                                        <span>4</span>
                                        <span>22</span>
                                    </div>
                                    <p className="text-xs text-gray-500 mt-1">
                                        Für 512MB-Instanzen: 4-6 Szenen, Standard/Kurz und Effekte aus laufen am stabilsten.
                                    </p>
                                </div>
                                <div>
                                    <label className="block text-xs font-medium text-gray-400 uppercase tracking-wider mb-2">Erzähltiefe</label>
                                    <div className="grid grid-cols-1 gap-2">
                                        {(
                                            [
                                                ["compact", "Kurz", "Weniger Sätze pro Szene"],
                                                ["standard", "Standard", "Ausgewogene Länge"],
                                                ["detailed", "Ausführlich", "Längere gesprochene Erklärung"],
                                                ["deep", "Sehr ausführlich", "Viele Sätze pro Szene — deutlich längeres Video, höherer TTS-Verbrauch"],
                                            ] as const
                                        ).map(([key, label, hint]) => (
                                            <button
                                                key={key}
                                                type="button"
                                                onClick={() => setLvNarrationDepth(key)}
                                                className={`text-left py-2.5 px-3 rounded-xl text-sm border transition-colors ${
                                                    lvNarrationDepth === key
                                                        ? "bg-cyan-500/15 text-cyan-200 border-cyan-500/40"
                                                        : "bg-[#2E2E2E] text-gray-300 border-[#3E3E3E] hover:border-[#4A4A4A]"
                                                }`}
                                            >
                                                <span className="font-medium">{label}</span>
                                                <span className="block text-xs text-gray-500 mt-0.5">{hint}</span>
                                            </button>
                                        ))}
                                    </div>
                                </div>
                                <div>
                                    <label className="block text-xs font-medium text-gray-400 uppercase tracking-wider mb-2">Folien-Stil</label>
                                    <div className="grid grid-cols-1 sm:grid-cols-3 gap-2">
                                        <button
                                            type="button"
                                            onClick={() => setLvVisualStyle("clean")}
                                            className={`py-2.5 rounded-xl text-sm font-medium border ${
                                                lvVisualStyle === "clean"
                                                    ? "bg-cyan-500/15 text-cyan-200 border-cyan-500/40"
                                                    : "bg-[#2E2E2E] text-gray-300 border-[#3E3E3E]"
                                            }`}
                                        >
                                            Schlicht
                                        </button>
                                        <button
                                            type="button"
                                            onClick={() => setLvVisualStyle("rich")}
                                            className={`py-2.5 rounded-xl text-sm font-medium border ${
                                                lvVisualStyle === "rich"
                                                    ? "bg-cyan-500/15 text-cyan-200 border-cyan-500/40"
                                                    : "bg-[#2E2E2E] text-gray-300 border-[#3E3E3E]"
                                            }`}
                                        >
                                            Dekorativ
                                        </button>
                                        <button
                                            type="button"
                                            onClick={() => setLvVisualStyle("whiteboard")}
                                            className={`py-2.5 rounded-xl text-sm font-medium border ${
                                                lvVisualStyle === "whiteboard"
                                                    ? "bg-cyan-500/15 text-cyan-200 border-cyan-500/40"
                                                    : "bg-[#2E2E2E] text-gray-300 border-[#3E3E3E]"
                                            }`}
                                        >
                                            Whiteboard
                                        </button>
                                    </div>
                                    {lvVisualStyle === "whiteboard" ? (
                                        <p className="text-xs text-gray-500 mt-2">
                                            Whiteboard: Schrittweise wie am Brett. Mit Stock-Fotos: dezentes Hintergrundmotiv
                                            (wenn <code className="text-gray-400">PEXELS_API_KEY</code> gesetzt). Kein Zoom.
                                        </p>
                                    ) : (
                                        <p className="text-xs text-gray-500 mt-2">
                                            Dekorativ/Schlicht: Volles Bild oder Verlauf; mit Pexels-Fotos wirkt es weniger
                                            textlastig. Ohne Zoom/Pan.
                                        </p>
                                    )}
                                </div>
                                <label className="flex items-start gap-3 cursor-pointer rounded-xl border border-[#3E3E3E] bg-[#2E2E2E] p-3">
                                    <input
                                        type="checkbox"
                                        className="mt-1 rounded border-[#3E3E3E] text-cyan-500 focus:ring-cyan-500/40"
                                        checked={lvUseStockImages}
                                        onChange={(e) => setLvUseStockImages(e.target.checked)}
                                    />
                                    <span>
                                        <span className="text-sm font-medium text-gray-200">Stock-Fotos (Pexels)</span>
                                        <span className="block text-xs text-gray-500 mt-0.5">
                                            Nur wenn der Server <code className="text-gray-400">PEXELS_API_KEY</code> gesetzt hat. Sonst werden Fotos automatisch übersprungen.
                                        </span>
                                    </span>
                                </label>
                                <label className="flex items-start gap-3 cursor-pointer rounded-xl border border-[#3E3E3E] bg-[#2E2E2E] p-3">
                                    <input
                                        type="checkbox"
                                        className="mt-1 rounded border-[#3E3E3E] text-cyan-500 focus:ring-cyan-500/40"
                                        checked={lvSlideMotion}
                                        onChange={(e) => setLvSlideMotion(e.target.checked)}
                                    />
                                    <span>
                                        <span className="text-sm font-medium text-gray-200">Leichte Kamerafahrt (Ken Burns)</span>
                                        <span className="block text-xs text-gray-500 mt-0.5">
                                            Sanfter Zoom pro Folie — wirkt lebendiger. Server:{" "}
                                            <code className="text-gray-400">LEARNING_VIDEO_KEN_BURNS=0</code> schaltet ab.
                                        </span>
                                    </span>
                                </label>
                                <label className="flex items-start gap-3 cursor-pointer rounded-xl border border-[#3E3E3E] bg-[#2E2E2E] p-3">
                                    <input
                                        type="checkbox"
                                        className="mt-1 rounded border-[#3E3E3E] text-cyan-500 focus:ring-cyan-500/40"
                                        checked={lvSlideCrossfade}
                                        onChange={(e) => setLvSlideCrossfade(e.target.checked)}
                                    />
                                    <span>
                                        <span className="text-sm font-medium text-gray-200">Weiche Übergänge (Crossfade)</span>
                                        <span className="block text-xs text-gray-500 mt-0.5">
                                            Überblendungen zwischen Folien (mehr CPU/RAM). Oder Server:{" "}
                                            <code className="text-gray-400">LEARNING_VIDEO_XFADE=1</code> als Standard.
                                        </span>
                                    </span>
                                </label>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Stimme</label>
                                    <div className="flex items-center gap-2">
                                        <select
                                            className="flex-1 bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-cyan-500/40 focus:border-cyan-500/50 outline-none transition-all appearance-none"
                                            value={lvTtsVoice}
                                            onChange={(e) => setLvTtsVoice(e.target.value)}
                                        >
                                            {OPENAI_TTS_VOICES.map((v) => (
                                                <option key={v} value={v}>
                                                    {v.charAt(0).toUpperCase() + v.slice(1)}
                                                </option>
                                            ))}
                                        </select>
                                        <button
                                            type="button"
                                            className="shrink-0 px-3 py-2.5 rounded-xl bg-[#363636] hover:bg-[#3E3E3E] border border-[#3E3E3E] text-gray-200 text-sm disabled:opacity-50"
                                            onClick={() => void playTtsVoicePreview(lvTtsVoice)}
                                            disabled={ttsPreviewLoadingVoice !== null}
                                            title="Stimme testen"
                                        >
                                            {ttsPreviewLoadingVoice === lvTtsVoice ? "..." : "Test"}
                                        </button>
                                    </div>
                                </div>
                                <FocusTopicsField
                                    value={lvFocus}
                                    onChange={setLvFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5, nur Wechselstrom — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-cyan-500/40"
                                    rowsClassName="h-20"
                                />
                                <div className="pt-2 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E] shrink-0">
                                <button
                                    type="button"
                                    onClick={() => setIsLearningVideoConfigOpen(false)}
                                    className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors"
                                >
                                    Abbrechen
                                </button>
                                <button
                                    type="button"
                                    onClick={() => void handleLearningVideoGenerate()}
                                    className="flex-1 py-2.5 bg-cyan-600 hover:bg-cyan-500 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <Video size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Smart Learning Config Modal */}
                {isSmartLearningConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200 max-h-[90vh] flex flex-col">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E] shrink-0">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-indigo-500/10 text-indigo-300">
                                        <Sparkles size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Smart Learning</h3>
                                        <p className="text-xs text-gray-400">Lernreise mit Kapiteln aus deinem Material</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsSmartLearningConfigOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-4 overflow-y-auto min-h-0">
                                {materialProfile?.subject_label ? (
                                    <div className="rounded-xl border border-indigo-500/25 bg-indigo-500/5 px-3 py-2.5">
                                        <p className="text-xs font-medium text-indigo-200">Erkannt aus dem Material: {materialProfile.subject_label}</p>
                                        <p className="text-[11px] text-gray-400 mt-1">{materialProfile.summary}</p>
                                    </div>
                                ) : null}
                                <FocusTopicsField
                                    value={smartLearningFocus}
                                    onChange={setSmartLearningFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5, Zweipole — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-[#5B9DFF]/50"
                                    rowsClassName="h-24"
                                />
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Prüfungsdatum (optional)</label>
                                    <input
                                        type="date"
                                        value={smartLearningExamDate}
                                        onChange={(e) => {
                                            const next = e.target.value;
                                            setSmartLearningExamDate(next);
                                            if (next) {
                                                const days = Math.ceil(
                                                    (new Date(next).getTime() - new Date().setHours(0, 0, 0, 0)) / 86400000
                                                );
                                                if (days <= 7) setSmartLearningScopeIntensity("exam_week");
                                            }
                                        }}
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-200 rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                    />
                                </div>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Stoffdichte</label>
                                    <div className="flex flex-wrap gap-2">
                                        {(
                                            [
                                                ["compact", "Kompakt"],
                                                ["standard", "Standard"],
                                                ["exam_week", "Prüfungswoche"],
                                            ] as const
                                        ).map(([k, label]) => (
                                            <button
                                                key={k}
                                                type="button"
                                                onClick={() => setSmartLearningScopeIntensity(k)}
                                                className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                    smartLearningScopeIntensity === k
                                                        ? "bg-indigo-500 text-white border-indigo-500"
                                                        : "border-[#3E3E3E] text-gray-300"
                                                }`}
                                            >
                                                {label}
                                            </button>
                                        ))}
                                    </div>
                                    <p className="text-[11px] text-gray-500 mt-1.5">
                                        Für 1 Prüfungswoche: dicht, viele Themen aus dem Material — nicht nur 3 kurze Kapitel.
                                    </p>
                                </div>
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Lerninhalt</label>
                                    <div className="flex flex-wrap gap-2">
                                        {(
                                            [
                                                ["auto", "Automatisch aus Material"],
                                                ["concepts", "Nur Lehrbuch"],
                                                ["flashcards", "Nur Karteikarten"],
                                                ["mix", "Lehrbuch + Karten"],
                                            ] as const
                                        ).map(([k, label]) => (
                                            <button
                                                key={k}
                                                type="button"
                                                onClick={() => setSmartLearningContentMode(k)}
                                                className={`px-3 py-1.5 rounded-lg text-xs border ${
                                                    smartLearningContentMode === k
                                                        ? "bg-indigo-500 text-white border-indigo-500"
                                                        : "border-[#3E3E3E] text-gray-300"
                                                }`}
                                            >
                                                {label}
                                            </button>
                                        ))}
                                    </div>
                                    <p className="text-[11px] text-gray-500 mt-1.5">
                                        Standard: aus dem Ordnerinhalt ableiten (z. B. Vokabelkarten bei Sprachmaterial). Danach Wissenstest.
                                    </p>
                                </div>
                                <div className="rounded-xl border border-indigo-500/30 bg-indigo-500/5 p-3 space-y-2.5">
                                    <label className="flex items-start gap-2 cursor-pointer">
                                        <input
                                            type="checkbox"
                                            checked={smartLearningStartDeepAfter}
                                            onChange={(e) => setSmartLearningStartDeepAfter(e.target.checked)}
                                            className="mt-1 rounded border-[#3E3E3E]"
                                        />
                                        <span>
                                            <span className="block text-sm font-medium text-white">Intensive Lernsession danach</span>
                                            <span className="block text-[11px] text-gray-400">
                                                Geführte Session mit echter Lernzeit (½–1½ Std) — nicht nur der kurze Lernpfad.
                                            </span>
                                        </span>
                                    </label>
                                    {smartLearningStartDeepAfter ? (
                                        <div className="flex flex-wrap gap-2 pl-6">
                                            {([30, 45, 60, 90] as const).map((m) => (
                                                <button
                                                    key={m}
                                                    type="button"
                                                    onClick={() => setSmartLearningDeepBudget(m)}
                                                    className={`px-2.5 py-1.5 rounded-lg text-xs border ${
                                                        smartLearningDeepBudget === m
                                                            ? "bg-indigo-500 text-white border-indigo-500"
                                                            : "border-[#3E3E3E] text-gray-300"
                                                    }`}
                                                >
                                                    {m === 30 ? "½ Std" : m === 45 ? "¾ Std" : m === 60 ? "1 Std" : "1½ Std"}
                                                </button>
                                            ))}
                                        </div>
                                    ) : null}
                                </div>
                                <p className="text-xs text-gray-500">
                                    Braucht PDF- oder YouTube-Material im Ordner. Intensive Sessions startest du auch jederzeit
                                    in der Smart-Learning-Übersicht unter „Intensive Lernsession“.
                                </p>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsSmartLearningConfigOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={() => void handleSmartLearningGenerate()}
                                    className="flex-1 py-2.5 bg-indigo-500 hover:bg-indigo-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <Sparkles size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Plan Config Modal */}
                {isPlanConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            {/* Header */}
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-blue-500/10 text-blue-400">
                                        <BrainCircuit size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Lernplan erstellen</h3>
                                        <p className="text-xs text-gray-400">Konfiguriere deinen persönlichen Lernplan</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsPlanConfigOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>

                            {/* Body */}
                            <div className="p-5 space-y-5 overflow-y-auto max-h-[70vh]">
                                {/* Learning Mode Toggle */}
                                <div>
                                    <label className="block text-xs font-medium text-gray-400 uppercase tracking-wider mb-2">Modus</label>
                                    <div className="flex gap-2 bg-[#2E2E2E] p-1 rounded-xl">
                                        <button
                                            onClick={() => setLearningMode('normal')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'normal' ? 'bg-[#5B9DFF] text-white' : 'text-gray-400 hover:text-white'}`}
                                        >
                                            <span>📝</span> Normaler Modus
                                        </button>
                                        <button
                                            onClick={() => setLearningMode('exercise')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'exercise' ? 'bg-amber-500 text-white' : 'text-gray-400 hover:text-white'}`}
                                            title="Perfekt wenn du Aufgaben oder Prüfungen hochgeladen hast"
                                        >
                                            <span>🎓</span> Konzepte lernen
                                        </button>
                                    </div>
                                    {learningMode === 'exercise' && (
                                        <p className="text-xs text-amber-400 mt-1.5 flex items-center gap-1"><span>💡</span> AI erklärt die Konzepte dahinter — nicht die Lösungen</p>
                                    )}
                                </div>

                                {/* Duration Mode Toggle */}
                                <div className="flex gap-2 bg-[#2E2E2E] p-1 rounded-xl">
                                    <button
                                        onClick={() => setPlanUseDate(false)}
                                        className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-2 ${!planUseDate ? 'bg-[#5B9DFF] text-white' : 'text-gray-400 hover:text-white'}`}
                                    >
                                        <Clock size={14} /> Anzahl Tage
                                    </button>
                                    <button
                                        onClick={() => setPlanUseDate(true)}
                                        className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-2 ${planUseDate ? 'bg-[#5B9DFF] text-white' : 'text-gray-400 hover:text-white'}`}
                                    >
                                        <Calendar size={14} /> Enddatum
                                    </button>
                                </div>

                                {/* Days OR End Date */}
                                {!planUseDate ? (
                                    <div>
                                        <label className="block text-sm font-medium text-gray-300 mb-2">
                                            Anzahl Lerntage
                                            <span className="ml-2 text-[#5B9DFF] font-bold">{planDays} Tage</span>
                                        </label>
                                        <input
                                            type="range"
                                            min={1} max={60} step={1}
                                            value={planDays}
                                            onChange={e => setPlanDays(Number(e.target.value))}
                                            className="w-full accent-[#5B9DFF]"
                                        />
                                        <div className="flex justify-between text-xs text-gray-500 mt-1">
                                            <span>1 Tag</span><span>30 Tage</span><span>60 Tage</span>
                                        </div>
                                    </div>
                                ) : (
                                    <div>
                                        <label className="block text-sm font-medium text-gray-300 mb-2">Prüfungsdatum</label>
                                        <input
                                            type="date"
                                            value={planEndDate}
                                            min={new Date().toISOString().split('T')[0]}
                                            onChange={e => setPlanEndDate(e.target.value)}
                                            className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all"
                                        />
                                        {planEndDate && (
                                            <p className="text-xs text-gray-400 mt-1.5">
                                                ≈ {Math.max(1, Math.ceil((new Date(planEndDate).getTime() - new Date().setHours(0, 0, 0, 0)) / 86400000))} Lerntage bis zur Prüfung
                                            </p>
                                        )}
                                    </div>
                                )}

                                {/* Hours per Day */}
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">
                                        Lernzeit pro Tag
                                        <span className="ml-2 text-[#5B9DFF] font-bold">{planHoursPerDay} Std.</span>
                                    </label>
                                    <input
                                        type="range"
                                        min={0.5} max={8} step={0.5}
                                        value={planHoursPerDay}
                                        onChange={e => setPlanHoursPerDay(Number(e.target.value))}
                                        className="w-full accent-[#5B9DFF]"
                                    />
                                    <div className="flex justify-between text-xs text-gray-500 mt-1">
                                        <span>30 Min</span><span>4 Std</span><span>8 Std</span>
                                    </div>
                                </div>

                                {/* Target Grade Slider */}
                                <div className="bg-[#363636]/50 p-4 rounded-xl border border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-200 mb-2 flex justify-between items-center">
                                        <span>Ziel-Note (Punkte)</span>
                                        <div className="flex items-center gap-2">
                                            <span className={`text-lg font-bold ${targetGrade >= 13 ? 'text-green-400' : targetGrade >= 10 ? 'text-blue-400' : targetGrade >= 5 ? 'text-yellow-400' : 'text-red-400'}`}>
                                                {targetGrade}
                                            </span>
                                            <span className="text-xs text-gray-500">Pkt.</span>
                                        </div>
                                    </label>
                                    <input
                                        type="range"
                                        min={1} max={15} step={1}
                                        value={targetGrade}
                                        onChange={e => handleTargetGradeChange(Number(e.target.value))}
                                        className={`w-full ${targetGrade >= 13 ? 'accent-green-500' : targetGrade >= 10 ? 'accent-blue-500' : targetGrade >= 5 ? 'accent-yellow-500' : 'accent-red-500'}`}
                                    />
                                    <div className="flex justify-between text-xs text-gray-500 mt-2">
                                        <span>Ausreichend (5)</span>
                                        <span>Gut (10)</span>
                                        <span>Sehr Gut (15)</span>
                                    </div>
                                    <p className="text-xs text-gray-400 mt-3 flex items-start gap-1.5 leading-relaxed">
                                        <span className="text-[#5B9DFF] mt-0.5"><BrainCircuit size={12} /></span>
                                        Die Lernzeit wird basierend auf deiner Zielnote automatisch empfohlen, kann aber unten noch manuell angepasst werden.
                                    </p>
                                </div>

                                <FocusTopicsField
                                    value={planFocus}
                                    onChange={setPlanFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5, Zweipole — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF]"
                                    rowsClassName="h-24"
                                />

                                {/* Active Study Days */}
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Aktive Lerntage</label>
                                    <div className="flex justify-between gap-1 sm:gap-2">
                                        {['Mo', 'Di', 'Mi', 'Do', 'Fr', 'Sa', 'So'].map((day, idx) => {
                                            const isActive = planActiveDays.includes(idx);
                                            return (
                                                <button
                                                    key={idx}
                                                    onClick={() => {
                                                        setPlanActiveDays(prev =>
                                                            isActive
                                                                ? prev.filter(d => d !== idx)
                                                                : [...prev, idx].sort()
                                                        );
                                                    }}
                                                    className={`w-10 h-10 rounded-full flex items-center justify-center text-sm font-medium transition-all ${isActive
                                                        ? 'bg-blue-500 text-white shadow-lg shadow-[#5B9DFF]/20'
                                                        : 'bg-[#2E2E2E] border border-[#4A4A4A] text-gray-400 hover:border-blue-500/50 hover:text-gray-300'
                                                        }`}
                                                >
                                                    {day}
                                                </button>
                                            );
                                        })}
                                    </div>
                                    {planActiveDays.length === 0 && (
                                        <p className="text-red-400 text-xs mt-2">Bitte mindestens einen Lerntag auswählen</p>
                                    )}
                                </div>

                                {/* Summary */}
                                <div className="bg-[#2E2E2E] rounded-xl p-4 border border-[#3E3E3E]">
                                    <div className="flex items-center gap-2 text-sm text-gray-300">
                                        <BookOpen size={14} className="text-blue-400" />
                                        <span>
                                            {planUseDate && planEndDate
                                                ? `${Math.max(1, Math.ceil((new Date(planEndDate).getTime() - new Date().setHours(0, 0, 0, 0)) / 86400000))} Tage`
                                                : `${planDays} Tage`
                                            } × {planHoursPerDay} Std.
                                            = <strong className="text-white">
                                                {((planUseDate && planEndDate
                                                    ? Math.max(1, Math.ceil((new Date(planEndDate).getTime() - new Date().setHours(0, 0, 0, 0)) / 86400000))
                                                    : planDays) * planHoursPerDay).toFixed(1)} Std. gesamt
                                            </strong>
                                        </span>
                                    </div>
                                </div>
                                {/* Model Preference */}
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                    <p className="text-xs text-gray-500 mt-2">Gemini 3.7 Flash verbraucht weniger Tokens als Claude oder GPT.</p>
                                </div>
                            </div>

                            {/* Footer */}
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsPlanConfigOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={handlePlanGenerate}
                                    disabled={planUseDate && !planEndDate}
                                    className="flex-1 py-2.5 bg-blue-500 hover:bg-blue-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2 disabled:opacity-50"
                                >
                                    <BrainCircuit size={16} />
                                    Lernplan generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Summary Config Modal */}
                {isSummaryConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            {/* Header */}
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-blue-500/10 text-blue-400">
                                        <FileOutput size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Zusammenfassung erstellen</h3>
                                        <p className="text-xs text-gray-400">Wie detailliert soll der Text sein?</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsSummaryConfigOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>

                            {/* Body */}
                            <div className="p-5 space-y-5">
                                {/* Learning Mode Toggle */}
                                <div>
                                    <label className="block text-xs font-medium text-gray-400 uppercase tracking-wider mb-2">Modus</label>
                                    <div className="flex gap-2 bg-[#2E2E2E] p-1 rounded-xl">
                                        <button
                                            onClick={() => setLearningMode('normal')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'normal' ? 'bg-[#5B9DFF] text-white' : 'text-gray-400 hover:text-white'}`}
                                        >
                                            <span>📝</span> Normaler Modus
                                        </button>
                                        <button
                                            onClick={() => setLearningMode('exercise')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'exercise' ? 'bg-amber-500 text-white' : 'text-gray-400 hover:text-white'}`}
                                            title="Perfekt wenn du Aufgaben oder Prüfungen hochgeladen hast"
                                        >
                                            <span>🎓</span> Konzepte lernen
                                        </button>
                                    </div>
                                    {learningMode === 'exercise' && (
                                        <p className="text-xs text-amber-400 mt-1.5"><span>💡</span> AI erklärt die Konzepte dahinter — nicht die Lösungen</p>
                                    )}
                                </div>

                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-3">Detailgrad wählen</label>
                                    <div className="grid grid-cols-1 gap-3">
                                        {['Kurz', 'Normal', 'Ausführlich'].map((level) => (
                                            <button
                                                key={level}
                                                onClick={() => setSummaryDetailLevel(level)}
                                                className={`flex items-center justify-between p-4 rounded-xl border transition-all ${summaryDetailLevel === level
                                                    ? 'bg-blue-500/10 border-blue-500/50 text-blue-400'
                                                    : 'bg-[#2E2E2E] border-[#3E3E3E] text-gray-400 hover:border-[#4A4A4A] hover:text-gray-300'}`}
                                            >
                                                <span className="font-medium">{level}</span>
                                                {summaryDetailLevel === level && <div className="w-2 h-2 rounded-full bg-blue-500"></div>}
                                            </button>
                                        ))}
                                    </div>
                                    <p className="text-xs text-gray-500 mt-4 text-center">
                                        {summaryDetailLevel === 'Kurz' && 'Perfekt für einen schnellen Überblick vor der Prüfung.'}
                                        {summaryDetailLevel === 'Normal' && 'Ausgewogene Erklärung aller wesentlichen Konzepte.'}
                                        {summaryDetailLevel === 'Ausführlich' && 'Sehr tiefe Erklärung fast aller Details im Material.'}
                                    </p>
                                </div>
                                <FocusTopicsField
                                    value={summaryFocus}
                                    onChange={setSummaryFocus}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5, nur Zweipole — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-blue-500/40"
                                    rowsClassName="h-20"
                                />
                                {/* Model Preference */}
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>

                            {/* Footer */}
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsSummaryConfigOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={handleSummaryGenerate}
                                    className="flex-1 py-2.5 bg-blue-500 hover:bg-blue-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <FileOutput size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Elaboration (Ausarbeitung) Config Modal */}
                {isElaborationConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            {/* Header */}
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-orange-500/10 text-orange-400">
                                        <FileText size={20} />
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Ausarbeitung erstellen</h3>
                                        <p className="text-xs text-gray-400">Konfiguriere deinen Text</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsElaborationConfigOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>

                            {/* Body */}
                            <div className="p-5 space-y-5">
                                <div>
                                    <label className="block text-sm font-medium text-gray-300 mb-3">Länge / Detailgrad</label>
                                    <div className="grid grid-cols-1 gap-3">
                                        {['Kurz', 'Normal', 'Ausführlich'].map((level) => (
                                            <button
                                                key={level}
                                                onClick={() => setElaborationDetailLevel(level)}
                                                className={`flex items-center justify-between p-4 rounded-xl border transition-all ${elaborationDetailLevel === level
                                                    ? 'bg-orange-500/10 border-orange-500/50 text-orange-400'
                                                    : 'bg-[#2E2E2E] border-[#3E3E3E] text-gray-400 hover:border-[#4A4A4A] hover:text-gray-300'}`}
                                            >
                                                <span className="font-medium">{level}</span>
                                                {elaborationDetailLevel === level && <div className="w-2 h-2 rounded-full bg-orange-500"></div>}
                                            </button>
                                        ))}
                                    </div>
                                </div>

                                <FocusTopicsField
                                    value={elaborationRules}
                                    onChange={setElaborationRules}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5, Zweipole, Kirchhoff — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-orange-500/50 focus:border-orange-500"
                                    rowsClassName="h-24"
                                />
                                {/* Model Preference */}
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>

                            {/* Footer */}
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsElaborationConfigOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={handleElaborationGenerate}
                                    className="flex-1 py-2.5 bg-orange-500 hover:bg-orange-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <FileText size={16} />
                                    Generieren
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Repetition (Wiederholung) Config Modal */}
                {isRepetitionConfigOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            {/* Header */}
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-teal-500/10 text-teal-400">
                                        <svg xmlns="http://www.w3.org/2000/svg" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="m17 2 4 4-4 4" /><path d="M3 11v-1a4 4 0 0 1 4-4h14" /><path d="m7 22-4-4 4-4" /><path d="M21 13v1a4 4 0 0 1-4 4H3" /></svg>
                                    </div>
                                    <div>
                                        <h3 className="text-lg font-semibold text-white">Wiederholung erstellen</h3>
                                        <p className="text-xs text-gray-400">Ausführliche Prüfungs- oder Themenwiederholung</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsRepetitionConfigOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>

                            {/* Body */}
                            <div className="p-5 space-y-4">
                                {/* Learning Mode Toggle */}
                                <div>
                                    <label className="block text-xs font-medium text-gray-400 uppercase tracking-wider mb-2">Modus</label>
                                    <div className="flex gap-2 bg-[#2E2E2E] p-1 rounded-xl">
                                        <button
                                            onClick={() => setLearningMode('normal')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'normal' ? 'bg-[#5B9DFF] text-white' : 'text-gray-400 hover:text-white'}`}
                                        >
                                            <span>📝</span> Normaler Modus
                                        </button>
                                        <button
                                            onClick={() => setLearningMode('exercise')}
                                            className={`flex-1 py-2 px-3 rounded-lg text-sm font-medium transition-all flex items-center justify-center gap-1.5 ${learningMode === 'exercise' ? 'bg-amber-500 text-white' : 'text-gray-400 hover:text-white'}`}
                                            title="Perfekt wenn du Aufgaben oder Prüfungen hochgeladen hast"
                                        >
                                            <span>🎓</span> Konzepte lernen
                                        </button>
                                    </div>
                                    {learningMode === 'exercise' && (
                                        <p className="text-xs text-amber-400 mt-1.5"><span>💡</span> Fokus auf Konzepte und Lösungsmethoden — trotzdem alle Aufgabenbereiche aus dem Material abdecken</p>
                                    )}
                                    {learningMode === 'normal' && (
                                        <p className="text-xs text-gray-500 mt-1.5"><span>💡</span> Ohne Schwerpunkte: die KI geht die gesamte Prüfung bzw. alle Aufgaben der Reihe nach durch (Musterlösungsniveau).</p>
                                    )}
                                </div>

                                <FocusTopicsField
                                    value={repetitionRules}
                                    onChange={setRepetitionRules}
                                    attachments={focusTopicFiles}
                                    onAttachmentsChange={setFocusTopicFiles}
                                    onUploadFiles={uploadFocusTopicFiles}
                                    uploading={focusTopicUploading}
                                    placeholder="z.B. Kapitel 3–5 oder nur Vektorrechnung — oder PDF/Bild mit Prüfungsthemen"
                                    accentClassName="focus:ring-2 focus:ring-teal-500/50 focus:border-teal-500"
                                    rowsClassName="h-28"
                                />

                                <p className="text-xs text-gray-500 mt-3 flex items-center gap-1.5 mb-4">
                                    <HelpCircle size={14} /> Tipp: Nutze Active Recall, um dir Wissen nachhaltig einzuprägen.
                                </p>

                                {/* Model Preference */}
                                <div className="pt-4 border-t border-[#3E3E3E]">
                                    <label className="block text-sm font-medium text-gray-300 mb-2">Bevorzugtes AI-Modell (Optional)</label>
                                    <select
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-gray-300 rounded-xl px-4 py-2.5 focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] outline-none transition-all appearance-none"
                                        value={aiModelPreference}
                                        onChange={(e) => setAiModelPreference(e.target.value)}
                                    >
                                        <AiModelOptions current={aiModelPreference} />
                                    </select>
                                </div>
                            </div>

                            {/* Footer */}
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsRepetitionConfigOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={handleRepetitionGenerate}
                                    className="flex-1 py-2.5 bg-teal-500 hover:bg-teal-600 text-white rounded-xl text-sm font-semibold transition-colors flex items-center justify-center gap-2"
                                >
                                    <svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="m17 2 4 4-4 4" /><path d="M3 11v-1a4 4 0 0 1 4-4h14" /><path d="m7 22-4-4 4-4" /><path d="M21 13v1a4 4 0 0 1-4 4H3" /></svg>
                                    Los geht&apos;s
                                </button>
                            </div>
                        </div>
                    </div >
                )
                }

                {/* Task Help Overlay */}
                {isTaskHelpOpen && (
                    <div className="fixed inset-0 z-[110] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4 animate-in fade-in duration-200">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-lg shadow-2xl flex flex-col max-h-[85vh]">
                            {/* Header */}
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E] shrink-0">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-blue-500/10 text-blue-400">
                                        <BrainCircuit size={20} />
                                    </div>
                                    <div className="max-w-[300px] overflow-hidden">
                                        <h3 className="text-lg font-semibold text-white truncate" title={activeTaskTitle}>{activeTaskTitle}</h3>
                                        <p className="text-xs text-blue-400 font-medium">KI-Lernassistenz</p>
                                    </div>
                                </div>
                                <button onClick={() => setIsTaskHelpOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg transition-colors">
                                    <X size={18} />
                                </button>
                            </div>

                            {/* Body */}
                            <div className="p-6 overflow-y-auto">
                                {isTaskHelpLoading ? (
                                    <div className="flex flex-col items-center justify-center py-12 text-center">
                                        <div className="w-12 h-12 border-4 border-[#3E3E3E] border-t-[#5B9DFF] rounded-full animate-spin mb-4"></div>
                                        <p className="text-gray-300 font-medium">Analysiere Ordner-Inhalte...</p>
                                        <p className="text-sm text-gray-500 mt-2">Ich überlege, was du genau tun sollst.</p>
                                    </div>
                                ) : (
                                    <div className="prose prose-invert prose-blue max-w-none prose-sm sm:prose-base">
                                        <ReactMarkdown remarkPlugins={[remarkGfm]}>
                                            {taskHelpContent}
                                        </ReactMarkdown>
                                    </div>
                                )}
                            </div>

                            {/* Footer */}
                            {!isTaskHelpLoading && (
                                <div className="p-5 border-t border-[#3E3E3E] shrink-0 bg-[#2E2E2E] rounded-b-2xl">
                                    <button
                                        onClick={() => setIsTaskHelpOpen(false)}
                                        className="w-full py-2.5 bg-[#363636] hover:bg-[#4A4A4A] text-white rounded-xl font-medium transition-colors"
                                    >
                                        Verstanden!
                                    </button>
                                </div>
                            )}
                        </div>
                    </div>
                )}

                {/* Fullscreen Flashcard Modal */}
                {fullscreenCard && (
                    <div className="fixed inset-0 z-[120] flex items-center justify-center bg-black/90 backdrop-blur-md p-4 animate-in fade-in duration-200">
                        <button
                            onClick={() => setFullscreenCard(null)}
                            className="absolute top-6 right-6 text-gray-400 hover:text-white p-3 hover:bg-[#363636] rounded-full transition-colors z-10"
                        >
                            <X size={24} />
                        </button>

                        <div className="w-full max-w-4xl h-[70vh] [perspective:1500px] cursor-pointer" onClick={() => setIsFullscreenCardFlipped(!isFullscreenCardFlipped)}>
                            <div className={`w-full h-full transition-all duration-700 [transform-style:preserve-3d] relative rounded-3xl shadow-2xl border border-[#4A4A4A] ${isFullscreenCardFlipped ? '[transform:rotateY(180deg)]' : ''}`}>
                                {/* Front Face */}
                                <div className="absolute inset-0 h-full w-full rounded-3xl [backface-visibility:hidden] bg-[#2E2E2E] flex flex-col items-center justify-center p-12 text-center text-white font-medium text-2xl md:text-4xl leading-relaxed break-words whitespace-pre-wrap overflow-y-auto custom-scrollbar">
                                    {fullscreenCard.front}
                                    <div className="absolute bottom-6 text-sm text-gray-500 flex items-center gap-2"><svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><path d="m17 2 4 4-4 4" /><path d="M3 11v-1a4 4 0 0 1 4-4h14" /><path d="m7 22-4-4 4-4" /><path d="M21 13v1a4 4 0 0 1-4 4H3" /></svg> Klick zum Drehen</div>
                                </div>

                                {/* Back Face */}
                                <div className="absolute inset-0 h-full w-full rounded-3xl [backface-visibility:hidden] [transform:rotateY(180deg)] bg-[#202020] flex flex-col items-center justify-center p-12 text-center text-gray-300 text-2xl md:text-4xl leading-relaxed break-words whitespace-pre-wrap overflow-y-auto custom-scrollbar">
                                    {fullscreenCard.back}
                                </div>
                            </div>
                        </div>
                    </div>
                )}

                {/* Edit Flashcard Modal */}
                {isEditFlashcardOpen && selectedFile?.type === 'flashcards' && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-2xl shadow-2xl">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-white font-semibold">Karte bearbeiten</h3>
                                <button
                                    onClick={() => setIsEditFlashcardOpen(false)}
                                    className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg"
                                >
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-4">
                                <div>
                                    <label className="block text-xs text-gray-400 mb-2">Vorderseite</label>
                                    <textarea
                                        value={editFlashcardFront}
                                        onChange={(e) => setEditFlashcardFront(e.target.value)}
                                        rows={4}
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                    />
                                </div>
                                <div>
                                    <label className="block text-xs text-gray-400 mb-2">Rückseite</label>
                                    <textarea
                                        value={editFlashcardBack}
                                        onChange={(e) => setEditFlashcardBack(e.target.value)}
                                        rows={6}
                                        className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                    />
                                </div>
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button
                                    onClick={() => setIsEditFlashcardOpen(false)}
                                    className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors"
                                >
                                    Abbrechen
                                </button>
                                <button
                                    disabled={editFlashcardIndex === null || isSavingFlashcards}
                                    onClick={async () => {
                                        if (!selectedFile || editFlashcardIndex === null) return;
                                        try {
                                            setIsSavingFlashcards(true);
                                            const cards = normalizeFlashcards(selectedFile.content);
                                            cards[editFlashcardIndex] = {
                                                front: editFlashcardFront.trim(),
                                                back: editFlashcardBack.trim(),
                                            };
                                            await saveFlashcardsForFile(selectedFile, cards);
                                            setIsEditFlashcardOpen(false);
                                            showToast("Karte gespeichert.", "success");
                                        } catch (error: any) {
                                            showToast(error?.message || "Fehler beim Speichern der Karte.");
                                        } finally {
                                            setIsSavingFlashcards(false);
                                        }
                                    }}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold transition-colors disabled:opacity-50"
                                >
                                    {isSavingFlashcards ? <Loader2 size={16} className="animate-spin mx-auto" /> : "Speichern"}
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Share Overlay (entry) */}
                {isShareOverlayOpen && shareFile && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div>
                                    <h3 className="text-base font-semibold text-white">Datei teilen</h3>
                                    <p className="text-xs text-gray-400 mt-1 truncate">{shareFile.name}</p>
                                </div>
                                <button onClick={() => setIsShareOverlayOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-3">
                                <button
                                    onClick={() => {
                                        setIsShareByUsernameOpen(true);
                                        setIsShareOverlayOpen(false);
                                    }}
                                    className="w-full flex items-center gap-3 px-4 py-3 rounded-xl bg-[#2E2E2E] border border-[#3E3E3E] hover:bg-[#363636] text-left"
                                >
                                    <Send size={16} className="text-[#5B9DFF]" />
                                    <span className="text-sm text-white">Per Username teilen</span>
                                </button>
                                <button
                                    onClick={() => {
                                        setIsShareLinkCreateOpen(true);
                                        setGeneratedShareLink("");
                                        setIsShareOverlayOpen(false);
                                    }}
                                    className="w-full flex items-center gap-3 px-4 py-3 rounded-xl bg-[#2E2E2E] border border-[#3E3E3E] hover:bg-[#363636] text-left"
                                >
                                    <Link2 size={16} className="text-[#5B9DFF]" />
                                    <span className="text-sm text-white">Share-Link erstellen</span>
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Username Share Overlay */}
                {isShareByUsernameOpen && shareFile && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Per Username teilen</h3>
                                <button onClick={() => setIsShareByUsernameOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-3">
                                <input
                                    type="text"
                                    placeholder="Empfänger-Username"
                                    value={shareTargetUsername}
                                    onChange={(e) => setShareTargetUsername(e.target.value)}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                                <textarea
                                    placeholder="Nachricht (optional)"
                                    value={shareMessage}
                                    onChange={(e) => setShareMessage(e.target.value)}
                                    className="w-full min-h-[90px] bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsShareByUsernameOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={() => void submitShareByUsername()}
                                    disabled={!shareTargetUsername.trim() || isShareActionBusy}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold disabled:opacity-50"
                                >
                                    {isShareActionBusy ? <Loader2 size={16} className="animate-spin mx-auto" /> : "Senden"}
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Share Link Create Overlay */}
                {isShareLinkCreateOpen && shareFile && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Share-Link erstellen</h3>
                                <button onClick={() => setIsShareLinkCreateOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 space-y-3">
                                <label className="block text-xs text-gray-400">Gültigkeit (Tage, 1-30)</label>
                                <input
                                    type="number"
                                    min={1}
                                    max={30}
                                    value={shareExpiresDays}
                                    onChange={(e) => setShareExpiresDays(Number.parseInt(e.target.value || "7", 10))}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                                <label className="block text-xs text-gray-400">Maximale Nutzungen (1-100)</label>
                                <input
                                    type="number"
                                    min={1}
                                    max={100}
                                    value={shareMaxUses}
                                    onChange={(e) => setShareMaxUses(Number.parseInt(e.target.value || "1", 10))}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                                {generatedShareLink && (
                                    <div className="bg-[#2E2E2E] border border-[#3E3E3E] rounded-xl p-3">
                                        <p className="text-xs text-gray-400 mb-1">Erstellter Link</p>
                                        <p className="text-sm text-[#b8b5ff] break-all">{generatedShareLink}</p>
                                    </div>
                                )}
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsShareLinkCreateOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium">
                                    Schließen
                                </button>
                                <button
                                    onClick={() => void submitCreateShareLink()}
                                    disabled={isShareActionBusy}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold disabled:opacity-50"
                                >
                                    {isShareActionBusy ? <Loader2 size={16} className="animate-spin mx-auto" /> : "Erstellen"}
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Import Link Overlay */}
                {isShareLinkImportOpen && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-md shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Link eingeben</h3>
                                <button onClick={() => setIsShareLinkImportOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5">
                                <input
                                    type="text"
                                    placeholder="Share-Link oder Token"
                                    value={importShareLinkValue}
                                    onChange={(e) => setImportShareLinkValue(e.target.value)}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsShareLinkImportOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={() => void submitImportByLink()}
                                    disabled={!importShareLinkValue.trim() || isShareActionBusy}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold disabled:opacity-50"
                                >
                                    {isShareActionBusy ? <Loader2 size={16} className="animate-spin mx-auto" /> : "Importieren"}
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Incoming Requests Overlay */}
                {isShareRequestsOpen && (
                    <div className="fixed inset-0 z-[130] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-2xl shadow-2xl animate-in fade-in zoom-in duration-200 overflow-hidden">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Eingehende Share-Requests</h3>
                                <button onClick={() => setIsShareRequestsOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5 max-h-[420px] overflow-y-auto custom-scrollbar space-y-2">
                                {incomingShareRequests.length === 0 ? (
                                    <p className="text-sm text-gray-400">Keine offenen Requests.</p>
                                ) : (
                                    incomingShareRequests.map((req) => (
                                        <div key={req.id} className="bg-[#2E2E2E] border border-[#3E3E3E] rounded-xl p-3 flex items-center justify-between gap-3">
                                            <div className="min-w-0">
                                                <p className="text-sm text-white truncate">
                                                    <span className="text-[#b8b5ff]">{req.sender_username}</span> teilt <span className="font-medium">{req.file?.name || req.file_id}</span>
                                                </p>
                                                <p className="text-xs text-gray-500">{req.file?.type || "file"}</p>
                                            </div>
                                            <button
                                                onClick={() => void acceptIncomingShare(req.id)}
                                                disabled={isShareActionBusy}
                                                className="shrink-0 px-3 py-2 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-lg text-xs font-semibold disabled:opacity-50"
                                            >
                                                {isShareActionBusy ? <Loader2 size={14} className="animate-spin" /> : "Annehmen"}
                                            </button>
                                        </div>
                                    ))
                                )}
                            </div>
                        </div>
                    </div>
                )}

                {/* Rename File Modal */}
                {isRenameFileOpen && fileToRename && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-sm shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-[#5B9DFF]/10 text-[#5B9DFF]">
                                        <Edit size={18} />
                                    </div>
                                    <h3 className="text-base font-semibold text-white">Datei umbenennen</h3>
                                </div>
                                <button onClick={() => { setIsRenameFileOpen(false); setFileToRename(null); }} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5">
                                <input
                                    type="text"
                                    placeholder="Neuer Name..."
                                    value={renameFileValue}
                                    onChange={(e) => setRenameFileValue(e.target.value)}
                                    onKeyDown={(e) => { if (e.key === 'Enter') document.getElementById('rename-file-btn')?.click(); }}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] transition-all text-sm placeholder:text-gray-600"
                                    autoFocus
                                />
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => { setIsRenameFileOpen(false); setFileToRename(null); }} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    id="rename-file-btn"
                                    disabled={!renameFileValue.trim() || isRenamingFile || renameFileValue === fileToRename.name}
                                    onClick={() => void handleRenameFile()}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold transition-colors disabled:opacity-50"
                                >
                                    {isRenamingFile ? <Loader2 size={16} className="animate-spin mx-auto" /> : "Speichern"}
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Create Subfolder Modal */}
                {isCreateSubfolderOpen && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/80 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-sm shadow-2xl animate-in fade-in zoom-in duration-200">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <div className="flex items-center gap-3">
                                    <div className="p-2 rounded-xl bg-[#5B9DFF]/10 text-[#5B9DFF]">
                                        <svg xmlns="http://www.w3.org/2000/svg" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z" /></svg>
                                    </div>
                                    <h3 className="text-base font-semibold text-white">Unterordner erstellen</h3>
                                </div>
                                <button onClick={() => setIsCreateSubfolderOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5">
                                <input
                                    type="text"
                                    placeholder="Name des Unterordners..."
                                    value={newSubfolderName}
                                    onChange={(e) => setNewSubfolderName(e.target.value)}
                                    onKeyDown={(e) => { if (e.key === 'Enter') document.getElementById('create-subfolder-btn')?.click(); }}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50 focus:border-[#5B9DFF] transition-all text-sm placeholder:text-gray-600"
                                    autoFocus
                                />
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsCreateSubfolderOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium transition-colors">
                                    Abbrechen
                                </button>
                                <button
                                    id="create-subfolder-btn"
                                    disabled={!newSubfolderName.trim()}
                                    onClick={async () => {
                                        if (!newSubfolderName.trim()) return;
                                        const username = localStorage.getItem('username');
                                        const sid = localStorage.getItem('session_id') || '';
                                        const res = await fetch(`${API_BASE}/folders/${folderId}/subfolders?session_id=${encodeURIComponent(sid)}`, {
                                            method: 'POST',
                                            headers: { 'Content-Type': 'application/json', 'X-Session-Id': sid },
                                            body: JSON.stringify({ name: newSubfolderName.trim(), username })
                                        });
                                        if (res.ok) {
                                            const data = await res.json().catch(() => ({}));
                                            const created = data?.subfolder;
                                            if (created?.id) {
                                                setSubfolders((prev) => [{ ...created, file_count: created.file_count ?? 0 }, ...prev.filter((sf) => sf.id !== created.id)]);
                                            } else {
                                                void fetchFiles();
                                            }
                                            setNewSubfolderName('');
                                            setIsCreateSubfolderOpen(false);
                                            notifyFoldersChanged();
                                        } else {
                                            showToast('Fehler beim Erstellen des Unterordners.');
                                        }
                                    }}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold transition-colors disabled:opacity-50"
                                >
                                    Erstellen
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {isRenameSubfolderOpen && subfolderToRename && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/70 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-sm shadow-2xl">
                            <div className="flex justify-between items-center p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Unterordner umbenennen</h3>
                                <button onClick={() => setIsRenameSubfolderOpen(false)} className="text-gray-400 hover:text-white p-2 hover:bg-[#363636] rounded-lg">
                                    <X size={18} />
                                </button>
                            </div>
                            <div className="p-5">
                                <input
                                    type="text"
                                    value={renameSubfolderValue}
                                    onChange={(e) => setRenameSubfolderValue(e.target.value)}
                                    onKeyDown={(e) => { if (e.key === "Enter") void submitRenameSubfolder(); }}
                                    className="w-full bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-2.5 outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                    autoFocus
                                />
                            </div>
                            <div className="flex gap-3 p-5 border-t border-[#3E3E3E]">
                                <button onClick={() => setIsRenameSubfolderOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium">
                                    Abbrechen
                                </button>
                                <button
                                    onClick={() => void submitRenameSubfolder()}
                                    disabled={!renameSubfolderValue.trim()}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold disabled:opacity-50"
                                >
                                    Speichern
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {isDeleteSubfolderOpen && subfolderToDelete && (
                    <div className="fixed inset-0 z-[1000] flex items-center justify-center bg-black/70 backdrop-blur-sm p-4">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-2xl w-full max-w-sm shadow-2xl">
                            <div className="p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-base font-semibold text-white">Unterordner löschen?</h3>
                                <p className="text-sm text-gray-400 mt-1">"{subfolderToDelete.name}" inklusive Inhalt wird gelöscht.</p>
                            </div>
                            <div className="flex gap-3 p-5">
                                <button onClick={() => setIsDeleteSubfolderOpen(false)} className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium">
                                    Abbrechen
                                </button>
                                <button onClick={() => void submitDeleteSubfolder()} className="flex-1 py-2.5 bg-red-600 hover:bg-red-500 text-white rounded-xl text-sm font-semibold">
                                    Löschen
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {isRefineModalOpen && fileToRefine && (
                    <div className="fixed inset-0 z-[120] bg-black/70 backdrop-blur-sm flex items-center justify-center p-4">
                        <div className="w-full max-w-2xl bg-[#202020] border border-[#3E3E3E] rounded-2xl shadow-2xl overflow-hidden">
                            <div className="p-5 border-b border-[#3E3E3E]">
                                <h3 className="text-lg font-semibold text-white">{getRefineModalCopy(fileToRefine.type).title}</h3>
                                <p className="text-xs text-gray-400 mt-1">{fileToRefine.name}</p>
                            </div>
                            <div className="p-5 space-y-4">
                                <textarea
                                    value={refinePrompt}
                                    onChange={(e) => setRefinePrompt(e.target.value)}
                                    placeholder={getRefineModalCopy(fileToRefine.type).placeholder}
                                    className="w-full min-h-[140px] bg-[#2E2E2E] border border-[#3E3E3E] text-white rounded-xl px-4 py-3 text-sm outline-none focus:ring-2 focus:ring-[#5B9DFF]/50"
                                />
                                <div className="flex flex-wrap gap-2">
                                    <button
                                        type="button"
                                        onClick={() => setRefineSaveMode('new_file')}
                                        className={`px-3 py-1.5 rounded-lg text-xs border ${refineSaveMode === 'new_file' ? 'bg-[#5B9DFF] text-white border-[#5B9DFF]' : 'border-[#3E3E3E] text-gray-300 hover:bg-[#363636]'}`}
                                    >
                                        Als neue Datei speichern
                                    </button>
                                    <button
                                        type="button"
                                        onClick={() => setRefineSaveMode('replace')}
                                        className={`px-3 py-1.5 rounded-lg text-xs border ${refineSaveMode === 'replace' ? 'bg-amber-600 text-white border-amber-500' : 'border-[#3E3E3E] text-gray-300 hover:bg-[#363636]'}`}
                                    >
                                        Bestehende Datei überschreiben
                                    </button>
                                </div>
                            </div>
                            <div className="p-5 border-t border-[#3E3E3E] flex gap-3">
                                <button
                                    onClick={() => {
                                        setIsRefineModalOpen(false);
                                        setFileToRefine(null);
                                        setRefinePrompt('');
                                    }}
                                    className="flex-1 py-2.5 bg-[#2E2E2E] hover:bg-[#363636] text-gray-300 rounded-xl text-sm font-medium"
                                >
                                    Abbrechen
                                </button>
                                <button
                                    onClick={submitRefineFile}
                                    disabled={!refinePrompt.trim() || isRefining}
                                    className="flex-1 py-2.5 bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-xl text-sm font-semibold disabled:opacity-50 flex items-center justify-center gap-2"
                                >
                                    {isRefining ? <Loader2 size={15} className="animate-spin" /> : null}
                                    Anpassung starten
                                </button>
                            </div>
                        </div>
                    </div>
                )}

                {/* Global Chat Bubble */}
                {/* KI-Aufgaben: parallel laufende Generierungen + zuletzt fertig */}
                <AnimatePresence>
                    {(isGenerating.length > 0 || completedAiJobs.length > 0 || isProcessing) && (
                        <motion.div
                            initial={{ opacity: 0, y: 16 }}
                            animate={{ opacity: 1, y: 0 }}
                            exit={{ opacity: 0, y: 16 }}
                            className={OVERLAY_FOLDER_KI_PANEL}
                        >
                            <button
                                type="button"
                                onClick={() => setAiJobsPanelExpanded((e) => !e)}
                                className="flex items-center justify-between gap-2 px-3 py-2.5 bg-[#2E2E2E] border-b border-[#3E3E3E] text-left w-full hover:bg-[#363636] transition-colors"
                            >
                                <span className="flex items-center gap-2 text-sm font-semibold text-white">
                                    <ListTodo size={16} className="text-[#5B9DFF] shrink-0" />
                                    KI &amp; Verarbeitung
                                    <span className="text-xs font-normal text-gray-400">
                                        ({isGenerating.length + (isProcessing ? 1 : 0)} aktiv
                                        {completedAiJobs.length > 0 ? ` · ${completedAiJobs.length} fertig` : ''})
                                    </span>
                                </span>
                                {aiJobsPanelExpanded ? <ChevronUp size={18} className="text-gray-400 shrink-0" /> : <ChevronDown size={18} className="text-gray-400 shrink-0" />}
                            </button>
                            {aiJobsPanelExpanded && (
                                <div className="p-3 space-y-3 overflow-y-auto text-sm custom-scrollbar">
                                    {(isGenerating.length > 0 || isProcessing) && (
                                        <div>
                                            <div className="text-[10px] font-semibold uppercase tracking-wider text-gray-500 mb-1.5">Läuft gerade</div>
                                            <ul className="space-y-1.5">
                                                {isProcessing && (
                                                    <li className="flex items-center gap-2 text-gray-300 bg-[#2E2E2E] rounded-lg px-2.5 py-2 border border-[#3E3E3E]">
                                                        <Loader2 size={14} className="animate-spin text-[#5B9DFF] shrink-0" />
                                                        <span>Material wird hochgeladen / verarbeitet</span>
                                                    </li>
                                                )}
                                                {isGenerating.map((key) => {
                                                    const started = readQueueSnapshot()?.active.find((j) => j.id === `${folderId}:${key}`)?.startedAt;
                                                    return (
                                                    <li key={key} className="flex items-center gap-2 text-gray-200 bg-[#2E2E2E] rounded-lg px-2.5 py-2 border border-[#3E3E3E]">
                                                        <Loader2 size={14} className="animate-spin text-amber-400 shrink-0" />
                                                        <span className="flex-1 min-w-0 truncate">{AI_JOB_LABELS[key] || key}</span>
                                                        {started ? (
                                                            <span className="text-[10px] text-gray-500 shrink-0">{formatQueueAge(started, queueNow)}</span>
                                                        ) : null}
                                                        <button
                                                            type="button"
                                                            aria-label="Abbrechen"
                                                            title="Abbrechen"
                                                            onClick={() => abortAiJob(`${folderId}:${key}`)}
                                                            className="p-1 rounded text-red-400 hover:bg-red-500/15 hover:text-red-300 shrink-0"
                                                        >
                                                            <X size={14} />
                                                        </button>
                                                    </li>
                                                    );
                                                })}
                                            </ul>
                                            <p className="text-[11px] text-gray-500 mt-2 leading-snug">
                                                Abbrechen stoppt das Warten hier. Der Server kann eine schon gestartete Generierung noch zu Ende schreiben.
                                            </p>
                                        </div>
                                    )}
                                    {completedAiJobs.length > 0 && (
                                        <div>
                                            <div className="flex items-center justify-between gap-2 mb-1.5">
                                                <div className="text-[10px] font-semibold uppercase tracking-wider text-gray-500">Zuletzt abgeschlossen</div>
                                                <button
                                                    type="button"
                                                    onClick={() => setCompletedAiJobs([])}
                                                    className="text-[10px] text-gray-500 hover:text-white !min-h-0 !px-1.5 !py-0.5"
                                                    title="Liste leeren"
                                                >
                                                    ✕ Leeren
                                                </button>
                                            </div>
                                            <ul className="space-y-1.5">
                                                {completedAiJobs.map((j) => (
                                                    <li key={j.id}>
                                                        <button
                                                            type="button"
                                                            onClick={() => {
                                                                if (j.ok) void openCompletedJobFile(j.fileId);
                                                            }}
                                                            className={`w-full flex items-center gap-2 rounded-lg px-2.5 py-2 border text-left !min-h-0 ${j.ok ? 'bg-emerald-500/10 border-emerald-500/25 text-emerald-200 hover:bg-emerald-500/20 cursor-pointer' : 'bg-red-500/10 border-red-500/25 text-red-200 cursor-default'}`}
                                                        >
                                                            {j.ok ? <CheckCircle2 size={14} className="shrink-0" /> : <XCircle size={14} className="shrink-0" />}
                                                            <span className="truncate flex-1">{j.label}</span>
                                                            <span className="text-[10px] opacity-80 shrink-0">{j.ok ? 'Fertig · Öffnen' : 'Fehler'}</span>
                                                        </button>
                                                    </li>
                                                ))}
                                            </ul>
                                        </div>
                                    )}
                                </div>
                            )}
                        </motion.div>
                    )}
                </AnimatePresence>

                {printMarkdownJob ? (
                    <MarkdownPrintPortal
                        markdown={printMarkdownJob.md}
                        title={printMarkdownJob.title}
                        folderName={folderName || undefined}
                        onDone={() => setPrintMarkdownJob(null)}
                    />
                ) : null}

                <FloatingChat
                    folderId={folderId}
                    username={typeof window !== 'undefined' ? localStorage.getItem('username') || 'Gast' : 'Gast'}
                    modelPreference={effectiveModelPreference}
                    activeFile={selectedFile}
                    onOpenChange={(open, expanded) => {
                        setChatDockOpen(open);
                        setChatDockExpanded(expanded);
                    }}
                    onUpdateActiveFile={async (newContent) => {
                        if (!selectedFile) return;

                        try {
                            const normalized = String(newContent ?? "");
                            await persistFileContent(selectedFile.id, normalized);
                            const updatedFiles = files.map(f => f.id === selectedFile.id ? { ...f, content: normalized } : f);
                            setFiles(updatedFiles);
                            setSelectedFile({ ...selectedFile, content: normalized });
                            setChatPatchJumpText(normalized.trim().slice(0, 140));
                            setChatPatchJumpToken((v) => v + 1);
                            showToast("Dokument wurde durch die KI aktualisiert und gespeichert! ✨", "success");
                        } catch {
                            showToast("Fehler beim Speichern der KI-Änderung.");
                        }
                    }}
                    onApplyPatch={handleApplyChatPatch}
                    onUndoLastPatch={handleUndoLastPatch}
                    canUndo={Boolean(selectedFile && (documentUndoStack[selectedFile.id] || []).length > 0)}
                />

                {/* Global OS file drop overlay */}
                {isDraggingOverBase && (
                    <div className="fixed inset-0 z-[200] bg-[#5B9DFF]/90 backdrop-blur-sm flex flex-col items-center justify-center pointer-events-none animate-in fade-in duration-200">
                        <div className="bg-[#202020] border-2 border-dashed border-[#5B9DFF] rounded-3xl p-16 shadow-2xl flex flex-col items-center">
                            <Upload size={64} className="text-[#5B9DFF] mb-6 animate-bounce" />
                            <h2 className="text-3xl font-bold text-white mb-2">Hier ablegen</h2>
                            <p className="text-gray-300 text-lg">PDFs oder Audio (mp3/wav) direkt hochladen</p>
                        </div>
                    </div>
                )}

                {/* Upload processing overlay */}
                {isUploadingFromDrop && (
                    <div className="fixed inset-0 z-[200] bg-black/80 backdrop-blur-sm flex flex-col items-center justify-center animate-in fade-in duration-200">
                        <div className="bg-[#202020] border border-[#3E3E3E] rounded-3xl p-12 shadow-2xl flex flex-col items-center">
                            <Loader2 size={48} className="text-[#5B9DFF] animate-spin mb-6" />
                            <h2 className="text-xl font-bold text-white mb-2">{uploadDropMessage}</h2>
                            <p className="text-gray-400 text-sm">Das kann einen Moment dauern...</p>
                        </div>
                    </div>
                )}
            </div>
        </div>
    );
}

