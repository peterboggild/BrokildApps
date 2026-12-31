/*  POCKET DIMENSION - the light in the pocket.

    One language for all sounds: thin light in a deep space, as a long exposure would keep it.  Where an event is comes from
    the meter (across = place, up = pitch, inwards = away) and its last seconds are kept as a row of numbers; what is past
    sinks slowly into the depth.  Each group of sounds has a FORM, which is how that row is read: many hair-fine strands,
    each at a place of its own beside the way the event took.  The graphics card draws them, adds them up as real light
    (more than the screen can show), and only then turns the sum into a picture, so that nothing burns out.

    Forms, colours and numbers: LIGHTS and FORMS in skins.js.  Without the card's help Light.ok is false and the panel
    draws every group with its plain ribbon instead.                                                                  */
const Light = (() => {
  const N = 96, MAXE = 24, FORM = { ribbon: 0, glint: 1, cross: 2, curtain: 3, gather: 4, fold: 5, bundle: 6, dots: 7, meet: 8, veil: 9, body: 10, arcs: 11, mist: 12, head: 13 };
  const VS = `#version 300 es
precision highp float; precision highp sampler2D;
uniform sampler2D D; uniform int row, form; uniform vec4 T, A, B; uniform vec2 size, V, SJ; uniform float time, seed, glow, sink;
out vec2 q; out float al, mx; flat out int rnd;
const float PI = 3.14159265;
float h1 (float n) { return fract(sin(n * 127.1 + 311.7) * 43758.5453); }
//  the row of numbers, read at an age in seconds.  T: time between two of them, age of the first after "now", how long ago it ended, how many
float ix (float a) { a = max(0., a - T.z); return min(a < T.y ? a / max(T.y, 1e-4) : 1. + (a - T.y) / T.x, T.w - 1.); }
vec4 S (int r, float a) { float x = ix(a); int i = int(x), k = min(i + 1, int(T.w) - 1); return mix(texelFetch(D, ivec2(i, row * 2 + r), 0), texelFetch(D, ivec2(k, row * 2 + r), 0), fract(x)); }
float lived (float a) { float born = T.z + T.y + max(0., T.w - 2.) * T.x; return smoothstep(born + .001, born - min(.12, born * .3), a) * smoothstep(T.z - .04, T.z, a); }
//  the older, the calmer: what is past is a mean over a longer moment
float born () { return T.z + T.y + max(0., T.w - 2.) * T.x; }
float ends (float a, float s) { return smoothstep(born(), born() - s, a); }
vec2 P (float a) { float s = .012 + .055 * a; vec2 p = (S(0, a).xy * 3. + (S(0, a + s).xy + S(0, max(0., a - s)).xy) * 2. + S(0, a + 2. * s).xy + S(0, max(0., a - 2. * s)).xy) / 9.; p += vec2(sin(a * 1.3 + seed * 6.3), cos(a * 1.1 + seed * 4.1)) * a * 2.2; return V + (p - V) * (1. - sink * (1. - exp(-a * .75))); }
//  A: life in seconds, reach, second reach, speed of the turning; B: thickness, brightness
vec2 F (float j, float u, out float a, out float m, out float w) {
  float L = A.x, o = j * 2. - 1., r = h1(j * 91.7 + floor(seed * 64.)), age = u * L; w = B.x; m = .5; vec2 c;
  if (form == 0) { c = P(age); a = pow(1. - u, 1.5) * sqrt(S(0, age).w) * lived(age); m = 1. - u; return c + vec2(0, o * 1.3 * (1. - u)); }
  if (form == 1) { c = P(age); float l = S(0, age).w; a = pow(1. - u, 2.) * l * lived(age) * (.4 + .6 * r); m = 1. - .7 * u; float e = age / L; return c + vec2(sin(age * 9. + r * 6.3), cos(age * 11. + r * 9.)) * A.y * e * (r - .2); }
  if (form == 2) { float x = sign(o) * pow(abs(o), 1.7), k = h1(j * 53.1 + seed), late = abs(x) * .10, g = S(0, T.z + late).w, y = u * 2. - 1., H = A.y * exp(-5. * x * x) * (.25 + .75 * k) * (.35 + .65 * glow); c = P(T.z + late); a = (glow * .55 + .45 * g * step(T.z, .001)) * exp(-3.4 * x * x) * pow(1. - y * y, 2.) * (.12 + .88 * k * k); m = exp(-5. * y * y) * exp(-2. * x * x); float tl = A.w * (seed - .5); return c + vec2(x * A.z * (.6 + .4 * glow) + sin(tl) * y * H, cos(tl) * y * H); }
  if (form == 3) { age = j * L; c = P(age); float l = S(0, age).w, g = 1. - exp(-age * 1.1), q3 = h1(j * 53.1), len = (10. + A.y * g) * (.4 + .6 * l) * (.35 + .65 * sqrt(q3)) * (.6 + .4 * sin(age * 3.1 + seed * 9.) * sin(age * 1.7)); a = sqrt(l) * lived(age) * ends(age, .4) * pow(1. - j, 1.25) * exp(-3.1 * u) * pow(1. - u, .6) * (.12 + .88 * r * r); m = pow(1. - u, 1.6);
    return c + vec2(sin(u * 2.4 + age * 1.5 + seed * 6.) * A.z * u + (r - .5) * 14. * u, u * len); }
  if (form == 4) { float v = 1. - u; c = P(T.z + .12 * v); float H = min(A.y, max(90., c.y - 40.)) * (.78 + .22 * r), y4 = 74. * (.6 + .4 * r) - u * (H + 74.), tw = u * 2.2 + o * 1.5 + time * .30 + seed * 6.3, Y4 = c.y + y4; a = glow * smoothstep(0., .55, u) * pow(v, .70) * (.12 + .88 * r * r) * (.25 + .75 * abs(cos(tw))); m = .10 + .90 * exp(-14. * (u - .42) * (u - .42));
    return c + vec2(A.z * (.05 + .95 * pow(v, 1.15)) * sin(tw) + (sin(Y4 * .021 + time * .55) * 15. + sin(Y4 * .047 - time * .4) * 4.) * u, y4); }
  if (form == 5) { float x = u * 2. - 1., e = 1. - x * x, R = A.y * (.55 + .45 * glow), th = x * 2.5 + time * A.w + seed * 6.3, y = sin(x * 2.2 - time * .37 + seed * 4.) * A.z * .62 + sin(x * 4.1 + time * .23 + seed * 9.) * A.z * .22, tw = cos(th + o * .55), wd = A.z * (.35 + .65 * e); c = P(T.z + .16 * u); a = glow * pow(e, 1.5) * (.18 + .82 * r * r) * (.15 + .85 * pow(1. - o * o, .7)) * (.35 + .65 * abs(sin(th + o * .55))); m = .15 + .85 * abs(sin(th + o * .55)) * e; float tl = .30 * sin(time * .21 + seed * 5.); vec2 q5 = vec2(x * R + o * 16. * sin(th), y + o * wd * tw); return c + vec2(q5.x * cos(tl) - q5.y * sin(tl), q5.x * sin(tl) + q5.y * cos(tl)); }
  if (form == 6) { float x = u * 2. - 1., e = 1. - x * x, k = .25 + .75 * h1(j * 37.), f = r * 6.283, w3 = f + x * (2.6 + .8 * sin(seed * 9.)) + time * A.w * (.7 + .3 * k), R = A.z * k * (.30 + .70 * e) * (.6 + .4 * glow); c = P(T.z + .10 * u); a = glow * pow(e, 1.1) * (.10 + .90 * pow(.5 + .5 * cos(w3), 1.7)) * (.35 + .65 * h1(j * 71.)); m = .5 + .5 * cos(w3) - .35 * k; float tl = .22 * (seed - .5) + .10 * sin(time * .3 + seed * 6.), X = x * A.y * (.72 + .28 * h1(j * 19.)) + (h1(j * 7.7) - .5) * 30., Y = sin(w3) * R + sin(x * 1.7 + seed * 6. + time * .25) * 9.; return c + vec2(X * cos(tl) - Y * sin(tl), X * sin(tl) + Y * cos(tl)); }
  if (form == 7) { age = (j * SJ.y - .5 + fract(time / A.w)) * A.w; c = P(age); float l = S(0, age).w, e = age / L; a = e < 1. ? l * lived(age) * pow(1. - e, 1.4) * (1. - exp(-age * 5.)) : 0.; m = 1. - e; float q7 = h1(floor(j * SJ.y) - floor(time / A.w) + seed * 31.), z7 = 1. + 9. * q7 * q7 * q7; w = B.x * (.5 + .6 * l) * z7; a /= pow(z7, 1.55); return c; }
  if (form == 8) { float x = u * 2. - 1., e = 1. - x * x, tt = S(1, T.z).z, open = .10 + .90 * pow(max(0., 1. - tt), .8), ax = abs(x), y = o * A.z * open * pow(ax, 1.5) * (1. + .25 * sin(time * .5 + o * 2. + seed * 6.)) * (x < 0. ? 1. : .8) + sin(x * 1.9 + seed * 6.3 + time * .22) * 13. * ax; c = P(T.z + .12 * ax); a = glow * pow(e, 1.2) * (.25 + .75 * r) * (.35 + .65 * exp(-7. * x * x)) * (1. - .4 * abs(o)); m = .15 + .85 * exp(-5. * x * x); float tl = .24 * (seed - .5); vec2 p8 = vec2(x * A.y * (.8 + .2 * r), y); return c + vec2(p8.x * cos(tl) - p8.y * sin(tl), p8.x * sin(tl) + p8.y * cos(tl)); }
  if (form == 9) { c = P(T.z); float x = o * A.y, y = u * 2. - 1., e = max(0., 1. - o * o); x += 14. * sin(x * .039 + time * .30 + seed * 6.3) + 3. * sin(x * .08 - time * .4 + seed * 11.); float hh = A.z * (.35 + .65 * e) * (.72 + .28 * sin(x * .031 + time * .21)) * (.7 + .3 * r); a = glow * pow(e, 1.4) * pow(max(0., 1. - y * y), 2.) * (.35 + .65 * r); m = exp(-3. * y * y) * e;
    return c + vec2(x + y * (5. + 7. * sin(x * .012 + seed * 5.)), y * hh + 14. * sin(x * .017 + time * .27 + seed * 4.)); }
  if (form == 10) { c = P(T.z); float t = u * 2. * PI, k = h1(j * 37.7), p = k * PI + time * A.w * (.6 + .8 * r), R = A.y * (.25 + .85 * h1(j * 61.3)) * (.75 + .25 * glow), x = cos(t) * R * (1. + .35 * sin(t + p * 2. + r * 6.)), y = sin(t) * R * (1. + .30 * sin(2. * t - time * .23 + k * 6.3)); a = glow * pow(.5 + .5 * sin(t * 1. + r * 6.28 + time * .31), 2.) * (.4 + .6 * r); m = .35 + .65 * (1. - R / (A.y * 1.1)); vec2 off = vec2(h1(j * 11.9) - .5, h1(j * 23.3) - .5) * A.y; return c + off * vec2(1.7, .7) + vec2(x * 1.9 + y * .5, y * A.z); }
  if (form == 11) { float k = floor(j * SJ.y) + fract(time / A.w), n = floor(time / A.w) - floor(j * SJ.y), beat_ = mod(n, 4.) < .5 ? 1. : .26; age = k * A.w; c = P(age); float l = S(0, age).w, e = age / L, y = u * 2. - 1., len = A.y * (.35 + .65 * l) * (.55 + .45 * beat_) * (1. - .45 * e), tl = .35 * (seed - .5) + .06; a = e < 1. && n >= 0. ? sqrt(l) * lived(age) * pow(1. - e, 1.5) * smoothstep(0., .05, age) * pow(max(0., 1. - y * y), 2.2) * beat_ : 0.; m = (1. - e) * (.4 + .6 * beat_) * (1. - .5 * y * y); return c + vec2(sin(tl), cos(tl)) * y * len + vec2(cos(tl), -sin(tl)) * (y * y - .15) * A.z * len; }
  if (form == 12) { age = j * L; c = P(age); float e = age / L, th = S(1, age).y; a = clamp(th * 1.2, 0., 1.) * clamp(S(0, age).w * 1.5, 0., 1.) * pow(1. - e, 1.5) * lived(age) * (.5 + .5 * r); w = 16. + (24. + 34. * th) * sqrt(e); m = .3 * (1. - e); return c + vec2(r - .5, h1(j * 53.) - .5) * 46. * e; }
  c = P(0.); float l = S(0, 0.).w; a = T.z > 0. ? 0. : (.35 + .65 * min(1., l)) * smoothstep(0., .02, l) * (j < .5 ? 1. : .06); w = (1.5 + 1.7 * sqrt(min(l, 1.2))) * (j < .5 ? 1. : 3.6) * B.x; m = j < .5 ? 1.35 : .8; return c;
}
void main () {
  float j = (float(gl_InstanceID) + .5) / SJ.y, u = float(gl_VertexID / 2) / SJ.x, s = float(gl_VertexID & 1) * 2. - 1., a, m, w, a2, m2, w2; bool dot_ = form == 7 || form >= 12;
  vec2 p = F(j, dot_ ? 0. : u, a, m, w); rnd = dot_ ? 1 : 0; float hw = w * 2.2 + .6;
  if (dot_) { q = vec2(u * 2. - 1., s); p += q * hw; }
  else { float e = .5 / SJ.x; vec2 t = F(j, min(1., u + e), a2, m2, w2) - F(j, max(0., u - e), a2, m2, w2); float l = length(t); vec2 n = l > 1e-4 ? vec2(-t.y, t.x) / l : vec2(0, 1); q = vec2(0, s); p += n * s * hw; }
  al = a * B.y; mx = m; gl_Position = vec4(p / size * vec2(2, -2) + vec2(-1, 1), 0, 1);
}`;
  const FS = `#version 300 es
precision highp float; in vec2 q; in float al, mx; flat in int rnd; uniform vec3 core, edge; out vec4 o;
void main () { float d = rnd == 1 ? dot(q, q) : q.y * q.y, g = max(0., exp(-d * 4.8) - .008); vec3 c = mix(edge, core, clamp(mx, 0., 1.)) * (1. + max(0., mx - 1.) * 2.); o = vec4(c * al * g, 0); }`;
  const QS = `#version 300 es
void main () { gl_Position = vec4(float(gl_VertexID & 1) * 4. - 1., float(gl_VertexID >> 1) * 4. - 1., 0, 1); }`;
  //  the sum of light, with a little of it spread by the lens, turned into a picture
  const RS = `#version 300 es
precision highp float; uniform sampler2D H; uniform vec2 px, V, size, wide; uniform vec3 haze; uniform float air, bloom; out vec4 o;
//  the fractal: 1 = a place in its book, two neighbouring pages one over the other, 2 = the small live picture.  fr: its middle and half its size, fq: place, light, contrast
uniform highp sampler2DArray BK; uniform sampler2D LV; uniform int fm; uniform vec4 fr; uniform vec3 fq, fcore, fedge; uniform vec4 grid;
vec4 cub (float v) { vec4 n = vec4(1, 2, 3, 4) - v, s = n * n * n; float x = s.x, y = s.y - 4. * s.x, z = s.z - 4. * s.y + 6. * s.x; return vec4(x, y, z, 6. - x - y - z) / 6.; }
//  soft between points: four looks, each between four
vec4 four (vec2 at, out vec4 g) { vec2 f = fract(at - .5), i = at - .5 - f; vec4 x = cub(f.x), y = cub(f.y), s = vec4(x.xz + x.yw, y.xz + y.yw); g = vec4(s.x / (s.x + s.y), s.z / (s.z + s.w), 0, 0); return vec4(i.xx + vec2(-.5, 1.5) + x.yw / s.xy, i.yy + vec2(-.5, 1.5) + y.yw / s.zw); }
float page (vec2 u, float n) { vec2 pg = vec2(mod(n, grid.x), mod(floor(n / grid.x), grid.y)), Z = vec2(textureSize(BK, 0).xy); vec4 g, a = four(clamp(u, .004, .996) * Z / grid.xy, g); a = (a + vec4(pg.xx, pg.yy) * vec4(Z.xx / grid.xx, Z.yy / grid.yy)) / Z.xxyy; float l = floor(n / (grid.x * grid.y)); return mix(mix(texture(BK, vec3(a.yw, l)).r, texture(BK, vec3(a.xw, l)).r, g.x), mix(texture(BK, vec3(a.yz, l)).r, texture(BK, vec3(a.xz, l)).r, g.x), g.y); }
${Fractal.MOVE}
vec3 fractal (vec2 p) { vec2 u = (p - fr.xy) / fr.zw * .5 + .5; float ring = 0.; vec2 at = vec2(u.x * 2. - 1., (1. - u.y * 2.) * ${(Fractal.BOOK.h / Fractal.BOOK.w).toFixed(5)}); if (fm == 1) { vec2 v = moved(at, ring); u = vec2(v.x * .5 + .5, .5 - .5 * v.y / ${(Fractal.BOOK.h / Fractal.BOOK.w).toFixed(5)}); } if (fm == 0 || u.x < 0. || u.y < 0. || u.x > 1. || u.y > 1.) return vec3(0); float v;
  if (fm == 1) { float n = fq.x * (grid.z - 1.), i = min(floor(n), grid.z - 2.); v = mix(page(u, i), page(u, i + 1.), n - i); v = cut(v * (1. + .5 * ring) + .10 * ring, at, .9); }
  else { vec2 Z = vec2(textureSize(LV, 0)); vec4 g, a = four(vec2(u.x, 1. - u.y) * Z, g) / Z.xxyy; v = mix(mix(texture(LV, a.yw).r, texture(LV, a.xw).r, g.x), mix(texture(LV, a.yz).r, texture(LV, a.xz).r, g.x), g.y); }
  v = pow(max(v, 0.), 2.45 * fq.z); return mix(fedge, fcore, smoothstep(.03, .60, v)) * v * fq.y * 1.9; }
//  nine looks at a small copy, so that its squares cannot be seen
vec3 wideAt (vec2 uv, float l) { vec2 e = exp2(l) / px; vec3 s = textureLod(H, uv, l).rgb * 4.; for (int i = -1; i <= 1; i += 2) { s += 2. * (textureLod(H, uv + vec2(e.x * float(i), 0), l).rgb + textureLod(H, uv + vec2(0, e.y * float(i)), l).rgb); s += textureLod(H, uv + vec2(e.x, e.y * float(i)), l).rgb + textureLod(H, uv + vec2(-e.x, e.y * float(i)), l).rgb; } return s / 16.; }
void main () { vec2 uv = gl_FragCoord.xy / px; vec3 c = texelFetch(H, ivec2(gl_FragCoord.xy), 0).rgb; c += bloom * (wideAt(uv, 2.) * .34 + wideAt(uv, 3.) * .36 + wideAt(uv, 4.) * .30);
  vec2 p = vec2(uv.x, 1. - uv.y) * size, d = (p - V) / wide; c += haze * air * exp(-3. * dot(d, d)) + fractal(p);
  float k = max(c.r, max(c.g, c.b)); c = mix(c, vec3(dot(c, vec3(.3, .5, .2))), .10 + .34 * smoothstep(.5, 4., k)); c *= (1. - exp(-k)) / max(k, 1e-5); c = pow(c, vec3(1. / 2.2)); float g = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5; c = max(c + g * 1.6 / 255. * step(.004, k), 0.); float cov = 0.; if (fm > 0) { vec2 u = abs(p - fr.xy) / fr.zw; cov = .80 * min(1., fq.y * 2.6) * smoothstep(1.05, .35, length(u)); } o = vec4(c, max(max(c.r, max(c.g, c.b)) * .72, cov)); }`;
  /*  Super 8 over what is in the opening: plain copies out of Syn's film filter (music-video-maker/js/effects.js), eased: the
      sound's own hue stays (a third of the warm tint), few scratches, a faint leak of light.  Eighteen pictures a second. */
  const MS = `#version 300 es
precision highp float; precision highp int; uniform sampler2D src; uniform vec2 size, px; uniform vec4 box; uniform int fr; uniform float amount; uniform vec3 haze; out vec4 o;
uint pcg (uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float rnd (ivec3 p) { return float(pcg(uint(p.x) + pcg(uint(p.y) + pcg(uint(p.z))))) / 4294967295.; }
float wave (float x, int k, int s) { float i = floor(x), f = x - i; f = f * f * (3. - 2. * f); return mix(rnd(ivec3(int(i), k, s)), rnd(ivec3(int(i) + 1, k, s)), f) * 2. - 1.; }
float cloud (vec2 p, int s) { vec2 i = floor(p), f = p - i; f = f * f * (3. - 2. * f); ivec2 k = ivec2(i); return mix(mix(rnd(ivec3(k, s)), rnd(ivec3(k + ivec2(1, 0), s)), f.x), mix(rnd(ivec3(k + ivec2(0, 1), s)), rnd(ivec3(k + ivec2(1, 1), s)), f.x), f.y); }
float grey (vec3 c) { return dot(c, vec3(.299, .587, .114)); }
float specks (vec2 at, float much) { vec2 p = at / 24.; ivec2 c = ivec2(floor(p)); vec2 f = fract(p); if (rnd(ivec3(c, fr)) > much) return 0.; vec2 m = .25 + .5 * vec2(rnd(ivec3(c, fr + 1)), rnd(ivec3(c, fr + 2))), d = f - m; float r = .03 + .10 * pow(rnd(ivec3(c, fr + 3)), 3.); d.x *= 1. + rnd(ivec3(c, fr + 4)); return smoothstep(r, r * .5, length(d)); }
void main () {
  float ft = float(fr) / 18.; vec2 at = vec2(gl_FragCoord.x, px.y - gl_FragCoord.y) / px * size, w = (at - box.xy) / box.zw;             //  in the pocket's own points
  vec2 off = vec2(wave(ft * 5., 61, 0), wave(ft * 7., 62, 0) * 1.3) * .9 + vec2(0., (rnd(ivec3(fr, 63, 0)) - .5) * .7), uv = gl_FragCoord.xy / px + off * amount / size, d = vec2(.75, .30) / size, e = vec2(-.30, .75) / size;
  vec4 was = texelFetch(src, ivec2(gl_FragCoord.xy), 0), a = texture(src, uv) * .36 + (texture(src, uv + d) + texture(src, uv - d) + texture(src, uv + e) + texture(src, uv - e)) * .16;
  vec3 c = a.rgb; float y = grey(c); c = mix(vec3(y), c, 1.10); c = c * c * (3. - 2. * c) * .40 + c * .60; c *= vec3(1.033, 1., .945); c += haze * .055 * (1. - y) + vec3(.010, .004, -.002) * (1. - y);
  float g = cloud(at / 1.25, fr) + cloud(at / 2.4, fr + 9) - 1.; c += g * (.045 + .055 * smoothstep(0., .35, y)) * (1.1 - y); float dust = specks(at, .010) * step(.5, rnd(ivec3(fr, 64, 1))); c = mix(c, vec3(.03), dust * .7);
  int k = fr / 23; if (rnd(ivec3(3, k, 81)) < .22) { float x = rnd(ivec3(3, k, 82)) + wave(ft * 3., 3, 83) * .003; c += smoothstep(.9, .15, abs(w.x - x) * box.z) * (.25 + .75 * cloud(vec2(at.y * .05 + ft * 9., 3.), 84)) * .07; }
  float lk = smoothstep(.62, 1., cloud(vec2(ft * .5, 3.), 65)), s = smoothstep(.40, 0., w.x + .10 * wave(w.y * 2. + ft * 1.4, 66, 0)); c += mix(haze * 1.6, vec3(.60, .26, .08), .33) * s * lk * .16;
  c *= 1. + (rnd(ivec3(fr, 68, 0)) - .5) * .085; c *= 1. - .34 * pow(clamp(length(w * 2. - 1.) / 1.414, 0., 1.), 2.6); c = max(c, 0.);
  //  grain that takes light away covers the depth behind by as much
  float cover = clamp(max(a.a + max(0., -g) * .10 + dust * .7, max(c.r, max(c.g, c.b))), 0., 1.); o = mix(was, vec4(c, cover), amount);
}`;
  let gl = null, cv = null, prog = null, res = null, tex = null, hdr = null, fbo = null, W = 0, H = 0, U = {}, R = {}; let book = null, wanted = '', film = null, Q = {}, pic = null, small = null; const progs = {}; const data = new Float32Array(N * 4 * 2 * MAXE), lin = c => c.map(v => Math.pow(v / 255, 2.2));
  const me = { ok: false, N, MAXE, FORM, data };
  function build (vs, fs) { const p = gl.createProgram(); for (const [t, s] of [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]]) { const q = gl.createShader(t); gl.shaderSource(q, s); gl.compileShader(q); if (! gl.getShaderParameter(q, gl.COMPILE_STATUS) && ! gl.isContextLost()) throw new Error(gl.getShaderInfoLog(q)); gl.attachShader(p, q); } gl.linkProgram(p); const u = {}, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); for (let i = 0; i < n; ++i) { const k = gl.getActiveUniform(p, i).name; u[k] = gl.getUniformLocation(p, k); } return [p, u]; }
  function start () {
    me.ok = false; for (const k in progs) delete progs[k]; small = pic = null; T.q = []; T.now = null; T.ext = gl.getExtension("EXT_disjoint_timer_query_webgl2"); if (! gl.getExtension("EXT_color_buffer_float") && ! gl.getExtension("EXT_color_buffer_half_float")) return;
    [prog, U] = build(VS, FS); [res, R] = build(QS, RS); [film, Q] = build(QS, MS); book = null; wanted = ""; tex = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, tex); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA32F, N, 2 * MAXE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST); gl.bindVertexArray(gl.createVertexArray()); W = 0; hdr = null; me.ok = true;
  }
  me.init = c => { cv = c; try { gl = c.getContext("webgl2", { alpha: true, premultipliedAlpha: true, antialias: false, depth: false, powerPreference: "low-power" }); if (gl) start(); } catch (e) { me.ok = false; me.trouble = String(e.message || e); }
    c.addEventListener("webglcontextlost", e => { e.preventDefault(); me.ok = false; }); c.addEventListener("webglcontextrestored", () => { try { start(); } catch (e) { me.ok = false; } me.onback && me.onback(); }); };
  function room (w, h) { if (W === w && H === h) return; W = cv.width = w; H = cv.height = h; if (hdr) { gl.deleteTexture(hdr); gl.deleteFramebuffer(fbo); } hdr = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, hdr); gl.texStorage2D(gl.TEXTURE_2D, 1 + Math.floor(Math.log2(Math.max(w, h))), gl.RGBA16F, w, h); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE); fbo = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, hdr, 0); }
  /*  The book of a group: its sheets are fetched, unpacked beside the page's own work and handed to the card one at a time.
      Only one book is ever held.  When it is there, ready () is called.                                              */
  //  the sheets as they were fetched, still packed, 20 MB if all ten books have been opened: WebView2 never lets go of what it
  //  has served, so each is asked for once and no more
  const packed = {};
  const drop = () => { if (book && gl) gl.deleteTexture(book.tex); book = null; };
  me.open = async (look, ready) => { const F = Fractal.BOOK, s = Fractal.WAYS[look]; if (wanted === (s ? look : "")) return; wanted = s ? look : ""; if (! s || ! me.ok) { drop(); return; }
    const n = Math.ceil(s.pages / (F.across * F.down)), b = { look, n: s.pages, tex: null }, mine = () => wanted === look && me.ok;
    try { for (let i = 0; i < n; ++i) { const u = "/books/" + look.toLowerCase() + "-" + String(i).padStart(2, "0") + ".webp"; if (! packed[u]) { const r = await fetch(u); if (! r.ok) throw new Error("no sheet " + i); packed[u] = await r.blob(); } const m = await createImageBitmap(packed[u], { colorSpaceConversion: "none", premultiplyAlpha: "none" }); if (! mine()) { m.close(); if (b.tex) gl.deleteTexture(b.tex); return; }
        if (! b.tex) { drop(); b.tex = gl.createTexture(); gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D_ARRAY, b.tex); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, 1, gl.R8, m.width, m.height, n); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D_ARRAY, k, v); }
        gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D_ARRAY, b.tex); gl.texSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, i, m.width, m.height, 1, gl.RED, gl.UNSIGNED_BYTE, m); gl.activeTexture(gl.TEXTURE0); m.close(); }
      book = b; ready && ready(); } catch (e) { me.trouble = String(e.message || e); if (b.tex) gl.deleteTexture(b.tex); if (wanted === look) wanted = "-"; } };
  me.book = () => book && book.look;
  /*  The same fractal worked out now: small, few steps, softened (Fractal.LIVE).  Each shape's program is made once, beside the
      page's own work; until it is there live () is false.  The first pictures are timed: a card that needs more than a fifth
      of the time between two pictures is too slow for it (me.slow), and the panel leafs through the book instead.        */
  me.live = look => { const w = Fractal.WAYS[look]; if (! w || ! me.ok || me.slow) return false; const p = progs[w.shape] || (progs[w.shape] = Fractal.make(gl, w.shape)), ok = p.ready(); if (p.trouble) { me.trouble = p.trouble; tooSlow(); } return ok; };
  const tooSlow = () => { if (me.slow) return; me.slow = true; me.onslow && me.onslow(); };
  function target (w, h) { const t = gl.createTexture(), b = gl.createFramebuffer(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA8, w, h); for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.LINEAR); for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE); gl.bindFramebuffer(gl.FRAMEBUFFER, b); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t, 0); return { tex: t, fbo: b, w, h }; }
  const sized = (t, w, h) => { if (t && t.w === w && t.h === h) return t; if (t) { gl.deleteTexture(t.tex); gl.deleteFramebuffer(t.fbo); } return target(w, h); };
  function drawLive (f, w, h) { const way = Fractal.WAYS[f.look]; small = sized(small, w, h); clock(); gl.bindFramebuffer(gl.FRAMEBUFFER, small.fbo); Fractal.draw(gl, progs[way.shape], Fractal.at(f.look, f.q, f.play), w, h, Object.assign({}, Fractal.LIVE, way.live)); clock(1); gl.viewport(0, 0, W, H); }
  //  the card's own clock round the live picture, for the first pictures only; without one, how long it is until the card has done it
  const LIMIT = 11, T = { n: 0, ms: [], q: [], ext: null, now: null }; me.times = T.ms;
  function clock (end) {
    if (! end) { for (let i = T.q.length; i--;) { const [q, t0] = T.q[i]; let ms = -1; if (T.ext) { if (gl.getQueryParameter(q, gl.QUERY_RESULT_AVAILABLE)) { ms = gl.getParameter(T.ext.GPU_DISJOINT_EXT) ? -2 : gl.getQueryParameter(q, gl.QUERY_RESULT) / 1e6; gl.deleteQuery(q); } } else if (gl.clientWaitSync(q, 0, 0) !== gl.TIMEOUT_EXPIRED) { ms = Math.max(0, performance.now() - t0 - 60); gl.deleteSync(q); } if (ms === -1) continue; T.q.splice(i, 1); if (ms >= 0) T.ms.push(ms); if (T.ms.length === 12 || T.ms.length === 30) { const a = T.ms.slice(3).sort((x, y) => x - y); if (a[a.length >> 1] * (me.drag || 1) > LIMIT) tooSlow(); } }
      if (T.n < 40 && T.ext) { T.now = gl.createQuery(); gl.beginQuery(T.ext.TIME_ELAPSED_EXT, T.now); } }
    else if (T.now) { gl.endQuery(T.ext.TIME_ELAPSED_EXT); T.q.push([T.now, 0]); T.now = null; ++T.n; } else if (! T.ext && T.n < 40) { T.q.push([gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0), performance.now()]); ++T.n; }
  }
  me.clear = () => { if (! me.ok || ! W) return; gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); };
  /*  E: the events, each { T, seed, glow, time, light, layers: [[form name, numbers, gain], ...] }; o: size of the picture and of
      the pocket, the point where everything vanishes, how much air is lit and in which colour                         */
  me.draw = (E, o) => {
    if (! me.ok) return; room(o.w, o.h); gl.viewport(0, 0, W, H); gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT);
    if (E.length) { gl.useProgram(prog); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, tex); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, N, 2 * E.length, gl.RGBA, gl.FLOAT, data); gl.uniform1i(U.D, 0); gl.uniform2f(U.size, o.size[0], o.size[1]); gl.uniform2f(U.V, o.V[0], o.V[1]); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE);
      E.forEach((e, i) => { gl.uniform1i(U.row, i); gl.uniform4f(U.T, ...e.T); gl.uniform1f(U.seed, e.seed); gl.uniform1f(U.glow, e.glow); gl.uniform1f(U.time, e.time);
        for (const [name, f, gain] of e.layers) { if (! (gain > .004)) continue; const mist = name === "mist"; gl.uniform3f(U.core, ...lin(mist ? e.light.edge : e.light.core)); gl.uniform3f(U.edge, ...lin(mist ? e.light.haze : e.light.edge)); gl.uniform1i(U.form, FORM[name]); gl.uniform4f(U.A, f.life, f.reach || 0, f.reach2 || 0, f.turn || 0); gl.uniform4f(U.B, f.thin, f.bright * gain, 0, 0); gl.uniform1f(U.sink, f.sink === undefined ? .3 : f.sink); gl.uniform2f(U.SJ, f.along || 1, f.strands); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 2 * ((f.along || 1) + 1), f.strands); } });
      gl.disable(gl.BLEND); }
    const f = o.fractal, fm = ! f ? 0 : f.mode === "live" && me.live(f.look) ? 2 : book && book.look === f.look ? 1 : 0, S8 = o.film > .002, D = fm === 2 && (Fractal.WAYS[f.look].live || {}).div || Fractal.LIVE.div; if (fm === 2) drawLive(f, Math.max(16, Math.round(f.half[0] * 2 / o.size[0] * W / D)), Math.max(8, Math.round(f.half[1] * 2 / o.size[1] * H / D)));
    if (S8) pic = sized(pic, W, H); gl.bindFramebuffer(gl.FRAMEBUFFER, S8 ? pic.fbo : null); gl.useProgram(res); gl.uniform1i(R.BK, 1); gl.uniform1i(R.LV, 2); gl.uniform1i(R.fm, fm); if (fm) { gl.uniform4f(R.fr, ...f.mid, ...f.half); gl.uniform3f(R.fq, f.q, f.light, f.tone); gl.uniform3f(R.fcore, ...lin(f.colour.core)); gl.uniform3f(R.fedge, ...lin(f.colour.edge)); if (fm === 1) { Fractal.setMove(gl, { MV: R.MV, RG: R["RG[0]"], CT: R.CT }, (f.play && f.play.move) || Fractal.MOVE0); gl.uniform4f(R.grid, Fractal.BOOK.across, Fractal.BOOK.down, book.n, 0); gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D_ARRAY, book.tex); } else { gl.activeTexture(gl.TEXTURE2); gl.bindTexture(gl.TEXTURE_2D, small.tex); } gl.activeTexture(gl.TEXTURE0); } gl.bindTexture(gl.TEXTURE_2D, hdr); gl.generateMipmap(gl.TEXTURE_2D); gl.uniform1i(R.H, 0); gl.uniform2f(R.px, W, H); gl.uniform2f(R.V, ...o.V); gl.uniform2f(R.size, ...o.size); gl.uniform2f(R.wide, ...o.wide); gl.uniform3f(R.haze, ...lin(o.haze)); gl.uniform1f(R.air, o.air); gl.uniform1f(R.bloom, o.bloom); gl.drawArrays(gl.TRIANGLES, 0, 3);
    if (S8) { gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.useProgram(film); gl.bindTexture(gl.TEXTURE_2D, pic.tex); gl.uniform1i(Q.src, 0); gl.uniform2f(Q.size, ...o.size); gl.uniform2f(Q.px, W, H); gl.uniform4f(Q.box, ...o.box); gl.uniform1i(Q.fr, o.picture); gl.uniform1f(Q.amount, o.film); gl.uniform3f(Q.haze, ...o.haze.map(v => v / 255)); gl.drawArrays(gl.TRIANGLES, 0, 3); }
  };
  return me;
})();
