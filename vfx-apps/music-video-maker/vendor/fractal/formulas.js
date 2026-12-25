/* Fractal formula library: parameter specs and GLSL distance estimators.
   Shared by the browser app (window.FVFormulas) and Node tools (require).

   Every formula's GLSL defines
     float fde(vec3 p, out vec4 trap, out float it)
   returning a distance estimate. trap = (min|x|, min|y|, min|z|, min|z|^2) over the orbit and
   it = 0..1 (escape iteration for escape-time formulas, iteration of the closest approach for IFS).
   Uniforms available to it: uP[8] (packed params), uIter, uRotA, uRotB, MAX_ITER. */
(function (root, factory) {
  const api = factory();
  if (typeof module === 'object' && module.exports) module.exports = api;
  else root.FVFormulas = api;
})(typeof self !== 'undefined' ? self : globalThis, function () {
  'use strict';

  const P = (key, label, min, max, step, def, extra) => Object.assign({ key, label, min, max, step, def, group: 'Form' }, extra || {});
  const rot = (prefix, title, defs) => ['X', 'Y', 'Z'].map((axis, i) =>
    P(prefix + axis, `${title} ${axis}`, -180, 180, 0.5, (defs || [0, 0, 0])[i], { unit: '°', group: title, calm: [-25, 25] }));
  const rad = (deg) => (Number(deg) || 0) * Math.PI / 180;

  const BULB_STEP = `
    float th = acos(clamp(z.z / max(r, 1e-9), -1.0, 1.0)) * pw;
    float ph = atan(z.y, z.x) * pw;
    dr = pow(r, pw - 1.0) * pw * dr + 1.0;
    z = pow(r, pw) * vec3(sin(th) * cos(ph), sin(th) * sin(ph), cos(th)) + p;`;


  /* The branching estimator, shared by the tree, the dendrite, the nerve cell, the root and the
     mycelium.

     They share it because in nature they share it too: each is a tube that splits, turns and
     shrinks, and what tells them apart is the angle it splits at, how fast it thins, and which way
     gravity pulls. Five near-identical shaders would only have drifted apart under maintenance, so
     the differences live in the defaults and in the four expressions passed in here.

     Why it is exact rather than approximate. At each generation we measure the distance to ONE
     capsule, then move the point into the child branch's own frame and go round again. Every
     transform applied is a rotation or a uniform scale - all conformal - so dividing the distance
     by the accumulated scale gives a true distance to the structure, not a bound that needs a
     safety factor.

     Where the branches come from. The N-fold fold is a rotation into a single wedge, so the one
     capsule we measure stands for N branches arranged around the parent. That is why an
     11-generation tree with four branches a node - four million twigs - costs eleven capsule
     evaluations and not four million.

     What it does NOT guarantee, and this is the part that decides the defaults. The fold is a
     true distance only while each subtree stays inside its own wedge. Measured against an
     explicitly built tree (scripts/check-branch-de.js), it is exact to 1e-6 with a narrow angle
     and no twist, and degrades from there: a twist alone costs 1.2x at 10 degrees, and at the
     angles these formulas actually use the worst case over the volume runs to 10x and beyond,
     growing with the generation count. An overestimate is the dangerous direction - the ray
     steps further than there is room for and passes through a branch.

     Two things follow, and both were settled by looking at renders rather than at the numbers.
     First, that worst case is a worst case over the whole volume, most of it deep inside the
     canopy where rays have already terminated; it predicts almost nothing about the picture. At
     seven generations every one of these renders clean at a step factor of 0.35, despite worst
     ratios in the dozens. Second, the generation count is the real control: the tree shipped at
     eleven generations and tore into speckle at 0.35, and the same tree at 0.05 came back solid,
     which is tunnelling and not noise. So these ship at seven generations, where the picture is
     clean and the structure still reads as branches rather than as a ball of fuzz, and the
     maximum is held at ten.

     If you raise the generation count past ten, expect speckle and lower Step factor to match -
     roughly halving it per extra generation. If a narrow-angled, untwisted tree feels slow, raise
     Step factor freely, because there the estimate really is the distance.

     Gravity is the one piece that cannot be done by folding alone. A branch should bend towards
     world-down whichever way it happens to be pointing, so we carry world-up along in the local
     frame (it takes the same rotations the point does) and bend about the axis perpendicular to
     both. A branch still pointing straight up has no such axis and is left alone, which is exactly
     what happens to a trunk. */
  const BRANCH_GLSL = (up, taper, droop, soma, axon) => `
float brCap(vec3 p, float h, float r) {
  p.y -= clamp(p.y, 0.0, h);
  return length(p) - r;
}
// Tilt about Z, so the branch leans towards +x - the centre of the wedge the fold maps into.
// Tilting about X would lean it towards -z instead, a quarter turn out of register with the
// wedge, and the estimator would then measure a copy that is not the nearest one and report
// more room than there is.
mat3 brRotZ(float a) { float c = cos(a), s = sin(a); return mat3(c, s, 0.0, -s, c, 0.0, 0.0, 0.0, 1.0); }
mat3 brRotY(float a) { float c = cos(a), s = sin(a); return mat3(c, 0.0, -s, 0.0, 1.0, 0.0, s, 0.0, c); }
mat3 brAxis(vec3 a, float t) {
  float c = cos(t), s = sin(t), k = 1.0 - c;
  return mat3(
    k * a.x * a.x + c,       k * a.x * a.y + s * a.z, k * a.x * a.z - s * a.y,
    k * a.x * a.y - s * a.z, k * a.y * a.y + c,       k * a.y * a.z + s * a.x,
    k * a.x * a.z + s * a.y, k * a.y * a.z - s * a.x, k * a.z * a.z + c);
}
float fde(vec3 p, out vec4 trap, out float it) {
  float shrink = max(0.2, uP[0]), ang = uP[1], twist = uP[2];
  float folds = max(2.0, floor(uP[3] + 0.5));
  float L = uP[4], R = uP[5];
  float taper = ${taper}, droop = ${droop}, soma = ${soma}, axon = ${axon};
  float up = ${up};

  vec3 z = p;
  z.y *= up;                       // a root is a tree grown the other way: mirror once, here
  vec3 upL = vec3(0.0, up, 0.0);   // world up, carried along in the branch's own frame

  float dr = 1.0, rr = R, d = 1e9;
  trap = vec4(1e9);
  it = 0.0;

  // the cell body, and the one long unbranched fibre leaving it
  if (soma > 0.0) d = min(d, length(p) - soma);
  if (axon > 0.0) d = min(d, brCap(vec3(p.x, -p.y, p.z), axon, max(R * 0.9, 0.004)));

  float sector = 6.28318530718 / folds;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float seg = brCap(z, L, rr) / dr;
    if (seg < d) { d = seg; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), dot(z, z)));

    z.y -= L;                      // stand at the tip of the branch just measured

    // the whorl: rotate into one wedge, so that single capsule stands for N branches
    float a = atan(z.z, z.x);
    float w = mod(a + sector * 0.5, sector) - sector * 0.5;
    float rxz = length(z.xz);
    float da = w - a;
    z.xz = vec2(cos(w), sin(w)) * rxz;
    float cw = cos(da), sw = sin(da);
    upL.xz = vec2(upL.x * cw - upL.z * sw, upL.x * sw + upL.z * cw);

    mat3 Ra = brRotZ(ang);         // lean away from the parent, towards the centre of the wedge
    z = Ra * z; upL = Ra * upL;
    mat3 Rt = brRotY(twist);       // and turn around it, so the branches do not stack into a plane
    z = Rt * z; upL = Rt * upL;

    if (abs(droop) > 1e-5) {
      vec3 ax = cross(vec3(0.0, 1.0, 0.0), upL);
      float al = length(ax);
      if (al > 1e-4) { mat3 Rd = brAxis(ax / al, droop); z = Rd * z; upL = Rd * upL; }
    }

    z /= shrink; dr /= shrink;     // the child is shrink times its parent
    rr *= taper;                   // thinner again, if the taper asks for it
  }
  return d;
}`;

  /* Shared by the planets: noise on a ball, and a ball laid out as the six faces of a cube (evened out, so that squares stay about as large). */
  const PLANET_GLSL = `
float plHash(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float plNoise(vec3 x) {
  vec3 i = floor(x), f = fract(x); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
  return mix(mix(mix(plHash(i), plHash(i + vec3(1, 0, 0)), f.x), mix(plHash(i + vec3(0, 1, 0)), plHash(i + vec3(1, 1, 0)), f.x), f.y),
    mix(mix(plHash(i + vec3(0, 0, 1)), plHash(i + vec3(1, 0, 1)), f.x), mix(plHash(i + vec3(0, 1, 1)), plHash(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float plFbm(vec3 x, int n) { float a = 0.5, s = 0.0, w = 0.0; for (int i = 0; i < 8; i++) { if (i >= n) break; s += a * plNoise(x); w += a; a *= 0.5; x = x.yzx * 2.03 + 3.7; } return s / w; }
float plFace(vec3 n, out vec2 t) {
  vec3 a = abs(n); float f;
  if (a.x >= a.y && a.x >= a.z) { f = n.x > 0.0 ? 0.0 : 1.0; t = n.yz / a.x; } else if (a.y >= a.z) { f = n.y > 0.0 ? 2.0 : 3.0; t = n.xz / a.y; } else { f = n.z > 0.0 ? 4.0 : 5.0; t = n.xy / a.z; }
  t = atan(t) * 1.2732395; return f;
}
vec3 plDir(float f, vec2 t) {
  t = tan(t * 0.7853982); float s = mod(f, 2.0) < 0.5 ? 1.0 : -1.0;
  return normalize(f < 1.5 ? vec3(s, t) : f < 3.5 ? vec3(t.x, s, t.y) : vec3(t, s));
}
float plEven(vec2 t) { return clamp(1.0 - 0.5 * dot(t, t), 0.0, 1.0); }
`;

  const FORMULAS = [
    {
      id: 'mandelbulb', name: 'Mandelbulb', blurb: 'Classic power-n bulb. Julia mix morphs it into a Julia bulb.',
      size: 1.2, step: 0.9, iter: { min: 2, max: 16, def: 8 }, camera: { dist: 2.7, pitch: 18, yaw: 35 },
      params: [
        P('power', 'Power', 2, 16, 0.01, 8, { calm: [6, 10] }),
        P('theta', 'Theta phase', -180, 180, 0.5, 0, { unit: '°', calm: [-30, 30] }),
        P('phi', 'Phi phase', -180, 180, 0.5, 0, { unit: '°', calm: [-30, 30] }),
        P('julia', 'Julia mix', 0, 1, 0.01, 0, { group: 'Julia' }),
        P('cx', 'Julia c x', -1.5, 1.5, 0.01, 0.35, { group: 'Julia' }),
        P('cy', 'Julia c y', -1.5, 1.5, 0.01, 0.3, { group: 'Julia' }),
        P('cz', 'Julia c z', -1.5, 1.5, 0.01, -0.4, { group: 'Julia' })
      ],
      pack: (v) => ({ p: [v.power, rad(v.theta), rad(v.phi), v.julia, v.cx, v.cy, v.cz, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 c = mix(p, vec3(uP[4], uP[5], uP[6]), uP[3]);
  vec3 z = p;
  float pw = uP[0];
  float dr = 1.0;
  float r = length(z);
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter || r > 2.0) break;
    float th = acos(clamp(z.z / max(r, 1e-9), -1.0, 1.0)) * pw + uP[1];
    float ph = atan(z.y, z.x) * pw + uP[2];
    dr = pow(r, pw - 1.0) * pw * dr + 1.0 - uP[3];
    z = pow(r, pw) * vec3(sin(th) * cos(ph), sin(th) * sin(ph), cos(th)) + c;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    r = length(z);
    it += 1.0;
  }
  it /= float(uIter);
  return 0.5 * log(max(r, 1e-9)) * r / max(dr, 1e-9);
}`
    },
    {
      id: 'mandelbox', name: 'Mandelbox', blurb: 'Box fold + sphere fold. Negative scale gives compact boxes, positive scale gives open cities.',
      size: 3.0, step: 1.0, iter: { min: 2, max: 24, def: 12 }, camera: { dist: 6.5, pitch: 22, yaw: 30 },
      params: [
        P('scale', 'Scale', -3, 3, 0.005, -1.8, { calm: [-2.2, -1.5] }),
        P('minR', 'Min radius', 0.05, 1, 0.005, 0.5, { calm: [0.3, 0.7] }),
        P('fixedR', 'Fixed radius', 0.3, 2, 0.005, 1.0, { calm: [0.8, 1.2] }),
        P('fold', 'Fold limit', 0.3, 2, 0.005, 1.0, { calm: [0.8, 1.2] })
      ],
      pack: (v) => ({ p: [v.scale, v.minR, Math.max(v.fixedR, v.minR + 0.01), v.fold, 0, 0, 0, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float dr = 1.0;
  float s = uP[0];
  float mr2 = uP[1] * uP[1];
  float fr2 = uP[2] * uP[2];
  float fl = uP[3];
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = clamp(z, -fl, fl) * 2.0 - z;
    float r2 = dot(z, z);
    if (r2 < mr2) { float k = fr2 / mr2; z *= k; dr *= k; }
    else if (r2 < fr2) { float k = fr2 / r2; z *= k; dr *= k; }
    z = z * s + p;
    dr = dr * abs(s) + 1.0;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    it += 1.0;
    if (dot(z, z) > 1e4) break;
  }
  it /= float(uIter);
  return length(z) / abs(dr);
}`
    },
    {
      id: 'amazingBox', name: 'Amazing Box', blurb: 'Mandelbox with a rotation every iteration: organic, surface-like folds.',
      size: 2.4, step: 0.8, iter: { min: 2, max: 24, def: 12 }, camera: { dist: 8.0, pitch: 25, yaw: 20 },
      params: [
        P('scale', 'Scale', -3, 3, 0.005, -1.7, { calm: [-2.0, -1.45] }),
        P('minR', 'Min radius', 0.05, 1, 0.005, 0.35, { calm: [0.2, 0.6] }),
        P('fold', 'Fold limit', 0.3, 2, 0.005, 1.0, { calm: [0.8, 1.2] }),
        ...rot('rot', 'Rotation', [12, 0, 20])
      ],
      pack: (v) => ({ p: [v.scale, v.minR, v.fold, 0, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float dr = 1.0;
  float s = uP[0];
  float mr2 = uP[1] * uP[1];
  float fl = uP[2];
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = clamp(z, -fl, fl) * 2.0 - z;
    float r2 = dot(z, z);
    if (r2 < mr2) { float k = 1.0 / mr2; z *= k; dr *= k; }
    else if (r2 < 1.0) { float k = 1.0 / r2; z *= k; dr *= k; }
    z = uRotA * z;
    z = z * s + p;
    dr = dr * abs(s) + 1.0;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    it += 1.0;
    if (dot(z, z) > 1e4) break;
  }
  it /= float(uIter);
  return length(z) / abs(dr);
}`
    },
    {
      id: 'kifsMenger', name: 'Menger KIFS', blurb: 'Menger sponge with offset and rotation: architecture, grids, temples.',
      size: 1.4, step: 1.0, iter: { min: 2, max: 12, def: 6 }, camera: { dist: 3.4, pitch: 24, yaw: 38 },
      params: [
        P('scale', 'Scale', 2, 4, 0.005, 3, { calm: [2.7, 3.3] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1, { group: 'Offset', calm: [0.8, 1.2] }),
        P('offY', 'Offset Y', 0, 2, 0.005, 1, { group: 'Offset', calm: [0.8, 1.2] }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 1, { group: 'Offset', calm: [0.8, 1.2] }),
        ...rot('rot', 'Rotation')
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float dr = 1.0;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.x < z.z) z.xz = z.zx;
    if (z.y < z.z) z.yz = z.zy;
    z = uRotA * z;
    z = s * z - off * (s - 1.0);
    if (z.z < -0.5 * off.z * (s - 1.0)) z.z += off.z * (s - 1.0);
    dr *= s;
    float m = dot(z, z);
    if (m < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), m));
  }
  it /= float(uIter);
  vec3 q = abs(z) - vec3(1.0);
  return (length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0)) / dr;
}`
    },
    {
      id: 'sierpinski', name: 'Sierpinski', blurb: 'Tetrahedral IFS. Rotation turns it into crystal spires.',
      size: 1.6, step: 1.0, iter: { min: 2, max: 20, def: 12 }, camera: { dist: 3.6, pitch: 20, yaw: 25 },
      params: [
        P('scale', 'Scale', 1.5, 3, 0.005, 2, { calm: [1.85, 2.2] }),
        P('offset', 'Offset', 0.3, 1.6, 0.005, 1, { calm: [0.85, 1.15] }),
        ...rot('rot', 'Rotation')
      ],
      pack: (v) => ({ p: [v.scale, v.offset, 0, 0, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1]);
  float dr = 1.0;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    if (z.x + z.y < 0.0) z.xy = -z.yx;
    if (z.x + z.z < 0.0) z.xz = -z.zx;
    if (z.y + z.z < 0.0) z.zy = -z.yz;
    z = uRotA * z;
    z = z * s - off * (s - 1.0);
    dr *= s;
    float m = dot(z, z);
    if (m < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), m));
  }
  it /= float(uIter);
  return (length(z) - 1.0) / dr;
}`
    },
    {
      id: 'octahedra', name: 'Octahedral KIFS', blurb: 'Octahedral folds with one rotation: lattices, star fortresses.',
      size: 1.8, step: 1.0, iter: { min: 2, max: 20, def: 12 }, camera: { dist: 3.4, pitch: 22, yaw: 30 },
      params: [
        P('scale', 'Scale', 1.5, 3.5, 0.005, 2, { calm: [1.8, 2.3] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1, { group: 'Offset' }),
        P('offY', 'Offset Y', 0, 2, 0.005, 0, { group: 'Offset' }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 0, { group: 'Offset' }),
        ...rot('rot', 'Rotation', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float dr = 1.0;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.x < z.z) z.xz = z.zx;
    if (z.y < z.z) z.yz = z.zy;
    z = uRotA * z;
    z = z * s - off * (s - 1.0);
    dr *= s;
    float m = dot(z, z);
    if (m < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), m));
  }
  it /= float(uIter);
  return (length(z) - 1.0) / dr;
}`
    },
    {
      id: 'kaleidoscopic', name: 'Kaleidoscopic IFS', blurb: 'Two rotations around the fold: the most varied family, from flowers to machinery.',
      size: 1.8, step: 0.9, iter: { min: 2, max: 20, def: 12 }, camera: { dist: 3.8, pitch: 20, yaw: 30 },
      params: [
        P('scale', 'Scale', 1.4, 3.5, 0.005, 2.4, { calm: [2.1, 2.7] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1, { group: 'Offset' }),
        P('offY', 'Offset Y', 0, 2, 0.005, 0.5, { group: 'Offset' }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 0.25, { group: 'Offset' }),
        ...rot('pre', 'Pre-rotation', [10, 20, 0]),
        ...rot('post', 'Post-rotation', [0, 0, 15])
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, 0, 0, 0, 0], rotA: [v.preX, v.preY, v.preZ], rotB: [v.postX, v.postY, v.postZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float dr = 1.0;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = uRotA * z;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.x < z.z) z.xz = z.zx;
    if (z.y < z.z) z.yz = z.zy;
    z = uRotB * z;
    z = z * s - off * (s - 1.0);
    dr *= s;
    float m = dot(z, z);
    if (m < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), m));
  }
  it /= float(uIter);
  return (length(z) - 1.0) / dr;
}`
    },
    {
      id: 'hybrid', name: 'Folded bulb hybrid', blurb: 'Mirror folds and a rotation between bulb iterations: crystalline, symmetric bulbs (Mandelbulb3D-style hybrid).',
      size: 1.3, step: 0.85, iter: { min: 2, max: 20, def: 9 }, camera: { dist: 2.9, pitch: 20, yaw: 30 },
      params: [
        P('power', 'Bulb power', 2, 12, 0.01, 8, { calm: [6, 9] }),
        P('fold', 'Fold amount', 0, 1, 0.005, 1, { calm: [0.6, 1], hint: '0 = plain bulb, 1 = full mirror fold.' }),
        P('every', 'Fold every', 1, 4, 1, 1, { hint: 'Fold before every n-th bulb iteration.' }),
        ...rot('rot', 'Rotation', [0, 30, 15])
      ],
      pack: (v) => ({ p: [v.power, v.fold, Math.round(v.every), 0, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float dr = 1.0;
  float pw = uP[0];
  float fm = uP[1];
  int ev = max(1, int(uP[2] + 0.5));
  float r = length(z);
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter || r > 2.0) break;
    if (i % ev == 0) {
      z = uRotA * mix(z, abs(z), fm);
      r = length(z);
    }${BULB_STEP}
    trap = min(trap, vec4(abs(z), dot(z, z)));
    r = length(z);
    it += 1.0;
  }
  it /= float(uIter);
  return 0.5 * log(max(r, 1e-9)) * r / max(abs(dr), 1e-9);
}`
    },
    {
      id: 'julia', name: 'Quaternion Julia', blurb: '3D slice of a 4D quaternion Julia set: smooth, liquid forms.',
      size: 1.3, step: 0.9, iter: { min: 2, max: 20, def: 11 }, camera: { dist: 3.0, pitch: 15, yaw: 30 },
      params: [
        P('cx', 'c x', -1.5, 1.5, 0.002, -0.291, { calm: [-0.5, 0] }),
        P('cy', 'c y', -1.5, 1.5, 0.002, -0.399, { calm: [-0.6, -0.2] }),
        P('cz', 'c z', -1.5, 1.5, 0.002, 0.339, { calm: [0.2, 0.5] }),
        P('cw', 'c w', -1.5, 1.5, 0.002, 0.437, { calm: [0.3, 0.6] }),
        P('slice', '4D slice', -1, 1, 0.002, 0, { calm: [-0.2, 0.2] })
      ],
      pack: (v) => ({ p: [v.cx, v.cy, v.cz, v.cw, v.slice, 0, 0, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec4 z = vec4(p, uP[4]);
  vec4 c = vec4(uP[0], uP[1], uP[2], uP[3]);
  float md2 = 1.0;
  float mz2 = dot(z, z);
  trap = vec4(abs(z.xyz), mz2);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    md2 *= 4.0 * mz2;
    z = vec4(z.x * z.x - dot(z.yzw, z.yzw), 2.0 * z.x * z.yzw) + c;
    mz2 = dot(z, z);
    trap = min(trap, vec4(abs(z.xyz), mz2));
    it += 1.0;
    if (mz2 > 16.0) break;
  }
  it /= float(uIter);
  return 0.25 * sqrt(mz2 / md2) * log(max(mz2, 1e-9));
}`
    },
    {
      id: 'apollonian', name: 'Apollonian', unbounded: true, blurb: 'Infinite sphere-inversion lattice. Fly inside it; use the bound radius to cut it out.',
      size: 1.0, step: 1.0, iter: { min: 2, max: 14, def: 8 }, camera: { dist: 1.6, pitch: 10, yaw: 20 },
      params: [
        P('k', 'Inversion size', 0.8, 1.6, 0.002, 1.15, { calm: [1.05, 1.3] })
      ],
      pack: (v) => ({ p: [v.k, 0, 0, 0, 0, 0, 0, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float sc = 1.0;
  float k = uP[0];
  trap = vec4(1e9);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = -1.0 + 2.0 * fract(0.5 * z + 0.5);
    float r2 = dot(z, z);
    if (r2 < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), r2));
    float f = k / max(r2, 1e-6);
    z *= f;
    sc *= f;
  }
  it /= float(uIter);
  return 0.25 * abs(z.y) / sc;
}`
    },
    {
      id: 'pseudoKleinian', name: 'Pseudo-Kleinian', unbounded: true,
      blurb: 'Knighty\'s pseudo-Kleinian limit set: endless alien halls, arches and lattices. Made to fly through.',
      size: 1.0, step: 0.8, iter: { min: 2, max: 20, def: 9 }, camera: { dist: 1.0, pitch: -5, yaw: 45 },
      params: [
        P('boxXY', 'Box width', 0.4, 1.4, 0.002, 0.908, { calm: [0.85, 0.96] }),
        P('boxZ', 'Box height', 0.4, 1.6, 0.002, 0.924, { calm: [0.86, 1.0] }),
        P('size', 'Inversion size', 0.6, 1.6, 0.002, 1.0, { calm: [0.95, 1.08] }),
        P('cx', 'Offset X', -0.5, 0.5, 0.002, 0, { group: 'Offset', calm: [-0.05, 0.05] }),
        P('cy', 'Offset Y', -0.5, 0.5, 0.002, 0, { group: 'Offset', calm: [-0.05, 0.05] }),
        P('cz', 'Offset Z', -0.5, 0.5, 0.002, 0, { group: 'Offset', calm: [-0.05, 0.05] }),
        P('thick', 'Thickness', 0.5, 1.2, 0.002, 0.928, { calm: [0.9, 0.95], hint: 'Radius of the struts the halls are built from.' })
      ],
      pack: (v) => ({ p: [v.boxXY, v.boxZ, v.size, v.cx, v.cy, v.cz, v.thick, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 cs = vec3(uP[0], uP[0], uP[1]);
  float sz = uP[2];
  vec3 c = vec3(uP[3], uP[4], uP[5]);
  vec3 z = p;
  float dr = 1.0;
  trap = vec4(1e9);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = 2.0 * clamp(z, -cs, cs) - z;
    float r2 = dot(z, z);
    if (r2 < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), r2));
    float k = max(sz / max(r2, 1e-9), 1.0);
    z *= k;
    dr *= k;
    z += c;
  }
  it /= float(uIter);
  float rxy = length(z.xy);
  return max(rxy - uP[6], abs(rxy * z.z) / max(length(z), 1e-9)) / dr;
}`
    },
    {
      id: 'kaliBox', name: 'KaliBox',
      blurb: 'Kali\'s abs-fold box: ornate carved columns, slabs and temple facades. Small changes go a long way; keyframe it slowly.',
      size: 2.2, step: 0.7, iter: { min: 2, max: 24, def: 13 }, camera: { dist: 2.4, pitch: 12, yaw: 40 },
      params: [
        P('scale', 'Scale', 1.2, 3, 0.002, 2.043, { calm: [1.98, 2.1] }),
        P('minR2', 'Min radius²', 0.05, 1, 0.002, 0.349, { calm: [0.31, 0.39] }),
        P('tx', 'Shift X', -2, 2, 0.002, 0.036, { group: 'Shift', calm: [-0.1, 0.15] }),
        P('ty', 'Shift Y', -2.5, 1, 0.002, -1.861, { group: 'Shift', calm: [-1.95, -1.75] }),
        P('tz', 'Shift Z', -2, 2, 0.002, 0.036, { group: 'Shift', calm: [-0.1, 0.15] }),
        P('jx', 'Julia X', -1.5, 1.5, 0.002, -0.669, { group: 'Julia', calm: [-0.75, -0.6] }),
        P('jy', 'Julia Y', -1.5, 1.5, 0.002, -1.303, { group: 'Julia', calm: [-1.4, -1.2] }),
        P('jz', 'Julia Z', -1.5, 1.5, 0.002, -0.458, { group: 'Julia', calm: [-0.55, -0.37] }),
        ...rot('rot', 'Rotation', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.scale, v.minR2, v.tx, v.ty, v.tz, v.jx, v.jy, v.jz], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  float s = uP[0];
  float mr2 = uP[1];
  vec3 tr = vec3(uP[2], uP[3], uP[4]);
  vec4 c = vec4(uP[5], uP[6], uP[7], 0.0);
  vec4 z = vec4(p, 1.0);
  trap = vec4(1e9);
  it = 0.0;
  int n = 0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z.xyz = abs(z.xyz) + tr;
    float r2 = dot(z.xyz, z.xyz);
    if (r2 < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z.xyz), r2));
    z *= clamp(max(mr2 / max(r2, 1e-9), mr2), 0.0, 1.0);
    z = z * (s / mr2) + c;
    z.xyz = uRotA * z.xyz;
    n++;
  }
  it /= float(uIter);
  return (length(z.xyz) - abs(s - 1.0)) / abs(z.w) - pow(abs(s), 1.0 - float(n));
}`
    },
    {
      id: 'amazingSurf', name: 'Amazing Surf', unbounded: true,
      blurb: 'Mandelbox folded on two axes only: endless rolling sheets and ribbons. Alien landscapes and seas to fly low over.',
      size: 1.6, step: 0.6, iter: { min: 2, max: 20, def: 10 }, camera: { dist: 3.2, pitch: 24, yaw: 30, ty: 0.2 },
      params: [
        P('scale', 'Scale', -3, 3, 0.002, -1.75, { calm: [-1.95, -1.55] }),
        P('minR', 'Min radius', 0.05, 1, 0.002, 0.45, { calm: [0.35, 0.55] }),
        P('fold', 'Fold limit', 0.3, 2, 0.002, 1.0, { calm: [0.85, 1.15] }),
        P('lift', 'Sheet lift', -1, 1, 0.002, 0, { calm: [-0.15, 0.15], hint: 'Adds to the unfolded (vertical) axis every iteration: bends the sheets.' }),
        ...rot('rot', 'Rotation', [6, 0, 9])
      ],
      pack: (v) => ({ p: [v.scale, v.minR, v.fold, v.lift, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float dr = 1.0;
  float s = uP[0];
  float mr2 = uP[1] * uP[1];
  float fl = uP[2];
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z.xz = clamp(z.xz, -fl, fl) * 2.0 - z.xz;
    float r2 = dot(z, z);
    if (r2 < mr2) { float k = 1.0 / mr2; z *= k; dr *= k; }
    else if (r2 < 1.0) { float k = 1.0 / r2; z *= k; dr *= k; }
    z = uRotA * z;
    z = z * s + p + vec3(0.0, uP[3], 0.0);
    dr = dr * abs(s) + 1.0;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    it += 1.0;
    if (dot(z, z) > 1e4) break;
  }
  it /= float(uIter);
  return length(z) / abs(dr);
}`
    },
    {
      id: 'icosahedral', name: 'Icosahedral KIFS',
      blurb: 'Icosahedral (five-fold) symmetry folds: gems, star cores, rose windows. Rotations are smooth routes for drops.',
      size: 1.6, step: 0.9, iter: { min: 2, max: 20, def: 10 }, camera: { dist: 3.0, pitch: 18, yaw: 30 },
      params: [
        P('scale', 'Scale', 1.5, 3.5, 0.002, 2.6, { calm: [2.4, 2.8] }),
        P('wA', 'Vertex', 0, 1, 0.002, 0, { group: 'Offset point', hint: 'Weight of the icosahedron vertex in the offset point.' }),
        P('wB', 'Edge', 0, 1, 0.002, 1, { group: 'Offset point', hint: 'Weight of the edge midpoint.' }),
        P('wC', 'Face', 0, 1, 0.002, 0, { group: 'Offset point', hint: 'Weight of the face centre.' }),
        P('reach', 'Reach', 0.2, 2, 0.002, 1, { group: 'Offset point', calm: [0.85, 1.15], hint: 'Distance of the offset point from the centre.' }),
        ...rot('pre', 'Pre-rotation', [0, 8, 0]),
        ...rot('post', 'Post-rotation', [0, 0, 12])
      ],
      pack: (v) => {
        // corners of the fundamental cell of the type-5 fold: vertex, edge midpoint, face centre
        const c = 0.80901699437, sc = Math.sqrt(0.75 - c * c);
        const nrm = (x) => { const l = Math.hypot(...x) || 1; return x.map((t) => t / l); };
        const A = [0, 0, 1], B = nrm([sc, 0, 0.5]), C = nrm([0, sc, c]);
        const o = nrm([0, 1, 2].map((i) => v.wA * A[i] + v.wB * B[i] + v.wC * C[i] + (v.wA + v.wB + v.wC > 0 ? 0 : A[i]))).map((t) => t * v.reach);
        return { p: [v.scale, o[0], o[1], o[2], 0, 0, 0, 0], rotA: [v.preX, v.preY, v.preZ], rotB: [v.postX, v.postY, v.postZ] };
      },
      glsl: `
// Knighty's polyhedral fold for icosahedral symmetry (type 5): maps space into one fundamental cell.
const float ICO_COS = 0.80901699437; // cos(pi/5)
vec3 icoFold(vec3 z) {
  vec3 nc = vec3(-0.5, -ICO_COS, sqrt(0.75 - ICO_COS * ICO_COS));
  for (int k = 0; k < 5; k++) {
    z.xy = abs(z.xy);
    z -= 2.0 * min(0.0, dot(z, nc)) * nc;
  }
  return z;
}
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float dr = 1.0;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = uRotA * z;
    z = icoFold(z);
    z = uRotB * z;
    z = z * s - off * (s - 1.0);
    dr *= s;
    float m = dot(z, z);
    if (m < trap.w) it = float(i);
    trap = min(trap, vec4(abs(z), m));
  }
  it /= float(uIter);
  return (length(z) - 1.0) / dr;
}`
    },
    {
      id: 'hyperbolic', name: 'Hyperbolic honeycomb',
      blurb: 'A {4,3,n} honeycomb of cubes in the Poincaré ball: Escher-like tiling shrinking to a spherical horizon. Travel slides it.',
      size: 1.0, step: 0.8, iter: { min: 4, max: 32, def: 24 }, camera: { dist: 0.12, pitch: 10, yaw: 30, fov: 75 },
      params: [
        P('order', 'Cubes per edge', 4.2, 8, 0.01, 5, { calm: [4.8, 5.6], hint: '5 = the compact {4,3,5} honeycomb; towards 4 it flattens into a Euclidean cube grid.' }),
        P('edge', 'Edge thickness', 0.005, 0.2, 0.001, 0.045, { calm: [0.03, 0.07] }),
        P('node', 'Vertex size', 0, 0.3, 0.001, 0.08, { calm: [0.05, 0.12] }),
        P('travel', 'Travel', -0.95, 0.95, 0.001, 0, { calm: [-0.6, 0.6], hint: 'Hyperbolic translation: the tiling streams past without the camera moving. With 5 cubes per edge, 0.486 is exactly one cube, so a ramp from 0 to 0.486 (a bar ramp route, or two keys) loops seamlessly.' }),
        P('drift', 'Drift', -0.95, 0.95, 0.001, 0, { calm: [-0.4, 0.4], hint: 'Hyperbolic translation sideways.' }),
        P('shell', 'Horizon', 0.8, 1.0, 0.001, 0.985, { hint: 'Cut the ball at this radius (1 = the full horizon).' })
      ],
      pack: (v) => {
        const a = (2 * Math.PI) / v.order;
        const r2 = 1 / Math.max(1e-3, Math.cos(a)); // face spheres: interior dihedral angle 2*pi/order
        return { p: [Math.sqrt(1 + r2), r2, v.edge, v.node, v.travel, v.drift, v.shell, 0] };
      },
      glsl: `
