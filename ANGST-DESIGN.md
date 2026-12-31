# ANGST - design

Peter, 2026-12-31: "nasty, hard, prominent, sinister and hard-hitting bass sounds, with intuitive controls", a
"Panic attack" section "for unique, strange and unusual knobs, both within and after synth engine"; "not overly complex";
"maybe a few more aux oscillators"; "It has to sound very very good to be useful: aggressive bass VST3 is crowded."
Go given the same day. A ChatGPT decal round for the panel will probably follow: the first panel is an interim one.

VST3 + Standalone, instrument. Source `vst3-apps/angst/plugin/`, build `C:\Users\peter\b\_build\Angst\{bench,plugin}`,
PRODUCT_NAME "Angst", code `Angs`, prefix/namespace `an`, build id `AN_BUILD_ID`. BWFX rack + macros as every instrument.

## 1. What it is, and is not
Gravity Well is deep and slowly moving; Black Rider is a classic analogue mono. Angst is attack and aggression: it must hit
at the front of the note, be heard on small speakers, keep its fundamental, and stay solid in mono.

**The one idea: the sub never breaks.** The sound is split at the source. A clean mono CORE carries the fundamental,
whatever happens above. Everything violent happens to the UPPER path, which can be destroyed without the bass leaving.

## 2. Path
MONO/LEGATO synth (last-note priority, glide; one voice, with a short crossfaded steal so retriggers never click).

    CORE   sine..triangle..rounded square, own level, follows pitch snap; mono, never through the drives
    A, B   main oscillators: saw / pulse(width) / wavefolded sine / vocal-ish sync; shape; unison (up to 7, above the split)
    AUX 1-3 each: wave (sine, saw, square, noise, metal), interval -24..+36 st + fine, level, and a ROLE:
           MIX (heard) | FM (phase-modulates A and B) | RING (multiplies them) | SYNC (A follows it)
    -> pre-drive -> FILTER -> post-drive -> amp   (all oversampled; anti-aliased)
    FILTER: 4 characters that really differ (thick ladder, screaming Sallen-Key, comb/metal, throat = formants), cutoff,
           resonance, env amount, key follow; resonance must not eat the low mids
    DRIVE: at least 5 kinds that really differ, feedback around the drive as part of the sound; level-matched per kind
    HIT: one macro over the front of the note: pitch snap (amount/time), transient push, short noise crack, fixed start phase
    ENV: amp ADSR, filter/mod env (A, D, S, curve); 2 LFOs, host-synced or free, with assignable targets
    END: core + upper summed; crossover-safe width (upper only); glue compressor; clipper/limiter with a true ceiling

## 3. Main controls (big on the panel), named for the result
HIT, WEIGHT (core level and harmonics that make it audible on small speakers), BITE (upper mids), DIRT (drive), MENACE
(slow detuned beating, dark formant shift, minor-second/tritone tension), CUTOFF, RESONANCE, LENGTH.
These are real parameters with a curated mapping; each has a clearly audible range with no dead zone.

## 4. PANIC ATTACK
In the engine: FLINCH (each note jerks in pitch, filter and start; seeded, repeatable), CHOKE (starved supply: the louder,
the more it gasps and cuts), THROAT (clenching vocal filter that follows the envelope), DISSOCIATE (upper path drifts from
the core in pitch and time), TREMOR (heartbeat to audio-rate shudder that speeds up while a note is held).
After the engine: INTRUSIVE THOUGHT (fragments of earlier notes break in, tempo-locked), TUNNEL (narrows and closes the
longer you hold; opens on the next note), SEIZURE (tempo-locked freeze/retrigger of tiny slices), BLACKOUT (momentary
dropouts and tape-stop falls).
ATTACK (momentary, a host parameter; also the mod wheel if chosen): pushes all nine towards their own ATTACK depth, over
RISE, and lets go over CALM. At zero every one of them is bit-exact absent. None of them ever touches the core's solidity
unless CORE TOO is on. The MIDI all-notes-off button is called ALL OFF, never PANIC.

