/* What is behind the fractal: a universe worked out from numbers alone (stars, the Milky Way, dust, glowing gas, galaxies, planets and suns),
   or a picture. Everything is infinitely far away, so only the way one looks matters. It has small programs of its own, and the fractal is laid
   over it: a fractal's shader is already as large as a phone can bear. The heavy part (Milky Way and gas) is worked out once, on the six sides
   of a cube round the eye, and only looked up while things move. Suns also light the shape. */

const ROUND_SRC = `uniform int uRound; uniform float uEyeSep;
// all round: 1 the whole sphere, 2 the same for two eyes (left above right), 3 the front half for two eyes (left beside right). n: -1..1 over the picture, up is +. e: which eye and how far to the side; pixA: the angle of one point
vec3 roundDir_(vec2 n,out vec3 off,out float pixA){
  float eye=0.0,lon,lat; pixA=3.14159265/uRes.y;
  if(uRound==2){ eye=n.y>0.0?-1.0:1.0; n.y=n.y>0.0?n.y*2.0-1.0:n.y*2.0+1.0; pixA*=2.0; }
  if(uRound==3){ eye=n.x<0.0?-1.0:1.0; n.x=n.x<0.0?n.x*2.0+1.0:n.x*2.0-1.0; lon=n.x*1.57079633; } else lon=n.x*3.14159265;
  lat=n.y*1.57079633; float cl=cos(lat);
  off=eye*uEyeSep*cl*(cos(lon)*uCamRight-sin(lon)*uCamFwd); // towards the top and the bottom the eyes come together, or the picture twists there
  return cl*(sin(lon)*uCamRight+cos(lon)*uCamFwd)+sin(lat)*uCamUp;
}
`;
// ---------- the settings ----------
const DEG = Math.PI / 180, clamp = (v, a, b) => Math.min(b, Math.max(a, v)), lerp = (a, b, x) => a + (b - a) * x;
/* name: [least, most, at first] */
const SKY = { level: [0, 1, 0.5], turn: [-180, 180, 30], tilt: [-90, 90, 55], density: [0, 1, 0.5], size: [0, 1, 0.5], colour: [0, 1, 0.5], glint: [0, 1, 0.35], milky: [0, 1, 0.55], dust: [0, 1, 0.5], gas: [0, 1, 0.35], gasHue: [-180, 180, 0], gasSize: [0, 1, 0.5] };
const PLACE = { az: [-180, 180, 0], el: [-90, 90, 0], size: [0, 1, 0.5] };
export const OBJECTS = {
  sun: { name: 'Sun', kinds: null, n: { ...PLACE, size: [0, 1, 0.45], temp: [0, 1, 0.45], bright: [0, 1, 0.5], rays: [0, 1, 0.4], light: [0, 1, 0.5] } },
  planet: { name: 'Planet', kinds: [['living', 'Living'], ['gas', 'Gas giant'], ['rock', 'Rock'], ['desert', 'Desert'], ['ice', 'Ice'], ['lava', 'Lava']], n: { ...PLACE, hue: [-180, 180, 0], rings: [0, 1, 0], lean: [-90, 90, 20], tip: [-80, 80, 22], spin: [-180, 180, 0], air: [0, 1, 0.5] } },
  galaxy: { name: 'Galaxy', kinds: [['spiral', 'Spiral'], ['barred', 'Barred'], ['elliptical', 'Elliptical']], n: { ...PLACE, lean: [0, 88, 50], turn: [-180, 180, 0], bright: [0, 1, 0.5], arms: [2, 6, 2], hue: [-180, 180, 0] } }
};
export const MOST = 4; // of each kind of object
const AROUND = /^(az|turn|spin|hue|gasHue)$/, seedNow = () => Math.floor(Math.random() * 1000);
const num = (v, [lo, hi, d]) => (typeof v === 'number' && Number.isFinite(v) ? clamp(v, lo, hi) : d);
let ids = 0; const newId = () => `${Date.now().toString(36)}${(ids += 1)}${Math.floor(Math.random() * 1e4)}`;

export function newObject(type, o = {}) {
  const def = OBJECTS[type], x = { id: typeof o.id === 'string' ? o.id : newId(), type, seed: Number.isInteger(o.seed) ? clamp(o.seed, 0, 999) : seedNow() };
  if (def.kinds) x.kind = def.kinds.some(([k]) => k === o.kind) ? o.kind : def.kinds[0][0];
  for (const [k, range] of Object.entries(def.n)) x[k] = num(o[k], range);
  if (type === 'galaxy') x.arms = Math.round(x.arms);
  return x;
}
/* Whatever was kept, made whole. */
export function cleanBg(x) {
  x = x && typeof x === 'object' ? x : {};
  const b = { kind: ['stars', 'image'].includes(x.kind) ? x.kind : 'none', wrap: x.wrap === 'round' ? 'round' : 'flat', lit: x.lit !== false, seed: Number.isInteger(x.seed) ? clamp(x.seed, 0, 999) : 7, objects: [] };
  for (const [k, range] of Object.entries(SKY)) b[k] = num(x[k], range);
  for (const o of Array.isArray(x.objects) ? x.objects : []) if (o && OBJECTS[o.type] && b.objects.filter((q) => q.type === o.type).length < MOST) b.objects.push(newObject(o.type, o));
  return b;
}
export const newBg = () => cleanBg({});
/* A whole new universe. view: { fwd, right, up } of the eye, so that planets and galaxies come where they are seen, and the first sun to one side,
   where it lights what is looked at. */
