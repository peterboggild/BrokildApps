/* The panel over your left hand, and the two small key cards on the controllers. The same in every chapter.
 *
 * The buttons, everywhere (owner's wish, 29 November: "sticks only for moving and positioning, A and B only for
 * speed, triggers only for grabbing and releasing, X in and out"):
 *   left stick: move (where there is moving); right stick: turn, look about; its press: sit (stand) right again
 *   A: slower (held: real time); B: faster
 *   triggers, grips: take hold and let go
 *   X: in and out, and go on: the outside view, through the tunnel, out of the hatch, off the rover, and at a
 *      chapter's end on into the next one
 *   Y: this panel: the status, then the settings, then the chapters, then away
 * While the settings or the chapters are open, the left stick is theirs (up and down to choose, left and right to
 * change) and X on the chapters page goes to the chosen point (or leaves VR, the last row).
 *
 * The status: where you are in the mission and what comes next, the figures that matter now (heights, distances,
 * speed), the mission clock and the time warp, the buttons, and the frame rate in small type. Each chapter fills it
 * with its own info:
 *
 *   wrist.draw(now, { chapter, now, next: [name, GET] | null, after, get, warp, rows: [[label, value], ...],
 *                     alert, keys: [[button, what], ...], fps }, camera)
 *
 * The key cards (owner's idea): look down at a controller and a small card by it lists what its buttons do just now,
 * taken from info.keys (A, B, R ... on the right; X, Y, L ... on the left; grip and trigger on both). They fade in
 * while the controller is near the middle of your view and you look down at it, and out again.
 *
 * At the end of a chapter the chapter shows the status by itself, as it carries the way on (X).
 *   wrist.attach(ctl, renderer)   the panel and the cards on the hands (hands.js makeControllers)
 *   wrist.pass(on)                every render pass: shown only in the pass that draws the cabin
 *   wrist.x()                     X pressed: true if it was for the panel (the chapters page), then do nothing else */
import * as THREE from 'three';
import { settings, DEFS } from './settings.js?v=42';
import { CHAPTERS } from './progress.js?v=42';

export const fmtGET = s => { const n = s < 0, a = Math.abs(s), h = Math.floor(a / 3600), m = Math.floor(a % 3600 / 60), x = Math.floor(a % 60);
  return (n ? '-' : '') + h + ':' + String(m).padStart(2, '0') + ':' + String(x).padStart(2, '0'); };
export const fmtDist = m => m >= 1e7 ? Math.round(m / 1000).toLocaleString('en-US') + ' km' : m >= 1e5 ? (m / 1000).toFixed(0) + ' km' : m >= 2000 ? (m / 1000).toFixed(1) + ' km' : m.toFixed(0) + ' m';
export const fmtSpeed = v => v >= 1000 ? (v / 1000).toFixed(2) + ' km/s' : v.toFixed(v < 10 ? 1 : 0) + ' m/s';
/* the first of [GET, name] events still to come */
export const nextOf = (events, t) => { for (const [at, name] of events) if (at > t) return [name, at]; return null; };

/* The buttons of a chapter seen from a couch: A, B for time, X out and in (or on at the end), Y the panel, the right
 * stick's press to sit right again; extra rows go before the last */
export const stdKeys = (x, extra = []) => [['A', 'slower (hold: real time)'], ['B', 'faster'], ['X', x], ['Y', 'panel: settings, chapters'], ...extra, ['R stick', 'press: sit right again']];

/* The journey's chapters and the points in each you can start from, read once from the pages' own start lists (so
 * the list is kept in one place, the pages). Briefing first; the last row leaves VR. */