// Mobius translation of the unit ball moving the origin to a; returns the image of x and the local stretch.
vec3 ballShift(vec3 x, vec3 a, out float k) {
  float aa = dot(a, a), xx = dot(x, x), ax = dot(a, x);
  float den = max(1.0 + 2.0 * ax + aa * xx, 1e-6);
  k = (1.0 - aa) / den;
  return ((1.0 + 2.0 * ax + xx) * a + (1.0 - aa) * x) / den;
}
float fde(vec3 p, out vec4 trap, out float it) {
  float D = uP[0], R2 = uP[1];
  float sc;
  vec3 z = ballShift(p, vec3(uP[5], 0.0, uP[4]), sc);
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  vec3 cx = vec3(D, 0.0, 0.0);
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.x < z.z) z.xz = z.zx;
    if (z.y < z.z) z.yz = z.zy;
    vec3 dv = z - cx;
    float l2 = dot(dv, dv);
    if (l2 >= R2) break;
    float k = R2 / l2;
    z = cx + dv * k;
    sc *= k;
    it += 1.0;
    trap = min(trap, vec4(abs(z), dot(z, z)));
  }
  it /= float(uIter);
  float R = sqrt(R2);
  float fx = abs(length(z - vec3(D, 0.0, 0.0)) - R);
  float fy = abs(length(z - vec3(0.0, D, 0.0)) - R);
  float fz = abs(length(z - vec3(0.0, 0.0, D)) - R);
  float d = min(length(vec2(fx, fy)) - uP[2], length(vec3(fx, fy, fz)) - uP[3]);
  return max(d / sc, length(p) - uP[6]);
}`
    },
    // ---------- nature: growth and branching ----------
    {
      id: 'tree', name: 'Tree', cat: 'nature',
      blurb: 'A trunk that splits, turns and thins. Wide angles open the canopy, narrow ones give a poplar, and droop bends the branches under their own weight.',
      size: 1.5, step: 0.35, iter: { min: 3, max: 10, def: 7 }, camera: { dist: 5.6, pitch: 10, yaw: 25, ty: 1.7 },
      params: [
        P('shrink', 'Shrink', 0.45, 0.88, 0.002, 0.68, { calm: [0.6, 0.78], hint: 'How much smaller each generation is. Near 0.85 the tree hardly stops.' }),
        P('angle', 'Branch angle', 0, 85, 0.25, 32, { unit: '°', calm: [18, 48], hint: 'How far a branch leans off its parent.' }),
        P('twist', 'Twist', -180, 180, 0.5, 72, { unit: '°', calm: [40, 110], hint: 'Turn around the parent between generations, so the branches do not stack into a plane.' }),
        P('folds', 'Branches', 2, 8, 1, 4, { calm: [3, 5], hint: 'Branches at each node. They come from a fold, so more of them costs nothing.' }),
        P('len', 'Segment', 0.4, 2, 0.005, 1, { calm: [0.8, 1.3], hint: 'Length of each piece of branch.' }),
        P('rad', 'Thickness', 0.02, 0.4, 0.002, 0.11, { calm: [0.06, 0.18] }),
        P('taper', 'Taper', 0.5, 1.2, 0.005, 0.86, { calm: [0.75, 1], hint: 'Extra thinning each generation, on top of the shrink.' }),
        P('droop', 'Droop', -60, 60, 0.25, 8, { unit: '°', calm: [-15, 25], hint: 'Bend towards the ground, or towards the sky if negative. It accumulates outwards.' })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.taper, rad(v.droop)] }),
      glsl: BRANCH_GLSL('1.0', 'uP[6]', 'uP[7]', '0.0', '0.0')
    },
    {
      id: 'dendrite', name: 'Dendrite', cat: 'nature',
      blurb: 'The crystal kind: manganese in agate, frost on a window, copper out of solution. Near-right angles, no twist and almost no taper, so the side shoots stay as thick as what they grew from.',
      size: 1.5, step: 0.35, iter: { min: 3, max: 10, def: 7 }, camera: { dist: 6.2, pitch: 12, yaw: 40, ty: 1.9 },
      params: [
        P('shrink', 'Shrink', 0.45, 0.92, 0.002, 0.78, { calm: [0.68, 0.86] }),
        P('angle', 'Branch angle', 0, 85, 0.25, 64, { unit: '°', calm: [50, 78], hint: 'Crystal dendrites branch near a right angle, following the lattice they grow in.' }),
        P('twist', 'Twist', -180, 180, 0.5, 0, { unit: '°', calm: [-20, 20], hint: 'Zero keeps every generation in one plane, which is what makes it read as a crystal rather than a plant.' }),
        P('folds', 'Branches', 2, 8, 1, 4, { calm: [3, 6] }),
        P('len', 'Segment', 0.4, 2, 0.005, 1.15, { calm: [0.9, 1.4] }),
        P('rad', 'Thickness', 0.02, 0.4, 0.002, 0.06, { calm: [0.03, 0.1] }),
        P('taper', 'Taper', 0.5, 1.2, 0.005, 1, { calm: [0.92, 1.1] }),
        P('droop', 'Droop', -60, 60, 0.25, 0, { unit: '°', calm: [-10, 10] })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.taper, rad(v.droop)] }),
      glsl: BRANCH_GLSL('1.0', 'uP[6]', 'uP[7]', '0.0', '0.0')
    },
    {
      id: 'neuron', name: 'Nerve cell', cat: 'nature',
      blurb: 'A cell body with one long axon leaving it and a dendritic arbor above. Thin fibres, many generations, wide angles: fly into the arbor and it closes over you.',
      size: 1.6, step: 0.35, iter: { min: 4, max: 10, def: 7 }, camera: { dist: 6.4, pitch: 6, yaw: 30, ty: 0.9 },
      params: [
        P('shrink', 'Shrink', 0.45, 0.92, 0.002, 0.8, { calm: [0.72, 0.87], hint: 'High: a real arbor barely narrows between one branch point and the next.' }),
        P('angle', 'Branch angle', 0, 85, 0.25, 44, { unit: '°', calm: [30, 60] }),
        P('twist', 'Twist', -180, 180, 0.5, 96, { unit: '°', calm: [60, 130] }),
        P('folds', 'Branches', 2, 8, 1, 3, { calm: [2, 4], hint: 'Two or three. Neurons mostly split in two.' }),
        P('len', 'Segment', 0.4, 2, 0.005, 0.95, { calm: [0.8, 1.2] }),
        P('rad', 'Thickness', 0.01, 0.2, 0.001, 0.028, { calm: [0.015, 0.05] }),
        P('soma', 'Cell body', 0, 0.6, 0.005, 0.26, { group: 'Cell', calm: [0.15, 0.4], hint: 'The sphere everything grows out of. Zero removes it.' }),
        P('axon', 'Axon', 0, 6, 0.01, 2.6, { group: 'Cell', calm: [1.5, 4], hint: 'One long unbranched fibre leaving the cell body downwards.' })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.soma, v.axon] }),
      glsl: BRANCH_GLSL('1.0', '0.95', '0.0', 'uP[6]', 'uP[7]')
    },
    {
      id: 'root', name: 'Root system', cat: 'nature',
      blurb: 'The same growth turned downwards and crowded: wide angles, heavy gravity, little twist, so it tangles into a mat instead of opening out.',
      size: 1.5, step: 0.35, iter: { min: 3, max: 10, def: 7 }, camera: { dist: 5.4, pitch: -8, yaw: 52, ty: -1.5 },
      params: [
        P('shrink', 'Shrink', 0.45, 0.9, 0.002, 0.72, { calm: [0.62, 0.82] }),
        P('angle', 'Branch angle', 0, 85, 0.25, 54, { unit: '°', calm: [38, 72] }),
        P('twist', 'Twist', -180, 180, 0.5, 38, { unit: '°', calm: [10, 70] }),
        P('folds', 'Branches', 2, 8, 1, 5, { calm: [4, 7] }),
        P('len', 'Segment', 0.4, 2, 0.005, 0.9, { calm: [0.7, 1.1] }),
        P('rad', 'Thickness', 0.02, 0.4, 0.002, 0.075, { calm: [0.04, 0.12] }),
        P('taper', 'Taper', 0.5, 1.2, 0.005, 0.92, { calm: [0.82, 1] }),
        P('droop', 'Gravity', -60, 60, 0.25, 30, { unit: '°', calm: [18, 50], hint: 'Pulls the growth further down. This is what makes it a root and not an upside-down tree.' })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.taper, rad(v.droop)] }),
      glsl: BRANCH_GLSL('-1.0', 'uP[6]', 'uP[7]', '0.0', '0.0')
    },
    {
      id: 'mycelium', name: 'Mycelium', cat: 'nature', unbounded: true,
      blurb: 'Hyphae: threads so fine and so many that the volume hazes over. Barely shrinks, barely tapers, branches at every chance. Meant to be flown through slowly.',
      size: 1.8, step: 0.35, iter: { min: 4, max: 10, def: 7 }, camera: { dist: 12.0, pitch: 8, yaw: 20, ty: 1.4 },
      params: [
        P('shrink', 'Shrink', 0.55, 0.95, 0.002, 0.87, { calm: [0.8, 0.92], hint: 'Very high: a hypha is much the same width however far it has run.' }),
        P('angle', 'Branch angle', 0, 85, 0.25, 36, { unit: '°', calm: [22, 55] }),
        P('twist', 'Twist', -180, 180, 0.5, 118, { unit: '°', calm: [80, 150], hint: 'A large turn fills space instead of making a flat fan.' }),
        P('folds', 'Branches', 2, 8, 1, 6, { calm: [4, 8] }),
        P('len', 'Segment', 0.4, 2, 0.005, 1.25, { calm: [1, 1.6] }),
        P('rad', 'Thickness', 0.005, 0.1, 0.001, 0.016, { calm: [0.008, 0.035] }),
        P('taper', 'Taper', 0.6, 1.2, 0.005, 1.02, { calm: [0.95, 1.1] }),
        P('droop', 'Drift', -60, 60, 0.25, -4, { unit: '°', calm: [-20, 20] })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.taper, rad(v.droop)] }),
      glsl: BRANCH_GLSL('1.0', 'uP[6]', 'uP[7]', '0.0', '0.0')
    },
    {
      id: 'coral', name: 'Coral', cat: 'nature',
      blurb: 'A colony rather than a plant: short fat lobes, many of them at each node, branching wide and barely thinning. Built on the same spine as the tree, because a coral head is a branching colony - the look comes from blunt, heavy segments instead of slender ones.',
      size: 1.5, step: 0.35, iter: { min: 3, max: 10, def: 6 }, camera: { dist: 4.6, pitch: 14, yaw: 44, ty: 0.3 },
      params: [
        P('shrink', 'Shrink', 0.45, 0.92, 0.002, 0.74, { calm: [0.65, 0.84], hint: 'Kept high so the colony stays chunky all the way out instead of fading into twigs.' }),
        P('angle', 'Branch angle', 0, 85, 0.25, 52, { unit: '°', calm: [38, 68], hint: 'Wide, so the lobes crowd outwards into a head rather than reaching up.' }),
        P('twist', 'Twist', -180, 180, 0.5, 34, { unit: '°', calm: [10, 70] }),
        P('folds', 'Branches', 2, 8, 1, 6, { calm: [5, 8], hint: 'A coral head puts out many lobes at once; this is what separates it from the tree.' }),
        P('len', 'Segment', 0.4, 2, 0.005, 0.62, { calm: [0.45, 0.9], hint: 'Short segments, so each lobe reads as a lump rather than a branch.' }),
        P('rad', 'Thickness', 0.02, 0.4, 0.002, 0.2, { calm: [0.13, 0.3] }),
        P('taper', 'Taper', 0.5, 1.2, 0.005, 0.97, { calm: [0.9, 1.08], hint: 'Near one: the tips stay nearly as fat as the base.' }),
        P('droop', 'Droop', -60, 60, 0.25, -14, { unit: '°', calm: [-35, 5], hint: 'Negative curls the lobes upwards, the way a head grows towards the light.' })
      ],
      pack: (v) => ({ p: [v.shrink, rad(v.angle), rad(v.twist), v.folds, v.len, v.rad, v.taper, rad(v.droop)] }),
      glsl: BRANCH_GLSL('1.0', 'uP[6]', 'uP[7]', '0.0', '0.0')
    },
    // ---------- architecture ----------
    {
      id: 'vaulted', name: 'Vaulted box', cat: 'arch',
      blurb: 'Mandelbox whose sphere fold is pulled towards a cylinder: barrel vaults, arcades and naves instead of round chambers.',
      size: 3.0, step: 0.8, iter: { min: 2, max: 24, def: 12 }, camera: { dist: 7.5, pitch: 18, yaw: 32 },
      params: [
        P('scale', 'Scale', -3, 3, 0.005, -1.8, { calm: [-2.1, -1.55] }),
        P('minR', 'Min radius', 0.05, 1, 0.005, 0.45, { calm: [0.3, 0.6] }),
        P('fold', 'Fold limit', 0.3, 2, 0.005, 1.0, { calm: [0.85, 1.15] }),
        P('foldY', 'Height fold', 0.3, 2, 0.005, 1.0, { calm: [0.85, 1.15], hint: 'Fold limit on the vertical axis: lower = flatter storeys.' }),
        P('vault', 'Vault', 0, 1, 0.005, 0.8, { calm: [0.6, 1], hint: '0 = round chambers (plain Mandelbox), 1 = full barrel vaults running along Z.' }),
        ...rot('rot', 'Rotation', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.scale, v.minR, v.fold, v.foldY, v.vault, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float dr = 1.0;
  float s = uP[0];
  float mr2 = uP[1] * uP[1];
  float fl = uP[2], fy = uP[3], vb = uP[4];
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z.xz = clamp(z.xz, -fl, fl) * 2.0 - z.xz;
    z.y = clamp(z.y, -fy, fy) * 2.0 - z.y;
    float r2 = mix(dot(z, z), dot(z.xy, z.xy), vb);
    if (r2 < mr2) { float k = 1.0 / mr2; z *= k; dr *= k; }
    else if (r2 < 1.0) { float k = 1.0 / r2; z *= k; dr *= k; }
    z = uRotA * z;
    z = z * s + p;
    dr = dr * abs(s) + 1.0;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    it += 1.0;
    if (dot(z, z) > 1e4) break;
  }
  it /= float(uIter);
  return length(z) / abs(dr);
}`
    },
    {
      id: 'ziggurat', name: 'Ziggurat', cat: 'arch',
      blurb: 'Four-way folded plan with stepped pyramids as the building block: terraces, stairways and temple cities at every scale.',
      size: 1.5, step: 0.8, iter: { min: 1, max: 8, def: 4 }, camera: { dist: 3.6, pitch: 28, yaw: 35, ty: 0.35 },
      params: [
        P('scale', 'Scale', 2, 4, 0.005, 3, { calm: [2.7, 3.3] }),
        P('spread', 'Spread', 0, 2, 0.005, 0.95, { calm: [0.85, 1.15], hint: 'How far the copies sit from the centre in plan.' }),
        P('rise', 'Rise', -1, 1, 0.005, 0.25, { calm: [0.1, 0.4], hint: 'Lifts each smaller generation: they climb onto the terraces of the one below.' }),
        P('tiers', 'Tiers', 1, 6, 1, 4, { hint: 'Steps per pyramid.' }),
        P('steep', 'Steepness', 0.2, 2, 0.005, 0.7, { calm: [0.5, 0.9] }),
        P('rotY', 'Twist', -45, 45, 0.5, 0, { unit: '°', calm: [-10, 10], hint: 'Turn per generation about the vertical axis.' })
      ],
      pack: (v) => ({ p: [v.scale, v.spread, v.rise, Math.round(v.tiers), v.steep, 0, 0, 0], rotA: [0, v.rotY, 0] }),
      glsl: `
float zigBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  float sp = uP[1], rise = uP[2];
  int tiers = int(uP[3] + 0.5);
  float steep = uP[4];
  float dr = 1.0;
  float th = steep / float(tiers);
  float d = 1e9;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z.xz = abs(z.xz);
    if (z.x < z.z) z.xz = z.zx;
    // this generation's stepped pyramid, standing on y = 0
    float pd = 1e9;
    for (int k = 0; k < 6; k++) {
      if (k >= tiers) break;
      float w = 1.0 - float(k) / float(tiers) * 0.85;
      pd = min(pd, zigBox(z - vec3(0.0, th * (float(k) + 0.5), 0.0), vec3(w, 0.5 * th, w)));
    }
    if (pd / dr < d) { d = pd / dr; it = float(i) / float(uIter); }
    z = uRotA * z;
    z.xz = z.xz * s - vec2(sp) * (s - 1.0);
    z.y = z.y * s - rise * (s - 1.0);
    dr *= s;
    trap = min(trap, vec4(abs(z), dot(z, z)));
  }
  return d;
}`
    },
    {
      id: 'skyline', name: 'Skyline', cat: 'arch', unbounded: true,
      blurb: 'An endless city of set-back towers on a ground plane. Not a fractal: the towers are procedural, built to fly between.',
      size: 2.0, step: 0.8, iter: { min: 1, max: 5, def: 3 }, camera: { dist: 7.0, pitch: 24, yaw: 30, ty: 1.2 },
      params: [
        P('cell', 'Block size', 0.3, 3, 0.005, 1, { calm: [0.8, 1.2] }),
        P('height', 'Height', 0.1, 6, 0.005, 1.8, { calm: [1.2, 2.4] }),
        P('vary', 'Height variety', 0, 1, 0.005, 0.75, { calm: [0.5, 0.9] }),
        P('density', 'Density', 0, 1, 0.005, 0.8, { calm: [0.6, 1], hint: 'Share of blocks that carry a tower.' }),
        P('width', 'Tower width', 0.15, 0.42, 0.002, 0.32, { calm: [0.26, 0.38] }),
        P('setback', 'Setback', 0, 0.8, 0.005, 0.25, { calm: [0.15, 0.35], hint: 'How much each upper tier steps in. Iterations = tiers.' }),
        P('seed', 'Seed', 0, 100, 1, 7)
      ],
      pack: (v) => ({ p: [v.cell, v.height, v.vary, v.density, v.width, v.setback, v.seed, 0] }),
      glsl: `
float skyHash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float skyBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
// The tower standing in block id, seen from p. Returns distance; lv = which tier, hv = the block's hash.
float skyTower(vec3 p, vec2 id, out float lv, out float hv) {
  float cell = uP[0];
  vec2 q = p.xz - (id + 0.5) * cell;
  vec2 hid = id + uP[6] * 17.0;
  float h1 = skyHash(hid), h2 = skyHash(hid + 31.7), h3 = skyHash(hid + 71.3);
  lv = 0.0; hv = h1;
  if (h2 >= uP[3]) return 1e9;
  float H = uP[1] * (1.0 - uP[2] + uP[2] * h1 * h1 * 1.6);
  float w = cell * uP[4] * (0.85 + 0.3 * h3);
  float wz = min(w * (0.75 + 0.5 * h3), 0.45 * cell);
  w = min(w, 0.45 * cell);
  float d = 1e9, y0 = 0.0;
  int tiers = uIter;
  for (int k = 0; k < 5; k++) {
    if (k >= tiers) break;
    float th = (k == tiers - 1) ? max(H - y0, 0.01) : H * 0.55 * pow(0.6, float(k));
    float sh = pow(1.0 - uP[5], float(k));
    float b = skyBox(vec3(q.x, p.y - y0 - 0.5 * th, q.y), vec3(w * sh, 0.5 * th, wz * sh));
    if (b < d) { d = b; lv = float(k + 1) / float(tiers); }
    y0 += th;
    if (y0 >= H) break;
  }
  return d;
}
float fde(vec3 p, out vec4 trap, out float it) {
  float cell = uP[0];
  vec2 id = floor(p.xz / cell);
  vec2 q = p.xz - (id + 0.5) * cell;
  float d = p.y;
  it = 0.0;
  float hc = 0.0;
  // this block and its eight neighbours: towers never reach past their own block, so anything
  // further away is at least the distance to the edge of this 3 x 3 patch
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    float lv, hv;
    float t = skyTower(p, id + vec2(i, j), lv, hv);
    if (t < d) { d = t; it = lv; hc = hv; }
  }
  vec2 edge = 1.5 * cell - abs(q);
  float bnd = min(edge.x, edge.y) + 0.05 * cell;
  trap = vec4(abs(q.x), abs(p.y), abs(q.y), hc * 0.8 + 0.2 * it);
  return min(d, bnd);
}`
    },
    // ---------- machines ----------
    {
      id: 'turbine', name: 'Turbine', cat: 'machine',
      blurb: 'Stacked rotor stages on a shaft, each a ring of pitched blades, shrinking along the axis like a jet engine core. Procedural, not a fractal.',
      size: 1.6, step: 0.7, iter: { min: 1, max: 12, def: 6 }, camera: { dist: 3.4, pitch: 30, yaw: 35, ty: 0.6 },
      params: [
        P('blades', 'Blades', 2, 40, 1, 18, { hint: 'Blades per stage. Iterations = stages.' }),
        P('radius', 'Radius', 0.3, 2, 0.005, 1, { calm: [0.8, 1.2] }),
        P('taper', 'Taper', 0.5, 1, 0.002, 0.86, { calm: [0.8, 0.92], hint: 'Each stage is this much smaller than the last.' }),
        P('gap', 'Stage gap', 0.05, 0.6, 0.002, 0.22, { calm: [0.15, 0.3] }),
        P('pitch', 'Blade pitch', 0, 80, 0.5, 35, { unit: '°', calm: [20, 50] }),
        P('chord', 'Blade width', 0.02, 0.4, 0.002, 0.11, { calm: [0.08, 0.15] }),
        P('hub', 'Shaft', 0.02, 0.6, 0.002, 0.2, { calm: [0.15, 0.3] }),
        P('spin', 'Spin', -180, 180, 0.5, 0, { unit: '°', hint: 'Turns the rotors (alternate stages counter-rotate). Animate it.' })
      ],
      pack: (v) => ({ p: [Math.round(v.blades), v.radius, v.taper, v.gap, rad(v.pitch), v.chord, v.hub, rad(v.spin)] }),
      glsl: `
float turBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float fde(vec3 p, out vec4 trap, out float it) {
  float n = max(uP[0], 2.0), sec = 6.2831853 / n;
  float R = uP[1], tp = uP[2], gap = uP[3], pitch = uP[4], chord = uP[5];
  int st = uIter;
  float len = gap * float(st);
  // shaft along y, from the first stage to the last
  float d = max(length(p.xz) - uP[6], abs(p.y - 0.5 * len) - 0.5 * len - 0.15);
  trap = vec4(1e9);
  it = 0.0;
  float r = R;
  for (int k = 0; k < MAX_ITER; k++) {
    if (k >= st) break;
    float y = (float(k) + 0.5) * gap;
    vec3 q = p - vec3(0.0, y, 0.0);
    float a = atan(q.z, q.x) + uP[7] * (mod(float(k), 2.0) * 2.0 - 1.0);
    float ai = floor(a / sec + 0.5);
    a -= ai * sec;
    float rr = length(q.xz);
    vec3 b = vec3(rr * cos(a), q.y, rr * sin(a));
    // pitch the blade about its own radial axis
    float cp = cos(pitch), sp = sin(pitch);
    b.yz = mat2(cp, -sp, sp, cp) * b.yz;
    float bl = turBox(b - vec3(0.5 * (r + uP[6]), 0.0, 0.0), vec3(0.5 * (r - uP[6]), 0.012 + 0.04 * r, chord * r));
    // a thin ring holding the blade tips
    float ring = length(vec2(rr - r - 0.03, q.y)) - 0.025 * r;
    float sd = min(bl, ring) * 0.9;
    if (sd < d) { d = sd; it = float(k) / float(max(st - 1, 1)); }
    trap = min(trap, vec4(abs(b), rr * rr / (r * r)));
    r *= tp;
  }
  return d;
}`
    },
    {
      id: 'greeble', name: 'Greeble hull', cat: 'machine',
      blurb: 'Folded panels: every generation adds a plate, so plates carry plates. Hulls, vents and machine casing; seams cut grooves.',
      size: 1.8, step: 0.8, iter: { min: 1, max: 12, def: 6 }, camera: { dist: 3.4, pitch: 24, yaw: 35 },
      params: [
        P('scale', 'Scale', 1.5, 3.5, 0.005, 2.3, { calm: [2.1, 2.5] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1, { group: 'Offset' }),
        P('offY', 'Offset Y', 0, 2, 0.005, 0.7, { group: 'Offset' }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 0.45, { group: 'Offset' }),
        P('plate', 'Plate thickness', 0.05, 0.8, 0.002, 0.22, { calm: [0.15, 0.3] }),
        P('inset', 'Panel seams', 0, 0.1, 0.001, 0.03, { calm: [0.015, 0.045], hint: 'Depth of the grooves between plates.' }),
        ...rot('rot', 'Rotation', [0, 0, 6])
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, v.plate, v.inset, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float grbBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float dr = 1.0;
  float d = 1e9;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.y < z.z) z.yz = z.zy;
    if (z.x < z.y) z.xy = z.yx;
    z = uRotA * z;
    // this generation's plate, lying on the y face of the folded cell
    vec3 pq = z - vec3(0.0, 1.0 - uP[4], 0.0);
    float pl = grbBox(pq, vec3(1.0, uP[4], 1.0));
    vec2 g = abs(fract(pq.xz * 2.0) - 0.5);
    pl += uP[5] * smoothstep(0.06, 0.0, min(g.x, g.y));
    if (pl / dr < d) { d = pl / dr; it = float(i) / float(uIter); }
    z = z * s - off * (s - 1.0);
    dr *= s;
    trap = min(trap, vec4(abs(z), dot(z, z)));
  }
  return d;
}`
    },
    {
      id: 'pipeworks', name: 'Pipeworks', cat: 'machine',
      blurb: 'Every generation runs pipes along the three axes and branches where they end: manifolds, junctions and refinery tangles.',
      size: 1.8, step: 0.8, iter: { min: 1, max: 10, def: 4 }, camera: { dist: 3.2, pitch: 24, yaw: 32 },
      params: [
        P('scale', 'Scale', 1.5, 4, 0.005, 3, { calm: [2.7, 3.3] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1.5, { group: 'Offset', hint: '1.5 at scale 3 puts each smaller cross exactly on a pipe end.' }),
        P('offY', 'Offset Y', 0, 2, 0.005, 0, { group: 'Offset' }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 0, { group: 'Offset' }),
        P('pipe', 'Pipe radius', 0.02, 0.5, 0.002, 0.09, { calm: [0.06, 0.13] }),
        P('joint', 'Joint size', 0, 1, 0.005, 0.17, { calm: [0.18, 0.3], hint: 'Radius of the flanged junction at each pipe end.' }),
        ...rot('rot', 'Rotation', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, v.pipe, v.joint, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float L = 1.0;
  float dr = 1.0;
  float d = 1e9;
  trap = vec4(abs(z), dot(z, z));
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    z = abs(z);
    if (z.x < z.y) z.xy = z.yx;
    if (z.x < z.z) z.xz = z.zx;
    if (z.y < z.z) z.yz = z.zy;
    z = uRotA * z;
    // pipe from the centre out along X, with a flanged joint at its end
    float pipe = max(length(z.yz) - uP[4], z.x - L);
    vec2 fq = vec2(length(z.yz) - uP[5], abs(z.x - L) - 0.35 * uP[5]);
    float flange = min(max(fq.x, fq.y), 0.0) + length(max(fq, 0.0));
    float sd = min(pipe, flange);
    if (sd / dr < d) { d = sd / dr; it = float(i) / float(uIter); }
    z = z * s - off * (s - 1.0);
    dr *= s;
    trap = min(trap, vec4(abs(z), dot(z, z)));
  }
  return d;
}`
    },
    {
      id: 'pistons', name: 'Piston field', cat: 'machine', unbounded: true,
      blurb: 'An endless deck of telescoping pistons. Phase pumps them (route it to the kick); Wave sets how the motion travels.',
      size: 2.0, step: 0.7, iter: { min: 1, max: 4, def: 3 }, camera: { dist: 3.5, pitch: 22, yaw: 35, ty: 0.4 },
      params: [
        P('cell', 'Spacing', 0.3, 2, 0.005, 0.7, { calm: [0.6, 0.8] }),
        P('radius', 'Radius', 0.05, 0.48, 0.002, 0.22, { calm: [0.18, 0.3], hint: 'Share of the spacing. Iterations = telescope stages.' }),
        P('base', 'Rest height', 0, 3, 0.005, 0.8, { calm: [0.5, 1.1] }),
        P('stroke', 'Stroke', 0, 2, 0.005, 0.6, { calm: [0.3, 0.8] }),
        P('phase', 'Phase', 0, 1, 0.001, 0, { calm: [0, 1], hint: 'Where the pistons are in their cycle. Animate it (a ramp or a beat route).' }),
        P('wave', 'Wave', 0, 3, 0.005, 1, { calm: [0.5, 1.5], hint: 'Phase difference between neighbours: 0 = all together, higher = a travelling wave.' }),
        P('cap', 'Cap', 0, 1, 0.005, 0.5, { calm: [0.3, 0.7], hint: 'Size of the head on each rod.' })
      ],
      pack: (v) => ({ p: [v.cell, v.radius, v.base, v.stroke, v.phase, v.wave, v.cap, 0] }),
      glsl: `
float pisCyl(vec3 p, float r, float y0, float y1) {
  vec2 d = vec2(length(p.xz) - r, abs(p.y - 0.5 * (y0 + y1)) - 0.5 * (y1 - y0));
  return min(max(d.x, d.y), 0.0) + length(max(d, 0.0));
}
float fde(vec3 p, out vec4 trap, out float it) {
  float cell = uP[0];
  vec2 id = floor(p.xz / cell);
  vec3 q = vec3(p.x - (id.x + 0.5) * cell, p.y, p.z - (id.y + 0.5) * cell);
  float r0 = uP[1] * cell;
  float ph = 6.2831853 * (uP[4] + uP[5] * 0.11 * (id.x * 0.7 + id.y * 1.3));
  float H = max(uP[2] + uP[3] * (0.5 + 0.5 * sin(ph)), 0.02);
  // deck with a collar round every rod
  float d = max(p.y, -(length(q.xz) - r0 * 1.15) + 0.0);
  d = min(d, pisCyl(q, r0 * 1.35, -0.2, 0.05));
  int st = uIter;
  float seg = H / float(st);
  it = 0.0;
  for (int k = 0; k < 4; k++) {
    if (k >= st) break;
    float rr = r0 * (1.0 - 0.18 * float(k));
    float c = pisCyl(q, rr, float(k) * seg - 0.01, float(k + 1) * seg);
    if (c < d) { d = c; it = float(k + 1) / float(st); }
  }
  float capR = r0 * (0.9 + uP[6] * 0.9);
  float cap = pisCyl(q, capR, H, H + 0.12 * cell * (0.5 + uP[6]));
  if (cap < d) { d = cap; it = 1.0; }
  trap = vec4(abs(q.x), abs(q.y - H), abs(q.z), 0.5 + 0.5 * sin(ph));
  vec2 edge = 0.5 * cell - abs(q.xz);
  float bnd = max(min(edge.x, edge.y), 0.0) + 0.02 * cell;
  return min(d, bnd);
}`
    },
    {
      id: 'clockwork', name: 'Clockwork', cat: 'machine',
      blurb: 'Gears carrying rings of smaller gears that mesh with them. Each ring turns the other way at its gear ratio, so animating Spin runs the whole train.',
      size: 1.8, step: 0.6, iter: { min: 1, max: 6, def: 4 }, camera: { dist: 3.4, pitch: 50, yaw: 20 },
      params: [
        P('teeth', 'Teeth', 6, 48, 1, 24, { hint: 'Teeth on the big gear; smaller gears get proportionally fewer.' }),
        P('ratio', 'Ratio', 1.8, 4, 0.005, 2.6, { calm: [2.3, 3], hint: 'How much smaller each ring of gears is. Iterations = rings.' }),
        P('around', 'Gears per ring', 2, 8, 1, 4),
        P('tooth', 'Tooth depth', 0.02, 0.25, 0.002, 0.09, { calm: [0.07, 0.12] }),
        P('thick', 'Thickness', 0.03, 0.5, 0.002, 0.12, { calm: [0.08, 0.16] }),
        P('lift', 'Stack', -0.5, 0.5, 0.002, 0.14, { calm: [0.08, 0.2], hint: 'Raises each ring above its parent.' }),
        P('windows', 'Windows', 0, 1, 0.005, 0.6, { calm: [0.4, 0.8], hint: 'Size of the cut-outs between the spokes.' }),
        P('spin', 'Spin', -180, 180, 0.5, 0, { unit: '°', hint: 'Turns the big gear; the others follow at their ratios. Animate it.' }),
        ...rot('rot', 'Tilt', [0, 0, 0])
      ],
      pack: (v) => ({ p: [Math.round(v.teeth), v.ratio, Math.round(v.around), v.tooth, v.thick, v.lift, v.windows, rad(v.spin)], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float teeth = uP[0], s = uP[1], m = max(uP[2], 2.0), td = uP[3], th = uP[4], lift = uP[5], win = uP[6];
  float spin = uP[7];
  float dr = 1.0;
  float d = 1e9;
  float R = 1.0;
  float dir = 1.0, speed = 1.0;
  trap = vec4(1e9);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float a = atan(z.z, z.x) + spin * dir * speed;
    float r = length(z.xz);
    // tooth profile: a softened square wave round the rim
    float n = max(floor(teeth / pow(s, float(i)) + 0.5), 6.0);
    float tw = clamp(cos(a * n) * 2.5, -1.0, 1.0);
    float rim = r - (R - td + td * (0.5 + 0.5 * tw));
    // spokes and windows: cut sectors out of the web between hub and rim
    float sec = 6.2831853 / 5.0;
    float aw = abs(mod(a + 0.5 * sec, sec) - 0.5 * sec);
    float hole = max(max(0.3 * R - r, r - (0.3 + 0.42 * win) * R), 0.09 * R - aw * r);
    float web = (win > 0.01) ? max(rim, -hole) : rim;
    float g = max(max(web, 0.05 * R - r) * 0.6, abs(z.y) - th);
    g = min(g, max(r - 0.09 * R, abs(z.y) - th * 1.8)); // the axle
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z.x), abs(z.y), abs(z.z), r * r));
    // children: m gears round the rim, meshing with it, one ratio smaller, turning the other way
    float cs = 6.2831853 / m;
    float ca = atan(z.z, z.x);
    ca = mod(ca + 0.5 * cs, cs) - 0.5 * cs;
    z.xz = r * vec2(cos(ca), sin(ca));
    z -= vec3(R + R / s - td, lift, 0.0);
    z = uRotA * z;
    z *= s;
    dr *= s;
    dir = -dir;
    speed *= s;
  }
  return d;
}`
    },
    {
      id: 'truss', name: 'Truss', cat: 'machine',
      blurb: 'Girder frames with diagonal braces, each holding smaller frames at its corners: cranes, scaffolding, space-station trusses.',
      size: 1.6, step: 0.8, iter: { min: 1, max: 7, def: 4 }, camera: { dist: 6.5, pitch: 24, yaw: 38 },
      params: [
        P('scale', 'Scale', 1.8, 4, 0.005, 2.6, { calm: [2.3, 3] }),
        P('offX', 'Offset X', 0, 2, 0.005, 1, { group: 'Offset' }),
        P('offY', 'Offset Y', 0, 2, 0.005, 1, { group: 'Offset' }),
        P('offZ', 'Offset Z', 0, 2, 0.005, 0.4, { group: 'Offset' }),
        P('beam', 'Beam', 0.01, 0.2, 0.001, 0.05, { calm: [0.035, 0.07], hint: 'Thickness of the girders.' }),
        P('brace', 'Braces', 0, 1, 0.005, 1, { hint: 'Diagonal bracing across the faces (0 = open frames).' }),
        P('stretch', 'Stretch', 0.4, 3, 0.005, 1.4, { calm: [1, 1.8], hint: 'Length of the frames along X: long girders or cubes.' }),
        ...rot('rot', 'Rotation', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, v.beam, v.brace, v.stretch, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
      glsl: `
