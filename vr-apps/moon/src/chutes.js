/* The parachutes of chapter 12: two drogues and three mains, made and moved here.
 *
 * The owner, 29 November: "Parachutes and their animation is subpar" (they were three striped balls). Now:
 * - The canopies are cloth: gores bulging between radial tapes, a vent at the apex, the skirt scalloped between the
 *   lines; the mains are ringsails (bands of cloth with slots between them, orange and white gores, 25 m across), the
 *   drogues conical ribbon parachutes (5 m, white, many slots). Lit by the same Sun and sky as the capsule, both
 *   sides, and the Sun shows through the cloth when it is behind it (as you see them from your couch, overhead).
 * - Lines from every seam at the skirt to a confluence, and a riser from there to the capsule.
 * - Opening as they did: a drogue snaps open; the mains come out of their bags as streamers, fill reefed (a fifth
 *   across, so as not to burst), let out to a half after six seconds and to full after ten, overshooting a little
 *   each time; full, they breathe (2 % every three seconds), their skirts flutter, the three jostle. Cut away, the
 *   drogues fly up and off, emptying. On the sea the mains are let go and settle on the water downwind.
 *
 *   const ch = makeChutes();  vehicle.group.add(ch.group)   (the capsule's frame: +y its nose, the top at y 2.9)
 *   ch.update(t, { G: GETE, attRel, up, sunWorld, sunI, seaLevel: [point, normal] (world) | null })   every frame */
import * as THREE from 'three';

const VS = /* glsl */`
attribute vec3 aG;                 /* s (0 apex .. 1 skirt), u (0..1 across a gore), gore index */
uniform float uR, uThetaM, uOpen, uLen, uT, uFlap, uLobes, uFlat;
uniform vec3 uPlaneP, uPlaneN;
varying vec3 vWorld; varying vec3 vG; varying float vWet;
void main() {
  float s = aG.x, u = aG.y, gi = aG.z;
  float phi = (gi + u) / uLobes * 6.2831853;
  /* the inflated shape: a cap, skirt radius uR at y 0, apex up */
  float sth = sin(uThetaM);
  float rho = uR * sin(s * uThetaM) / sth, y = uR * (cos(s * uThetaM) - cos(uThetaM)) / sth;
  /* the cloth bulges between the tapes; the skirt scallops up between the lines */
  rho *= 1.0 + 0.05 * sin(3.14159 * u) * smoothstep(0.08, 0.4, s);
  y += 0.05 * uR * sin(3.14159 * u) * smoothstep(0.82, 1.0, s);
  /* reefed or still filling: the skirt pinched, the canopy long and narrow */
  float o = uOpen;
  rho *= mix(1.0, o, pow(s, 1.5)) * (0.45 + 0.55 * min(o, 1.0));
  y *= 1.0 + (1.0 - min(o, 1.0)) * 1.4;
  y *= uLen;
  /* the skirt flutters */
  rho += uR * uFlap * 0.012 * sin(uT * 9.0 + gi * 1.7 + s * 5.0) * smoothstep(0.65, 1.0, s);
  vec3 p = vec3(rho * cos(phi), y, rho * sin(phi));
  vec4 wp = modelMatrix * vec4(p, 1.0);
  /* on the sea: nothing goes below the water; what lies on it is wet */
  vWet = 0.0;
  if (uFlat > 0.0) { float h = dot(wp.xyz - uPlaneP, uPlaneN) - 0.06; if (h < 0.0) { wp.xyz -= uPlaneN * h; vWet = 1.0; } }
  vWorld = wp.xyz; vG = aG;
  gl_Position = projectionMatrix * viewMatrix * wp;
}`;

