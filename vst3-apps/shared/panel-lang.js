/*  The panel's language, for every Brokild panel that has a da.js beside it.

    The page is written in English and goes on thinking in English: names, lists and texts are looked up on their way to the
    screen, in window.PANEL_DA (the plug-in's own da.js):
        words   { "CUTOFF": "AFSKÆRING" }        a whole text, exactly as the page writes it (spaces at the ends left out)
        rules   [ [/^TO (.+)$/, "TIL $1"], [/^MORE: (.+)$/, (m, tr) => "MERE: " + tr(m[1])] ]     texts with something of their own in them
        blocks  { "the whole text of a .txt": "<b>its</b> Danish HTML" }
        back    { "FRA": "OFF" }                 what may be typed in Danish, and what the page understands
        raw     ".n, .s"                         what is never translated: sound names, file names
    A host never sees any of it.  PanelLang.use ("da") before the page is built; a change of language loads the page again.  */
"use strict";
window.PanelLang = (() => {
  let D = null; const done = new WeakMap(), missing = new Set(), ROOT = ".bwfx-root, script, style, [data-raw]";
  const look = t => { if (Object.prototype.hasOwnProperty.call(D.words, t)) return D.words[t];
    for (const [r, to] of D.rules || []) { const m = r.exec(t); if (m) return typeof to === "function" ? to(m, tr) : t.replace(r, to); } return null; };
  function tr (s) {
    if (! D || s == null) return s; s = String(s); const t = s.trim(); if (! t) return s;
    const x = look(t); if (x == null) { if (/[A-Za-z]{2}/.test(t)) missing.add(t); return s; } return s === t ? x : s.replace(t, () => x);
  }
  const raw = e => ! e || !! e.closest(ROOT) || !! (D.raw && e.closest(D.raw));
  function text (n) { const v = n.nodeValue; if (! v || ! v.trim() || done.get(n) === v || raw(n.parentElement)) return; const x = tr(v); done.set(n, x); if (x !== v) n.nodeValue = x; }
  const ATTR = ["placeholder", "title", "aria-label", "data-cc"];
  function attrs (e) { if (raw(e)) return; for (const a of ATTR) { const v = e.getAttribute(a); if (! v) continue; let m = done.get(e); if (! m) done.set(e, m = {}); if (m[a] === v) continue; const x = tr(v); m[a] = x; if (x !== v) e.setAttribute(a, x); } }
  function walk (n) {
    if (n.nodeType === 3) { text(n); return; } if (n.nodeType !== 1) return;
    for (const b of (D.blocks ? [n, ...n.querySelectorAll(".txt")] : [])) { if (! b.classList.contains("txt") || b.dataset.da) continue; const h = D.blocks[b.textContent.replace(/\s+/g, " ").trim()]; if (h) { b.dataset.da = b.dataset.raw = "1"; b.innerHTML = h; } }
    const w = document.createTreeWalker(n, NodeFilter.SHOW_TEXT | NodeFilter.SHOW_ELEMENT); let x = n; while (x) { if (x.nodeType === 3) text(x); else attrs(x); x = w.nextNode(); }
  }
  function use (lang) {
    if (lang !== "da" || D || ! window.PANEL_DA) return; D = window.PANEL_DA; document.documentElement.lang = "da";
    const P = CanvasRenderingContext2D.prototype; for (const f of ["fillText", "strokeText", "measureText"]) { const o = P[f]; P[f] = function (t, ...a) { return o.call(this, this.raw ? t : tr(t), ...a); }; }
    walk(document.body);
    new MutationObserver(l => { for (const m of l) { if (m.type === "characterData") text(m.target); else if (m.type === "attributes") attrs(m.target); else m.addedNodes.forEach(walk); } })
      .observe(document.body, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: ATTR });
  }
  //  what was typed, as the page understands it
  const back = s => { if (! D || ! D.back) return s; let t = String(s).trim(); for (const k in D.back) t = t.replace(new RegExp("(^|[^A-Za-zÆØÅæøå])" + k + "$", "i"), (m, p) => p + D.back[k]); return t; };
  return { use, tr, back, missing, get on () { return !! D; } };
})();
