"use client";

import React from "react";
import MermaidBlock from "@/components/MermaidBlock";
import SvgDiagramBlock from "@/components/SvgDiagramBlock";
import CodeBlock from "@/components/CodeBlock";

export function plainReactChildren(node: React.ReactNode): string {
    if (node == null || typeof node === "boolean") return "";
    if (typeof node === "string" || typeof node === "number") return String(node);
    if (Array.isArray(node)) return node.map(plainReactChildren).join("");
    if (React.isValidElement(node)) {
        const kids = (node.props as { children?: React.ReactNode }).children;
        return plainReactChildren(kids);
    }
    return "";
}

/** Shared ```mermaid / ```svg / code fence renderer for Document + Math markdown. */
export function renderMarkdownFence(
    className: string | undefined,
    kids: React.ReactNode
): React.ReactNode {
    const lang = /language-(\w+)/.exec(className || "")?.[1]?.toLowerCase();
    const plain = String(kids ?? "").replace(/\n$/, "");
    const raw =
        typeof kids === "string" || typeof kids === "number"
            ? String(kids).replace(/\n$/, "")
            : plainReactChildren(kids).replace(/\n$/, "") || plain;

    if (lang === "mermaid" || lang === "pap" || lang === "flowchart" || lang === "flow") {
        return <MermaidBlock code={raw} />;
    }
    if (lang === "svg" || (lang === "xml" && /<svg\b/i.test(raw))) {
        return <SvgDiagramBlock code={raw} />;
    }
    if (!lang && /^\s*<svg\b/i.test(raw) && /<\/svg>/i.test(raw)) {
        return <SvgDiagramBlock code={raw} />;
    }
    if (lang) {
        return (
            <CodeBlock language={lang} className={className}>
                {kids}
            </CodeBlock>
        );
    }
    return <code className={className}>{kids}</code>;
}
