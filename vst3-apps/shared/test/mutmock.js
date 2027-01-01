/*  The plug-in's half of MUTATE for a page without a plug-in: the same rules as MutateTree.h, kids that are only numbers.
    window.__MT is its tree; log: what was loaded, in order.                                                          */
'use strict';
module.exports = () => {
  const T = window.__MT = { open: false, nodes: {}, sel: 1, waits: [], undo: [], log: [], n: 0, slow: 40 }, send = NB.send.bind(NB);
  const shape = s => Array.from({ length: 40 }, (_, i) => Math.max(.03, Math.min(1, Math.exp(-i / (8 + s % 30)) * (.55 + .45 * Math.abs(Math.sin(i * (s % 7 + 2) * .7 + s)))))), mk = () => { const s = ++T.n; return { s, shape: shape(s * 37 % 101) }; };
  const tell = () => __N.fire('mutate', { open: T.open, sel: T.sel, undo: T.undo.length, waits: T.waits.slice(), nodes: Object.entries(T.nodes).map(([i, n]) => ({ i: +i, shape: n.shape })) });
  const hear = i => { T.sel = i; if (T.now !== T.nodes[i]) { T.now = T.nodes[i]; T.log.push(T.now.s); } }, grow = i => { T.waits.push(2 * i, 2 * i + 1); const tok = T.tok = (T.tok || 0); setTimeout(() => { if (! T.open || tok !== T.tok || ! T.waits.includes(2 * i)) return; T.waits = T.waits.filter(k => k >> 1 !== i); T.nodes[2 * i] = mk(); T.nodes[2 * i + 1] = mk(); tell(); }, T.slow); };
  const under = (k, i) => { while (k > i) k >>= 1; return k === i; }, keepOld = () => T.undo.push([Object.assign({}, T.nodes), T.sel]);
  NB.send = m => { send(m); if (m.k !== 'mutate') return; const i = m.i;
    if (m.op === 'open') { Object.assign(T, { open: true, sel: 1, waits: [], undo: [], nodes: { 1: mk() } }); T.first = T.now = T.nodes[1]; grow(1); }
    else if (! T.open) ; else if (m.op === 'hear') { if (T.nodes[i]) hear(i); } else if (m.op === 'grow') { if (T.nodes[i]) { hear(i); if (i < 16 && ! T.nodes[2 * i] && ! T.waits.includes(2 * i)) grow(i); } }
    else if (m.op === 'again') { keepOld(); for (const k of Object.keys(T.nodes)) if (+k !== i && under(+k, i)) delete T.nodes[k]; T.waits = T.waits.filter(k => ! under(k, i)); hear(i); grow(i); }
    else if (m.op === 'first') { keepOld(); const n = T.nodes[i]; T.tok++; T.nodes = { 1: n }; T.waits = []; hear(1); grow(1); } else if (m.op === 'undo') { const b = T.undo.pop(); if (b) { T.tok++; T.waits = []; T.nodes = b[0]; hear(b[1]); } }
    else if (m.op === 'keep') { T.keptS = T.now.s; T.open = false; } else if (m.op === 'cancel') { T.open = false; if (T.now !== T.first) { T.now = T.first; T.log.push(T.now.s); } }
    setTimeout(tell, 2); };
};
