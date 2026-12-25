// Where the bars and beats are: a tempo, and time signatures from a bar on (as in Spor, core rules.h). Beats are quarter notes.
export function barMap(song) {
  const spb = song.rate * 60 / (song.bpm || 120), sigs = (song.sigs?.length ? song.sigs : [{ bar: 1, num: 4, den: 4 }]).map(s => ({ bar: s.bar ?? 1, num: Math.max(1, s.num ?? 4), den: Math.max(1, s.den ?? 4) })).sort((a, b) => a.bar - b.bar);
  if (sigs[0].bar > 1) sigs.unshift({ bar: 1, num: 4, den: 4 });
  let beat = 0; const runs = sigs.map((s, i) => { const r = { ...s, beat, len: s.num * 4 / s.den }; if (sigs[i + 1]) beat += (sigs[i + 1].bar - s.bar) * r.len; return r; });
  const at = f => { let r = runs[0]; for (const x of runs) if (x.beat * spb <= f + 0.5) r = x; return r; };
  const bar = f => { const r = at(f); return r.bar + (f / spb - r.beat) / r.len; };                         // 1 = the first bar; with its fraction
  const frame = b => { let r = runs[0]; for (const x of runs) if (x.bar <= b + 1e-9) r = x; return Math.round((r.beat + (b - r.bar) * r.len) * spb); };
  return { spb, runs, bar, frame, sig: at,
    /** the beats from frame a up to b: {f, one} (one: the first of a bar) */
    beats(a, b) { const out = []; for (let n = Math.max(1, Math.floor(bar(a) - 1e-6)); frame(n) < b; n++) { const r = at(frame(n)), step = 4 / r.den * spb, f0 = (r.beat + (n - r.bar) * r.len) * spb; for (let k = 0; k < r.num; k++) { const f = Math.round(f0 + k * step); if (f >= a && f < b) out.push({ f, one: k === 0 }); } } return out; },
    /** the nearest bar line */
    snap: f => frame(Math.max(1, Math.round(bar(f)))),
    beatOf: q => Math.round(q * spb) };
}
