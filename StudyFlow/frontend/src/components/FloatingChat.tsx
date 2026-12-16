import React, { useState, useRef, useEffect } from 'react';
import { motion, AnimatePresence } from 'framer-motion';
import { MessageCircle, X, Send, Loader2, Maximize2, Minimize2, ImagePlus } from 'lucide-react';
import ReactMarkdown from 'react-markdown';
import remarkGfm from 'remark-gfm';
import remarkMath from 'remark-math';
import rehypeKatex from 'rehype-katex';
import 'katex/dist/katex.min.css';
import { OVERLAY_FLOATING_CHAT, OVERLAY_FLOATING_CHAT_DOCK } from '@/constants/overlayLayout';
import { renderMarkdownFence } from '@/components/markdownFence';
import { sanitizeDocumentMarkdown } from '@/lib/markdownHeadings';

interface ChatAttachment {
    id: string;
    name: string;
    mime_type: string;
    data_base64: string;
    previewUrl: string;
}

interface Message {
    role: 'user' | 'model';
    content: string;
    images?: { previewUrl: string; name: string }[];
}

const MAX_CHAT_IMAGES = 4;
const MAX_IMAGE_EDGE = 1600;

async function fileToChatAttachment(file: File): Promise<ChatAttachment> {
    const previewUrl = URL.createObjectURL(file);
    const dataUrl = await new Promise<string>((resolve, reject) => {
        const img = new Image();
        img.onload = () => {
            try {
                let { width, height } = img;
                const scale = Math.min(1, MAX_IMAGE_EDGE / Math.max(width, height, 1));
                width = Math.max(1, Math.round(width * scale));
                height = Math.max(1, Math.round(height * scale));
                const canvas = document.createElement('canvas');
                canvas.width = width;
                canvas.height = height;
                const ctx = canvas.getContext('2d');
                if (!ctx) {
                    reject(new Error('Canvas nicht verfügbar'));
                    return;
                }
                ctx.drawImage(img, 0, 0, width, height);
                // Prefer JPEG for screenshots (smaller); keep PNG for transparency-heavy images
                const preferPng = file.type === 'image/png' && file.size < 800_000;
                resolve(canvas.toDataURL(preferPng ? 'image/png' : 'image/jpeg', 0.85));
            } catch (err) {
                reject(err);
            }
        };
        img.onerror = () => reject(new Error('Bild konnte nicht geladen werden'));
        img.src = previewUrl;
    });
    const comma = dataUrl.indexOf(',');
    const header = dataUrl.slice(0, Math.max(0, comma));
    const data_base64 = dataUrl.slice(comma + 1);
    const mimeMatch = /data:([^;]+)/.exec(header);
    const mime_type = mimeMatch?.[1] || (file.type.startsWith('image/') ? file.type : 'image/jpeg');
    return {
        id: `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`,
        name: file.name || 'screenshot.png',
        mime_type,
        data_base64,
        previewUrl,
    };
}

interface FloatingChatProps {
    folderId: string;
    username: string;
    modelPreference?: string;
    activeFile?: any | null;
    onUpdateActiveFile?: (newContent: any) => Promise<void>;
    onApplyPatch?: (patch: DocumentPatch) => Promise<void>;
    onUndoLastPatch?: () => Promise<void>;
    canUndo?: boolean;
    onOpenChange?: (open: boolean, expanded: boolean) => void;
}

interface DocumentPatch {
    patch_description: string;
    apply_mode: 'append' | 'replace_section';
    section_hint?: string;
    new_text: string;
    confidence?: number;
}

function isPatchResponse(obj: any): obj is DocumentPatch {
    return obj && typeof obj === 'object' && typeof obj.new_text === 'string' && typeof obj.apply_mode === 'string';
}

function wantsDocumentEdit(text: string): boolean {
    return /\b(änder|aender|umschreib|ergänz|erganz|korrigier|füge|fuege|lösch|loesch|ersetze|kürze|kuerze|formulier)/i.test(text);
}

/** Repair classic UTF-8-as-Latin1 mojibake (PrÃ¤prozessor, â). */
function fixMojibake(text: string): string {
    if (!text || !/[ÃÂâ]/.test(text)) return text;
    try {
        const bytes = Uint8Array.from(Array.from(text, (ch) => ch.charCodeAt(0) & 0xff));
        const decoded = new TextDecoder("utf-8").decode(bytes);
        if (decoded.includes("�")) return text;
        return decoded;
    } catch {
        return text;
    }
}

