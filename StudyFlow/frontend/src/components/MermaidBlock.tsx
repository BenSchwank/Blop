"use client";

import { useEffect, useId, useRef } from "react";
import { isMermaidErrorSvg, normalizeMermaidSource } from "@/lib/mermaidNormalize";

let mermaidInitPromise: Promise<typeof import("mermaid").default> | null = null;

async function getMermaid() {
    if (!mermaidInitPromise) {
        mermaidInitPromise = import("mermaid").then((mod) => {
            const mermaid = mod.default;
            mermaid.initialize({
                startOnLoad: false,
                theme: "dark",
                securityLevel: "loose",
                fontFamily: "ui-sans-serif, system-ui, sans-serif",
                flowchart: {
                    htmlLabels: true,
                    curve: "linear",
                    padding: 16,
                    nodeSpacing: 48,
                    rankSpacing: 56,
                    useMaxWidth: true,
                    wrappingWidth: 220,
                },
                themeVariables: {
                    fontSize: "14px",
                    fontFamily: "ui-sans-serif, system-ui, sans-serif",
                    primaryColor: "#243B5C",
                    primaryTextColor: "#F3F6FB",
                    primaryBorderColor: "#7EB0FF",
                    lineColor: "#C5D4E8",
                    secondaryColor: "#161B24",
                    tertiaryColor: "#0F141C",
                    background: "#12161F",
                    mainBkg: "#243B5C",
                    nodeBorder: "#7EB0FF",
                    clusterBkg: "rgba(30, 41, 59, 0.55)",
                    clusterBorder: "#64748B",
                    titleColor: "#E2E8F0",
                    edgeLabelBackground: "#12161F",
                    textColor: "#E8EEF8",
                },
            });
            return mermaid;
        });
    }
    return mermaidInitPromise;
}

/**
 * Crop empty Mermaid canvas via getBBox, then display fluidly in the card
 * (width 100%, height auto, max-height) so PAPs stay compact and readable.
 */
function fitSvg(host: HTMLElement) {
    const svg = host.querySelector("svg") as SVGSVGElement | null;
    if (!svg) return;

    const maxH = Math.min(Math.round((typeof window !== "undefined" ? window.innerHeight : 900) * 0.72), 780);

    try {
        const bbox = svg.getBBox();
        if (bbox.width > 1 && bbox.height > 1) {
            const pad = 18;
            svg.setAttribute(
                "viewBox",
                `${bbox.x - pad} ${bbox.y - pad} ${bbox.width + pad * 2} ${bbox.height + pad * 2}`
            );
        }
    } catch {
        /* getBBox can throw if not in DOM yet */
    }

    svg.removeAttribute("width");
    svg.removeAttribute("height");
    svg.setAttribute("preserveAspectRatio", "xMidYMin meet");
    svg.style.display = "block";
    svg.style.width = "100%";
    svg.style.maxWidth = "100%";
    svg.style.height = "auto";
    svg.style.maxHeight = `${maxH}px`;
    svg.style.marginInline = "auto";
}

function showFallback(host: HTMLElement, src: string, detail?: string) {
    host.innerHTML = "";
    const wrap = document.createElement("div");
    wrap.className = "space-y-2";
    const msg = document.createElement("p");
    msg.className = "text-sm text-amber-200/90";
    msg.textContent = detail || "Diagramm konnte nicht gerendert werden (Syntax). Rohtext:";
    const pre = document.createElement("pre");
    pre.className = "text-xs text-gray-400 whitespace-pre-wrap font-mono max-h-48 overflow-auto";
    pre.textContent = src;
    wrap.appendChild(msg);
    wrap.appendChild(pre);
    host.appendChild(wrap);
}

export default function MermaidBlock({ code }: { code: string }) {
    const hostRef = useRef<HTMLDivElement>(null);
    const reactId = useId().replace(/:/g, "");

    useEffect(() => {
        const src = normalizeMermaidSource(code);
        if (!src || !hostRef.current) return;
        let cancelled = false;
        (async () => {
            try {
                const mermaid = await getMermaid();
                const { svg } = await mermaid.render(
                    `blop-mmd-${reactId}-${Math.random().toString(36).slice(2, 8)}`,
                    src
                );
                if (cancelled || !hostRef.current) return;
                if (isMermaidErrorSvg(svg)) {
                    showFallback(hostRef.current, src, "Mermaid-Syntaxfehler — Diagramm übersprungen:");
                    return;
                }
                hostRef.current.innerHTML = svg;
                // Double rAF: layout/paint so getBBox sees real geometry
                requestAnimationFrame(() => {
                    requestAnimationFrame(() => {
                        if (!cancelled && hostRef.current) fitSvg(hostRef.current);
                    });
                });
            } catch {
                if (!cancelled && hostRef.current) {
                    showFallback(hostRef.current, src);
                }
            }
        })();
        return () => {
            cancelled = true;
        };
    }, [code, reactId]);

    return (
        <div className="blop-mermaid not-prose my-5 max-h-[min(75vh,820px)] overflow-auto rounded-[12px] border border-white/[0.1] bg-[#12161F] p-4 sm:p-6 shadow-[inset_0_1px_0_rgba(255,255,255,0.04)]">
            <div ref={hostRef} className="min-w-0 [&_svg]:max-w-full" />
        </div>
    );
}