const FS = /* glsl */`
uniform vec3 uColA, uColB, uSunDir, uSunCol, uUp;
uniform float uSunI, uHemi, uKind, uLobes;
varying vec3 vWorld; varying vec3 vG; varying float vWet;
void main() {
  float s = vG.x, u = vG.y, gi = vG.z;
  /* the slots: a ringsail's few bands near the skirt; a ribbon chute's many */
  if (uKind < 0.5) { float b = s * 9.0; if (s > 0.45 && fract(b) > 0.9) discard; }
  else { float b = s * 16.0; if (s > 0.15 && fract(b) > 0.7) discard; }
  vec3 n = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
  vec3 V = normalize(cameraPosition - vWorld); if (dot(n, V) < 0.0) n = -n;
  float even = mod(gi, 2.0);
  vec3 alb = uKind < 0.5 ? mix(uColA, uColB, even) : uColB;
  /* the tapes along the seams and round the vent, a little darker */
  float tape = 1.0 - smoothstep(0.0, 0.05, min(u, 1.0 - u));
  alb = mix(alb, vec3(0.62, 0.6, 0.55), tape * 0.6);
  alb *= 1.0 - 0.45 * vWet;
  vec3 L = normalize(uSunDir);
  float nl = dot(n, L);
  /* lit from your side, or shining through from behind (the cloth's colour, deeper) */
  vec3 direct = nl > 0.0 ? alb * nl : alb * alb * (-nl) * 0.55;
  vec3 sky = mix(vec3(0.15, 0.12, 0.08), vec3(0.40, 0.55, 0.81), 0.5 + 0.5 * dot(n, uUp));
  vec3 c = direct * uSunCol * uSunI / 3.14159 + alb * sky * uHemi / 3.14159 * 1.6;
  gl_FragColor = vec4(c, 1.0);
  #include <colorspace_fragment>
}`;

function canopyGeometry(gores, sub, rows, vent) {
  const g = [], idx = [], cols = gores * sub + 1;
  for (let j = 0; j <= rows; j++) {
    const s = vent + (1 - vent) * j / rows;
    for (let i = 0; i < cols; i++) { const gi = Math.min(gores - 1, Math.floor(i / sub)), u = i / sub - gi; g.push(s, u, gi); }
  }
  for (let j = 0; j < rows; j++) for (let i = 0; i < cols - 1; i++) { const a = j * cols + i, b = a + 1, c = a + cols, d = c + 1; idx.push(a, c, b, b, c, d); }
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('aG', new THREE.Float32BufferAttribute(g, 3));
  geo.setAttribute('position', new THREE.Float32BufferAttribute(new Float32Array(g.length), 3));      /* (unused: the shape is made in the shader) */
  geo.setIndex(idx);
  return geo;
}

const lin = h => new THREE.Color(h);          /* (three's colours are kept in linear terms) */
function makeCanopy(kind, R, gores, thetaM, colA, colB, lineLen) {
  const U = {
    uR: { value: R }, uThetaM: { value: thetaM }, uOpen: { value: 1 }, uLen: { value: 1 }, uT: { value: 0 }, uFlap: { value: 1 }, uLobes: { value: gores },
    uFlat: { value: 0 }, uPlaneP: { value: new THREE.Vector3() }, uPlaneN: { value: new THREE.Vector3(0, 1, 0) },
    uColA: { value: lin(colA) }, uColB: { value: lin(colB) }, uSunDir: { value: new THREE.Vector3(0, 1, 0) }, uSunCol: { value: lin(0xfff3e2) }, uUp: { value: new THREE.Vector3(0, 1, 0) },
    uSunI: { value: 2.6 }, uHemi: { value: 0.8 }, uKind: { value: kind }
  };
  const mat = new THREE.ShaderMaterial({ uniforms: U, vertexShader: VS, fragmentShader: FS, side: THREE.DoubleSide });
  const mesh = new THREE.Mesh(canopyGeometry(gores, 4, kind === 0 ? 16 : 10, 0.06), mat);
  mesh.frustumCulled = false;
  /* the lines: from each seam at the skirt to the confluence below; updated as the skirt opens */
  const lp = new Float32Array(gores * 6), lgeo = new THREE.BufferGeometry(); lgeo.setAttribute('position', new THREE.BufferAttribute(lp, 3));
  const lines = new THREE.LineSegments(lgeo, new THREE.LineBasicMaterial({ color: 0xcfcabd, transparent: true, opacity: 0.85 }));
  lines.frustumCulled = false;
  /* the canopy's own group: its origin the confluence, +y up the lines; the canopy's skirt lineLen up */
  const g = new THREE.Group(); g.add(mesh, lines);
  const C = { group: g, mesh, lines, U, R, gores, lineLen,
    /* skirt radius as the shader makes it (s = 1) */
    skirt() { const o = U.uOpen.value; return R * o * (0.45 + 0.55 * Math.min(o, 1)); },
    set(open, t, len = 1) {
      U.uOpen.value = open; U.uT.value = t; U.uLen.value = len;
      const rs = C.skirt(), hy = Math.sqrt(Math.max(1, lineLen * lineLen - rs * rs)) * len;
      mesh.position.set(0, hy, 0);
      for (let k = 0; k < gores; k++) { const a = k / gores * Math.PI * 2; lp.set([0, 0, 0, rs * Math.cos(a), hy, rs * Math.sin(a)], k * 6); }
      lgeo.attributes.position.needsUpdate = true;
    }
  };
  return C;
}