export function surpriseBg(b, view, dice = Math.random) {
  const r = (lo, hi) => lo + dice() * (hi - lo), any = (l) => l[Math.floor(dice() * l.length)], n = (most) => Math.floor(dice() * (most + 1));
  Object.assign(b, { kind: 'stars', seed: Math.floor(dice() * 1000), turn: r(-180, 180), tilt: r(-80, 80), density: r(0.35, 0.75), size: r(0.4, 0.6), colour: r(0.4, 0.8), glint: r(0.2, 0.6), milky: r(0.3, 0.9), dust: r(0.3, 0.8), gas: dice() < 0.25 ? 0 : r(0.25, 0.75), gasHue: dice() < 0.5 ? 0 : r(-180, 180), gasSize: r(0.3, 0.7), objects: [] });
  const off = (lo, hi) => { const t = r(lo, hi) * DEG, a = r(0, 2 * Math.PI), x = Math.sin(t) * Math.cos(a), y = Math.sin(t) * Math.abs(Math.sin(a)) * (dice() < 0.8 ? 1 : -1), z = Math.cos(t); return placeOf(view.fwd.map((v, i) => v * z + view.right[i] * x + view.up[i] * y)); };
  const add = (type, o, lo, hi) => b.objects.push(newObject(type, { ...(view && lo !== undefined ? off(lo, hi) : { az: r(-180, 180), el: r(-50, 60) }), ...o }));
  for (let i = n(1) + (dice() < 0.7 ? 1 : 0); i > 0; i -= 1) add('sun', { size: r(0.3, 0.6), temp: r(0.15, 0.9), rays: r(0.2, 0.7) }, b.objects.length ? undefined : 50, 105);
  for (let i = n(2); i > 0; i -= 1) add('planet', { kind: any(OBJECTS.planet.kinds)[0], size: r(0.35, 0.8), rings: dice() < 0.35 ? r(0.5, 1) : 0, lean: r(-50, 50), tip: r(8, 35) * (dice() < 0.5 ? -1 : 1), spin: r(-180, 180), hue: dice() < 0.6 ? 0 : r(-180, 180) }, 12, 55);
  for (let i = n(2); i > 0; i -= 1) add('galaxy', { kind: any(['spiral', 'spiral', 'barred', 'elliptical']), size: r(0.3, 0.7), lean: r(0, 78), turn: r(-180, 180), arms: 2 + n(2) }, 10, 60);
  return b;
}

/* The sky on the way from one keyframe's to the next's. What is in both moves and changes; what is in one only comes or goes. */
export function mixBg(a, b, x) {
  if (!a || !b || x <= 0) return a || b; if (x >= 1) return b;
  if (a.kind !== b.kind) {
    if (a.kind === 'none') return { ...b, gain: x }; if (b.kind === 'none') return { ...a, gain: 1 - x };
    return x < 0.5 ? { ...a, gain: 1 - 2 * x } : { ...b, gain: 2 * x - 1 };
  }
  const mix = (p, q, keys) => { const o = { ...(x < 0.5 ? p : q) }; for (const k of keys) o[k] = AROUND.test(k) ? p[k] + ((((q[k] - p[k]) % 360) + 540) % 360 - 180) * x : lerp(p[k], q[k], x); return o; };
  const out = mix(a, b, Object.keys(SKY)); out.objects = [];
  if (a.seed !== b.seed) Object.assign(out, x < 0.5 ? { ...a, gain: 1 - 2 * x } : { ...b, gain: 2 * x - 1 }, { objects: [] }); // another universe cannot grow out of this one
  for (const p of a.objects) { const q = b.objects.find((o) => o.id === p.id && o.type === p.type); out.objects.push(q ? mix(p, q, Object.keys(OBJECTS[p.type].n)) : { ...p, fade: 1 - x }); }
  for (const q of b.objects) if (!a.objects.some((o) => o.id === q.id && o.type === q.type)) out.objects.push({ ...q, fade: x });
  return out;
}

