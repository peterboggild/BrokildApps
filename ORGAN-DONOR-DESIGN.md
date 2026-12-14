# ORGAN DONOR - design (owner's go 2026-12-11, Tidespor INPUT-LOG entry 555)

> "go ahead, build it with Fable doing the pipe organ. ... a somewhat surgery-like, organ donor like look, with a little
> discrete red splatter. Not horror-style, just a play on the name."

An organ instrument (VST3 + Standalone) covering the Hammond tonewheel organ, the transistor combo organs (Farfisa,
Vox Continental) and the pipe organ, all synthesised: no samples. Brokild collection. Source
`vst3-apps/organ-donor/plugin/` (the house layout since the consolidation), built to `b\_build\OrganDonor\{plugin,bench}`.
Plugin code **`OrDn`** (checked unique in the fleet), PRODUCT_NAME "Organ Donor", build id `OD_BUILD_ID`,
patches `Documents\Brokild patches\Organ Donor`. BWFX rack + macros as every Brokild instrument. The Leslie is Organ
Donor's own (`od_fx`), not BWFX ROTARY: built for the sound-quality bar (owner, entry 556), with a windowed-sinc doppler
and cabinet reflections (section 9).

Who builds what (owner, entries 554-555): Opus builds the instrument, the TONEWHEEL and COMBO engines, the keyboard
layer, the panel, the bench; **Fable builds the PIPES engine** (`Source/od_pipes.{h,cpp}`, contract in section 6) and
tunes the tonewheel crosstalk and key click by ear afterwards.

## 1. The one idea

Each of the four organs makes its sound the way the original did, because all four were made of things synthesis does
exactly: sine wheels on a shaft, square waves divided down from one top octave, air through pipes in a room. Nothing is
a recording; everything is the mechanism, so a registration change, a key pressed slowly, a chord held while the Leslie
speeds up behave as they do on the instrument and not as a sample of it.

## 2. The keyboards

Three manuals: UPPER (MIDI channel 1), LOWER (channel 2), PEDAL (channel 3). With one keyboard, SPLIT puts the keys
below the split key on the LOWER manual or the PEDALS. Velocity does not change the level of any of these organs (none of
the originals had it); on the tonewheel organ it changes how fast the nine contacts close, i.e. the key click. Pitch bend
is off by default (organs do not bend) but available (BEND RANGE). The mod wheel switches the Leslie between slow and
fast (LESLIE WHEEL on), as an organist's half-moon switch. CC11 is the swell (expression) pedal; CC64 does nothing
(organs have no sustain) but is released by a panic.

## 3. TONEWHEEL (the Hammond B-3 / C-3)

- **91 wheels on one shaft**, frequencies from the real gearing: wheel n of pitch class k in octave o =
  20 Hz (the 1200 rpm synchronous motor) x gear ratio k x teeth 2^(o+1). The twelve ratios
  85/104, 71/82, 67/73, 105/108, 103/100, 84/77, 74/64, 98/80, 96/74, 88/64, 67/46, 108/70 give wheel 1 = 32.692 Hz
  and the slightly stretched, not-quite-equal temperament of a real Hammond (a few cents off 12-TET, measured in the
  bench against the gearing, not against 12-TET). The top seven wheels (85-91) have 192 teeth and run on the F..B
  gears, as on the instrument (C8 = 4189.09 Hz).
- The lowest octave's wheels are not pure sines (their teeth make a "complex tone" with some 3rd harmonic); the others
  are sines with a trace of 2nd harmonic. AGE moves each wheel's level and adds a little wobble (a worn organ).
- **Drawbars**: nine per manual, footages 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1' = semitone offsets
  -12, +7, 0, +12, +19, +24, +28, +31, +36 from the key's 8' wheel; levels 0-8, each step about 3 dB. **Foldback** as
  the instrument: a wheel above 91 is taken an octave lower, below 1 an octave higher. PEDAL: two drawbars, 16' and 8'.
