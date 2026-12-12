# Organ Donor: owner's list (collect, then build on a go)

## 1. VOX: "vibrato keying and keyboard do not change the sound" (2026-12-12, awaiting go)

The owner: in the VOX tab only the VIBRATO switch audibly works; KEY POP, LOWER FLUTE, PEDAL BASS and the KEYBOARDS
row seem to do nothing.

Read from the code (not yet measured):
- LOWER FLUTE and PEDAL BASS set the level of the LOWER and PEDAL manuals (`od_combo.cpp`, `lowerLevel`, `pedalLevel`).
  Notes reach those manuals only through SPLIT (below SPLIT KEY) or their own MIDI channels; with SPLIT off and one
  keyboard, every note is on the upper manual, so both knobs change nothing. The panel does not say so.
- KEY POP adds a thump when a key goes down (`pop[m] += keyPop * 0.6`): to measure how loud it really is against a
  note; it may be too quiet to hear.
- KEYBOARDS (SPLIT, SPLIT KEY, TRANSPOSE, BEND RANGE): TRANSPOSE and BEND RANGE should be heard; to check on VOX.

Proposed: measure each control on VOX in the bench (a control that moves nothing fails); grey out or explain
LOWER FLUTE / PEDAL BASS while nothing reaches those manuals (or offer SPLIT beside them); make KEY POP audible over
its range.

## 2. One MIDI keyboard cannot reach the lower and pedal sounds without knowing SPLIT (2026-12-12, awaiting go)

The owner: organs are played from a MIDI keyboard or MIDI files, not pedals; is the keyboard player limited?
How it is now (`Engine::route`): MIDI channel 1 = upper, 2 = lower, 3 = pedal; one keyboard reaches lower OR pedal only
through SPLIT (below SPLIT KEY), so at most two of the three, and nothing on the panel says so.
Proposed (Claude recommends 1 + 3, 2 as an option):
1. A three-way split: pedal at the bottom, lower in the middle, upper on top (two split keys).
2. A layer: the lower manual (or the pedal, an octave down) played with the upper on every note, like a bass coupler.
3. The panel says it: LOWER FLUTE / PEDAL BASS greyed while nothing reaches those manuals, with a hint naming SPLIT
   and MIDI channels 2 and 3.
4. Some factory patches with SPLIT on, so the full layout is there from the first note.

## Done in 261212.6 (owner, 2026-12-12: "go through all knobs and check that they work on all keyboards ... fix them, and republish"; "greying out anything that for the moment is not active ... is a great plan")

- `test/knobaudit.cpp` (target `odknobs`): every control each organ's tab and the shared chain show, set to its ends
  (choices: each value), on a fresh engine, against the patch as it was. With all three manuals played: no control
  dead on any organ (BEND on PIPES excepted by design: a pipe organ does not bend). From one keyboard on channel 1:
  37 controls cannot be heard (lower and pedal drawbars, VIBRATO LOWER, LOWER/PEDAL LEVEL, the Swell and Pedal
  stops, the pedal couplers, SWELL TREMULANT, SWELL BOX).
- The panel greys what cannot be heard right now, with the reason as its tooltip: the lower/pedal controls until
  SPLIT or MIDI channel 2/3 reaches that manual (the engine reports what it has played, `manualsReached()`), the
  Swell on PIPES unless SWELL TO GREAT couples it, SPLIT KEY with SPLIT off, the percussion settings with PERCUSSION
  off, the scanner mode with no scanner vibrato, VIBRATO SPEED with the Farfisa vibrato off, the Leslie settings with
  the Leslie off, the spring's DWELL/TONE at mix 0, the tremulant settings with no tremulant, BEND on PIPES. A greyed
  control can still be set ahead. Checks: uiprobe 18, livecheck 7 (the real standalone: LOWER 8' greyed until a
  channel-2 note, then lit).
- Items 1 and 2 above: answered by this (KEY POP does move the sound; it was the lower/pedal controls that could not
  be reached). A three-way split and a layer stay proposals.

## Done in 261212.7

- TRANSPOSE moves the keys already held (owner: "it doesnt do it until i let go of the knob" - it was applied only when
  a key went down). `Engine::retuneHeld` re-strikes held keys at the new pitch; bench check (a held A3 moves to 440 Hz).
