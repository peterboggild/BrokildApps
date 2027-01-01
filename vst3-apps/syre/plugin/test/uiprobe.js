/*  The panel in headless Chrome, with a stand-in for the plug-in that is fed by the engine (sypanel > panel-data.json).

      node test/uiprobe.js            the checks
      node test/uiprobe.js --break    the same page with faults put in, one at a time: each must make a check fail     */
const { open, data, wait } = require('./panelpage.js');
let checks = 0, fails = 0, quiet = false; const failed = [];
const check = (ok, what) => { ++checks; if (! ok) { ++fails; failed.push(what); if (! quiet) console.log('  FAIL  ' + what); } };
const say = s => { if (! quiet) console.log('-- ' + s); };
const SIZES = [[.6, 'smallest'], [1, 'normal'], [2, 'largest']];

//  what is drawn where: nothing outside the plate, no two texts or controls on top of each other, no type under 12 px
const layout = (pg, where) => pg.evaluate(where => {
  const out = [], deck = document.getElementById('deck').getBoundingClientRect(), k = __SY.S.scale;
  const vis = e => { if (! e.isConnected) return false; for (let p = e; p && p !== document.body; p = p.parentElement) { const c = getComputedStyle(p); if (p.hidden || c.display === 'none' || c.visibility === 'hidden' || +c.opacity === 0) return false; } const r = e.getBoundingClientRect(); return r.width > 0 && r.height > 0; };
  const top = e => { const r = e.getBoundingClientRect(), t = document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2); return !! t && (e.contains(t) || t.contains(e) || (t.closest('.ctl') && t.closest('.ctl') === e.closest('.ctl'))); };
  const texts = [...document.querySelectorAll('#deck .nm, #deck .vl, #deck .lbl, #deck .title, #deck .btn, #deck .o, #deck .win, #deck h3, #deck .mk .a, #deck .mk .k, #deck .name, #snd .g, #snd .n, #snd .e, #snd .ls, #word, #deck .it, #deck .grp, #deck .txt')].filter(e => vis(e) && e.textContent.trim() && top(e));
  const range = document.createRange(), box = e => { if (e.classList.contains('btn') || e.classList.contains('win') || e.classList.contains('name') || e.classList.contains('it') || e.classList.contains('txt')) { range.selectNodeContents(e); const r = range.getBoundingClientRect(); return r.width ? r : e.getBoundingClientRect(); } return e.getBoundingClientRect(); };
  const R = texts.map(e => ({ e, r: box(e), o: e.getBoundingClientRect() }));
  const name = e => (e.id ? '#' + e.id : '') + '.' + String(e.className).split(' ')[0] + ' "' + e.textContent.trim().slice(0, 24) + '"';
  for (const t of R) {
    if (t.r.left < deck.left - .5 || t.r.right > deck.right + .5 || t.r.top < deck.top - .5 || t.r.bottom > deck.bottom + .5) out.push(where + ': outside the plate: ' + name(t.e));
    const fs = parseFloat(getComputedStyle(t.e).fontSize); if (fs < 11.99) out.push(where + ': type of ' + fs + ' px: ' + name(t.e));
    const p = t.e.closest('.btn, .win, .mk, .name, .over'); if (p && p !== t.e) { const q = p.getBoundingClientRect(); if (t.r.left < q.left - 1 || t.r.right > q.right + 1) out.push(where + ': runs out of its frame: ' + name(t.e)); }
    if (t.e.classList.contains('btn') || t.e.classList.contains('win') || t.e.classList.contains('name')) { if (t.r.width > t.o.width - 2 * k) out.push(where + ': too wide for its frame: ' + name(t.e)); }
  }
  for (let i = 0; i < R.length; ++i) for (let j = i + 1; j < R.length; ++j) { const a = R[i], b = R[j]; if (a.e.contains(b.e) || b.e.contains(a.e)) continue;
    const w = Math.min(a.r.right, b.r.right) - Math.max(a.r.left, b.r.left), h = Math.min(a.r.bottom, b.r.bottom) - Math.max(a.r.top, b.r.top); if (w > 1.5 * k && h > 2.5 * k) out.push(where + ': on top of each other: ' + name(a.e) + ' and ' + name(b.e)); }
  const ctl = [...document.querySelectorAll('#deck .ctl, #deck .btn, #deck .mk, #deck .ico, #snd')].filter(e => vis(e) && top(e)).map(e => ({ e, r: e.getBoundingClientRect() }));
  for (const c of ctl) if (c.r.left < deck.left - 1 || c.r.right > deck.right + 1 || c.r.top < deck.top - 1 || c.r.bottom > deck.bottom + 1) out.push(where + ': a control outside the plate: ' + (c.e.dataset.id || c.e.id));
  for (let i = 0; i < ctl.length; ++i) for (let j = i + 1; j < ctl.length; ++j) { const a = ctl[i], b = ctl[j]; if (a.e.contains(b.e) || b.e.contains(a.e)) continue; const A = a.e.classList.contains('dial') ? a.e.querySelector('.cap').getBoundingClientRect() : a.r, B = b.e.classList.contains('dial') ? b.e.querySelector('.cap').getBoundingClientRect() : b.r;
    const w = Math.min(A.right, B.right) - Math.max(A.left, B.left), h = Math.min(A.bottom, B.bottom) - Math.max(A.top, B.top); if (w > 1 && h > 1) out.push(where + ': controls on top of each other: ' + (a.e.dataset.id || a.e.id || a.e.className) + ' and ' + (b.e.dataset.id || b.e.id || b.e.className)); }
  for (const o of document.querySelectorAll('#deck .over')) if (vis(o)) { const q = o.getBoundingClientRect(); for (const c of o.querySelectorAll('.ctl, .btn, canvas, .lbl, .it, .field')) { if (! vis(c) || c.closest('.col')) continue; const r = c.getBoundingClientRect(); if (r.left < q.left - 1 || r.right > q.right + 1 || r.top < q.top - 1 || r.bottom > q.bottom + 1) out.push(where + ': outside its window: ' + (c.dataset.id || c.id || name(c))); } }
  return out; }, where);

//  where every parameter's one control is, and how to get to it
const ROUTES = [['front', () => __SY.closeOver()], ['the REPLY details', () => { __SY.closeOver(); __SY.rpop(); }], ['the floor plan', () => __SY.openLane(3)], ['MORE', () => { __SY.closeOver(); __SY.drawer(); }]];
const reach = pg => pg.evaluate(() => { const seen = {}; for (const id of __SY.S.order) { const e = document.querySelectorAll('#deck [data-id="' + id + '"]'); if (e.length !== 1) { seen[id] = -e.length - 1; continue; }
    let ok = ! e[0].closest('[hidden]'); const r = e[0].getBoundingClientRect(), t = ok && document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2); seen[id] = ok && t && (e[0].contains(t) || t.contains(e[0])) ? 1 : 0; } return seen; });

