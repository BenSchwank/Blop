"use client";

import React, { useMemo, useState } from "react";
import { CheckCircle2, ChevronRight, RotateCcw, XCircle } from "lucide-react";
import MathMarkdown from "@/components/MathMarkdown";

export interface QuizQuestion {
    question: string;
    options?: string[];
    answer: string;
    explanation?: string;
    type?: string;
    accepted_answers?: string[];
    blanks?: string[];
}

type Props = {
    questions: QuizQuestion[];
    onComplete?: (correct: number, total: number) => void;
};

function normalizeAnswer(value: string): string {
    return String(value || "")
        .trim()
        .toLowerCase()
        .replace(/\s+/g, " ");
}

function isQuizAnswerCorrect(question: QuizQuestion, given: string | undefined): boolean {
    if (given == null) return false;
    const candidates = [question.answer, ...(question.accepted_answers || []), ...(question.blanks || [])]
        .map(normalizeAnswer)
        .filter(Boolean);
    const got = normalizeAnswer(given);
    if (candidates.includes(got)) return true;
    return candidates.some((c) => c.split("|").map((p) => p.trim()).includes(got));
}

function isOpenQuestion(question: QuizQuestion): boolean {
    const t = String(question.type || "").toLowerCase();
    if (t === "short_answer" || t === "cloze" || t === "translation") return true;
    return !(Array.isArray(question.options) && question.options.length > 0);
}

