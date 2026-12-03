/**
 * Allowlist-sanitize inline SVG from AI markdown fences for Schaltpläne / diagrams.
 * Strips scripts, event handlers, foreignObject, and javascript: URLs.
 */

const BLOCKED_TAGS = new Set([
    "script",
    "foreignobject",
    "iframe",
    "object",
    "embed",
    "link",
    "meta",
    "style",
    "use",
]);

const ALLOWED_TAGS = new Set([
    "svg",
    "g",
    "path",
    "rect",
    "circle",
    "ellipse",
    "line",
    "polyline",
    "polygon",
    "text",
    "tspan",
    "defs",
    "marker",
    "title",
    "desc",
    "symbol",
    "clippath",
    "mask",
    "lineargradient",
    "radialgradient",
    "stop",
]);

function isSafeAttrName(name: string): boolean {
    const n = name.toLowerCase();
    if (n.startsWith("on")) return false;
    if (n.includes(":")) {
        // allow xml:space / xlink:href only when value is safe (#id or path)
        if (n === "xml:space") return true;
        if (n === "xlink:href" || n === "href") return true;
        return false;
    }
    return true;
}

function isSafeAttrValue(name: string, value: string): boolean {
    const v = String(value || "").trim();
    const n = name.toLowerCase();
    if (/^\s*javascript:/i.test(v) || /^\s*data:/i.test(v)) return false;
    if ((n === "href" || n === "xlink:href") && v && !v.startsWith("#")) return false;
    return true;
}

/** Extract and sanitize an SVG document string. Returns null if unusable. */
export function sanitizeSvgMarkup(raw: string): string | null {
    let src = String(raw || "").trim();
    if (!src) return null;

    // Unwrap markdown accidentals / XML declaration
    src = src.replace(/^```(?:svg|xml)?\s*/i, "").replace(/```$/i, "").trim();
    src = src.replace(/<\?xml[\s\S]*?\?>/i, "").trim();

    const start = src.search(/<svg\b/i);
    if (start < 0) return null;
    src = src.slice(start);
    const end = src.toLowerCase().lastIndexOf("</svg>");
    if (end >= 0) src = src.slice(0, end + "</svg>".length);

    if (typeof DOMParser === "undefined") {
        // SSR: only allow if it looks like a plain svg without obvious XSS vectors
        if (/<script\b/i.test(src) || /\bon\w+\s*=/i.test(src)) return null;
        return src;
    }

    try {
        const doc = new DOMParser().parseFromString(src, "image/svg+xml");
        const parseErr = doc.querySelector("parsererror");
        if (parseErr) return null;
        const root = doc.documentElement;
        if (!root || root.tagName.toLowerCase() !== "svg") return null;

        const walk = (el: Element) => {
            const tag = el.tagName.toLowerCase();
            if (BLOCKED_TAGS.has(tag)) {
                el.remove();
                return;
            }
            if (!ALLOWED_TAGS.has(tag) && tag !== "svg") {
                el.remove();
                return;
            }
            // Copy attrs then filter (live NamedNodeMap mutates)
            const attrs = Array.from(el.attributes);
            for (const attr of attrs) {
                if (!isSafeAttrName(attr.name) || !isSafeAttrValue(attr.name, attr.value)) {
                    el.removeAttribute(attr.name);
                }
            }
            // Dark-theme defaults on root
            if (tag === "svg") {
                if (!el.getAttribute("xmlns")) el.setAttribute("xmlns", "http://www.w3.org/2000/svg");
                if (!el.getAttribute("role")) el.setAttribute("role", "img");
                if (!el.getAttribute("overflow")) el.setAttribute("overflow", "visible");
            }
            Array.from(el.children).forEach((child) => walk(child as Element));
        };

        walk(root);
        // Ensure readable default text fill if none set
        if (!root.getAttribute("fill")) root.setAttribute("fill", "#E8EEF8");
        if (!root.getAttribute("stroke")) root.setAttribute("stroke", "#E8EEF8");
        return new XMLSerializer().serializeToString(root);
    } catch {
        return null;
    }
}

export function looksLikeSvgFence(body: string, lang?: string): boolean {
    const label = String(lang || "").trim().toLowerCase();
    if (label === "svg" || label === "xml") {
        return /<svg\b/i.test(body);
    }
    return /^\s*<svg\b/i.test(String(body || ""));
}
