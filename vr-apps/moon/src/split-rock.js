/* Split Rock: the great boulder of Station 6, at the foot of the North Massif.
 *
 * The owner, 14 December, with the photograph AS17-140-21496 (Harrison Schmitt beside it, 13 December 1972): "this
 * boulder ... shouldn't it be there somehow? ... position it in visible distance from the landing site". The real one
 * lies about 3.1 km north of the LM, some 76 m up the slope at the massif's foot (Apollo Lunar Surface Journal,
 * Station 6): from the LM a speck. At his word ("it may well lie closer, if that helps") it lies on the same line,
 * 700 m out on the valley floor, under the North Massif as in the photograph: from the LM a plain grey block with its
 * shadow; on foot, with the long jumps, or by rover you can go and stand beside it as he did.
 *
 * What it is: a block of breccia that rolled down from high on the North Massif (its track is seen from orbit) and
 * broke in five pieces as it came to rest. The largest stood some 6 m high and 10 m long; it is split across by a
 * straight crack wide enough to look into, and fragments and rubble lie round its foot. Made here in code, every
 * piece an angular lump with flat fracture faces (planes cut into a rounded block), the two halves of the big one cut
 * by the same plane, most of a metre apart.
 *
 *   const sr = makeSplitRock({ moon, renderer, sun, makeShadow });  scene.add(sr.group, sr.shadow.mesh)
 *   sr.solids: [x, z, r] for collisions; sr.at (world, on the ground); sr.info: distance and height from the LM */
import * as THREE from 'three';
import { makeGeo } from './geo.js?v=3';

/* where: Station 6 (the Split Boulder), as mapped (the-moon.us, from the traverse maps; ~3.3 km from the LM here,
 * the Journal says 3.1 km) */
export const STATION6 = { lat: 20.297, lon: 30.796 };
export const DIST = 700;                    /* metres from the LM (the real one: 3.1 km) */

/* site coordinates (x east, z south, metres from the LM) of a latitude and longitude: Newton on geo.latlon */
function siteOf(geo, man, lat, lon) {
  const R = man.radius, D = Math.PI / 180, ll = {};
  let x = (lon - man.site.lon) * D * R * Math.cos(lat * D), z = -(lat - man.site.lat) * D * R;
  for (let k = 0; k < 6; k++) {
    geo.latlon(x, 0, z, ll);
    x += (lon - ll.lon) * D * R * Math.cos(lat * D); z -= (lat - ll.lat) * D * R;
  }
  return [x, z];
}

/* an angular lump: a rounded block, displaced a little, then cut by flat planes (the fracture faces) */
function block(size, cuts, seed, detail = 5) {
  let s = seed >>> 0; const rnd = () => ((s = (s * 1664525 + 1013904223) >>> 0) / 4294967296);
  const g = new THREE.IcosahedronGeometry(1, detail), p = g.attributes.position, v = new THREE.Vector3();
  const planes = cuts.map(([n, d]) => [new THREE.Vector3().fromArray(n).normalize(), d]);
  for (let k = 0; k < 16; k++) { const n = new THREE.Vector3(rnd() - 0.5, (rnd() - 0.5) * 1.4, rnd() - 0.5).normalize(); planes.push([n, 0.55 + rnd() * 0.3]); }
  for (let i = 0; i < p.count; i++) {
    v.fromBufferAttribute(p, i);
    /* blocky rather than round: towards a superellipsoid */
    const q = new THREE.Vector3(Math.sign(v.x) * Math.pow(Math.abs(v.x), 0.5), Math.sign(v.y) * Math.pow(Math.abs(v.y), 0.5), Math.sign(v.z) * Math.pow(Math.abs(v.z), 0.5));
    v.lerp(q, 0.9);
    const h = Math.sin(v.x * 7.1 + seed) * Math.sin(v.y * 5.3 + seed * 2) * Math.sin(v.z * 6.7 + seed * 3);
    v.multiplyScalar(1 + 0.05 * h);
    for (const [n, d] of planes) { const e = v.dot(n) - d; if (e > 0) v.addScaledVector(n, -e); }
    p.setXYZ(i, v.x * size[0], v.y * size[1], v.z * size[2]);
  }
  /* flat faces, and a little colour in them: some faces darker (fresh breccia, clasts), some lighter (dust) */
  const ng = g.toNonIndexed(); ng.computeVertexNormals();
  const col = new Float32Array(ng.attributes.position.count * 3);
  for (let f = 0; f < col.length / 9; f++) { const k = 0.82 + rnd() * 0.24, c = [0.6 * k, 0.585 * k, 0.56 * k]; for (let j = 0; j < 3; j++) col.set(c, f * 9 + j * 3); }
  ng.setAttribute('color', new THREE.BufferAttribute(col, 3));
  return ng;
}

