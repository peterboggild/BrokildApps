# ORGAN DONOR - design (owner's go 2026-12-11, Tidespor INPUT-LOG entry 555)

> "go ahead, build it with Fable doing the pipe organ. ... a somewhat surgery-like, organ donor like look, with a little
> discrete red splatter. Not horror-style, just a play on the name."

An organ instrument (VST3 + Standalone) covering the Hammond tonewheel organ, the transistor combo organs (Farfisa,
Vox Continental) and the pipe organ, all synthesised: no samples. Brokild collection. Source
`vst3-apps/organ-donor/plugin/` (the house layout since the consolidation), built to `b\_build\OrganDonor\{plugin,bench}`.
Plugin code **`OrDn`** (checked unique in the fleet), PRODUCT_NAME "Organ Donor", build id `OD_BUILD_ID`,
patches `Documents\Brokild patches\Organ Donor`. BWFX rack + macros as every Brokild instrument; the Leslie is BWFX's own
ROTARY module owned privately inside the instrument (the PrivateFx pattern), so the organ has its own half-moon switch.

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
  bench against the gearing, not against 12-TET). The top seven wheels (85-91) are taken an exact octave above 73-79
  (on the instrument they have 192 teeth and other gears; the difference is under a cent and inaudible).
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
- **Preamp**: DRIVE (the 122 Leslie's tube preamp breaking up; an antiderivative-antialiased curve, slightly
  asymmetric so it adds even harmonics). Then the **Leslie** (BWFX ROTARY: horn and drum, real inertia, SLOW / FAST /
  STOP, BALANCE between horn and drum) and TONE (the treble of the cabinet).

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

## 5. PIPES (Fable)

A pipe organ: stops of flue pipes (principals, flutes, strings) and reeds, mixtures; each pipe its own slight tuning
and voicing, wind noise and the speech of the pipe at its start ("chiff"), the wind supply sagging a little under big
chords, and the building, which is half of the sound. Divisions for the three manuals (great, swell, pedal). Details
and choices are Fable's; the contract is section 6. No Leslie or preamp on PIPES (they are switched out of the chain).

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

MIDI 2.0, a true 122 cabinet model beyond BWFX ROTARY, the Hammond's spring reverb (the BWFX rack has reverbs), the
Farfisa's percussion and repeat effects. Collected here if they are ever wanted.