async function run (opt = {}) {
  const o = await open(opt), pg = o.pg, ev = (f, a) => pg.evaluate(f, a);
  const sent = () => ev(() => { const s = window.__sent.slice(); window.__sent.length = 0; return s; });
  const center = sel => ev(sel => { const e = typeof sel === 'string' ? document.querySelector(sel) : null; const r = e.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; }, sel);
  check(await ev(() => !! (window.__SY && __SY.S.built)), 'the page did not build');
  if (! await ev(() => !! (window.__SY && __SY.S.built))) { await o.close(); return; }

  say('the engine\'s own laws: every printed value and every position of a knob');
  {
    const bad = await ev(d => { const out = []; for (const p of d.params) for (const [n, v, t] of p.fmt) { const mine = __SY.fromNorm(p.id, n); if (Math.abs(mine - v) > 1e-4 * Math.max(1, Math.abs(v))) out.push(p.id + ' at ' + n + ' is ' + mine + ', the engine ' + v); if (__SY.fmt(p.id, v) !== t) out.push(p.id + ' ' + v + ' reads ' + __SY.fmt(p.id, v) + ', the engine ' + t);
        if (Math.abs(__SY.toNorm(p.id, v) - n) > 2e-3 && p.kind < 5) out.push(p.id + ' back to ' + __SY.toNorm(p.id, v) + ' for ' + n); const back = __SY.parse(p.id, t); if (back == null || Math.abs(back - v) > Math.max(.006 * (p.hi - p.lo), .51 * (p.kind === 3 || p.kind === 2 || p.kind === 1 ? 1 : 0))) out.push(p.id + ': typing ' + t + ' gives ' + back + ' for ' + v); } return out; }, data);
    check(! bad.length, bad.slice(0, 4).join('; ')); check(data.params.length === await ev(() => __SY.S.order.length) && data.params.length >= 46, 'the table: ' + data.params.length + ' parameters');
  }

  say('every parameter has one control, and a way to it');
  {
    const got = {}; for (const id of data.params.map(p => p.id)) got[id] = [];
    for (const [name, go] of ROUTES) { await ev(go); await wait(60); const r = await reach(pg); for (const id in r) { if (r[id] < 0) check(false, id + ' has ' + (-r[id] - 1) + ' controls with ' + name + ' open'); if (r[id] === 1) got[id].push(name); } }
    await ev(() => __SY.closeOver());
    for (const id in got) check(got[id].length >= 1, id + ' is reachable nowhere');
    const where = {}; for (const id in got) (where[got[id][0]] = where[got[id][0]] || []).push(id); if (! quiet) for (const k in where) console.log('     ' + k + ': ' + where[k].length);
    for (const id of ['wave', 'cutoff', 'reso', 'envmod', 'decay', 'accent', 'tune', 'plain', 'la_amt', 'lx_wild', 'carry', 'grudge', 'reply', 'drain', 'after', 'sub', 'beyond', 'drive', 'engine', 'filter', 'notelen', 'restart', 'volume']) check((got[id] || [])[0] === 'front', id + ' is not on the front');
    check((got.room || [])[0] === 'the floor plan' && (got.phones || [])[0] === 'the floor plan', 'ROOM and LISTENING ON are not beside the floor plan'); check(['replytime', 'replies', 'replygap'].every(id => (got[id] || [])[0] === 'the REPLY details'), 'the REPLY details');
    //  a parameter that nobody has placed turns up under MORE
  }

  say('hints: every control has one, beside it, and they can be switched off');
  {
    const r = await ev(() => { const out = []; for (const id of __SY.S.order) { const h = __SY.hintOf(id); if (! h || h[1].length < 12) out.push(id); } for (const e of document.querySelectorAll('[data-h]')) { const h = __SY.hintOf(e.dataset.h); if (! h || h[1].length < 12 || ! h[0]) out.push(e.dataset.h); }
      for (const e of document.querySelectorAll('#deck .btn, #deck .ico, #deck .mk, #deck .name, #deck .end, #snd')) if (! e.closest('.over') && ! e.dataset.h && ! e.dataset.id) out.push('no hint: ' + (e.id || e.className)); return out; });
    check(! r.length, 'without a hint: ' + r.slice(0, 6).join(', '));
    const [x, y] = await center('[data-id=reso]'); await pg.mouse.move(x, y); await wait(700);
    const h = await ev(() => { const h = document.getElementById('hint'); if (! h) return null; const r = h.getBoundingClientRect(), c = __SY.CTL.reso.e.getBoundingClientRect(); return { t: h.textContent, in: r.left >= 0 && r.top >= 0 && r.right <= innerWidth && r.bottom <= innerHeight, over: ! (r.right <= c.left || r.left >= c.right || r.bottom <= c.top || r.top >= c.bottom) }; });
    check(h && /squelch/.test(h.t) && h.in && ! h.over, 'the hint of RESONANCE: ' + JSON.stringify(h));
    await pg.mouse.move(5, 5); await wait(100); check(await ev(() => ! document.getElementById('hint')), 'the hint stays when the pointer has gone');
    await ev(() => document.getElementById('hints').click()); check((await sent()).some(m => m.k === 'prefs' && /"hints":false/.test(m.v)), 'switching hints off is not kept'); await pg.mouse.move(x, y); await wait(700); check(await ev(() => ! document.getElementById('hint')), 'hints come although switched off');
    await pg.mouse.move(5, 5); await ev(() => __SY.setHints(true)); await sent();
  }

  say('controls send and receive: drag, Shift, wheel, double click, the menu, a typed value, undo');
  {
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(50); await sent();
    const [x, y] = await center('[data-id=cutoff] .cap'); const v0 = await ev(() => __SY.S.v.cutoff);
    await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(x, y - 38, { steps: 4 }); const mid = await sent(); await pg.mouse.up(); const end = await sent(); const v1 = await ev(() => __SY.S.v.cutoff);
    check(mid[0] && mid[0].k === 'g' && mid[0].on === true && mid.filter(m => m.k === 'p' && m.id === 'cutoff').length >= 2, 'a drag does not begin with a touch and send values: ' + JSON.stringify(mid.slice(0, 3)));
    check(end.length === 1 && end[0].k === 'g' && end[0].on === false, 'letting go is not told'); check(Math.abs(v1 - v0 - 38 / 190) < .01, 'a drag of 38 px moved CUTOFF by ' + (v1 - v0));
    check(await ev(v => Math.abs(__SY.S.v.cutoff - v) < 1e-9 && document.querySelector('[data-id=cutoff] .vl').textContent === __SY.fmt('cutoff', v), v1), 'the readout does not follow');
    await pg.keyboard.down('Shift'); await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(x, y - 38, { steps: 4 }); await pg.mouse.up(); await pg.keyboard.up('Shift'); const v2 = await ev(() => __SY.S.v.cutoff); check(v2 - v1 > .005 && v2 - v1 < .03, 'Shift is not fine: ' + (v2 - v1));
    await pg.mouse.wheel({ deltaY: -100 }); await wait(30); const v3 = await ev(() => __SY.S.v.cutoff); check(Math.abs(v3 - v2 - .02) < 1e-6, 'the wheel: ' + (v3 - v2));
    await pg.mouse.click(x, y, { clickCount: 2 }); check(await ev(() => __SY.S.v.cutoff === __SY.S.P.cutoff.def), 'a double click does not reset'); await sent();
    await ev(() => __SY.undo()); check(Math.abs(await ev(() => __SY.S.v.cutoff) - v3) < 1e-9, 'undo'); await ev(() => { __SY.undo(); __SY.undo(); __SY.undo(); }); check(Math.abs(await ev(() => __SY.S.v.cutoff) - v0) < 1e-9, 'undo, all the way: ' + await ev(() => __SY.S.v.cutoff)); await ev(() => __SY.redo()); check(Math.abs(await ev(() => __SY.S.v.cutoff) - v1) < 1e-9, 'redo');
    const u = await sent(); check(u.filter(m => m.k === 'p').length === 5 && u.filter(m => m.k === 'g').length === 10, 'undo and redo are not sent as touches and values');
    await pg.mouse.click(x, y, { button: 'right' }); await wait(60); const items = await ev(() => [...document.querySelectorAll('#menu div')].map(d => d.textContent)); check(items.length === 3 && /MIDI LEARN/.test(items[0]) && /TYPE/.test(items[1]) && /RESET TO 35 %/.test(items[2]), 'the menu: ' + items.join(' | '));
    await ev(() => document.querySelectorAll('#menu div')[0].click()); check((await sent()).some(m => m.k === 'learn' && m.id === 'cutoff' && m.on === true), 'MIDI LEARN is not asked for');
    await ev(() => __N.fire('ccmap', { map: { cutoff: 21 }, learn: 'reso' })); check(await ev(() => document.querySelector('[data-id=cutoff]').dataset.cc === 'CC 21' && document.querySelector('[data-id=reso]').classList.contains('learn')), 'a learnt controller and a waiting control are not shown');
    await pg.mouse.click(x, y, { button: 'right' }); await wait(60); const it2 = await ev(() => [...document.querySelectorAll('#menu div')].map(d => d.textContent)); check(it2.length === 4 && /FORGET CC 21/.test(it2[1]), 'FORGET is not offered: ' + it2.join(' | '));
    await ev(() => document.querySelectorAll('#menu div')[1].click()); check((await sent()).some(m => m.k === 'unlearn' && m.id === 'cutoff'), 'FORGET is not sent'); await ev(() => __N.fire('ccmap', { map: {}, learn: '' }));
    await ev(() => __SY.typed('slidet')); await ev(() => __SY.closeOver()); await ev(() => { __SY.drawer(); __SY.typed('slidet'); }); await pg.keyboard.type('120 ms'); await pg.keyboard.press('Enter'); check(Math.abs(await ev(() => __SY.S.v.slidet) - 120) < 1e-6, 'a typed value: ' + await ev(() => __SY.S.v.slidet)); await ev(() => __SY.closeOver());
    await sent(); await ev(() => __N.fire('hostParam', { reso: .9, engine: 5, plain: 1, restart: 2, notelen: 3 })); check(await ev(() => document.querySelector('[data-id=reso] .vl').textContent === '90 %' && /rotate\(108deg\)/.test(document.querySelector('[data-id=reso] .ptr').style.transform) && document.querySelector('[data-id=engine] .win').textContent === 'RAZOR WING' && document.body.classList.contains('plain') && document.querySelector('[data-id=restart] .win').textContent === '1 BAR'), 'a move of the host does not move the controls');
    check(! (await sent()).some(m => m.k === 'p'), 'a move of the host is sent back'); await ev(() => __N.fire('hostParam', { plain: 0 }));
    //  each control, by its own kind
    const all = await ev(() => { const out = []; for (const id of __SY.S.order) { const p = __SY.S.P[id], to = p.kind === 5 || p.kind === 6 ? (__SY.S.v[id] === p.hi ? p.lo : p.hi) : __SY.fromNorm(id, .37); window.__sent.length = 0; __SY.once(id, to); const s = window.__sent.filter(m => m.k === 'p' && m.id === id); if (s.length !== 1 || Math.abs(s[0].v - to) > 1e-6) out.push(id);
        const c = __SY.CTL[id], shown = (c.vl || c.win || c.o).textContent; if (c.kind !== 'lever' && shown !== __SY.fmt(id, to)) out.push(id + ' shows ' + shown); } return out; });
    check(! all.length, 'not sent or not shown: ' + all.join(', '));
    const [lx, ly] = await center('[data-id=legato]'); await ev(() => { __SY.closeOver(); __SY.drawer(); }); const [sx, sy] = await center('[data-id=legato] .slot'); const was = await ev(() => __SY.S.v.legato); await pg.mouse.click(sx, sy); check(await ev(w => __SY.S.v.legato === 1 - w, was), 'a lever does not switch');
    await ev(() => __SY.closeOver()); const [ex, ey] = await center('[data-id=engine] .win'); await pg.mouse.click(ex, ey); await wait(50); check(await ev(() => document.querySelectorAll('#list div').length === 9), 'the list of drives'); await ev(() => document.querySelectorAll('#list div')[8].click()); check(await ev(() => __SY.S.v.engine === 8 && ! document.getElementById('list')), 'picking from a list');
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(50); await sent();
  }

  say('MIDI learn on every control: right-click, the menu, waiting shown, the controller shown, forgotten');
  {
    const done = {}; let n = 0, kinds = {};
    for (const [name, go] of ROUTES) {
      await ev(go); await wait(80); const r = await reach(pg);
      for (const id in r) { if (r[id] !== 1 || done[id]) continue; done[id] = name; ++n; const cc = 20 + (n % 70), sel = '#deck [data-id="' + id + '"]';
        const at = await ev(sel => { const e = document.querySelector(sel), q = e.getBoundingClientRect(); return [q.left + q.width / 2, q.top + q.height / 2, __SY.CTL[id = e.dataset.id].kind, __SY.S.P[id].name]; }, sel); kinds[at[2]] = (kinds[at[2]] || 0) + 1;
        await sent(); await pg.mouse.click(at[0], at[1], { button: 'right' }); await wait(25);
        let m = await ev(() => { const m = document.getElementById('menu'); if (! m) return null; const d = [...m.children], q = d[0].getBoundingClientRect(); return { t: d.map(x => x.textContent), x: q.left + q.width / 2, y: q.top + q.height / 2, in: q.left >= 0 && q.right <= innerWidth && q.top >= 0 && q.bottom <= innerHeight }; });
        if (! m || m.t[0] !== 'MIDI LEARN') { check(false, id + ' (' + name + '): a right-click gives no menu with MIDI LEARN: ' + JSON.stringify(m && m.t)); await ev(() => __SY.closePops && __SY.closePops()); continue; }
        check(m.in, id + ': the menu is not wholly in the window'); await pg.mouse.click(m.x, m.y); await wait(15); let q = await sent();
        check(q.some(x => x.k === 'learn' && x.id === id && x.on === true) && ! q.some(x => x.k === 'p'), id + ': MIDI LEARN is not asked for with its id, or the click moved the control: ' + JSON.stringify(q));
        await ev(id => __N.fire('ccmap', { map: {}, learn: id }), id);
        let w = await ev(sel => { const e = document.querySelector(sel), nm = e.querySelector('.nm') || e, a = [...e.children].filter(c => getComputedStyle(c).animationName === 'lrn').length; return { cls: e.classList.contains('learn'), anim: a, note: document.getElementById('notice').textContent, others: document.querySelectorAll('#deck .learn').length }; }, sel);
        check(w.cls && w.anim >= 1 && w.others === 1 && /waiting/.test(w.note) && w.note.includes(at[3]), id + ': waiting is not shown (the name pulsing, and said by name): ' + JSON.stringify(w));
        await pg.mouse.click(at[0], at[1], { button: 'right' }); await wait(25); check(await ev(() => (document.querySelector('#menu div') || {}).textContent === 'CANCEL MIDI LEARN'), id + ': a waiting control does not offer to cancel'); await ev(() => document.querySelector('#menu div').click()); q = await sent(); check(q.some(x => x.k === 'learn' && x.id === id && x.on === false), id + ': cancel is not sent');
        await ev(a => __N.fire('ccmap', { map: { [a[0]]: a[1] }, learn: '' }), [id, cc]);
        w = await ev(sel => { const e = document.querySelector(sel), tag = getComputedStyle(e, '::after'); return { cc: e.dataset.cc, shown: tag.content, size: parseFloat(tag.fontSize) * __SY.S.scale, cls: e.classList.contains('learn'), note: document.getElementById('notice').textContent, hint: __SY.hintOf(e.dataset.id)[1] }; }, sel);
        check(w.cc === 'CC ' + cc && /CC/.test(w.shown) && ! w.cls && w.note.includes('CC ' + cc) && w.note.includes(at[3]) && w.hint.includes('MIDI CC ' + cc), id + ': the learnt controller is not shown at the control, in the notice and in the hint: ' + JSON.stringify(w));
        await pg.mouse.click(at[0], at[1], { button: 'right' }); await wait(25); m = await ev(() => [...document.querySelectorAll('#menu div')].map(x => x.textContent));
        check(m[0] === 'MIDI LEARN  (now CC ' + cc + ')' && m[1] === 'FORGET CC ' + cc, id + ': the menu of a learnt control: ' + JSON.stringify(m)); await ev(() => document.querySelectorAll('#menu div')[1].click()); q = await sent(); check(q.some(x => x.k === 'unlearn' && x.id === id), id + ': FORGET is not sent');
        await ev(() => __N.fire('ccmap', { map: {}, learn: '' })); check(await ev(sel => document.querySelector(sel).dataset.cc === undefined, sel), id + ': a forgotten controller is still shown');
      }
    }
    await ev(() => __SY.closeOver()); if (! quiet) console.log('     ' + n + ' controls learnt by right-click: ' + Object.entries(kinds).map(e => e[1] + ' ' + e[0]).join(', '));
    check(n === data.params.length, 'only ' + n + ' of ' + data.params.length + ' controls can be learnt: missing ' + data.params.map(p => p.id).filter(id => ! done[id]));
    //  waiting stays said for as long as it waits; a controller that cannot be learnt is named, and the waiting goes on
    await ev(() => __N.fire('ccmap', { map: {}, learn: 'decay' })); await wait(3300); check(await ev(() => /waiting/.test(document.getElementById('notice').textContent) && document.querySelector('[data-id=decay]').classList.contains('learn')), 'waiting is no longer said after three seconds');
    for (const [c, word] of [[64, 'pedal'], [0, 'bank'], [121, 'channel'], [100, 'parameter numbers']]) { await ev(c => __N.fire('ccmap', { map: {}, learn: 'decay', refused: c }), c); const t = await ev(() => document.getElementById('notice').textContent); check(t.includes('CC ' + c) && t.includes(word) && /cannot be learnt/.test(t) && await ev(() => document.querySelector('[data-id=decay]').classList.contains('learn')), 'a controller that cannot be learnt is not named: ' + t); }
    await wait(3000); check(await ev(() => /waiting/.test(document.getElementById('notice').textContent)), 'after the refusal it no longer says that it waits'); await ev(() => __N.fire('ccmap', { map: {}, learn: '' })); check(await ev(() => /cancelled/.test(document.getElementById('notice').textContent) && ! document.querySelector('#deck .learn')), 'the end of waiting is not said');
    //  all of them bound at once, and after a change of sound: every one still shown
    await ev(() => { const map = {}; __SY.S.order.forEach((id, i) => map[id] = id === 'reso' ? 1 : 20 + i); __N.fire('ccmap', { map, learn: '' }); window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[6] }); }); await wait(120);
    check(await ev(() => __SY.S.order.every(id => (document.querySelector('#deck [data-id="' + id + '"]').dataset.cc || '').startsWith('CC ')) && document.querySelector('[data-id=reso]').dataset.cc === 'CC 1'), 'with every control learnt, or after a change of sound, a controller is not shown'); await ev(() => { __N.fire('ccmap', { map: {}, learn: '' }); window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: 0 }); }); await wait(80); await sent();
    //  what cannot be learnt, and says so by having no such menu: lane steps, dice and locks, the rack's own controls
    await ev(() => BWFX.open()); await wait(250); const rk = await ev(() => { const r = document.querySelector('.bwfx-win input[type=range]'); if (! r) return 'none'; const q = r.getBoundingClientRect(); return [q.left + q.width / 2, q.top + q.height / 2]; });
    if (Array.isArray(rk)) { await pg.mouse.click(rk[0], rk[1], { button: 'right' }); await wait(40); check(await ev(() => ! document.getElementById('menu')), 'the rack opens the panel\'s own menu'); } await ev(() => { try { BWFX.close(); } catch (e) {} __SY.closeOver(); }); await wait(80); await sent();
  }

  say('after the check of 261231.3: Shift-drag on counters, TUNE in semitones, typed values, lists, levers, a name being typed');
  {
    const lane = n => ev(n => (window.__N.lanes.split('\n').find(l => l.startsWith(n + ' ')) || ''), n);
    const val = id => ev(id => __SY.S.v[id], id), txt = id => ev(id => { const c = __SY.CTL[id]; return (c.vl || c.win || c.o).textContent; }, id), host = o => ev(o => __N.fire('hostParam', o), o);
    const goTo = async id => { for (const [, go] of ROUTES) { await ev(go); await wait(70); if ((await reach(pg))[id] === 1) break; } return center('#deck [data-id="' + id + '"]'); };
    const drag = async (x, y, dy, shift) => { if (shift) await pg.keyboard.down('Shift'); await pg.mouse.move(x, y); await pg.mouse.down(); for (let i = 1; i <= Math.abs(dy); ++i) await pg.mouse.move(x, y + Math.sign(dy) * i); await pg.mouse.up(); if (shift) await pg.keyboard.up('Shift'); await wait(30); };
    //  F14: Shift-drag on a counter
    let [x, y] = await goTo('accvel'); await host({ accvel: 65 }); await drag(x, y, -60, true); let v = await val('accvel'); check(v >= 69 && v <= 74, 'ACCENT FROM, 60 px with Shift: from 65 to ' + v + ' (about 6 steps wanted)');
    await host({ accvel: 65 }); await drag(x, y, -30, false); v = await val('accvel'); check(v >= 90 && v <= 100, 'ACCENT FROM, 30 px plainly: from 65 to ' + v);
    [x, y] = await goTo('replies'); await host({ replies: 1 }); await drag(x, y, -60, true); v = await val('replies'); check(v === 2 || v === 3, 'REPLIES, 60 px with Shift: ' + v + ' (Shift has no meaning with four positions; it must still move)');
    //  R6: TUNE by wheel, arrows and drag in whole semitones, with Shift in tenths, and shown as it is
    [x, y] = await goTo('tune'); await host({ tune: 0 }); await pg.mouse.move(x, y); await pg.mouse.wheel({ deltaY: -100 }); await wait(40); check(await val('tune') === 1 && await txt('tune') === '+1 st', 'TUNE, one click of the wheel: ' + await val('tune') + ' shown ' + await txt('tune'));
    await pg.keyboard.down('Shift'); await pg.mouse.wheel({ deltaY: -100 }); await pg.keyboard.up('Shift'); await wait(40); check(Math.abs(await val('tune') - 1.1) < 1e-6 && await txt('tune') === '+1.10 st', 'TUNE, a click with Shift: ' + await val('tune') + ' shown ' + await txt('tune'));
    await host({ tune: -3.75 }); check(await txt('tune') === '-3.75 st', 'TUNE hides what it holds: -3.75 is shown as ' + await txt('tune'));
    await ev(() => document.querySelector('#deck [data-id=tune]').focus()); await pg.keyboard.press('ArrowUp'); await wait(30); check(await val('tune') === -3, 'TUNE, arrow up from -3.75: ' + await val('tune')); await pg.keyboard.press('ArrowDown'); await pg.keyboard.press('ArrowDown'); await wait(30); check(await val('tune') === -5, 'TUNE, two arrows down: ' + await val('tune'));
    await host({ tune: 0 }); await drag(x, y, -40, false); v = await val('tune'); check(v === Math.round(v) && v >= 4 && v <= 6, 'TUNE dragged 40 px: ' + v + ' (whole semitones wanted)'); await drag(x, y, -20, true); const w = await val('tune'); check(Math.abs(w * 10 - Math.round(w * 10)) < 1e-6 && w > v && w < v + .6, 'TUNE dragged 20 px with Shift: ' + w + ' (tenths wanted)'); await host({ tune: 0 });
    await host({ bendrange: 7 }); check(await txt('bendrange') === '7 st', 'BEND RANGE is shown as ' + await txt('bendrange')); await host({ volume: -36 }); check(await txt('volume') === 'OFF', 'VOLUME at the bottom is shown as ' + await txt('volume')); await host({ volume: 0, bendrange: 2 });
    //  typed values: seconds, OFF, and a field that is only looked at
    await goTo('decay'); await ev(() => document.querySelector('#deck [data-id=decay]').focus()); await pg.keyboard.press('Enter'); await wait(40); await pg.keyboard.type('1.5 s'); await pg.keyboard.press('Enter'); await wait(40); check(await val('decay') === 1500 && await txt('decay') === '1500 ms', 'DECAY typed as 1.5 s: ' + await val('decay'));
    await ev(() => document.querySelector('#deck [data-id=decay]').focus()); await pg.keyboard.press('Enter'); await wait(40); await pg.keyboard.type('250'); await pg.keyboard.press('Enter'); await wait(40); check(await val('decay') === 250, 'DECAY typed as 250: ' + await val('decay'));
    await goTo('volume'); await ev(() => document.querySelector('#deck [data-id=volume]').focus()); await pg.keyboard.press('Enter'); await wait(40); await pg.keyboard.type('off'); await pg.keyboard.press('Enter'); await wait(40); check(await val('volume') === -36, 'VOLUME typed as off: ' + await val('volume')); await host({ volume: 0 });
    await host({ cutoff: .3777 }); await sent(); await ev(() => document.querySelector('#deck [data-id=cutoff]').focus()); await pg.keyboard.press('Enter'); await wait(40); check(await ev(() => (document.getElementById('typed') || {}).value === '38 %'), 'the field does not open on the value shown'); await pg.keyboard.press('Enter'); await wait(40);
    check(Math.abs(await val('cutoff') - .3777) < 1e-6 && ! (await sent()).some(m => m.k === 'p'), 'a field opened and left with Enter rounds the value: ' + await val('cutoff'));
    await ev(() => document.querySelector('#deck [data-id=cutoff]').focus()); await pg.keyboard.press('Enter'); await wait(40); await ev(() => document.getElementById('typed').blur()); await wait(40); check(Math.abs(await val('cutoff') - .3777) < 1e-6 && ! await ev(() => document.getElementById('typed')), 'a field opened and left by clicking elsewhere changes the value');
    //  lists: wheel and arrows go the same way; levers take the wheel
    [x, y] = await goTo('engine'); await host({ engine: 3 }); await ev(() => document.querySelector('#deck [data-id=engine]').focus()); await pg.keyboard.press('ArrowDown'); await wait(30); const e1 = await val('engine'); await pg.mouse.move(x, y); await pg.mouse.wheel({ deltaY: 100 }); await wait(30); const e2 = await val('engine'); await pg.keyboard.press('ArrowUp'); await wait(30); const e3 = await val('engine'); await pg.mouse.wheel({ deltaY: -100 }); await wait(30);
    check(e1 === 4 && e2 === 5 && e3 === 4 && await val('engine') === 3, 'DIRT ENGINE: arrow down, wheel down, arrow up, wheel up from the third: ' + [e1, e2, e3, await val('engine')] + ' (4, 5, 4, 3 wanted: down is the next in the list for both)'); await host({ engine: 0 });
    [x, y] = await goTo('legato'); await host({ legato: 0 }); await pg.mouse.move(x, y); await pg.mouse.wheel({ deltaY: -100 }); await wait(30); const l1 = await val('legato'); await pg.mouse.wheel({ deltaY: 100 }); await wait(30); check(l1 === 1 && await val('legato') === 0, 'a lever does not take the wheel: ' + l1 + ', ' + await val('legato')); await host({ legato: 1 });
    //  names and texts
    const names = await ev(() => ({ la: __SY.hintOf('la_amt')[0], lf: __SY.hintOf('lf_amt')[0], cut: __SY.hintOf('cutoff')[0], keys: [...document.querySelectorAll('.mk')].map((b, i) => (__SY.hintOf('mk' + i) || [])[1] || '').join(' | '), more: ['sndPrev', 'sndNext', 'meter', 'size60', 'size200'].filter(k => ! __SY.hintOf(k) || __SY.hintOf(k)[1].length < 12) }));
    check(names.la === 'ACCENT LANE' && names.lf === 'FILTER LANE' && names.cut === 'CUTOFF', 'a lane\'s AMOUNT is not told from the knob of the same name: ' + names.la + ', ' + names.lf);
    check(/up to C3/.test(names.keys) && ! /C4/.test(names.keys) && /GRUDGE or battery/.test(names.keys) && /or a note sounding/.test(names.keys), 'the marker keys say what they do: ' + names.keys.slice(0, 200)); check(names.more.length === 0, 'no hint on: ' + names.more);
    await ev(() => { __SY.closeOver(); __SY.openLane(5); }); await wait(120); check(await ev(() => { const t = [...document.scripts].map(s => s.textContent).join(''); return t.includes('label: "CUTOFF ± 1.2 OCT"') && ! t.includes('± 2 OCT'); }), 'the FILTER lane does not say how far its cutoff goes');
    await ev(() => { __SY.closeOver(); __SY.openLane(4); }); await wait(120); await ev(() => __SY.applyPattern(4, __SY.PATTERNS[4][0][1])); await wait(60); check(/\| 0 0\.775 \|/.test(await lane('DIRT')), 'a DIRT pattern does not give the new HOW MUCH: ' + await lane('DIRT')); await ev(() => __SY.undo()); await ev(() => __SY.closeOver());
    //  F18: a name being typed keeps the keyboard when the list is drawn again
    await ev(() => __SY.chart(true)); await wait(80); await sent(); await ev(() => document.getElementById('saveName').focus()); await pg.keyboard.type('MY'); await ev(() => __N.fire('edited', true)); await wait(60); await pg.keyboard.type('BASS'); await wait(60); const nm = await ev(() => document.getElementById('saveName').value), played = (await sent()).filter(m => m.k === 'n').length;
    check(nm === 'MYBASS' && played === 0, 'a name being typed loses the keyboard when the list is drawn again: the field holds "' + nm + '", ' + played + ' notes were played'); await ev(() => { __N.fire('edited', false); __SY.closeOver(); }); await wait(60); await sent();
  }

  say('the lanes: their own lengths, the step now playing, WILD as the engine has it');
  {
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[6] })); await wait(60);
    const st = await ev(() => __SY.LANES.map((n, l) => { const s = document.querySelector('.strip[data-lane=' + n + ']'), c = [...s.querySelectorAll('.st')]; return { n, real: c.filter(x => ! x.classList.contains('g')).length, len: __SY.LN[l].len, shown: s.querySelector('.len').textContent, off: s.classList.contains('off'), end: parseFloat(s.querySelector('.end').style.left) }; }));
    for (const s of st) check(s.real === s.len && +s.shown === s.len && Math.abs(s.end - 2 - s.len * 24) < .5, s.n + ': ' + s.real + ' steps shown for ' + s.len); check(st[3].len === 8 && st[6].len === 5 && ! st[3].off && st[0].off, 'PROCESSION\'s lanes');
    await ev(() => __N.play('wander', 40)); const lit = await ev(() => ({ want: __N.fire && __SY.M.t.steps, got: __SY.LANES.map(n => [...document.querySelectorAll('.strip[data-lane=' + n + '] .st')].findIndex(c => c.classList.contains('lit'))) })); check(JSON.stringify(lit.want) === JSON.stringify(lit.got), 'the lit steps ' + lit.got + ' for the engine\'s ' + lit.want);
    await ev(() => __N.play(null)); check(await ev(() => ! document.querySelector('.st.lit')), 'a step stays lit in silence');
    const w = await ev(d => { const out = [], S = __SY.S, set = (text, v) => { __N.fire('lanes', { text, locks: 0 }); __N.fire('hostParam', Object.assign({ la_wild: 0, lo_wild: 0, lp_wild: 0, lx_wild: 0, ld_wild: 0, lf_wild: 0, lp_amt: 0, lx_amt: 0 }, v)); };
      const z = n => new Array(n).fill(0).join(' ');
      set('syre-lanes 1\nACCENT 16 ' + d.accent.seed + ' | ' + z(16) + ' | |\n', { la_wild: d.accent.wild }); const a = d.accent.on.map((_, i) => __SY.stepNow(0, i).a); if (a.join() !== d.accent.on.join()) out.push('ACCENT ' + a + ' for ' + d.accent.on);
      set('syre-lanes 1\nOCTAVE 12 ' + d.octave.seed + ' | ' + z(12) + ' | |\n', { lo_wild: 1 }); const o = d.octave.oct.map((_, i) => __SY.stepNow(2, i).a); if (o.join() !== d.octave.oct.join()) out.push('OCTAVE ' + o + ' for ' + d.octave.oct);
      set('syre-lanes 1\nPLACE 8 ' + d.place.seed + ' | ' + z(8) + ' | ' + z(8) + ' |\n', { lp_wild: 1, lp_amt: 1 }); d.place.xy.forEach(([x, y], i) => { const p = __SY.placeOf(i, 0); if (Math.hypot(p[0] - x, p[1] - y) > .004) out.push('PLACE ' + i + ' ' + p + ' for ' + [x, y]); });
      set('syre-lanes 1\nDISTANCE 8 ' + d.dist.seed + ' | ' + z(8) + ' | |\n', { lx_wild: 1, lx_amt: 1 }); d.dist.r.forEach((r, i) => { const p = __SY.placeOf(0, i); if (Math.abs(Math.hypot(p[0], p[1]) - r) > .004) out.push('DISTANCE ' + i + ' ' + Math.hypot(p[0], p[1]) + ' for ' + r); });
      set('syre-lanes 1\nDIRT 8 ' + d.dirt.seed + ' | ' + z(8) + ' | ' + z(8) + ' |\nFILTER 8 ' + d.filter.seed + ' | ' + z(8) + ' | ' + z(8) + ' | ' + z(8) + '\n', { ld_wild: 1, lf_wild: 1 }); const e = d.dirt.eng.map((_, i) => __SY.stepNow(4, i).a), f = d.filter.filt.map((_, i) => __SY.stepNow(5, i).a - 1); if (e.join() !== d.dirt.eng.join()) out.push('DIRT ' + e + ' for ' + d.dirt.eng); if (f.join() !== d.filter.filt.join()) out.push('FILTER ' + f + ' for ' + d.filter.filt);
      if (document.querySelectorAll('.strip[data-lane=DIRT] .st.w:not(.g)').length !== 8) out.push('WILD steps are not marked');
      return out; }, data.wild);
    check(! w.length, 'WILD is not the engine\'s: ' + w.slice(0, 3).join('; '));
    const pl = await ev(d => { __N.fire('lanes', { text: 'syre-lanes 1\nPLACE 1 1 | 1 | 0 |\nDISTANCE 3 1 | 0 0.5 1 | |\n', locks: 0 }); __N.fire('hostParam', { lp_wild: 0, lx_wild: 0, ld_wild: 0, lf_wild: 0, lp_amt: 1, lx_amt: 1 }); return d.right.map(([x, y], i) => { const p = __SY.placeOf(0, i); return Math.hypot(p[0] - x, p[1] - y); }); }, data.plan);
    check(pl.every(d => d < .004), 'the floor plan\'s places are not the engine\'s: ' + pl);
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(50); await sent();
  }

  say('a lane opened large: steps drawn, lengths set, patterns, the drives and filters by name');
  {
    const cell = (lane, row, i, fy) => ev(([lane, row, i, fy]) => { const b = __SY.ED.blocks.find(b => b.l === lane), G = __SY.edGeom(b), R = G.rows[row], r = b.cv.getBoundingClientRect(), k = r.width / b.cv._r[2]; return [r.left + (G.x0 + (i + .5) * G.cw) * k, r.top + (R.y + R.h * fy) * k]; }, [lane, row, i, fy == null ? .5 : fy]);
    const lane = n => ev(n => (window.__N.lanes.split('\n').find(l => l.startsWith(n + ' ')) || ''), n);
    const [nx, ny] = await center('.strip[data-lane=ACCENT] .name'); await pg.mouse.click(nx, ny); await wait(80); check(await ev(() => __SY.S.open === 0 && !! document.getElementById('ed') && document.querySelector('#ed h3').textContent === 'ACCENT LANE'), 'a click on a lane does not open it');
    check(await ev(() => document.querySelectorAll('#deck [data-id=la_amt]').length === 1 && !! document.querySelector('#ed [data-id=la_amt]') && !! document.querySelector('#ed [data-die=ACCENT]')), 'the lane\'s AMOUNT, WILD, die and lock do not come along');
    await sent(); let [x, y] = await cell(0, 0, 0); await pg.mouse.click(x, y); let t = await lane('ACCENT'); check(/^ACCENT 16 11 \| 1 0 1 0 0 1/.test(t), 'a click on step 1: ' + t);
    const s1 = await sent(); check(s1.some(m => m.k === 'lanes' && m.text.includes('ACCENT 16 11 | 1 0 1')), 'the edit is not sent as the engine\'s text');
    [x, y] = await cell(0, 0, 6); const [x2] = await cell(0, 0, 9); await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(x2, y, { steps: 8 }); await pg.mouse.up(); t = await lane('ACCENT'); check(/^ACCENT 16 11 \| 1 0 1 0 0 1 1 1 1 1 1 0 1/.test(t), 'drawing across steps 7 to 10: ' + t);
    const [bx, by] = await ev(() => { const b = __SY.ED.blocks[0], G = __SY.edGeom(b), r = b.cv.getBoundingClientRect(), k = r.width / b.cv._r[2]; return [r.left + (G.x0 + 16 * G.cw) * k, r.top + (G.rows[0].y + 30) * k, k]; }); const [c5] = await cell(0, 0, 4.5);
    await pg.mouse.move(bx, by); await pg.mouse.down(); await pg.mouse.move(c5, by, { steps: 6 }); await pg.mouse.up(); t = await lane('ACCENT'); check(/^ACCENT 5 11 \| 1 0 1 0 0 \|/.test(t), 'dragging the end to 5 steps: ' + t);
    check(await ev(() => document.querySelectorAll('.strip[data-lane=ACCENT] .st:not(.g)').length === 5), 'the strip does not follow the editor');
    await ev(() => __SY.undo()); t = await lane('ACCENT'); check(/^ACCENT 16 11 \| 1 0 1 0 0 1 1 1 1 1 1/.test(t), 'undo of the length: ' + t); await ev(() => { __SY.undo(); __SY.undo(); }); t = await lane('ACCENT'); check(/^ACCENT 16 11 \| 0 0 1 0 0 1 0 0 0 0 1 0 1 0 0 1/.test(t), 'undo of the drawing: ' + t);
    await ev(() => document.querySelector('[data-pat="ACCENT:EVERY 3RD"]').click()); t = await lane('ACCENT'); check(/^ACCENT 3 11 \| 1 0 0 \|/.test(t), 'a pattern: ' + t);
    await ev(() => __SY.closeOver()); check(await ev(() => !! document.querySelector('.strip[data-lane=ACCENT] [data-id=la_amt]') && ! document.getElementById('ed')), 'closing does not put the lane\'s knobs back');
    await ev(() => __SY.openLane(4)); await wait(60); const names = await ev(() => __SY.ED.blocks[0].rows[0].labels); check(names.length === 9 && names[8] === 'SUPERNOVA' && names[1] === 'IDLE BURN', 'the DIRT lane does not name the eight drives');
    [x, y] = await cell(4, 0, 2, (8 + .5) / 9); await pg.mouse.click(x, y); t = await lane('DIRT'); check(/^DIRT 4 15 \| 0 5 8 6 \| 0 0\.7746 0\.775 0\.7071/.test(t), 'SUPERNOVA on step 3: ' + t);
    [x, y] = await cell(4, 1, 2, .2); await pg.mouse.click(x, y); t = await lane('DIRT'); check(/\| 0 0\.7746 0\.8\d? 0\.7071/.test(t), 'how much, on step 3: ' + t);
    check((await ev(() => [...document.querySelectorAll('.strip[data-lane=DIRT] .st:not(.g) s')].map(s => s.textContent))).join() === 'RW,SN,WF', 'the strip does not show which drives');
    await ev(() => __SY.openLane(5)); await wait(60); check((await ev(() => __SY.ED.blocks[0].rows[0].labels)).join() === 'AS FILTER,SYRE,GROWL,SCREAM,LADDER', 'the FILTER lane does not name the four filters');
    [x, y] = await cell(5, 0, 0, 2.5 / 5); await pg.mouse.click(x, y); [x, y] = await cell(5, 1, 0, .1); await pg.mouse.click(x, y); [x, y] = await cell(5, 2, 1, .9); await pg.mouse.click(x, y); t = await lane('FILTER'); check(/^FILTER 3 16 \| 2 3 4 \| 0\.[89]\d? 0\.3 -0\.3 \| 0 -0\.[89]\d? 0\.2/.test(t), 'filter, cutoff and resonance of a step: ' + t);
    check((await ev(() => [...document.querySelectorAll('.strip[data-lane=FILTER] .st:not(.g) s')].map(s => s.textContent))).join() === 'GR,SC,LA', 'the strip does not show which filters');
    await pg.keyboard.press('Escape'); check(await ev(() => ! document.getElementById('ed')), 'Esc does not close');
    //  die and lock
    const seed0 = await ev(() => __SY.LN[2].seed); await ev(() => document.querySelector('[data-die=OCTAVE]').click()); const seed1 = await ev(() => __SY.LN[2].seed); check(seed1 !== seed0 && (await lane('OCTAVE')).startsWith('OCTAVE 5 ' + seed1 + ' '), 'the die does not draw a new seed');
    await sent(); await ev(() => document.querySelector('[data-lock=OCTAVE]').click()); check((await sent()).some(m => m.k === 'locks' && m.v === 4) && await ev(() => document.querySelector('[data-lock=OCTAVE]').classList.contains('lit')), 'the lock is not told or shown');
    await ev(() => document.querySelector('[data-die=OCTAVE]').click()); check(await ev(s => __SY.LN[2].seed === s, seed1), 'the die changed a locked seed'); await ev(() => document.querySelector('[data-lock=OCTAVE]').click());
    //  the length from the strip itself
    const e = await ev(() => { const r = document.querySelector('.strip[data-lane=SLIDE] .end').getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2, __SY.S.scale]; }); await pg.mouse.move(e[0], e[1]); await pg.mouse.down(); await pg.mouse.move(e[0] + 24 * 4 * e[2], e[1], { steps: 5 }); await pg.mouse.up(); t = await lane('SLIDE'); check(/^SLIDE 11 12 /.test(t) && await ev(() => ! document.getElementById('ed')), 'dragging the end of a strip: ' + t);
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(50);
  }

  say('the floor plan: directions round the head, distances as rings, every place that will occur');
  {
    const lane = n => ev(n => (window.__N.lanes.split('\n').find(l => l.startsWith(n + ' ')) || ''), n);
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[6] })); await wait(60); const [nx, ny] = await center('.strip[data-lane=DISTANCE] .name'); await pg.mouse.click(nx, ny); await wait(80);
    const st = await ev(() => ({ open: !! document.getElementById('plan'), dots: __SY.PLAN.dots.length, handles: __SY.PLAN.handles.length, room: !! document.querySelector('#ed [data-id=room]'), phones: !! document.querySelector('#ed [data-id=phones]'), tails: document.querySelectorAll('#ed .tail').length, pats: [...document.querySelectorAll('#ed [data-pat]')].map(b => b.dataset.pat) }));
    check(st.open && st.room && st.phones && st.tails === 2, 'PLACE and DISTANCE do not open as one floor plan with ROOM and LISTENING ON'); check(st.dots === 40 && st.handles === 8, 'PROCESSION: ' + st.dots + ' places for 8 directions and 5 distances');
    check(['PLACE:CIRCLE', 'PLACE:HALF CIRCLE IN FRONT', 'PLACE:PING-PONG', 'PLACE:FRONT, BACK', 'PLACE:EVERY 3RD BEHIND', 'PLACE:SPREAD', 'DISTANCE:WALKING AWAY', 'DISTANCE:COMING CLOSER', 'DISTANCE:CLOSE ON THE BEAT', 'DISTANCE:NEAR, FAR', 'DISTANCE:RANDOM WALK'].every(p => st.pats.includes(p)), 'patterns are missing: ' + st.pats);
    //  the dots are where the engine puts the notes
    const d = await ev(() => { const P = __SY.PLAN, k = P.R / P.max; return __SY.PLAN.dots.map(([x, y, pi, di]) => { const p = __SY.placeOf(pi, di, true); return Math.hypot(P.cx + p[0] * k - x, P.cy - p[1] * k - y); }).reduce((a, b) => Math.max(a, b), 0); }); check(d < .01, 'the dots are not at the engine\'s places');
    const h = i => ev(i => { const c = document.getElementById('plan'), r = c.getBoundingClientRect(), k = r.width / c._r[2], q = __SY.PLAN.handles[i]; return [r.left + q[0] * k, r.top + q[1] * k, r.left + __SY.PLAN.cx * k, r.top + __SY.PLAN.cy * k, k]; }, i);
    let [x, y, cx, cy, k] = await h(1); await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(cx - 120 * k, cy, { steps: 6 }); await pg.mouse.up(); let t = await lane('PLACE');
    check(/^PLACE 8 14 \| 0 -1 1 /.test(t) && / \| 1 0 0 -0\.7/.test(t), 'with DISTANCE on, dragging step 2 to the left gives the direction only: ' + t);
    await ev(() => __SY.once('lx_amt', 0)); await wait(40); check(await ev(() => __SY.PLAN.dots.length === 8), 'without DISTANCE there is one place per step');
    [x, y, cx, cy, k] = await h(2); await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(cx + 60 * k, cy + 30 * k, { steps: 6 }); await pg.mouse.up(); t = await lane('PLACE'); const m = /^PLACE 8 14 \| 0 -1 (\S+) .*? \| 1 0 (\S+) /.exec(t);
    check(m && Math.abs(+m[1] - 60 / 185 * 1.38) < .02 && Math.abs(+m[2] - (-30 / 185 * 1.38)) < .02, 'without DISTANCE a dot is dragged to a direction and a distance: ' + t);
    const b = await ev(() => { const b = __SY.ED.blocks.find(b => b.l === 6), G = __SY.edGeom(b), R = G.rows[0], r = b.cv.getBoundingClientRect(), k = r.width / b.cv._r[2]; return [r.left + (G.x0 + 1.5 * G.cw) * k, r.top + (R.y + R.h * .5) * k]; }); await pg.mouse.click(b[0], b[1]); t = await lane('DISTANCE'); check(/^DISTANCE 5 17 \| 0 0\.5 0\.65 1 0\.5/.test(t), 'a DISTANCE step drawn to half way: ' + t);
    await ev(() => document.querySelector('[data-pat="DISTANCE:WALKING AWAY"]').click()); t = await lane('DISTANCE'); check(/^DISTANCE 5 17 \| 0 0\.25 0\.5 0\.75 1 \|/.test(t), 'WALKING AWAY: ' + t);
    await ev(() => document.querySelector('[data-pat="PLACE:PING-PONG"]').click()); t = await lane('PLACE'); check(/^PLACE 2 14 \| -1 1 \| 0\.3 0\.3/.test(t), 'PING-PONG: ' + t);
    await ev(() => { __SY.once('lx_amt', 1); for (let i = 20; i < 60; ++i) { __N.play('wander', i); if (__SY.M.t.note >= 0) break; } }); check(await ev(() => __SY.M.t.note >= 0 && Math.hypot(__SY.M.t.px, __SY.M.t.py) > .1), 'the sounding note has no place'); await ev(() => __N.play(null));
    await ev(() => __SY.once('phones', 1)); check(await ev(() => document.querySelector('[data-id=phones] .o').textContent === 'SPEAKERS'), 'LISTENING ON'); await ev(() => __SY.closeOver());
    check(await ev(() => document.querySelectorAll('#deck [data-id=room]').length === 1 && document.querySelectorAll('#deck [data-id=phones]').length === 1 && !! document.querySelector('.strip[data-lane=PLACE] [data-id=lp_wild]')), 'closing the plan loses or doubles a control');
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(50); await sent();
  }

  say('sounds and lane sets, the demo riff, the marker keys, ALL OFF');
  {
    check(await ev(() => document.querySelector('#snd .n').textContent === 'FIRST PRESSING' && document.querySelector('#snd .g').textContent === 'PLAIN'), 'the sound is not named');
    await ev(() => document.querySelectorAll('#snd .ar')[1].click()); await wait(40); let s = await sent(); check(s[0].k === 'keep' && s[1].k === 'factory' && s[1].i === 1 && await ev(() => document.querySelector('#snd .n').textContent === 'HOLLOW CROWN' && __SY.S.v.wave === 1), 'the next sound');
    await ev(() => __SY.undo()); await wait(40); s = await sent(); check(s.some(m => m.k === 'restore') && await ev(() => document.querySelector('#snd .n').textContent === 'FIRST PRESSING' && __SY.S.v.wave === 0), 'undo of a change of sound');
    const [x, y] = await center('#snd .n'); await pg.mouse.click(x, y); await wait(60); const c = await ev(() => ({ open: ! document.getElementById('chart').hidden, sounds: document.querySelectorAll('#chart [data-sound]').length, sets: document.querySelectorAll('#chart [data-set]').length, groups: [...document.querySelectorAll('#chart .gcol .grp')].map(g => g.textContent), per: [...document.querySelectorAll('#chart .gcol')].map(g => g.querySelectorAll('[data-sound]').length), clipped: [...document.querySelectorAll('#chart .it.c')].filter(i => i.scrollWidth > i.clientWidth + 1).map(i => i.textContent), desc: document.querySelector('#chart .desc').textContent, first: __SY.S.factory[0].about, user: document.querySelectorAll('#chart [data-user]').length, usets: document.querySelectorAll('#chart [data-userset]').length,
      cut: [...document.querySelectorAll('#chart .col, #chart .gcol, #chart .desc')].map(c => c.scrollHeight - c.clientHeight) }));
    check(c.open && c.sounds === 62 && c.sets === 8 && c.user === 1 && c.usets === 1 && c.groups.join() === 'PLAIN,DIRTY,DEEP,WANDERING,ANSWERING,FALLING APART' && c.per.join() === '11,11,11,10,9,10', 'the list: ' + JSON.stringify(c)); check(c.cut.every(d => d <= 1), 'the lists do not fit without scrolling: ' + c.cut);
    check(c.clipped.length === 0, 'names cut short in the list: ' + c.clipped); check(c.desc.includes('FIRST PRESSING') && c.desc.includes(c.first), 'the strip does not say what the present sound does: ' + c.desc);
    { const [hx, hy] = await center('#chart [data-sound="' + await ev(() => __OLD[6]) + '"]'); await pg.mouse.move(hx, hy); await wait(40); const d = await ev(() => [document.querySelector('#chart .desc').textContent, __SY.S.factory[__OLD[6]].about]); check(d[0].includes('PROCESSION') && d[0].includes(d[1]), 'the strip does not follow the pointer: ' + d[0]);
      const [sx, sy2] = await center('#chart [data-set="2"]'); await pg.mouse.move(sx, sy2); await wait(40); const e = await ev(() => [document.querySelector('#chart .desc').textContent, __SY.S.laneSets[2].about]); check(e[0].includes(e[1]), 'the strip does not describe a lane set: ' + e[0]);
      await pg.mouse.move(5, 5); await wait(40); check(await ev(() => document.querySelector('#chart .desc').textContent.includes('FIRST PRESSING')), 'the strip does not return to the present sound');
      const ov = await ev(() => { const r = [...document.querySelectorAll('#chart .gcol, #chart .desc, #chart .col, #chart .abs, #chart #chartx')].map(e => e.getBoundingClientRect()); let n = 0; for (let i = 0; i < r.length; ++i) for (let j = i + 1; j < r.length; ++j) if (r[i].left < r[j].right - 1 && r[j].left < r[i].right - 1 && r[i].top < r[j].bottom - 1 && r[j].top < r[i].bottom - 1) ++n; return n; }); check(ov === 0, 'parts of the list lie over each other: ' + ov); }
    await ev(() => document.querySelector('#chart [data-set="2"]').click()); await wait(40); s = await sent(); check(s.some(m => m.k === 'laneSet' && m.i === 2) && await ev(() => __SY.LN[3].len === 8 && __SY.S.v.lx_amt > .8 && document.querySelector('#snd .ls').textContent === 'lanes: ROUND THE HEAD' && document.querySelector('#snd .n').textContent === 'FIRST PRESSING'), 'a lane set does not bring its lanes, or changes the sound');
    await ev(() => { document.getElementById('saveName').value = 'MINE'; document.getElementById('saveSound').click(); document.getElementById('saveSet').click(); document.querySelector('#chart [data-user] .del').click(); document.querySelector('#chart [data-userset]').click(); }); s = await sent();
    check(s.some(m => m.k === 'userSave' && m.name === 'MINE') && s.some(m => m.k === 'laneSetSave' && m.name === 'MINE') && s.some(m => m.k === 'userDelete' && m.file === 'CELLAR.json') && s.some(m => m.k === 'laneSetLoad' && m.file === 'MY ROUND.json'), 'saving, deleting and loading one\'s own: ' + JSON.stringify(s.map(m => m.k)));
    await ev(() => __N.fire('edited', true)); check(await ev(() => document.querySelector('#snd .e').textContent === 'changed'), 'a changed sound is not marked'); await ev(() => __N.fire('notice', 'Saved MINE')); check(await ev(() => document.getElementById('notice').textContent === 'Saved MINE'), 'what the plug-in says is not shown'); await ev(() => __SY.closeOver());
    await ev(() => document.getElementById('demo').click()); s = await sent(); check(s.some(m => m.k === 'demo' && m.on === true) && await ev(() => document.getElementById('demo').classList.contains('lit')), 'the demo riff is not started'); await wait(300);
    check(await ev(() => __SY.M.t && ! __SY.M.t.idle && parseFloat(document.getElementById('lvl').style.height) > 5), 'the level does not move'); check(await ev(() => +document.querySelector('[data-id=cutoff] .live').style.opacity > 0), 'the filter\'s sweep is not shown');
    await ev(() => document.getElementById('demo').click()); s = await sent(); check(s.some(m => m.k === 'demo' && m.on === false), 'the demo riff is not stopped');
    const mk = await ev(() => [...document.querySelectorAll('.mk')].map(b => b.querySelector('.a').textContent + ' ' + b.querySelector('.k').textContent)); check(mk.join('|') === 'ACCENT C-2|SLIDE C#-2|OCTAVE DOWN D-2|OCTAVE UP D#-2|RESTART LANES E-2|HOLD LANES F-2|CLEAN F#-2|REPLY NOW G-2', 'the marker keys: ' + mk.join('|'));
    await ev(() => document.querySelectorAll('.mk')[1].click()); s = await sent(); check(s.length === 1 && s[0].k === 'n' && s[0].n === 1 && s[0].on === true && await ev(() => document.querySelectorAll('.mk')[1].classList.contains('held')), 'a marker key is not held');
    const [kx, ky] = await center('.key[data-n="33"]'); await pg.mouse.move(kx, ky); await pg.mouse.down(); s = await sent(); check(s[0] && s[0].k === 'n' && s[0].n === 33 && s[0].on && s[0].vel < .8, 'a key of the keyboard: ' + JSON.stringify(s));
    const [k2] = await center('.key[data-n="36"]'); await pg.mouse.move(k2, ky + 10, { steps: 4 }); s = await sent(); const on36 = s.findIndex(m => m.n === 36 && m.on); check(on36 >= 0 && s.length >= 2 && s.every((m, i) => m.k === 'n' && m.on === (i % 2 === 0)) && ! s[s.length - 1].on && s[s.length - 1].n !== 36, 'dragging to another key does not overlap the notes (a slide): ' + JSON.stringify(s)); await pg.mouse.up(); s = await sent(); check(s.some(m => m.n === 36 && ! m.on), 'the key is not let go');
    const kr = await ev(() => { const r = document.querySelector('.key[data-n="35"]').getBoundingClientRect(); return [r.left + r.width / 2, r.bottom - 6]; }); await pg.mouse.click(kr[0], kr[1]); s = await sent(); check(s[0].vel === 1, 'pressing low on a key is not an accent');
    await pg.keyboard.down('KeyA'); s = await sent(); check(s[0] && s[0].n === 36 && s[0].on, 'the computer keys'); await ev(() => document.getElementById('alloff').click()); s = await sent(); check(s.some(m => m.k === 'allOff') && s.some(m => m.k === 'n' && m.n === 36 && ! m.on) && await ev(() => ! document.querySelector('.mk.held')), 'ALL OFF: ' + JSON.stringify(s)); await pg.keyboard.up('KeyA');
    await ev(() => document.getElementById('keyhelp').click()); check(await ev(() => ! document.getElementById('help').hidden && /under the note it is meant for/.test(document.getElementById('help').textContent) && /C#-2/.test(document.getElementById('help').textContent)), 'the help on marking notes in a clip'); await ev(() => document.getElementById('keyhelp').click()); check(await ev(() => document.getElementById('help').hidden), 'the help does not close');
    await ev(() => document.getElementById('gear').click()); check(await ev(() => ! document.getElementById('setpop').hidden && /build 270101\.3/.test(document.getElementById('build').textContent)), 'the settings do not show the build'); await ev(() => document.querySelector('[data-size="1.5"]').click()); s = await sent(); check(s.some(m => m.k === 'size' && m.w === 2100), 'a size is not asked for'); await ev(() => __SY.closeOver());
    await ev(() => document.getElementById('bwfx').click()); await wait(200); check(await ev(() => window.BWFX && BWFX.isOpen()), 'the rack does not open'); { const g = await require('../../../shared/test/slide.js')(pg, '.bwfx-win'); check(g.seen > 3 && ! g.stuck, 'rack sliders a mouse cannot move: ' + JSON.stringify(g)); } await ev(() => BWFX.close());
    check(await ev(() => ! /303|TB-|roland|bassline/i.test(document.getElementById('deck').innerText + __SY.S.order.map(id => __SY.hintOf(id).join(' ')).join(' ') + [...document.querySelectorAll('[data-h]')].map(e => __SY.hintOf(e.dataset.h).join(' ')).join(' ') + __SY.S.factory.map(f => f.name + f.about).join(' ') + __SY.S.laneSets.map(f => f.name + f.about).join(' '))), 'a name that must not be there');
  }

  { say('MORPH: its own list, the sound that is loaded stays, marks on the knobs, NO SOUND');
    await sent(); const was = await ev(() => __SY.S.sound.name); await ev(() => document.getElementById('morphTo').click()); await wait(60);
    await ev(() => document.querySelector('#chart [data-sound="5"]').click()); await wait(60); let s = await sent();
    check(s.some(m => m.k === 'morphTo' && m.kind === 'factory' && m.i === 5) && ! s.some(m => m.k === 'factory' || m.k === 'keep'), 'picking sends ' + JSON.stringify(s.slice(0, 3)));
    check(await ev(w => __SY.S.sound.name === w && document.getElementById('chart').hidden && /^TO /.test(document.getElementById('morphTo').textContent), was), 'the loaded sound changed, the list stays, or the button does not say where');
    await ev(() => __SY.once('morph', .5)); await wait(60); check(await ev(() => __SY.ways().length > 3), 'no marks on the knobs'); await ev(() => __SY.once('morph', 0)); await wait(60); check(await ev(() => __SY.ways().length === 0), 'marks at 0');
    await ev(() => document.getElementById('morphTo').click()); await wait(60); await ev(() => document.getElementById('noMorph').click()); await wait(60); s = await sent(); check(s.some(m => m.k === 'morphTo' && m.kind === 'none') && await ev(() => document.getElementById('morphTo').textContent === 'CHOOSE SOUND'), 'NO SOUND does not take it away');
    await ev(() => document.getElementById('snd').click()); await wait(60); check(await ev(() => ! document.getElementById('chart').hidden && ! __SY.S.pick), 'the ordinary list opens as the one for MORPH'); await ev(() => __SY.closeOver()); }

  say('the corrosion follows what is going on; nothing moves in silence');
  {
    const acid = () => ev(() => { const c = document.getElementById('acid'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 3; i < d.length; i += 4) if (d[i] > 40) ++n; return n / (c.width * c.height); });
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[0] })); await wait(120); const a0 = await acid(); check(a0 === 0 && await ev(() => __SY.acidLevel() === 0), 'a plain sound has a corroded crest: ' + a0);
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[11] })); await wait(120); const a1 = await acid(), l1 = await ev(() => __SY.acidLevel()); check(a1 > .05 && l1 > .3, 'LAST CHARGE does not corrode the crest: ' + a1);
    await ev(() => __SY.once('lx_wild', 1)); await wait(120); const a2 = await acid(); check(a2 > a1, 'more does not corrode more'); await ev(() => __SY.once('plain', 1)); await wait(120); check(await acid() === 0 && await ev(() => document.body.classList.contains('plain')), 'PLAIN does not show the clean plate'); await ev(() => __SY.once('plain', 0)); await wait(120);
    check(Math.abs(await ev(() => +getComputedStyle(document.documentElement).getPropertyValue('--lamp')) - (1 - .7 * .8)) < .01, 'BATTERY DRAIN does not dim the light');
    await ev(() => { for (let i = 0; i < 60; ++i) __N.play('drain', i); }); const fal = await ev(() => { let n = 0; for (let i = 60; i < 114; ++i) { __N.play('drain', i); n += document.querySelectorAll('.vl.falter').length; } return n; }); check(fal > 3, 'no readout falters as the battery runs down: ' + fal);
    await ev(() => __N.play(null)); check(await ev(() => ! document.querySelector('.vl.falter')), 'a readout stays dim in silence');
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[3] })); await wait(60); await ev(() => { __SY.once('grudge', 1); for (let i = 0; i < 100; ++i) __N.play('angry', i); });
    const g = await ev(() => { const o = n => +document.querySelector('.key[data-n="' + n + '"] i').style.opacity; return { a: o(33), a2: o(45), other: o(34), most: __SY.M.t.grudge.indexOf(Math.max(...__SY.M.t.grudge)) }; }); check(g.most === 9 && g.a > .3 && g.a === g.a2 && g.other < .05, 'GRUDGE does not corrode the key that is leant on: ' + JSON.stringify(g));
    await ev(() => __SY.once('grudge', 0)); await ev(() => __N.play('angry', 100)); check(await ev(() => +document.querySelector('.key[data-n="33"] i').style.opacity === 0), 'the keys stay corroded without GRUDGE');
    //  ten seconds of silence
    await ev(() => { __N.play(null); __SY.closeOver(); }); await pg.mouse.move(700, 4); await wait(3200);                // (a notice has gone by then)
    const snap = () => ev(() => { let h = 0; for (const c of document.querySelectorAll('canvas')) { const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; for (let i = 0; i < d.length; i += 97) h = (h * 31 + d[i]) | 0; } const t = document.getElementById('deck').innerHTML; for (let i = 0; i < t.length; i += 7) h = (h * 31 + t.charCodeAt(i)) | 0; return h; });
    await snap(); await wait(100);       // (the first reading moves a canvas from the graphics card to memory, which redraws its letters)
    const before = await snap(), html0 = await ev(() => document.getElementById('deck').innerHTML), raf0 = await ev(() => window.__raf), shot0 = await pg.screenshot({ encoding: 'base64' }); if (opt.moves) await ev(() => { window.__mv = setInterval(() => document.querySelector('[data-id=wave] .ptr').style.transform = 'rotate(' + Math.random() * 90 + 'deg)', 500); });
    await wait(opt.quick ? 1500 : 10000); const after = await snap(), raf1 = await ev(() => window.__raf), shot1 = await pg.screenshot({ encoding: 'base64' }), anim = await ev(() => document.getAnimations().length);
    check(raf1 === 0, raf1 + ' animation frames were asked for (' + (raf1 - raf0) + ' of them in silence)'); const html1 = await ev(() => document.getElementById('deck').innerHTML); let at = 0; while (at < html0.length && html0[at] === html1[at]) ++at;
    check(before === after && shot0 === shot1, 'something moved in ' + (opt.quick ? 1.5 : 10) + ' s of silence' + (html0 !== html1 ? ': ...' + html1.slice(Math.max(0, at - 80), at + 80) : before !== after ? ' (a canvas)' : ' (the picture)')); check(anim === 0, anim + ' animations are running in silence');
  }

  say('nothing clipped, nothing on top of something else, no type under 12 px: front, lanes, floor plan, the windows');
  {
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[7] })); await wait(60);
    const views = [['the front', () => __SY.closeOver()], ['the front with PLAIN on', () => __SY.once('plain', 1)], ['the front again', () => __SY.once('plain', 0)], ['a lane open', () => __SY.openLane(4)], ['the FILTER lane', () => __SY.openLane(5)], ['the floor plan', () => __SY.openLane(3)], ['the REPLY details', () => { __SY.closeOver(); __SY.rpop(); }], ['MORE', () => { __SY.closeOver(); __SY.drawer(); }], ['the sounds', () => __SY.chart(true)], ['the settings', () => { __SY.closeOver(); __SY.settings(); }], ['the help', () => { __SY.closeOver(); __SY.help(); }]];
    for (const [name, go] of views) { await ev(go); await wait(80); const p = await layout(pg, name); check(! p.length, p.slice(0, 5).join('\n        ') + (p.length > 5 ? '\n        and ' + (p.length - 5) + ' more' : '')); }
    await ev(() => __SY.closeOver());
  }
  const errs = await ev(() => window.__errors); check(! errs.length, 'JavaScript errors: ' + errs.slice(0, 3).join(' | ')); check(! o.failed.length, 'requests failed: ' + o.failed.join(', '));
  await o.close();
}

