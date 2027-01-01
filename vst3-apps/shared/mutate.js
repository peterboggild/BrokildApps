/*  MUTATE, the page's half: the window with the family tree, 1 - 2 - 4 - 8 - 16 sounds from left to right.  What happens is
    decided here and in MutateTree.h, the same in every synth; how it looks is the synth's own.  It gives:

        deck, box [x, y, w, h], head (height of the title row), cls (classes of a window that lies on top)
        send (message), on (event, function)
        button (parent, text, action, hint) -> a key of the synth's own kind
        canvas (parent, x, y, w, h, draw (c, w, h)) -> { go () }
        wires (c, w, h, list of { a: [x, y], b: [x, y], on }), node (c, w, h, { i, here, shape, on, sel, wait, gen })
        menu (x, y, [[text, action]]), noteOn (who, note, velocity), noteOff (who), note () -> [note, velocity]
        opened (), closed (kept), hush () takes a hint away

    The sound under the ring is the one that is heard, on the keyboard too, and the one KEEP keeps.                    */
"use strict";
window.MutateWindow = h => {
  const M = { open: false, sel: 1, nodes: new Map(), waits: new Set(), undo: 0 }, [, , W, H] = h.box, COLS = 5, cw = W / COLS, R = H - h.head - 10;
  const d = document.createElement("div"); d.id = "mutate"; d.className = h.cls || ""; d.hidden = true; d.style.cssText = `left:${h.box[0]}px;top:${h.box[1]}px;width:${W}px;height:${H}px`; h.deck.appendChild(d);
  const t = document.createElement("div"); t.className = "mu-t"; t.textContent = "MUTATE"; d.appendChild(t);
  const bar = document.createElement("div"); bar.className = "mu-bar"; d.appendChild(bar);
  const bUndo = h.button(bar, "UNDO", () => ask("undo"), "mu-undo"), bKeep = h.button(bar, "KEEP", () => keep(), "mu-keep"), bStop = h.button(bar, "CANCEL", () => ask("cancel"), "mu-cancel");
  const gen = i => Math.floor(Math.log2(i)), TALL = [76, 58, 44, 34, 25], WIDE = [176, 176, 170, 164, 158];
  const place = i => { const g = gen(i), w = WIDE[g], t = Math.min(TALL[g], R / (1 << g) - 5), y = h.head + (i - (1 << g) + .5) * R / (1 << g); return { g, x: g * cw + (cw - w) / 2 + 2, y: y - t / 2, w, h: t, cy: y }; };
  const ask = (op, i) => h.send({ k: "mutate", op, i: i || 0 }), family = i => { const s = new Set(); for (; i; i >>= 1) s.add(i); return s; };
  const wire = h.canvas(d, 0, 0, W, H, (c, w, hh) => {
    const on = family(M.sel), L = []; for (const i of [...M.nodes.keys(), ...M.waits]) if (i > 1) { const a = place(i >> 1), b = place(i); L.push({ a: [a.x + a.w, a.cy], b: [b.x, b.cy], on: on.has(i) }); } L.sort((a, b) => a.on - b.on); h.wires(c, w, hh, L); });
  const N = []; for (let i = 1; i < 32; ++i) {
    const p = place(i), n = document.createElement("div"), k = Math.min(30, Math.max(22, p.h)); n.className = "mu-n"; n.dataset.i = i; n.style.cssText = `position:absolute;left:${p.x}px;top:${p.y}px;width:${p.w}px;height:${p.h}px`; d.appendChild(n);
    const cv = h.canvas(n, 0, 0, p.w, p.h, (c, w, hh) => { const q = M.nodes.get(i); h.node(c, w, hh, { i, gen: p.g, play: k, here: !! q, shape: q ? q.shape : [], sel: i === M.sel, on: family(M.sel).has(i), wait: M.waits.has(i) }); });
    const play = document.createElement("button"), body = document.createElement("button"); play.className = "mu-p"; body.className = "mu-b"; play.setAttribute("aria-label", "Play"); body.setAttribute("aria-label", "Mutate");
    play.style.cssText = `position:absolute;left:0;top:0;width:${k}px;height:100%`; body.style.cssText = `position:absolute;left:${k}px;top:0;right:0;height:100%`; n.append(play, body);
    play.onpointerdown = e => { if (e.button) return; e.preventDefault(); try { play.setPointerCapture(e.pointerId); } catch (x) { } hear(i); }; play.onpointerup = play.onpointercancel = play.onlostpointercapture = () => rest(); play.onclick = e => { if (! e.detail) { hear(i); rest(); } };
    body.onclick = () => press(i); n.oncontextmenu = e => { e.preventDefault(); e.stopPropagation(); if (M.nodes.has(i)) choices(i, e); };
    N[i] = { n, cv, play, body }; }
  //  the hints are there until a sound has been pressed: after that they would only lie over the others
  const hints = on => { for (let i = 1; i < 32; ++i) for (const [e, t] of [[N[i].play, "mu-play"], [N[i].body, i < 16 ? "mu-body" : "mu-last"]]) if (on) e.dataset.h = t; else delete e.dataset.h; if (! on && h.hush) h.hush(); }; hints(true);
  //  a note: the sound changes first, and that takes a moment in which nothing may begin
  let timer = 0, off = 0, from = 0, held = false;
  function hear (i) { if (! M.nodes.has(i)) return; hints(false); stop(); const wait = i === M.sel ? 0 : 110; pick(i); held = true; timer = setTimeout(() => { timer = 0; from = performance.now(); const [n, v] = h.note(); h.noteOn("mutate", n, v); if (! held) rest(); }, wait); }
  function rest () { held = false; if (timer) return; clearTimeout(off); off = setTimeout(() => h.noteOff("mutate"), Math.max(0, 650 - (performance.now() - from))); }
  function stop () { clearTimeout(timer); clearTimeout(off); timer = 0; h.noteOff("mutate"); }
  const pick = i => { if (i === M.sel) return; M.sel = i; draw(); ask("hear", i); };
  function press (i) { if (! M.nodes.has(i)) return; hints(false); M.sel = i; draw(); ask("grow", i); }
  function keep () { stop(); if (h.keeping) h.keeping(); M.kept = true; ask("keep"); }
  const choices = (i, e) => { const r = h.deck.getBoundingClientRect(), s = r.width / h.deck.offsetWidth, L = []; if (i < 16) L.push(["MUTATE AGAIN FROM HERE", () => ask("again", i)]); if (i > 1) L.push(["START FROM THIS ONE", () => ask("first", i)]); L.push(["KEEP THIS ONE", () => { pick(i); keep(); }]); h.menu((e.clientX - r.left) / s, (e.clientY - r.top) / s, L); };
  function draw () {
    wire.go(); for (let i = 1; i < 32; ++i) { const here = M.nodes.has(i); N[i].cv.go(); N[i].n.classList.toggle("here", here); N[i].play.disabled = N[i].body.disabled = ! here; N[i].n.style.pointerEvents = here ? "" : "none"; } bUndo.disabled = ! M.undo; }
  h.on("mutate", s => {
    const was = M.open; M.open = !! s.open; M.sel = s.sel || 1; M.undo = s.undo || 0; M.nodes = new Map((s.nodes || []).map(n => [n.i, n])); M.waits = new Set(s.waits || []);
    if (M.open) { if (! was) { d.hidden = false; hints(true); M.kept = false; if (h.opened) h.opened(); } draw(); }
    else if (was) { stop(); d.hidden = true; if (h.closed) h.closed(M.kept); } });
  //  true: the key was ours.  The keys that play go on to the panel's own keyboard
  M.key = e => {
    if (! M.open) return false; const i = M.sel, go = n => { if (M.nodes.has(n)) pick(n); }, g = gen(i);
    if (e.ctrlKey || e.metaKey) { if (e.code === "KeyZ") { if (M.undo) ask("undo"); return true; } return e.code === "KeyY"; } if (e.altKey) return false;
    switch (e.code) { case "Escape": ask("cancel"); return true; case "Space": if (! e.repeat) hear(i); return true; case "Enter": if (! e.repeat) press(i); return true;
      case "ArrowLeft": go(i >> 1); return true; case "ArrowRight": if (M.nodes.has(2 * i)) go(2 * i); return true;
      case "ArrowUp": for (let n = i - 1; n >= 1 << g; --n) if (M.nodes.has(n)) { pick(n); break; } return true; case "ArrowDown": for (let n = i + 1; n < 2 << g; ++n) if (M.nodes.has(n)) { pick(n); break; } return true; }
    return false; };
  M.keyUp = e => { if (M.open && e.code === "Space") { rest(); return true; } return false; };
  M.keep = keep; M.toggle = () => ask(M.open ? "cancel" : "open"); M.draw = () => { if (M.open) draw(); }; M.place = place; M.el = d; return M;
};
//  what the hints say, and the same in Danish; each synth adds them to its own lists
window.MUTATE_HINTS = {
  "mutate": ["MUTATE", "Makes new sounds out of this one: two kids, each with two of its own, for four generations. You keep the one you like, or none."],
  "mu-play": ["PLAY", "Plays a note with this sound. SPACE plays the one that is chosen, and so does the keyboard."],
  "mu-body": ["A SOUND", "Click: it is chosen, and gets two kids of its own. Right-click: mutate again from here, start from this one, or keep it."],
  "mu-last": ["A SOUND", "Click: it is chosen. Right-click: start from this one, or keep it."],
  "mu-undo": ["UNDO", "Brings back the sounds that were replaced. Ctrl+Z."],
  "mu-keep": ["KEEP", "The chosen sound stays loaded. SAVE makes it one of your own."],
  "mu-cancel": ["CANCEL", "Closes the window; the sound is as it was. Escape."]
};
window.MUTATE_DA = {
  "MUTATE": "MUTÉR", "KEEP": "BEHOLD", "CANCEL": "ANNULLER", "PLAY": "SPIL", "A SOUND": "EN LYD", "Play": "Spil", "Mutate": "Mutér",
  "MUTATE AGAIN FROM HERE": "MUTÉR IGEN HERFRA", "START FROM THIS ONE": "BEGYND FORFRA MED DENNE", "KEEP THIS ONE": "BEHOLD DENNE",
  "Makes new sounds out of this one: two kids, each with two of its own, for four generations. You keep the one you like, or none.": "Laver nye lyde ud af denne: to børn, der hver får to, i fire generationer. Du beholder den, du kan lide, eller ingen.",
  "Plays a note with this sound. SPACE plays the one that is chosen, and so does the keyboard.": "Spiller en tone med denne lyd. MELLEMRUM spiller den valgte, og det gør tangenterne også.",
  "Click: it is chosen, and gets two kids of its own. Right-click: mutate again from here, start from this one, or keep it.": "Klik: den bliver valgt og får selv to børn. Højreklik: mutér igen herfra, begynd forfra med den, eller behold den.",
  "Click: it is chosen. Right-click: start from this one, or keep it.": "Klik: den bliver valgt. Højreklik: begynd forfra med den, eller behold den.",
  "Brings back the sounds that were replaced. Ctrl+Z.": "Henter de lyde, der blev erstattet, tilbage. Ctrl+Z.",
  "The chosen sound stays loaded. SAVE makes it one of your own.": "Den valgte lyd bliver i synthen. GEM gør den til din egen.",
  "Closes the window; the sound is as it was. Escape.": "Lukker vinduet; lyden er, som den var. Escape."
};
if (window.PANEL_DA) PANEL_DA.words = Object.assign({}, MUTATE_DA, PANEL_DA.words);