// ---------- from settings to what the shader is told ----------
export const dirOf = (az, el) => [Math.cos(el * DEG) * Math.sin(az * DEG), Math.sin(el * DEG), Math.cos(el * DEG) * Math.cos(az * DEG)];
export const placeOf = ([x, y, z]) => ({ az: Math.atan2(x, z) / DEG, el: Math.asin(clamp(y / (Math.hypot(x, y, z) || 1), -1, 1)) / DEG });
/* From red over white to blue, as stars are. */
const temp = (t) => (t < 0.5 ? [1, lerp(0.48, 0.93, t * 2), lerp(0.25, 0.85, t * 2)] : [lerp(1, 0.55, t * 2 - 1), lerp(0.93, 0.7, t * 2 - 1), lerp(0.85, 1, t * 2 - 1)]);
const radius = (type, size) => ({ sun: 0.15 * (8 / 0.15) ** size, planet: 0.4 * (35 / 0.4) ** size, galaxy: 45 ** size }[type] * DEG);
const pad = (list, n) => { const out = new Array(MOST * n).fill(0); list.slice(0, MOST).forEach((v, i) => v.forEach((q, k) => { out[i * n + k] = q; })); return out; };
/* pic: { aspect, avg } when a picture is there. null: nothing but the fractal's own sky. */
export function skyOf(bg, pic) {
  if (!bg || bg.kind === 'none' || (bg.kind === 'image' && !pic)) return null;
  const gain = bg.gain ?? 1, level = 2 ** ((bg.level - 0.5) * 5) * gain, image = bg.kind === 'image', of = (type) => bg.objects.filter((o) => o.type === type).slice(0, MOST);
  const cy = Math.cos(bg.turn * DEG), sy = Math.sin(bg.turn * DEG), cx = Math.cos(bg.tilt * DEG), sx = Math.sin(bg.tilt * DEG);
  const rot = [cy, sx * sy, cx * sy, 0, cx, -sx, -sy, sx * cy, cx * cy]; // by columns: first round, then tilted
  const fade = (o) => (o.fade ?? 1) * gain, place = (o) => [...dirOf(o.az, o.el), radius(o.type, o.size)];
  const suns = of('sun'), planets = of('planet'), galaxies = of('galaxy');
  // the first sun is the light of the scene even when it gives none: turned all the way down, the shape is dark, the light set under Light does not come back
  const lamps = bg.lit ? suns.filter((o, i) => !i || o.light * fade(o) > 0.002).map((o) => ({ dir: dirOf(o.az, o.el), col: temp(o.temp).map((v) => v * o.light * 5), f: fade(o) })) : [];
  const first = suns[0] ? { dir: dirOf(suns[0].az, suns[0].el), col: temp(suns[0].temp).map((v) => v * 2.5), f: fade(suns[0]) } : null;
  return {
    kind: image ? 2 : 1, flat: image && bg.wrap === 'flat' ? 1 : 0, rot,
    fog: image ? pic.avg.map((v) => v * Math.min(1, level)) : [0.003, 0.004, 0.007].map((v) => v * level * (1 + bg.milky)),
    A: [2 ** ((bg.density - 0.5) * 5), 0.4 + 1.6 * bg.size, bg.colour * 2, bg.glint], B: [bg.milky * 2, bg.dust, bg.gas, bg.gasHue * DEG], C: [bg.seed, level, 2.2 * 2 ** ((0.5 - bg.gasSize) * 3), pic ? pic.aspect : 1],
    sunN: suns.length, sunA: pad(suns.map(place), 4), sunB: pad(suns.map((o) => [...temp(o.temp).map((v) => v * 2 ** ((o.bright - 0.5) * 4) * fade(o)), o.rays]), 4),
    plN: planets.length, plA: pad(planets.map((o) => { const p = place(o); p[3] *= fade(o); return p; }), 4),
    plB: pad(planets.map((o) => [OBJECTS.planet.kinds.findIndex(([k]) => k === o.kind), o.seed, o.rings, o.lean * DEG]), 4), plC: pad(planets.map((o) => [o.hue * DEG, o.air, o.spin * DEG, (Math.abs(o.tip) < 2 ? 2 * (o.tip < 0 ? -1 : 1) : o.tip) * DEG]), 4),
    gxN: galaxies.length, gxA: pad(galaxies.map(place), 4), gxB: pad(galaxies.map((o) => [OBJECTS.galaxy.kinds.findIndex(([k]) => k === o.kind), o.seed, o.lean * DEG, o.turn * DEG]), 4),
    gxC: pad(galaxies.map((o) => [o.hue * DEG, o.arms, 0, 2 ** ((o.bright - 0.5) * 4) * fade(o)]), 4),
    key: lamps[0] || null, first, lightN: Math.max(0, Math.min(3, lamps.length - 1)), lightDir: pad(lamps.slice(1, 4).map((l) => l.dir), 3).slice(0, 9), lightCol: pad(lamps.slice(1, 4).map((l) => l.col.map((v) => v * l.f)), 3).slice(0, 9)
  };
}
/* The first sun takes the place of the scene's own, so that light and shadow come from where it is seen. f: the fractal's settings.
   behind: how the sky is finished. Light and Hue are the shape's alone (the sky has a brightness and colours of its own); what is set under
   Picture is for both. planets: the light on the planets, from the first sun in the sky whether or not it lights the shape, else from the
   scene's; how strong either is on the shape does not count. */