const PAGES = ['briefing.html', ...Object.keys(CHAPTERS)];
let chapterList = null;
function loadChapters() {
  if (chapterList) return chapterList;
  chapterList = PAGES.map(page => ({ page, title: page === 'briefing.html' ? 'The briefing' : CHAPTERS[page].replace(/^chapter (\d+), (.)/, (m, n, c) => n + '  ' + c.toUpperCase()), starts: [['', 'from the start']], pick: 0 }));
  for (const c of chapterList) {
    if (c.page === 'briefing.html') continue;
    fetch(c.page).then(r => r.ok ? r.text() : '').then(html => {
      const d = new DOMParser().parseFromString(html, 'text/html'), sel = d.getElementById('start');
      if (!sel) return;
      const opts = [...sel.querySelectorAll('option')].map(o => [o.value, o.textContent.trim()]);
      if (opts.length) { c.starts = opts; c.pick = 0; }
    }).catch(() => { /* kept as "from the start" */ });
  }
  return chapterList;
}
/* where you are now: this page, and the point chosen on it */
const herePage = () => { const f = location.pathname.split('/').pop() || 'index.html'; return f === 'moon.html' ? 'surface.html' : f; };

/* keys: the settings this chapter offers (keys of DEFS) */
export function makeWrist(keys = Object.keys(DEFS)) {
  const W = 640, H = 600;
  const c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.2, 0.1875), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthTest: false, depthWrite: false }));
  mesh.renderOrder = 999; mesh.visible = false;
  /* above the controller, tipped towards your eyes */
  mesh.position.set(0, 0.13, -0.06); mesh.rotation.set(-0.85, 0, 0);
  let last = 0, cursor = 0, chap = -1, renderer = null, lastNow = 0;
  let picked = false, armed = 0;         /* on the chapters page: the stick has chosen; X pressed once (until when) */
  const stick = { y: 0, x: 0 };
  const cards = { left: makeKeyCard('left'), right: makeKeyCard('right') };
  const PAGE_ORDER = ['status', 'settings', 'chapters'];
  const w = {
    mesh, cards, on: false, page: 'status',
    /* Y: status, settings, chapters, away */
    press() {
      if (!w.on) { w.on = true; w.page = 'status'; }
      else { const i = PAGE_ORDER.indexOf(w.page); if (i < PAGE_ORDER.length - 1) w.page = PAGE_ORDER[i + 1]; else w.on = false; }
      if (w.page === 'chapters' && w.on) openChapters();
      armed = 0; last = 0;
    },
    toggle() { w.press(); },
    show(on) { if (on !== w.on || w.page !== 'status') { w.on = on; w.page = 'status'; last = 0; } },
    /* while the settings or the chapters are open the left stick is theirs */
    get capturesStick() { return w.on && (w.page === 'settings' || w.page === 'chapters'); },
    attach(ctl, r) { if (r) renderer = r; ctl.grips.left.add(mesh); ctl.grips.left.add(cards.left.mesh); ctl.grips.right.add(cards.right.mesh); },
    pass(on) { mesh.visible = !!on && w.on; for (const h in cards) cards[h].mesh.visible = !!on && cards[h].k > 0.01 && !(h === 'left' && w.on); },
    /* X: on the chapters page, go to the chosen point (or leave VR); true when it was for the panel. Going takes a
     * choice with the stick and then X twice: the owner, meaning to come back in from the outside view with the page
     * still open, was sent to the start of his own chapter. With nothing chosen X only closes the page and does what
     * it always does. */
    x() {
      if (!w.on || w.page !== 'chapters') return false;
      if (!picked) { w.on = false; return false; }
      if (performance.now() > armed) { armed = performance.now() + 4000; last = 0; return true; }
      armed = 0;
      const list = loadChapters();
      if (chap >= list.length) { w.on = false; const s = renderer && renderer.xr.getSession(); if (s) s.end(); return true; }
      const ch = list[chap], st = ch.starts[ch.pick] || ['', ''];
      location.href = ch.page + (st[0] ? '?start=' + encodeURIComponent(st[0]) : '');
      return true;
    },
    stick(x, y) {
      if (!w.capturesStick) { stick.x = stick.y = 0; return; }
      const ey = Math.abs(y) > 0.6 ? Math.sign(y) : 0, ex = Math.abs(x) > 0.6 ? Math.sign(x) : 0;
      if (w.page === 'settings') {
        if (ey && ey !== stick.y) { cursor = (cursor + ey + keys.length) % keys.length; last = 0; }
        if (ex && ex !== stick.x) { settings.step(keys[cursor], ex); last = 0; }
      } else {
        const list = loadChapters(), n = list.length + 1;
        if (ey && ey !== stick.y) { chap = (chap + ey + n) % n; picked = true; armed = 0; last = 0; }
        if (ex && ex !== stick.x && chap < list.length) { const ch = list[chap]; ch.pick = (ch.pick + ex + ch.starts.length) % ch.starts.length; picked = true; armed = 0; last = 0; }
      }
      stick.y = Math.abs(y) < 0.3 ? 0 : ey || stick.y; stick.x = Math.abs(x) < 0.3 ? 0 : ex || stick.x;
    },
    draw(now, info, camera) {
      const dt = Math.min(0.1, (now - lastNow) / 1000 || 0.016); lastNow = now;
      if (camera) for (const h in cards) cards[h].update(dt, camera, info && info.keys, now);
      if (!w.on || !info || now - last < 250) return; last = now;
      g.clearRect(0, 0, W, H);
      g.fillStyle = 'rgba(8,9,10,0.86)'; g.beginPath(); g.roundRect(0, 0, W, H, 22); g.fill();
      g.strokeStyle = 'rgba(200,200,190,0.25)'; g.lineWidth = 2; g.stroke();
      let y = 44;
      const text = (s, x, size, color, bold) => { g.font = `${bold ? 'bold ' : ''}${size}px system-ui, Segoe UI, Arial, sans-serif`; g.fillStyle = color; g.fillText(s, x, y); };
      g.textAlign = 'left';
      if (w.page === 'settings') {
        text('Settings', 24, 36, '#f2f0e8', true);
        y += 34; text('left stick: up/down choose, left/right change;  Y: on to the chapters', 24, 19, '#8d8a82');
        y += 10;
        keys.forEach((k, i) => {
          y += 52;
          if (i === cursor) { g.fillStyle = 'rgba(240,208,112,0.16)'; g.fillRect(12, y - 34, W - 24, 46); }
          text(DEFS[k].label, 24, 23, i === cursor ? '#f0d070' : '#9aa3ad', i === cursor);
          g.textAlign = 'right'; text((i === cursor ? '<  ' : '') + settings.text(k) + (i === cursor ? '  >' : ''), W - 24, 24, '#e8e6df', true); g.textAlign = 'left';
        });
        y = H - 22; text('Resolution: on the start page (needs a new start).', 24, 18, '#77746d');
        tex.needsUpdate = true; return;
      }
      if (w.page === 'chapters') {
        const list = loadChapters();
        text('Chapters', 24, 36, '#f2f0e8', true);
        y += 30; text('left stick: up/down chapter, left/right where in it;  X twice: go;  Y: close', 24, 19, '#8d8a82');
        y += 4;
        const row = (label, i, here) => {
          y += 29;
          if (i === chap) { g.fillStyle = 'rgba(240,208,112,0.16)'; g.fillRect(12, y - 22, W - 24, 29); }
          text(label, 24, 21, i === chap ? '#f0d070' : here ? '#e8e6df' : '#9aa3ad', i === chap || here);
          if (here) { g.textAlign = 'right'; text('you are here', W - 24, 17, '#7fb880'); g.textAlign = 'left'; }
        };
        list.forEach((ch, i) => row(ch.title, i, ch.page === herePage()));
        row('Leave VR (take a break)', list.length, false);
        /* where in the chosen chapter */
        y = H - 52; g.fillStyle = 'rgba(200,200,190,0.18)'; g.fillRect(24, y - 30, W - 48, 2);
        if (chap < list.length) {
          const ch = list[chap], st = ch.starts[ch.pick] || ['', ''];
          g.textAlign = 'center'; text((ch.starts.length > 1 ? '<  ' : '') + st[1] + (ch.starts.length > 1 ? '  >' : ''), W / 2, 22, '#e8e6df', true);
          y += 30; text(performance.now() < armed ? 'X again: go there now  (Y: not now)' : picked ? 'X, and X again: go there  (' + (ch.pick + 1) + ' of ' + ch.starts.length + ')' : 'choose with the stick  (X now only closes this)', W / 2, 18, performance.now() < armed ? '#f0a060' : '#f0d070'); g.textAlign = 'left';
        } else { g.textAlign = 'center'; text(performance.now() < armed ? 'X again: leave VR now' : 'X, and X again: out of VR (Continue keeps your place)', W / 2, 19, '#e8e6df'); g.textAlign = 'left'; }
        tex.needsUpdate = true; return;
      }
      text(info.chapter || '', 24, 26, '#9aa3ad', true);
      y += 44; text(info.now || '', 24, 36, '#f2f0e8', true);
      if (info.next) {
        const [name, at] = info.next, dt2 = at - info.get;
        y += 36; text('Next: ' + name + (isFinite(dt2) ? '  in ' + fmtGET(dt2).replace(/^0:/, '') : ''), 24, 25, '#c8c4b8');
      }
      if (info.after) { y += 32; text('Then: ' + info.after, 24, 22, '#8d8a82'); }
      /* the clock */
      if (typeof info.get === 'number') { y += 50; text('GET ' + fmtGET(info.get), 24, 34, '#f0d070', true); }
      if (info.warp > 1) { g.textAlign = 'right'; text('time x' + info.warp.toLocaleString('en-US'), W - 24, 28, '#f0a060', true); g.textAlign = 'left'; }
      /* the figures */
      y += 8;
      for (const [label, value] of info.rows || []) {
        y += 38; text(label, 24, 25, '#9aa3ad'); g.textAlign = 'right'; text(value, W - 24, 28, '#e8e6df', true); g.textAlign = 'left';
      }
      if (info.alert) { y += 46; text(info.alert, 24, 27, '#f0d070', true); }
      /* the buttons */
      y += 22; g.fillStyle = 'rgba(200,200,190,0.18)'; g.fillRect(24, y, W - 48, 2);
      const btns = info.keys || [], col = Math.ceil(btns.length / 2);
      const y0 = y;
      btns.forEach(([k, what], i) => {
        const x = i < col ? 24 : W / 2 + 8; y = y0 + 30 + (i % col) * 28;
        text(k, x, 20, '#f0d070', true); text(what, x + 86, 20, '#c8c4b8');
      });
      y = H - 16; g.textAlign = 'left'; text('Y: settings, chapters', 24, 18, '#77746d');
      g.textAlign = 'right';
      text((info.fps || 0).toFixed(0) + ' fps', W - 24, 18, info.fps > 68 ? '#7fb880' : info.fps > 55 ? '#c8a850' : '#d07060');
      g.textAlign = 'left';
      tex.needsUpdate = true;
    }
  };
  function openChapters() {
    picked = false; armed = 0;
    const list = loadChapters();
    if (chap < 0 || chap > list.length) chap = Math.max(0, list.findIndex(ch => ch.page === herePage()));
  }
  return w;
}