## 5. Rules of the engine
- Plain C++17, no JUCE, no allocation/locks in process(). `Source/Engine.{h,cpp}` (+ more files as useful), one SPECS table
  (id, name, group, kind, range, default, unit formatter, hint text) from which host parameters, presets, panel and bench derive.
- Reported latency constant. Pitch wheel, transpose, sustain pedal released by all-notes-off (fleet rule).
- Times in presets are real units. Smooth everything the player moves, at control rate or finer.
- Cost target: under 8 % of a core for a normal patch at 48 kHz, 15 % worst case.
- 40 factory sounds at least, level-matched on the loudest 200 ms, in groups by use. A fresh instance opens on a great one.

## 6. How it is judged
Bench: tuning; aliasing on steady notes for every drive kind at its worst; fundamental held within 1.5 dB from DIRT 0 to
full and with every PANIC knob up; mono sum; note-to-note clicks (several notes, overlapping and in release tails, not one);
ring-out after input stops; every parameter makes a measurable difference; every PANIC knob absent at 0; levels; cost;
44.1/48/96 k and odd block sizes; 300 random patches bounded. A check is only believed after it has been seen to fail.
Then by eye (spectrograms) and finally by Peter's ear on demos over a kick.

## 7. Built (engine, 2026-12-31) - measured, not heard
Engine `Source/Engine.{h,cpp}`, sounds `Source/Presets.cpp` + `PresetTrims.inc` (written by `anprobe level`), bench
`test/bench.cpp` (`antest`, 103 checks ALL CLEAR, 6.5 min), probe `test/probe.cpp`, demos `test/render.cpp` (`anrender`),
spectrograms `tools/spectro.py`. Build: `cmake -S test -B b\_build\Angst\bench -G "Visual Studio 18 2026" -A x64`.
Nobody has listened to it yet: every statement here is a measurement or a picture.

**Host rule (Peter, same day):** Live shows no parameters above 64. `F_STAGE` marks what is offered to the host: 39 now,
55 at most (wrapper adds 5 rack macros + Bypass); it must hold the eight main controls, the nine PANIC knobs, ATTACK, RISE,
CALM. The bench checks both. The other 58 are saved and loaded but not automatable. No further parameters are to be added.

### What differs from sections 2-5, and why
- **The split is a notch on the core's pitch plus a 24 dB/oct high-pass at 0.8 of it**, not a steep high-pass above it.
  The first version (36 dB/oct at 1.6 x) held the fundamental within 1.1 dB; the notch holds it within 0.02 dB and leaves
  the second harmonic and the low mids of the upper path alone. Broken on purpose (no split): 24.7 dB.
- **FEEDBACK is not multiplied by the drive** (loop gain = 3.2 x FEEDBACK squared). Multiplied, 30 % already hollowed the
  spectrum to every third harmonic (GRINDHOUSE: 2nd harmonic -39.6 dB; without, -20). Now: a comb below ~55 %, a ring near
  it, a howl above; a loud note closes the loop by saturating.
- **RECTIFY is rectifier, DC removal, then clipper** (two anti-aliased stages). In one curve it flattened to DC at high gain.
- **CRUSH's clock is a whole number of ticks per cycle of oscillator A** (96 down to 3), taken at the exact tick time and
  band-limited: what it adds stays in tune. DIRT therefore steps through ratios on this kind. Aliasing -85.9 dB.
- **SAW's SHAPE adds the octave**, and takes the odd harmonics down with it: after a drive, 25 % already sounds an octave up.
- HIT resets the oscillator phases only when it is above zero; at zero a new note continues the same voice.
- A second note within 5 ms of a steal (a chord on a mono synth) continues the voice instead of cutting the fading one.
- Control tick 8 samples (0.17 ms); a note cuts the tick, so notes are sample-exact and output does not depend on block size.
- Engine goes idle (true zeros, no voice work) 50 ms after the last sound; INTRUSIVE/SEIZURE/BLACKOUT start only while a note sounds.
- ATTACK moves each knob towards its depth literally: a depth below the knob calms it. Every factory sound sets 2-4 depths.
- Target loudness of the factory sounds: -12.5 dBFS rms on the loudest 200 ms; VOLUME is 0 dB at most, after the clipper.
- No BWFX in the engine (the wrapper adds the rack). 97 parameters; AUX FINE x3 and the per-LFO lists are the candidates to drop.

