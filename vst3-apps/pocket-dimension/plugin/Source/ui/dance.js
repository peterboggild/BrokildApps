/*  POCKET DIMENSION - how the ten dimensions move with the sound.

    hear () takes every look at the engine's meter (30 a second) and finds what the ear would: the loudness against the
    loudest of the last seconds, a new note, a beat inside a sound (the loudness coming up again), where the pitch goes, how
    long it still is until the sound lands on the line.  step () is called for every picture and gives what the drawing needs:
    the place q on the dimension's way, small changes of its own numbers, and what happens to the whole picture (moved, nearer,
    tilted, rings that run outwards, the one cut).  Fast in, slow out: a push is there in the next picture and dies away; the
    large movements hang on springs, so nothing jumps, and all slow movement runs at the pace of the loudness, so that when
    the sound stops the picture stands.

    Each group has a dance of its own, DANCES below.  Nothing here draws, and nothing here knows the time of day: the tests
    turn the clock by hand (test/dance.js).                                                                             */
const Dance = (() => {
  const clamp = (v, a, b) => v < a ? a : v > b ? b : v, ease = v => { v = clamp(v, 0, 1); return v * v * (3 - 2 * v); };
  const fresh = () => ({ look: "", base: .5, ref: .02, lv: 0, now: 0, floor: -90, lastHit: -1e9, seen: new Set(), notes: [], hits: 0, beats: 0, kick: 0, soft: 0, pitch: 0, from: 0, to: 0, dir: 0, place: 0, bright: 0, t: 0, away: 0, landAt: 0, landed: -1e9, done: null, phase: 0, run: 0, sprung: {}, rings: [], q: .5, flow: 0, open: -1e9, close: 0, act: 0, out: null, nearLand: 0 });
  const D = fresh();
  function start (look, base, still) { const keep = D.rings; Object.assign(D, { look, base, flow: 0, landed: -1e9, landAt: 0, done: null, run: 0 }); if (still) { D.q = base; D.sprung = {}; D.rings = []; D.phase = 0; D.lv = D.kick = D.fall = 0; } else D.rings = keep; }
  //  a new push: strong for a new note, less for a beat inside a sound.  Closer together than a tenth of a second they are one
  function push (now, power, note) { if (now - D.lastHit < 95 && ! note) return; const near = now - D.lastHit < 95; D.lastHit = now; D.power = near ? Math.max(D.power, power) : power; ++D.hits; if (! near) { ++D.beats; ring(now, power, note); } if (note || D.look === "SHORT") D.open = now; }
  function ring (now, power, note) { const R = DANCES[D.look] && DANCES[D.look].ring; if (! R) return; const [x, y, a, speed, life] = R(D, note); D.rings.push({ x, y, a: a * power, speed, life, at: now }); if (D.rings.length > 5) D.rings.shift(); }
  /*  m: the meter as the engine sends it: pk, ev = [[id, note, held, t, pitch, colour, place, away, level, thrown, left], ...], bpm */
  function hear (m, now) {
    const pk = Math.max(0, m.pk || 0), db = 20 * Math.log10(pk + 1e-5), dt = clamp((now - (D.heard || now)) / 1000, 0, .2); D.heard = now; D.ref = Math.max(D.ref * Math.exp(-dt / 5), pk, .02); D.now = Math.pow(clamp(pk / D.ref, 0, 1), .85) * clamp(pk / .012, 0, 1);
    let best = null, top = -1, born = 0; const ids = new Set(); for (const e of m.ev || []) { ids.add(e[0]); if (! D.seen.has(e[0])) { born = 1; D.notes.push({ id: e[0], note: e[1], at: now, place: e[6] }); } const age = D.notes.find(n => n.id === e[0]), w = e[8] + .02 + .5 * Math.exp(-(now - (age ? age.at : 0)) / 500) * (e[8] > .001 ? 1 : .1); if (w > top) { top = w; best = e; } }
    D.seen = ids; if (D.notes.length > 24) D.notes.splice(0, D.notes.length - 24);
    //  the loudness comes up: a beat.  With a new note not long ago it is that note's
    const up = db - D.floor; D.floor = Math.min(db, D.floor + 46 * dt); if (up > 5 && pk > D.ref * .10) { D.floor = db; const n = D.notes[D.notes.length - 1], own = n && ! n.heard && now - n.at < 260; if (own) n.heard = true; push(now, clamp((up - 2) / 14, .35, 1) * (own ? 1 : .8), own); }
    else if (born && pk > D.ref * .10) { D.notes[D.notes.length - 1].heard = true; push(now, .8, true); }
    if (best) { const id = best[0]; if (D.id !== id) { D.id = id; D.first = best[4]; D.done = null; D.landAt = 0; } D.to = Math.tanh((best[4] - 57) / 13) * .6 + Math.tanh((best[1] - 60) / 9) * .4; D.dir = clamp((best[4] - D.first) / 9, -1, 1); D.want = [best[6], best[5], best[7]]; D.t = clamp(best[3], 0, 1);
      if (best[10] >= 0 && m.bpm > 0 && best[3] < .999) { D.landAt = now + best[10] * 60000 / m.bpm; D.nearLand = 1; } else if (best[3] >= .999 && D.done !== id) { D.done = id; if (! D.landAt || now < D.landAt) D.landAt = now; } }
    D.on = ids.size > 0;
  }
  const swing = a => Math.asin(Math.sin(a) * .985) / 1.4;                // to and fro at an even pace
  const spring = (k, to, w, z, dt) => { const s = D.sprung[k] || (D.sprung[k] = [to, 0]), n = Math.max(1, Math.ceil(dt * 120)), h = dt / n; for (let i = 0; i < n; ++i) { s[1] += (w * w * (to - s[0]) - 2 * z * w * s[1]) * h; s[0] += s[1] * h; } return s[0]; };
  const jolt = (k, v) => { if (D.sprung[k]) D.sprung[k][1] += v; };
  const near = (k, to, sec, dt) => D[k] += (to - D[k]) * (1 - Math.exp(-dt / sec));
  /*  The dances.  Each gets D (lv the loudness 0..1, kick the push 1 -> 0, pitch -1..1, dir how far the sound has gone up or
      down, t its way 0..1, fall the last stretch before the line 0..1, hush what is left after landing, phase a slow clock that
      stands when it is silent) and writes into o.  hit: called once for every new push.                                  */
  const DANCES = {
    //  one stroke opens the cut, it closes with the sound; every note shows another place behind it
    SHORT: { hit (D, o) { D.jump = ((D.hits * .37) % 1) * .5 - .25; },
      go (D, o, dt) { const a = (D.clock - D.open) / 1000, len = .30 + .5 * D.lv, open = a < .075 ? ease(a / .075) : Math.pow(clamp(1 - (a - .20) / (.26 + len), 0, 1), 1.4), keep = Math.max(open, .34 * ease(D.lv * 1.6)); o.cut = [.022 + .80 * keep * keep + .1 * keep, .10 - .20 * D.place, .02 + .05 * D.pitch]; o.q = D.base + .55 * D.jump + .20 * D.pitch; o.w = 9; o.mv[2] = .10 * D.kick; o.mv[0] = -.05 * D.place + .05 * D.kick; o.mv[1] = -.03 * D.kick; } },
    //  lifted by a new note, then it sinks and folds as the sound falls
    FALLING: { hit (D) { jolt("sink", -1.5 * D.power); },
      go (D, o, dt) { const s = spring("sink", 1.15 * ease(D.t) + .55 * Math.max(0, -D.dir) - .15, 5, .75, dt); o.mv[1] = .035 - .135 * s; o.p.rotX = 5 * s; o.p.rotZ = 7 * s; o.eye.pitch = -7 * s; o.eye.roll = 6 * Math.sin(D.phase * .5) - 4 * s; o.q = D.base * .7 + .28 * s + .12 * D.pitch; o.mv[2] = .05 * D.lv + .07 * D.kick; o.w = 5; } },
    //  the eye is lifted off the plane with the sound and looks up along the column; on the line it hangs, and sinks back
    RISING: { hit (D) { jolt("lift", .9 * D.power); },
      go (D, o, dt) { const l = spring("lift", (.10 + .90 * Math.pow(D.t, 1.2)) * (.15 + .85 * ease(D.lv * 1.7)) + .20 * Math.max(0, D.dir), 4.6, .8, dt); o.q = .04 + .90 * l; o.light = [1.1, .95, .20]; o.mv[1] = -.15 + .22 * l; o.mv[2] = -.14 + .36 * l + .06 * D.kick; o.eye.pitch = 8 - 12 * l; o.eye.yaw = -8 + 16 * l + 5 * Math.sin(D.phase * .45); o.mv[3] = .03 * Math.sin(D.phase * .6) + .05 * D.place; o.w = 6; } },
    //  a turn through itself: every note swings it on
    TURNING: { hit (D) { D.swing = (D.swing || 0) + .85 * D.power; jolt("shove", 2.4 * D.power); },
      go (D, o, dt) { D.swing = (D.swing || 0) + dt * .55 * D.lv; const a = spring("turn", D.swing, 8, .85, dt); o.eye.yaw = 42 * swing(a); o.eye.roll = 20 * swing(a * .61 + .4); o.eye.pitch = 8 * Math.sin(a * .83); o.q = .5 + .46 * swing(a * .55 + 3 * (D.base - .5)) + .10 * D.pitch; const v = spring("shove", 0, 10, .45, dt); o.light = [.55, 1.2, .50]; o.mv[2] = 1.1 * v + .05 * D.lv; o.mv[3] = .7 * v; o.w = 7; } },
    //  pressed together by a push, bulging with the loudness
    DENSE: { hit (D) { jolt("press", 3.4 * D.power); },
      go (D, o, dt) { const b = spring("bulge", D.lv, 9, .55, dt), s = spring("press", 0, 13, .42, dt); o.p.scale = -.060 * b + .16 * s; o.p.offX = -.05 * s; o.eye.dist = -.10 * b + .24 * s; o.mv[2] = .05 * b - .18 * s; o.q = D.base + .22 * D.pitch + .10 * Math.sin(D.phase * .4); o.mv[3] = .05 * Math.sin(D.phase * .5) + .05 * D.place; o.light = [.62, 1.2, .42]; o.w = 5; } },
    //  the row goes on by one step for every speck; while it sounds the bodies drift apart
    SPARSE: { ring: (D, n) => [clamp(.85 * (D.want ? D.want[0] : D.place), -.85, .85), .04 + .12 * D.to, 3.2, .55, .8], hit (D) { D.along = (D.along || 0) + 1.1 * D.power; jolt("wob", 3.4 * D.power); },
      go (D, o, dt) { const x = spring("along", D.along || 0, 7, .85, dt), a = spring("wob", 0, 8, .3, dt); o.eye.x = x; o.light = [.42, 1.3, .66]; o.mv[2] = .13 * D.kick; o.look.cell = 1.1 * D.lv * D.lv + .5 * D.act; o.p.cy = .10 * a; o.p.cx = .03 * a; o.eye.roll = 7 * a + 5 * Math.sin(D.phase * .4); o.q = D.base + .22 * D.pitch; o.mv[1] = .05 * D.pitch; o.w = 4; } },
    //  a plunge that gets faster and lands on the line itself: a ring from the middle, one soft give, then it stands
    LANDING: { ring: (D, n) => D.struck ? [0, -.02, 1.5, 1.5, 1.0] : [.4 * D.place, .02, .30, .9, .6], land (D) { D.struck = 1; ring(D.clock, 1); D.struck = 0; jolt("give", -2.6); D.lastHit = D.clock; D.kick = 1; D.power = 1; },
      go (D, o, dt) { const f = D.fall, g = spring("give", 0, 9, .38, dt); o.mv[2] = .02 + .58 * f + .30 * g + .30 * D.hush; o.mv[3] = .34 * f * (D.hits & 1 ? 1 : -1) + .02 * g; o.eye.pitch = -5 * f; o.look.gain = -.55 * f - .45 * D.hush; o.q = D.base * .8 + .10 + .16 * f + .10 * D.pitch; o.w = 5; } },
    //  held: it only sways, and a note lets it bob
    SUSPENDED: { ring: (D, n) => [.6 * D.place, .05 * D.pitch, .28, .55, 1.2], hit (D) { jolt("bob", -.62 * D.power); jolt("tip", (D.hits & 1 ? 1 : -1) * .5 * D.power); },
      go (D, o, dt) { const b = spring("bob", 0, 3.4, .30, dt), r = spring("tip", 0, 2.7, .28, dt); o.mv[1] = .022 * Math.sin(D.phase * .8) + .30 * b; o.mv[0] = .035 * Math.sin(D.phase * .47) - .04 * D.place; o.mv[3] = .045 * Math.sin(D.phase * .6) + .42 * r; o.eye.yaw = 5 * Math.sin(D.phase * .4); o.q = .08 + .55 * ease(D.lv) * (.5 + .5 * D.act) + .3 * D.base + .12 * D.pitch; o.mv[2] = .05 * D.kick; o.w = 2.2; } },
    //  over, very slowly; a note is a ring on still water
    SLOW: { ring: (D, n) => [clamp(.75 * D.place - .1, -.7, .7), .10 * D.pitch, .85, .42, 2.2],
      go (D, o, dt) { o.mv[3] = .30 * Math.sin(D.phase * .33); o.eye.roll = 10 * Math.sin(D.phase * .27 + .5); o.eye.pitch = 6 * Math.sin(D.phase * .21); o.q = .5 + .42 * Math.sin(D.phase * .19 + 5 * D.base) + .14 * D.pitch; o.mv[2] = .06 + .05 * Math.sin(D.phase * .25) + .035 * D.kick; o.w = 1.8; } },
    //  every pulse a ring that runs outwards, and one tooth on
    PULSED: { ring: (D, n) => [-.05, -.10, n ? 3.4 : 2.8, 1.25, .95], hit (D) { D.tooth = (D.tooth || 0) + 1; jolt("beat", 2.4 * D.power); },
      go (D, o, dt) { const a = spring("tooth", (D.tooth || 0), 11, .7, dt), b = spring("beat", 0, 14, .5, dt); o.mv[2] = .02 + .85 * b; o.mv[3] = .10 * Math.sin(a * .55); o.p.phi = 2.2 * Math.sin(a * .8); o.q = .5 + .40 * Math.sin(a * .21 + 6 * D.base) + .12 * D.pitch; o.w = 6; } }
  };
  function step (now, dt) {
    const C = DANCES[D.look]; if (! C) return null; D.clock = now; near("lv", D.now, D.now > D.lv ? .022 : .15, dt); if (now - (D.heard || 0) > 250) { D.now = 0; D.on = false; }
    //  the push: there at once, then away; a note's longer than a beat's
    if (D.hits !== D.told) { D.told = D.hits; if (D.hits) { D.kick = Math.max(D.kick, D.power); C.hit && C.hit(D); } } else D.kick *= Math.exp(-dt / .19);
    near("pitch", D.to, .11, dt); if (D.want) { near("place", D.want[0], .22, dt); near("bright", D.want[1], .12, dt); near("away", D.want[2], .3, dt); } near("act", D.lv > .12 ? 1 : 0, 1.6, dt); D.phase += dt * Math.min(1, D.lv * 1.8) * 1.6;
    //  the line: a fifth of a picture before it, so that the picture is there with the sound
    const left = D.landAt ? (D.landAt - now) / 1000 : 9; if (D.landAt && left <= .012 && D.landed < D.landAt - 420) { D.landed = D.landAt; C.land && C.land(D); } const gone = (now - D.landed) / 1000; D.hush = gone >= 0 && gone < 9 ? Math.exp(-gone / .7) : 0; near("fall", left > 0 && left < 9 ? Math.pow(clamp(1 - left / 2.1, 0, 1), 2) : 0, left > 0 && left < 9 ? .015 : .12, dt); if (! (D.fall > 0)) D.fall = 0;
    const o = { q: D.base, w: 5, p: {}, eye: {}, look: {}, mv: [0, 0, 0, 0], cut: [1, 0, 0] }; C.go(D, o, dt); D.q = clamp(spring("q", clamp(o.q, .01, .99), o.w, .9, dt), 0, 1);
    const R = new Float32Array(20); D.rings = D.rings.filter(r => now - r.at < r.life * 1000); D.rings.forEach((r, i) => { const a = (now - r.at) / 1000, f = a / r.life; R.set([r.x, r.y, .03 + r.speed * a, r.a * Math.min(1, .55 + a * 9) * Math.pow(1 - f, 1.3)], i * 4); });
    o.mv[0] = clamp(o.mv[0], -.2, .2); o.mv[1] = clamp(o.mv[1], -.17, .17); o.mv[2] = clamp(o.mv[2], -.25, .62); o.mv[3] = clamp(o.mv[3], -.45, .45);
    //  the light is the loudness itself, with a little more on a push, and never more than three such pushes a second
    if (D.kick > .5 && now - (D.lit || -1e9) > 350) D.lit = now; const flash = Math.exp(-(now - (D.lit || -1e9)) / 230), [much, bend, spark] = o.light || [1.02, 1.15, .16];
    return D.out = { q: D.q, light: clamp(much * Math.pow(D.lv, bend) + spark * flash * Math.min(1, D.lv * 3), 0, 1.1), play: { fine: clamp(D.bright, -1, 1), p: o.p, eye: o.eye, look: o.look, move: { mv: o.mv, rings: R, cut: o.cut } } };
  }
  return { D, hear, step, start, DANCES, fresh };
})();
