# Mixalot - handoff to Fable: the master's limiter and the balance review

Written 2026-11-21 by the Opus session that built stage 3. Read first: `MIXALOT-DESIGN.md` (sections 5, 5.1, 11a EXPORT
CLEAN, 12a NAMES), `MIXALOT-EQ-RESEARCH.md` (sourced practice), and CLAUDE.md's Mixalot entry. The de-esser handoff
(`MIXALOT-DEESSER-HANDOFF.md`) shows the shape of a finished Fable job here.

## The state

Six plug-ins installed, one source per pair (CMake builds two targets; `MIXALOT_BRAND` 0/1; names in
`vst3-apps/shared/MixalotNames.h`): DrumEQ / Mixalot: Drum 261121.1, Bus Strip / Mixalot: Bus 261121.6, Mix Master /
Mixalot: Master 261121.3. All uncommitted. Gates all clear: bstest 316 (`bash C:/Users/peter/b/_build/BusStrip/run.sh`),
bshost 79, bsshot 441 / bsshotmx 442, mmhost 40, mmshot 98 / mmshotmx 99, dehost 51, deshot 19 / deshotmx 20.
**Every harness sets a private link name first** (`mixlink::blockName()`, `drumkit::blockName()`) - the blocks are
session-wide; a test on the default names would command Peter's open DAW.

## Job 1: the master chain's TRUE-PEAK LIMITER (the core is yours)

- Where: `vst3-apps/mix-master/plugin`. Today `processBlock` runs the Bus Strip engine in its neutral state as a meter
  (bit for bit but for OUT). The design note (section 5) wants on the master: EQ (tilt + 4 bands), glue compressor, a
  true-peak limiter, loudness meter (M, S, integrated, true peak). The EQ and glue can reuse the Bus Strip engine
  (it is compiled in already); the LIMITER is new and yours.
- What it must be: true-peak (oversampled detection - catches inter-sample peaks; ITU-R BS.1770-4 Annex 2 style
  4x), look-ahead with the latency REPORTED (`setLatencySamples`, constant), transparent below the ceiling, no
  pumping/distortion on bass under heavy limiting (the Bus Strip compressor's sliding-max hold is the house trick),
  ceiling and release controls, gain-reduction meter. Bit-transparent (apart from the constant delay) when off or
  not touched.
- **EXPORT CLEAN (section 11a, collected, not built):** clean mode must report the SAME latency as normal (the dry path
  delayed to match), so Ableton never re-compensates mid-session. Design the limiter's bypass with that in mind.
- Gates in the house style (each must fail when the fault is put back): true-peak ceiling held on inter-sample-peak
  material (e.g. fs/4 sines at odd phases), no overs after 4x reconstruction, THD on a sustained 40 Hz under 10 dB of
  GR, transparency below threshold, reported latency == measured, no clicks on switch, CPU.

## Job 2: review the BALANCE (`mix-master/plugin/engine/mm_balance.{h,cpp}`, PROVISIONAL)

Each bus measures, over the SAME passage, its output's BS.1770 integrated loudness after its LISTEN (`lufsAfter`); the
master sets `newOut = out + (anchor + offset[type] - lufsAfter)`, the anchor the mean (least total movement) or the
locked buses' mean. Questions for you: what loudness measure suits a bus that plays only part of the passage (gating
helps partly); whether the mix's overall level belongs here or with the limiter; whether the genre offsets (ROCK, POP,
METAL, ELECTRONIC, SINGER - from the design note and De Man et al.) are a sound starting point. Peter tunes the
offsets by ear (Q3). bshost's `testListenAll` and mmhost exercise it end to end.

## Opus picks up after you

The master's EQ + glue around the limiter (unless you prefer to do the chain whole), EXPORT CLEAN once Peter says go,
Mixalot: Guitar (stage 4), live meters in MASTER mode, DrumEQ joining LISTEN ALL.