### Numbers (48 kHz unless said)
| | |
|---|---|
| tuning | core 0.06 cents worst (C0..A2), upper 0.005; 44.1/88.2/96 k within 0.07 |
| aliasing, steady tone on a prime FFT bin, full DIRT, three drive places | TUBE -78.4, CLIP -77.3, FOLD -83.6, RECTIFY -78.8, CRUSH -85.9, AMP -81.5 dB; no drive -103 / -91 (100 / 396 Hz); clipper pushed 12 dB -72.8; resonant filters -68.0; without band-limiting (on purpose) -52.8 |
| fundamental, DIRT 0..100 % | within 0.02 dB on every kind; FEEDBACK 0/100 %: 0.16 dB; all nine PANIC at 100 %: 0.00 dB; C0..E2: 0.00 dB |
| mono | 7 voices full width: sum -0.64 dB against stereo power; side below 70 Hz -28.6 dB; core identical L/R |
| note changes (roughest moment / the sound's own) | 1.0-1.7 x; three-key flams with HIT 2.8 x; old note cut on purpose 96 x |
| ring-out | exactly zero 3 s after the last key in six cases incl. full resonance, full feedback, all PANIC |
| every parameter | all 97 change the sound; smallest CRACK -19.8 dB (in its 20 ms) |
| PANIC | bit-identical at zero, after ATTACK with zero depths, and after knobs up-and-back; at 100 %: -1.2 .. -9.3 dB of change |
| drive levels (table measured at prepare) | saw+pulse: 2.8 dB over DIRT, 3.2 dB between kinds; one saw: 4.6 and 6.8 dB. Not better than about +-3 dB: it depends on the oscillators |
| levels | 55 sounds within 0.03 dB of target; highest sample 0.985 |
| cost | default 1.7 %, dearest sound (MONOLITH) 6.2 %, everything on 6.6 % of a core |
| latency | 45 samples at 44.1/48 k, 28 at 88.2/96 k (measured 44.75 / 27.5) |
| blocks 1/7/64/333/1024 | bit-identical; 300 random patches finite, under the ceiling, silent after ALL OFF |

### Known weak points
- Driven waves are a smooth core with narrow edges on top: crest 12-16 dB on the phrase (HIT fronts reach the clipper).
- THROAT and heavy FEEDBACK thin the 110-400 Hz range of the upper path (THROAT now passes everything under F1).
- 22 pairs of sounds are within 4 dB on a coarse fingerprint (e.g. GRINDHOUSE/MONOLITH 1.8, RUST/TERMINAL 2.0).
- FLINCH and DISSOCIATE read "large" in the bench because pitch moves, not because they are loud.
- Preset changes in the demos snap parameters; a tail across a change can tick.

## 8. Audio-rate LFOs and B on the beat (engine, 2027-01-01) - measured, not heard
Peter: "move LFO speeds from 20 Hz to 10 kHz, in several stages" and a tone generator "so slow, that the frequency aligns
with the beat, so that the waveform clicks become synced with the beat". Both are in; the second is safe for loudspeakers
because only the EDGE of the slow wave is kept (below).

**Table changes** (97 parameters still; host list 40 of 55):
- removed `aux1_fine`, `aux2_fine`, `aux3_fine` (MAW and CHAINS lose 4 and 9 cents of AUX detune: the only old sounds that change);
- added `b_beat` (after `b_level`, in the host list): KEY | 1/1 1/2 1/4 1/8 1/16 1/32 1/64 | 1/2T 1/4T 1/8T 1/16T 1/32T;
- added `lfo1_range`, `lfo2_range` (last in each LFO group): SLOW | 20-200 HZ | 200 HZ-2 KHZ | 2-10 KHZ;
- `lfoN_sync` has six more entries at the END: NOTE /2, NOTE, NOTE x2, x3, x5, x7 (the LFO runs at that multiple of the played pitch).
RATE keeps its 0.02-40 Hz units; on a fast RANGE its position sweeps the stage. `an::lfoHz (range, rateValue)` gives the real
speed for a readout. A stored rate of 20-40 Hz on SLOW is what it was.

**Fast LFO.** Runs per oversampled sample when RANGE is fast and SYNC is FREE, or SYNC is a NOTE entry; restarts with each new
note. Every target follows per sample except MENACE (gets nothing). On PITCH it bends A and B only, linearly and through zero
(an exponential bend at audio rate pulled the average pitch sharp: everything read as "aliasing" at -6 dB until this was
changed), so the core stays put. Square, ramps and random are band-limited.

**B BEAT.** B's phase is the song position (counted in samples, so block size does not matter); with the transport stopped it
runs at the host tempo. B PITCH +1..+7 = x2..x8, negative divides; B FINE shifts the click by up to half a cycle; B SHAPE
goes from a tick (high-pass 800 Hz) to a thump (30 Hz, rounded); PULSE and VOX click twice a cycle, up and down. Bend or a
PITCH modulation lets it run free and faster; at rest it is drawn back onto the grid (about 5 ms). B has no unison in this mode.
Safety: the wave goes through that high-pass where it enters, so the slow ramp never reaches a drive; the upper path's split
follows; and with BEAT on, a 36 dB/oct high-pass at 25 Hz stands after the clipper (the clipper turns lopsided pulses into
movement under 20 Hz: -52.6 dB without the guard). The guard costs the core 0.2 dB at C1 and is absent when B is on KEY,
which is why the old sounds are untouched.

**Bench: sections 14-16 added** (`antest fast | beat | golden`).
| | |
|---|---|
| LFO rate | asked 100 / 1000 / 8000 Hz: sideband at 100.00 / 1000.00 / 8000.00 Hz, -11.7 dB (AM 50 %: -12.0 expected) |
| NOTE x3 | sideband 0.003 cents from the 5th harmonic |
| aliasing, LFO sine at 0.2 / 2.8 / 7.0 kHz, 50 % | UPPER LEVEL -103.7 / -91.4 / -85.9; CUTOFF -108.0 / -92.2 / -80.1; PITCH -103.2 / -91.7 / -81.6; A SHAPE -102.0 / -83.0 / -68.7; DIRT -103.8 / -93.2 / -90.0 dB |
| square and ramps at 2.8 and 7 kHz | -75.8 and -74.9 dB; LFO square without band-limiting (on purpose) -31.9 |
| RATE swept across a stage | no rougher than the top rate held (1.00 x) |
| core under full PITCH and LEVEL modulation | 0.03 cents, level moves 0.42 dB |
| BEAT edges | 588 clicks at 97 / 120 / 174.3 BPM, blocks 64 and 333, two song positions, two key times: worst 1 sample; through a tempo change 1 sample; triplets x3 1 sample; B FINE +25 on purpose: fails |
| under 20 Hz, held BEAT notes incl. a rectified, clipped worst case | -65.2 dB under the strongest component; DC -93.5 dB under the peak; without the guard (on purpose) -52.6 |
| core with clicks into a ringing filter | moves 0.00 dB |
| run-up | 1/32 bent two octaves: 16 to 64 edges a second without a break; 1.5 s after release 0 samples off the grid |
| old sounds | 53 of 55 bit-identical (hash of every sample); MAW and CHAINS changed by the removal of AUX FINE |

**New sounds (group NERVE, 8):** RING OF TEETH, WASP NEST, LIVE WIRE, SHRAPNEL, DEATH RATTLE (fast LFOs); METRONOME, GEIGER,
FLATLINE (B BEAT). 63 in all.

Not met / to know: the aliasing figures are for LFOs locked to the note (the only case where "folded" can be told from
"meant"); A SHAPE at 7 kHz is the weakest at -68.7 dB. FEEDBACK, FB TONE, RESONANCE, BITE and the AUX levels follow per
sample but were not measured for aliasing. The bend that runs B up also bends the whole instrument. Demo 14 uses B PITCH
steps for the run into a tone, then the wheel.
