// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later
(() => {
    const selector = "h1,h2,h3,h4,h5,h6,p,li,dd,dt,th,td,blockquote";
    const excluded = "script,style,pre,code,kbd,samp,textarea,nav,[hidden],[aria-hidden=true],[translate=no]";
    const nodes = [];
    const paragraphs = [];
    for (const el of document.querySelectorAll(selector)) {
        if (el.closest(excluded) || el.querySelector(selector + ",pre,textarea,script,style") || !el.getClientRects().length ||
            getComputedStyle(el).visibility !== "visible" || el.isContentEditable) continue;
        const text = el.innerText.trim();
        if (!/[a-zA-Z]/.test(text) || text.length > 8000) continue;
        const copy = el.cloneNode(true);
        copy.querySelectorAll(excluded).forEach(node => node.remove());
        if (!/[a-zA-Z]/.test(copy.textContent)) continue;
        nodes.push({ el, text });
        paragraphs.push(text);
    }
    const inserted = [];
    globalThis.zealTranslation = {
        insert(index, result) {
            const { el, text } = nodes[index];
            if (!el.isConnected || el.innerText.trim() !== text) return;
            const line = document.createElement("span");
            line.lang = "zh-CN";
            line.style.cssText = "display:block;margin:.3em 0 .65em;padding-inline-start:.7em;border-inline-start:3px solid #449c99;font-weight:400;line-height:1.6";
            line.textContent = result;
            el.appendChild(line);
            inserted.push(line);
        },
        clear() {
            for (const node of inserted) node.remove();
            delete globalThis.zealTranslation;
        },
    };
    return paragraphs;
})();