export function litBy(shot, sky, f) {
  if (!sky) return shot; const p = shot.post, s0 = shot.gpu.sunColor, top = Math.max(...s0), own = top > 1e-4 ? s0.map((v) => v / top * 2.4) : [2.4, 2.4, 2.4], a = sky.first;
  const pd = a ? shot.gpu.sunDir.map((v, i) => lerp(v, a.dir[i], a.f)) : shot.gpu.sunDir, pn = Math.hypot(...pd) || 1;
  shot = { ...shot, behind: { exposure: p.exposure - ((f?.light ?? 0.5) - 0.5) * 4, hue: p.hue - (f?.hue ?? 0) * DEG }, planets: { dir: pd.map((v) => v / pn), col: a ? own.map((v, i) => lerp(v, a.col[i], a.f)) : own } };
  const k = sky.key; if (!k) return shot;
  const g = shot.gpu, d = g.sunDir.map((v, i) => lerp(v, k.dir[i], k.f)), n = Math.hypot(...d) || 1;
  return { ...shot, gpu: { ...g, sunDir: d.map((v) => v / n), sunColor: g.sunColor.map((v, i) => lerp(v, k.col[i], k.f)) } };
}
/* What the fractal's own shader is told: the colour of the haze, and the light of the second sun and on. */
export const SKY_UNIFORMS = ['uBgFog', 'uLightN', 'uLightDir', 'uLightCol'];
/* A movie for a headset: the picture holds every way one can look, not a window. shot.gpu.round: 0 a window, 1 all round, 2 all round for two eyes, 3 the front half for two eyes. */
export const ROUND_GLSL = ROUND_SRC;
export function tellRound(gl, u, g) { if (u.uRound) { gl.uniform1i(u.uRound, g.round || 0); gl.uniform1f(u.uEyeSep, g.eyeSep || 0); } }
export function tellLamps(gl, u, sky) { gl.uniform1i(u.uLightN, sky ? sky.lightN : 0); if (sky) { gl.uniform3fv(u.uBgFog, sky.fog); gl.uniform3fv(u.uLightDir, sky.lightDir); gl.uniform3fv(u.uLightCol, sky.lightCol); } }
/* What the Milky Way and the gas look like depends on this alone. */
export const spaceKey = (sky) => [...sky.B, sky.C[0], sky.C[2]].join();
export function tellSpace(gl, u, sky) { gl.uniform4fv(u.uBgB, sky.B); gl.uniform4fv(u.uBgC, sky.C); }
/* Tell the sky's program about one frame. shot: the fractal's, for the camera, the light and the finish. */
export function tellSky(gl, u, sky, { gpu: g, post, behind = post, planets = { dir: g.sunDir, col: g.sunColor } }) {
  tellSpace(gl, u, sky); gl.uniform1i(u.uBgKind, sky.kind); gl.uniform1i(u.uBgFlat, sky.flat); gl.uniformMatrix3fv(u.uBgRot, false, sky.rot); gl.uniform4fv(u.uBgA, sky.A);
  gl.uniform3fv(u.uCamRight, g.camRight); gl.uniform3fv(u.uCamUp, g.camUp); gl.uniform3fv(u.uCamFwd, g.camFwd); gl.uniform1f(u.uFovT, g.fovT); gl.uniform3fv(u.uSunDir, planets.dir); gl.uniform3fv(u.uSunCol, planets.col);
  gl.uniform1i(u.uRound, g.round || 0); gl.uniform1f(u.uEyeSep, 0);
  gl.uniform1f(u.uExposure, behind.exposure); gl.uniform1f(u.uContrast, post.contrast); gl.uniform1f(u.uSat, post.saturation); gl.uniform1f(u.uHue, behind.hue); gl.uniform1i(u.uTone, post.tonemap);
  gl.uniform1i(u.uSunN, sky.sunN); gl.uniform4fv(u.uSunA, sky.sunA); gl.uniform4fv(u.uSunB, sky.sunB);
  gl.uniform1i(u.uPlN, sky.plN); gl.uniform4fv(u.uPlA, sky.plA); gl.uniform4fv(u.uPlB, sky.plB); gl.uniform4fv(u.uPlC, sky.plC);
  gl.uniform1i(u.uGxN, sky.gxN); gl.uniform4fv(u.uGxA, sky.gxA); gl.uniform4fv(u.uGxB, sky.gxB); gl.uniform4fv(u.uGxC, sky.gxC);
}

