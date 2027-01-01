/* FractalViewer's own shapes, beside Syn's: six spaceships and space stations, each built by repeating itself smaller.
   It also takes out of the menus the shapes of Syn's that hold nothing fractal (GONE). They can still be drawn, so what was saved with one opens as before.
   How a shape is written stands at the top of ../syn/vendor/fractal/formulas.js. This file has to be imported before ../syn/js/fractal.js, which reads the list once. */
import * as M_ from '../syn/vendor/fractal/formulas.js';

const Formulas = M_.default || globalThis.FVFormulas;
const P = (key, label, min, max, step, def, extra) => ({ key, label, min, max, step, def, group: 'Form', ...extra });
const rot = (defs, calm = [-15, 15]) => ['X', 'Y', 'Z'].map((axis, i) => P('rot' + axis, `Rotation ${axis}`, -180, 180, 0.5, defs[i], { unit: '°', group: 'Rotation', calm }));
const rad = (deg) => deg * Math.PI / 180;

/* Not fractals: one tower beside the next, one rotor above the next, one piston beside the next. Nothing in them comes back smaller. */
const GONE = ['skyline', 'turbine', 'pistons'];

/* Hull detail, shared by all six: at four sizes, each a third of the one before, ribs are raised on the surface and trenches and pits cut into it.
   q: the point, g: the distance to the smooth hull (both in q's measure), amt: how high and deep. spDetailN does it at n sizes. */
const DETAIL = `
float spCross(vec3 q) { vec3 e = abs(1.0 - 3.0 * abs(mod(q, 2.0) - 1.0)); return (min(max(e.x, e.y), min(max(e.y, e.z), max(e.z, e.x))) - 1.0) / 3.0; }
float spDetailN(vec3 q, float g, float amt, int n) {
  if (amt <= 0.0) return g;
  if (g > amt) return g - 0.45 * amt;
  float sc = 1.0;
  for (int k = 0; k < 9; k++) {
    if (k >= n) break;
    float h = 0.3 * amt / sc;
    g = min(g, max(-spCross(q * sc + vec3(0.7, 0.3, 1.1)) / sc, g - h));
    g = max(g, min(spCross(q * sc) / sc, g + h));
    sc *= 3.0;
  }
  return g;
}
float spDetail(vec3 q, float g, float amt) { return spDetailN(q, g, amt, 4); }`;