- **The key click is the contacts**: each key has nine contacts (one per drawbar busbar) that close at slightly
  different moments, a few ms apart (faster with higher velocity). A contact closing connects a sine already running
  at whatever phase it is at, so the click is the real discontinuity, plus a little contact noise (CLICK sets both).
  Releasing does the same in reverse.
- **Crosstalk / leakage** (LEAK): every wheel running leaks faintly into the output, and each busbar picks up a little
  of the wheels next to the one keyed. At 0 the organ is clean, at the default it is a real one.
- **Percussion** (upper manual): 2nd or 3rd harmonic (the 4' or 2 2/3' wheel), NORM / SOFT, FAST / SLOW decay,
  single-triggered (it sounds only when a key is pressed with no other upper key held, as on the B-3); with percussion
  on the 1' drawbar is silent and NORM lowers the drawbars by 3 dB, as the original does.
- **Vibrato / chorus scanner**: V1 V2 V3 (vibrato depths) and C1 C2 C3 (the same mixed with the dry signal), on the
  upper and/or lower manual; the scanner turns at 6.87 Hz (412 rpm) and reads a delay line along nine taps, so it has
  the slight stepping of the real scanner, not a smooth sine LFO.
- **Preamp**: DRIVE (the 122 Leslie's tube preamp breaking up; an asymmetric valve curve at 4x oversampling, level
  matched at a reference amplitude, slightly asymmetric so it adds even harmonics). Then the **Leslie** (own: horn and
  drum, real inertia, SLOW / FAST / STOP, BALANCE between horn and drum, MIC SPREAD) and TONE (the treble of the cabinet).

## 4. COMBO (Farfisa and Vox Continental)

Both organs are transistor "divide-down" organs: twelve oscillators at the top octave, every lower octave a flip-flop
dividing by two, so all C's are phase-locked to one master and every key is gated (keyed) onto a busbar. Here: twelve
pitch-class master phases always running, every footage of every key derived from its pitch class's master phase, square
waves with band-limited edges (polyBLEP), then voiced by filters per tab. The organ's VIBRATO moves the master
oscillators, so the whole organ wobbles together, as it did. Keying has a tiny attack and a little pop (KEY POP).

