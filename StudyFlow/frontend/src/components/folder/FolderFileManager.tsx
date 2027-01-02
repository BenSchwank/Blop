"use client";

import { useEffect, useMemo, useRef, useState } from "react";
import { Archive, ArchiveRestore, Check, ChevronDown, ChevronRight, Clock, FileText, Search, Trash2, FolderInput, Target } from "lucide-react";
import FolderFileRow from "@/components/folder/FolderFileRow";
import StudyFilterChips from "@/components/StudyFilterChips";
import type { SubfolderRow } from "@/components/folder/SubfolderChipGrid";
import {
    activeAiContextIds,
    filterSearch,
    groupFiles,
    isArchived,
    matchesAiSourceFilter,
    matchesTypeTab,
    sortFiles,
    SOURCE_SCRIPT_TYPES,
    type AiSourceFilter,
    type FileGroupMode,
    type FileSortMode,
    type FileTypeTab,
    type FolderFile,
} from "@/lib/folderFileUtils";

type Props = {
    files: FolderFile[];
    subfolders: SubfolderRow[];
    aiContextIncludedIds: string[] | null;
    selectedIds: Set<string>;
    openMenuFileId: string | null;
    setOpenMenuFileId: (id: string | null) => void;
    getFileIcon: (type: string) => React.ReactNode;
    youtubeIdFor: (file: FolderFile) => string | null;
    onOpenYoutube: (id: string) => void;
    onToggleSelect: (id: string, checked: boolean) => void;
    onSelectMany: (ids: string[], checked: boolean) => void;
    onClearSelection: () => void;
    onToggleAi: (id: string, checked: boolean) => void;
    onOpen: (file: FolderFile) => void;
    onRename: (file: FolderFile, newName: string) => Promise<void> | void;
    onArchive: (file: FolderFile, archived: boolean) => void;
    onDelete: (file: FolderFile) => void;
    onBulkArchive: () => void;
    onBulkDelete: () => void;
    onBulkUseAsAi: () => void;
    onBulkMove: (targetFolderId: string) => void;
    onMoveFile: (fileId: string, targetFolderId: string) => void;
    onCreateSubfolder: () => void;
    onRefine?: (file: FolderFile) => void;
    onDownload?: (file: FolderFile) => void;
    /** Hide bulk actions while a modal / viewer / chat overlay is open. */
    suppressBulkActions?: boolean;
    emptyHint?: string;
};

const TYPE_TABS: FileTypeTab[] = ["all", "sources", "media", "creations", "archive"];

