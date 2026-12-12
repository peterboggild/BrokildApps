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