// ---------- the shader ----------
const TOP = `#version 300 es
precision highp float; precision highp int; precision highp samplerCube;
out vec4 o; uniform vec4 uBgB,uBgC;
`, NOISE = `
float bkR(ivec3 p,int s){ uint h=uint(p.x)*0x9E3779B1u^uint(p.y)*0x85EBCA77u^uint(p.z)*0xC2B2AE3Du^uint(s)*0x27D4EB2Fu; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return float(h>>8)/16777216.0; }
float bkN(vec3 p,int s){ vec3 i=floor(p),f=p-i; f=f*f*(3.0-2.0*f); ivec3 c=ivec3(i); const ivec2 e=ivec2(0,1);
  return mix(mix(mix(bkR(c,s),bkR(c+e.yxx,s),f.x),mix(bkR(c+e.xyx,s),bkR(c+e.yyx,s),f.x),f.y),mix(mix(bkR(c+e.xxy,s),bkR(c+e.yxy,s),f.x),mix(bkR(c+e.xyy,s),bkR(c+e.yyy,s),f.x),f.y),f.z); }
float bkF(vec3 p,int s,int n){ float a=0.5,v=0.0; for(int i=0;i<6;i++){ if(i>=n) break; v+=a*bkN(p,s+i); p=p.yzx*2.03+vec3(1.7,9.2,3.1); a*=0.5; } return v/(1.0-a*2.0); }
vec3 bkHue(vec3 c,float a){ if(a==0.0) return c; const vec3 k=vec3(0.57735); return max(c*cos(a)+cross(k,c)*sin(a)+k*dot(k,c)*(1.0-cos(a)),0.0); }
`, SIGHT = `
uniform vec2 uRes,uJitter,uFrom; uniform vec3 uCamRight,uCamUp,uCamFwd,uSunDir,uSunCol; uniform float uFovT,uExposure,uContrast,uSat,uHue; uniform int uTone;
uniform int uBgKind,uBgFlat,uSunN,uPlN,uGxN; uniform sampler2D uBgTex; uniform samplerCube uBgCube; uniform mat3 uBgRot; uniform vec4 uBgA,uSunA[4],uSunB[4],uPlA[4],uPlB[4],uPlC[4],uGxA[4],uGxB[4],uGxC[4];
vec3 bkTemp(float t){ return t<0.5?mix(vec3(1.0,0.48,0.25),vec3(1.0,0.93,0.85),t*2.0):mix(vec3(1.0,0.93,0.85),vec3(0.55,0.70,1.0),t*2.0-1.0); }
void bkBasis(vec3 c,out vec3 u,out vec3 v){ u=abs(c.y)>0.999?vec3(1.0,0.0,0.0):normalize(cross(vec3(0.0,1.0,0.0),c)); v=cross(c,u); }
// stars: four sheets of cells over a cube round the eye, from few and bright to many and faint; each cell has one star or none
vec3 bkStars(vec3 d,float px,float dens){
  vec3 a=abs(d),col=vec3(0.0); vec2 q; int face,s=int(uBgC.x);
  if(a.x>=a.y&&a.x>=a.z){ q=d.yz/a.x; face=d.x>0.0?0:1; } else if(a.y>=a.z){ q=d.zx/a.y; face=d.y>0.0?2:3; } else { q=d.xy/a.z; face=d.z>0.0?4:5; }
  q=atan(q)*0.63662+0.5; float tight=max(dot(d,normalize(uBgRot*uCamFwd)),0.2); tight*=sqrt(tight); float want=uBgA.y*uFovT*0.0015*tight;
  for(int l=0;l<4;l++){
    float n=l==0?9.0:l==1?28.0:l==2?85.0:240.0; vec2 g=q*n,c=floor(g); ivec3 id=ivec3(ivec2(c),face*4+l);
    if(bkR(id,s)>min(0.88,uBgA.x*(l==0?0.10:l==1?0.18:0.15*dens))) continue;
    vec2 w=g-c-(0.24+0.52*vec2(bkR(id,s+1),bkR(id,s+2))); float rc=length(w),k=1.5708/n,ang=rc*k,m=bkR(id,s+3); m*=m; m*=m;
    float flux=(l==0?5.0:l==1?2.2:l==2?0.8:0.26)*(0.15+3.4*m),sw=min(want*(l==0?1.6:l==1?1.2:l==2?0.9:0.7),0.05*k),sg=max(sw,min(0.5*px*tight,0.07*k)),e=sw/sg,x=ang/sg;
    float lum=exp(-0.5*x*x)*e*e;
    if(l<2){ lum+=0.03*e/(1.0+x*x*0.3); if(uBgA.w>0.0){ vec2 v=w*k/sg; v*=v; lum+=uBgA.w*m*m*1.2*e*e*e*(exp(-v.x*1.4-sqrt(v.y)*0.09)+exp(-v.y*1.4-sqrt(v.x)*0.09)); } }
    col+=bkTemp(clamp(0.52+(bkR(id,s+4)-0.42)*uBgA.z,0.0,1.0))*flux*lum*(1.0-smoothstep(0.10,0.24,rc));
  }
  return col;
}
vec3 bkGalaxy(vec3 d,vec4 A,vec4 B,vec4 C){
  if(dot(d,A.xyz)<0.0) return vec3(0.0);
  vec3 u,v; bkBasis(A.xyz,u,v); vec2 p=vec2(dot(d,u),dot(d,v))/A.w; if(dot(p,p)>1.0) return vec3(0.0);
  float cr=cos(B.w),sr=sin(B.w),ci=max(cos(B.z),0.07); p=mat2(cr,sr,-sr,cr)*p; int type=int(B.x),s=int(B.y);
  if(type==2){ vec2 e=vec2(p.x,p.y/max(ci,0.5)); float r=length(e); return bkHue(vec3(1.0,0.85,0.66),C.x)*(exp(-pow(r*40.0,0.55))*6.0+exp(-r*r*500.0)*2.0)*C.w*smoothstep(1.0,0.5,r); }
  vec2 P=vec2(p.x,p.y/ci); float r=length(P),fade=smoothstep(1.0,0.5,r); if(fade<=0.0) return vec3(0.0);
  float th=atan(P.y,P.x),n=bkF(vec3(P*7.0,float(s%19)),s,5),bar=type==1?exp(-(P.x*P.x*28.0+P.y*P.y*420.0)):0.0,r0=type==1?max(r,0.17):r;
  float ph=th*C.y-log(r0+0.03)*(type==1?5.5:4.0)+(n-0.5)*2.4,arm=pow(0.5+0.5*cos(ph),2.5),lane=pow(0.5+0.5*cos(ph+1.15),4.0),disc=exp(-r*4.6);
  float lum=disc*(0.22+2.4*arm*(0.45+n))+bar*1.6; lum*=1.0-0.8*lane*smoothstep(0.04,0.3,r)*(0.35+0.65*n);
  vec3 col=mix(vec3(1.0,0.82,0.58),vec3(0.52,0.68,1.0),smoothstep(0.03,0.33,r)*clamp(arm+0.25,0.0,1.0))*lum;
  float kn=bkF(vec3(P*17.0,1.0),s+3,3),cl=bkF(vec3(P*26.0,2.0),s+5,3); col+=(vec3(1.0,0.30,0.50)*smoothstep(0.55,0.80,kn)*3.0+vec3(0.65,0.82,1.0)*smoothstep(0.50,0.85,cl)*2.5)*arm*arm*disc*smoothstep(0.02,0.2,r);
  col+=vec3(1.0,0.87,0.68)*(exp(-dot(p,p)*110.0)*3.0+exp(-length(p)*13.0)*0.7);
  return bkHue(col,C.x)*C.w*fade;
}
vec3 bkSun(vec3 d,vec4 A,vec4 B,int i){
  float cs=dot(d,A.xyz); if(cs<0.15) return vec3(0.0);
  vec3 u,v; bkBasis(A.xyz,u,v); vec2 p=vec2(dot(d,u),dot(d,v))/A.w; float x=length(p),y=max(x-1.0,0.0),an=atan(p.y,p.x);
  float disc=smoothstep(1.02,0.98,x),mu=sqrt(max(1.0-x*x,0.0)),grain=x>1.1?1.0:0.86+0.28*bkF(vec3(p*7.0,mu*3.0),40+i,4);
  float stream=0.4+1.2*bkN(vec3(cos(an)*2.6,sin(an)*2.6,y*0.5+float(i)*7.0),50+i);
  float glow=exp(-y*2.4)*2.0*stream+0.7/(1.0+y*y*1.3)+0.06/(1.0+y*y*0.02)*exp(-y*0.03);
  float rays=B.w*(exp(-abs(p.x)*2.6-abs(p.y)*0.11)+exp(-abs(p.y)*2.6-abs(p.x)*0.11)+0.4*exp(-abs(p.x-p.y)*2.2-abs(p.x+p.y)*0.2)+0.4*exp(-abs(p.x+p.y)*2.2-abs(p.x-p.y)*0.2))*0.9*smoothstep(45.0,15.0,x);
  return B.rgb*(disc*(0.5+0.5*mu)*grain*14.0+(1.0-disc)*(glow+rays))*smoothstep(0.15,0.5,cs);
}
vec3 bkSurf(vec3 t,int type,int s,out float emis){
  emis=0.0; vec3 q=t*2.1+vec3(float(s%53),float(s%31),float(s%17)); float h=bkF(q,s,6),h2=bkF(q*3.1+h*2.0,s+3,5);
  if(type==0){ // seas, land, ice at the poles, clouds
    float land=smoothstep(0.50,0.53,h),ice=smoothstep(0.78,0.86,abs(t.y)+(h2-0.5)*0.3),cl=smoothstep(0.50,0.72,bkF(q*1.6+vec3(h2*1.6),s+9,5));
    vec3 c=mix(mix(vec3(0.008,0.035,0.15),vec3(0.02,0.20,0.32),smoothstep(0.38,0.5,h)),mix(vec3(0.06,0.20,0.05),vec3(0.40,0.31,0.18),smoothstep(0.54,0.68,h+(h2-0.5)*0.25)),land);
    return mix(mix(c,vec3(0.88,0.92,0.97),ice),vec3(0.96),cl*0.88);
  }
  if(type==1){ // bands and a storm
    float lat=t.y+0.07*(bkF(q*2.0,s+5,4)-0.5),b=bkN(vec3(lat*6.5,0.5,0.5),s+7)*0.6+bkN(vec3(lat*21.0,0.5,0.5),s+8)*0.4+(h2-0.5)*0.22;
    vec3 c=mix(vec3(0.74,0.55,0.36),vec3(0.95,0.90,0.78),smoothstep(0.30,0.68,b)); c=mix(c,vec3(0.50,0.28,0.18),smoothstep(0.60,0.85,b)*0.75);
    float a=float(s%7),sd=length((t-normalize(vec3(cos(a),-0.33,sin(a))))*vec3(1.0,2.3,1.0)); return mix(c,vec3(0.80,0.30,0.18),smoothstep(0.24,0.10,sd)*0.8);
  }
  if(type==3){ vec3 c=mix(vec3(0.50,0.21,0.11),vec3(0.86,0.56,0.33),h); c=mix(c,vec3(0.28,0.13,0.09),smoothstep(0.54,0.70,h2)*0.65); return mix(c,vec3(0.93,0.91,0.89),smoothstep(0.86,0.92,abs(t.y)+(h-0.5)*0.15)); }
  float crack=1.0-abs(2.0*h2-1.0);
  if(type==4){ crack=pow(crack,9.0); return mix(mix(vec3(0.58,0.76,0.92),vec3(0.95,0.97,1.0),h),vec3(0.22,0.40,0.60),crack*0.75); }
  if(type==5){ emis=pow(crack,7.0)*smoothstep(0.38,0.62,h)+smoothstep(0.66,0.74,h)*0.5; return mix(vec3(0.04,0.035,0.035),vec3(0.15,0.10,0.08),h2); }
  float rim=smoothstep(0.035,0.0,abs(bkN(q*4.5,s+13)-0.72))*0.35; // bare rock: dark plains and the rims of craters
  return mix(vec3(0.15,0.15,0.16),vec3(0.55,0.53,0.50),smoothstep(0.30,0.72,h*0.55+h2*0.45))*(1.0+rim);
}
// a ball seen from infinitely far: rgb already times alpha
vec4 bkPlanet(vec3 d,vec4 A,vec4 B,vec4 C,float px){
  if(dot(d,A.xyz)<0.0||A.w<=0.0) return vec4(0.0);
  vec3 u,v; bkBasis(A.xyz,u,v); vec2 p=vec2(dot(d,u),dot(d,v))/A.w; float r2=dot(p,p); if(r2>6.3) return vec4(0.0);
  vec3 L=vec3(dot(uSunDir,u),dot(uSunDir,v),-dot(uSunDir,A.xyz)),sun=min(uSunCol,vec3(4.0))*0.42; float cl=cos(B.w),sl=sin(B.w),ct=cos(C.w),st=sin(C.w),r=sqrt(r2),aa=2.0*px/A.w;
  vec3 m=vec3(-sl*ct,cl*ct,st),ex=vec3(cl,sl,0.0),ez=cross(ex,m); int type=int(B.x),s=int(B.y); vec4 o=vec4(0.0);
  vec3 airC=type==0?vec3(0.30,0.55,1.0):type==1?vec3(0.9,0.75,0.55):type==3?vec3(0.95,0.55,0.35):type==5?vec3(1.0,0.35,0.12):vec3(0.6,0.8,1.0); float air=type==2?0.0:C.y;
  if(r<1.0){
    vec3 N=vec3(p,sqrt(1.0-r2)),t=vec3(dot(N,ex),dot(N,m),dot(N,ez)); float cs=cos(C.z),sn=sin(C.z),emis; t.xz=mat2(cs,sn,-sn,cs)*t.xz;
    vec3 alb=bkHue(bkSurf(t,type,s,emis),C.x); float dif=dot(N,L),day=clamp(dif*1.08+0.04,0.0,1.0),rim=pow(1.0-N.z,2.5);
    vec3 c=alb*sun*(day+0.012)+vec3(1.0,0.33,0.06)*emis*2.5; c=mix(c,airC*sun*(day*0.9+0.02),clamp(rim*air*1.3,0.0,0.85));
    if(type==0) c+=sun*pow(max(dot(N,normalize(L+vec3(0.0,0.0,1.0))),0.0),60.0)*0.5*day;
    float al=smoothstep(1.0,1.0-aa,r); o=vec4(c*al,al);
  }
  if(air>0.0&&r<1.12){ vec2 e=p/max(r,1e-4); float lit=clamp(dot(vec3(e,0.0),L)*1.3+0.35,0.0,1.0),gl=exp(-max(r-1.0,0.0)*45.0)*smoothstep(0.90,1.0,r)*air*lit*0.9; o.rgb+=airC*sun*gl*(1.0-o.a*0.6); o.a=max(o.a,min(gl*0.5,1.0)); }
  if(B.z>0.0){
    float zr=-(m.x*p.x+m.y*p.y)/m.z; vec3 P=vec3(p,zr); float rho=length(P);
    if(rho>1.22&&rho<2.45&&(r>=1.0||zr>sqrt(1.0-r2))){
      float bd=bkN(vec3(rho*13.0,0.5,0.5),s+5)*0.55+bkN(vec3(rho*51.0,0.5,0.5),s+6)*0.45,a=smoothstep(1.22,1.30,rho)*smoothstep(2.45,2.33,rho)*smoothstep(0.22,0.62,bd)*(1.0-0.9*smoothstep(0.035,0.01,abs(rho-1.93)))*B.z;
      float b=dot(P,L),sh=b<0.0&&length(P-b*L)<1.0?0.06:1.0;
      vec3 rc=bkHue(mix(vec3(0.62,0.55,0.48),vec3(0.92,0.84,0.70),bd),C.x)*sun*sh*(0.3+0.7*abs(dot(m,L)));
      o=vec4(o.rgb*(1.0-a)+rc*a,o.a+(1.0-o.a)*a);
    }
  }
  return o;
}
vec3 backdrop(vec3 rd,vec2 sc){
  float px=uFovT/(0.5*min(uRes.y,uRes.x*1.35)); vec3 g=uBgRot*rd,col;
  if(uBgKind==2){
    vec2 t; if(uBgFlat==1){ t=sc-0.5; float sa=uRes.x/uRes.y; if(sa>uBgC.w) t.y*=uBgC.w/sa; else t.x*=sa/uBgC.w; t=vec2(t.x+0.5,0.5-t.y); } else t=vec2(atan(g.x,g.z)*0.1591549+0.5,0.5-asin(clamp(g.y,-1.0,1.0))*0.3183099);
    col=pow(texture(uBgTex,t).rgb,vec3(2.2));
  } else { vec4 S=SPACE; col=S.rgb+bkStars(g,px,S.a); }
  col*=uBgC.y;
  for(int i=0;i<4;i++){ if(i>=uGxN) break; col+=bkGalaxy(rd,uGxA[i],uGxB[i],uGxC[i]); }
  for(int i=0;i<4;i++){ if(i>=uSunN) break; col+=bkSun(rd,uSunA[i],uSunB[i],i); }
  for(int i=0;i<4;i++){ if(i>=uPlN) break; vec4 P=bkPlanet(rd,uPlA[i],uPlB[i],uPlC[i],px); col=col*(1.0-P.a)+P.rgb; }
  return col;
}
vec3 aces(vec3 x){ return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0); }
vec3 finish(vec3 c){
  c=min(max(c,vec3(0.0)),vec3(256.0))*exp2(uExposure); c=0.18*pow(max(c,vec3(1e-6))/0.18,vec3(uContrast));
  c=max(mix(vec3(dot(c,vec3(0.2126,0.7152,0.0722))),c,uSat),0.0); c=bkHue(c,uHue); return uTone==0?aces(c):uTone==1?c/(1.0+c):clamp(c,0.0,1.0);
}
` + ROUND_SRC + `void main(){ // upside down, as the fractal is
  vec2 px=gl_FragCoord.xy-uFrom,at=vec2(px.x,uRes.y-px.y)+uJitter; float high=min(uRes.y,uRes.x*1.35); vec2 uv=(at-0.5*uRes)/(0.5*high);
  vec3 rd=normalize(uCamFwd+uFovT*(uv.x*uCamRight+uv.y*uCamUp)); if(uRound>0){ vec3 off_; float pa_; rd=roundDir_(at/uRes*2.0-1.0,off_,pa_); }
  vec3 c=backdrop(rd,at/uRes); if(any(isnan(c))||any(isinf(c))) c=vec3(0.0);
  c=uBgKind==2?clamp(c,0.0,1.0):finish(c); c=mix(c*12.92,1.055*pow(max(c,vec3(1e-6)),vec3(1.0/2.4))-0.055,step(0.0031308,c));
  o=vec4(c+(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-0.5)/255.0,1.0);
}`;
const SPACE = `
// the Milky Way with its dark dust, and gas that glows; and, as the fourth number, how close the stars lie there
vec4 bkSpace(vec3 g){
  int s=int(uBgC.x); vec3 so=vec3(float(s%97),float(s%89),float(s%83))*0.37,col=vec3(0.0); float dens=1.0,dark=0.0;
  if(uBgB.x>0.0){
    float c=g.z,wd=mix(0.10,0.27,smoothstep(-0.3,1.0,c)); vec3 w=g*2.6+so; float n1=bkF(w,s+11,5),n2=bkF(w*2.3+n1*1.6,s+17,5),lat=g.y+(n1-0.5)*0.12;
    float band=exp(-lat*lat/(wd*wd)),bulge=c>0.0?exp(-(g.x*g.x*5.0+lat*lat*20.0)):0.0;
    float lane=smoothstep(0.44,0.70,bkF(vec3(g.x,lat*5.5,g.z)*4.2+so+n1,s+23,5))*exp(-lat*lat/(wd*wd*0.45)); dark=min(1.0,lane*uBgB.y*1.5);
    float lum=(band*(0.15+2.6*n2*n2*n2)*(0.3+1.0*smoothstep(-0.8,1.0,c))+bulge*(1.2+1.2*n2))*uBgB.x*(1.0-0.93*dark);
    col+=mix(vec3(0.50,0.62,1.0),vec3(1.0,0.76,0.52),clamp(bulge*1.5+0.45*n1+0.25*c-0.1,0.0,1.0))*lum*0.3*(0.85+0.3*bkN(g*260.0,s+31));
    dens+=uBgB.x*(band*(1.5+6.0*n2*n2)+bulge*7.0)*(1.0-dark);
  }
  if(uBgB.z>0.0){
    vec3 p=g*uBgC.z+so.zxy,w=vec3(bkF(p+3.1,s+41,4),bkF(p+7.7,s+43,4),bkF(p+5.3,s+47,4))-0.5; float n=bkF(p+w*2.4,s+51,6),th=mix(0.74,0.44,uBgB.z);
    float m=smoothstep(th,th+0.34,n); if(m>0.0){ float fil=1.0-abs(2.0*bkF(p*2.1+w*3.6,s+57,5)-1.0),kind=bkF(p*0.7+w,s+61,3),blob=smoothstep(0.58,0.78,bkF(p*3.3+w*4.0,s+67,4))*m; fil*=fil*fil;
    vec3 e=mix(vec3(1.0,0.13,0.22),vec3(0.15,0.75,0.80),smoothstep(0.46,0.60,kind)); e=mix(e,vec3(0.22,0.38,1.0),smoothstep(0.1,0.5,w.x)*0.7); e=mix(e,vec3(1.0,0.62,0.50),m*m*0.35); float fine=bkF(p*7.0+w*9.0,s+71,4);
    col=col*(1.0-0.55*blob)+bkHue(e,uBgB.w)*m*(0.10+1.5*fil*(0.4+m)+0.5*m*m)*(0.55+0.9*fine)*(1.0-0.85*blob)*(0.5+1.6*uBgB.z); dark=max(dark,blob*0.9); }
  }
  return vec4(col,dens*(1.0-0.85*dark));
}
`;
/* Kept on the cube as roots, so that the dark has steps enough. */
const BAKE = TOP + NOISE + SPACE + `
uniform int uFace; uniform float uSide;
void main(){ vec2 q=gl_FragCoord.xy/uSide*2.0-1.0; vec3 d=uFace==0?vec3(1.0,-q.y,-q.x):uFace==1?vec3(-1.0,-q.y,q.x):uFace==2?vec3(q.x,1.0,q.y):uFace==3?vec3(q.x,-1.0,-q.y):uFace==4?vec3(q.x,-q.y,1.0):vec3(-q.x,-q.y,-1.0);
  o=sqrt(clamp(bkSpace(normalize(d))*vec4(vec3(0.25),0.03125),0.0,1.0))+(bkR(ivec3(gl_FragCoord.xy,uFace),977)-0.5)/255.0; }`;