export default function FolderFileManager({
    files,
    subfolders,
    aiContextIncludedIds,
    selectedIds,
    openMenuFileId,
    setOpenMenuFileId,
    getFileIcon,
    youtubeIdFor,
    onOpenYoutube,
    onToggleSelect,
    onSelectMany,
    onClearSelection,
    onToggleAi,
    onOpen,
    onRename,
    onArchive,
    onDelete,
    onBulkArchive,
    onBulkDelete,
    onBulkUseAsAi,
    onBulkMove,
    onMoveFile,
    onCreateSubfolder,
    onRefine,
    onDownload,
    suppressBulkActions = false,
    emptyHint,
}: Props) {
    const [query, setQuery] = useState("");
    const [tab, setTab] = useState<FileTypeTab>("all");
    const [aiFilter, setAiFilter] = useState<AiSourceFilter>("all");
    const [sortMode, setSortMode] = useState<FileSortMode>("newest");
    const [groupMode, setGroupMode] = useState<FileGroupMode>("none");
    const [collapsed, setCollapsed] = useState<Record<string, boolean>>({});
    const [moveOpen, setMoveOpen] = useState(false);
    const [rowMoveFile, setRowMoveFile] = useState<FolderFile | null>(null);
    const lastIndexRef = useRef<number>(-1);
    const rootRef = useRef<HTMLDivElement>(null);

    const activeIds = useMemo(
        () => new Set(activeAiContextIds(files, aiContextIncludedIds)),
        [files, aiContextIncludedIds]
    );

    const searched = useMemo(() => filterSearch(files, query), [files, query]);

    const tabCounts = useMemo(() => {
        const counts = {} as Record<FileTypeTab, number>;
        for (const id of TYPE_TABS) {
            const tabbed = searched.filter((f) => matchesTypeTab(f, id));
            counts[id] =
                id === "archive"
                    ? tabbed.length
                    : tabbed.filter((f) => matchesAiSourceFilter(f, aiFilter, activeIds)).length;
        }
        return counts;
    }, [searched, aiFilter, activeIds]);

    const filtered = useMemo(() => {
        const tabbed = searched.filter((f) => matchesTypeTab(f, tab));
        const withAi = tab === "archive" ? tabbed : tabbed.filter((f) => matchesAiSourceFilter(f, aiFilter, activeIds));
        return sortFiles(withAi, sortMode);
    }, [searched, tab, aiFilter, activeIds, sortMode]);

    const groups = useMemo(() => groupFiles(filtered, groupMode), [filtered, groupMode]);

    const flatVisible = useMemo(() => groups.flatMap((g) => (collapsed[g.key] ? [] : g.files)), [groups, collapsed]);

    const selectionCount = selectedIds.size;
    const visibleSelectedCount = flatVisible.filter((f) => selectedIds.has(f.id)).length;
    const allVisibleSelected = flatVisible.length > 0 && visibleSelectedCount === flatVisible.length;
    const selectedFiles = files.filter((f) => selectedIds.has(f.id));
    const bulkRestore = tab === "archive" || (selectedFiles.length > 0 && selectedFiles.every((f) => isArchived(f)));

    const applyToggle = (id: string, checked: boolean, ev?: React.MouseEvent | React.ChangeEvent) => {
        const idx = flatVisible.findIndex((f) => f.id === id);
        const shift = !!(ev && "shiftKey" in ev && ev.shiftKey);
        if (shift && lastIndexRef.current >= 0 && idx >= 0) {
            const a = Math.min(lastIndexRef.current, idx);
            const b = Math.max(lastIndexRef.current, idx);
            const range = flatVisible.slice(a, b + 1).map((f) => f.id);
            onSelectMany(range, true);
        } else {
            onToggleSelect(id, checked);
        }
        if (idx >= 0) lastIndexRef.current = idx;
    };

    const selectAllVisible = () => {
        const ids = flatVisible.map((f) => f.id);
        if (allVisibleSelected) onSelectMany(ids, false);
        else onSelectMany(ids, true);
    };

    const selectScripts = () => {
        const ids = flatVisible.filter((f) => SOURCE_SCRIPT_TYPES.has(f.type)).map((f) => f.id);
        onClearSelection();
        onSelectMany(ids, true);
    };

    const selectNewest = () => {
        const sorted = sortFiles([...flatVisible], "newest").slice(0, Math.min(5, flatVisible.length));
        onClearSelection();
        onSelectMany(sorted.map((f) => f.id), true);
    };

    useEffect(() => {
        const onKey = (e: KeyboardEvent) => {
            const target = e.target as HTMLElement | null;
            if (target && (target.tagName === "INPUT" || target.tagName === "TEXTAREA" || target.isContentEditable)) {
                return;
            }
            if (suppressBulkActions) return;
            if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === "a") {
                if (!rootRef.current) return;
                e.preventDefault();
                onSelectMany(flatVisible.map((f) => f.id), true);
            }
            if (e.key === "Escape" && selectedIds.size > 0) {
                onClearSelection();
            }
        };
        window.addEventListener("keydown", onKey);
        return () => window.removeEventListener("keydown", onKey);
    }, [flatVisible, onClearSelection, onSelectMany, selectedIds.size, suppressBulkActions]);

    const quickBtn =
        "inline-flex h-7 items-center gap-1.5 rounded-md px-2 text-[11px] font-medium text-gray-300 hover:bg-white/5 hover:text-white border border-transparent hover:border-white/[0.08]";

    return (
        <div ref={rootRef} className="relative space-y-3">
            <div className="flex flex-wrap items-center gap-2 justify-between">
                <div className="relative">
                    <Search size={14} className="absolute left-2.5 top-1/2 -translate-y-1/2 text-gray-500" />
                    <input
                        value={query}
                        onChange={(e) => setQuery(e.target.value)}
                        placeholder="Name oder Typ suchen..."
                        className="h-8 w-[240px] max-w-[70vw] rounded-lg border border-[#3E3E3E] bg-[#1C1C1C] pl-8 pr-3 text-[13px] text-white placeholder:text-gray-600 outline-none focus:border-[#5B9DFF]/50"
                    />
                </div>
                <div className="flex flex-wrap items-center gap-2">
                    <select
                        value={sortMode}
                        onChange={(e) => setSortMode(e.target.value as FileSortMode)}
                        className="h-8 rounded-lg border border-[#3E3E3E] bg-[#202020] px-2 text-[12px] text-gray-300"
                    >
                        <option value="newest">Sortieren: Neueste zuerst</option>
                        <option value="oldest">Älteste zuerst</option>
                        <option value="name">Name A-Z</option>
                        <option value="type">Dateityp</option>
                    </select>
                    <select
                        value={groupMode}
                        onChange={(e) => setGroupMode(e.target.value as FileGroupMode)}
                        className="h-8 rounded-lg border border-[#3E3E3E] bg-[#202020] px-2 text-[12px] text-gray-300"
                    >
                        <option value="none">Gruppieren: Keine</option>
                        <option value="time">Nach Zeitraum</option>
                        <option value="type">Nach Dateityp</option>
                    </select>
                </div>
            </div>

            <StudyFilterChips
                value={tab}
                counts={tabCounts}
                onChange={setTab}
                aiValue={aiFilter}
                onAiChange={setAiFilter}
            />

            <div className="flex flex-wrap items-center gap-1 rounded-lg border border-white/[0.06] bg-[#1C1C1C] px-1.5 py-1 relative z-40">
                <button type="button" className={quickBtn} onClick={selectAllVisible}>
                    <Check size={12} /> {allVisibleSelected ? "Sichtbare abwählen" : "Alle auswählen"}
                </button>
                <span className="text-gray-700">|</span>
                <button type="button" className={quickBtn} onClick={selectScripts}>
                    <FileText size={12} /> Nur Quellen
                </button>
                <span className="text-gray-700">|</span>
                <button type="button" className={quickBtn} onClick={selectNewest}>
                    <Clock size={12} /> Neueste
                </button>
                <span className="text-gray-700">|</span>
                <button type="button" className={quickBtn} onClick={onClearSelection}>
                    Auswahl leeren
                </button>
                {!suppressBulkActions && selectionCount > 0 ? (
                    <>
                        <span className="text-gray-700 ml-auto">|</span>
                        <span className="text-[11px] text-gray-400 px-1">
                            {selectionCount} ausgewählt
                            {visibleSelectedCount !== selectionCount ? ` · ${visibleSelectedCount} sichtbar` : ""}
                        </span>
                        <button
                            type="button"
                            onClick={onBulkUseAsAi}
                            className="inline-flex items-center gap-1 h-7 px-2 rounded-md text-[11px] font-medium bg-[#5B9DFF] text-white hover:bg-[#4C8FEF]"
                        >
                            <Target size={12} /> Als KI-Quelle
                        </button>
                        <div className="relative">
                            <button
                                type="button"
                                onClick={() => setMoveOpen((v) => !v)}
                                className="inline-flex items-center gap-1 h-7 px-2 rounded-md text-[11px] font-medium bg-[#2E2E2E] border border-[#3E3E3E] text-gray-200"
                            >
                                <FolderInput size={12} /> Verschieben
                                <ChevronDown size={11} />
                            </button>
                            {moveOpen && !rowMoveFile ? (
                                <div className="absolute right-0 top-full mt-1 w-56 rounded-xl border border-[#3E3E3E] bg-[#202020] shadow-2xl overflow-hidden z-50">
                                    {subfolders.length === 0 ? (
                                        <p className="px-3 py-2 text-xs text-gray-500">Keine Unterordner</p>
                                    ) : (
                                        subfolders.map((sf) => (
                                            <button
                                                key={sf.id}
                                                type="button"
                                                onClick={() => {
                                                    setMoveOpen(false);
                                                    onBulkMove(sf.id);
                                                }}
                                                className="w-full text-left px-3 py-2 text-sm text-gray-300 hover:bg-[#363636] truncate"
                                            >
                                                {sf.name}
                                            </button>
                                        ))
                                    )}
                                    <div className="h-px bg-[#363636]" />
                                    <button
                                        type="button"
                                        onClick={() => {
                                            setMoveOpen(false);
                                            onCreateSubfolder();
                                        }}
                                        className="w-full text-left px-3 py-2 text-sm text-[#93C5FD] hover:bg-[#363636]"
                                    >
                                        + Neuer Unterordner
                                    </button>
                                </div>
                            ) : null}
                        </div>
                        <button
                            type="button"
                            onClick={onBulkArchive}
                            className="inline-flex items-center gap-1 h-7 px-2 rounded-md text-[11px] font-medium bg-[#2E2E2E] border border-[#3E3E3E] text-gray-200"
                        >
                            {bulkRestore ? <ArchiveRestore size={12} /> : <Archive size={12} />}
                            {bulkRestore ? "Wiederherstellen" : "Archivieren"}
                        </button>
                        <button
                            type="button"
                            onClick={onBulkDelete}
                            className="inline-flex items-center gap-1 h-7 px-2 rounded-md text-[11px] font-medium bg-red-500/10 border border-red-500/25 text-red-300"
                        >
                            <Trash2 size={12} /> Löschen
                        </button>
                    </>
                ) : null}
            </div>

            <div className="rounded-[14px] border border-[#3E3E3E] bg-[#1C1C1C] overflow-visible">
                {filtered.length === 0 ? (
                    <p className="px-4 py-10 text-center text-sm text-gray-500">
                        {emptyHint || (query || tab !== "all" || aiFilter !== "all" ? "Keine Dateien für diesen Filter." : "Keine Dateien in dieser Ansicht.")}
                    </p>
                ) : (
                    groups.map((g) => {
                        const isCollapsed = Boolean(collapsed[g.key]);
                        const groupIds = g.files.map((f) => f.id);
                        const allSelected = groupIds.length > 0 && groupIds.every((id) => selectedIds.has(id));
                        const someSelected = groupIds.some((id) => selectedIds.has(id));
                        return (
                            <div key={g.key}>
                                {groupMode !== "none" ? (
                                    <div className="flex items-center gap-2 px-3 h-9 bg-white/[0.02] border-b border-white/[0.06]">
                                        <button
                                            type="button"
                                            className="text-gray-400 hover:text-white"
                                            onClick={() =>
                                                setCollapsed((prev) => ({ ...prev, [g.key]: !prev[g.key] }))
                                            }
                                        >
                                            {isCollapsed ? <ChevronRight size={14} /> : <ChevronDown size={14} />}
                                        </button>
                                        {groupIds.length > 0 ? (
                                            <button
                                                type="button"
                                                role="checkbox"
                                                aria-checked={allSelected}
                                                className={`shrink-0 flex !h-[18px] !w-[18px] !min-h-0 !p-0 items-center justify-center rounded-[5px] border-[1.5px] ${
                                                    allSelected
                                                        ? "border-[#5B9DFF] bg-[#5B9DFF] text-white"
                                                        : someSelected
                                                          ? "border-[#5B9DFF] bg-[#5B9DFF]/40 text-white"
                                                          : "border-[#4B5563] bg-transparent text-transparent"
                                                }`}
                                                onClick={() => onSelectMany(groupIds, !allSelected)}
                                                title="Gruppe auswählen"
                                            >
                                                {allSelected || someSelected ? <Check size={12} strokeWidth={3} className="text-white" /> : null}
                                            </button>
                                        ) : null}
                                        <span className="text-[12px] font-medium text-gray-300">
                                            {g.label}
                                            <span className="text-gray-500 ml-1.5">({g.files.length})</span>
                                        </span>
                                    </div>
                                ) : null}
                                {!isCollapsed
                                    ? g.files.map((file) => (
                                          <FolderFileRow
                                              key={file.id}
                                              file={file}
                                              icon={getFileIcon(file.type)}
                                              selected={selectedIds.has(file.id)}
                                              aiActive={activeIds.has(file.id)}
                                              openMenuFileId={openMenuFileId}
                                              setOpenMenuFileId={setOpenMenuFileId}
                                              onToggleSelect={applyToggle}
                                              onToggleAi={onToggleAi}
                                              onOpen={onOpen}
                                              onRename={onRename}
                                              onArchive={onArchive}
                                              onDelete={onDelete}
                                              onMoveMenu={(f) => {
                                                  setRowMoveFile(f);
                                                  setMoveOpen(true);
                                              }}
                                              canRename={file.type !== "pdf"}
                                              youtubeId={youtubeIdFor(file)}
                                              onOpenYoutube={onOpenYoutube}
                                              onRefine={onRefine}
                                              onDownload={onDownload}
                                          />
                                      ))
                                    : null}
                            </div>
                        );
                    })
                )}
            </div>

            {rowMoveFile ? (
                <div className="fixed inset-0 z-[1000] flex items-end sm:items-center justify-center bg-black/50 p-4" onClick={() => setRowMoveFile(null)}>
                    <div
                        className="w-full max-w-sm rounded-2xl border border-[#3E3E3E] bg-[#202020] shadow-2xl overflow-hidden"
                        onClick={(e) => e.stopPropagation()}
                    >
                        <div className="px-4 py-3 border-b border-[#3E3E3E] text-sm text-white font-medium">
                            Verschieben: {rowMoveFile.name}
                        </div>
                        <div className="max-h-64 overflow-y-auto">
                            {subfolders.length === 0 ? (
                                <p className="px-4 py-3 text-xs text-gray-500">Keine Unterordner</p>
                            ) : (
                                subfolders.map((sf) => (
                                    <button
                                        key={sf.id}
                                        type="button"
                                        onClick={() => {
                                            const id = rowMoveFile.id;
                                            setRowMoveFile(null);
                                            onMoveFile(id, sf.id);
                                        }}
                                        className="w-full text-left px-4 py-2.5 text-sm text-gray-300 hover:bg-[#363636]"
                                    >
                                        {sf.name}
                                    </button>
                                ))
                            )}
                        </div>
                        <button
                            type="button"
                            className="w-full px-4 py-2.5 text-sm text-[#93C5FD] border-t border-[#3E3E3E] hover:bg-[#363636]"
                            onClick={() => {
                                setRowMoveFile(null);
                                onCreateSubfolder();
                            }}
                        >
                            + Neuer Unterordner
                        </button>
                    </div>
                </div>
            ) : null}
        </div>
    );
}
