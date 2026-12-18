# Mixalot - the VOCAL bus de-esser: handoff to Fable

Written 2026-11-21 by the Opus session that built Bus Strip stages 1-2. **The de-esser core is the one part of
stage 2 left for Fable** (MIXALOT-DESIGN.md section 11: Fable designs the limiter/de-esser cores). Everything around
it is built and tested; when the de-esser passes its gates, the VOCAL bus is switched on (`ready = true` in
`engine/bs_buses.cpp`) and the panel gets its section (Opus can do the panel).

Read first: `MIXALOT-DESIGN.md` (sections 4.1-4.3, the chain and the blocks), `MIXALOT-EQ-RESEARCH.md` section 4.3
(de-essing, every claim sourced), and CLAUDE.md's Mixalot entry.

## Where things are

| what | where |
|---|---|
| engine | `vst3-apps/bus-strip/plugin/engine/bs_engine.{h,cpp}` - one `process()` loop, blocks in order IN, FILTERS, EQ, COMPRESSOR, TRANSIENT, SATURATION, OUT |
| parameters | `engine/bs_params.{h,cpp}` - ONE table; new parameters are **appended at the end** (state is keyed by id; never insert mid-table) and `kNumParams` raised |
| buses | `engine/bs_buses.{h,cpp}` - `BusDef::hasDeesser` is already true for VOCAL; VOCAL's STANDARD and five presets are written (EQ + compressor, from the research) |
| LISTEN | `engine/bs_listen.{h,cpp}` - runs the engine itself over a capture (bisects the compressor threshold to the preset's target GR, iterates makeup). The de-esser's auto-setup goes here |
| bench | `test/bench.cpp` (`bstest`, 284 checks ALL CLEAR), test material `test/materials.h` - `bsmat::vocal (variant, fs, seconds, sibilanceDb)`: a male (0) and a female (1) synthetic singer, formants + vibrato + "s" bursts shaped 4.5-10 kHz, with the sibilance level adjustable |
| build | `bash C:/Users/peter/b/_build/BusStrip/run.sh [args]` builds the bench and runs it past Smart App Control; refuses a stale exe. Plug-in: `cmake --build C:/Users/peter/b/_build/BusStrip/plugin --config Release`; host test `bshost`, panel test `bsshot` |

## What the research says (section 4.3 of the research file)

- Sibilance: 4-10 kHz (Senior, SOS 2009); most energy 3-6 kHz on many voices (Houghton, SOS 2020); ~6 kHz male,
  ~7 kHz female (Walden, SOS 2008); 8-10 kHz typical (FabFilter). **They disagree on the centre** - so the band
  must be selectable AND found by LISTEN.
- Detector: side-chain high-passed ~4 kHz; attack < 1 ms, release ~10 ms ("longer releases cause unmusical level
  lurches", Senior); look-ahead ~10 ms optimal in Pro-DS.
- Split band vs wide band: wide band often fine on a single vocal (FabFilter); split band reduces only the highs.
- Modern detection (Pro-DS "Single Vocal", Waves Sibilance) separates sibilance from non-sibilance rather than
  trusting a band level alone. A RELATIVE detector (the sibilant band against the whole voice) makes the decision
  independent of how loud the line is sung - a whisper and a shout are treated alike.
- Placement disagrees (Senior: after compression and EQ; Houghton: early). The design note puts it AFTER the
  compressor: `... COMPRESSOR -> DE-ESSER -> OUT` on VOCAL.

## What it must be (the brief)

1. **Split-band dynamic cut**, zero latency by default. A parallel form keeps the filter fixed and modulates only a
   gain, so there is no zipper and it can only cut: `y = x - (1 - g) * BP(x)` with a constant-peak band-pass gives a
   dynamic peaking cut of exactly `g` at the centre and never more than unity anywhere; `g = 1` returns `x` exactly.
   A shelf variant `y = g*x + (1 - g)*LP(x)` (complementary) was sketched; it dips ~1 dB below `g` just above the
   corner. Your call on the shapes offered.
2. **Detection relative to the voice**, stereo-linked, fast attack (< 1 ms), release ~10-60 ms (research says ~10
   for Pro-DS-style; measure what sounds/measures cleanest).
3. **Q4 is still open with Peter:** may the de-esser use 1-2 ms look-ahead (the one exception to zero latency on
   the buses)? Build zero-latency first; if look-ahead clearly measures better, report the numbers and let him
   decide. A latency change must be reported to the host (`setLatencySamples`) and the dry paths aligned.
4. **Parameters (append to the table):** at least ON, FREQUENCY (~3-12 kHz), THRESHOLD (relative), RANGE (max
   reduction, 0-~18 dB) and a LISTEN target (like the compressor's `cgr`). Defaults: OFF on every other bus (the
   engine must ignore it where `hasDeesser` is false, as it does TRANSIENT/SATURATION - see `transT`/`satT`).
5. **LISTEN:** find the sibilance band from the capture (frames whose high-band share is in the top few percent,
   their averaged spectrum's peak in 4-10 kHz), then set THRESHOLD so the reduction on the esses meets the target
   (bisect against the engine itself, as the compressor does - `bs_listen.cpp`).
6. **Switching** crossfades like every other block (10 ms S-curve), and a block switched off is bit-transparent.

## Gates it must pass (each must FAIL when the fault is put back - prove that)

- OFF and with no sibilance: output == input, bit for bit (`memcmp`).
- A vowel-only take (`bsmat::vocal` with the "s" bursts removed, or its vowel segments): no measurable change
  (< 0.05 dB in every 1/3 octave).
- The "s" bursts: band energy 4-10 kHz reduced by RANGE (+-1 dB) when well above threshold.
- Relative detection: the same take at -12 / 0 / +12 dB gives the same reduction (+-0.5 dB).
- Vowels right after an "s" are not dulled: the vowel 30 ms after a burst within 0.3 dB of the unprocessed one.
- No clicks: the house switch test (broadband energy of the switched take vs the louder steady state < 1.5x) and on
  the gain modulation itself.
- LISTEN on the male and the female judge: the band it finds lies where the material's sibilance is (6.2/8.5 kHz
  male, 7.4/9.8 kHz female in `materials.h`), and the reduction meets the target on both.
- Then: VOCAL `ready = true`, the VOCAL presets re-levelled (`bstest --levels`-style, the bus loop does it), the
  host test's bus check expects all five to select, and the panel gets a DE-ESSER section.

## What is not to change

DRUMS, BASS, GUITAR and SYNTH are tested and installed (BASS's split-band saturation above 200 Hz, its own level
table, per-bus detector hold). Keep `bstest` ALL CLEAR; nothing else should move by a bit.