export default function QuizSession({ questions, onComplete }: Props) {
    const items = useMemo(
        () => (Array.isArray(questions) ? questions.filter((q) => q && String(q.question || "").trim()) : []),
        [questions]
    );
    const [index, setIndex] = useState(0);
    const [selected, setSelected] = useState<string | null>(null);
    const [draft, setDraft] = useState("");
    const [answers, setAnswers] = useState<Record<number, string>>({});
    const [phase, setPhase] = useState<"question" | "done">("question");
    const [reviewWrongOnly, setReviewWrongOnly] = useState(false);

    const queue = useMemo(() => {
        if (!reviewWrongOnly) return items.map((_, i) => i);
        return items
            .map((_, i) => i)
            .filter((i) => answers[i] != null && !isQuizAnswerCorrect(items[i], answers[i]));
    }, [answers, items, reviewWrongOnly]);

    const qIndex = queue[index] ?? 0;
    const q = items[qIndex];
    const total = queue.length;
    const progress = total === 0 ? 0 : Math.min(100, Math.round(((index + (selected ? 1 : 0)) / total) * 100));

    const correctCount = useMemo(() => {
        return items.reduce((acc, item, i) => (isQuizAnswerCorrect(item, answers[i]) ? acc + 1 : acc), 0);
    }, [answers, items]);

    const wrongCount = Object.keys(answers).length - correctCount;

    if (items.length === 0) {
        return <p className="text-gray-400 text-sm">Fehlerhaftes oder leeres Quiz-Format.</p>;
    }

    if (phase === "done") {
        const pct = Math.round((100 * correctCount) / items.length);
        return (
            <div className="max-w-xl mx-auto space-y-6 pb-12">
                <div className="rounded-2xl border border-[#3E3E3E] bg-[#2E2E2E] p-8 text-center">
                    <p className="text-xs uppercase tracking-widest text-[#8B89F0] mb-2">Ergebnis</p>
                    <p className="text-5xl font-semibold text-white mb-2">{pct}%</p>
                    <p className="text-sm text-gray-400">
                        {correctCount} richtig · {wrongCount} falsch · {items.length} Fragen
                    </p>
                    <div className="mt-6 h-2 rounded-full bg-[#202020] overflow-hidden border border-[#3E3E3E]">
                        <div className="h-full bg-[#5B9DFF] transition-all" style={{ width: `${pct}%` }} />
                    </div>
                </div>
                <div className="flex flex-wrap gap-3 justify-center">
                    {wrongCount > 0 ? (
                        <button
                            type="button"
                            onClick={() => {
                                setReviewWrongOnly(true);
                                setIndex(0);
                                setSelected(null);
                                setDraft("");
                                setPhase("question");
                            }}
                            className="inline-flex items-center gap-2 px-4 py-2.5 rounded-xl bg-amber-500/15 border border-amber-500/30 text-amber-200 text-sm font-medium hover:bg-amber-500/25"
                        >
                            <RotateCcw size={16} />
                            Falsche wiederholen
                        </button>
                    ) : null}
                    <button
                        type="button"
                        onClick={() => {
                            setReviewWrongOnly(false);
                            setIndex(0);
                            setSelected(null);
                            setDraft("");
                            setAnswers({});
                            setPhase("question");
                        }}
                        className="inline-flex items-center gap-2 px-4 py-2.5 rounded-xl bg-[#5B9DFF] text-white text-sm font-medium"
                    >
                        Nochmal
                    </button>
                </div>
            </div>
        );
    }

    const open = isOpenQuestion(q);
    const options = Array.isArray(q.options) && q.options.length > 0 ? q.options : [q.answer].filter(Boolean);
    const revealed = selected != null;

    const pick = (opt: string) => {
        if (revealed) return;
        setSelected(opt);
        setAnswers((prev) => ({ ...prev, [qIndex]: opt }));
    };

    const submitOpen = () => {
        if (revealed || !draft.trim()) return;
        pick(draft.trim());
    };

    const goNext = () => {
        if (index + 1 >= total) {
            setPhase("done");
            setSelected(null);
            setDraft("");
            const correct = items.reduce((acc, item, i) => (isQuizAnswerCorrect(item, answers[i]) ? acc + 1 : acc), 0);
            onComplete?.(correct, items.length);
            return;
        }
        setIndex((i) => i + 1);
        setSelected(null);
        setDraft("");
    };

    return (
        <div className="max-w-2xl mx-auto space-y-5 pb-12">
            <div className="flex items-center justify-between gap-3 text-xs text-gray-400">
                <span>
                    Frage {Math.min(index + 1, total)} / {total}
                    {reviewWrongOnly ? " · Wiederholung" : ""}
                </span>
                <span>{progress}%</span>
            </div>
            <div className="h-1.5 rounded-full bg-[#202020] border border-[#3E3E3E] overflow-hidden">
                <div className="h-full bg-[#5B9DFF] transition-all duration-300" style={{ width: `${(index / Math.max(total, 1)) * 100}%` }} />
            </div>

            <div className="rounded-2xl border border-[#333333] bg-[#1A1F2A] p-6 shadow-md">
                <div className="mb-5">
                    <MathMarkdown className="text-lg font-medium text-white">{q.question}</MathMarkdown>
                </div>
                {open ? (
                    <div className="space-y-3">
                        <input
                            value={revealed ? selected || "" : draft}
                            disabled={revealed}
                            onChange={(e) => setDraft(e.target.value)}
                            onKeyDown={(e) => {
                                if (e.key === "Enter") submitOpen();
                            }}
                            placeholder={String(q.type || "") === "cloze" ? "Lücke ausfüllen" : "Antwort eingeben"}
                            className="w-full rounded-xl border border-[#4A4A4A] bg-[#1A1A1A] px-4 py-3 text-white outline-none focus:border-[#5B9DFF]/60"
                        />
                        {!revealed ? (
                            <button
                                type="button"
                                onClick={submitOpen}
                                disabled={!draft.trim()}
                                className="inline-flex items-center justify-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-40"
                            >
                                Prüfen
                            </button>
                        ) : (
                            <p className={`text-sm ${isQuizAnswerCorrect(q, selected || "") ? "text-green-300" : "text-red-300"}`}>
                                {isQuizAnswerCorrect(q, selected || "") ? "Richtig" : `Richtig wäre: ${q.answer}`}
                            </p>
                        )}
                    </div>
                ) : (
                    <div className="space-y-3">
                        {options.map((opt, idx) => {
                            const isSelected = selected === opt;
                            const isCorrect = opt === q.answer;
                            let styles = "border-[#4A4A4A] hover:bg-[#243044] cursor-pointer text-gray-200 min-h-[48px]";
                            if (revealed) {
                                styles = "border-[#333333] opacity-60 cursor-default min-h-[48px]";
                                if (isCorrect) styles = "border-green-500/50 bg-green-500/10 text-green-300 font-medium opacity-100 min-h-[48px]";
                                if (isSelected && !isCorrect) styles = "border-red-500/50 bg-red-500/10 text-red-300 font-medium opacity-100 min-h-[48px]";
                            }
                            return (
                                <button
                                    key={idx}
                                    type="button"
                                    onClick={() => pick(opt)}
                                    className={`w-full text-left px-4 py-3.5 rounded-xl border transition-colors ${styles}`}
                                >
                                    <div className="flex items-center justify-between gap-3">
                                        <MathMarkdown compact className="flex-1 text-left [&_p]:my-0">
                                            {opt}
                                        </MathMarkdown>
                                        {revealed && isCorrect ? <CheckCircle2 size={18} className="text-green-500 shrink-0" /> : null}
                                        {revealed && isSelected && !isCorrect ? <XCircle size={18} className="text-red-500 shrink-0" /> : null}
                                    </div>
                                </button>
                            );
                        })}
                    </div>
                )}

                {revealed ? (
                    <div className="mt-5 space-y-4">
                        {q.explanation ? (
                            <div className="rounded-xl border border-[#333333] bg-[#1A1A1A] px-4 py-3 text-sm text-gray-300 leading-relaxed">
                                <p className="text-[11px] uppercase tracking-wide text-gray-500 mb-1">Erklärung</p>
                                <MathMarkdown compact>{q.explanation}</MathMarkdown>
                            </div>
                        ) : null}
                        <button
                            type="button"
                            onClick={goNext}
                            className="w-full sm:w-auto inline-flex items-center justify-center gap-2 px-5 py-3.5 rounded-xl bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white font-semibold min-h-[48px]"
                        >
                            {index + 1 >= total ? "Ergebnis anzeigen" : "Weiter"}
                            <ChevronRight size={18} />
                        </button>
                    </div>
                ) : null}
            </div>
        </div>
    );
}
