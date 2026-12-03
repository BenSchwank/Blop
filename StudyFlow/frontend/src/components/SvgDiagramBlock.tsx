"use client";

import { useMemo } from "react";
import { sanitizeSvgMarkup } from "@/lib/sanitizeSvg";

type Props = {
    code: string;
    caption?: string;
};

/**
 * Renders AI-authored SVG diagrams (Schaltpläne, Skizzen) from markdown fences.
 */
export default function SvgDiagramBlock({ code, caption }: Props) {
    const clean = useMemo(() => sanitizeSvgMarkup(code), [code]);

    if (!clean) {
        return (
            <div className="blop-svg-diagram not-prose my-5 space-y-2 rounded-[10px] border border-amber-500/30 bg-[#181B22] p-4">
                <p className="text-sm text-amber-200/90">SVG-Diagramm konnte nicht angezeigt werden.</p>
                <pre className="max-h-48 overflow-auto whitespace-pre-wrap font-mono text-xs text-gray-400">
                    {String(code || "").slice(0, 1200)}
                </pre>
            </div>
        );
    }

    return (
        <figure className="blop-svg-diagram not-prose my-5 overflow-auto rounded-[10px] border border-white/[0.08] bg-[#12161F] p-4 sm:p-5">
            <div
                className="blop-svg-host mx-auto w-full max-w-3xl [&_svg]:mx-auto [&_svg]:block [&_svg]:h-auto [&_svg]:max-h-[min(70vh,640px)] [&_svg]:w-full [&_svg]:max-w-full"
                dangerouslySetInnerHTML={{ __html: clean }}
            />
            {caption ? (
                <figcaption className="mt-3 text-center text-[11px] text-gray-500">{caption}</figcaption>
            ) : null}
        </figure>
    );
}
