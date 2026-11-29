/* "Find the button": a card in front of you with the two controllers drawn on it and the button you need now lit,
 * for when you are stuck or new to VR (owner, 29 November: "if there is something important to do with the
 * controllers, the timeline stops and a card checks that you have found the button ... the program guesses when you
 * need to see a map of the buttons").
 *
 * A setting ('help', on the panel's settings page):
 *   off      never
 *   stuck    (the default) only when you seem stuck: the moment has waited its own while (a minute on the rover
 *            without driving or stepping off, half a minute at the tunnel...) and you have not done it
 *   learn    the first time each moment comes, at once; once found it is not asked again (kept in the browser)
 * While the card is up the chapter's clock stands still (coach.holds), except where a moment says it must not.
 * Press the lit button (anywhere: the card only checks you have found it) and the card says so and goes; the press
 * does its work as well, as it always does.
 *
 * Each chapter, every frame, names the moments that apply now:
 *   coach.need(id, button, text, { stuck: seconds, learn: true|false, hold: true|false })
 * and then coach.update(dt, camera, session). A moment not named in a frame is over (and its waiting starts again).
 * Buttons: 'X', 'Y', 'A', 'B', 'grip' (either hand's grip or trigger), 'R grip', 'L stick', 'R stick'.
 * Add coach.mesh to the head; show it only in the cabin pass (coach.pass(on)). */
import * as THREE from 'three';
import { settings } from './settings.js?v=42';

const KEY = 'moon-coach-learnt';
let learnt = {};
try { learnt = JSON.parse(localStorage.getItem(KEY) || '{}') || {}; } catch (e) { /* private window */ }
const keep = () => { try { localStorage.setItem(KEY, JSON.stringify(learnt)); } catch (e) { /* not kept */ } };

/* the buttons as read from the controllers (WebXR gamepad indices: 0 trigger, 1 grip, 4 A/X, 5 B/Y) */
function pressed(session, button) {
  if (!session) return false;
  for (const src of session.inputSources) {
    const gp = src.gamepad; if (!gp) continue;
    const h = src.handedness, b = i => !!(gp.buttons[i] && (gp.buttons[i].pressed || gp.buttons[i].value > 0.6));
    const ax = gp.axes.length >= 4 ? [gp.axes[2], gp.axes[3]] : [gp.axes[0] || 0, gp.axes[1] || 0], moved = Math.hypot(ax[0], ax[1]) > 0.6;
    if (button === 'X' && h === 'left' && b(4)) return true;
    if (button === 'Y' && h === 'left' && b(5)) return true;
    if (button === 'A' && h === 'right' && b(4)) return true;
    if (button === 'B' && h === 'right' && b(5)) return true;
    if (button === 'grip' && (b(0) || b(1))) return true;
    if (button === 'R grip' && h === 'right' && (b(0) || b(1))) return true;
    if (button === 'L stick' && h === 'left' && moved) return true;
    if (button === 'R stick' && h === 'right' && moved) return true;
  }
  return false;
}

/* the two controllers, seen from above, as on the Quest 3: the left one's X and Y, the right one's A and B, a stick
 * each, the trigger at the front and the grip on the inner side */
function drawControllers(g, x0, y0, s, lit, pulse) {
  const GLOW = `rgba(255,214,90,${0.55 + 0.45 * pulse})`, LINE = 'rgba(220,218,210,0.85)', BODY = 'rgba(60,62,66,0.95)', F = 'system-ui, Segoe UI, Arial, sans-serif';
  const hot = (name, hand) => lit === name || (lit === 'grip' && (name === 'grip' || name === 'trigger')) || (lit === 'R grip' && hand === 'right' && (name === 'grip' || name === 'trigger'))
    || (lit === 'L stick' && hand === 'left' && name === 'stick') || (lit === 'R stick' && hand === 'right' && name === 'stick');
  for (const hand of ['left', 'right']) {
    const cx = x0 + (hand === 'left' ? -1 : 1) * 1.15 * s, cy = y0, m = hand === 'left' ? 1 : -1;
    /* the body: a rounded face with the handle below it */
    g.fillStyle = BODY; g.strokeStyle = LINE; g.lineWidth = 3;
    g.beginPath(); g.ellipse(cx, cy, 0.78 * s, 0.62 * s, 0, 0, Math.PI * 2); g.fill(); g.stroke();
    g.beginPath(); g.roundRect(cx - 0.3 * s, cy + 0.45 * s, 0.6 * s, 0.95 * s, 0.25 * s); g.fill(); g.stroke();
    /* trigger (front, top edge) and grip (the handle's inner side) */
    const part = (name, draw) => { g.save(); if (hot(name, hand)) { g.fillStyle = GLOW; g.shadowColor = GLOW; g.shadowBlur = 24 * pulse; } else g.fillStyle = 'rgba(120,122,128,0.9)'; draw(); g.restore(); };
    part('trigger', () => { g.beginPath(); g.roundRect(cx - 0.32 * s, cy - 0.78 * s, 0.64 * s, 0.16 * s, 0.08 * s); g.fill(); });
    part('grip', () => { g.beginPath(); g.roundRect(cx + m * 0.22 * s, cy + 0.55 * s, 0.14 * s, 0.7 * s, 0.07 * s); g.fill(); });
    /* the stick (outer side) and the two buttons (inner side) */
    part('stick', () => { g.beginPath(); g.arc(cx - m * 0.3 * s, cy - 0.05 * s, 0.2 * s, 0, Math.PI * 2); g.fill(); });
    const names = hand === 'left' ? ['Y', 'X'] : ['B', 'A'];
    names.forEach((n, i) => {
      const bx = cx + m * 0.3 * s, by = cy + (i ? 0.17 : -0.2) * s;
      part(n, () => { g.beginPath(); g.arc(bx, by, 0.14 * s, 0, Math.PI * 2); g.fill(); });
      g.fillStyle = hot(n, hand) ? '#1a1a1a' : '#e8e6df'; g.font = `bold ${0.16 * s}px ${F}`; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(n, bx, by + 1);
    });
    g.fillStyle = '#8d8a82'; g.font = `${0.15 * s}px ${F}`; g.textAlign = 'center'; g.textBaseline = 'alphabetic'; g.fillText(hand === 'left' ? 'left hand' : 'right hand', cx, cy + 1.62 * s);
  }
}