/* Which controller a key belongs to: A, B and the right stick on the right; X, Y and the left stick on the left;
 * grips and triggers (and fingertips) on both, unless the name says L or R. */
export function keySide(name) {
  const n = String(name).trim();
  if (/^(A|B)\b|^R\b|^right\b/i.test(n)) return 'right';
  if (/^(X|Y)\b|^L\b|^left\b/i.test(n)) return 'left';
  return 'both';
}
/* A small card by one controller: what its buttons do now. Shown when you look down at the controller. */
function makeKeyCard(hand) {
  const W = 512, H = 300, c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.12, 0.0703), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthTest: false, depthWrite: false, opacity: 0 }));
  mesh.renderOrder = 998; mesh.visible = false;
  /* above the controller and a little to the inside (towards the other hand), tipped towards your eyes */
  mesh.position.set(hand === 'left' ? 0.035 : -0.035, 0.085, -0.03); mesh.rotation.set(-0.85, 0, 0);
  const F = 'system-ui, Segoe UI, Arial, sans-serif', _h = new THREE.Vector3(), _c = new THREE.Vector3(), _f = new THREE.Vector3();
  let shown = '', drawn = 0;
  const K = { mesh, k: 0, rows: [],
    update(dt, camera, keys, now) {
      /* looking at it: the controller near the middle of the view (about 25 degrees), and below the eyes */
      let want = 0;
      const grip = mesh.parent;
      if (grip && grip.visible && keys) {
        camera.getWorldPosition(_c); camera.getWorldDirection(_f); grip.getWorldPosition(_h);
        _h.sub(_c); const d = _h.length();
        if (d > 0.05 && d < 1.2) { const cos = _h.dot(_f) / d; if (cos > Math.cos(25 * Math.PI / 180) && _f.y < -0.35) want = 1; }
      }
      K.k += (want - K.k) * Math.min(1, dt * (want ? 5 : 3));
      mesh.material.opacity = K.k;
      if (K.k < 0.01 || !keys) return;
      const rows = keys.filter(([b]) => { const s = keySide(b); return s === 'both' || s === hand; });
      const sig = JSON.stringify(rows);
      if (sig === shown && now - drawn < 2000) return;
      shown = sig; drawn = now; K.rows = rows;
      g.clearRect(0, 0, W, H); g.fillStyle = 'rgba(8,9,10,0.84)'; g.beginPath(); g.roundRect(2, 2, W - 4, H - 4, 18); g.fill();
      g.strokeStyle = 'rgba(200,200,190,0.25)'; g.lineWidth = 2; g.stroke();
      g.textAlign = 'left'; g.fillStyle = '#8d8a82'; g.font = 'bold 22px ' + F; g.fillText(hand === 'left' ? 'Left hand' : 'Right hand', 18, 32);
      const n = Math.max(1, rows.length), lh = Math.min(48, (H - 54) / n), size = Math.min(28, lh * 0.62);
      rows.forEach(([b, what], i) => {
        const y = 54 + lh * (i + 0.72);
        g.fillStyle = '#f0d070'; g.font = `bold ${size}px ${F}`; g.fillText(b, 18, y, 150);
        g.fillStyle = '#e8e6df'; g.font = `${size}px ${F}`; g.fillText(what, 178, y, W - 194);
      });
      tex.needsUpdate = true;
    }
  };
  return K;
}