const SPACE = [
  {
    iterName: 'Generations of wheels',
    id: 'wheelStation', name: 'Wheel Station',
    blurb: 'A ring on spokes round a spindle, with a smaller wheel above and below it, and smaller ones again on theirs. The hull of every ring is cut through like a sponge.',
    size: 1.7, step: 0.6, iter: { min: 1, max: 7, def: 5 }, camera: { dist: 4.6, pitch: 24, yaw: 30 },
    params: [
      P('spokes', 'Spokes', 2, 12, 1, 6),
      P('ring', 'Ring thickness', 0.04, 0.3, 0.002, 0.12, { calm: [0.09, 0.17] }),
      P('tall', 'Ring height', 0.4, 2.5, 0.01, 0.9, { calm: [0.7, 1.3] }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.7, { calm: [0.45, 0.9], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' }),
      P('spin', 'Spin', -180, 180, 0.5, 0, { unit: '°', hint: 'Turns the wheels, each the other way from the one it sits on.' }),
      P('windows', 'Openings', 0, 1, 0.005, 0.72, { calm: [0.55, 0.85], hint: 'How much of the hull is cut away.' }),
      P('ratio', 'Shrink', 1.4, 3.5, 0.005, 1.9, { calm: [1.7, 2.3], hint: 'How much smaller the next wheels are.' }),
      P('gap', 'Distance', 0.3, 1.6, 0.005, 0.8, { calm: [0.65, 1] })
    ],
    pack: (v) => ({ p: [Math.round(v.spokes), v.ring, 1.6 - v.windows, v.ratio, v.gap, v.detail, rad(v.spin), v.tall] }),
    glsl: `${DETAIL}
float whBox(vec2 p, vec2 b) { vec2 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0); }
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float sp = max(uP[0], 2.0), w = uP[1], open = uP[2], s = uP[3], gap = uP[4], hub = 0.07, tall = uP[7];
  float n = floor(3.14159265 / w + 0.5), dr = 1.0, d = 1e9, dir = 1.0;
  trap = vec4(1e9); it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float r = length(z.xz), a = atan(z.z, z.x) + uP[6] * dir;
    float ring = whBox(vec2(r - 1.0, z.y), vec2(w, w * tall));
    // the ring laid out flat, and a sponge cut through it: openings in openings
    vec3 q = vec3(a * n / 3.14159265, (r - 1.0) / w, z.y / (w * tall));
    float sc = 1.0, cut = -1e9;
    for (int k = 0; k < 3; k++) {
      vec3 c = mod(q * sc, 2.0) - 1.0; sc *= 3.0;
      vec3 e = abs(1.0 - 3.0 * abs(c));
      cut = max(cut, (min(max(e.x, e.y), min(max(e.y, e.z), max(e.z, e.x))) - open) / sc);
    }
    float ws = w * min(1.0, tall) * 0.8;
    ring = max(spDetail(q * 3.0 + 0.4, ring / ws * 3.0, uP[5]) * ws / 3.0, cut * ws);
    float ss = 6.2831853 / sp, aa = mod(a + 0.5 * ss, ss) - 0.5 * ss;
    float spoke = max(length(vec2(z.y, r * sin(aa))) - 0.3 * w, r - 1.0);
    float axle = max(r - hub, abs(z.y) - gap);
    float core = spDetail(z * 9.0, max(r - 2.4 * hub, abs(z.y) - 1.4 * w * tall) * 9.0, uP[5]) / 9.0;
    float g = min(min(ring, spoke), min(axle, core));
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), r * r));
    // a smaller wheel above and one below, on the same spindle
    z.y = abs(z.y) - gap;
    z *= s; dr *= s; dir = -dir;
  }
  return d;
}`
  },
  {
    iterName: 'Generations of girders',
    id: 'solarArray', name: 'Solar Array',
    blurb: 'A girder with a girder across each end, and one across each end of those: a branching frame of modules and solar panels that fills space the further it goes.',
    size: 2.0, step: 0.7, iter: { min: 1, max: 9, def: 6 }, camera: { dist: 5.2, pitch: 28, yaw: 32 },
    params: [
      P('ratio', 'Shrink', 1.15, 2.4, 0.005, 1.62, { calm: [1.45, 1.8], hint: 'How much smaller the next girders are.' }),
      P('beam', 'Girder', 0.01, 0.12, 0.001, 0.024, { calm: [0.018, 0.035] }),
      P('panel', 'Panel width', 0, 0.6, 0.005, 0.22, { calm: [0.14, 0.32], hint: 'Zero leaves the bare frame.' }),
      P('span', 'Panel length', 0.1, 0.95, 0.005, 0.6, { calm: [0.45, 0.75] }),
      P('module', 'Modules', 0, 0.3, 0.002, 0.075, { calm: [0.05, 0.11] }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.7, { calm: [0.45, 0.9], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' }),
      ...rot([0, 0, 0])
    ],
    pack: (v) => ({ p: [v.ratio, v.beam, v.panel, v.span, v.module, v.detail, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
    glsl: `${DETAIL}
float solBox(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0], e = uP[1], pw = uP[2], pl = uP[3], md = uP[4];
  float dr = 1.0, d = 1e9;
  trap = vec4(1e9); it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    vec3 q = abs(z);
    float g = solBox(z, vec3(1.0, e, e));
    g = min(g, length(q - vec3(1.0, 0.0, 0.0)) - 1.7 * e);
    if (md > 0.0) { vec2 c = vec2(length(z.yz) - md, q.x - 2.2 * md); g = min(g, min(max(c.x, c.y), 0.0) + length(max(c, 0.0)) - 0.2 * md); }
    g = spDetail(z / (4.0 * e), g / (4.0 * e), uP[5]) * 4.0 * e;
    if (pw > 0.0) {
      // a wing of panels on each side of the girder, in strips
      float pan = solBox(vec3(q.x - 0.5 - 0.5 * md, q.y - 2.5 * e - pw, z.z), vec3(0.5 * pl, pw, 0.006));
      float strip = abs(fract(z.x * 8.0 / max(pl, 0.1)) - 0.5);
      g = min(g, max(pan, 0.012 - strip * max(pl, 0.1) / 8.0));
    }
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(q, dot(z, z)));
    // out to either end, and the next girder lies across
    z.x = q.x - 1.0;
    z = uRotA * z.zxy;
    z *= s; dr *= s;
  }
  return d;
}`
  },
  {
    iterName: 'Generations of wedges',
    id: 'cruiser', name: 'Dagger Cruiser',
    blurb: 'A long wedge of a warship. On its deck stand three smaller wedges, on each of those three more: decks, towers and turrets all the way down.',
    size: 1.4, step: 0.7, iter: { min: 1, max: 8, def: 6 }, camera: { dist: 3.1, pitch: 30, yaw: 58, ty: 0.12 },
    params: [
      P('ratio', 'Shrink', 1.8, 4.5, 0.005, 2.5, { calm: [2.2, 3], hint: 'How much smaller the wedges on the deck are.' }),
      P('wide', 'Width', 0.2, 1.2, 0.005, 0.62, { calm: [0.5, 0.78] }),
      P('thick', 'Thickness', 0.05, 0.6, 0.002, 0.17, { calm: [0.12, 0.25] }),
      P('engines', 'Engines', 0, 1, 0.005, 0.6, { calm: [0.4, 0.8] }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.7, { calm: [0.45, 0.9], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' }),
      P('back', 'Towards the stern', -0.3, 0.9, 0.005, 0.36, { calm: [0.25, 0.5], hint: 'Where on the deck the smaller ones stand.' }),
      P('rise', 'Raised', -0.2, 0.4, 0.002, 0.19, { calm: [0.15, 0.23] }),
      P('apart', 'Apart', 0, 0.4, 0.002, 0.16, { calm: [0.11, 0.2] })
    ],
    pack: (v) => ({ p: [v.ratio, v.wide, v.thick, v.back, v.rise, v.apart, v.engines, v.detail] }),
    glsl: `${DETAIL}
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0], W = uP[1], H = uP[2];
  float dr = 1.0, d = 1e9;
  trap = vec4(1e9); it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float az = abs(z.z), ay = abs(z.y);
    // the wedge: bow at x = 1, stern at x = -1
    float side = ((z.x - 1.0) * W + az * 2.0) / sqrt(W * W + 4.0), deck = ((z.x - 1.0) * H + ay * 2.0) / sqrt(H * H + 4.0);
    float g = max(max(side, deck), -z.x - 1.0);
    g = spDetail(z * 3.5, g * 3.5, uP[7] * clamp(1.6 - 1.6 * z.x, 0.1, 1.0)) / 3.5;
    if (uP[6] > 0.0) {
      // three engine bells in the stern
      float er = uP[6] * H * 0.75, ez = abs(az - 0.3 * W) - 0.3 * W, er2 = length(vec2(z.y, ez));
      float bell = max(max(er2 - er * (1.0 + 0.25 * (-z.x - 1.0) / er), abs(z.x + 1.0 + 0.6 * er) - 0.6 * er), 0.72 * er - er2 + max(0.0, z.x + 1.0));
      g = min(g, bell);
    }
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), dot(z, z)));
    // three smaller ones on the deck: one amidships and one to each side
    z.z = abs(az - uP[5]) - uP[5];
    z.x += uP[3]; z.y -= uP[4];
    z *= s; dr *= s;
  }
  return d;
}`
  },
  {
    iterName: 'Generations of ships',
    id: 'fleet', name: 'Fleet',
    blurb: 'A ship leading four smaller ships, each leading four of its own: an armada in formation, laid out as a pyramid of pyramids.',
    size: 2.4, step: 0.75, iter: { min: 1, max: 8, def: 6 }, camera: { dist: 8, pitch: 28, yaw: 50, tx: -1.9 },
    params: [
      P('ratio', 'Shrink', 1.5, 3.5, 0.005, 2, { calm: [1.8, 2.3], hint: 'How much smaller the ships that follow are.' }),
      P('wide', 'Ship width', 0.15, 1.2, 0.005, 0.5, { calm: [0.38, 0.65] }),
      P('back', 'Behind', 0.3, 3, 0.005, 1.55, { calm: [1.3, 1.9] }),
      P('side', 'To the side', 0, 2.5, 0.005, 1.0, { calm: [0.8, 1.3] }),
      P('stack', 'Above and below', 0, 1.5, 0.005, 0.4, { calm: [0.2, 0.6], hint: 'Zero keeps the whole fleet in one plane.' }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.6, { calm: [0.4, 0.85], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' }),
      ...rot([0, 0, 0], [-10, 10])
    ],
    pack: (v) => ({ p: [v.ratio, v.wide, v.back, v.side, v.stack, v.detail, 0, 0], rotA: [v.rotX, v.rotY, v.rotZ] }),
    glsl: `${DETAIL}
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0], W = uP[1], H = 0.3 * uP[1];
  float dr = 1.0, d = 1e9;
  trap = vec4(1e9); it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float az = abs(z.z), ay = abs(z.y);
    // a dart: bow at x = 1, with a notched stern, a spine and a fin on each wing
    float side = ((z.x - 1.0) * W + az * 2.0) / sqrt(W * W + 4.0), deck = ((z.x - 1.0) * H + ay * 2.0) / sqrt(H * H + 4.0);
    float g = max(max(side, deck), -z.x - 1.0 + 0.6 * (0.5 * W - abs(az - 0.5 * W)));
    g = min(g, max(length(vec2(ay, az)) - 0.55 * H * (1.0 - 0.45 * z.x), abs(z.x + 0.15) - 0.95));
    g = min(g, max(max(abs(az - 0.7 * W) - 0.012, ay - 0.55 * W * (0.1 - z.x)), max(-z.x - 0.95, z.x + 0.35)));
    g = spDetail(z * 4.0, g * 4.0, uP[5] * clamp(1.6 - 1.6 * z.x, 0.1, 1.0)) / 4.0;
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), dot(z, z)));
    // four that follow: behind, to either side, above and below
    z = vec3(z.x + uP[2], ay - uP[4], az - uP[3]);
    z = uRotA * z;
    z *= s; dr *= s;
  }
  return d;
}`
  },
  {
    iterName: 'Generations of dishes',
    id: 'battleMoon', name: 'Battle Moon',
    blurb: 'An armoured moon of a battle station: a great dish with a ring of smaller dishes round it and smaller ones round those, trenches beside trenches, and hull panels sunk in panels.',
    size: 1.2, step: 0.6, iter: { min: 1, max: 6, def: 4 }, camera: { dist: 3.3, pitch: 22, yaw: 80 },
    params: [
      P('levels', 'Detail levels (Heavy)', 1, 7, 1, 3, { hint: 'From simple to super detailed: how many times panels, trenches and ribs come back smaller. Each step costs speed.' }),
      P('around', 'Dishes round a dish', 2, 10, 1, 5),
      P('dish', 'Dish', 0.1, 0.8, 0.002, 0.36, { calm: [0.28, 0.46], hint: 'How large the great dish is.' }),
      P('ratio', 'Shrink', 1.6, 5, 0.005, 2.6, { calm: [2.2, 3.2], hint: 'How much smaller the dishes round a dish are.' }),
      P('place', 'Dish placed', -180, 180, 0.5, 38, { unit: '°', calm: [20, 60], hint: 'How far from the top the great dish sits.' }),
      P('trench', 'Trench width', 0, 0.3, 0.001, 0.05, { calm: [0.035, 0.07] }),
      P('depth', 'Trench depth', 0, 0.2, 0.001, 0.09, { calm: [0.06, 0.12] }),
      P('panels', 'Panels', 0.12, 0.7, 0.002, 0.34, { calm: [0.26, 0.44], hint: 'A third is the classic carpet.' }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.8, { calm: [0.5, 0.95], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' })
    ],
    // two whole numbers share the first place: there are only eight
    pack: (v) => ({ p: [Math.round(v.around) + Math.round(v.levels) / 16, v.dish, v.ratio, v.trench, v.depth, v.panels, v.detail, rad(v.place)] }),
    glsl: `${DETAIL}
float fde(vec3 p, out vec4 trap, out float it) {
  float m = max(floor(uP[0] + 0.01), 2.0), rr = uP[1], s = uP[2];
  int lev = int(fract(uP[0] + 0.01) * 16.0 + 0.5);
  float r = length(p);
  it = 0.0; trap = vec4(abs(p), 1.0);
  if (r > 1.3) return r - 1.12;
  vec3 n = p / max(r, 1e-6), a = abs(n);
  // the ball as the six faces of a cube, and on each a carpet of sunken panels: panels in panels
  vec2 t = a.x >= a.y && a.x >= a.z ? n.yz / a.x : a.y >= a.z ? n.xz / a.y : n.xy / a.z;
  t = atan(t) * 1.2732395;
  float g = r - 1.0, sc = 1.0, lv = 0.0;
  for (int k = 0; k < 8; k++) {
    if (k >= lev) break;
    vec2 b = abs(t);
    float h = (max(b.x, b.y) - uP[5]) / sc;
    if (h < 0.0) lv = float(k + 1);
    g = max(g, min(-h * r * 0.55, g + 0.05 / sc));
    t = mod(t * 3.0 + 1.0, 2.0) - 1.0; sc *= 3.0;
  }
  g = spDetailN(p * 7.0, g * 7.0, uP[6], lev + 1) / 7.0;
  // trenches round it: one at the equator, thinner ones either side, thinner again beside those
  float q = asin(clamp(n.y, -1.0, 1.0)) / 1.5707963; sc = 1.0;
  for (int k = 0; k < 9; k++) {
    if (k > lev) break;
    float h = (abs(q) - uP[3]) / sc;
    g = max(g, min(-h * r * 1.2, g + uP[4] / sc));
    q = mod(q * 3.0 + 1.0, 2.0) - 1.0; sc *= 3.0;
  }
  // the dishes: each a hollow with a ball at its bottom, and a ring of smaller dishes round its rim
  vec3 z = p;
  float c0 = cos(uP[7]), s0 = sin(uP[7]);
  z.xy = vec2(z.x * c0 - z.y * s0, z.x * s0 + z.y * c0);
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float sr = sin(rr), Rd = 1.7 * sr, h = cos(rr) + sqrt(Rd * Rd - sr * sr);
    float dish = Rd - length(z - vec3(0.0, h, 0.0));
    if (dish > g) { g = dish; it = float(i + 1) / float(uIter + 1); lv = 4.0 + float(i); }
    float ball = length(z - vec3(0.0, h - Rd, 0.0)) - 0.16 * sr;
    if (ball < g) { g = ball; it = 1.0; }
    float cs = 6.2831853 / m, ca = mod(atan(z.z, z.x) + 0.5 * cs, cs) - 0.5 * cs, rx = length(z.xz);
    z.xz = rx * vec2(cos(ca), sin(ca));
    float nr = rr / s, ang = (rr + nr) * 1.12, c1 = cos(ang), s1 = sin(ang);
    z.xy = vec2(z.x * c1 - z.y * s1, z.x * s1 + z.y * c1);
    rr = nr;
  }
  trap = vec4(abs(p) * (0.5 + 0.12 * min(lv, 9.0)), 0.1 + 0.11 * min(lv, 9.0));
  return g;
}`
  },
  {
    iterName: 'Generations of saucers',
    id: 'mothership', name: 'Mothership',
    blurb: 'A saucer with a ring of smaller saucers round its rim, each with a ring of its own. Every hull is divided into plates, and the plates into smaller plates.',
    size: 1.9, step: 0.6, iter: { min: 1, max: 6, def: 5 }, camera: { dist: 6.3, pitch: 34, yaw: 20 },
    params: [
      P('around', 'Saucers round it', 2, 12, 1, 6),
      P('ratio', 'Shrink', 2, 6, 0.005, 3.2, { calm: [2.8, 3.8], hint: 'How much smaller the saucers round the rim are.' }),
      P('thick', 'Thickness', 0.08, 0.7, 0.002, 0.22, { calm: [0.16, 0.32] }),
      P('dome', 'Dome', 0, 0.6, 0.002, 0.28, { calm: [0.2, 0.38] }),
      P('detail', 'Ribs and trenches', 0, 1, 0.005, 0.7, { calm: [0.45, 0.9], hint: 'How high the ribs stand and how deep the trenches are cut, on every hull.' }),
      P('gap', 'Distance', 0, 1.2, 0.005, 0.35, { calm: [0.25, 0.5] }),
      P('lift', 'Lifted', -0.8, 0.8, 0.005, 0.12, { calm: [-0.1, 0.3] }),
      P('tilt', 'Tilt', -90, 90, 0.5, 14, { unit: '°', calm: [0, 30] })
    ],
    pack: (v) => ({ p: [v.ratio, Math.round(v.around), v.thick, v.dome, v.gap, v.lift, rad(v.tilt), v.detail] }),
    glsl: `${DETAIL}
float fde(vec3 p, out vec4 trap, out float it) {
  vec3 z = p;
  float s = uP[0], m = max(uP[1], 2.0), h = uP[2], dome = uP[3];
  float R = (1.0 + h * h) / (2.0 * h), dr = 1.0, d = 1e9;
  float ct = cos(uP[6]), st = sin(uP[6]);
  trap = vec4(1e9); it = 0.0;
  for (int i = 0; i < MAX_ITER; i++) {
    if (i >= uIter) break;
    float r = length(z.xz), a = atan(z.z, z.x), ay = abs(z.y);
    // a lens: two shallow caps, rim to rim
    float g = length(vec2(r, ay + R - h)) - R;
    // plates: rings and spokes of seams, then twice as many half as deep, and again
    float f = 4.0, seam = 0.0;
    for (int k = 0; k < 3; k++) {
      float ringS = abs(fract(r * f + 0.5) - 0.5) / f, spokeS = abs(fract(a * m * f * 0.5 / 6.2831853 + 0.5) - 0.5) * 6.2831853 / (m * f * 0.5) * r;
      seam += smoothstep(0.02 / f, 0.0, min(ringS, spokeS)) / f;
      f *= 2.0;
    }
    g += 0.06 * uP[7] * seam;
    g = spDetail(z * 4.5, g * 4.5, uP[7]) / 4.5;
    g = min(g, length(vec2(r - 1.0, z.y)) - 0.035);
    if (dome > 0.0) { g = min(g, length(z - vec3(0.0, 0.55 * h, 0.0)) - dome); g = min(g, max(length(vec2(r, z.y + 0.9 * h)) - 0.5 * dome, -z.y - h - 0.25 * dome)); }
    if (g / dr < d) { d = g / dr; it = float(i) / float(uIter); }
    trap = min(trap, vec4(abs(z), r * r));
    // the smaller ones: set round the rim, lifted and tipped outwards
    float cs = 6.2831853 / m, ca = mod(a + 0.5 * cs, cs) - 0.5 * cs;
    z.xz = r * vec2(cos(ca), sin(ca));
    z.x -= 1.0 + uP[4] + 1.0 / s; z.y -= uP[5];
    z.xy = mat2(ct, st, -st, ct) * z.xy;
    z *= s; dr *= s;
  }
  return d;
}`
  }
];

// ---------- into Syn's list ----------
const CAT = { id: 'space', label: 'Spaceships' }, mine = Object.fromEntries(SPACE.map((f) => [f.id, f])), get = Formulas.get;
if (!Formulas.CATEGORIES.some((c) => c.id === CAT.id)) {
  Formulas.CATEGORIES.unshift(CAT);
  for (const id of GONE) { const i = Formulas.FORMULAS.findIndex((f) => f.id === id); if (i >= 0) Formulas.FORMULAS.splice(i, 1); }
  for (const f of SPACE) { f.cat = CAT.id; Formulas.FORMULAS.push(f); }
  // Syn's own look-ups keep a list made before these came, so they are asked here first
  Formulas.get = (id) => mine[id] || get(id);
  Formulas.defaults = (id) => Object.fromEntries(Formulas.get(id).params.map((p) => [p.key, p.def]));
  Formulas.resolveParams = (id, values) => Object.fromEntries(Formulas.get(id).params.map((p) => [p.key, Formulas.clampParam(p, values ? values[p.key] : undefined)]));
  Formulas.pack = (id, values) => { const f = Formulas.get(id), k = f.pack(Formulas.resolveParams(f.id, values)); return { p: k.p.map((x) => (Number.isFinite(x) ? x : 0)), rotA: Formulas.rotMat3(k.rotA), rotB: Formulas.rotMat3(k.rotB) }; };
}

/* What Syn calls Detail, how many times a shape repeats itself, has a name of its own on these: they have other sliders for detail. */
export const iterName = (id) => mine[id]?.iterName || 'Detail';

/* The colours a new shape is first shown in (the ready-made colours of Syn). */
export const WORN = { wheelStation: 'nocturne', solarArray: 'deepsea', cruiser: 'rustteal', fleet: 'arctic', battleMoon: 'bunker', mothership: 'neon' };

// ---------- the small pictures ----------
/* One picture of every shape in the menu, in the menu's order (shapes.jpg, made by scripts/shape-sheet.cjs). */
const N = 128, ACROSS = 6, order = Formulas.grouped().map((g) => g.formula.id), made = new Map();
let sheet = null;
export function shapeFace(id) {
  if (!made.has(id)) {
    const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = c.height = N; g.fillStyle = '#241b3f'; g.fillRect(0, 0, N, N); made.set(id, c);
    sheet ||= (async () => { const i = new Image(); i.src = new URL('../shapes.jpg', import.meta.url).href; await i.decode(); return i; })().catch(() => null);
    const n = order.indexOf(id);
    c.ready = sheet.then((i) => { if (i && n >= 0) g.drawImage(i, n % ACROSS * N, Math.floor(n / ACROSS) * N, N, N, 0, 0, N, N); });
  }
  return made.get(id);
}
