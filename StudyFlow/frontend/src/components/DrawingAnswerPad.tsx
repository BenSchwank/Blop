"use client";

import React, { useEffect, useRef, useState } from "react";
import { Eraser, ImageIcon, Loader2, PenLine, Trash2, Upload } from "lucide-react";

export type DrawingGradeResult = {
    correct: boolean;
    score: number;
    feedback: string;
    matched_rubric?: string[];
};

export type DrawingSubmitPayload = { ink_png_base64?: string; image_base64?: string };

type Props = {
    allowUpload?: boolean;
    disabled?: boolean;
    busy?: boolean;
    uploadOnly?: boolean;
    submitLabel?: string;
    uploadLabel?: string;
    onSubmit: (payload: DrawingSubmitPayload) => void;
};

const BG = "#0E1117";
const INK = "#E8EEF8";
const MAX_EDGE = 1024;

function fileToDataUrl(file: File): Promise<string> {
    return new Promise((resolve, reject) => {
        const reader = new FileReader();
        reader.onload = () => {
            const raw = String(reader.result || "");
            if (!raw.startsWith("data:")) {
                reject(new Error("Datei konnte nicht gelesen werden."));
                return;
            }
            resolve(raw);
        };
        reader.onerror = () => reject(new Error("Datei lesen fehlgeschlagen."));
        reader.readAsDataURL(file);
    });
}

function splitDataUrl(dataUrl: string): { mime: string; b64: string } | null {
    const raw = (dataUrl || "").trim();
    const marker = ";base64,";
    const idx = raw.indexOf(marker);
    if (idx < 0) return null;
    const header = raw.slice(0, idx);
    const b64 = raw.slice(idx + marker.length).replace(/\s/g, "");
    if (!b64 || b64.length < 32) return null;
    const mimeMatch = /^data:([^;,]+)/.exec(header);
    return { mime: mimeMatch?.[1] || "image/jpeg", b64 };
}

function blobToDataUrl(blob: Blob): Promise<string> {
    return new Promise((resolve, reject) => {
        const reader = new FileReader();
        reader.onload = () => resolve(String(reader.result || ""));
        reader.onerror = () => reject(new Error("Export fehlgeschlagen."));
        reader.readAsDataURL(blob);
    });
}

/** Prefer raw FileReader for normal camera JPEGs — no canvas encode needed. */
async function encodeUploadFile(file: File): Promise<{ b64: string; mime: string; preview: string }> {
    const nameOk = /\.(jpe?g|png|webp|gif|bmp)$/i.test(file.name);
    const typeOk = !file.type || file.type.startsWith("image/");
    if (!typeOk && !nameOk) {
        throw new Error("Bitte ein Bild (JPG/PNG/WebP) wählen.");
    }
    if (!file.size) throw new Error("Leere Datei.");
    if (file.size > 8 * 1024 * 1024) {
        throw new Error("Foto zu groß (max. 8 MB). Bitte näher ran oder als JPG speichern.");
    }

    // Path A: raw base64 (most reliable on mobile)
    const rawDataUrl = await fileToDataUrl(file);
    const rawParts = splitDataUrl(rawDataUrl);
    if (!rawParts) throw new Error("Bild konnte nicht gelesen werden.");

    // Small / already-jpeg enough → send as-is
    const isJpeg = /jpe?g/i.test(rawParts.mime) || /\.jpe?g$/i.test(file.name);
    const isPng = /png/i.test(rawParts.mime) || /\.png$/i.test(file.name);
    if ((isJpeg || isPng) && file.size <= 2.5 * 1024 * 1024) {
        return { b64: rawParts.b64, mime: rawParts.mime, preview: rawDataUrl };
    }

    // Path B: downscale via canvas when large
    const objectUrl = URL.createObjectURL(file);
    try {
        const img = await new Promise<HTMLImageElement>((resolve, reject) => {
            const el = new Image();
            el.onload = () => resolve(el);
            el.onerror = () => reject(new Error("Bild konnte nicht geladen werden. Bitte JPG verwenden."));
            el.src = objectUrl;
        });
        const w0 = img.naturalWidth || img.width;
        const h0 = img.naturalHeight || img.height;
        if (!w0 || !h0) {
            // Dimensions unknown — still send raw if under 4MB
            if (file.size <= 4 * 1024 * 1024) {
                return { b64: rawParts.b64, mime: rawParts.mime, preview: rawDataUrl };
            }
            throw new Error("Ungültiges Bild — bitte als JPG speichern.");
        }
        const scale = Math.min(1, MAX_EDGE / Math.max(w0, h0));
        const w = Math.max(1, Math.round(w0 * scale));
        const h = Math.max(1, Math.round(h0 * scale));
        const canvas = document.createElement("canvas");
        canvas.width = w;
        canvas.height = h;
        const ctx = canvas.getContext("2d", { alpha: false });
        if (!ctx) {
            return { b64: rawParts.b64, mime: rawParts.mime, preview: rawDataUrl };
        }
        ctx.fillStyle = "#ffffff";
        ctx.fillRect(0, 0, w, h);
        ctx.drawImage(img, 0, 0, w, h);

        const blob: Blob | null = await new Promise((resolve) => {
            try {
                canvas.toBlob((b) => resolve(b), "image/jpeg", 0.8);
            } catch {
                resolve(null);
            }
        });
        if (blob && blob.size > 0) {
            const dataUrl = await blobToDataUrl(blob);
            const parts = splitDataUrl(dataUrl);
            if (parts) return { b64: parts.b64, mime: "image/jpeg", preview: dataUrl };
        }

        // Canvas encode failed → raw fallback
        if (file.size <= 4 * 1024 * 1024) {
            return { b64: rawParts.b64, mime: rawParts.mime, preview: rawDataUrl };
        }
        throw new Error("Bild zu groß — bitte als kleineres JPG speichern.");
    } finally {
        URL.revokeObjectURL(objectUrl);
    }
}