- **FARFISA** (Compact): nine voice tabs, each on or off: BASS 16' (flute), STRINGS 16', FLUTE 8', OBOE 8',
  TRUMPET 8', STRINGS 8', FLUTE 4', STRINGS 4', 2 2/3' + 2' (a bright mixture). Flute = a square filtered close to a
  sine; strings = the square bright and thin (high-passed); oboe and trumpet = the square through reed formants.
  BRIGHT/MELLOW (the Farfisa's balance lever), VIBRATO OFF / LIGHT / HEAVY with its own speed.
- **VOX** (Continental): drawbars 16', 8', 4' and IV (a mixture of the upper footages), and the two tone drawbars,
  SINE (~) and SQUARE (the bright one), which set the waveform of everything that sounds, plus VIBRATO on/off. Its
  sound is the Vox's: hollow and reedy with the square drawbar up, a flute-like round tone with the sine drawbar up.
- The lower manual of the combos plays a mellow 8' + 4' flute (LOWER LEVEL); the pedals a 16' + 8' flute bass.
- After the voices: the same DRIVE (here the amplifier the organ was played through), optional Leslie, TONE.

## 5. PIPES (Fable) - built 2026-12-11

`Source/od_pipes.{h,cpp}` (contract: section 6), bench and demo renderer `plugin/test/pipes/` (own CMakeLists, built to
`b\_build\OrganDonor\pipes`; `odpipestest` = 77 checks ALL CLEAR, results in `pipes\bench.txt`; `odpipesrender <dir>`
writes eight demo WAVs). Plain C++17, no JUCE, no BWFX, no allocation after `prepare()`, deterministic.

### 5.1 The organ

27 stops, 32 ranks, three divisions, 43 parameters (`OD_PIPE_PARAMS`, ids `pp_...`).

| division | stops |
|---|---|
| GREAT (manual 0) | Bourdon 16, Principal 8, Rohrflute 8, Gamba 8, Octave 4, Flute 4, Twelfth 2 2/3, Fifteenth 2, Mixture IV, Trumpet 8 |
| SWELL (manual 1, in the box) | Gedackt 8, Salicional 8, Voix Celeste 8, Principal 4, Nazard 2 2/3, Flautino 2, Tierce 1 3/5, Scharf III, Oboe 8, Trompette 8 |
| PEDAL (manual 2) | Untersatz 32, Principal 16, Subbass 16, Octave 8, Choralbass 4, Posaune 16, Trumpet 8 |

Couplers SWELL TO GREAT, GREAT TO PEDAL, SWELL TO PEDAL (the full organ can be played from one keyboard). SWELL
TREMULANT, GREAT TREMULANT, TREMULANT RATE (3-8 Hz), TREMULANT DEPTH. SWELL BOX (1 = open; the engine can drive it from
CC11). WIND SAG, SPEECH (chiff), WIND NOISE, TUNING AGE, TEMPERAMENT (equal, Werckmeister III, Kirnberger III, Vallotti,
quarter-comma meantone; A stays 440). CASE WIDTH, BUILDING (chamber, chapel, church, cathedral), DISTANCE (0 = dry and
close, for those who bring their own room; 1 = far down the nave). Every key 0-127 sounds on every manual (pipes
above 9 kHz or below 16 Hz repeat an octave, as an organ's top and bottom octaves do); a 16' stop sounds an octave
below the key, so the pedals need no transposing. Velocity never changes the level; it changes the touch (a harder key
gives a little more chiff, as on a tracker action).

### 5.2 The model

**A settled pipe is one cycle.** A speaking pipe is a phase-locked oscillation: its partials are exact multiples of one
frequency (Fletcher & Rossing). So each of the 4096 pipes (32 ranks x 128 keys) has its own single cycle, built at
`prepare()` (200 ms, 15.8 MB) by an inverse FFT from a voicing model: flues = a power law times an exponential roll-off
that steepens with pitch (principal, open flute, stopped, chimney flute, string; stopped pipes lose their even
harmonics, 23 dB measured), reeds = a pulse train (the tongue shuts once a cycle) through the resonator's formant and
cut-off (trumpet, oboe, posaune), the pulse smeared over a sixth of the period by the resonator. Each pipe gets its own
irregularity (+-1.6 dB per harmonic, +-0.7 dB level), as no voicer evens a rank out completely. The cycle is
band-limited to min(20 kHz, 0.45 fs) and read with a 32-bit phase and cubic interpolation from a table at least 16
times oversampled: tuning is exact and nothing aliases (-107 dB worst).

**What makes it a pipe and not a waveform** is modelled around the cycle, each from the literature:
- *Speech.* The fundamental and the upper harmonics build at different rates (fundamental `(1-e^-t/tau)^2` with tau
  = 4.5-10 periods by family, upper harmonics 2-3x quicker with an overshoot); Keeler's survey gives 25-30 periods for
  flutes and about 50 for principals to settle. The pitch starts a few cents off and settles. Big pipes are slow.
- *Chiff.* Before the tone locks, a burst of jet noise (band-limited to 1.5-16 x the pipe's pitch) rings the pipe's
  PASSIVE resonances: a feedback comb per pipe, tuned 3-5 % sharp of the harmonics (the passive resonances of a real
  pipe lie 4-17 % sharp, Pykett), odd modes only for stopped pipes (the Gedackt's cough at the twelfth), Q 22-38.
- *Wind noise.* The same resonator colours the steady jet noise, so the breath has the pipe's humps between the
  harmonics instead of white hiss; and the turbulence makes the harmonics flicker (+-4 % at the default).
- *Release.* The pipe rings down over about 7 periods, upper harmonics first, and its pitch falls as the wind leaves it.
- *Tuning.* Mutations and mixture ranks are tuned PURE to the unison (twelfth 3.000x, tierce 5.000x), which is why they
  blend; the celeste is 8 cents sharp; TUNING AGE scatters each pipe (reeds most) and lets it wander by a cent or so.
  Mixtures break back an octave at a time.
- *Wind.* Each division has a bellows (a mass on a spring, 3.4 Hz, 2.6 Hz for the pedal) loaded by the pipes sounding
  (big pipes take far more wind). Under a chord the pressure dips, bounces and settles lower; flue pipes go flat with it
  (d ln f / d ln p = 0.08), reeds hardly move, so a weak-winded tutti goes slightly sour, as it does. The tremulant
  shakes the same pressure: pitch, level and brightness move together.
- *The case.* Each pipe stands at its place: C side and C# side alternately, big pipes outside, small ranks in the
  middle, pedal towers at the ends, the swell behind and narrower. Eight places per division, each to a spaced pair of
  microphones (level and up to 0.4 ms of arrival time). The swell box is a shutter (low-pass + level) on the swell's
  places before the room.
- *The building* (own code; half of the sound). Early reflections from the image sources of a stone nave (orders 1-2,
  24 per side of the case, organ on the west gallery, listener a third of the way down), then a 32-line feedback delay
  network (Jot): Hadamard mixing rotated one line so the matrix is not its own inverse, a diffusing all-pass in every
  line, every loop delay a whole number of samples (prime), decay set per line from its own length, the treble dying
  faster (one pole per line). The late level is MEASURED at prepare (the building's reverberant power equals the direct
  sound's at unity). Changing BUILDING while sounding ducks the room for 30 ms and swaps it.
- *Level.* A full division is at its design level; a smaller registration gets HALF (in dB) of its natural loss back,
  per division, from the stops drawn only (a parameter-only trim: it cannot pump). So one Gedackt is 12 dB under the
  tutti chord, not 25: still an organ's dynamics, but usable.

### 5.3 Measured (odpipestest, 48 kHz)

| claim | measured |
|---|---|
| pitch and footage of all 24 plain stops at middle C | worst 0.12 cents (32' fundamental), the rest under 0.07 |
| pure mutations | twelfth +0.01 cents from 3 x C4 (+1.97 from tempered G5); tierce 0.00 from 5 x C4 (-13.7 from tempered E6) |
| mixtures | IV at C4 = 2 2/3, 2, 1 1/3, 1 (0.012 cents); at C2 its lowest rank is 1 1/3; Scharf III at C4 = 2, 1 1/3, 1 |
| temperaments | all five within 0.04 cents of their tables, A = 440.00 |
| 44.1 / 96 kHz | A = 439.995 / 439.989 Hz; tutti -11.5 / -12.9 dBFS (the room's modes differ a little) |
| speech, time to 90 % | Principal 8 C4: fundamental 96 ms (25 periods), 2nd harmonic 16 ms; Gedackt 54 / 8 ms; Trumpet 38 ms; Subbass 16 C1 220 ms; Fifteenth at C5 22 ms |
| chiff | Gedackt, 15-20 ms after the key: +7.7 dB of early sound at SPEECH 100 % against 0 %; inharmonic part of the first 85 ms -24.9 dB (0 %: -31.8) |
| release | Principal 8 C3: -20 dB in 124 ms, -60 dB in 370 ms, pitch -11.7 cents on the way |
| wind noise | Gedackt C4: 33.5 dB under the tone at 100 %, absent at 0 % (-105 dB) |
| wind sag | a held F#6 goes 5.1 cents flat when four low keys are added (WIND SAG 100 %; 0.000 at 0 %); pressure dips to 0.953, settles at 0.962; the Trumpet moves 0.46 cents |
| tremulant | 5.60 Hz for 5.6 set; at DEPTH 50 %: 1.1 dB and 19 cents peak to peak |
| case | C2 +10.5 dB left, C#2 +10.5 dB right, 0.40 ms between the microphones; WIDTH 0: 0.00 dB |
| swell box shut | Trompette -15.6 dB below 600 Hz, -29.2 dB above 2.5 kHz |
| building, RT60 at 500 Hz / 2 kHz / 6 kHz | chamber 0.88 / 0.49 / 0.25 s, chapel 2.10 / 1.47 / 0.70, church 4.06 / 2.96 / 1.39, cathedral 7.12 / 5.71 / 2.60 |
| building, tail | spectral ripple 5.7-6.2 dB (a diffuse field is 5.57); echo density 0.93-0.98 at 400 ms; the tail only ever falls (a runaway would not) |
| silence | stops drawn and no key: exactly 0 and idle; after the tail: idle and exactly 0; DISTANCE 0: nothing 0.6 s after the key |
| panic | from the tutti: silent in under 100 ms, no step larger than the music's own |
| bounds | 60 random organs and chords (up to 211 pipes): finite, largest sample 1.49 |
| determinism | the same keys give the same samples, bit for bit |
| aliasing / interpolation | strongest non-harmonic -107 dB (top of the Fifteenth, Mixture, Trumpet; low Posaune; low Gamba) |
| level | tutti + SWELL TO GREAT, 8-note C major: -12.00 dBFS RMS, PEAK +1.1 dBFS (192 pipes sum like noise: crest 13 dB) |
| cost | that chord: 5.0 % of one core; default registration, four keys: 1.1 % |

### 5.4 Sources

Fletcher & Rossing, The Physics of Musical Instruments, ch. 17 (flue and reed pipes, mode locking, scaling); Fletcher,
"Sound production by organ flue pipes" and "Transients in the speech of organ flue pipes" (JASA 1976,
phys.unsw.edu.au/music/people/publications/Fletcher1976.pdf, Fletcher1976a.pdf); Keeler's transient survey as cited by
Castellengo, "Acoustical analysis of initial transients in flute like instruments" (Acustica 1999); Pykett, "The
physical modelling of organ flue pipes" (colinpykett.org.uk/complete-physical-modelling.htm: passive resonances 4-17 %
sharp, the chiff's harmonics, the release's falling pitch, and that Viscount's Physis patent US 7442869 is itself an
uncoupled generator into a resonator); Angster & Miklos on attack transients and pipe scaling (JASA 2004); Adriaensen's
Aeolus (an additive organ, the nearest relative); Jot & Chaigne 1991 (feedback delay networks); Abel & Huang 2006
(echo density); Schroeder (the 5.57 dB of a diffuse field).

### 5.5 Known limits, and what would come next

- The tone is a locked cycle with a modelled speech around it, not a coupled jet-and-resonator simulation: a pipe
  cannot overblow, two pipes do not pull each other into tune, and a key held half-way does nothing special.
- The voicing is a model per family, not measurements of a particular organ: it is a plausible organ, not Notre-Dame.
  Reeds are the least individual (no per-note regulation quirks, no tongue rattle beyond the pulse shape, no noise).
- The building is a shoebox with a statistical tail: no side aisles, columns or coupled spaces, and one listener
  position (DISTANCE changes the balance, not the geometry). A measured or convolved church would be more specific.
- The tutti chord at -12 dBFS RMS PEAKS at about +1 dBFS (bigger chords more): the instrument's master needs a ceiling
  or a lower trim for PIPES; none is applied here.
- 512 pipes at once (the tutti chord with couplers and two pedal keys is about 260); beyond that the pipe that has died
  away furthest is taken.
- Not heard by the owner yet: SPEECH, WIND NOISE and the stop balance were set from measurements and the literature.
- Next, by ear: balance and brightness of each stop; then a second reed voice (Vox Humana / Cromorne), a Cornet as one
  stop, sub/super couplers, a third manual if the panel wants one.

## 6. The contract for the PIPES engine (Source/od_pipes.h / od_pipes.cpp)

Plain C++17, no JUCE (the bench compiles it). May use BWFX's DSP headers (`bwfx_dsp.h`) and BWFX modules privately if
useful (e.g. the convolution reverb for the room: `bwfx::createModule` + the PrivateFx pattern in
`BrokildWorldFX/modules/bwfx_spectra.cpp`).

```cpp
// in od_pipes.h
#define OD_PIPE_PARAMS(X) \
   X(pp_..., "LABEL", default, lo, hi, kind, choices) ...   // Fable's parameters, ids starting pp_
namespace od {
class Pipes {
public:
    void prepare (double fs, int maxBlock);          // message thread; may allocate
    void reset();                                    // audio thread, no allocation
    void noteOn  (int manual, int note, float vel);  // manual 0 upper(great), 1 lower(swell), 2 pedal; note 0-127
    void noteOff (int manual, int note);
    void allNotesOff();                              // panic: silent quickly, no click
    void setParams (const float* v);                 // v[i] = the i-th OD_PIPE_PARAMS value in its own units (lo..hi)
    void render (float* L, float* R, int n);         // ADDS its stereo output, room included; n <= maxBlock
    bool idle() const;                               // true when silent (lets the engine skip render)
};
}
```

`kind` is one of the engine's kinds (`OD_KIND_LIN`, `OD_KIND_CHOICE`, `OD_KIND_DB`, `OD_KIND_PCT`, `OD_KIND_SEC`,
`OD_KIND_INT`, `OD_KIND_BIPOL`, `OD_KIND_HZ`), `choices` a "A|B|C" string or nullptr (as Gravity Well's table). The
engine splices `OD_PIPE_PARAMS` into its one parameter table, so the host, the presets and the panel see them with no
other change. The level: a full registration on a C major chord around -12 dBFS RMS, so PIPES sits with the other three.
Its own bench section (`test/bench_pipes.cpp`, included by the bench) measures its claims. Cost: within ~10 % of one
core for an eight-note chord with a full registration at 48 kHz.

## 7. The bench (test/bench.cpp, odtest)

Measures, does not just bound: the gearing (wheel frequencies against the formula), the drawbar footages (each
drawbar's partial at its frequency and level), foldback, key-click onset spread, percussion single-trigger and decay,
scanner rate 6.87 Hz, the combo's octave phase-lock (two keys an octave apart are locked), the Farfisa/Vox tab voicings
differing, silence in silence out, no denormals, bounded outputs over random registrations, cost.

## 8. Not built (deliberately)

MIDI 2.0, the 122's own power amplifier as a separate stage, the Hammond's spring reverb (the BWFX rack has reverbs), the
Farfisa's percussion and repeat effects. Collected here if they are ever wanted.

## 9. Built (2026-12-11, build 261211.1) - what was measured

Source `vst3-apps/organ-donor/plugin/`: `od_tonewheel` (Opus), `od_combo` (Opus), `od_fx` (scanner, drive, Leslie;
Opus), `od_pipes` (Fable, section 5), `Engine` (the table, the keyboards, the chain), `Presets` (28 factory patches,
"id=value" cards), the wrapper (Gravity Well's pattern), `Source/ui/ui.html` (built from the table the processor sends).
Gates: `odtest` (33 checks, Fable's 77 inside one of them), `odhost` (19, the real wrapper), `test/uiprobe.js` (10, the
panel in headless Chrome fed the real table from `paramdump`), `test/livecheck.js` (6, the running standalone over
WebView2's debugging port). Installed in both houses (Brokild collection).

- Tonewheel: wheels = the gearing to the last bit; furthest wheel from 12-TET 1.98 cents; A4 = 440.000 Hz. Drawbar
  step 3.00 dB. Key click: CLICK 0 -71.8 dB, CLICK 1 -26.2 dB of energy above 5 kHz in the 25 ms after the key.
  Percussion T60 1.18 s (FAST), single-trigger 40 dB between a legato and a detached key, NORM -3.00 dB on the bars.
- Scanner: 6.89 Hz; V1/V2/V3 17 / 33 / 55 cents peak. Nine taps crossfaded as the plates overlap (not a smooth sweep).
- Leslie: horn reaches speed in ~1 s (6.41 Hz after 1 s), drum in ~4.5 s; horn doppler +-32.7 cents (10th-90th
  percentile, the physics of a 15 cm horn at 6.75 Hz), horn tremolo 8 dB. 16-tap Kaiser sinc for the moving reads.
- Combos: generators and voicing at 2x, half-band decimated (a top-octave strings square had folded partials in the
  band at 1x); off-harmonic energy of the top C on strings 4' -61.5 dB. Octave phase drift between two keys 0.0000 rad.
  Tabs balanced by measurement (flutes -24 dBFS RMS on a triad, reeds 3-4 dB and strings 5 dB under them, being bright).
- Cost, ten keys + lower + pedal, everything on: tonewheel 6.4 %, Farfisa 7.6 %, Vox 9.8 % of one core; PIPES tutti 5.0 %.
- The master has a soft ceiling (nothing below 0.8 touched): a pipe tutti peaks over full scale by itself (Fable).

Lessons: the Leslie and the scanner started gliding from their member defaults to the parameters on the first block -
a 30 ms crossfade of a 2.6 ms-delayed copy, which held a percussion measurement down for 100 ms; they now start where
they are set. MSVC gives a bench's main one stack frame for every local Engine (~330 KB each): /STACK:32 MB. Two bench
probes lied before the code did (a scanner sampled off its block grid, a decay slope divided by the wrong window
spacing) - the same family as always.

## 10. Round 2 (2026-12-11, build 261211.2) - the owner's first listening

- **DRIVE is gain neutral** (the owner). The old make-up matched one input level (0.25) and a curve's gain depends on
  level, so at full drive a single note came out +14 dB and a full chord -3 dB (`test/driveprobe.cpp`). Now the output
  is held to the input's loudness, measured: mean square over a sliding 20 ms window and a 5 ms one, the input read
  through a delay equal to the oversampler's measured latency, the 5 ms window taking over when it asks for at least
  2 dB less gain (so the boost a released chord needed is not left on the note still held). Within 0.6 dB at every
  drive, registration, swell and volume; 50 ms after a big chord is released the held note is ~4 dB up. Lessons: an
  exponential average keeps a released chord's match for its whole decay; a faster release biases the level 2-5 dB;
  the smaller of two windows reads ~1 dB low on beating chords - hence the margin.
- **The LESLIE no longer drops the level.** On minus off was -1.8 (Hammond) / -2.8 (Vox) / -3.2 dB (Farfisa): the horn
  beams away from the microphones half the time and the drum loses a little. Make-up 1.8 (horn) and 1.12 (drum),
  measured: now -0.7..+0.9 dB, K-weighted per channel (the mono sum reads lower: the two microphones partly cancel).
- **SPRING REVERB** (new, after the Leslie): Black Rider's three dispersive springs, MIX / DWELL / TONE. Off for PIPES.
- **PATCH LEVEL** (`trim`, new): the patch owns its level, the player owns VOLUME. Every factory patch carries a trim
  measured by `test/levelprobe.cpp` so the same chord plays at -19 LKFS; the bank spanned 20 dB (the quiet pipe patches
  23-25, -28..-33, were what the owner heard).
- Percussion one notch (+3 dB) louder; five dirty Vox patches (drive + spring); the Vox case notes removed; the patch
  arrows fixed (factory patches have no path, so the lookup matched patch 01 every time).
- Bench 38 checks (gain neutrality of DRIVE and LESLIE, the spring) + Fable's 77; host 19; panel 10; live 6.