export function makeSplitRock({ moon, renderer, sun, makeShadow }) {
  const man = moon.manifest, geo = makeGeo(man);
  /* Brought nearer (owner, 14 December: "it may well lie closer, if that helps"): on the line from the LM towards
   * Station 6, so it lies the way the real one does (under the North Massif, a little east of north), but DIST from
   * the LM on the valley floor, where it is plainly seen from the LM: about a degree across, with its shadow. */
  let [x0, z0] = siteOf(geo, man, STATION6.lat, STATION6.lon);
  const lmY = moon.heightAt(0, 0);
  { const d0 = Math.hypot(x0, z0); x0 *= DIST / d0; z0 *= DIST / d0; }
  const group = new THREE.Group(), y0 = moon.heightAt(x0, z0);
  group.position.set(x0, y0, z0);
  const mat = new THREE.MeshStandardMaterial({ color: 0xffffff, vertexColors: true, roughness: 1, metalness: 0, flatShading: true });
  /* the slope: downhill from the massif (it faces the valley); the big block lies along it */
  const e = 4, gx = (moon.heightAt(x0 + e, z0) - moon.heightAt(x0 - e, z0)) / (2 * e), gz = (moon.heightAt(x0, z0 + e) - moon.heightAt(x0, z0 - e)) / (2 * e);
  const downhill = Math.atan2(-gx, -gz);
  const piece = (geom, x, z, sink, rotY, tilt = 0) => {
    const m = new THREE.Mesh(geom, mat);
    m.position.set(x, moon.heightAt(x0 + x, z0 + z) - y0 - sink, z);
    m.rotation.set(tilt, rotY, tilt * 0.5);
    group.add(m); return m;
  };
  /* the great block, 10 m along, 5.5 m up, 7 m through, split across: the same plane cuts both halves, 0.8 m apart */
  const SPLIT = 0.3;
  const halfA = block([5.4, 3.7, 3.9], [[[1, 0.08, 0.1], -SPLIT / 5.4], [[0, -1, 0], 0.5]], 11);
  const halfB = block([5.4, 3.7, 3.9], [[[-1, -0.08, -0.1], -SPLIT / 5.4], [[0, -1, 0], 0.5]], 11);
  const big = new THREE.Group(); group.add(big);
  big.rotation.y = downhill + 0.25;                   /* the crack runs down the slope: you see into it from below, as in the photograph */
  /* resting on its flat underside, at the lowest of the ground under it (on a slope the uphill end is bedded in) */
  { const c = Math.cos(big.rotation.y), sn = Math.sin(big.rotation.y); let lo = 1e9;
    for (const [lx, lz] of [[-4, -3], [4, -3], [-4, 3], [4, 3], [0, 0]]) lo = Math.min(lo, moon.heightAt(x0 + lx * c + lz * sn, z0 - lx * sn + lz * c));
    big.position.set(0, lo - y0 + 3.7 * 0.5 - 0.35, 0); }       /* (its flat underside a little into the dust) */
  big.add(new THREE.Mesh(halfA, mat), new THREE.Mesh(halfB, mat));
  big.children[1].position.set(0.2, -0.15, 0.1); big.children[1].rotation.set(0.02, 0.04, -0.05);     /* the far half settled a little apart */
  /* the other four pieces, and rubble at their feet */
  const others = [[[2.4, 1.6, 2.0], 7.5, -3.0, 21], [[1.8, 1.2, 1.5], -6.8, 2.6, 33], [[1.3, 0.9, 1.1], 3.0, 6.2, 47], [[1.1, 0.8, 1.2], -2.5, -6.4, 59]];
  const solids = [];
  const cR = Math.cos(big.rotation.y), sR = Math.sin(big.rotation.y);
  for (const [sz, lx, lz, sd] of others) {
    const x = lx * cR + lz * sR, z = -lx * sR + lz * cR;
    piece(block(sz, [[[0, -1, 0], 0.55]], sd, 4), x, z, sz[1] * 0.25, sd * 0.37, 0.1);
    solids.push([x0 + x, z0 + z, Math.max(sz[0], sz[2]) * 0.85]);
  }
  /* the great block: three circles along its length */
  for (const k of [-3, 0, 3]) solids.push([x0 + k * cR, z0 - k * sR, 3.7]);
  let s = 5; const rnd = () => ((s = (s * 1664525 + 1013904223) >>> 0) / 4294967296);
  const rub = block([1, 0.7, 1], [], 3, 1);
  for (let k = 0; k < 40; k++) {
    const a = rnd() * Math.PI * 2, d = 5 + rnd() * 9, r = 0.12 + Math.pow(rnd(), 2) * 0.7;
    const m = piece(rub, Math.cos(a) * d, Math.sin(a) * d, r * 0.3, rnd() * 6, rnd() * 0.6); m.scale.setScalar(r);
  }
  /* its shadow down the slope (the Sun is low: some tens of metres of it) */
  const shadow = makeShadow(moon, { half: 14, w0: -2, w1: 9, size: [512, 512], nx: 28, ny: 64 });
  group.updateMatrixWorld(true);
  shadow.bake(renderer, group, sun); shadow.drape(x0, y0 - 1.0, z0);
  return { down: [Math.sin(downhill), Math.cos(downhill)], group, shadow, solids, at: new THREE.Vector3(x0, y0, z0), info: { dist: Math.hypot(x0, z0), up: y0 - lmY, bearing: Math.atan2(x0, -z0) * 180 / Math.PI, slope: Math.atan(Math.hypot(gx, gz)) * 180 / Math.PI } };
}