function canvasHasInk(canvas: HTMLCanvasElement): boolean {
    const ctx = canvas.getContext("2d");
    if (!ctx || canvas.width < 2 || canvas.height < 2) return false;
    try {
        const { width: w, height: h } = canvas;
        // Sample a grid — look for pixels brighter than dark background
        const stepX = Math.max(1, Math.floor(w / 40));
        const stepY = Math.max(1, Math.floor(h / 30));
        for (let y = 0; y < h; y += stepY) {
            for (let x = 0; x < w; x += stepX) {
                const d = ctx.getImageData(x, y, 1, 1).data;
                const lum = (d[0] + d[1] + d[2]) / 3;
                if (lum > 50) return true;
            }
        }
    } catch {
        // If sampling fails, trust the ink flag
        return false;
    }
    return false;
}

async function exportCanvasInk(canvas: HTMLCanvasElement): Promise<string | null> {
    if (canvas.width < 2 || canvas.height < 2) return null;

    // Downscale for reliable encode on mobile
    const maxEdge = 900;
    const scale = Math.min(1, maxEdge / Math.max(canvas.width, canvas.height));
    const tw = Math.max(1, Math.round(canvas.width * scale));
    const th = Math.max(1, Math.round(canvas.height * scale));
    const out = document.createElement("canvas");
    out.width = tw;
    out.height = th;
    const ex = out.getContext("2d", { alpha: false });
    if (!ex) return null;
    ex.fillStyle = "#ffffff";
    ex.fillRect(0, 0, tw, th);
    ex.drawImage(canvas, 0, 0, tw, th);

    // Dark-bg + light strokes → black ink on white
    try {
        const img = ex.getImageData(0, 0, tw, th);
        const d = img.data;
        for (let i = 0; i < d.length; i += 4) {
            const lum = (d[i] + d[i + 1] + d[i + 2]) / 3;
            if (lum > 45) {
                d[i] = 15;
                d[i + 1] = 15;
                d[i + 2] = 15;
            } else {
                d[i] = 255;
                d[i + 1] = 255;
                d[i + 2] = 255;
            }
            d[i + 3] = 255;
        }
        ex.putImageData(img, 0, 0);
    } catch {
        /* keep composite as drawn */
    }

    // Prefer toBlob (more reliable than toDataURL on some browsers)
    const blob: Blob | null = await new Promise((resolve) => {
        try {
            out.toBlob((b) => resolve(b), "image/png");
        } catch {
            resolve(null);
        }
    });
    if (blob && blob.size > 0) {
        const dataUrl = await blobToDataUrl(blob);
        const parts = splitDataUrl(dataUrl);
        if (parts) return parts.b64;
    }

    try {
        const dataUrl = out.toDataURL("image/jpeg", 0.85);
        const parts = splitDataUrl(dataUrl);
        if (parts) return parts.b64;
    } catch {
        /* fall through */
    }
    return null;
}