float trsFrame(vec3 p, vec3 b, float e) {
  p = abs(p) - b;
  vec3 q = abs(p + e) - e;
  return min(min(
    length(max(vec3(p.x, q.y, q.z), 0.0)) + min(max(p.x, max(q.y, q.z)), 0.0),
    length(max(vec3(q.x, p.y, q.z), 0.0)) + min(max(q.x, max(p.y, q.z)), 0.0)),
    length(max(vec3(q.x, q.y, p.z), 0.0)) + min(max(q.x, max(q.y, p.z)), 0.0));
}
float trsRod(vec3 p, vec3 a, vec3 b, float r) {
  vec3 pa = p - a, ba = b - a;
  float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
  return length(pa - ba * h) - r;
}
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0];
  vec3 off = vec3(uP[1], uP[2], uP[3]);
  float e = uP[4], L = uP[6];
  float dr = 1.0;
  float d = 1e9;
  trap = vec4(1e9);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    vec3 b = vec3(L, 0.5, 0.5);
    float fr = trsFrame(z, b, e);
    if (uP[5] > 0.0) {
      // one diagonal per face, mirrored onto all faces by the symmetry of abs()
      vec3 q = abs(z);
      float br = min(min(
        trsRod(q, vec3(-b.x, -b.y, b.z), vec3(b.x, b.y, b.z), e * 0.7 * uP[5]),
        trsRod(q, vec3(-b.x, b.y, -b.z), vec3(b.x, b.y, b.z), e * 0.7 * uP[5])),
        trsRod(q, vec3(b.x, -b.y, -b.z), vec3(b.x, b.y, b.z), e * 0.7 * uP[5]));
      fr = min(fr, br);
    }
    if (fr / dr < d) { d = fr / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), dot(z, z)));
    z = abs(z);
    if (z.y < z.z) z.yz = z.zy;
    z = uRotA * z;
    z = z * s - off * (s - 1.0) * vec3(L, 0.5, 0.5) * 2.0;
    dr *= s;
  }
  return d;
}`
    },
    {
      id: 'reactor', name: 'Reactor', cat: 'machine',
      blurb: 'Finned rings on spokes, each carrying smaller rings tilted on their own axes: gyroscopes, reactor cores, ring stations.',
      size: 1.6, step: 0.7, iter: { min: 1, max: 6, def: 4 }, camera: { dist: 2.9, pitch: 32, yaw: 30 },
      params: [
        P('ratio', 'Ratio', 1.8, 4, 0.005, 2.7, { calm: [2.4, 3], hint: 'How much smaller each generation of rings is. Iterations = generations.' }),
        P('around', 'Rings per ring', 2, 8, 1, 4),
        P('spokes', 'Spokes', 0, 12, 1, 6),
        P('fins', 'Fins', 0, 96, 1, 48, { hint: 'Cooling fins round each ring (0 = smooth).' }),
        P('width', 'Ring width', 0.03, 0.4, 0.002, 0.12, { calm: [0.09, 0.16] }),
        P('depth', 'Ring depth', 0.02, 0.5, 0.002, 0.18, { calm: [0.12, 0.24] }),
        P('tilt', 'Tilt', 0, 90, 0.5, 70, { unit: '°', calm: [50, 85], hint: 'How far each child ring stands up out of its parent ring\'s plane.' }),
        P('spin', 'Spin', -180, 180, 0.5, 0, { unit: '°', hint: 'Turns every ring about its own axis. Animate it.' })
      ],
      pack: (v) => ({ p: [v.ratio, Math.round(v.around), Math.round(v.spokes), Math.round(v.fins), v.width, v.depth, rad(v.tilt), rad(v.spin)] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0], m = max(uP[1], 2.0), sp = uP[2], fins = uP[3], w = uP[4], dp = uP[5], tilt = uP[6], spin = uP[7];
  float dr = 1.0;
  float d = 1e9;
  trap = vec4(1e9);
  it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float a = atan(z.z, z.x) + spin;
    float r = length(z.xz);
    // ring with a rectangular section, fins cut across it
    vec2 q = abs(vec2(r - 1.0, z.y)) - vec2(w, dp);
    float ring = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
    if (fins > 0.5) {
      float fa = abs(mod(a * fins / 6.2831853 + 0.5, 1.0) - 0.5) * 6.2831853 / fins * r;
      vec2 fq = abs(vec2(r - 1.0, z.y)) - vec2(w * 1.8, dp * 0.85);
      float fin = max(length(max(fq, 0.0)) + min(max(fq.x, fq.y), 0.0), fa - 0.012);
      ring = min(ring, fin * 0.8);
    }
    float g = ring;
    if (sp > 0.5) {
      float ss = 6.2831853 / sp;
      float aa = abs(mod(a + 0.5 * ss, ss) - 0.5 * ss) * r;
      vec3 k = vec3(abs(r - 0.5) - 0.5, z.y, aa);
      g = min(g, length(max(abs(k.yz) - vec2(0.25 * w, 0.0), 0.0)) - 0.25 * w + max(k.x, 0.0) * 1.0);
      g = min(g, length(vec2(r, z.y)) - 1.4 * w);
    }
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), r * r));
    // children: m rings set round this one, tilted up about the radius
    float cs = 6.2831853 / m;
    float ca = atan(z.z, z.x) + spin;
    ca = mod(ca + 0.5 * cs, cs) - 0.5 * cs;
    z.xz = r * vec2(cos(ca), sin(ca));
    z.x -= 1.0;
    float ct = cos(tilt), st = sin(tilt);
    z.yz = mat2(ct, -st, st, ct) * z.yz;
    z *= s;
    dr *= s;
  }
  return d;
}`
    },
    // ---------- landscapes ----------
    {
      id: 'terrain', name: 'Folded terrain', cat: 'land', unbounded: true,
      blurb: 'Endless mountains from folded (ridged) noise. Ridge sharpens the crests, Warp drags the valleys sideways. Auto-flight skims it.',
      size: 3.0, step: 0.45, iter: { min: 2, max: 10, def: 7 }, camera: { dist: 4.5, pitch: 16, yaw: 30, ty: 0.6 },
      params: [
        P('freq', 'Feature size', 0.1, 3, 0.002, 0.6, { calm: [0.4, 0.8], hint: 'Larger = smaller hills. Iterations = noise octaves.' }),
        P('height', 'Height', 0, 4, 0.005, 1.4, { calm: [1, 1.8] }),
        P('ridge', 'Ridge', 0, 1, 0.005, 0.7, { calm: [0.5, 0.9], hint: '0 = rolling hills, 1 = sharp folded crests.' }),
        P('gain', 'Roughness', 0.25, 0.7, 0.002, 0.48, { calm: [0.42, 0.55] }),
        P('warp', 'Warp', 0, 1.5, 0.005, 0.35, { calm: [0.2, 0.5] }),
        P('sea', 'Sea level', -1, 1, 0.005, -0.35, { calm: [-0.5, -0.2], hint: 'Flat floor the valleys fill to.' }),
        P('seed', 'Seed', 0, 100, 1, 3)
      ],
      pack: (v) => ({ p: [v.freq, v.height, v.ridge, v.gain, v.warp, v.sea, v.seed, 0] }),
      glsl: `
float terHash(vec2 p) { p = fract(p * vec2(234.34, 435.345)); p += dot(p, p + 34.23); return fract(p.x * p.y); }
float terNoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f);
  return mix(mix(terHash(i), terHash(i + vec2(1, 0)), u.x), mix(terHash(i + vec2(0, 1)), terHash(i + vec2(1, 1)), u.x), u.y);
}
float fde(vec3 p, out vec4 trap, out float it) {
  vec2 q = p.xz * uP[0] + uP[6] * 13.1;
  float a = 1.0, sum = 0.0, norm = 0.0;
  mat2 m = mat2(1.6, 1.2, -1.2, 1.6);
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float n = terNoise(q);
    n = mix(n, 1.0 - abs(2.0 * n - 1.0), uP[2]);
    sum += a * n;
    norm += a;
    a *= uP[3];
    q = m * q + uP[4] * vec2(sum, -sum);
  }
  float hn = sum / max(norm, 1e-6);
  float h = max(uP[1] * (hn - 0.45), uP[5]);
  trap = vec4(vec3(1.0 - hn), hn * hn);
  it = hn;
  return (p.y - h) * 0.55;
}`
    },
    {
      id: 'kaliPlain', name: 'Kali coral plain', cat: 'land', unbounded: true,
      blurb: 'Ground grown from Kali\'s abs-inversion set: coral shelves, terraces and alien reef textures. C moves the reef through its forms.',
      size: 3.0, step: 0.35, iter: { min: 3, max: 20, def: 9 }, camera: { dist: 4.0, pitch: 22, yaw: 30, ty: 0.4 },
      params: [
        P('freq', 'Feature size', 0.02, 2, 0.002, 0.12, { calm: [0.08, 0.16] }),
        P('height', 'Height', 0, 3, 0.005, 0.7, { calm: [0.5, 0.9] }),
        P('cx', 'C x', 0, 1.5, 0.002, 0.58, { group: 'Kali C', calm: [0.5, 0.65] }),
        P('cy', 'C y', 0, 1.5, 0.002, 0.73, { group: 'Kali C', calm: [0.65, 0.8] }),
        P('focus', 'Contrast', 0.5, 8, 0.005, 1.5, { calm: [2, 3.2], hint: 'How sharply the reef stands out of the plain.' }),
        P('floor', 'Floor', -1, 1, 0.005, -0.2, { calm: [-0.3, -0.1] })
      ],
      pack: (v) => ({ p: [v.freq, v.height, v.cx, v.cy, v.focus, v.floor, 0, 0] }),
      glsl: `
float fde(vec3 p, out vec4 trap, out float it) {
  // tile the plane by mirroring so the set repeats without seams
  vec2 q = abs(fract(p.xz * uP[0] * 0.25 + 0.5) * 2.0 - 1.0) * 1.2;
  vec2 c = vec2(uP[2], uP[3]);
  float acc = 0.0, prev = 0.0;
  trap = vec4(1e9);
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    q = abs(q) / max(dot(q, q), 1e-3) - c;
    float l = length(q);
    acc += exp(-uP[4] * abs(l - prev));
    prev = l;
    trap = min(trap, vec4(abs(q), abs(q.x * q.y), l * l));
  }
  float hn = clamp(acc / float(uIter), 0.0, 1.0);
  float h = max(uP[1] * hn, uP[5]);
  it = hn;
  trap.w = hn;
  return (p.y - h) * 0.4;
}`
    },
    {
      id: 'ridges', name: 'Eroded ridges', cat: 'land', unbounded: true,
      blurb: 'Noise whose detail fades on steep slopes, the way erosion leaves it: sharp ridgelines, smooth gullies, canyons. Procedural, not a fractal formula.',
      size: 3.0, step: 0.45, iter: { min: 2, max: 10, def: 8 }, camera: { dist: 4.5, pitch: 18, yaw: 30, ty: 0.7 },
      params: [
        P('freq', 'Feature size', 0.1, 3, 0.002, 0.45, { calm: [0.3, 0.6] }),
        P('height', 'Height', 0, 4, 0.005, 1.8, { calm: [1.3, 2.2] }),
        P('erosion', 'Erosion', 0, 3, 0.005, 1.2, { calm: [0.8, 1.6], hint: 'How strongly steep slopes lose their small detail.' }),
        P('gain', 'Roughness', 0.25, 0.7, 0.002, 0.5, { calm: [0.44, 0.56] }),
        P('canyon', 'Canyon', 0, 1, 0.005, 0.3, { calm: [0.1, 0.5], hint: 'Folds the lowest band into steep-walled canyons.' }),
        P('seed', 'Seed', 0, 100, 1, 11)
      ],
      pack: (v) => ({ p: [v.freq, v.height, v.erosion, v.gain, v.canyon, v.seed, 0, 0] }),
      glsl: `
float rdgHash(vec2 p) { p = fract(p * vec2(234.34, 435.345)); p += dot(p, p + 34.23); return fract(p.x * p.y); }
vec3 rdgNoised(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f), du = 6.0 * f * (1.0 - f);
  float a = rdgHash(i), b = rdgHash(i + vec2(1, 0)), c = rdgHash(i + vec2(0, 1)), d = rdgHash(i + vec2(1, 1));
  return vec3(a + (b - a) * u.x + (c - a) * u.y + (a - b - c + d) * u.x * u.y,
              du * (vec2(b - a, c - a) + (a - b - c + d) * u.yx));
}
float fde(vec3 p, out vec4 trap, out float it) {
  vec2 q = p.xz * uP[0] + uP[5] * 9.7;
  float a = 0.0, b = 1.0, norm = 0.0;
  vec2 dsum = vec2(0.0);
  mat2 m = mat2(1.6, 1.2, -1.2, 1.6);
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    vec3 n = rdgNoised(q);
    dsum += n.yz;
    a += b * n.x / (1.0 + uP[2] * dot(dsum, dsum));
    norm += b;
    b *= uP[3];
    q = m * q;
  }
  float hn = a / max(norm, 1e-6);
  // canyon: the lowest band is folded down into steep walls
  float cy = uP[4];
  float hh = hn - cy * 0.6 * smoothstep(0.35, 0.15, hn);
  float h = uP[1] * (hh - 0.3);
  trap = vec4(vec3(clamp(length(dsum) * 0.15, 0.0, 1.0)), hn * hn);
  it = hn;
  return (p.y - h) * 0.5;
}`
    },
    {
      id: 'fractalSkyline', name: 'Fractal Skyline', cat: 'arch', unbounded: true,
      blurb: 'Skyline with its windows cut as a fractal: a Sierpinski carpet, a Vicsek cross or a Sierpinski triangle in every wall. Some windows are lit.',
      size: 2.0, step: 0.7, iter: { min: 1, max: 5, def: 3 }, camera: { dist: 5.5, pitch: 16, yaw: 30, ty: 1.2 },
      params: [
        P('cell', 'Block size', 0.3, 3, 0.005, 1, { calm: [0.8, 1.2] }),
        P('height', 'Height', 0.1, 6, 0.005, 1.8, { calm: [1.2, 2.4] }),
        P('vary', 'Height variety', 0, 1, 0.005, 0.75, { calm: [0.5, 0.9] }),
        P('density', 'Density', 0, 1, 0.005, 0.8, { calm: [0.6, 1], hint: 'Share of blocks that carry a tower.' }),
        P('width', 'Tower width', 0.15, 0.42, 0.002, 0.34, { calm: [0.28, 0.4] }),
        P('setback', 'Setback', 0, 0.8, 0.005, 0.2, { calm: [0.12, 0.3], hint: 'How much each upper tier steps in. Iterations = tiers.' }),
        P('pattern', 'Window fractal', 1, 3, 1, 1, { hint: '1 Sierpinski carpet, 2 Vicsek cross, 3 Sierpinski triangle.' }),
        P('levels', 'Window depth', 1, 4, 1, 3, { hint: 'How many times the window pattern repeats inside itself.' }),
        P('storey', 'Window size', 0.05, 0.6, 0.002, 0.3, { calm: [0.2, 0.4], hint: 'Size of the largest window bay.' }),
        P('lit', 'Lit windows', 0, 1, 0.005, 0.65, { calm: [0.4, 0.85] }),
        P('seed', 'Seed', 0, 100, 1, 7)
      ],
      // uP[6] carries four whole numbers at once: seed + 128 x pattern + 512 x levels, and the lit share in hundredths above them
      pack: (v) => ({ p: [v.cell, v.height, v.vary, v.density, v.width, v.setback,
        Math.round(v.seed) + 128 * (Math.round(v.pattern) - 1) + 512 * Math.round(v.levels) + 4096 * Math.round(v.lit * 100), v.storey] }),
      glsl: `
float fsHash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float fsBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float fsBox2(vec2 p, vec2 b) { vec2 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0); }
// The openings in a wall, as a signed distance in the wall's own plane. w = (along the wall, height), s = the largest bay.
float fsWin(vec2 w, float s, int pat, int lev) {
  float h = 1e9;
  if (pat == 2) {
    // Sierpinski triangle: n x n cells of a third of a bay, a cell is a window where its row and column share no bit
    int n = 1 << lev;
    float c = s / 3.0, span = c * float(n);
    vec2 g = mod(w + 0.5 * span, span);
    ivec2 ij = clamp(ivec2(floor(g / c)), ivec2(0), ivec2(n - 1));
    if ((ij.x & (n - 1 - ij.y)) == 0) h = fsBox2(g - (vec2(ij) + 0.5) * c, vec2(0.3 * c));
    return h;
  }
  for (int i = 0; i < 4; i++) {
    if (i >= lev) break;
    vec2 q = mod(w + 0.5 * s, s) - 0.5 * s;
    if (pat == 0) h = min(h, fsBox2(q, vec2(s / 6.0)));   // carpet: the middle ninth of every square
    else {                                                // Vicsek: the four side ninths, leaving a cross of wall
      q = abs(q);
      h = min(h, min(fsBox2(q - vec2(s / 3.0, 0.0), vec2(s / 6.0)), fsBox2(q - vec2(0.0, s / 3.0), vec2(s / 6.0))));
    }
    s /= 3.0;
  }
  return h;
}
// The tower standing in block id, seen from p: its nearest tier, with the point in that tier's frame (l) and its half size (hb).
float fsTower(vec3 p, vec2 id, out float lv, out float hv, out vec3 l, out vec3 hb) {
  float cell = uP[0];
  vec2 q = p.xz - (id + 0.5) * cell;
  float seed = mod(uP[6], 128.0);
  vec2 hid = id + seed * 17.0;
  float h1 = fsHash(hid), h2 = fsHash(hid + 31.7), h3 = fsHash(hid + 71.3);
  lv = 0.0; hv = h1; l = vec3(0.0); hb = vec3(1.0);
  if (h2 >= uP[3]) return 1e9;
  float H = uP[1] * (1.0 - uP[2] + uP[2] * h1 * h1 * 1.6);
  float w = cell * uP[4] * (0.85 + 0.3 * h3);
  float wz = min(w * (0.75 + 0.5 * h3), 0.45 * cell);
  w = min(w, 0.45 * cell);
  float d = 1e9, y0 = 0.0;
  int tiers = uIter;
  for (int k = 0; k < 5; k++) {
    if (k >= tiers) break;
    float th = (k == tiers - 1) ? max(H - y0, 0.01) : H * 0.55 * pow(0.6, float(k));
    float sh = pow(1.0 - uP[5], float(k));
    vec3 lp = vec3(q.x, p.y - y0 - 0.5 * th, q.y), b = vec3(w * sh, 0.5 * th, wz * sh);
    float bd = fsBox(lp, b);
    if (bd < d) { d = bd; lv = float(k + 1) / float(tiers); l = lp; hb = b; }
    y0 += th;
    if (y0 >= H) break;
  }
  return d;
}
float fde(vec3 p, out vec4 trap, out float it) {
  float cell = uP[0];
  vec2 id = floor(p.xz / cell);
  vec2 q = p.xz - (id + 0.5) * cell;
  float d = p.y;
  it = 0.0;
  float hc = 0.0;
  vec3 bl = vec3(0.0), bh = vec3(1.0);
  vec2 tid = vec2(0.0);
  bool tower = false;
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    float lv, hv; vec3 l, h;
    float t = fsTower(p, id + vec2(i, j), lv, hv, l, h);
    if (t < d) { d = t; it = lv; hc = hv; bl = l; bh = h; tid = id + vec2(i, j); tower = true; }
  }
  // the windows only take away from the nearest tier: the others' own distances stay a safe bound
  float shine = -1.0;
  float s0 = uP[7];
  if (tower && d < 0.6 * s0) {
    float code = uP[6];
    int pat = int(mod(floor(code / 128.0), 4.0)), lev = int(mod(floor(code / 512.0), 8.0));
    float litShare = floor(code / 4096.0) / 100.0;
    bool xFace = bh.x - abs(bl.x) < bh.z - abs(bl.z);
    // along the wall, and the world height, so that the floors run on from tier to tier
    vec2 w = xFace ? vec2(bl.z, p.y) : vec2(bl.x, p.y);
    float hw = xFace ? bh.z : bh.x;
    float o = fsWin(w, s0, pat, lev);
    o = max(o, abs(w.x) - (hw - 0.18 * s0));     // a plain strip at each corner
    o = max(o, abs(bl.y) - (bh.y - 0.22 * s0));    // and at the foot and top of each tier
    float cut = max(o, -d - 0.3 * s0);             // the openings go a third of a bay into the wall
    if (-cut > d) {
      d = -cut;
      vec2 bay = floor((w + 0.5 * s0) / s0);
      shine = fsHash(bay + tid * 7.1 + (xFace ? 3.3 : 0.0) + sign(xFace ? bl.x : bl.z) * 1.7) < litShare ? 1.0 : 0.0;
    }
  }
  vec2 edge = 1.5 * cell - abs(q);
  float bnd = min(edge.x, edge.y) + 0.05 * cell;
  // walls take the lower part of the palette, lit windows its top, dark ones its bottom
  float wall = 0.4 * (hc * 0.8 + 0.2 * it);
  trap = vec4(abs(q.x), abs(p.y), abs(q.y), shine < 0.0 ? wall : shine);
  if (shine >= 0.0) it = shine;
  return min(d, bnd);
}`
    },
    // ---------- planets ----------
    // Round things to land on. planet(v) = how high the highest thing on it can reach (from the centre, ground at 1), so that a camera
    // can come down to it without running into anything; detail goes on as deep as Iterations says, and is left out where it is finer than a pixel.
    {
      id: 'cityWorld', name: 'City World', cat: 'planet', planet: (v) => (1.03 + v.height) * (1 + 0.4 * v.lumps),
      blurb: 'A planet with seas, land and cities: towers standing straight out from the ground, streets and lit windows. Made to be landed on.',
      size: 1, step: 0.88, iter: { min: 1, max: 4, def: 3 }, camera: { dist: 3.1, pitch: 18, yaw: 30 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 3, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('cities', 'Cities', 0, 1, 0.005, 0.6, { calm: [0.45, 0.8], hint: 'Share of the land that is built on. Iterations = tiers of a tower.' }),
        P('sea', 'Sea', 0, 1, 0.005, 0.45, { calm: [0.3, 0.55] }),
        P('blocks', 'Blocks', 20, 140, 1, 64, { hint: 'Blocks along a quarter of the way round. More = smaller buildings.' }),
        P('lights', 'Lights', 0, 1, 0.005, 0.55, { calm: [0.35, 0.8] }),
        P('height', 'Tower height', 0.01, 0.25, 0.001, 0.08, { calm: [0.05, 0.12] })
      ],
      pack: (v) => ({ p: [v.cities, 0.3 + 0.4 * v.sea, Math.round(v.blocks), v.lights, v.height, v.seed * 3.7, v.lumps, v.flat] }),
      glsl: `${PLANET_GLSL}
float cwBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p), top = uP[4], d;
  trap = vec4(abs(p), 0.1); it = 0.0;
  if (r > 1.13 + top) return r - 1.03 - top;
  vec3 n = p / max(r, 1e-6);
  float a = plFbm(n * 1.7 + uP[5], r > 1.03 ? 3 : 6), land = smoothstep(uP[1] - 0.005, uP[1] + 0.02, a);
  d = (r - 1.0 - 0.012 * land) * 0.9;
  float v = mix(0.03, 0.13 + 0.45 * (a - uP[1]), land), far = length(p - uCamPos);
  if (d < top + 0.03) {
    vec2 t; float f = plFace(n, t), N = uP[2], s = 1.5708 * r / N;
    vec2 g = (t * 0.5 + 0.5) * N, id0 = floor(g - 0.5);
    // no nearer than this is there a town: the land has to rise out of the sea first, and be built on
    float away = max((uP[1] + 0.03 - a) / 9.0, (0.75 - 0.6 * uP[0] - plNoise(n * 5.0 + uP[5]) * 0.6 - plNoise(n * 13.0 + uP[5]) * 0.4) / 13.0);
    float near = max(0.6 * s, away) + max(0.0, r - 1.03 - top);
    float here = 0.0;
    for (int k = 0; k < 4; k++) {
      if (away > 1.2 * s) break;
      vec2 id = id0 + vec2(k & 1, k >> 1);
      float fo = f; vec2 at = t; vec3 up = plDir(f, (id + 0.5) / N * 2.0 - 1.0);
      if (min(id.x, id.y) < 0.0 || max(id.x, id.y) >= N) { fo = plFace(up, at); id = floor((at * 0.5 + 0.5) * N); up = plDir(fo, (id + 0.5) / N * 2.0 - 1.0); } // over the edge: a block of the next face
      vec3 key = vec3(id, fo * 7.0 + uP[5]);
      float town = smoothstep(0.75 - 0.6 * uP[0], 1.0 - 0.6 * uP[0], plNoise(up * 5.0 + uP[5]) * 0.6 + plNoise(up * 13.0 + uP[5]) * 0.4);
      if (town > 0.04) town *= smoothstep(uP[1] + 0.03, uP[1] + 0.07, plFbm(up * 1.7 + uP[5], 3));
      bool own = fo == f && all(lessThan(abs(g - id - 0.5), vec2(0.5))); if (own) here = town;
      if (town < 0.04) continue;
      float h1 = plHash(key), h2 = plHash(key + 41.7), h3 = plHash(key + 83.1);
      vec3 e = normalize(cross(abs(up.y) < 0.9 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), up)), o = plDir(fo, (id + vec2(1.0, 0.5)) / N * 2.0 - 1.0);
      e = normalize(o - up * dot(o, up)); vec3 w = cross(up, e);
      vec3 l = vec3(dot(p, e), dot(p, up) - 1.0, dot(p, w));
      float H = top * town * (0.12 + 0.88 * h1 * h1 * h1) + 0.012, wide = s * 0.36 * mix(0.72, 1.0, plEven(at));
      vec2 b = wide * vec2(0.65 + 0.35 * h2, 0.65 + 0.35 * h3); float y0 = 0.0;
      for (int j = 0; j < 4; j++) {
        if (j >= uIter) break;
        float th = j == uIter - 1 ? H - y0 : H * 0.5 * (0.7 + 0.6 * h2) * pow(0.5, float(j)), c = pow(0.74, float(j));
        vec3 q = l - vec3(0.0, y0 + 0.5 * th, 0.0), hb = vec3(b.x * c, 0.5 * th, b.y * c); float bd = cwBox(q, hb);
        if (bd < d) {
          d = bd; it = h1; bool side = hb.x - abs(q.x) < hb.z - abs(q.z);
          float fl = s * 0.075, un = side ? l.z : l.x, fade = smoothstep(0.12, 0.5, far * 0.0016 / fl); vec2 wq = vec2(un, l.y) / fl, wf = abs(fract(wq) - 0.5);
          float roof = step(hb.y - abs(q.y), min(hb.x - abs(q.x), hb.z - abs(q.z)));
          float lit = step(plHash(vec3(floor(wq), h1 * 50.0 + (side ? 9.0 : 0.0))), uP[3]) * step(max(wf.x, wf.y), 0.32);
          v = mix(mix(0.16 + 0.12 * h2, 0.97, mix(lit, 0.38 * uP[3], fade)), 0.24 + 0.14 * h3, roof);
        }
        y0 += th; if (y0 >= H) break;
      }
    }
    // the streets: lines of light between the blocks, seen from far away as well
    if (d >= (r - 1.0 - 0.012 * land) * 0.9 - 1e-7) { vec2 q = abs(fract(g) - 0.5); float line = max(q.x, q.y), px = far * 0.0016 / s; v = mix(v, 0.85, here * uP[3] * mix(smoothstep(0.455, 0.48, line), 0.5, smoothstep(0.1, 0.5, px))); }
    d = min(d, near);
  }
  trap = vec4(abs(p), v * v); return d;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + uP[5] + 11.3) + 0.35 * plNoise(n * 3.1 + uP[5]) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    },
    {
      id: 'highWorld', name: 'Mountain World', cat: 'planet', planet: (v) => (1.005 + v.relief) * (1 + 0.4 * v.lumps),
      blurb: 'Mountain chains, coasts and seas on a globe, from folded noise. Snow on the heights; the closer you come, the finer the rock.',
      size: 1, step: 0.55, iter: { min: 3, max: 14, def: 10 }, camera: { dist: 3.1, pitch: 18, yaw: 30 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 8, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('relief', 'Mountains', 0.01, 0.35, 0.001, 0.11, { calm: [0.07, 0.17] }),
        P('sea', 'Sea', 0, 1, 0.005, 0.5, { calm: [0.35, 0.65] }),
        P('freq', 'Feature size', 1.5, 9, 0.005, 4.2, { calm: [3.4, 5.2], hint: 'Larger = smaller mountains. Iterations = noise octaves.' }),
        P('rough', 'Roughness', 0.35, 0.65, 0.002, 0.52, { calm: [0.48, 0.56] }),
        P('snow', 'Snow', 0, 1, 0.005, 0.5, { calm: [0.3, 0.7] })
      ],
      pack: (v) => ({ p: [v.relief, 0.36 + 0.24 * v.sea, v.freq, v.rough, v.snow, v.seed * 3.7, v.lumps, v.flat] }),
      glsl: `${PLANET_GLSL}
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p), R = uP[0]; trap = vec4(abs(p), 0.1); it = 0.0;
  if (r > 1.1 + R) return r - 1.0 - R;
  vec3 n = p / max(r, 1e-6), q = n * uP[2] + uP[5];
  float land = smoothstep(uP[1], uP[1] + 0.16, plFbm(n * 1.6 + uP[5] * 1.3, 8)), a = 0.5, h = 0.0, last = 1.0, pix = length(p - uCamPos) * 0.0006;
  for (int i = 0; i < 14; i++) {
    if (i >= uIter || a * R < pix) break;
    float w = 1.0 - abs(2.0 * plNoise(q) - 1.0); w *= w; h += w * a * last; last = clamp(w * 1.6, 0.0, 1.0);
    q = mat3(0.0, 0.8, 0.6, -0.8, 0.36, -0.48, -0.6, -0.48, 0.64) * q * 2.03 + 7.1; a *= uP[3];
    float rest = r - 1.0 - R * (h + 2.0 * a) * land; if (rest > 2.0 * R * a + 40.0 * pix) return rest; // nothing finer can reach here
  }
  float g = land * h, d = r - 1.0 - R * g; it = g;
  float line = 1.02 - 0.75 * uP[4] - 0.2 * abs(n.y), G = clamp(g * 2.4, 0.0, 1.0), v = 0.27 + 0.6 * G;
  v = mix(v, 0.97, smoothstep(line, line + 0.12, G)); v = mix(0.04, v, smoothstep(0.0, 0.012, land));
  trap = vec4(abs(p), v * v); return d;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + uP[5] + 11.3) + 0.35 * plNoise(n * 3.1 + uP[5]) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    },
    {
      id: 'machineWorld', name: 'Machine World', cat: 'planet', planet: (v) => 1.075 * (1 + 0.4 * v.lumps),
      blurb: 'A planet that was built: plates on plates on plates, light in the seams, and a great rotor at each pole. Spin turns the rotors.',
      size: 1, step: 0.42, iter: { min: 1, max: 7, def: 5 }, camera: { dist: 3.1, pitch: 28, yaw: 30 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 5, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('plates', 'Plates', 2, 14, 1, 5, { hint: 'Plates along a quarter of the way round. Iterations = plates on plates.' }),
        P('depth', 'Depth', 0, 2, 0.005, 1, { calm: [0.7, 1.3] }),
        P('lights', 'Light in the seams', 0, 1, 0.005, 0.45, { calm: [0.25, 0.7] }),
        P('rotor', 'Rotors', 0, 1, 0.005, 0.5, { calm: [0.4, 0.6] }),
        P('blades', 'Blades', 3, 48, 1, 18),
        P('spin', 'Spin', -180, 180, 0.5, 0, { unit: '°', hint: 'Turns the rotors. Animate it.' })
      ],
      pack: (v) => ({ p: [Math.round(v.plates) + 32 * Math.round(v.seed), v.depth, v.lights, v.rotor * 1.1, Math.round(v.blades), rad(v.spin), v.lumps, v.flat] }),
      glsl: `${PLANET_GLSL}
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p); trap = vec4(abs(p), 0.1); it = 0.0;
  if (r > 1.2) return r - 1.075;
  vec3 n = p / max(r, 1e-6); vec2 t; float f = plFace(n, t), h = 0.0, v = 0.3, pix = length(p - uCamPos) * 0.0009, N = mod(uP[0], 32.0), pole = acos(clamp(abs(n.y), 0.0, 1.0)), seam = 0.0;
  if (pole < uP[3]) { // the rotor: a rim, blades, a hub of rings
    float x = pole / uP[3], ang = atan(n.z, n.x) + uP[5] * sign(n.y), b = abs(fract(ang * uP[4] / 6.2831853) - 0.5) * 2.0, w = 6.2831853 * pole / uP[4];
    float blade = smoothstep(0.35, 0.6, b) * smoothstep(0.93, 0.9, x) * smoothstep(0.3, 0.33, x), ring = smoothstep(0.93, 0.96, x), hub = smoothstep(0.31, 0.28, x);
    float rings = 0.5 + 0.5 * smoothstep(0.25, 0.75, abs(fract(x * 14.0) - 0.5) * 2.0);
    h = -0.05 + 0.04 * blade * min(1.0, w * 12.0) + 0.085 * ring + hub * (0.05 + 0.025 * rings); h *= uP[1];
    v = mix(mix(0.12, 0.5, blade), mix(0.35, 0.62, rings), max(ring, hub)); seam = (1.0 - blade) * (1.0 - ring) * (1.0 - hub) * 0.8; it = blade;
  } else {
    for (int i = 0; i < 7; i++) {
      float s = 1.5708 / N; if (i >= uIter || s < pix * 2.0) break;
      vec2 g = (t * 0.5 + 0.5) * N, id = floor(g), q = abs(g - id - 0.5); vec3 key = vec3(id, f * 7.0 + float(i) * 31.0 + floor(uP[0] / 32.0) * 3.7);
      float h1 = plHash(key), h2 = plHash(key + 17.3), gap = 0.03 + 0.05 * h2, in_ = smoothstep(0.5 - gap * 0.4, 0.42 - gap, max(q.x, q.y));
      float slats = h2 > 0.72 ? smoothstep(0.3, 0.7, abs(fract((h1 > 0.5 ? g.x : g.y) * 7.0) - 0.5) * 2.0) : 1.0;
      h += uP[1] * s * (0.17 * h1 * in_ + 0.02 * (slats - 1.0) * in_);
      if (i < 4) seam = max(seam * mix(1.0, 0.0, in_ * step(0.001, h1)), (1.0 - in_) * step(1.0 - 0.75 * uP[2], plHash(vec3(floor(g * 0.5 + 0.25), f + float(i) * 5.0))));
      v = mix(v, 0.2 + 0.42 * h2, in_ * (i == 0 ? 1.0 : 0.45)); if (h1 < 0.18) { it = float(i) / 7.0; if (i > 0) break; }
      N *= 3.0;
    }
    h *= smoothstep(uP[3], uP[3] + 0.02, pole);
  }
  v = mix(v, 0.98, seam * smoothstep(0.0, 0.25, uP[2]));
  trap = vec4(abs(p), v * v); return r - 1.0 - h;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + floor(uP[0] / 32.0) * 3.7 + 11.3) + 0.35 * plNoise(n * 3.1 + floor(uP[0] / 32.0) * 3.7) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    },
    {
      id: 'moonWorld', name: 'Cratered Moon', cat: 'planet', planet: (v) => (1.02 + 0.03 * v.depth) * (1 + 0.4 * v.lumps),
      blurb: 'Craters in craters in craters, with bright rays round the youngest. Every level is as detailed as the one before.',
      size: 1, step: 0.7, iter: { min: 2, max: 14, def: 10 }, camera: { dist: 3.1, pitch: 12, yaw: 30 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 4, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('depth', 'Depth', 0, 2.5, 0.005, 1.1, { calm: [0.8, 1.5] }),
        P('many', 'Craters', 0, 1, 0.005, 0.75, { calm: [0.55, 0.95], hint: 'How crowded each size is. Iterations = sizes.' }),
        P('rays', 'Bright rays', 0, 1, 0.005, 0.5, { calm: [0.3, 0.8] }),
        P('plains', 'Dark plains', 0, 1, 0.005, 0.5, { calm: [0.35, 0.7] })
      ],
      pack: (v) => ({ p: [v.depth, v.many, v.rays, v.plains, v.seed * 3.7, 0, v.lumps, v.flat] }),
      glsl: `${PLANET_GLSL}
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p); trap = vec4(abs(p), 0.2); it = 0.0; float hi = 1.02 + 0.03 * uP[0];
  if (r > hi + 0.08) return r - hi;
  vec3 n = p / max(r, 1e-6), q = n; float f = 1.25, h = 0.0, v = 0.42, pix = length(p - uCamPos) * 0.0008;
  float sea = smoothstep(0.62 - 0.3 * uP[3], 0.75 - 0.3 * uP[3], plFbm(n * 1.3 + uP[4], 4)); v -= 0.2 * sea * step(0.001, uP[3]);
  h += 0.012 * (plFbm(n * 4.0 + uP[4], 5) - 0.5) * uP[0];
  for (int i = 0; i < 14; i++) {
    if (i >= uIter || 0.25 / f < pix * 2.0) break;
    q = mat3(0.0, 0.8, 0.6, -0.8, 0.36, -0.48, -0.6, -0.48, 0.64) * q; vec3 x = q * f + uP[4] + float(i) * 3.3, id = floor(x);
    float h1 = plHash(id), h2 = plHash(id + 19.7); 
    if (h1 < uP[1] * (i < 2 ? 0.8 : 1.0) * (1.0 - 0.5 * sea)) {
      vec3 c = id + 0.5 + 0.28 * (vec3(h2, plHash(id + 5.1), plHash(id + 9.4)) - 0.5); float R = 0.16 + 0.09 * h2, e = length(x - c) / R, s = R / f;
      if (e < 1.42) {
        float bowl = min(0.0, (e * e - 1.0) * 0.32), floor_ = max(bowl, -0.2 - 0.06 * h1), rim = 0.13 * exp(-28.0 * (e - 1.0) * (e - 1.0)) * smoothstep(1.42, 1.2, e);
        h += uP[0] * s * (floor_ + rim); it = max(it, 1.0 - e); v += 0.07 * (smoothstep(1.3, 1.0, e) - 0.8 * smoothstep(1.0, 0.6, e));
      }
      if (h1 < 0.12 && i > 1) { float ray = plNoise(normalize(x - c) * 7.0 + h2 * 40.0), fall = smoothstep(1.95, 0.9, e); v += uP[2] * 0.6 * fall * mix(smoothstep(0.5, 0.75, ray), 1.0, smoothstep(1.15, 0.8, e)); }
    }
    f *= 1.62;
  }
  v = clamp(v, 0.03, 0.98); trap = vec4(abs(p), v * v); return r - 1.0 - h;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + uP[4] + 11.3) + 0.35 * plNoise(n * 3.1 + uP[4]) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    },
    {
      id: 'hollowWorld', name: 'Hollow World', cat: 'planet', planet: (v) => 1.0 * (1 + 0.4 * v.lumps),
      blurb: 'A round world eaten through by a sponge, with a glowing core inside. Turn it at each step for tunnels that never line up. Fly in.',
      size: 1, step: 0.85, iter: { min: 1, max: 9, def: 5 }, camera: { dist: 3.0, pitch: 22, yaw: 35 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 0, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('holes', 'Hole size', 0.6, 1.3, 0.002, 1, { calm: [0.9, 1.1] }),
        P('first', 'Largest hole', 0.6, 3, 0.005, 1.5, { calm: [1.2, 1.9], hint: 'Larger = more and smaller tunnels.' }),
        P('hollow', 'Hollow', 0, 0.95, 0.002, 0.62, { calm: [0.5, 0.75], hint: 'How much of the inside is empty.' }),
        P('core', 'Core', 0, 0.8, 0.002, 0.34, { calm: [0.25, 0.42] }),
        ...rot('rot', 'Turn', [0, 0, 0])
      ],
      pack: (v) => ({ p: [v.holes, v.first, v.hollow, v.core, v.seed, 0, v.lumps, v.flat], rotA: [v.rotX + (v.seed * 47) % 180, v.rotY + (v.seed * 29) % 180, v.rotZ + (v.seed * 71) % 180] }),
      glsl: `${PLANET_GLSL}
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p), d = max(r - 1.0, uP[2] - r), s = uP[1], v = 0.24; vec3 q = p; it = 0.0; if (uP[4] > 0.5) q = uRotA * q + 0.13 * uP[4];
  if (r > 1.1) { trap = vec4(abs(p), 0.1); return r - 1.0; }
  if (uP[2] - r > r - 1.0) v = 0.62;
  for (int i = 0; i < 9; i++) {
    if (i >= uIter) break;
    if (uP[4] < 0.5) q = uRotA * q; vec3 a = mod(q * s, 2.0) - 1.0; s *= 3.0; vec3 w = abs(1.0 - 3.0 * abs(a)) * uP[0];
    float c = (min(max(w.x, w.y), min(max(w.y, w.z), max(w.z, w.x))) - 1.0) / (s * max(uP[0], 1.0));
    if (c > d) { d = c; it = float(i + 1) / float(uIter); v = 0.34 + 0.34 * it + 0.3 * smoothstep(1.0, uP[2], r); }
  }
  float core = r - uP[3]; if (uP[3] > 0.0 && core < d) { d = core; v = 1.0; it = 1.0; }
  trap = vec4(abs(p), v * v); return d;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + uP[4] * 3.7 + 11.3) + 0.35 * plNoise(n * 3.1 + uP[4] * 3.7) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    },
    {
      id: 'brokenWorld', name: 'Broken World', cat: 'planet', planet: (v) => (0.9 + 1.75 * v.spread) * (1 + 0.4 * v.lumps),
      blurb: 'A planet coming apart: great pieces drifting off a molten core, each cracked again and again. Animate Apart to blow it up or put it together.',
      size: 1, step: 0.6, iter: { min: 0, max: 7, def: 3 }, camera: { dist: 3.4, pitch: 20, yaw: 30 },
      params: [
        P('seed', 'Another one', 0, 100, 1, 0, { hint: 'Every number is another planet of its kind.' }),
        P('lumps', 'Lumpy', 0, 1, 0.005, 0, { calm: [0, 0.35], hint: 'From a ball to a potato.' }),
        P('flat', 'Flattened', 0, 0.7, 0.005, 0, { calm: [0, 0.2] }),
        P('crack', 'Cracks', 0, 1, 0.005, 0.4, { calm: [0.25, 0.6], hint: 'Iterations = how many times it cracked.' }),
        P('core', 'Core', 0, 0.8, 0.002, 0.42, { calm: [0.34, 0.5] }),
        P('rough', 'Rock', 0, 1, 0.005, 0.5, { calm: [0.35, 0.7] }),
        P('spread', 'Apart', 0, 0.5, 0.001, 0.05, { calm: [0.02, 0.12] }),
        ...rot('rot', 'Break', [24, 31, 12])
      ],
      pack: (v) => ({ p: [v.crack * 0.06, v.core, v.rough * 0.075, v.spread, v.seed, 0, v.lumps, v.flat], rotA: [v.rotX + v.seed * 47, v.rotY + v.seed * 29, v.rotZ + v.seed * 71], rotB: [v.rotY + 17 + v.seed * 13, v.rotZ + 38 + v.seed * 31, v.rotX + 9 + v.seed * 53] }),
      glsl: `${PLANET_GLSL}
float plBall(vec3 p, out vec4 trap, out float it) {
  float r = length(p), core = r - uP[1], hi = 0.9 + 1.75 * uP[3]; it = 0.0; trap = vec4(abs(p), 0.1);
  if (r > hi + 0.12) return r - hi;
  vec3 q = uRotA * p, a = abs(q) - uP[3]; float R = length(a), wall = -min(a.x, min(a.y, a.z)), d = max(R - 0.86, wall);
  if (d < 0.12) {
    vec3 z = a - 0.42; float g = uP[0], o = 0.26;
    for (int i = 0; i < 7; i++) { if (i >= uIter) break; z = abs(uRotB * z); float c = g - min(z.x, min(z.y, z.z)); if (c > d) { d = c; it = float(i + 1) / float(uIter); } z -= o; g *= 0.62; o *= 0.62; }
    float pix = length(p - uCamPos) * 0.0008, w = uP[2], f = 3.0; vec3 x = q + sign(q) * 0.7;
    for (int i = 0; i < 8; i++) { if (w < pix) break; d += (plNoise(x * f) - 0.35) * w; f *= 2.1; w *= 0.46; }
  } else d -= 0.06 * step(0.001, uP[2]);
  float skin = smoothstep(0.7, 0.84, R), v = mix(0.93 - 0.3 * smoothstep(uP[1], 0.75, r), 0.3 + 0.35 * plFbm(q * 3.0, 4), skin);
  if (uP[1] > 0.0) { core = core - 0.02 * plNoise(p * 9.0); if (core * 0.9 < d) { d = core * 0.9; v = 0.9 + 0.1 * plNoise(p * 14.0); it = 1.0; } }
  trap = vec4(abs(p), v * v); return d;
}
// the ball bent out of shape: flattened at the poles, and lumpy
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 q = p; float g = 1.0, k = 1.0;
  if (uP[6] + uP[7] > 0.001) {
    k = 1.0 - uP[7]; q.y /= k; vec3 n = q / max(length(q), 1e-6);
    g = 1.0 + uP[6] * (0.8 * plNoise(n * 1.25 + uP[4] * 3.7 + 11.3) + 0.35 * plNoise(n * 3.1 + uP[4] * 3.7) - 0.72); k *= g * (1.0 - 0.45 * uP[6]);
  }
  return plBall(q / g, trap, it) * k;
}`
    }
  ];

  // Style groups for the Formula menu. A formula without its own cat is placed here; anything not clearly
  // leaning one way is Mixed.
  const CATEGORIES = [
    { id: 'planet', label: 'Planets' },
    { id: 'arch', label: 'Architecture' },
    { id: 'machine', label: 'Machines' },
    { id: 'land', label: 'Landscapes' },
    { id: 'nature', label: 'Nature' },
    { id: 'mixed', label: 'Mixed' }
  ];
  const CAT_OF = { mandelbox: 'arch', kifsMenger: 'arch', octahedra: 'arch', kaliBox: 'arch', pseudoKleinian: 'arch', hyperbolic: 'arch', amazingSurf: 'land' };
  FORMULAS.forEach((f) => { if (!f.cat) f.cat = CAT_OF[f.id] || 'mixed'; });

  // Menu order: by group, then as listed.
  function grouped() {
    const out = [];
    CATEGORIES.forEach((c) => FORMULAS.forEach((f) => { if (f.cat === c.id) out.push({ formula: f, group: c.label }); }));
    return out;
  }

  const BY_ID = {};
  FORMULAS.forEach((f) => { BY_ID[f.id] = f; });

  // Ids used by the first prototype that no longer exist.
  const LEGACY = { tricorn: 'julia', orbital: 'apollonian', nebula: 'kaleidoscopic' };

  function get(id) {
    return BY_ID[id] || BY_ID[LEGACY[id]] || BY_ID.mandelbulb;
  }

  function defaults(id) {
    const out = {};
    get(id).params.forEach((p) => { out[p.key] = p.def; });
    return out;
  }

  function clampParam(spec, value) {
    const v = Number(value);
    if (!Number.isFinite(v)) return spec.def;
    return Math.min(spec.max, Math.max(spec.min, v));
  }

  // Merge stored values over defaults, clamped to range.
  function resolveParams(id, values) {
    const f = get(id);
    const out = {};
    f.params.forEach((p) => { out[p.key] = clampParam(p, values ? values[p.key] : undefined); });
    return out;
  }

  // Rotation matrix (column-major mat3) from Euler angles in degrees, applied X then Y then Z.
  function rotMat3(deg) {
    if (!deg) return [1, 0, 0, 0, 1, 0, 0, 0, 1];
    const [ax, ay, az] = deg.map(rad);
    const cx = Math.cos(ax), sx = Math.sin(ax), cy = Math.cos(ay), sy = Math.sin(ay), cz = Math.cos(az), sz = Math.sin(az);
    const X = [1, 0, 0, 0, cx, sx, 0, -sx, cx];
    const Y = [cy, 0, -sy, 0, 1, 0, sy, 0, cy];
    const Z = [cz, sz, 0, -sz, cz, 0, 0, 0, 1];
    return mul3(Z, mul3(Y, X));
  }

  function mul3(a, b) {
    const o = new Array(9);
    for (let c = 0; c < 3; c += 1) {
      for (let r = 0; r < 3; r += 1) {
        o[c * 3 + r] = a[r] * b[c * 3] + a[3 + r] * b[c * 3 + 1] + a[6 + r] * b[c * 3 + 2];
      }
    }
    return o;
  }

  function pack(id, values) {
    const f = get(id);
    const v = resolveParams(f.id, values);
    const packed = f.pack(v);
    return {
      p: packed.p.map((x) => (Number.isFinite(x) ? x : 0)),
      rotA: rotMat3(packed.rotA),
      rotB: rotMat3(packed.rotB)
    };
  }

  return { FORMULAS, CATEGORIES, grouped, LEGACY, get, defaults, resolveParams, clampParam, pack, rotMat3 };
});
