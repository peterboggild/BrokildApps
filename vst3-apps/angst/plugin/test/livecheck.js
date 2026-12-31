/*  The real standalone over WebView2's debugging port (started by tools/live.ps1): page, bridge, sounds, a played note
    read from the engine's meter, a sound of one's own on disk, and the page loaded a second time.                 */
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), fs = require('fs'), path = require('path');
const [, , port, dir, shot] = process.argv, wait = ms => new Promise(r => setTimeout(r, ms));
let checks = 0, fails = 0; const check = (ok, what) => { ++checks; if (! ok) { ++fails; console.log('  FAIL  ' + what); } };
(async () => {
  let br, pg; for (let i = 0; i < 40 && ! br; ++i) try { br = await pp.connect({ browserURL: 'http://127.0.0.1:' + port, defaultViewport: null }); } catch (e) { await wait(400); }
  if (! br) { console.log('no debugging port'); process.exit(2); }
  for (let i = 0; i < 40 && ! pg; ++i) { pg = (await br.pages()).find(p => ! /about:blank/.test(p.url())); if (! pg) await wait(300); }
  const ev = (f, a) => pg.evaluate(f, a), ready = async () => { for (let i = 0; i < 50; ++i) { if (await ev(() => !! (window.__AN && __AN.S.built && __AN.S.sound.name)).catch(() => false)) return; await wait(200); } };
  await ready(); await ev(() => { window.__errs = []; addEventListener('error', e => __errs.push(e.message)); });
  const n = await ev(() => Object.keys(__AN.S.P).length); console.log('     ' + n + ' parameters, sound ' + await ev(() => __AN.S.sound.name) + ', window ' + await ev(() => innerWidth + ' x ' + innerHeight)); check(n > 80, 'the table did not come through the bridge');
  check(await ev(() => __AN.S.sound.name === 'KNUCKLE' && Math.abs(__AN.S.v.hit - .65) < 1e-4), 'it does not open on its sound'); await wait(2500); check(await ev(() => ! __AN.running()), 'it draws in silence');
  const down = c => ev(c => dispatchEvent(new KeyboardEvent('keydown', { code: c })), c), up = c => ev(c => dispatchEvent(new KeyboardEvent('keyup', { code: c })), c);
  await down('KeyJ'); await wait(300); let m = await ev(() => { const t = __AN.M.t || {}; return { note: t.note, pk: t.pk, amp: t.amp, hz: t.hz, up: (t.upper || []).length }; }); console.log('     a key: ' + JSON.stringify(m)); check(m.note === 47 && m.pk > .05 && m.up === 320, 'the key did not sound'); if (shot) { await pg.screenshot({ path: shot }); }
  await up('KeyJ'); await wait(1500); m = await ev(() => __AN.M.t.pk); check(m < 1e-3, 'it did not stop: ' + m);
  await down('KeyA'); await ev(() => { const b = document.getElementById('attackBtn'); b.dispatchEvent(new PointerEvent('pointerdown', { button: 0, pointerId: 1 })); }); await wait(700); m = await ev(() => ({ att: __AN.M.t.att, p: __AN.M.t.panic, shown: __AN.M.att })); console.log('     ATTACK held: ' + JSON.stringify(m)); check(m.att > .9 && m.p.some(x => x > .3) && m.shown > .8, 'ATTACK does not take hold');
  await ev(() => dispatchEvent(new Event('blur'))); await wait(2600); check(await ev(() => __AN.S.v.attack === 0 && __AN.M.t.att < .1 && __AN.M.t.pk < 1e-3), 'losing focus did not let go');
  await ev(() => document.querySelector('[data-h=sound-next]').click()); await wait(400); check(await ev(() => __AN.S.sound.name === 'RIVET' && Math.abs(__AN.S.v.length - .2) < 1e-3 && document.querySelector('#snd .n').textContent === 'RIVET'), 'the next sound did not arrive');
  await ev(() => __AN.once('dirt', .111)); await wait(250); check(await ev(() => document.querySelector('#snd .e').textContent === 'changed'), 'a changed sound is not marked');
  await ev(() => { __AN.chart(true, true); document.getElementById('saveName').value = 'LIVE TEST'; document.getElementById('saveName').oninput(); document.getElementById('saveSound').click(); }); await wait(400); check(fs.existsSync(path.join(dir, 'patches', 'LIVE TEST.json')), 'the sound is not on disk'); check(await ev(() => __AN.S.user.length === 1 && __AN.S.sound.name === 'LIVE TEST'), 'the list does not show it'); await ev(() => __AN.chart(false));
  await ev(() => __AN.undo()); await wait(200); await ev(() => __AN.undo()); await wait(400); check(await ev(() => __AN.S.sound.name === 'KNUCKLE'), 'undo did not bring the first sound back');
  await ev(() => document.getElementById('bwfx').click()); await wait(300); check(await ev(() => BWFX.isOpen() && BWFX.state().order.length > 10), 'the rack does not open'); await ev(() => BWFX.close());
  //  MIDI learn over the real bridge: armed in the panel, answered by the plug-in, called off, a macro of the rack too
  for (const id of ['cutoff', 'bwfx_macro3']) { await ev(id => NB.send({ k: 'learn', id, on: true }), id); await wait(250); check(await ev(id => __AN.S.learn === id, id), id + ' is not armed'); await ev(id => NB.send({ k: 'learn', id, on: false }), id); await wait(250); check(await ev(() => __AN.S.learn === ''), id + ' goes on waiting'); }
  await ev(() => __AN.once('cutoff', 777)); await wait(100); await pg.reload().catch(() => {}); await wait(600); await ready(); check(await ev(() => Math.abs(__AN.S.v.cutoff - 777) < 1 && document.querySelector('[data-id=cutoff] .vl').textContent === '777 Hz'), 'a second page does not show what the plug-in holds');
  await ev(() => __AN.tab('osc')); await wait(200); const e = await ev(() => window.__errs || []); check(! e.length, 'JavaScript errors: ' + e[0]);
  console.log(`\n${checks} checks, ${fails} failed - ${fails ? 'FAILURES' : 'ALL CLEAR'}`); br.disconnect(); process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
