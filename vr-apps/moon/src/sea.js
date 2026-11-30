/* The Pacific under the capsule (chapter 12, and the low end of chapter 11).
 *
 * The owner, 29 November: "the ocean ... with clear visible waves when the capsule is far (20 km) above sea level".
 * The old disc sized its waves to the height, not to metres. This one is water in metres:
 *
 * - A polar grid round the point under the capsule, rings spaced geometrically from half a metre to the horizon,
 *   bent down by r^2 / 2R so its rim meets the true horizon (and the Earth's own picture beyond it).
 * - The surface is a sum of directional sine waves, from a swell of 150 m down to ripples of 15 cm (the slopes of a
 *   sea under a 6 m/s wind). Each wave is faded out where it is shorter than a few pixels (its footprint, fwidth),
 *   and its slope is moved into the roughness of the Sun's reflection instead: from high up the sea is smooth with a
 *   broad, soft path of light; nearer, the swell and the chop come out. Their phases are worked out here in double
 *   precision (k . offset - w t), the offset being the capsule's drift, so the pattern does not follow you.
 * - Light: the Sun's glitter (a Beckmann reflection of the right width), the sky reflected (Fresnel), the deep
 *   water's own blue, then the air between you and it from the sky table, and the same tone curve as the sky and the
 *   Earth (earth.js), so haze and horizon match.
 * - Near the capsule the long waves move the surface itself, and it writes depth, so the capsule sits in the water.
 * - At the splash: a ring of foam round the capsule, and the green sea-dye marker spreading over the next minute.
 *
 *   const sea = makeSea(outside.shared);  outside.near.add(sea.mesh);
 *   sea.update(w, sunWorld, t, dt)     every frame (w: the flight's state: alt, up, v); returns nothing
 *   sea.heightAt(x, y), sea.slopeAt(x, y)   the long waves only, in metres, in the sea's own frame (for the capsule)
 *   sea.splash(t)                       the moment of the splash (foam, dye)
 * Frame: the capsule at the origin; the sea's own frame is x, y across the water, z up (sea.axes). */
import * as THREE from 'three';
import { SKY_GLSL, DISPLAY } from './earth.js?v=43';

const RE = 6371000, G = 9.81;
/* the waves: [wavelength m, slope amplitude (a k), direction (radians from the wind)] */
const WAVES = [
  [152, 0.030, 0.35], [97, 0.034, -0.25], [61, 0.045, 0.1], [37, 0.06, -0.45], [23, 0.07, 0.55], [14, 0.075, -0.15],
  [8.3, 0.08, 0.3], [5.1, 0.08, -0.6], [3.1, 0.08, 0.05], [1.9, 0.075, 0.7], [1.15, 0.07, -0.35], [0.7, 0.065, 0.45],
  [0.42, 0.06, -0.1], [0.26, 0.055, 0.8], [0.16, 0.05, -0.7]
];
const N = WAVES.length;
const WIND = 0.6;                                            /* the wind's direction in the sea's frame (radians) */
const SIGMA2 = 0.034;                                        /* Cox and Munk: the mean square slope at 6 m/s */
const K = WAVES.map(([l]) => 2 * Math.PI / l), A = WAVES.map(([, s], i) => s / K[i]), DIR = WAVES.map(([, , d]) => [Math.cos(WIND + d), Math.sin(WIND + d)]);
const OMEGA = K.map(k => Math.sqrt(G * k));

const VS = /* glsl */`
#define N ${N}
uniform vec4 uW[N];           /* kx, ky, phase, amplitude */
uniform float uRmax, uR0, uCurv, uNearAmp;
varying vec3 vWorld; varying vec2 vXY; varying float vR;
void main() {
  float u = position.z, r = u <= 0.0 ? 0.0 : uR0 * pow(uRmax / uR0, u);
  vec2 xy = position.xy * r;
  /* the long waves lift the surface near the capsule (where they are a few metres of a few tens of metres) */
  float h = 0.0;
  for (int i = 0; i < 7; i++) { float kl = length(uW[i].xy); float fade = 1.0 - smoothstep(30.0 / kl, 120.0 / kl, r); h += uW[i].w * sin(dot(uW[i].xy, xy) + uW[i].z) * fade; }
  h *= uNearAmp;
  vec3 p = vec3(xy, h - r * r * uCurv);
  vXY = xy; vR = r;
  vec4 wp = modelMatrix * vec4(p, 1.0); vWorld = wp.xyz;
  gl_Position = projectionMatrix * viewMatrix * wp;
}`;