//  the same at the smallest and the largest size
async function sizes () {
  say('the smallest and the largest window: in proportion, nothing clipped or overlapping, the plate redrawn sharp');
  for (const [k, name] of SIZES) { if (k === 1) continue;
    const o = await open({ width: Math.round(1400 * k), height: Math.round(900 * k) }), ev = (f, a) => o.pg.evaluate(f, a);
    await ev(() => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[7] })); await wait(80);
    const g = await ev(() => { const d = document.getElementById('deck').getBoundingClientRect(), c = document.getElementById('plate'); return { s: __SY.S.scale, w: d.width, h: d.height, cw: c.width, small: document.body.classList.contains('small') }; });
    check(Math.abs(g.s - k) < .002 && Math.abs(g.w - 1400 * k) < 1 && Math.abs(g.h - 900 * k) < 1 && g.cw === Math.round(1400 * k), name + ': the plate is ' + JSON.stringify(g));
    for (const [what, go] of [['the front', () => __SY.closeOver()], ['a lane open', () => __SY.openLane(4)], ['the floor plan', () => __SY.openLane(6)], ['MORE', () => { __SY.closeOver(); __SY.drawer(); }], ['the sounds', () => __SY.chart(true)], ['the REPLY details', () => { __SY.closeOver(); __SY.rpop(); }]]) {
      await ev(go); await wait(80); const p = (await layout(o.pg, name + ', ' + what)).filter(x => ! / type of /.test(x)); check(! p.length, p.slice(0, 4).join('\n        ')); }
    //  a drag is the same travel on the plate whatever the size
    await ev(() => __SY.closeOver()); const [x, y] = await ev(() => { const r = document.querySelector('[data-id=reso] .cap').getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; }); const v0 = await ev(() => __SY.S.v.reso);
    await o.pg.mouse.move(x, y); await o.pg.mouse.down(); await o.pg.mouse.move(x, y - 38 * k, { steps: 4 }); await o.pg.mouse.up(); check(Math.abs(await ev(() => __SY.S.v.reso) - v0 - .2) < .012, name + ': a drag does not go with the size');
    //  resized afterwards: the canvases follow
    await o.pg.setViewport({ width: 1120, height: 720 }); await wait(400); const r = await ev(() => ({ s: __SY.S.scale, cw: document.getElementById('plate').width, crest: document.getElementById('crest').width })); check(Math.abs(r.s - .8) < .002 && r.cw === 1120 && r.crest === 184, name + ': after a resize ' + JSON.stringify(r));
    const e = await ev(() => window.__errors); check(! e.length, name + ': JavaScript errors: ' + e[0]); await o.close(); }
}

