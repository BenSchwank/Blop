"use client";

import React, { useState, useEffect, useCallback, useMemo } from 'react';
import { Search, Sparkles, Folder, FolderOpen, Plus, Trash2, X, Loader2, Edit, MoreVertical, Star, CheckSquare } from 'lucide-react';
import { useRouter } from 'next/navigation';
import { motion, AnimatePresence } from 'framer-motion';
import { hydrateNativeSession } from '@/lib/nativeSession';
import { DndContext, DragOverlay, closestCenter, useDraggable, useDroppable, DragStartEvent, DragEndEvent, useSensor, useSensors, MouseSensor } from '@dnd-kit/core';
import {
  fileCount,
  isRootFolder,
  loadPinnedFolderIds,
  sortFoldersSmart,
  togglePinnedFolder,
} from '@/lib/folderSort';

declare global {
  interface Window {
    isBlopNativeApp?: boolean;
  }
}

interface FolderData {
  id: string;
  name: string;
  files?: unknown[];
  file_count?: number;
  parent_id?: string | null;
  parentId?: string | null;
  parent_folder_id?: string | null;
  parentFolderId?: string | null;
}

function FolderCardMenu({ onRename, onDelete }: { onRename: (e: React.MouseEvent) => void, onDelete: (e: React.MouseEvent) => void }) {
  const [open, setOpen] = useState(false);
  return (
    <div
      className="relative z-20 shrink-0"
      onPointerDown={(e) => e.stopPropagation()}
      onClick={(e) => e.stopPropagation()}
    >
      <button
        type="button"
        aria-label="Ordneraktionen"
        aria-expanded={open}
        onClick={(e) => {
          e.stopPropagation();
          setOpen((value) => !value);
        }}
        className="!h-8 !w-8 !min-h-0 !p-0 flex items-center justify-center text-[#9CA3AF] hover:text-[#F8FAFC] rounded-md hover:bg-white/[0.08]"
      >
        <MoreVertical size={16} />
      </button>
      {open && (
        <div className="absolute right-0 top-full mt-1 w-44 bg-[#202020] border border-[#3E3E3E] rounded-[10px] shadow-2xl z-50 overflow-visible">
          <button
            type="button"
            onClick={(e) => {
              e.stopPropagation();
              setOpen(false);
              onRename(e);
            }}
            className="w-full min-h-10 flex items-center gap-2 px-4 text-sm text-gray-200 hover:bg-[#363636]"
          >
            <Edit size={15} />
            Umbenennen
          </button>
          <button
            type="button"
            onClick={(e) => {
              e.stopPropagation();
              setOpen(false);
              onDelete(e);
            }}
            className="w-full min-h-10 flex items-center gap-2 px-4 text-sm text-red-400 hover:bg-[#363636]"
          >
            <Trash2 size={15} />
            Löschen
          </button>
        </div>
      )}
    </div>
  );
}