/** Canvas sketch pad + optional image upload for Smart Learning drawing / handwriting answers. */
export default function DrawingAnswerPad({
    allowUpload = true,
    disabled = false,
    busy = false,
    uploadOnly = false,
    submitLabel = "Zeichnung prüfen",
    uploadLabel = "Foto der Handschrift",
    onSubmit,
}: Props) {
    const canvasRef = useRef<HTMLCanvasElement | null>(null);
    const dprRef = useRef(1);
    const drawing = useRef(false);
    const lastPt = useRef<{ x: number; y: number } | null>(null);
    const [tool, setTool] = useState<"pen" | "eraser">("pen");
    const [hasInk, setHasInk] = useState(false);
    const [uploadPreview, setUploadPreview] = useState<string | null>(null);
    const [uploadB64, setUploadB64] = useState<string | null>(null);
    const [localError, setLocalError] = useState("");
    const [uploadBusy, setUploadBusy] = useState(false);
    const [dragOver, setDragOver] = useState(false);
    const [exporting, setExporting] = useState(false);
    const fileRef = useRef<HTMLInputElement | null>(null);
    const initedRef = useRef(false);

    const setupCanvas = () => {
        const canvas = canvasRef.current;
        if (!canvas) return;
        const parent = canvas.parentElement;
        const cssW = Math.max(280, parent?.clientWidth || 480);
        const cssH = 280;
        const dpr = Math.min(window.devicePixelRatio || 1, 2);
        dprRef.current = dpr;
        canvas.width = Math.floor(cssW * dpr);
        canvas.height = Math.floor(cssH * dpr);
        canvas.style.width = `${cssW}px`;
        canvas.style.height = `${cssH}px`;
        const ctx = canvas.getContext("2d");
        if (!ctx) return;
        ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
        ctx.fillStyle = BG;
        ctx.fillRect(0, 0, cssW, cssH);
        setHasInk(false);
    };

    // Init once — do NOT re-blank on parent re-renders
    useEffect(() => {
        if (uploadOnly) return;
        const t = window.setTimeout(() => {
            if (!initedRef.current) {
                setupCanvas();
                initedRef.current = true;
            }
        }, 30);
        return () => window.clearTimeout(t);
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [uploadOnly]);

    const cssPos = (clientX: number, clientY: number) => {
        const canvas = canvasRef.current!;
        const rect = canvas.getBoundingClientRect();
        return { x: clientX - rect.left, y: clientY - rect.top };
    };

    const strokeTo = (x: number, y: number, start: boolean) => {
        const canvas = canvasRef.current;
        const ctx = canvas?.getContext("2d");
        if (!canvas || !ctx) return;
        const dpr = dprRef.current;
        ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
        ctx.lineCap = "round";
        ctx.lineJoin = "round";
        ctx.lineWidth = tool === "eraser" ? 18 : 3;
        ctx.strokeStyle = tool === "eraser" ? BG : INK;
        ctx.globalCompositeOperation = "source-over";
        if (start || !lastPt.current) {
            ctx.beginPath();
            ctx.moveTo(x, y);
            ctx.lineTo(x + 0.01, y);
            ctx.stroke();
        } else {
            ctx.beginPath();
            ctx.moveTo(lastPt.current.x, lastPt.current.y);
            ctx.lineTo(x, y);
            ctx.stroke();
        }
        lastPt.current = { x, y };
        if (tool === "pen") setHasInk(true);
    };

    const onPointerDown = (e: React.PointerEvent<HTMLCanvasElement>) => {
        if (disabled || busy || uploadB64) return;
        e.preventDefault();
        try {
            e.currentTarget.setPointerCapture(e.pointerId);
        } catch {
            /* ignore */
        }
        drawing.current = true;
        const p = cssPos(e.clientX, e.clientY);
        lastPt.current = null;
        strokeTo(p.x, p.y, true);
    };

    const onPointerMove = (e: React.PointerEvent<HTMLCanvasElement>) => {
        if (!drawing.current || disabled || busy || uploadB64) return;
        e.preventDefault();
        const p = cssPos(e.clientX, e.clientY);
        strokeTo(p.x, p.y, false);
    };

    const onPointerUp = (e: React.PointerEvent<HTMLCanvasElement>) => {
        if (!drawing.current) return;
        drawing.current = false;
        lastPt.current = null;
        try {
            e.currentTarget.releasePointerCapture(e.pointerId);
        } catch {
            /* ignore */
        }
        // Re-confirm ink from pixels (covers edge cases)
        const canvas = canvasRef.current;
        if (canvas && canvasHasInk(canvas)) setHasInk(true);
    };

    const clearAll = () => {
        setLocalError("");
        setUploadPreview(null);
        setUploadB64(null);
        if (fileRef.current) fileRef.current.value = "";
        if (!uploadOnly) {
            initedRef.current = true;
            setupCanvas();
        }
    };

    const onPickFile = async (file: File | null) => {
        if (!file || !allowUpload) return;
        setLocalError("");
        setUploadBusy(true);
        try {
            const { b64, preview } = await encodeUploadFile(file);
            setUploadB64(b64);
            setUploadPreview(preview);
            setHasInk(false);
        } catch (err) {
            setUploadB64(null);
            setUploadPreview(null);
            setLocalError(err instanceof Error ? err.message : "Upload fehlgeschlagen.");
        } finally {
            setUploadBusy(false);
            if (fileRef.current) fileRef.current.value = "";
        }
    };

    const canSubmit =
        !disabled && !busy && !uploadBusy && !exporting && (!!uploadB64 || (!uploadOnly && hasInk));

    const handleSubmit = async () => {
        setLocalError("");
        if (uploadB64) {
            onSubmit({ image_base64: uploadB64 });
            return;
        }
        if (uploadOnly) {
            setLocalError("Bitte zuerst ein Foto der Handschrift hochladen.");
            return;
        }
        const canvas = canvasRef.current;
        if (!canvas) {
            setLocalError("Zeichenfläche nicht bereit — Seite neu laden.");
            return;
        }
        // Detect ink even if React state lagged
        const inkPresent = hasInk || canvasHasInk(canvas);
        if (!inkPresent) {
            setLocalError("Bitte zuerst zeichnen oder ein Foto hochladen.");
            return;
        }
        setExporting(true);
        try {
            const ink = await exportCanvasInk(canvas);
            if (!ink) {
                setLocalError("Zeichnung konnte nicht exportiert werden. Bitte Foto hochladen.");
                return;
            }
            onSubmit({ ink_png_base64: ink });
        } catch {
            setLocalError("Export fehlgeschlagen — bitte Foto der Handschrift hochladen.");
        } finally {
            setExporting(false);
        }
    };

    const openPicker = () => {
        if (disabled || busy || uploadBusy) return;
        fileRef.current?.click();
    };

    return (
        <div className="space-y-3">
            <div className="flex flex-wrap gap-2 items-center">
                {!uploadOnly ? (
                    <>
                        <button
                            type="button"
                            disabled={disabled || busy || !!uploadB64}
                            onClick={() => setTool("pen")}
                            className={`inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs border ${
                                tool === "pen"
                                    ? "bg-[#5B9DFF]/20 border-[#5B9DFF]/50 text-[#9EC5FF]"
                                    : "border-[#2A3140] text-gray-400"
                            }`}
                        >
                            <PenLine size={14} /> Stift
                        </button>
                        <button
                            type="button"
                            disabled={disabled || busy || !!uploadB64}
                            onClick={() => setTool("eraser")}
                            className={`inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs border ${
                                tool === "eraser"
                                    ? "bg-[#5B9DFF]/20 border-[#5B9DFF]/50 text-[#9EC5FF]"
                                    : "border-[#2A3140] text-gray-400"
                            }`}
                        >
                            <Eraser size={14} /> Radierer
                        </button>
                    </>
                ) : null}
                <button
                    type="button"
                    disabled={disabled || busy || uploadBusy}
                    onClick={clearAll}
                    className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs border border-[#2A3140] text-gray-400"
                >
                    <Trash2 size={14} /> Leeren
                </button>
                {allowUpload ? (
                    <>
                        <input
                            ref={fileRef}
                            type="file"
                            accept="image/jpeg,image/png,image/webp,image/*,.jpg,.jpeg,.png,.webp"
                            className="hidden"
                            onChange={(e) => void onPickFile(e.target.files?.[0] || null)}
                        />
                        <button
                            type="button"
                            disabled={disabled || busy || uploadBusy}
                            onClick={openPicker}
                            className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs border border-[#2A3140] text-gray-300"
                        >
                            {uploadBusy ? <Loader2 size={14} className="animate-spin" /> : <Upload size={14} />}
                            {uploadLabel}
                        </button>
                    </>
                ) : null}
            </div>

            {uploadPreview ? (
                <div className="rounded-xl border border-[#2A3140] bg-[#0E1117] overflow-hidden p-2">
                    {/* eslint-disable-next-line @next/next/no-img-element */}
                    <img src={uploadPreview} alt="Upload" className="max-h-64 mx-auto object-contain" />
                    <p className="text-[11px] text-gray-500 text-center mt-1 flex items-center justify-center gap-1">
                        <ImageIcon size={12} /> Foto bereit — jetzt prüfen
                    </p>
                </div>
            ) : uploadOnly ? (
                <button
                    type="button"
                    disabled={disabled || busy || uploadBusy}
                    onClick={openPicker}
                    onDragOver={(e) => {
                        e.preventDefault();
                        setDragOver(true);
                    }}
                    onDragLeave={() => setDragOver(false)}
                    onDrop={(e) => {
                        e.preventDefault();
                        setDragOver(false);
                        const f = e.dataTransfer.files?.[0];
                        if (f) void onPickFile(f);
                    }}
                    className={`w-full rounded-xl border border-dashed px-4 py-10 text-center text-sm transition-colors ${
                        dragOver
                            ? "border-[#5B9DFF] bg-[#5B9DFF]/10 text-[#9EC5FF]"
                            : "border-[#2A3140] bg-[#0E1117] text-gray-500 hover:border-[#5B9DFF]/40 hover:text-gray-300"
                    }`}
                >
                    {uploadBusy ? (
                        <span className="inline-flex items-center gap-2">
                            <Loader2 size={16} className="animate-spin" /> Bild wird vorbereitet…
                        </span>
                    ) : (
                        <>
                            Tippen zum Hochladen / Fotografieren
                            <br />
                            <span className="text-[11px] text-gray-600">JPG oder PNG</span>
                        </>
                    )}
                </button>
            ) : (
                <div className="rounded-xl border border-[#2A3140] overflow-hidden">
                    <canvas
                        ref={canvasRef}
                        className="w-full block cursor-crosshair"
                        style={{ touchAction: "none" }}
                        onPointerDown={onPointerDown}
                        onPointerMove={onPointerMove}
                        onPointerUp={onPointerUp}
                        onPointerCancel={onPointerUp}
                    />
                </div>
            )}

            {localError ? <p className="text-sm text-red-400">{localError}</p> : null}

            <button
                type="button"
                disabled={!canSubmit}
                onClick={() => void handleSubmit()}
                className="inline-flex items-center gap-2 px-5 py-3 rounded-xl bg-[#5B9DFF] text-white font-semibold disabled:opacity-50 min-h-[48px]"
            >
                {busy || uploadBusy || exporting ? (
                    <Loader2 size={16} className="animate-spin" />
                ) : (
                    <PenLine size={16} />
                )}
                {busy || exporting ? "Wird ausgewertet…" : submitLabel}
            </button>
        </div>
    );
}