//  contrast of names and values on what they stand on (the colour table itself)
async function contrast () {
  say('contrast: names and values at least 4.5 to 1 on what they stand on');
  const o = await open(), S = await o.pg.evaluate(() => __SY.SKINS.copper); await o.close();
  const lum = c => { const [r, g, b] = c.split(' ').map(x => { x /= 255; return x <= .03928 ? x / 12.92 : Math.pow((x + .055) / 1.055, 2.4); }); return .2126 * r + .7152 * g + .0722 * b; }, cr = (a, b) => { const x = lum(S[a]), y = lum(S[b]); return (Math.max(x, y) + .05) / (Math.min(x, y) + .05); };
  const pairs = [['bone', 'plateHi'], ['bone', 'plate'], ['soft', 'plateHi'], ['brass', 'plateHi'], ['value', 'plateHi'], ['value', 'well'], ['bone', 'well'], ['soft', 'well'], ['keyText', 'key'], ['lit', 'plateHi'], ['warn', 'plateHi'], ['verdHi', 'well'], ['shade', 'step']]; let low = 99;
  for (const [a, b] of pairs) { const c = cr(a, b); low = Math.min(low, c); check(c >= 4.5, a + ' on ' + b + ' is ' + c.toFixed(2) + ' to 1'); }
  if (! quiet) console.log('     the least: ' + low.toFixed(2) + ' to 1');
}

