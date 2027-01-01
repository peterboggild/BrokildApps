// node propose.js <folder with copies of Engine.cpp, Engine.h, Presets.cpp>: the audit's range proposals (and two fixes) put into COPIES, never into the product.
//  It also prints every factory value it converted: sound, control, old, new.
const fs = require("fs"), d = process.argv[2], only = (process.argv[3] || "throat,panic,dirt,glide,first,guard,tunnel,fast").split(",");
if (!d) throw new Error("folder?"); const has = k => only.includes(k);
let e = fs.readFileSync(d + "/Engine.cpp", "utf8").replace(/\r/g, ""), h = fs.readFileSync(d + "/Engine.h", "utf8").replace(/\r/g, ""), p = fs.readFileSync(d + "/Presets.cpp", "utf8").replace(/\r/g, "");
const once = (s, a, b) => { const n = s.split(a).length - 1; if (n !== 1) throw new Error(n + " x " + a); return s.replace(a, () => b); };
if (has("res") || has("throat")) e = once(e, "    tg[C_RES] = E.gRes;", `    tg[C_RES] = ${has("res") ? "ftype == 1 ? 1.f - std::pow (1.f - E.gRes, 2.2f) : " : ""}${has("throat") ? "ftype == 3 ? (std::pow (9.f, E.gRes) - 1.f) / 8.f : " : ""}E.gRes;`);
if (has("panic")) e = once(e, "const float base = sm[PANIC_BASE[i]], dep = sm[PANIC_DEPTH[i]];", "const bool rt = i == PN_CHOKE;\n        const float base = rt ? std::sqrt (sm[PANIC_BASE[i]]) : sm[PANIC_BASE[i]], dep = rt ? std::sqrt (sm[PANIC_DEPTH[i]]) : sm[PANIC_DEPTH[i]];");
if (has("tunnel")) {     // the knob k closes at 4 k2 a second; kept in the engine's own amount t (1.25 t2 + .08 t = 4 k2), so that ATTACK's ramp is the same ramp
  e = once(e, "if (e < 1e-5f || noPanic) e = 0.f;", "if (i == PN_TUNNEL) { auto f = [] (float k) { return k > 0.f ? (std::sqrt (0.0064f + 20.f * k * k) - 0.08f) / 2.5f : 0.f; }; const float b = f (sm[PANIC_BASE[i]]); e = b + att * (f (sm[PANIC_DEPTH[i]]) - b); }\n        if (e < 1e-5f || noPanic) e = 0.f;");
  e = once(e, "eff[i] = clampf (e, 0.f, 1.f);", "eff[i] = clampf (e, 0.f, i == PN_TUNNEL ? 2.f : 1.f);");
}
if (has("fast")) {       // a fast LFO adds to FEEDBACK and BITE, as the slow one does
  e = once(e, "{ const float k = clampf (1.f + fm[T_FB] * 1.5f, 0.f, 3.f); p1.fb *= k; p2.fb *= k; }", "{ const float vv = clampf (std::sqrt (std::max (0.f, p1.fb) / 3.2f) + fm[T_FB] * 0.8f, 0.f, 1.f); p1.fb = p2.fb = vv * vv * 3.2f; }");
  e = once(e, "{ const float k = clampf (1.f + fm[T_BITE], 0.f, 2.f); bitePre *= k; bitePost *= k; }", "{ const float vv = clampf (bitePre / 1.9f + fm[T_BITE] * 0.8f, 0.f, 1.f); bitePre = vv * 1.9f; bitePost = vv * 1.7f; }");
  e = once(e, "const bool  biteOn = (cur[C_BITEPRE] > 0.f || inc[C_BITEPRE] != 0.f);", "const bool  biteOn = (cur[C_BITEPRE] > 0.f || inc[C_BITEPRE] != 0.f) || (fast && (ft0 == T_BITE || ft1 == T_BITE));");
}
if (has("dirt")) { e = once(e, "clampf (d1 * 10.f, 0.f, 1.f)", "clampf (d1 * (kind >= 3 ? 4.f : 10.f), 0.f, 1.f)"); e = once(e, "clampf (d2 * 10.f, 0.f, 1.f)", "clampf (d2 * (kind >= 3 ? 4.f : 10.f), 0.f, 1.f)"); }
if (has("glide")) { e = e.split("0.0011f").join("0.00501f"); h = once(h, '"GLIDE",       "PLAY", K_SEC, 0.001f, 2.f, 0.001f', '"GLIDE",       "PLAY", K_SEC, 0.005f, 2.f, 0.005f'); }
if (has("first")) { e = once(e, "    double lastPitch = 60.0;", "    double lastPitch = 60.0; bool anyNote = false;"); e = once(e, "const double from = glideOn ? lastPitch : (double) note;", "const double from = glideOn && anyNote ? lastPitch : (double) note; anyNote = true;"); e = once(e, "    e.lastPitch = 60.0; ", "    e.lastPitch = 60.0; e.anyNote = false; "); }
if (has("guard")) {      // the 25 Hz guard always runs; BEAT only fades it in and out (10 ms), and it stands where it should when silence ends
  e = once(e, "bool guardOn = false;", "bool guardOn = false; float guardW = 0.f;");
  e = once(e, "        if (guardOn) {\n            static const double RR[3]", "        if (chn == 0) guardW = clampf (guardW + (guardOn ? 1.f : -1.f) / (0.01f * (float) sr), 0.f, 1.f);\n        {\n            static const double RR[3]");
  e = once(e, "            o[chn] = clampf ((float) x, -0.985f, 0.985f);", "            if (guardW > 0.f) o[chn] = clampf (guardW >= 1.f ? (float) x : o[chn] + guardW * ((float) x - o[chn]), -0.985f, 0.985f);");
  e = once(e, "    idle = false; quiet = 0;\n    const bool resetPhases", "    if (idle) guardW = std::lround (val[p_b_beat]) > 0 ? 1.f : 0.f;\n    idle = false; quiet = 0;\n    const bool resetPhases");
}
//  the sounds
const LAW = { res: { SCREAM: v => 1 - Math.pow(1 - v, 1 / 2.2), THROAT: v => Math.log(1 + 8 * v) / Math.log(9) } }, out = [], sq = v => v * v;
const name = {}; for (const m of p.matchAll(/SOUND \("([^"]+)",[^\n]*?(S_\w+)\)/g)) name[m[2]] = m[1];
p = p.replace(/static const PresetValue (S_\w+)\[\] = \{([\s\S]*?)\};/g, (all, id, body) => {
  const t = (body.match(/PV\(filt_type, (\w+)\)/) || [, "LADDER"])[1];
  const conv = (key, f) => body = body.replace(new RegExp("PV\\(" + key + ", ([\\d.]+)\\)", "g"), (a, v) => { const n = +f(+v).toFixed(6); out.push([name[id], key, +v, n]); return `PV(${key}, ${n})`; });
  if ((t === "SCREAM" && has("res")) || (t === "THROAT" && has("throat"))) { conv("res", LAW.res[t]); if (!/PV\(res,/.test(body)) console.error("DEFAULT RES in", name[id]); }
  if (has("panic")) for (const k of ["pa_choke", "pd_choke"]) conv(k, sq);
  if (has("tunnel")) for (const k of ["pa_tunnel", "pd_tunnel"]) conv(k, v => Math.sqrt((1.25 * v * v + .08 * v) / 4));
  return `static const PresetValue ${id}[] = {${body}};`;
});
fs.writeFileSync(d + "/Engine.cpp", e); fs.writeFileSync(d + "/Engine.h", h); fs.writeFileSync(d + "/Presets.cpp", p);
for (const r of out) console.log(r.join("\t")); console.error(out.length + " values converted");