/* A short message in front of you for a few seconds: why the clock stopped, or why it will not run faster. Add
 * toast.mesh to the camera's parent (the head); show it only in the cabin pass.
 *
 * Messages are a setting ('Messages on screen'), off unless you turn them on (the owner found them distracting):
 * hints and the radio's words in text are then not shown. say(text, secs, true) is for the few things you must be
 * told whatever the setting (why a trigger did nothing, that the camera is recording). Long messages go on two or
 * three lines at their natural width (they were squeezed on to one, hard to read). */
export function makeToast() {
  const CW = 1024, CH = 224, LH = 50;
  const c = document.createElement('canvas'); c.width = CW; c.height = CH;
  const g = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.52, 0.52 * CH / CW), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthTest: false, depthWrite: false, opacity: 0 }));
  mesh.renderOrder = 1001; mesh.visible = false;
  const T = { mesh, k: 0, left: 0, text: '', lines: 0, shown: 0, skipped: 0,
    say(s, secs = 3, must = false) {
      if (!must && !settings.get('text')) { T.skipped++; return; }
      T.left = secs; if (s === T.text) return; T.text = s; T.shown++;
      g.font = 'bold 38px system-ui, Segoe UI, Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
      /* broken into lines that fit, as evenly as they will go */
      const words = String(s).split(' '), total = g.measureText(s).width, n = Math.min(3, Math.max(1, Math.ceil(total / 900))), want = total / n + 30, lines = [];
      let cur = '';
      for (const w of words) { const t = cur ? cur + ' ' + w : w; if (cur && g.measureText(t).width > want && lines.length < n - 1) { lines.push(cur); cur = w; } else cur = t; }
      lines.push(cur); T.lines = lines.length;
      const wide = Math.min(CW - 8, Math.max(...lines.map(l => g.measureText(l).width)) + 70), high = lines.length * LH + 34, y0 = (CH - high) / 2;
      g.clearRect(0, 0, CW, CH); g.fillStyle = 'rgba(8,9,10,0.82)'; g.beginPath(); g.roundRect((CW - wide) / 2, y0, wide, high, 24); g.fill();
      g.fillStyle = '#f0e6c8'; lines.forEach((l, i) => g.fillText(l, CW / 2, y0 + 17 + LH * (i + 0.5), CW - 40));
      tex.needsUpdate = true;
    },
    /* every frame: hold it 0.9 m ahead of your eyes, a little low */
    update(dt, camera) {
      T.left -= dt; T.k += ((T.left > 0 ? 1 : 0) - T.k) * Math.min(1, dt * 6);
      mesh.material.opacity = T.k;
      mesh.position.set(0, -0.14, -0.9).applyQuaternion(camera.quaternion).add(camera.position); mesh.quaternion.copy(camera.quaternion);
    }
  };
  return T;
}