function CompactFolderCard({
  folder,
  onClick,
  onRename,
  onDelete,
  onTogglePin,
  pinned,
  cleanupMode,
  cleanupChecked,
  onCleanupToggle,
  dragListeners,
  dragAttributes,
  setNodeRef,
  isDragging,
  isOver,
}: {
  folder: FolderData;
  onClick: () => void;
  onRename: (e: React.MouseEvent) => void;
  onDelete: (e: React.MouseEvent) => void;
  onTogglePin: (e: React.MouseEvent) => void;
  pinned: boolean;
  cleanupMode: boolean;
  cleanupChecked: boolean;
  onCleanupToggle: (e: React.MouseEvent) => void;
  dragListeners?: Record<string, unknown>;
  dragAttributes?: Record<string, unknown>;
  setNodeRef?: (node: HTMLElement | null) => void;
  isDragging?: boolean;
  isOver?: boolean;
}) {
  const count = fileCount(folder);
  return (
    <motion.div
      layout
      ref={setNodeRef}
      initial={{ opacity: 0, y: 8 }}
      animate={{ opacity: isDragging ? 0.35 : 1, y: 0 }}
      exit={{ opacity: 0, y: 8 }}
      transition={{ duration: 0.18 }}
      {...(dragAttributes || {})}
      {...(dragListeners || {})}
      onClick={cleanupMode ? onCleanupToggle : onClick}
      className={`group relative h-[84px] bg-[#2E2E2E] border rounded-[14px] px-3 transition-all cursor-pointer shadow-sm flex flex-row items-center gap-3 overflow-visible
        ${isOver ? 'border-[#5B9DFF] bg-[#363636] shadow-lg shadow-[#5B9DFF]/20' : 'border-[#3E3E3E] hover:bg-[#363636] hover:border-[#5B9DFF]/50'}
        ${cleanupChecked ? 'ring-2 ring-[#5B9DFF]/60' : ''}
      `}
    >
      {cleanupMode ? (
        <button
          type="button"
          role="checkbox"
          aria-checked={cleanupChecked}
          onClick={onCleanupToggle}
          className={`shrink-0 flex !h-[18px] !w-[18px] !min-h-0 !p-0 items-center justify-center rounded-[5px] border-[1.5px] ${
            cleanupChecked
              ? 'border-[#5B9DFF] bg-[#5B9DFF] text-white'
              : 'border-[#4B5563] bg-transparent'
          }`}
        >
          {cleanupChecked ? <CheckSquare size={12} className="text-white" /> : null}
        </button>
      ) : null}
      <div className="h-11 w-11 rounded-xl bg-[#202020] group-hover:bg-[#5B9DFF]/10 flex items-center justify-center shrink-0">
        <Folder size={22} className="text-gray-400 group-hover:text-[#5B9DFF]" fill="currentColor" fillOpacity={isOver ? 0.3 : 0.12} />
      </div>
      <div className="min-w-0 flex-1">
        <h3 className="text-sm font-semibold text-white truncate">{folder.name}</h3>
        <p className="text-[11px] text-gray-500">{count} Dateien</p>
      </div>
      <div className="flex items-center gap-0.5 shrink-0" onPointerDown={(e) => e.stopPropagation()}>
        <button
          type="button"
          title={pinned ? 'Loslösen' : 'Anpinnen'}
          onClick={onTogglePin}
          className={`!h-8 !w-8 !min-h-0 !p-0 flex items-center justify-center rounded-md ${
            pinned ? 'text-amber-400' : 'text-[#9CA3AF] hover:text-amber-300'
          } hover:bg-white/[0.08]`}
        >
          <Star size={15} fill={pinned ? 'currentColor' : 'none'} />
        </button>
        <FolderCardMenu onRename={onRename} onDelete={onDelete} />
      </div>
    </motion.div>
  );
}

function DraggableFolder({
  folder,
  onClick,
  onRename,
  onDelete,
  onTogglePin,
  pinned,
  cleanupMode,
  cleanupChecked,
  onCleanupToggle,
}: {
  folder: FolderData;
  onClick: () => void;
  onRename: (e: React.MouseEvent) => void;
  onDelete: (e: React.MouseEvent) => void;
  onTogglePin: (e: React.MouseEvent) => void;
  pinned: boolean;
  cleanupMode: boolean;
  cleanupChecked: boolean;
  onCleanupToggle: (e: React.MouseEvent) => void;
}) {
  const { attributes, listeners, setNodeRef: setDraggableRef, isDragging } = useDraggable({
    id: `drag-${folder.id}`,
    data: { type: 'folder', folder },
    disabled: cleanupMode,
  });

  const { isOver, setNodeRef: setDroppableRef } = useDroppable({
    id: `drop-${folder.id}`,
    data: { type: 'folder', folder },
  });

  const setNodeRef = (node: HTMLElement | null) => {
    setDraggableRef(node);
    setDroppableRef(node);
  };

  return (
    <CompactFolderCard
      folder={folder}
      onClick={onClick}
      onRename={onRename}
      onDelete={onDelete}
      onTogglePin={onTogglePin}
      pinned={pinned}
      cleanupMode={cleanupMode}
      cleanupChecked={cleanupChecked}
      onCleanupToggle={onCleanupToggle}
      dragListeners={cleanupMode ? undefined : (listeners as unknown as Record<string, unknown>)}
      dragAttributes={cleanupMode ? undefined : (attributes as unknown as Record<string, unknown>)}
      setNodeRef={setNodeRef}
      isDragging={isDragging}
      isOver={isOver}
    />
  );
}