const FS = /* glsl */`
#define N ${N}
uniform vec4 uW[N];
uniform vec3 uX, uY, uZ;          /* the sea's own axes in the world */
uniform float uRmax, uK, uSigma2, uSunI, uFoam, uFoamR, uDye, uDyeR, uT;
varying vec3 vWorld; varying vec2 vXY; varying float vR;
${SKY_GLSL}
${DISPLAY}
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y); }
void main() {
  if (vR > uRmax) discard;
  /* the size of a pixel on the water, in metres */
  float fp = max(length(fwidth(vXY)), 1e-4);
  /* the slopes of the waves that can be seen here; the rest go into the roughness */
  vec2 grad = vec2(0.0); float hidden = 0.0, crest = 0.0;
  for (int i = 0; i < N; i++) {
    float kl = length(uW[i].xy), lam = 6.2831853 / kl, s = uW[i].w * kl;
    float vis = smoothstep(2.5 * fp, 7.0 * fp, lam);
    if (vis < 0.002) { hidden += 0.5 * s * s; continue; }         /* (too fine to see here: no need to work it out) */
    float ph = dot(uW[i].xy, vXY) + uW[i].z;
    grad += vis * uW[i].w * cos(ph) * uW[i].xy;
    hidden += (1.0 - vis) * 0.5 * s * s;
    crest += vis * s * sin(ph);
  }
  /* the roughness: the slopes too small to see (all of them sum to Cox and Munk's 0.034 at 6 m/s), and a floor */
  float sig2 = clamp(hidden + 0.007, 0.007, uSigma2 + 0.006);
  /* a little unevenness in the chop, so the sum of sines does not read as a pattern (faded where it is too fine) */
  vec2 q = vXY * 0.37 + vec2(uT * 0.11, -uT * 0.07);
  float e = 0.02, nb = vnoise(q), nbx = vnoise(q + vec2(e, 0.0)), nby = vnoise(q + vec2(0.0, e));
  vec2 q2 = vXY * 1.3 - vec2(uT * 0.23, uT * 0.17);
  float nc = vnoise(q2), ncx = vnoise(q2 + vec2(e, 0.0)), ncy = vnoise(q2 + vec2(0.0, e));
  grad += (vec2(nbx - nb, nby - nb) / e * 0.37 * 0.06) * smoothstep(0.4, 1.2, 2.7 / fp)
        + (vec2(ncx - nc, ncy - nc) / e * 1.3 * 0.025) * smoothstep(0.4, 1.2, 0.77 / fp);
  vec3 nL = normalize(vec3(-grad, 1.0));
  vec3 n = normalize(nL.x * uX + nL.y * uY + nL.z * uZ);
  vec3 V = normalize(cameraPosition - vWorld), L = normalize(uSunDir);
  float nv = max(dot(n, V), 0.02), nl = dot(n, L);
  /* the Sun: Beckmann microfacets on the mean surface (n), Fresnel at the half-angle */
  vec3 H = normalize(L + V);
  float ch = max(dot(n, H), 1e-3), ch2 = ch * ch, t2 = (1.0 - ch2) / ch2;
  float D = exp(-t2 / sig2) / (3.14159265 * sig2 * ch2 * ch2);
  float F = 0.02 + 0.98 * pow(1.0 - max(dot(V, H), 0.0), 5.0);
  float sunT = skyLookup(L).a;
  vec3 sunCol = vec3(1.0, 0.96, 0.9) * uSunI * sunT;
  vec3 spec = sunCol * F * D * step(0.0, nl) / (4.0 * nv);
  /* the sky in the water: the reflected ray's sky (never below the horizon), by Fresnel */
  vec3 R = reflect(-V, n); R = normalize(R + uUp * max(0.0, 0.02 - dot(R, uUp)));
  float Fv = 0.02 + 0.98 * pow(1.0 - nv, 5.0);
  vec3 skyR = skyLookup(R).rgb;
  /* the deep water's own light, from the Sun and the sky going into it */
  float mu = max(dot(uUp, L), 0.0);
  vec3 body = vec3(0.002, 0.009, 0.022) * (uSunI * sunT * mu * 0.35 + 1.2) * (1.0 - Fv);
  vec3 col = body + skyR * Fv + spec;
  /* white water: crests of the chop, and at the splash a ring of foam round the capsule; the green dye spreading */
  float r = length(vXY);
  float fn = vnoise(vXY * 1.7 + uT * 0.2) * 0.6 + vnoise(vXY * 5.3 - uT * 0.3) * 0.4;
  float foam = uFoam * (1.0 - smoothstep(uFoamR * 0.45, uFoamR, r + (fn - 0.5) * 2.2)) * smoothstep(0.25, 0.65, fn + 0.2 * uFoam);
  float dn = vnoise(vXY * 0.11 + 3.0) * 0.7 + vnoise(vXY * 0.37) * 0.3;
  float dye = uDye * (1.0 - smoothstep(uDyeR * 0.3, uDyeR, r * (0.6 + 0.9 * dn))) * smoothstep(0.2, 0.6, vnoise(vXY * 0.6 + 7.0) + 0.3);
  vec3 lit = vec3(uSunI * sunT * mu * 0.3 + 1.0) * 0.5;
  col = mix(col, vec3(0.06, 0.42, 0.1) * lit * 0.5 + skyR * Fv, dye * 0.6);
  col = mix(col, vec3(0.92, 0.95, 0.97) * lit, clamp(foam, 0.0, 1.0));
  /* the air between: the same table as the sky and the Earth */
  vec4 s = skyLookup(-V);
  col = col * s.a + s.rgb * 0.8;                     /* (a little less of the air's light: the open sea reads too pale otherwise) */
  float edge = 1.0 - smoothstep(0.88, 1.0, vR / uRmax);
  gl_FragColor = vec4(display(col), uK * edge);
}`;