/* Fast forward, in the corner of your eye: a small clock low in the view (it follows your head) while time runs
 * faster, its hand going round faster the faster it runs, and the power of ten beside it (1 for x10 ... 4 for
 * x10,000; other speeds as x4, x16). Add badge.mesh to the head; badge.update(dt, camera, warp) every frame; show it
 * only in the cabin pass. */
export function makeWarpBadge() {
  const g = new THREE.Group(); g.visible = false;
  const M = (o = {}) => new THREE.MeshBasicMaterial({ color: 0xf0e8d0, transparent: true, opacity: 0.8, depthTest: false, depthWrite: false, ...o });
  const parts = [];
  const add = (geo, mat, x = 0, y = 0) => { const m = new THREE.Mesh(geo, mat); m.position.set(x, y, 0); m.renderOrder = 1002; g.add(m); parts.push(m); return m; };
  add(new THREE.RingGeometry(0.0105, 0.0122, 40), M());
  for (let k = 0; k < 12; k++) { const a = k / 12 * Math.PI * 2, t = add(new THREE.PlaneGeometry(0.0009, k % 3 ? 0.0016 : 0.0028), M()); t.position.set(Math.sin(a) * 0.0092, Math.cos(a) * 0.0092, 0); t.rotation.z = -a; }
  const hand = new THREE.Group(); g.add(hand);
  const hg = new THREE.PlaneGeometry(0.0012, 0.0085); hg.translate(0, 0.0038, 0);
  const hm = new THREE.Mesh(hg, M({ color: 0xffd27a, opacity: 0.95 })); hm.renderOrder = 1003; hand.add(hm); parts.push(hm);
  const c = document.createElement('canvas'); c.width = 128; c.height = 64; const x = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const label = add(new THREE.PlaneGeometry(0.03, 0.015), M({ map: tex, color: 0xffffff }), 0.026, 0);
  let shown = -1, ang = 0;
  const B = {
    mesh: g, want: false, get on() { return B.want; },
    update(dt, camera, warp) {
      B.want = warp > 1;
      if (!B.want) return;
      const e = Math.log10(warp);
      ang -= dt * Math.PI * 2 * 0.25 * Math.pow(2, e - 1);           /* x10: a turn in 4 s ... x10,000: two turns a second */
      hand.rotation.z = ang;
      if (warp !== shown) {
        shown = warp; x.clearRect(0, 0, 128, 64); x.fillStyle = '#f0e8d0'; x.font = 'bold 50px system-ui, Segoe UI, Arial, sans-serif'; x.textBaseline = 'middle';
        const pow = Math.abs(e - Math.round(e)) < 1e-6;
        x.fillText(pow ? String(Math.round(e)) : 'x' + warp, 4, 34); tex.needsUpdate = true;
      }
      /* low in the view, a little right of the middle, 0.6 m out */
      g.position.set(0.05, -0.2, -0.6).applyQuaternion(camera.quaternion).add(camera.position); g.quaternion.copy(camera.quaternion);
    }
  };
  return B;
}

