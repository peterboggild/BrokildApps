/*  POCKET DIMENSION - the ten fractals, one for each group of sounds.

    SHAPES are 3D fractals (their distances are plain copies out of Fractal Video's formula library).  WAYS gives each group
    ONE of them and a row of states, its own numbers and where the eye stands; a place q from 0 to 1 is a place on the smooth
    way through them.  The same shader works out the picture while a sound plays (light.js, few steps) and drew the pages of
    the books beforehand (tools/books/make.js, many looks at every point).  It gives one value a point: how much light comes
    from there.  The colours are the group's own (LIGHTS in skins.js).

    Besides q a sound may PLAY the picture, always by little: fine (-1..1, the brightness of the sound: the shape's own fine
    folds, and sharper edges), push (0..1, a new note: a small step nearer), turn (-1..1, the eye goes slowly round) and lean
    (-1..1, the sound's place between the speakers).                                                                     */
const Fractal = (() => {
  const rad = d => (d || 0) * Math.PI / 180, SHAPES = {
    julia: { step: 0.9, size: 1.3, iter: 11, pack: (v) => ({ p: [v.cx, v.cy, v.cz, v.cw, v.slice, 0, 0, 0] }), glsl: `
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
}` },
    mandelbulb: { step: 0.9, size: 1.2, iter: 8, pack: (v) => ({ p: [v.power, rad(v.theta), rad(v.phi), v.julia, v.cx, v.cy, v.cz, 0] }), glsl: `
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
}` },
    hybrid: { step: 0.85, size: 1.3, iter: 9, pack: (v) => ({ p: [v.power, v.fold, Math.round(v.every), 0, 0, 0, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }), glsl: `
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
    }
    float th = acos(clamp(z.z / max(r, 1e-9), -1.0, 1.0)) * pw;
    float ph = atan(z.y, z.x) * pw;
    dr = pow(r, pw - 1.0) * pw * dr + 1.0;
    z = pow(r, pw) * vec3(sin(th) * cos(ph), sin(th) * sin(ph), cos(th)) + p;
    trap = min(trap, vec4(abs(z), dot(z, z)));
    r = length(z);
    it += 1.0;
  }
  it /= float(uIter);
  return 0.5 * log(max(r, 1e-9)) * r / max(abs(dr), 1e-9);
}` },
    kaleidoscopic: { step: 0.9, size: 1.8, iter: 12, pack: (v) => ({ p: [v.scale, v.offX, v.offY, v.offZ, 0, 0, 0, 0], rotA: [v.preX, v.preY, v.preZ], rotB: [v.postX, v.postY, v.postZ] }), glsl: `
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
}` },
    apollonian: { step: 1.0, size: 1.0, iter: 8, pack: (v) => ({ p: [v.k, 0, 0, 0, 0, 0, 0, 0] }), glsl: `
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
}` },
    pseudoKleinian: { step: 0.8, size: 1.0, iter: 9, pack: (v) => ({ p: [v.boxXY, v.boxZ, v.size, v.cx, v.cy, v.cz, v.thick, 0] }), glsl: `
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
}` },
  };
  //  iter: few rounds of a formula keep it smooth.  pages: of its book.  fine: what the brightness moves, and how far
  const WAYS = {
  TURNING: { fine: { cz: .030 }, shape: "julia", iter: 11, pages: 336, size: 1, eye: { dist: 2.35, fov: .8 }, look: { wide: 1.75 }, way: [
    { p: { cx: -0.55, cy: 0.28, cz: 0.7, cw: 0.13 }, eye: { yaw: 150.1, pitch: 3.4, roll: 80.2 }, look: { gain: 1.49 } },
    { p: { cx: -0.36, cy: 0.33, cz: 0.56, cw: 0.37 }, eye: { yaw: 142.1, pitch: 3.4, roll: 66.5 }, look: { gain: 2.27 } },
    { p: { cx: -0.18, cy: 0.37, cz: 0.37, cw: 0.59 }, eye: { yaw: 132.9, pitch: 3.4, roll: 51.0 }, look: { gain: 1.69 } },
    { p: { cx: -0.06, cy: 0.38, cz: -0.06, cw: 0.62 }, eye: { yaw: 97.4, pitch: 14.9, roll: 34.4 }, look: { gain: 2.60 } },
    { p: { cx: 0.03, cy: 0.36, cz: -0.48, cw: 0.56 }, eye: { yaw: 57.9, pitch: 27.5, roll: 18.9 }, look: { gain: 1.56 } }] },
  SHORT: { fine: { phi: 1.6 }, pages: 288, shape: "mandelbulb", iter: 3, look: { gain: 1.9, stretch: 1.7 }, way: [
    { look: { gain: 2.4 }, p: { power: 5, theta: 32.4, phi: 25, julia: .36, cx: .28, cy: -.585, cz: 1.03 }, eye: { yaw: 261.5, pitch: 9, roll: -15, dist: 1.73 } },
    { look: { gain: 1.9 }, p: { theta: 30, phi: 22, julia: .36, cx: .28, cy: -.62, cz: .98 }, eye: { yaw: 258, pitch: 9, roll: -14, dist: 1.78 } },
    { p: { theta: 22, phi: 16, julia: .34, cx: .26, cy: -.72, cz: .80 }, eye: { yaw: 250, pitch: 10, roll: -10, dist: 1.9 } },
    { p: { theta: 12, phi: 12, julia: .32, cx: .20, cy: -.85, cz: .60 }, eye: { yaw: 240, pitch: 14, roll: -4, dist: 2.0 } },
    { p: { theta: 2, phi: 12, julia: .28, cx: .10, cy: -.95, cz: .35 }, eye: { yaw: 230, pitch: 20, roll: 6, dist: 2.05 } }] },
  FALLING: { live: { steps: 56, div: 3.15 }, fine: { fold: .010 }, pages: 288, shape: "hybrid", iter: 3, look: { gain: 1.9, stretch: 1.7 }, way: [
    { p: { power: 8.5, fold: .68, every: 3.3, rotX: 20, rotY: 0, rotZ: -28 }, eye: { yaw: 32, pitch: -2, roll: 39, dist: 1.84 } },
    { p: { power: 8.4, fold: .69, rotX: 18.5, rotY: 1.5, rotZ: -25 }, eye: { yaw: 35, pitch: -6, roll: 41, dist: 1.80 } },
    { p: { power: 8.2, fold: .70, rotX: 16.5, rotY: 3, rotZ: -21.5 }, eye: { yaw: 38, pitch: -10, roll: 41, dist: 1.76 } },
    { p: { power: 8.0, fold: .71, rotX: 13.5, rotY: 4.5, rotZ: -18 }, eye: { yaw: 40, pitch: -13, roll: 38, dist: 1.72 } },
    { p: { power: 7.8, fold: .72, rotX: 10.5, rotY: 6.5, rotZ: -14.5 }, eye: { yaw: 41, pitch: -15, roll: 34, dist: 1.70 } }] },
  RISING: { fine: { k: .006 }, pages: 264, shape: "apollonian", iter: 5, look: { gain: 3.2, rim: 2.2, side: .95, back: .04, lx: -.75, black: .016, top: 0, sharp: 3.6, ao: .9, far: .40, ly: .06 }, way: [
    { p: { k: 1.182 }, eye: { yaw: 343, pitch: -24, roll: 0, dist: 1.17 } }, { p: { k: 1.168 }, eye: { yaw: 353, pitch: -29, roll: 2, dist: 1.17 } },
    { p: { k: 1.152 }, eye: { yaw: 364, pitch: -35, roll: 4, dist: 1.18 } }, { look: { gain: 3.6 }, p: { k: 1.135 }, eye: { yaw: 377, pitch: -42, roll: 5, dist: 1.2 } }, { look: { gain: 3.9 }, p: { k: 1.115 }, eye: { yaw: 392, pitch: -50, roll: 4, dist: 1.23 } }] },
  DENSE: { fine: { scale: .022 }, pages: 312, shape: "kaleidoscopic", iter: 4, look: { gain: 1.5, stretch: 1.4 }, way: [
    { p: { scale: 2.44, offX: 1.36, offY: .70, offZ: 1.29, preX: 7, preY: -23, preZ: 13, postX: 25, postY: 3, postZ: -21 }, eye: { yaw: 50, pitch: -37, roll: 33, dist: 2.2 } },
    { p: { scale: 2.36, offX: 1.33, offY: .72, preX: 6, preY: -20, preZ: 11, postX: 22, postY: 2, postZ: -18 }, eye: { yaw: 54, pitch: -34, roll: 30, dist: 2.15 } },
    { p: { scale: 2.27, offX: 1.30, offY: .75, preX: 5, preY: -16, preZ: 9, postX: 18, postY: 1, postZ: -14 }, eye: { yaw: 60, pitch: -30, roll: 26, dist: 2.1 } },
    { p: { scale: 2.17, offX: 1.26, offY: .78, preX: 4, preY: -12, preZ: 7, postX: 14, postY: 0, postZ: -10 }, eye: { yaw: 67, pitch: -25, roll: 21, dist: 2.1 } },
    { p: { scale: 2.07, offX: 1.22, offY: .82, preX: 3, preY: -8, preZ: 5, postX: 10, postY: 0, postZ: -6 }, eye: { yaw: 75, pitch: -20, roll: 16, dist: 2.1 } }] },
  SPARSE: { fine: { cy: .022 }, pages: 264, shape: "julia", iter: 7, look: { gain: 1.6, rim: 2.0, side: .4, back: .05, top: 0, sharp: 3.0, cell: 4.4, far: 9, near: 0, halo: .004 }, way: [
    { p: { cx: -.20, cy: .62, cz: .18, cw: .18, slice: 0 }, eye: { yaw: 72, pitch: 6, roll: 9, dist: 7.2, fov: .74, x: -.4 } }, { p: { cx: -.26, cy: .50, cz: .32, cw: .30 }, eye: { yaw: 66, pitch: 8, roll: 6, x: .3 } },
    { p: { cx: -.28, cy: .34, cz: .46, cw: .42 }, eye: { yaw: 58, pitch: 10, roll: 2, x: 1.0 } }, { p: { cx: -.24, cy: .10, cz: .58, cw: .50 }, eye: { yaw: 49, pitch: 13, roll: -3, x: 1.8 } }, { p: { cx: -.16, cy: -.16, cz: .66, cw: .46 }, eye: { yaw: 40, pitch: 16, roll: -8, x: 2.6 } }] },
  LANDING: { live: { pix: .0014, steps: 70 }, fine: { size: .006 }, pages: 336, shape: "pseudoKleinian", look: { gain: 1.5 }, way: [
    { p: { boxXY: .879, boxZ: .973, size: 1.034, cx: .042, cy: .024, cz: .018, thick: .922 }, eye: { yaw: 40, pitch: 13, roll: -40, dist: .79 } },
    { p: { boxXY: .900, boxZ: .952, size: 1.050, cx: .025, cy: .010, cz: .011, thick: .930 }, eye: { yaw: 27, pitch: 4, roll: -14, dist: .79 } },
    { p: { boxXY: .921, boxZ: .930, size: 1.065, cx: .007, cy: -.003, cz: .004, thick: .939 }, eye: { yaw: 12, pitch: -5, roll: 12, dist: .79 } },
    { p: { boxXY: .925, boxZ: .938, size: 1.055, cx: .012, cy: -.004, cz: -.012, thick: .942 }, eye: { yaw: 2, pitch: -13, roll: 19, dist: .82 } }] },
  SUSPENDED: { fine: { phi: 2 }, pages: 288, shape: "mandelbulb", iter: 3, look: { gain: 2.4, wide: 1.7, side: .55, top: 0, far: 1.2 }, way: [
    { p: { power: 2, theta: 10.7, phi: -33.9, julia: .9, cx: 1.185, cy: 1.064, cz: -0.775 }, eye: { yaw: -2, pitch: -36, roll: -30, dist: 2.45 } },
    { p: { cx: 1.100, cy: 0.987, cz: -0.719 }, eye: { yaw: 3, pitch: -33, roll: -27, dist: 2.44 } },
    { p: { cx: 1.014, cy: 0.911, cz: -0.663 }, eye: { yaw: 8, pitch: -31, roll: -24, dist: 2.43 } },
    { p: { cx: 0.929, cy: 0.834, cz: -0.607 }, eye: { yaw: 13, pitch: -29, roll: -21, dist: 2.43 } },
    { p: { cx: 0.843, cy: 0.757, cz: -0.551 }, eye: { yaw: 18, pitch: -27, roll: -18, dist: 2.44 } }] },
  SLOW: { live: { steps: 44, div: 3.4 }, fine: { fold: .010 }, pages: 192, shape: "hybrid", iter: 3, look: { gain: 2.8, stretch: 1.6 }, p: { every: 4 }, way: [
    { p: { power: 7.9, fold: .80, rotX: 38, rotY: 3, rotZ: 31 }, eye: { yaw: 264, pitch: 14, roll: -25, dist: 1.78 } },
    { p: { power: 7.78, rotX: 33, rotY: 5, rotZ: 28 }, eye: { yaw: 264, pitch: 11.5, roll: -20, dist: 1.80 } },
    { p: { power: 7.65, rotX: 27, rotY: 6.6, rotZ: 25 }, eye: { yaw: 264, pitch: 9, roll: -16, dist: 1.83 } },
    { p: { power: 7.55, rotX: 23.5, rotY: 8, rotZ: 21 }, eye: { yaw: 264, pitch: 7, roll: -13, dist: 1.85 } },
    { p: { power: 7.48, rotX: 21, rotY: 9, rotZ: 18.5 }, eye: { yaw: 264, pitch: 5.5, roll: -11, dist: 1.87 } }] },
  PULSED: { fine: { phi: 1.2 }, pages: 240, shape: "mandelbulb", iter: 3, look: { gain: 2.2, stretch: 1.75 }, way: [
    { p: { power: 5, theta: -12, phi: -4, julia: .605, cx: -.04, cy: -.35, cz: 1.05 }, eye: { yaw: 208, pitch: 31, roll: -13, dist: 2.60 } },
    { p: { theta: -8, phi: -.5, julia: .59, cx: -.035, cy: -.30, cz: 1.085 }, eye: { yaw: 194, pitch: 27, roll: -7, dist: 2.45 } },
    { p: { theta: -4, phi: 3, julia: .58, cx: -.03, cy: -.26, cz: 1.12 }, eye: { yaw: 180, pitch: 24, roll: -2, dist: 2.30 } },
    { p: { theta: 0, phi: 6.5, julia: .57, cx: -.025, cy: -.21, cz: 1.14 }, eye: { yaw: 164, pitch: 20, roll: 4, dist: 2.16 } },
    { p: { theta: 4, phi: 10, julia: .56, cx: -.02, cy: -.16, cz: 1.165 }, eye: { yaw: 146, pitch: 16, roll: 10, dist: 2.04 } }] }
  };
  const LOOK = { rim: 1.75, side: .62, back: .20, top: .018, ao: 1, reach: 1, near: -.8, far: .9, gain: 1, stretch: 1, wide: 1, cell: 0, halo: .014, edge: 2.6, sharp: 2.6, lx: -.55, ly: .50, lz: .35, black: 0 };
  const MAIN = `
float map (vec3 p) { vec3 q = p; q += RIGHT * (dot(p, RIGHT) * WIDE); q.x /= STR; if (CELL > 0.) q.x -= CELL * floor(q.x / CELL + .5); vec4 tr; float it, d = fde(q, tr, it) * STEP; return d; }
float light_ (vec2 at) { vec2 e_ = vec2(abs(at.x), abs(at.y) / ASPECT); if (pow(e_.x, K_edge) + pow(e_.y, K_edge) * .92 >= 1.) return 0.; float ring; vec2 uv = moved(at, ring);
  vec3 ro = EYE, rd = normalize(FWD + FOV * (uv.x * RIGHT + uv.y * UP)); float t = .02 * SIZE, d = 1., g = 0., pix = PIX * FOV; bool hit = false; t = max(t, DIST - 2.6 * SIZE * SPAN);
  for (int i = 0; i < 300; ++i) { if (i >= STEPS) break; d = map(ro + rd * t); g += exp(-max(d, 0.) * 26. / SIZE) * min(d / SIZE, .06) * 9.; if (d < pix * t) { hit = true; break; } t += d; if (t > DIST + 4. * SIZE * SPAN) break; }
  float l = K_halo * (1. - exp(-g * .4));
  if (hit) { vec3 p = ro + rd * t; const vec2 k = vec2(1, -1); float e = max(pix * t, PIX * SIZE); vec3 n = normalize(k.xyy * map(p + k.xyy * e) + k.yyx * map(p + k.yyx * e) + k.yxy * map(p + k.yxy * e) + k.xxx * map(p + k.xxx * e) + 1e-9);
    vec3 n2 = vec3(dot(n, RIGHT), dot(n, UP), -dot(n, FWD)); float v = max(dot(n, -rd), 0.), rim = pow(1. - v, K_sharp), side = max(dot(n2, normalize(vec3(K_lx, K_ly, K_lz))), 0.), back = max(dot(n2, normalize(vec3(.70, -.10, .42))), 0.), a1 = .10 * SIZE * K_reach, a2 = .30 * SIZE * K_reach, ao = clamp(map(p + n * a1) / a1, 0., 1.) * .6 + clamp(map(p + n * a2) / a2, 0., 1.) * .4;
    float deep = smoothstep(DIST + K_far * SIZE, DIST + K_near * SIZE, t); l = (K_rim * rim + K_side * pow(side, 5.) + K_back * pow(back, 5.) + K_top * (.5 + .5 * n2.y)) * mix(1., .05 + .95 * ao * ao, K_ao) * (.16 + .84 * deep); }
  if (isnan(l) || isinf(l)) l = 0.; l = max(0., l - K_black);
  l = cut(l, at, 1.);
  float ed = pow(e_.x, K_edge) + pow(e_.y, K_edge) * .92; l = l * (1. + 1.1 * ring) + .008 * ring; return (1. - exp(-l * 3.4 * K_gain)) * smoothstep(1., .16, ed);
}`;
  /*  What a sound does to the whole picture, live and in the book alike (dance.js).  MV: moved by x, y, drawn nearer, tilted;
      RG: up to five rings, each its middle, how far out it is and how strong; CT: the one cut everything is seen through, how
      wide it is open (above .6 nothing is left of it), its slant and its height.                                          */
  const MOVE = `
uniform vec4 MV, RG[5]; uniform vec3 CT;
vec2 moved (vec2 v, out float ring) { ring = 0.; vec2 off = vec2(0); for (int i = 0; i < 5; ++i) { if (RG[i].w < .004) continue; vec2 d = (v - RG[i].xy) * vec2(1., 1.7); float r = length(d) + 1e-4, x = (r - RG[i].z) / (.045 + .05 * RG[i].z), g = exp(-x * x) * RG[i].w; ring += g; off += d / r * min(g, 1.5) * .055; }
  v -= off; float c = cos(MV.w), s = sin(MV.w); v = vec2(v.x * c + v.y * s, v.y * c - v.x * s) * (1. - MV.z); return v - MV.xy; }
float cut (float l, vec2 v, float unit) { if (CT.x > .6) return l; float co = cos(CT.y), si = sin(CT.y); vec2 c = vec2(v.x * co + v.y * si, v.y * co - v.x * si); float x = c.x / .95, e = max(0., 1. - x * x), y = c.y - CT.z, w = CT.x * pow(e, .8) * (1. + .3 * x), up = w * .42, d = max(y - up, -y - w + up), ends = smoothstep(0., .16, e) * smoothstep(.60, .30, CT.x);
  return mix(l, 0., smoothstep(-.004, .004, d)) + unit * ends * (exp(-abs(y - up) * 300.) * (.45 + .55 * e) + exp(-abs(y + w - up) * 220.) * .30) * .8; }
`;
  const NAMES = Object.keys(LOOK).filter(k => ! ["stretch", "wide", "cell"].includes(k)), BOOK = { w: 512, h: 140, across: 3, down: 8 }, ASPECT = BOOK.h / BOOK.w;
  const VERT = "#version 300 es\nvoid main () { gl_Position = vec4(float(gl_VertexID & 1) * 4. - 1., float(gl_VertexID >> 1) * 4. - 1., 0, 1); }";
  const FRAG = shape => "#version 300 es\nprecision highp float; precision highp int; out vec4 o; uniform float uP[8]; uniform int uIter, N, STEPS; uniform mat3 uRotA, uRotB; uniform vec3 EYE, FWD, RIGHT, UP; uniform vec2 PX; uniform float DIST, SIZE, FOV, STR, WIDE, SPAN, CELL, STEP, PIX; uniform float " + NAMES.map(k => "K_" + k).join(", ") + `;\n#define MAX_ITER 32\nconst float ASPECT = ${ASPECT.toFixed(5)};\n` + SHAPES[shape].glsl + MOVE + MAIN + "\nvoid main () { float s = 0.; for (int i = 0; i < N; ++i) { vec2 g = fract(vec2(.7549, .5698) * (float(i) + .5)) - .5, f = (gl_FragCoord.xy + g) / PX * 2. - 1.; s += light_(f * vec2(1., ASPECT)); } o = vec4(vec3(sqrt(s / float(N))), 1); }";
  //  the matrix of three turns, x then y then z, as the formulas want it
  const turn3 = d => { if (! d) return [1, 0, 0, 0, 1, 0, 0, 0, 1]; const [a, b, c] = d.map(v => (v || 0) * Math.PI / 180), ca = Math.cos(a), sa = Math.sin(a), cb = Math.cos(b), sb = Math.sin(b), cc = Math.cos(c), sc = Math.sin(c); return [cc * cb, sc * cb, -sb, cc * sb * sa - sc * ca, sc * sb * sa + cc * ca, cb * sa, cc * sb * ca + sc * sa, sc * sb * ca - cc * sa, cb * ca]; };
  //  how the live picture is drawn: a third as many points as the screen's, softened; looks a point, steps, how near is there
  const MOVE0 = { mv: [0, 0, 0, 0], rings: new Float32Array(20), cut: [1, 0, 0] };
  function setMove (gl, u, m) { gl.uniform4f(u.MV, ...m.mv); gl.uniform4fv(u.RG, m.rings); gl.uniform3f(u.CT, ...m.cut); }
  const LIVE = { div: 3, looks: 2, steps: 80, pix: .0028, pace: .95 };
  const cr = (a, b, c, d, f) => .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f * f + (3 * b - a - 3 * c + d) * f * f * f);
  //  a number that a state does not name is that of the state before it, and before the first the first one named
  const full = {}; function row (B) { let id = B.id; if (full[id]) return full[id]; const R = { p: {}, eye: {}, look: {} }; for (const part in R) { const keys = new Set(B.way.flatMap(s => Object.keys(s[part] || {}))); for (const k of keys) { const v = B.way.map(s => (s[part] || {})[k]), a = []; let last = (B[part] || {})[k]; if (last === undefined) last = v.find(x => x !== undefined); for (const x of v) a.push(last = x === undefined ? last : x); R[part][k] = a; } } return full[id] = R; }
  Object.keys(WAYS).forEach(k => WAYS[k].id = k);
  function at (look, q, play) {
    const B = typeof look === "string" ? WAYS[look] : look, R = row(B), n = B.way.length - 1, x = Math.max(0, Math.min(.99999, q)) * n, i = Math.floor(x), f = x - i, g = f * f * (3 - 2 * f), J = [Math.max(0, i - 1), i, i + 1, Math.min(n, i + 2)], s = { shape: B.shape, iter: B.iter, size: B.size, p: Object.assign({}, B.p), eye: Object.assign({ yaw: 0, pitch: 0, roll: 0, dist: 2, x: 0, y: 0, z: 0, fov: 1 }, B.eye), look: Object.assign({}, LOOK, B.look) };
    for (const k in R.p) s.p[k] = cr(...J.map(j => R.p[k][j]), f); for (const k in R.eye) s.eye[k] = cr(...J.map(j => R.eye[k][j]), f); for (const k in R.look) s.look[k] = R.look[k][i] + (R.look[k][i + 1] - R.look[k][i]) * g;
    s.move = MOVE0; if (play) { if (play.move) s.move = play.move; const c = (v, a, b) => Math.max(a, Math.min(b, v || 0)), fine = c(play.fine, -1, 1); for (const k in B.fine) s.p[k] += B.fine[k] * fine; s.look.sharp *= 1 + .30 * fine; for (const part of ["p", "eye", "look"]) for (const k in play[part]) s[part][k] += play[part][k]; }
    return s;
  }
  //  a shape's program; the card's driver works it out beside the page's own work, and ready () says when it is there
  function make (gl, shape) { const p = gl.createProgram(), S = [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, FRAG(shape)]].map(([t, s]) => { const x = gl.createShader(t); gl.shaderSource(x, s); gl.compileShader(x); gl.attachShader(p, x); return x; }), side = gl.getExtension("KHR_parallel_shader_compile"); gl.linkProgram(p); const P = { p, u: null, trouble: "" };
    P.ready = () => { if (P.u) return true; if (P.trouble) return false; if (side && ! gl.getProgramParameter(p, side.COMPLETION_STATUS_KHR)) return false; if (! gl.getProgramParameter(p, gl.LINK_STATUS)) { P.trouble = shape + ": " + (gl.getShaderInfoLog(S[1]) || gl.getProgramInfoLog(p) || "no program"); return false; } const u = {}, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); for (let i = 0; i < n; ++i) { const k = gl.getActiveUniform(p, i).name.replace("[0]", ""); u[k] = gl.getUniformLocation(p, k); } P.u = u; return true; }; return P; }
  //  one picture of a state into the bound target, w x h points; o: looks a point, steps of a ray, how near is there
  function draw (gl, P, s, w, h, o) {
    const u = P.u, S = SHAPES[s.shape], g = S.pack(s.p), e = s.eye, k = s.look, r = Math.PI / 180, f = (a, v) => u[a] && gl.uniform1f(u[a], v), cy = Math.cos(e.yaw * r), sy = Math.sin(e.yaw * r), cp = Math.cos(e.pitch * r), sp = Math.sin(e.pitch * r), c = Math.cos(e.roll * r), d = Math.sin(e.roll * r), F = [-sy * cp, -sp, -cy * cp], A = [cy, 0, -sy], B = [-sy * sp, cp, -cy * sp], v3 = (n, v) => u[n] && gl.uniform3f(u[n], v[0], v[1], v[2]);
    gl.useProgram(P.p); gl.viewport(0, 0, w, h); gl.uniform1fv(u.uP, g.p.map(v => Number.isFinite(v) ? v : 0)); if (u.uIter) gl.uniform1i(u.uIter, s.iter || S.iter); if (u.uRotA) gl.uniformMatrix3fv(u.uRotA, false, turn3(g.rotA)); if (u.uRotB) gl.uniformMatrix3fv(u.uRotB, false, turn3(g.rotB));
    v3("FWD", F); v3("RIGHT", A.map((v, i) => v * c + B[i] * d)); v3("UP", B.map((v, i) => v * c - A[i] * d)); v3("EYE", [e.x - F[0] * e.dist, e.y - F[1] * e.dist, e.z - F[2] * e.dist]); gl.uniform2f(u.PX, w, h); gl.uniform1i(u.N, o.looks); gl.uniform1i(u.STEPS, o.steps);
    f("DIST", e.dist); f("SIZE", s.size || S.size); f("FOV", e.fov); f("STR", k.stretch); f("WIDE", 1 / k.wide - 1); f("SPAN", Math.max(k.cell ? 3 : 1, k.stretch, k.wide)); f("CELL", k.cell); f("STEP", S.step * (o.pace || .8)); f("PIX", o.pix); for (const n of NAMES) f("K_" + n, k[n]); setMove(gl, u, s.move || MOVE0); gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  return { MOVE, MOVE0, setMove, SHAPES, WAYS, LOOK, BOOK, LIVE, at, make, draw };
})();