export function makeSea(shared) {
  /* the grid: rings (u: 0 the middle, 1 the rim) by segments */
  const RINGS = 90, SEG = 128, pos = [], idx = [];
  pos.push(0, 0, 0);
  for (let j = 1; j <= RINGS; j++) { const u = (j - 1) / (RINGS - 1); for (let i = 0; i < SEG; i++) { const a = i / SEG * Math.PI * 2; pos.push(Math.cos(a), Math.sin(a), u); } }
  for (let i = 0; i < SEG; i++) idx.push(0, 1 + i, 1 + (i + 1) % SEG);
  for (let j = 0; j < RINGS - 1; j++) for (let i = 0; i < SEG; i++) {
    const a = 1 + j * SEG + i, b = 1 + j * SEG + (i + 1) % SEG, c = a + SEG, d = b + SEG; idx.push(a, c, b, b, c, d);
  }
  const geo = new THREE.BufferGeometry(); geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); geo.setIndex(idx);
  const U = {
    ...shared,
    uW: { value: Array.from({ length: N }, () => new THREE.Vector4()) },
    uX: { value: new THREE.Vector3(1, 0, 0) }, uY: { value: new THREE.Vector3(0, 1, 0) }, uZ: { value: new THREE.Vector3(0, 0, 1) },
    uRmax: { value: 5000 }, uR0: { value: 0.5 }, uCurv: { value: 0.5 / RE }, uNearAmp: { value: 1 },
    uK: { value: 0 }, uSigma2: { value: SIGMA2 }, uSunI: { value: 20 }, uT: { value: 0 },
    uFoam: { value: 0 }, uFoamR: { value: 1 }, uDye: { value: 0 }, uDyeR: { value: 1 }
  };
  const mat = new THREE.ShaderMaterial({ uniforms: U, vertexShader: VS, fragmentShader: FS, transparent: true, depthWrite: true });
  mat.extensions = { derivatives: true };
  const mesh = new THREE.Mesh(geo, mat);
  mesh.frustumCulled = false; mesh.renderOrder = -20; mesh.visible = false;
  const off = [0, 0];                         /* where the capsule is over the water, in the sea's own frame (metres) */
  const ax = { x: new THREE.Vector3(), y: new THREE.Vector3(), z: new THREE.Vector3() }, _m = new THREE.Matrix4(), _v = new THREE.Vector3();
  let splashAt = null, lastT = null;
  const phase = (i, t) => ((K[i] * (DIR[i][0] * off[0] + DIR[i][1] * off[1]) - OMEGA[i] * t) % (Math.PI * 2) + Math.PI * 2) % (Math.PI * 2);
  /* the long waves only (what moves a capsule four metres across), at (x, y) metres from the point under it */
  const LONG = 6;
  function heightAt(x, y, t) { let h = 0; for (let i = 0; i < LONG; i++) h += A[i] * Math.sin(K[i] * (DIR[i][0] * (x + off[0]) + DIR[i][1] * (y + off[1])) - OMEGA[i] * t); return h; }
  function slopeAt(x, y, t) { let sx = 0, sy = 0; for (let i = 0; i < LONG; i++) { const c = A[i] * K[i] * Math.cos(K[i] * (DIR[i][0] * (x + off[0]) + DIR[i][1] * (y + off[1])) - OMEGA[i] * t); sx += c * DIR[i][0]; sy += c * DIR[i][1]; } return [sx, sy]; }
  const S = {
    mesh, uniforms: U, axes: ax, off, heightAt, slopeAt,
    splash(t) { splashAt = t; },
    update(w, t, opts = {}) {
      const alt = Math.max(0, w.alt), on = w.alt < 40000; mesh.visible = on;
      ax.z.fromArray(w.up); ax.x.set(1, 0, 0).addScaledVector(ax.z, -ax.z.x).normalize(); ax.y.crossVectors(ax.z, ax.x);
      /* the drift: the capsule's motion across the water (the sea stays where it is under you) */
      if (lastT !== null && t > lastT && t - lastT < 30) { const dt = t - lastT; _v.fromArray(w.v); off[0] += _v.dot(ax.x) * dt; off[1] += _v.dot(ax.y) * dt; }
      lastT = t;
      if (!on) return;
      mesh.quaternion.setFromRotationMatrix(_m.makeBasis(ax.x, ax.y, ax.z));
      mesh.position.copy(ax.z).multiplyScalar(-alt - (opts.level || 0));
      U.uX.value.copy(ax.x); U.uY.value.copy(ax.y); U.uZ.value.copy(ax.z);
      /* out to the horizon (and a little short of it, where the Earth's own sea takes over) */
      U.uRmax.value = Math.max(3000, Math.sqrt(2 * RE * Math.max(alt, 30)) * 1.02);
      U.uK.value = Math.min(1, (40000 - w.alt) / 15000);
      U.uNearAmp.value = 1;
      U.uSunI.value = 20 * (opts.sun ?? 1);
      U.uT.value = t;
      for (let i = 0; i < N; i++) U.uW.value[i].set(K[i] * DIR[i][0], K[i] * DIR[i][1], phase(i, t), A[i]);
      /* the splash: foam out to six metres, fading over half a minute; the dye spreading to some 18 m in a minute */
      const ds = splashAt === null ? -1 : t - splashAt;
      U.uFoam.value = ds < 0 ? 0 : Math.min(1, ds * 3) * Math.max(0.15, 1 - ds / 40);
      U.uFoamR.value = 3 + Math.min(4, ds * 3);
      U.uDye.value = ds < 4 ? 0 : Math.min(1, (ds - 4) / 10);
      U.uDyeR.value = 2 + 16 * Math.min(1, Math.max(0, ds - 4) / 60);
    }
  };
  return S;
}