/* a riser: a single line from the capsule's top to a confluence */
function makeRiser() {
  const p = new Float32Array(6), geo = new THREE.BufferGeometry(); geo.setAttribute('position', new THREE.BufferAttribute(p, 3));
  const l = new THREE.Line(geo, new THREE.LineBasicMaterial({ color: 0xd9d6cc })); l.frustumCulled = false;
  return { line: l, set(a, b) { p.set([a.x, a.y, a.z, b.x, b.y, b.z]); geo.attributes.position.needsUpdate = true; } };
}

/* opening curves: a ramp with a little overshoot and settle (k from 0 at the start) */
const ease = (x) => x <= 0 ? 0 : x >= 1 ? 1 : 1 - Math.pow(1 - x, 3);
function step(t0, dur, from, to, over, t) {
  if (t <= t0) return from;
  const x = (t - t0) / dur;
  if (x < 1) return from + (to - from) * ease(x) * (1 + over * Math.sin(x * Math.PI * 0.5));
  const after = t - t0 - dur;
  return to + (to - from) * over * Math.cos(after * 2.2) * Math.exp(-after * 1.6);
}

export function makeChutes() {
  const group = new THREE.Group(); group.visible = false;
  const cluster = new THREE.Group(); group.add(cluster);
  const drogues = [], mains = [];
  for (const sx of [-1, 1]) {
    const c = makeCanopy(1, 2.5, 24, 0.85, 0xf2f0ea, 0xf2f0ea, 8);
    const r = makeRiser(); cluster.add(c.group, r.line);
    drogues.push({ c, r, sx });
  }
  for (let k = 0; k < 3; k++) {
    const c = makeCanopy(0, 12.7, 28, 1.2, 0xe8641c, 0xf4f1ea, 27);
    const r = makeRiser(); cluster.add(c.group, r.line);
    mains.push({ c, r, az: k * Math.PI * 2 / 3 + 0.4, lag: [0, 0.35, -0.25][k], seed: k * 1.7 });
  }
  const _q = new THREE.Quaternion(), _q2 = new THREE.Quaternion(), Y = new THREE.Vector3(0, 1, 0), _a = new THREE.Vector3(), _b = new THREE.Vector3(), _e = new THREE.Euler();
  const _sun = new THREE.Vector3(), _up = new THREE.Vector3();
  const ATTACH = new THREE.Vector3(0, 0, 0);
  const CH = {
    group, drogues, mains,
    update(t, o) {
      const G = o.G;
      group.visible = t >= G.drogue;
      if (!group.visible) return;
      /* the cluster hangs from the capsule's top along the world's up (the capsule hangs tilted under it) */
      _up.fromArray(o.up);
      _q.setFromUnitVectors(Y, _up); _q2.copy(o.attRel).invert();
      cluster.quaternion.copy(_q2).multiply(_q);
      _sun.copy(o.sunWorld).normalize();
      const shade = (c) => { const U = c.U; U.uSunDir.value.copy(_sun); U.uUp.value.copy(_up); U.uSunI.value = o.sunI; U.uHemi.value = 0.8;
        if (o.seaLevel) { U.uFlat.value = 1; U.uPlaneP.value.copy(o.seaLevel[0]); U.uPlaneN.value.copy(o.seaLevel[1]); } else U.uFlat.value = 0; };
      /* the drogues: out at once, snapping open in under two seconds; cut away 0.4 s after the mains are out, they fly up
       * and off as they empty, gone in ten seconds */
      const cut = G.main + 0.4;
      drogues.forEach((d, i) => {
        const age = t - G.drogue, gone = t - cut;
        const vis = age >= 0 && gone < 10; d.c.group.visible = d.r.line.visible = vis; if (!vis) return;
        let open = step(0.3, 1.3, 0.04, 1, 0.12, age), riser = 18 * Math.min(1, age / 0.5);
        _a.set(d.sx * 3.2, riser, 0);
        if (gone > 0) { open = Math.max(0.15, 1 - gone * 0.45); _a.addScaledVector(Y, 14 * gone + 3 * gone * gone).add(_b.set(d.sx * 4 * gone, 0, 2 * gone)); }
        d.c.group.position.copy(_a); d.c.group.rotation.set(0.05 * Math.sin(t * 2.1 + i * 2), 0, d.sx * 0.13 + 0.04 * Math.sin(t * 1.7 + i));
        d.c.set(open * (1 + 0.015 * Math.sin(t * 5 + i)), t);
        d.r.set(ATTACH, gone > 0 ? _a : d.c.group.position); d.r.line.visible = gone <= 0;
        shade(d.c);
      });
      /* the mains: out of their bags as streamers, reefed to a fifth, a half after six seconds, full after ten; they
       * breathe and jostle; on the sea they are let go, lean away downwind and lie down on the water */
      const fall = t - G.splash;
      mains.forEach((m) => {
        const a = t - G.main - m.lag;
        const vis = a > 0; m.c.group.visible = m.r.line.visible = vis; if (!vis) return;
        const out = Math.min(1, a / 1.4);                                     /* the lines paying out of the bag */
        let open = a < 1.4 ? 0.03 + 0.05 * out : step(1.4, 1.1, 0.06, 0.22, 0.06, a);
        if (a > 6) open = step(6, 1.0, 0.22, 0.5, 0.05, a);
        if (a > 10) open = step(10, 1.6, 0.5, 1.0, 0.08, a);
        const full = Math.min(1, Math.max(0, a - 11));
        open *= 1 + 0.02 * full * Math.sin(t * 2.1 + m.seed);                      /* breathing */
        const spread = 0.3 * Math.min(1, open), az = m.az + 0.06 * full * Math.sin(t * 0.31 + m.seed);
        let tilt = spread + 0.03 * full * Math.sin(t * 0.57 + m.seed * 2), drop = 0, len = 0.35 + 0.65 * out;
        if (fall > 0) { tilt += Math.min(1.35, fall * 0.12 + fall * fall * 0.01); open *= Math.max(0.45, 1 - fall * 0.04); drop = Math.min(30, fall * 1.2); }
        _e.set(Math.sin(az) * tilt, 0, -Math.cos(az) * tilt, 'XYZ');
        m.c.group.quaternion.setFromEuler(_e);
        _a.set(0, 9 * len, 0).applyQuaternion(m.c.group.quaternion);                    /* the confluence, 9 m up its riser */
        _a.y -= drop;
        m.c.group.position.copy(_a);
        m.c.set(open, t, len);
        m.c.U.uFlap.value = 0.4 + 0.6 * Math.min(1, open);
        m.r.set(ATTACH, _a); m.r.line.visible = fall < 1.5;
        shade(m.c);
      });
    }
  };
  return CH;
}