export default function FloatingChat({ folderId, username, modelPreference, activeFile, onUpdateActiveFile, onApplyPatch, onUndoLastPatch, canUndo = false, onOpenChange }: FloatingChatProps) {
    const [isOpen, setIsOpen] = useState(false);
    const [isExpanded, setIsExpanded] = useState(false);
    const [editDocument, setEditDocument] = useState(false);
    const [messages, setMessages] = useState<Message[]>([
        { role: 'model', content: 'Hallo! Ich bin dein Blop KI-Assistent. Hast du Fragen zu den Dokumenten in diesem Ordner?' }
    ]);
    const [input, setInput] = useState('');
    const [attachments, setAttachments] = useState<ChatAttachment[]>([]);
    const [isLoading, setIsLoading] = useState(false);
    const [pendingPatch, setPendingPatch] = useState<DocumentPatch | null>(null);
    const [lastUsageInfo, setLastUsageInfo] = useState<string>('');
    const [vvOffset, setVvOffset] = useState({ top: 0, height: 0 });
    const messagesRef = useRef<HTMLDivElement>(null);
    const dockRef = useRef<HTMLDivElement>(null);
    const fileInputRef = useRef<HTMLInputElement>(null);
    const attachmentsRef = useRef<ChatAttachment[]>([]);
    attachmentsRef.current = attachments;

    /** Scroll only the messages pane — never scrollIntoView (that scrolls ancestors). */
    const scrollToBottom = () => {
        const el = messagesRef.current;
        if (!el) return;
        el.scrollTop = el.scrollHeight;
    };

    useEffect(() => {
        if (isOpen) scrollToBottom();
    }, [messages, isOpen, pendingPatch]);

    const onOpenChangeRef = useRef(onOpenChange);
    onOpenChangeRef.current = onOpenChange;
    useEffect(() => {
        onOpenChangeRef.current?.(isOpen, isExpanded);
    }, [isOpen, isExpanded]);

    // Keep the mobile chat sheet inside the visual viewport (keyboard-safe). Desktop untouched.
    useEffect(() => {
        if (!isOpen || typeof window === 'undefined') return;
        const vv = window.visualViewport;
        if (!vv) return;
        const sync = () => {
            if (window.innerWidth >= 768) {
                setVvOffset({ top: 0, height: 0 });
                return;
            }
            setVvOffset({ top: vv.offsetTop, height: vv.height });
        };
        sync();
        vv.addEventListener('resize', sync);
        vv.addEventListener('scroll', sync);
        return () => {
            vv.removeEventListener('resize', sync);
            vv.removeEventListener('scroll', sync);
        };
    }, [isOpen]);

    useEffect(() => {
        return () => {
            attachmentsRef.current.forEach((a) => {
                try { URL.revokeObjectURL(a.previewUrl); } catch { /* ignore */ }
            });
        };
    }, []);

    const handlePickImages = async (files: FileList | null) => {
        if (!files?.length) return;
        const remaining = MAX_CHAT_IMAGES - attachments.length;
        if (remaining <= 0) return;
        const picked = Array.from(files)
            .filter((f) => f.type.startsWith('image/'))
            .slice(0, remaining);
        if (!picked.length) return;
        try {
            const encoded = await Promise.all(picked.map(fileToChatAttachment));
            setAttachments((prev) => [...prev, ...encoded].slice(0, MAX_CHAT_IMAGES));
        } catch (err) {
            console.error(err);
            setMessages((prev) => [
                ...prev,
                { role: 'model', content: 'Bild konnte nicht geladen werden. Bitte versuche ein PNG/JPEG.' },
            ]);
        } finally {
            if (fileInputRef.current) fileInputRef.current.value = '';
        }
    };

    const removeAttachment = (id: string) => {
        setAttachments((prev) => {
            const target = prev.find((a) => a.id === id);
            if (target) {
                try { URL.revokeObjectURL(target.previewUrl); } catch { /* ignore */ }
            }
            return prev.filter((a) => a.id !== id);
        });
    };

    const handleSend = async () => {
        if ((!input.trim() && attachments.length === 0) || isLoading) return;

        const userMsg = input.trim();
        const pendingImages = attachments;
        setInput('');
        setAttachments([]);
        if (fileInputRef.current) fileInputRef.current.value = '';

        const newMessages: Message[] = [
            ...messages,
            {
                role: 'user',
                content: userMsg || (pendingImages.length ? '📎 Bild angehängt' : ''),
                images: pendingImages.map((a) => ({ previewUrl: a.previewUrl, name: a.name })),
            },
        ];
        setMessages(newMessages);
        setIsLoading(true);

        const requestBody = {
            username,
            folder_id: folderId,
            file_id: activeFile?.id,
            message: userMsg || 'Bitte schau dir das/die angehängte(n) Bild(er) an und erkläre, was du siehst.',
            history: messages.filter(m => m.role !== 'model' || m.content !== 'Hallo! Ich bin dein Blop KI-Assistent. Hast du Fragen zu den Dokumenten in diesem Ordner?'),
            model_preference: modelPreference || null,
            active_file: activeFile || null,
            images: pendingImages.map((a) => ({
                mime_type: a.mime_type,
                data_base64: a.data_base64,
                name: a.name,
            })),
        };

        try {
            const hasTextDocument = activeFile && typeof activeFile.content === 'string';
            const usePatch = Boolean(hasTextDocument && (editDocument || wantsDocumentEdit(userMsg)));

            if (usePatch) {
                const res = await fetch('/api/ai/document-chat', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify(requestBody),
                });
                let errData = null;
                if (!res.ok) {
                    try { errData = await res.json(); } catch (_) {}
                    if (res.status === 402 || errData?.detail?.includes?.("Nicht genügend Tokens")) {
                        throw new Error(errData?.detail || "Nicht genügend Tokens. Bitte lade dein Abo in den Einstellungen auf!");
                    }
                    if (errData?.detail === "NO_API_KEY_FOUND") throw new Error("Serverfehler: Der AI Key wurde vom Administrator nicht konfiguriert.");
                    throw new Error(typeof errData?.detail === 'string' ? errData.detail : 'Netzwerkfehler');
                }
                const data = await res.json();
                if (typeof data?.tokens_charged === 'number') {
                    setLastUsageInfo(`Modell: ${data.used_model || 'auto'} · -${data.tokens_charged} Tokens`);
                    window.dispatchEvent(new Event('blop_tokens_updated'));
                }
                if (data?.patch && isPatchResponse(data.patch)) {
                    setPendingPatch(data.patch);
                    setMessages([...newMessages, {
                        role: 'model',
                        content: `Vorschlag: **${data.patch.patch_description || 'Dokumentänderung'}**\n\n${data.patch.new_text.substring(0, 1400)}${data.patch.new_text.length > 1400 ? '\n\n…(gekürzt)' : ''}`,
                    }]);
                } else {
                    const reply = typeof data?.reply === 'string' && data.reply.trim()
                        ? data.reply
                        : 'Ich konnte keine Dokumentänderung vorschlagen. Formuliere die Änderung genauer, oder schalte „Dokument ändern“ aus und stell die Frage normal.';
                    setMessages([...newMessages, { role: 'model', content: reply }]);
                }
                return;
            }

            // General chat: use streaming endpoint
            const res = await fetch('/api/ai/chat/stream', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(requestBody),
            });

            if (!res.ok) {
                let errData = null;
                try { errData = await res.json(); } catch (_) {}
                if (res.status === 402 || errData?.detail?.includes?.("Nicht genügend Tokens")) {
                    throw new Error(errData?.detail || "Nicht genügend Tokens. Bitte lade dein Abo in den Einstellungen auf!");
                }
                if (errData?.detail === "NO_API_KEY_FOUND") throw new Error("Serverfehler: Der AI Key wurde vom Administrator nicht konfiguriert.");
                throw new Error(typeof errData?.detail === 'string' ? errData.detail : 'Netzwerkfehler');
            }

            // Add a placeholder message and fill it as chunks arrive
            const aiMsgIndex = newMessages.length;
            setMessages([...newMessages, { role: 'model', content: '' }]);

            const reader = res.body!.getReader();
            const decoder = new TextDecoder("utf-8");
            let streamedContent = '';
            let buffer = '';

            while (true) {
                const { done, value } = await reader.read();
                if (done) break;
                buffer += decoder.decode(value, { stream: true });
                const lines = buffer.split('\n');
                buffer = lines.pop() ?? '';

                for (const line of lines) {
                    if (!line.startsWith('data: ')) continue;
                    const payload = line.slice(6).trim();
                    if (!payload) continue;
                    let data: any;
                    try { data = JSON.parse(payload); } catch { continue; }

                    if (data.error) throw new Error(fixMojibake(String(data.error)));

                    if (data.text) {
                        streamedContent = fixMojibake(streamedContent + data.text);
                        setMessages(prev => {
                            const updated = [...prev];
                            updated[aiMsgIndex] = { role: 'model', content: streamedContent };
                            return updated;
                        });
                    }

                    if (data.done) {
                        if (typeof data.tokens_charged === 'number') {
                            setLastUsageInfo(`Modell: ${data.used_model || 'auto'} · -${data.tokens_charged} Tokens`);
                            window.dispatchEvent(new Event('blop_tokens_updated'));
                        }
                    }
                }
            }

            // Check if the full streamed content is a JSON file-update action
            try {
                let jsonStr = streamedContent.trim();
                if (jsonStr.startsWith('```json')) jsonStr = jsonStr.slice(7);
                if (jsonStr.startsWith('```')) jsonStr = jsonStr.slice(3);
                if (jsonStr.endsWith('```')) jsonStr = jsonStr.slice(0, -3);
                const jsonObj = JSON.parse(jsonStr.trim());
                if (jsonObj?.blop_action === "update_file" && onUpdateActiveFile) {
                    await onUpdateActiveFile(jsonObj.new_content);
                    setMessages([...newMessages, { role: 'model', content: `Ich habe das Dokument "${activeFile?.name}" für dich aktualisiert! ✨` }]);
                }
            } catch { /* normal text reply */ }

        } catch (error: any) {
            console.error(error);
            setMessages(prev => {
                // Replace empty placeholder if it exists, otherwise append
                const last = prev[prev.length - 1];
                if (last?.role === 'model' && last.content === '') {
                    return [...prev.slice(0, -1), { role: 'model', content: error.message || 'Verbindungsfehler. Bitte versuche es erneut.' }];
                }
                return [...prev, { role: 'model', content: error.message || 'Verbindungsfehler. Bitte versuche es erneut.' }];
            });
        } finally {
            setIsLoading(false);
        }
    };

    const handleApplyPatch = async () => {
        if (!pendingPatch || !onApplyPatch) return;
        setIsLoading(true);
        try {
            await onApplyPatch(pendingPatch);
            setMessages((prev) => [...prev, { role: 'model', content: 'Änderung übernommen und gespeichert. ✅' }]);
            setPendingPatch(null);
        } catch (error: any) {
            setMessages((prev) => [...prev, { role: 'model', content: error?.message || 'Patch konnte nicht angewendet werden.' }]);
        } finally {
            setIsLoading(false);
        }
    };

    const handleRejectPatch = () => {
        if (!pendingPatch) return;
        setPendingPatch(null);
        setMessages((prev) => [...prev, { role: 'model', content: 'Änderung verworfen.' }]);
    };

    const mobileVvStyle =
        vvOffset.height > 0 && typeof window !== 'undefined' && window.innerWidth < 768
            ? {
                  top: Math.max(8, vvOffset.top + 8),
                  height: Math.max(240, vvOffset.height - 16),
                  bottom: 'auto' as const,
              }
            : undefined;

    return (
        <>
            <AnimatePresence>
                {isOpen && (
                    <motion.div
                        key="chat-dock"
                        ref={dockRef}
                        initial={{ opacity: 0, x: 40 }}
                        animate={{ opacity: 1, x: 0 }}
                        exit={{ opacity: 0, x: 40 }}
                        transition={{ type: 'spring', damping: 28, stiffness: 320 }}
                        className={`${OVERLAY_FLOATING_CHAT_DOCK} ${isExpanded ? 'md:w-[min(100vw-1.25rem,40rem)]' : ''}`}
                        style={mobileVvStyle}
                        role="dialog"
                        aria-label="Blop KI-Assistent"
                    >
                        {/* 1. Fixed header */}
                        <div className="ai-chat-header flex h-[52px] shrink-0 items-center justify-between gap-2 border-b border-white/[0.08] bg-[#181B24] px-4">
                            <div className="flex min-w-0 items-center gap-2.5">
                                <div className="flex h-8 w-8 shrink-0 items-center justify-center rounded-full bg-[#5B9DFF]/15 text-[#5B9DFF] ring-1 ring-[#5B9DFF]/25">
                                    <MessageCircle size={16} />
                                </div>
                                <div className="min-w-0">
                                    <h3 className="truncate text-sm font-semibold text-white">Blop KI-Assistent</h3>
                                    <p className="hidden truncate text-[10px] text-gray-500 md:block">Rechts am Rand · zum Ordner fragen</p>
                                </div>
                            </div>
                            <div className="flex shrink-0 items-center gap-1">
                                {canUndo ? (
                                    <button
                                        type="button"
                                        disabled={isLoading}
                                        onClick={async () => {
                                            if (!onUndoLastPatch) return;
                                            setIsLoading(true);
                                            try {
                                                await onUndoLastPatch();
                                                setMessages((prev) => [...prev, { role: 'model', content: 'Letzte Änderung rückgängig gemacht.' }]);
                                            } catch (e: any) {
                                                setMessages((prev) => [...prev, { role: 'model', content: e?.message || 'Rückgängig fehlgeschlagen.' }]);
                                            } finally {
                                                setIsLoading(false);
                                            }
                                        }}
                                        className="rounded-lg border border-[#3A4558] px-2 py-1 text-[11px] text-gray-300 hover:bg-[#243044] hover:text-white disabled:opacity-40"
                                    >
                                        Rückgängig
                                    </button>
                                ) : null}
                                <button
                                    type="button"
                                    onClick={() => setIsExpanded(!isExpanded)}
                                    className="hidden rounded-lg p-1.5 text-gray-400 hover:bg-[#243044] hover:text-white md:inline-flex"
                                    aria-label={isExpanded ? 'Schmaler' : 'Breiter'}
                                >
                                    {isExpanded ? <Minimize2 size={16} /> : <Maximize2 size={16} />}
                                </button>
                                <button
                                    type="button"
                                    onClick={() => setIsOpen(false)}
                                    className="rounded-lg p-1.5 text-gray-400 hover:bg-[#243044] hover:text-white"
                                    aria-label="Schließen"
                                >
                                    <X size={16} />
                                </button>
                            </div>
                        </div>

                        {/* 2. Scrollable messages */}
                        <div
                            ref={messagesRef}
                            className="ai-chat-messages custom-scrollbar flex min-h-0 flex-1 flex-col gap-3 overflow-y-auto bg-[#0E1117] p-4"
                        >
                            {messages.map((msg, index) => (
                                <div key={index} className={`flex ${msg.role === 'user' ? 'justify-end' : 'justify-start'}`}>
                                    <div
                                        className={`max-w-[88%] rounded-2xl px-3.5 py-3 ${msg.role === 'user'
                                            ? 'rounded-tr-md bg-[#5B9DFF] text-white'
                                            : 'rounded-tl-md border border-[#2A3140] bg-[#1A1F2A] text-gray-100'
                                            }`}
                                    >
                                        {msg.role === 'model' ? (
                                            <div className="prose prose-invert prose-blop max-w-none text-sm leading-relaxed prose-p:my-2 prose-ul:my-2 prose-ol:my-2 prose-li:my-0.5 prose-pre:border prose-pre:border-[#2A3140] prose-pre:bg-[#12141A] prose-code:text-[#9EC5FF] [&_.katex-display]:my-3 [&_.katex-display]:overflow-x-auto">
                                                <ReactMarkdown
                                                    remarkPlugins={[remarkMath, remarkGfm]}
                                                    rehypePlugins={[
                                                        [
                                                            rehypeKatex,
                                                            { throwOnError: false, strict: false, errorColor: "#9CA3AF" },
                                                        ],
                                                    ]}
                                                    components={{
                                                        pre: ({ children: kids }) => <>{kids}</>,
                                                        code: ({ className, children: kids }) =>
                                                            renderMarkdownFence(className, kids),
                                                    }}
                                                >
                                                    {sanitizeDocumentMarkdown(msg.content)}
                                                </ReactMarkdown>
                                            </div>
                                        ) : (
                                            <div className="space-y-2">
                                                {msg.images?.length ? (
                                                    <div className="flex flex-wrap gap-1.5">
                                                        {msg.images.map((img, i) => (
                                                            <a
                                                                key={`${img.previewUrl}-${i}`}
                                                                href={img.previewUrl}
                                                                target="_blank"
                                                                rel="noreferrer"
                                                                className="block overflow-hidden rounded-lg border border-white/20 bg-black/20"
                                                                title={img.name}
                                                            >
                                                                {/* eslint-disable-next-line @next/next/no-img-element */}
                                                                <img
                                                                    src={img.previewUrl}
                                                                    alt={img.name}
                                                                    className="max-h-28 max-w-[140px] object-cover"
                                                                />
                                                            </a>
                                                        ))}
                                                    </div>
                                                ) : null}
                                                {msg.content ? (
                                                    <p className="whitespace-pre-wrap text-sm">{msg.content}</p>
                                                ) : null}
                                            </div>
                                        )}
                                    </div>
                                </div>
                            ))}
                            {isLoading && (
                                <div className="flex justify-start">
                                    <div className="flex items-center gap-2 rounded-2xl rounded-tl-md border border-[#2A3140] bg-[#1A1F2A] px-3.5 py-3 text-gray-400">
                                        <Loader2 size={16} className="animate-spin text-[#5B9DFF]" />
                                        <span className="text-sm">Denkt nach…</span>
                                    </div>
                                </div>
                            )}
                            {pendingPatch && (
                                <div className="rounded-xl border border-[#5B9DFF]/35 bg-[#152033] p-3">
                                    <p className="mb-2 text-xs text-gray-300">Vorgeschlagene Dokumentänderung bereit.</p>
                                    <div className="flex gap-2">
                                        <button
                                            type="button"
                                            onClick={handleApplyPatch}
                                            disabled={isLoading}
                                            className="rounded-lg bg-[#5B9DFF] px-3 py-1.5 text-xs text-white hover:bg-[#4A8AE6] disabled:opacity-50"
                                        >
                                            Übernehmen
                                        </button>
                                        <button
                                            type="button"
                                            onClick={handleRejectPatch}
                                            disabled={isLoading}
                                            className="rounded-lg bg-[#243044] px-3 py-1.5 text-xs text-gray-200 hover:bg-[#2E3A4F] disabled:opacity-50"
                                        >
                                            Verwerfen
                                        </button>
                                    </div>
                                </div>
                            )}
                        </div>

                        {/* 3. Fixed footer */}
                        <div className="ai-chat-footer flex shrink-0 flex-col gap-2 border-t border-white/[0.08] bg-[#181B24] px-4 py-3 pb-4">
                            {activeFile && typeof activeFile.content === 'string' ? (
                                <button
                                    type="button"
                                    onClick={() => setEditDocument((v) => !v)}
                                    className={`inline-flex items-center gap-2 rounded-full border px-2.5 py-1 text-[11px] transition-colors ${
                                        editDocument
                                            ? 'border-[#5B9DFF]/40 bg-[#5B9DFF]/15 text-[#9EC5FF]'
                                            : 'border-[#3A4558] bg-transparent text-gray-400 hover:border-[#5B9DFF]/30'
                                    }`}
                                >
                                    <span className={`h-1.5 w-1.5 rounded-full ${editDocument ? 'bg-[#5B9DFF]' : 'bg-gray-500'}`} />
                                    Dokument ändern
                                </button>
                            ) : null}
                            {attachments.length > 0 ? (
                                <div className="flex flex-wrap gap-2">
                                    {attachments.map((a) => (
                                        <div
                                            key={a.id}
                                            className="group relative h-14 w-14 overflow-hidden rounded-lg border border-[#3A4558] bg-[#0E1117]"
                                        >
                                            {/* eslint-disable-next-line @next/next/no-img-element */}
                                            <img src={a.previewUrl} alt={a.name} className="h-full w-full object-cover" />
                                            <button
                                                type="button"
                                                onClick={() => removeAttachment(a.id)}
                                                className="absolute right-0.5 top-0.5 flex h-5 w-5 items-center justify-center rounded-full bg-black/70 text-white opacity-90 hover:bg-black"
                                                aria-label="Bild entfernen"
                                            >
                                                <X size={12} />
                                            </button>
                                        </div>
                                    ))}
                                </div>
                            ) : null}
                            <form
                                onSubmit={(e) => { e.preventDefault(); handleSend(); }}
                                className="flex items-end gap-2"
                            >
                                <input
                                    ref={fileInputRef}
                                    type="file"
                                    accept="image/png,image/jpeg,image/webp,image/gif,image/*"
                                    multiple
                                    className="hidden"
                                    onChange={(e) => handlePickImages(e.target.files)}
                                />
                                <button
                                    type="button"
                                    onClick={() => fileInputRef.current?.click()}
                                    disabled={isLoading || attachments.length >= MAX_CHAT_IMAGES}
                                    className="flex h-[48px] w-[48px] shrink-0 items-center justify-center rounded-xl border border-[#2A3140] bg-[#0E1117] text-gray-300 transition-colors hover:border-[#5B9DFF]/40 hover:text-[#9EC5FF] disabled:cursor-not-allowed disabled:opacity-40"
                                    title="Screenshot / Bild anhängen"
                                    aria-label="Bild anhängen"
                                >
                                    <ImagePlus size={18} />
                                </button>
                                <textarea
                                    value={input}
                                    onChange={(e) => setInput(e.target.value)}
                                    onKeyDown={(e) => {
                                        if (e.key === 'Enter' && !e.shiftKey) {
                                            e.preventDefault();
                                            handleSend();
                                        }
                                    }}
                                    onPaste={(e) => {
                                        const items = Array.from(e.clipboardData?.items || []);
                                        const imageFiles = items
                                            .filter((it) => it.type.startsWith('image/'))
                                            .map((it) => it.getAsFile())
                                            .filter((f): f is File => !!f);
                                        if (!imageFiles.length) return;
                                        e.preventDefault();
                                        const dt = new DataTransfer();
                                        imageFiles.forEach((f) => dt.items.add(f));
                                        void handlePickImages(dt.files);
                                    }}
                                    placeholder={editDocument ? 'Beschreibe die Änderung am Dokument…' : 'Frage etwas oder hänge einen Screenshot an…'}
                                    className="custom-scrollbar max-h-32 min-h-[48px] flex-1 resize-none rounded-xl border border-[#2A3140] bg-[#0E1117] px-3.5 py-3 text-sm text-white focus:border-[#5B9DFF]/50 focus:outline-none focus:ring-2 focus:ring-[#5B9DFF]/40"
                                    rows={1}
                                />
                                <button
                                    type="submit"
                                    disabled={(!input.trim() && attachments.length === 0) || isLoading}
                                    className="flex h-[48px] w-[48px] shrink-0 items-center justify-center rounded-xl bg-[#5B9DFF] p-3 text-white transition-colors hover:bg-[#4A8AE6] disabled:cursor-not-allowed disabled:opacity-50"
                                >
                                    <Send size={18} className={input.trim() || attachments.length ? 'translate-x-0.5' : ''} />
                                </button>
                            </form>
                            {lastUsageInfo ? (
                                <p className="text-center text-[10px] text-gray-500">{lastUsageInfo}</p>
                            ) : null}
                        </div>
                    </motion.div>
                )}
            </AnimatePresence>

            {!isOpen ? (
                <motion.div
                    initial={{ opacity: 0, y: 50 }}
                    animate={{ opacity: 1, y: 0 }}
                    className={OVERLAY_FLOATING_CHAT}
                >
                    <motion.button
                        whileHover={{ scale: 1.05 }}
                        whileTap={{ scale: 0.95 }}
                        onClick={() => setIsOpen(true)}
                        className="flex items-center justify-center rounded-full border border-[#5B9DFF]/30 bg-[#5B9DFF] p-4 text-white shadow-xl hover:bg-[#4A8AE6]"
                        aria-label="Chat öffnen"
                    >
                        <MessageCircle size={24} />
                    </motion.button>
                </motion.div>
            ) : null}
        </>
    );
}