/* The spray at the splash: a ring of droplets thrown up and out from the heat shield's rim, falling back. In the
 * sea's frame (z up), at the capsule. spray.burst(t) at the splash; spray.update(t). */
export function makeSpray() {
  const M = 420, p = new Float32Array(M * 3), sd = new Float32Array(M * 3);
  for (let i = 0; i < M; i++) { const a = Math.random() * Math.PI * 2; p[i * 3] = Math.cos(a); p[i * 3 + 1] = Math.sin(a); p[i * 3 + 2] = 0; sd[i * 3] = 4 + Math.random() * 9; sd[i * 3 + 1] = 2 + Math.random() * 7; sd[i * 3 + 2] = Math.random(); }
  const geo = new THREE.BufferGeometry(); geo.setAttribute('position', new THREE.BufferAttribute(p, 3)); geo.setAttribute('aSeed', new THREE.BufferAttribute(sd, 3));
  const U = { uAge: { value: -1 }, uPx: { value: 900 } };
  const mesh = new THREE.Points(geo, new THREE.ShaderMaterial({
    uniforms: U, transparent: true, depthWrite: false,
    vertexShader: `uniform float uAge, uPx; attribute vec3 aSeed; varying float vA;
      void main() {
        float t = max(0.0, uAge - aSeed.z * 0.25);
        vec3 q = vec3(position.xy * (2.0 + aSeed.y * t * 0.9), aSeed.x * t - 4.9 * t * t);
        vA = step(0.0, uAge) * step(0.0, q.z + 0.3) * (1.0 - smoothstep(1.2, 3.0, uAge));
        vec4 mv = modelViewMatrix * vec4(q, 1.0); gl_Position = projectionMatrix * mv;
        gl_PointSize = clamp(uPx * (0.05 + 0.08 * aSeed.z) / max(0.5, -mv.z), 1.0, 14.0); }`,
    fragmentShader: `varying float vA; void main() { vec2 c = gl_PointCoord - 0.5; float d = dot(c, c); if (vA < 0.01 || d > 0.25) discard; gl_FragColor = vec4(vec3(0.93, 0.95, 0.97), vA * (1.0 - d * 4.0) * 0.8); }`
  }));
  mesh.frustumCulled = false; mesh.renderOrder = -5; mesh.visible = false;
  let at = null;
  return { mesh, uniforms: U, burst(t) { at = t; }, update(t) { const age = at === null ? -1 : t - at; U.uAge.value = age; mesh.visible = age >= 0 && age < 3.2; } };
}
