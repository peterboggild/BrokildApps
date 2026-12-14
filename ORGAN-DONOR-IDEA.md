# Organ Donor - idea, awaiting go (owner, 2026-12-11; Tidespor INPUT-LOG entry 553)

An organ instrument (VST3) covering the Hammond, the transistor combo organs (Farfisa, Vox Continental) and the pipe
organ, synthesised, no samples. Collected only: nothing is built until the owner says go.

## Is it realistic without samples? (the answer given)

- **Hammond: yes, and that is how the best clones do it.** A tonewheel organ is additive by construction: 91 near-sine
  wheels, nine drawbars mixing harmonics of each key, the foldback at the top and bottom, the key click (nine busbar
  contacts closing at slightly different moments), crosstalk and leakage between wheels, single-triggered percussion,
  the scanner vibrato/chorus (a delay line read by a rotating scanner), the preamp's overdrive and the Leslie (BWFX
  ROTARY already models a Leslie with inertia). Modelled, not sampled, in today's respected clones.
- **Farfisa and Vox Continental: yes, the easiest.** They were electronic: top-octave oscillators divided down
  (square and pulse waves), voiced by filters per tab (flute, strings, reed), Vox's vibrato, Farfisa's bright reedy
  tabs. Synthesis is close to how they actually make sound.
- **Pipe organ: possible and the hardest of the four.** Each stop is a rank of pipes: flue pipes (a little air noise,
  the "chiff" at the start, slight detuning pipe to pipe) model well; reed stops are harder; and much of what makes a
  pipe organ sound like one is the building, so a good large room reverb is part of the instrument. Physically modelled
  church organs exist and are used, but the high end of pipe organ realism is still sampled (Hauptwerk).

## Sketch, if it goes ahead

- Engines: TONEWHEEL (Hammond), COMBO (Farfisa / Vox), PIPES (stops of flue and reed ranks), sharing a keyboard layer
  (upper/lower/pedal, split, drawbars or tabs per manual).
- Built in: vibrato/chorus scanner, preamp drive, rotary speaker (BWFX ROTARY), the room for PIPES.
- A bench that measures the claims (drawbar harmonics, key click timing, foldback, scanner modulation, pipe attack).
- Who builds it (owner asked, entry 554): Opus can build all of it - the three engines, the keyboard layer, the panel and the bench. Fable is not needed for the Hammond, Farfisa or Vox; it is worth it for the PIPES engine (flue and reed voicing, the room) and to tune the Hammond's crosstalk and key click by ear, the parts where realism is the whole job.
