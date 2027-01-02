"use client";

import React from "react";
import type { AiSourceFilter, FileTypeTab } from "@/lib/folderFileUtils";

export const STUDY_FILE_FILTERS: { id: FileTypeTab; label: string }[] = [
    { id: "all", label: "Alle" },
    { id: "sources", label: "Quellen" },
    { id: "media", label: "Medien" },
    { id: "creations", label: "KI-Erstellungen" },
    { id: "archive", label: "Archiv" },
];

export const STUDY_AI_FILTERS: { id: AiSourceFilter; label: string }[] = [
    { id: "all", label: "Alle Quellen" },
    { id: "ai", label: "Nur KI-Quellen" },
    { id: "not_ai", label: "Ohne KI-Quelle" },
];

export default function StudyFilterChips({
    value,
    counts,
    onChange,
    aiValue,
    onAiChange,
}: {
    value: FileTypeTab;
    counts?: Partial<Record<FileTypeTab, number>>;
    onChange: (next: FileTypeTab) => void;
    aiValue?: AiSourceFilter;
    onAiChange?: (next: AiSourceFilter) => void;
}) {
    return (
        <div className="space-y-1.5">
            <div className="flex flex-wrap gap-1.5" role="tablist" aria-label="Dateifilter">
                {STUDY_FILE_FILTERS.map((chip) => {
                    const selected = value === chip.id;
                    const n = counts?.[chip.id];
                    return (
                        <button
                            key={chip.id}
                            type="button"
                            role="tab"
                            aria-selected={selected}
                            onClick={() => onChange(chip.id)}
                            className={`h-8 px-2.5 rounded-lg text-[12px] font-medium border transition-colors ${
                                selected
                                    ? "bg-[#2563EB]/15 border-[#2563EB]/40 text-[#93C5FD]"
                                    : "bg-transparent border-white/[0.08] text-gray-400 hover:text-white"
                            }`}
                        >
                            {chip.label}
                            {typeof n === "number" ? ` (${n})` : ""}
                        </button>
                    );
                })}
            </div>
            {onAiChange ? (
                <div className="flex flex-wrap gap-1.5" role="tablist" aria-label="KI-Quellenfilter">
                    {STUDY_AI_FILTERS.map((chip) => {
                        const selected = (aiValue || "all") === chip.id;
                        return (
                            <button
                                key={chip.id}
                                type="button"
                                role="tab"
                                aria-selected={selected}
                                onClick={() => onAiChange(chip.id)}
                                className={`h-7 px-2 rounded-md text-[11px] font-medium border transition-colors ${
                                    selected
                                        ? "bg-[#5B9DFF]/16 border-[#5B9DFF]/45 text-[#E8F1FF]"
                                        : "bg-transparent border-white/12 text-[#B8BEC9] hover:border-white/25 hover:text-white"
                                }`}
                            >
                                {chip.label}
                            </button>
                        );
                    })}
                </div>
            ) : null}
        </div>
    );
}