export function makeCoach() {
  const W = 1024, H = 640, c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d'), tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.72, 0.45), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthTest: false, depthWrite: false, opacity: 0 }));
  mesh.renderOrder = 1005; mesh.visible = false;
  const want = new THREE.Vector3(), F = 'system-ui, Segoe UI, Arial, sans-serif';
  const waits = {};                       /* how long each moment has been waiting, this time */
  let seen = new Set(), cur = null, done = 0, placed = false, drawn = 0, wasDown = false;
  const C = {
    mesh, k: 0, shown: 0, found: 0,
    get current() { return cur ? cur.id : null; },
    /* the clock stands still while the card asks (and a moment after it is found) */
    get holds() { return !!cur && cur.hold !== false && done <= 0; },
    need(id, button, text, o = {}) { seen.add(id); waits[id] = waits[id] || { id, t: 0 }; Object.assign(waits[id], { button, text, stuck: o.stuck ?? 45, learn: o.learn !== false, hold: o.hold }); },
    forget() { learnt = {}; keep(); },
    pass(on) { mesh.visible = !!on && C.k > 0.01; },
    update(dt, camera, session, now = performance.now()) {
      const mode = settings.get('help');
      for (const id in waits) if (!seen.has(id)) delete waits[id]; else waits[id].t += dt;
      /* the card asked for has gone (done another way, or no longer wanted): put it away */
      if (cur && (!waits[cur.id] || mode === 'off') && done <= 0) cur = null;
      if (!cur && mode !== 'off') {
        for (const id in waits) {
          const w = waits[id];
          const go = mode === 'learn' ? (w.learn && !learnt[id]) || w.t > w.stuck : w.t > w.stuck;
          if (go) { cur = { ...w }; done = 0; placed = false; wasDown = pressed(session, w.button); C.shown++; break; }
        }
      }
      seen = new Set();
      if (cur && done <= 0) {
        const down = pressed(session, cur.button);
        if (down && !wasDown) { done = 1.4; learnt[cur.id] = true; keep(); C.found++; if (waits[cur.id]) waits[cur.id].t = -1e9; drawn = 0; }
        wasDown = down;
      } else if (cur) { done -= dt; if (done <= 0) cur = null; }
      C.k += ((cur ? 1 : 0) - C.k) * Math.min(1, dt * 5);
      mesh.material.opacity = C.k;
      if (C.k < 0.01) return;
      /* in front of you, a little low, following your head gently */
      want.set(0, -0.12, -1.0).applyQuaternion(camera.quaternion).add(camera.position);
      if (!placed) { mesh.position.copy(want); mesh.quaternion.copy(camera.quaternion); placed = true; }
      mesh.position.lerp(want, Math.min(1, dt * 2.5)); mesh.quaternion.slerp(camera.quaternion, Math.min(1, dt * 2.5));
      if (!cur || now - drawn < 90) return;
      drawn = now;
      const pulse = 0.5 + 0.5 * Math.sin(now / 1000 * Math.PI * 2 * 1.2);
      g.clearRect(0, 0, W, H); g.fillStyle = 'rgba(8,9,10,0.9)'; g.beginPath(); g.roundRect(4, 4, W - 8, H - 8, 30); g.fill();
      g.strokeStyle = done > 0 ? 'rgba(127,184,128,0.8)' : 'rgba(240,208,112,0.55)'; g.lineWidth = 4; g.stroke();
      g.textAlign = 'center'; g.textBaseline = 'alphabetic';
      g.fillStyle = done > 0 ? '#9fe6a0' : '#f0d070'; g.font = 'bold 40px ' + F;
      g.fillText(done > 0 ? 'Found it' : 'Find this button', W / 2, 66);
      g.fillStyle = '#f2f0e8'; g.font = '34px ' + F; g.fillText(cur.text, W / 2, 118, W - 60);
      drawControllers(g, W / 2, 330, 150, done > 0 ? null : cur.button, pulse);
      g.fillStyle = '#8d8a82'; g.font = '24px ' + F;
      g.fillText(done > 0 ? '' : (cur.hold !== false ? 'The clock waits.  ' : '') + 'Button help: a setting on the panel (Y)', W / 2, H - 28);
      tex.needsUpdate = true;
    }
  };
  return C;
}