/* A chapter's card, in front of you: its number and title for a few seconds when it starts, and at its end the way
 * on: X continues into the next chapter (staying in VR where the browser allows it); Y opens the panel, whose
 * chapters page also leaves VR for a break. It follows your
 * head gently, not rigidly. Add card.mesh to the head; card.update(dt, camera) every frame; show it only in the cabin
 * pass. card.show({ title, sub, a, b }, seconds): a and b are the two buttons' words (none: just a title). */
export function makeCard() {
  const W = 1024, H = 420, c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.84, 0.3445), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthTest: false, depthWrite: false, opacity: 0 }));
  mesh.renderOrder = 1004; mesh.visible = false;
  const want = new THREE.Vector3(), F = 'system-ui, Segoe UI, Arial, sans-serif';
  let placed = false;
  const C = { mesh, k: 0, left: 0, on: false,
    show(o, secs = 1e9) {
      C.left = secs; C.on = true; placed = false;
      g.clearRect(0, 0, W, H); g.fillStyle = 'rgba(8,9,10,0.88)'; g.beginPath(); g.roundRect(4, 4, W - 8, H - 8, 30); g.fill();
      g.strokeStyle = 'rgba(240,208,112,0.5)'; g.lineWidth = 3; g.stroke();
      g.textAlign = 'center'; g.fillStyle = '#f0d070'; g.font = 'bold 42px ' + F; g.fillText(o.title || '', W / 2, 92, W - 60);
      g.fillStyle = '#f2f0e8'; g.font = 'bold 74px ' + F; g.fillText(o.sub || '', W / 2, o.a ? 190 : 230, W - 60);
      if (o.a) {
        const btn = (x, key, text, hot) => { g.fillStyle = hot ? 'rgba(240,208,112,0.22)' : 'rgba(255,255,255,0.08)'; g.beginPath(); g.roundRect(x, 262, 452, 112, 20); g.fill();
          g.fillStyle = '#f0d070'; g.font = 'bold 52px ' + F; g.textAlign = 'left'; g.fillText(key, x + 26, 337);
          g.fillStyle = '#f2f0e8'; g.font = '34px ' + F; g.fillText(text, x + 84, 332, 350); };
        btn(44, 'X', o.a, true); btn(528, 'Y', 'Menu: chapters, or a break', false);
      }
      tex.needsUpdate = true;
    },
    hide() { C.left = 0; C.on = false; },
    update(dt, camera) {
      C.left -= dt; if (C.left <= 0) C.on = false;
      C.k += ((C.on ? 1 : 0) - C.k) * Math.min(1, dt * 5);
      mesh.material.opacity = C.k;
      if (C.k < 0.01) return;
      want.set(0, -0.02, -1.25).applyQuaternion(camera.quaternion).add(camera.position);
      if (!placed) { mesh.position.copy(want); mesh.quaternion.copy(camera.quaternion); placed = true; }
      mesh.position.lerp(want, Math.min(1, dt * 2.5)); mesh.quaternion.slerp(camera.quaternion, Math.min(1, dt * 2.5));
    }
  };
  return C;
}