/* bake: the sides of the cube; live: with the cube looked up; fine: everything worked out afresh at every point, for what is kept. */
export const PROGRAMS = {
  bake: BAKE,
  live: TOP + NOISE + SIGHT.replace('SPACE', 'texture(uBgCube,g); S*=S*vec4(vec3(4.0),32.0)'),
  fine: TOP + NOISE + SPACE + SIGHT.replace('SPACE', 'bkSpace(g)')
};
/* The fractal over the sky, both upside down until now, and the darker edges over both. */
export const OVER = `uniform sampler2D src,behind; uniform vec2 size; uniform float vig;
void main(){ vec2 p=vec2(uv.x,1.-uv.y),q=uv*2.-1.; vec4 a=texture(src,p); vec3 c=min(texture(behind,p).rgb*(1.-a.a)+a.rgb,1.); float v=mix(1.,smoothstep(2.2,.4,length(q*vec2(.8,1.))),vig);
  c=mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c))*v; o=vec4(mix(c*12.92,1.055*pow(max(c,vec3(1e-6)),vec3(1./2.4))-.055,step(.0031308,c)),1.); }`;
/* Three small changes to a fractal's shader, made only once a background is in use: haze takes the sky's darkness instead of letting stars
   through, and the second sun and on give light (without shadows). Without them it still works. */
const INTO = [
  ['vec3 aces(vec3 x){', (a) => 'uniform vec3 uBgFog,uLightDir[3],uLightCol[3]; uniform int uLightN;\n' + a],
  ['fre*ao*0.25*air*uAmbient;', (a) => a + ' for(int i=0;i<3;i++){ if(i>=uLightN) break; col+=alb*ao*uLightCol[i]*max(dot(n,uLightDir[i]),0.0); }'],
  ['o=hit?vec4(screen_(finish(col+halo))*solid,solid):', () => 'o=hit?vec4(screen_(finish(mix(uBgFog,col,solid)+halo)),1.0):']
];
export const withLamps = (src) => (src.includes('uLightN') || INTO.some(([a]) => src.split(a).length !== 2) ? src : INTO.reduce((s, [a, b]) => s.replace(a, () => b(a)), src));