export default function Dashboard() {
  const router = useRouter();
  const [searchQuery, setSearchQuery] = useState('');
  const [folders, setFolders] = useState<FolderData[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");
  const [dndEnabled, setDndEnabled] = useState(true);

  // Create Modal State
  const [isCreateOpen, setIsCreateOpen] = useState(false);
  const [newFolderName, setNewFolderName] = useState("");
  const [isCreating, setIsCreating] = useState(false);

  // Rename Modal State
  const [isRenameOpen, setIsRenameOpen] = useState(false);
  const [folderToRename, setFolderToRename] = useState<FolderData | null>(null);
  const [renameValue, setRenameValue] = useState("");
  const [isRenaming, setIsRenaming] = useState(false);

  // AI Summary Modal State
  const [isSummaryOpen, setIsSummaryOpen] = useState(false);

  // Drag & Drop State
  const [activeDragFolder, setActiveDragFolder] = useState<FolderData | null>(null);
  const [pinnedIds, setPinnedIds] = useState<Set<string>>(() => new Set());
  const [cleanupMode, setCleanupMode] = useState(false);
  const [cleanupSelected, setCleanupSelected] = useState<Set<string>>(new Set());

  useEffect(() => {
    setPinnedIds(loadPinnedFolderIds());
  }, []);

  useEffect(() => {
    // In Android WebViews, dnd-kit TouchSensor can occasionally "stick" after the first touch
    // and block all further interactions. We disable DnD in the native app / on touch devices.
    if (typeof window === "undefined") return;
    const isNative = Boolean(window.isBlopNativeApp);
    const isTouch = typeof window.matchMedia === "function"
      ? window.matchMedia("(pointer: coarse)").matches
      : /Android|iPhone|iPad|iPod/i.test(navigator.userAgent);
    setDndEnabled(!(isNative || isTouch));
  }, []);

  const sensors = useSensors(
    useSensor(MouseSensor, {
      activationConstraint: {
        distance: 25, // Require 25px of movement to start dragging. This allows clicks to fire.
      },
    })
  );

  const API_BASE = '/api';

  const fetchFolders = useCallback(async () => {
    try {
      const username = localStorage.getItem("username");
      const sid = localStorage.getItem("session_id") || "";
      if (!username) return;

      const { fetchWithSessionRetry, clearSessionAndRedirect } = await import("@/lib/session");
      const res = await fetchWithSessionRetry(
        `${API_BASE}/folders?username=${encodeURIComponent(username)}&session_id=${encodeURIComponent(sid)}`
      );
      if (res.ok) {
        const data = await res.json();
        const list = Array.isArray(data) ? data : [];
        setFolders(list.filter((f: FolderData) => isRootFolder(f)));
        setError("");
      } else if (res.status === 401) {
        // Confirmed after retry — only then treat as expired session.
        clearSessionAndRedirect("session-expired");
      } else if (res.status >= 500) {
        setError("Server vorübergehend nicht erreichbar. Bitte gleich erneut versuchen.");
      } else {
        setError("Server antwortet nicht (Fehler " + res.status + ")");
      }
    } catch (err) {
      console.error("Failed to fetch folders:", err);
      setError("Keine Verbindung zum Backend. Laufen die Server?");
    } finally {
      setLoading(false);
    }
  }, []);

  // --- Auth Guard ---
  // Check auth synchronously in state initialization to prevent blank flash
  const [authChecked, setAuthChecked] = useState(false);

  useEffect(() => {
    // Hydrate a native-shell session from the URL before the guard reads it, so
    // returning to the Study tab (WebView reload) stays authenticated.
    hydrateNativeSession();
    const username = localStorage.getItem('username');
    const session = localStorage.getItem('session_id');
    const params = new URLSearchParams(window.location.search);
    const isNativeEntry = params.get('native') === '1';
    if (!username || !session) {
      const loginTarget = isNativeEntry ? '/login?native=1' : '/login';
      // Use replace to keep the native entry transition deterministic and avoid
      // back-stack loops between "/" and "/login" in Android WebView.
      window.location.replace(loginTarget);
      return; // Don't set authChecked — keep showing loading
    }
    setAuthChecked(true);
    void fetchFolders();
  }, [fetchFolders]);


  const handleCreateFolder = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newFolderName.trim()) return;

    setIsCreating(true);
    try {
      const username = localStorage.getItem("username");
      const sid = localStorage.getItem("session_id") || "";
      const res = await fetch(`${API_BASE}/folders?session_id=${encodeURIComponent(sid)}`, {
        method: "POST",
        headers: { "Content-Type": "application/json", "X-Session-Id": sid },
        body: JSON.stringify({ name: newFolderName, username }),
      });

      if (res.ok) {
        const data = await res.json().catch(() => ({}));
        const created = data?.folder;
        if (created && typeof created === "object" && created.id) {
          setFolders((prev) => [{ id: created.id, name: created.name || newFolderName }, ...prev]);
        } else {
          // Legacy response shape: { folder: "name" }
          const name = typeof created === "string" ? created : newFolderName;
          setFolders((prev) => [{ id: `tmp_${Date.now()}`, name }, ...prev]);
          void fetchFolders();
        }
        window.dispatchEvent(new Event("blop_folders_changed"));
        setNewFolderName("");
        setIsCreateOpen(false);
      }
    } catch (error) {
      console.error("Error creating folder:", error);
    } finally {
      setIsCreating(false);
    }
  };

  const handleRenameFolder = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!renameValue.trim() || !folderToRename) return;

    setIsRenaming(true);
    const previous = folders;
    setFolders((prev) =>
      prev.map((f) => (f.id === folderToRename.id ? { ...f, name: renameValue } : f))
    );
    try {
      const username = localStorage.getItem("username");
      const sid = localStorage.getItem("session_id") || "";
      const res = await fetch(`${API_BASE}/folders/${folderToRename.id}?session_id=${encodeURIComponent(sid)}`, {
        method: "PUT",
        headers: { "Content-Type": "application/json", "X-Session-Id": sid },
        body: JSON.stringify({ name: renameValue, username }),
      });

      if (res.ok) {
        setIsRenameOpen(false);
        setFolderToRename(null);
        setRenameValue("");
        window.dispatchEvent(new Event("blop_folders_changed"));
      } else {
        setFolders(previous);
      }
    } catch (error) {
      console.error("Error renaming folder:", error);
      setFolders(previous);
    } finally {
      setIsRenaming(false);
    }
  };

  const handleDeleteFolder = async (
    folderId: string,
    e: React.MouseEvent,
    options?: { skipConfirm?: boolean },
  ) => {
    e.stopPropagation(); // Prevent folder click
    if (!options?.skipConfirm && !confirm("Ordner wirklich löschen? Alle Inhalte gehen verloren.")) return;

    const previous = folders;
    setFolders((prev) => prev.filter((f) => f.id !== folderId));
    try {
      const username = localStorage.getItem("username");
      const sid = localStorage.getItem("session_id") || "";
      const res = await fetch(`${API_BASE}/folders/${folderId}?username=${encodeURIComponent(username || "")}&session_id=${encodeURIComponent(sid)}`, {
        method: "DELETE",
        headers: { "X-Session-Id": sid },
      });
      if (!res.ok) {
        setFolders(previous);
      } else {
        window.dispatchEvent(new Event("blop_folders_changed"));
      }
    } catch (error) {
      console.error("Error deleting folder:", error);
      setFolders(previous);
    }
  };

  const handleFolderSelect = (folderId: string) => {
    router.push(`/folder/${folderId}`);
  };

  const filteredFolders = useMemo(() => {
    const q = searchQuery.toLowerCase();
    const searched = folders.filter((f) => f.name.toLowerCase().includes(q));
    return sortFoldersSmart(searched, pinnedIds);
  }, [folders, searchQuery, pinnedIds]);

  const handleTogglePin = (folderId: string, e: React.MouseEvent) => {
    e.stopPropagation();
    setPinnedIds(togglePinnedFolder(folderId));
    window.dispatchEvent(new Event("blop_folders_changed"));
  };

  const handleBulkCleanupDelete = async () => {
    if (cleanupSelected.size === 0) return;
    if (
      !confirm(
        `${cleanupSelected.size} Ordner wirklich löschen? Alle Inhalte gehen verloren.`,
      )
    ) {
      return;
    }
    for (const id of [...cleanupSelected]) {
      const fakeEvent = { stopPropagation() {} } as React.MouseEvent;
      await handleDeleteFolder(id, fakeEvent, { skipConfirm: true });
    }
    setCleanupSelected(new Set());
    setCleanupMode(false);
  };

  const handleDragStart = (event: DragStartEvent) => {
    const { active } = event;
    const folder = active.data.current?.folder as FolderData;
    if (folder) {
      setActiveDragFolder(folder);
    }
  };

  const handleDragEnd = async (event: DragEndEvent) => {
    setActiveDragFolder(null);
    const { active, over } = event;

    if (!over) return;

    const sourceFolder = active.data.current?.folder as FolderData;
    const targetFolder = over.data.current?.folder as FolderData;

    if (!sourceFolder || !targetFolder || sourceFolder.id === targetFolder.id) return;

    // Call backend to move folder
    try {
      const username = localStorage.getItem("username");
      const sid = localStorage.getItem("session_id") || "";
      const res = await fetch(`${API_BASE}/folders/${sourceFolder.id}/move?session_id=${encodeURIComponent(sid)}`, {
        method: "PUT",
        headers: { "Content-Type": "application/json", "X-Session-Id": sid },
        body: JSON.stringify({ new_parent_id: targetFolder.id, username }),
      });

      if (res.ok) {
        setFolders((prev) => prev.filter((f) => f.id !== sourceFolder.id));
        window.dispatchEvent(new Event("blop_folders_changed"));
      } else {
        const err = await res.json();
        setError(`Fehler beim Verschieben: ${err.detail || 'Unbekannt'}`);
        setTimeout(() => setError(""), 5000);
      }
    } catch (error) {
      console.error("Error moving folder:", error);
      setError("Netzwerkfehler beim Verschieben des Ordners.");
      setTimeout(() => setError(""), 5000);
    }
  };

  // Show a blank/loading screen while auth is being checked (prevents flash)
  if (!authChecked) {
    return (
      <div className="bg-transparent min-h-screen flex items-center justify-center">
        <div className="w-8 h-8 border-2 border-[#5B9DFF] border-t-transparent rounded-full animate-spin" />
      </div>
    );
  }

  const hour = new Date().getHours();
  const greeting =
    hour < 11 ? 'Guten Morgen' : hour < 18 ? 'Guten Tag' : 'Guten Abend';
  const dateLine = new Intl.DateTimeFormat('de-DE', {
    weekday: 'long',
    day: 'numeric',
    month: 'long',
  }).format(new Date());
  const folderCount = filteredFolders.length;

  return (
    <div className="bg-transparent min-h-screen relative">
      {/* Main Container - Professional Width */}
      <div className="mx-auto w-full max-w-[1400px] px-4 py-6 md:px-8 md:py-12 xl:px-10">

        {/* Header — Notes-style greeting desk */}
        <div className="mb-8 min-w-0">
          <h1 className="text-[28px] sm:text-[30px] font-bold text-[#F4F5F7] tracking-tight mb-1.5 break-words">
            {greeting}
          </h1>
          <p className="text-[13px] text-[#B8BEC9] font-normal">
            {dateLine}
            <span className="mx-1.5 opacity-50">·</span>
            {folderCount === 1 ? '1 Ordner' : `${folderCount} Ordner`}
          </p>
        </div>

        {/* Search Bar & Actions Row - GRID LAYOUT */}
        <div className="grid grid-cols-1 xl:grid-cols-[minmax(0,1fr)_auto] items-center gap-4 mb-8 min-h-[48px]">

          {/* Search */}
          <div className="relative w-full h-full">
            <div className="absolute inset-y-0 left-0 pl-6 flex items-center pointer-events-none text-gray-400">
              <Search size={22} className="text-gray-400" />
            </div>
            <input
              type="text"
              placeholder="Suche nach Ordnern..."
              value={searchQuery}
              onChange={(e) => setSearchQuery(e.target.value)}
              style={{ paddingLeft: '68px' }} // Force padding to ensure icon doesn't overlap
              className="w-full h-full pr-4 bg-[#2E2E2E] text-white text-sm rounded-[10px] border border-[#3E3E3E] focus:border-[#5B9DFF] focus:outline-none transition-all placeholder:text-gray-500 shadow-sm"
            />
          </div>

          {/* Buttons */}
          <div className="flex flex-col sm:flex-row gap-3 xl:justify-end h-full flex-wrap">
            <button
              onClick={() => {
                setCleanupMode((v) => !v);
                setCleanupSelected(new Set());
              }}
              className={`h-10 sm:h-full flex items-center justify-center gap-2 px-4 sm:px-5 rounded-[10px] text-[13px] sm:text-sm font-semibold transition-all border ${
                cleanupMode
                  ? 'bg-[#5B9DFF]/20 border-[#5B9DFF] text-[#93C5FD]'
                  : 'bg-[#2E2E2E] border-white/10 text-[#F4F5F7] hover:bg-[#363636]'
              }`}
            >
              <CheckSquare size={16} />
              <span>Ordner aufräumen</span>
            </button>
            <button
              onClick={() => setIsSummaryOpen(true)}
              className="h-10 sm:h-full flex items-center justify-center gap-2 bg-[#5B9DFF] hover:bg-[#7EB2FF] text-white px-4 sm:px-5 rounded-[10px] text-[13px] sm:text-sm font-semibold transition-all min-w-[120px] sm:min-w-[140px]"
            >
              <Sparkles size={18} />
              <span>AI-Summary</span>
            </button>

            <button
              onClick={() => setIsCreateOpen(true)}
              className="h-10 sm:h-full flex items-center justify-center gap-2 bg-[#2E2E2E] hover:bg-[#363636] text-[#F4F5F7] px-4 sm:px-5 rounded-[10px] text-[13px] sm:text-sm font-semibold border border-white/10 transition-all min-w-[120px] sm:min-w-[140px]"
            >
              <Folder size={18} />
              <span>Neuer Ordner</span>
            </button>
          </div>
        </div>

        {cleanupMode ? (
          <div className="mb-4 flex flex-wrap items-center gap-3 rounded-xl border border-[#5B9DFF]/30 bg-[#5B9DFF]/10 px-4 py-3">
            <span className="text-sm text-[#93C5FD]">
              {cleanupSelected.size} Ordner ausgewählt
            </span>
            <button
              type="button"
              disabled={cleanupSelected.size === 0}
              onClick={() => void handleBulkCleanupDelete()}
              className="inline-flex items-center gap-2 h-9 px-3 rounded-lg text-sm font-medium bg-red-500/20 text-[#F87171] hover:bg-red-500/30 disabled:opacity-40"
            >
              <Trash2 size={14} /> Ausgewählte löschen
            </button>
            <button
              type="button"
              onClick={() => {
                setCleanupMode(false);
                setCleanupSelected(new Set());
              }}
              className="text-sm text-gray-400 hover:text-white"
            >
              Abbrechen
            </button>
          </div>
        ) : null}

        {/* Folders Section */}
        <div>
          <h2 className="text-xs font-bold text-gray-500 mb-4 uppercase tracking-wider pl-1">
            Meine Module &amp; Ordner
          </h2>

          {loading ? (
            <div className="flex justify-center py-20">
              <Loader2 className="animate-spin text-[#5B9DFF]" size={32} />
            </div>
          ) : error ? (
            <div className="bg-[#2E2E2E] border border-red-500/30 rounded-[10px] p-10 text-center">
              <div className="text-red-400 font-semibold mb-2">{error}</div>
              <p className="text-gray-500 text-sm mb-4">Prüfe die Render-URL in den Vercel Settings.</p>
              <button onClick={fetchFolders} className="text-sm bg-red-500/10 text-red-400 px-4 py-2 rounded-lg hover:bg-red-500/20 transition-colors">
                Erneut versuchen
              </button>
            </div>
          ) : folders.length === 0 ? (
            /* Empty State */
            <div className="bg-[#2E2E2E] border border-[#3E3E3E] rounded-[10px] p-12 text-center border-dashed">
              <div className="flex justify-center mb-4">
                <div className="w-12 h-12 bg-[#202020] rounded-[10px] flex items-center justify-center border border-[#3E3E3E] shadow-inner">
                  <FolderOpen size={24} className="text-gray-500" />
                </div>
              </div>

              <h3 className="text-lg font-semibold text-white mb-1">
                Noch keine Ordner
              </h3>

              <p className="text-sm text-gray-400 mb-6 max-w-sm mx-auto">
                Erstelle deinen ersten Ordner.
              </p>

              <button
                onClick={() => setIsCreateOpen(true)}
                className="inline-flex items-center gap-2 bg-[#363636] hover:bg-[#3E3E3E] text-white px-4 py-2 rounded-lg text-sm font-medium transition-all border border-[#3E3E3E]"
              >
                <Plus size={16} />
                <span>Ordner erstellen</span>
              </button>
            </div>
          ) : (
            /* Folder Grid */
            dndEnabled ? (
              <DndContext
                sensors={sensors}
                onDragStart={handleDragStart}
                onDragEnd={handleDragEnd}
                collisionDetection={closestCenter}
              >
                <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 2xl:grid-cols-4 gap-3">
                  <AnimatePresence mode='popLayout'>
                    {filteredFolders.map((folder) => (
                      <DraggableFolder
                        key={folder.id}
                        folder={folder}
                        onClick={() => router.push(`/folder/${folder.id}`)}
                        onRename={(e) => {
                          e.stopPropagation();
                          setFolderToRename(folder);
                          setRenameValue(folder.name);
                          setIsRenameOpen(true);
                        }}
                        onDelete={(e) => handleDeleteFolder(folder.id, e)}
                        onTogglePin={(e) => handleTogglePin(folder.id, e)}
                        pinned={pinnedIds.has(folder.id)}
                        cleanupMode={cleanupMode}
                        cleanupChecked={cleanupSelected.has(folder.id)}
                        onCleanupToggle={(e) => {
                          e.stopPropagation();
                          setCleanupSelected((prev) => {
                            const next = new Set(prev);
                            if (next.has(folder.id)) next.delete(folder.id);
                            else next.add(folder.id);
                            return next;
                          });
                        }}
                      />
                    ))}
                  </AnimatePresence>
                </div>

                <DragOverlay dropAnimation={{ duration: 250, easing: 'cubic-bezier(0.18, 0.67, 0.6, 1.22)' }}>
                  {activeDragFolder ? (
                    <div className="h-[84px] bg-[#363636] border border-[#5B9DFF] rounded-[10px] px-3 shadow-2xl flex flex-row items-center gap-3 opacity-95">
                      <div className="h-11 w-11 rounded-xl bg-[#202020] flex items-center justify-center">
                        <Folder size={22} className="text-[#5B9DFF]" fill="currentColor" fillOpacity={0.2} />
                      </div>
                      <div className="min-w-0">
                        <h3 className="text-sm font-semibold text-white truncate">{activeDragFolder.name}</h3>
                        <p className="text-[11px] text-gray-500">{fileCount(activeDragFolder)} Dateien</p>
                      </div>
                    </div>
                  ) : null}
                </DragOverlay>
              </DndContext>
            ) : (
              <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 2xl:grid-cols-4 gap-3">
                <AnimatePresence mode='popLayout'>
                  {filteredFolders.map((folder) => (
                    <CompactFolderCard
                      key={folder.id}
                      folder={folder}
                      onClick={() => router.push(`/folder/${folder.id}`)}
                      onRename={(e) => {
                        e.stopPropagation();
                        setFolderToRename(folder);
                        setRenameValue(folder.name);
                        setIsRenameOpen(true);
                      }}
                      onDelete={(e) => handleDeleteFolder(folder.id, e)}
                      onTogglePin={(e) => handleTogglePin(folder.id, e)}
                      pinned={pinnedIds.has(folder.id)}
                      cleanupMode={cleanupMode}
                      cleanupChecked={cleanupSelected.has(folder.id)}
                      onCleanupToggle={(e) => {
                        e.stopPropagation();
                        setCleanupSelected((prev) => {
                          const next = new Set(prev);
                          if (next.has(folder.id)) next.delete(folder.id);
                          else next.add(folder.id);
                          return next;
                        });
                      }}
                    />
                  ))}
                </AnimatePresence>
              </div>
            )
          )}
        </div>

      </div>

      {/* Create Folder Modal */}
      {isCreateOpen && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
          <div className="bg-[#1C1C1C] border border-[#333] rounded-[10px] w-full max-w-sm p-6 shadow-2xl animate-in fade-in zoom-in duration-200">
            <div className="flex justify-between items-center mb-4">
              <h3 className="text-lg font-semibold text-white">Neuer Ordner</h3>
              <button onClick={() => setIsCreateOpen(false)} className="text-gray-400 hover:text-white">
                <X size={20} />
              </button>
            </div>

            <form onSubmit={handleCreateFolder}>
              <input
                autoFocus
                type="text"
                placeholder="Name des Ordners..."
                value={newFolderName}
                onChange={(e) => setNewFolderName(e.target.value)}
                className="w-full bg-[#242424] border border-[#333] text-white rounded-lg px-4 py-2.5 mb-4 focus:ring-2 focus:ring-[#5B9DFF] focus:border-transparent outline-none placeholder:text-gray-500"
              />

              <div className="flex justify-end gap-2">
                <button
                  type="button"
                  onClick={() => setIsCreateOpen(false)}
                  className="px-4 py-2 text-sm font-medium text-gray-300 hover:text-white transition-colors"
                >
                  Abbrechen
                </button>
                <button
                  type="submit"
                  disabled={!newFolderName.trim() || isCreating}
                  className="px-4 py-2 text-sm font-medium bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-lg transition-colors disabled:opacity-50 disabled:cursor-not-allowed flex items-center gap-2"
                >
                  {isCreating && <Loader2 size={14} className="animate-spin" />}
                  Erstellen
                </button>
              </div>
            </form>
          </div>
        </div>
      )}

      {/* Rename Folder Modal */}
      {isRenameOpen && folderToRename && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
          <div className="bg-[#1C1C1C] border border-[#333] rounded-[10px] w-full max-w-sm p-6 shadow-2xl animate-in fade-in zoom-in duration-200">
            <div className="flex justify-between items-center mb-4">
              <h3 className="text-lg font-semibold text-white">Ordner umbenennen</h3>
              <button
                onClick={() => {
                  setIsRenameOpen(false);
                  setFolderToRename(null);
                }}
                className="text-gray-400 hover:text-white"
              >
                <X size={20} />
              </button>
            </div>

            <form onSubmit={handleRenameFolder}>
              <input
                autoFocus
                type="text"
                placeholder="Neuer Name..."
                value={renameValue}
                onChange={(e) => setRenameValue(e.target.value)}
                className="w-full bg-[#242424] border border-[#333] text-white rounded-lg px-4 py-2.5 mb-4 focus:ring-2 focus:ring-[#5B9DFF] focus:border-transparent outline-none placeholder:text-gray-500"
              />

              <div className="flex justify-end gap-2">
                <button
                  type="button"
                  onClick={() => {
                    setIsRenameOpen(false);
                    setFolderToRename(null);
                  }}
                  className="px-4 py-2 text-sm font-medium text-gray-300 hover:text-white transition-colors"
                >
                  Abbrechen
                </button>
                <button
                  type="submit"
                  disabled={!renameValue.trim() || isRenaming || renameValue === folderToRename.name}
                  className="px-4 py-2 text-sm font-medium bg-[#5B9DFF] hover:bg-[#4A8AE6] text-white rounded-lg transition-colors disabled:opacity-50 disabled:cursor-not-allowed flex items-center gap-2"
                >
                  {isRenaming && <Loader2 size={14} className="animate-spin" />}
                  Speichern
                </button>
              </div>
            </form>
          </div>
        </div>
      )}

      {/* Selection Modal for AI-Summary */}
      {isSummaryOpen && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4 animate-in fade-in duration-200">
          <div className="bg-[#1C1C1C] border border-[#333] rounded-[10px] w-full max-w-md shadow-2xl p-6 transform scale-100 transition-all">
            <div className="flex justify-between items-center mb-6">
              <h2 className="text-xl font-bold text-white">Wähle einen Ordner</h2>
              <button onClick={() => setIsSummaryOpen(false)} className="text-gray-400 hover:text-white transition-colors">
                <X size={20} />
              </button>
            </div>

            <div className="flex flex-col gap-2 max-h-[300px] overflow-y-auto pr-1 custom-scrollbar">
              {folders.length === 0 ? (
                <p className="text-gray-500 text-center py-4">Keine Ordner verfügbar.</p>
              ) : (
                folders.map(folder => (
                  <button
                    key={folder.id}
                    onClick={() => handleFolderSelect(folder.id)}
                    className="flex items-center gap-3 p-3 rounded-[10px] hover:bg-[#242424] border border-transparent hover:border-[#333] transition-all text-left group"
                  >
                    <div className="p-2 bg-[#242424] group-hover:bg-[#333] rounded-lg transition-colors">
                      <FolderOpen size={20} className="text-[#5B9DFF]" />
                    </div>
                    <span className="text-gray-200 font-medium">{folder.name}</span>
                  </button>
                ))
              )}
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
