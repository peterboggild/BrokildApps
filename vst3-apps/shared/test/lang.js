/*  The Danish side of a panel:   node shared/test/lang.js <angst|syre|pocket-dimension> [folder for pictures]
    Opens the real page in Danish, goes through its tabs, windows, lists and tooltips, and lists every English text that
    was shown or can be shown and has no Danish; every text wider than its place; and every error.  Exit 1 if any.    */
const path = require('path'), fs = require('fs'), plug = process.argv[2], out = process.argv[3], EN = out === 'en';      // en: the English page through the same measurements, which must find nothing
const { open, data, wait } = require(path.resolve(__dirname, '../..', plug, 'plugin/test/panelpage.js'));
const X = { angst: '__AN', syre: '__SY', 'pocket-dimension': '__PD' }[plug], H = { angst: 980, syre: 900, 'pocket-dimension': 960 }[plug];
(async () => {
  const faults = []; const o = await open({ data, width: 1400, height: H, prefs: plug === 'angst' ? { skin: 'black', wander: false, lang: EN ? 'en' : 'da' } : JSON.stringify({ lang: EN ? 'en' : 'da' }) }), pg = o.pg, ev = (f, ...a) => pg.evaluate(f, ...a);
  await wait(500); if (out && ! EN) fs.mkdirSync(out, { recursive: true });
  let n = 0; const shot = async w => { if (out && ! EN) await pg.screenshot({ path: path.join(out, plug + '-' + String(n++).padStart(2, '0') + '-' + w.replace(/\W/g, '') + '.png') }); };
  if (! EN && ! await ev(() => PanelLang.on)) faults.push('the page is not in Danish');
  //  all that the engine's table can show
  const from = new Set(); for (const p of data.params) { from.add(p.name); from.add(p.hint); if (p.choices) p.choices.split('|').forEach(c => from.add(c)); }
  for (const f of data.factory) { from.add(f.group); from.add(f.about); } for (const s of data.laneSets || []) from.add(s.about); for (const c of [].concat(...Object.values(data.texts || {}).filter(Array.isArray))) if (typeof c === 'string') from.add(c);
  await ev(l => l.forEach(t => PanelLang.tr(t)), [...from]);
  const wide = async w => { const l = await ev(() => { const B = []; for (const e of document.querySelectorAll('#deck button,#deck .btn,#deck .keyc,#deck .opt,#deck .win,#deck .tab,#deck .nm,#deck .lbl,#deck .title,#deck .t,#deck .grp,#deck .lab,#deck .it,#deck .mk .a')) { if (! e.offsetParent || ! e.textContent.trim()) continue;
      const r = document.createRange(); r.selectNodeContents(e); const q = r.getBoundingClientRect(), b = e.getBoundingClientRect(); if (e.id !== 'attackBtn' && e.matches('.btn,.keyc,.opt,.win')) { if (q.width > b.width - 1) B.push('too wide: ' + e.textContent.trim()); } B.push([e.textContent.trim(), q.left, q.top, q.right, q.bottom, e]); }
      const T = B.filter(Array.isArray), F = B.filter(x => ! Array.isArray(x)); for (let i = 0; i < T.length; ++i) for (let j = i + 1; j < T.length; ++j) { const a = T[i], b = T[j]; if (a[5].closest('.over') === b[5].closest('.over') && ! a[5].contains(b[5]) && ! b[5].contains(a[5]) && a[0] !== b[0] && a[1] < b[3] - 1 && b[1] < a[3] - 1 && a[2] + 2 < b[4] - 2 && b[2] + 2 < a[4] - 2) F.push('on top of each other: ' + a[0] + ' / ' + b[0]); } return F; }); l.forEach(t => faults.push(w + ': ' + t)); };
  const clean = () => ev(X => { const A = window[X]; try { A.closeOver && A.closeOver(); } catch (e) {} for (const i of ['chart', 'settings', 'setpop', 'help', 'drawer', 'rpop']) { const e = document.getElementById(i); if (e) e.hidden = true; } }, X);
  await wide('front'); await shot('front');
  const tabs = await ev(() => [...document.querySelectorAll('.tab')].filter(e => e.offsetParent).length);
  for (let i = 0; i < tabs; ++i) { const w = await ev(i => { const t = [...document.querySelectorAll('.tab')].filter(e => e.offsetParent)[i]; if (! t) return ''; t.click(); return t.textContent.trim(); }, i); await wait(250); await wide('tab ' + w); await shot('tab' + w); }
  for (const [id, w] of [['snd', 'sounds'], ['morphTo', 'morph'], ['gear', 'settings'], ['more', 'more'], ['keyhelp', 'keys'], ['replyMore', 'reply']]) { await clean(); if (! await ev(id => { const e = document.getElementById(id); if (! e || ! e.offsetParent) return false; e.click(); return true; }, id)) continue; await wait(250); await wide(w); await shot(w);
    if (w === 'settings') for (let i = 0; i < await ev(() => document.querySelectorAll('#settings .tab').length); ++i) { await ev(i => document.querySelectorAll('#settings .tab')[i].click(), i); await wait(200); await wide(w + i); await shot(w + i); } }
  await clean(); if (plug === 'syre') for (let l = 0; l < 7; ++l) { await ev(l => __SY.openLane(l), l); await wait(150); await wide('lane ' + l); await shot('lane' + l); }
  await clean();
  //  every tooltip, as it is put together
  await ev(async X => { const A = window[X], s = t => new Promise(r => setTimeout(r, t)); for (const e of document.querySelectorAll('[data-id],[data-h]')) { const id = e.dataset.id || e.dataset.h; try { if (X === '__SY') A.showHint(e, id); else A.showHint(e); } catch (x) {} let h = null; try { h = X === '__SY' ? A.hintOf(id) : A.hintOf(e); } catch (x) {} if (h) h.filter(Boolean).forEach(t => PanelLang.tr(t)); await s(0); } A.hideHint(); }, X);
  await wait(200); (await ev(() => [...PanelLang.missing])).forEach(t => faults.push('no Danish: ' + t)); (await ev(() => __errors)).forEach(t => faults.push('error: ' + t));
  await o.close(); faults.forEach(t => console.log('  ' + t)); console.log(plug + ': ' + faults.length + ' faults'); process.exit(faults.length ? 1 : 0);
})();