//  pictures in place of drawn parts
async function decals () {
  say('skin-ready: a picture of the same name takes the place of a drawn part; every colour is a token');
  const fs = require('fs'), os = require('os'), path = require('path'), dir = fs.mkdtempSync(path.join(os.tmpdir(), 'syre-decals-'));
  const png = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg==', 'base64'), names = ['plate', 'crest', 'mark', 'cap-L', 'cap-T', 'key-white', 'key-black', 'marker-key'];
  for (const n of names) fs.writeFileSync(path.join(dir, n + '.png'), png);
  const o = await open({ decals: dir, decalNames: names }), r = await o.pg.evaluate(() => { const bg = e => getComputedStyle(e).backgroundImage; return { pic: Object.keys(__SY.PIC),
    plate: document.getElementById('plate').style.display === 'none' && /decals\/plate\.png/.test(bg(document.getElementById('deck'))), crest: /decals\/crest\.png/.test(bg(document.getElementById('crest'))), mark: /decals\/mark\.png/.test(bg(document.getElementById('mark'))),
    capL: /decals\/cap-L\.png/.test(bg(document.querySelector('[data-id=cutoff] .cap'))), capM: /gradient/.test(bg(document.querySelector('[data-id=tune] .cap'))), capT: /decals\/cap-T\.png/.test(bg(document.querySelector('[data-id=la_amt] .cap'))),
    kw: /decals\/key-white/.test(bg(document.querySelector('.key.wh'))), kb: /decals\/key-black/.test(bg(document.querySelector('.key.bl'))), mk: /decals\/marker-key/.test(bg(document.querySelector('.mk'))), titles: document.querySelectorAll('#deck > .title').length, errs: window.__errors }; });
  check(r.plate && r.crest && r.mark && r.capL && r.capT && r.kw && r.kb && r.mk, 'a picture is not used: ' + JSON.stringify(r)); check(r.capM, 'a part without a picture is not drawn'); check(r.titles >= 4 && ! r.errs.length && ! o.failed.length, 'with pictures: ' + r.titles + ' titles, ' + r.errs.concat(o.failed).join(' '));
  check(names.every(n => r.pic.includes(n)) && r.pic.length === 10, 'the list of pictures: ' + r.pic);
  //  no colour outside the table: the style sheet and the drawings name their colours
  const src = fs.readFileSync(path.join(__dirname, '../Source/ui/ui.html'), 'utf8'), css = /<style>([\s\S]*?)<\/style>/.exec(src)[1], js = /<script>([\s\S]*)<\/script>/.exec(src)[1].replace(/const SKINS = \{[\s\S]*?\} \};/, '');
  const loose = (css.match(/#[0-9a-fA-F]{3,8}\b|rgb\((?!var\(--k-)[^)]*\)/g) || []).concat(js.match(/["'`]#[0-9a-fA-F]{3,8}["'`]|rgba?\(\d[^)]*\)/g) || []);
  check(! loose.length, 'colours outside the table: ' + loose.slice(0, 6).join(' ')); const doc = fs.readFileSync(path.join(__dirname, '../docs/PANEL-PARTS.md'), 'utf8'); check(r.pic.every(n => doc.includes('`' + n + '`')) && /frame-lanes/.test(doc) && /verdHi/.test(doc), 'docs/PANEL-PARTS.md is not up to date: node tools/make-parts.js');
  await o.close(); fs.rmSync(dir, { recursive: true, force: true });
}

const BREAKS = [
  ['NB.send({ k: "p", id, v }); paint(id);', 'paint(id);', 'values are not sent'],
  ['NB.send({ k: "lanes", text: lanesText() });', '', 'lane edits are not sent'],
  ['h ^= h >>> 12;', 'h ^= h >>> 13;', 'WILD is not the engine\'s'],
  ['.M .nm{font-size:12.5px;', '.M .nm{font-size:11px;', 'small type'],
  ['"dials-extras": [76, 664, 106]', '"dials-extras": [76, 664, 60]', 'knobs on top of each other'],
  ['case K.MS: return fx(v, 0) + " ms";', 'case K.MS: return fx(v, 1) + " ms";', 'a printed value that is not the engine\'s'],
  ['dial("sub", GEO.sub[0], GEO.sub[1], "M");', '', 'a parameter without a control'],
  ['dial("volume", GEO.volume[0], GEO.volume[1], "M");', 'dial("volume", GEO.volume[0], GEO.volume[1], "M"); requestAnimationFrame(function f () { requestAnimationFrame(f); });', 'an animation loop'],
  ['if (S.locks & (1 << l)) { say("That seed is locked"); return; }', '', 'the lock does not hold'],
  ['if (! S.built || S.v.plain > .5) return 0;', 'if (! S.built) return 0;', 'PLAIN keeps the corrosion'],
  ['if (cc != null) it("FORGET CC " + cc, () => NB.send({ k: "unlearn", id }));', '', 'a learnt controller cannot be forgotten'],
  ['e.classList.toggle("learn", id === S.learn);', '', 'waiting for a controller is not shown'],
  ['if (d && d.refused != null) say(', 'if (0) say(', 'a controller that cannot be learnt is passed over in silence'],
  ['  common(e, id); return e; }\nfunction paint (id)', '  return e; }\nfunction paint (id)', 'the choosers have no MIDI learn'],
  ['n.textContent = S.learn ? say.wait || "" : "";', 'n.textContent = "";', 'after a refusal it no longer says that it waits'],
  ['if (ev.shiftKey !== sh) { sh = ev.shiftKey;', 'if (true) { sh = ev.shiftKey;', 'Shift-drag is dead on a counter'],
  ['if (p.kind === K.ST) { const s = fine ? 10 : 1;', 'if (0) { const s = fine ? 10 : 1;', 'TUNE does not move in semitones'],
  ['if (typing) { f.focus();', 'if (0) { f.focus();', 'a name being typed loses the keyboard'],
  ['if (v != null && ! same) once(id, v);', 'if (v != null) once(id, v);', 'a field that is only looked at rounds the value'],
  ['CTL[id].kind === "pick" ? -1 : 1;', 'CTL[id].kind === "pick" ? 1 : 1;', 'wheel and arrows go opposite ways in a list'],
  ['const whole = Math.abs(v - Math.floor(v + .5)) < .005,', 'const whole = true,', 'TUNE hides what it holds'],
  ['const hintOf = 0;', null, null]
].filter(b => b[1] != null);

(async () => {
  if (process.argv.includes('--break')) {
    quiet = true; let bad = 0;
    for (const [a, b, what] of BREAKS) { checks = fails = 0; failed.length = 0; let threw = '';
      try { await run({ patch: [[a, b]], quick: true }); } catch (e) { threw = String(e.message).slice(0, 80); ++fails; if (/nothing to break/.test(threw)) { console.log('NOT PUT IN  ' + what + ': ' + threw); ++bad; continue; } }
      console.log((fails ? 'caught  ' : 'MISSED  ') + what + (fails ? '  (' + fails + ' checks failed' + (failed[0] ? ': ' + failed[0].split('\n')[0].slice(0, 90) : threw) + ')' : '')); if (! fails) ++bad; }
    checks = fails = 0; failed.length = 0; try { await run({ quick: true, moves: true }); } catch (e) { ++fails; } console.log((fails ? 'caught  ' : 'MISSED  ') + 'something moving in silence' + (failed[0] ? '  (' + failed[0] + ')' : '')); if (! fails) ++bad;
    console.log('\n' + (bad ? bad + ' FAULTS NOT CAUGHT' : 'every fault was caught')); process.exit(bad ? 1 : 0);
  }
  await run(); await sizes(); await contrast(); await decals();
  console.log(`\n${checks} checks, ${fails} failed - ${fails ? 'FAILURES' : 'ALL CLEAR'}`); process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
