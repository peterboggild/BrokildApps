## (c) Controls and functions

**How I know nothing is missing:** the list was made from the engine's table (97 parameters), from every element in the running page that takes a pointer or a key, from every message the page can send, and from what the VST3 offers a host (47: 41 of Angst, 5 rack macros, Bypass). The four were compared; every parameter has exactly one control, except ATTACK (button and wheel) and the nine ATTACK depths (red mark and number).

| What | How many | Result |
|---|---|---|
| Knobs: drag, fine drag (Shift), wheel, double click = default, arrows, typed ends, units and nonsense | 62 | all pass; clicking the number: F1 |
| Red ATTACK marks: drag mark, drag number | 9 | pass; I6 |
| Lists, buttons and menus of choices, every choice clicked | 25 | pass; wheel direction: I1 |
| Value shown = value in the engine | 97 | pass |
| Hints | 97 | there for every control; I2-I5 |
| Right-click menu (type, this sound's value, default, MIDI learn) | all | pass |
| Values kept when the page is loaded again | 97 random values | pass |
| Window sizes 840 x 588, 1400 x 980, 2800 x 1960 | 3 | no words cut or overlapping, 90 checks each, one failure: F2 |
| List of sounds: all 63 load as named, arrows, past both ends | 63 | pass; VOLUME and BEND RANGE stay, as meant |
| Save, replace, delete (asks SURE?), odd names, long names, other alphabets | - | F4, F9; rest pass |
| Undo, redo, Ctrl+Z, Ctrl+Y | - | values pass; sounds F2 |
| Keys on screen and on the computer keyboard, Z and X | - | pass |
| Pitch and mod wheel, ATTACK, ALL OFF | - | pass; pitch wheel springs back |
| MIDI learn, number shown, Escape | - | pass; R7 |
| BWFX rack opens, Escape closes, saved with a sound | - | pass |
| Settings: 5 skins, TAKES PART, WANDER, SLOW CHANGE, CRACKS, CALM, HINTS, 6 sizes | all | pass |
| Tab from control to control | - | pass; order follows the panel |
| JavaScript errors | - | none |

| In the sound | Result |
|---|---|
| Tuning, notes 12 to 96 | core within 0.12 cent, upper within 0.06 |
| A PITCH, bend (2, 12, 24 st) | within 0.02 and 0.04 cent |
| UNISON, 2 to 7 copies, DETUNE 100 % | centre -0.7 to -1.6 cent, spread +-57: not out of tune |
| Legato, last-note return, pedal, notes off, 16 notes a second, notes 0 to 127 | pass, nothing hangs |
| GLIDE | time right; first note F3 |
| LFO sync at 47, 97, 120, 174.3, 240 BPM | within 4 ms, the measure's own step |
| LENGTH, RISE, CALM | as shown (20 dB down at 0.9 x LENGTH) |
| The bank at 4 pitches | -10.6 to -14.1 dB, peak 0.99 or less, DC -49 dB or less, every tail ends |
| ATTACK | clearly heard in all 63; weakest BLUNT, RIVET, INTRUSION, FIT |
| Knobs thrown and swept by controller in a held note | no zipper noise; switches: F6, DRIVE PLACE -55 dB, UNISON -67 dB |
| 44.1, 88.2, 96 kHz against 48 | harmonics on average 0.02 to 0.8 dB apart (44.1, 88.2), 0.02 (96) |
| 192 kHz | on average 0.1 to 0.8 dB, but SIREN BELOW (a singing filter) 1.9, at most 4.3 |
| CPU at 48 kHz | 1.3 to 3.5 % of one core, 6.5 % at 192 kHz, on a busy PC |
| Latency | 45 samples at 48 kHz, reported to the host |

**Manual and page:** parameter count, latency, window sizes and formats agree with the plug-in. Wrong as built: "click its number to type" (F1) and the singing filter (I4).

## (d) Not tested

- Nothing was judged by ear. The pairs in `listen` are for that, TUNNEL above all.
- No real DAW (Ableton, Reaper): only the standalone and a small JUCE VST3 host. Which hosts let you type a parameter value (F7) I did not check.
- No hardware keyboard or controller: MIDI was sent from programs.
- The rack's own effects were opened and saved, not checked one by one.
- B BEAT's slowest values were checked for working, not for timing over many bars.
- Screen scaling other than this PC's, and a window on two screens.
- F1's fix was tried laid over the running page, F3, F5 and F6 in the copy of the engine; F2, F4, F7, F8 and F9 are read from the code, not tried. R6 and R7 were not built.

Programs: `vst3-apps/angst/plugin/test/audit/` on branch `angst-audit`. Results: `C:\Users\peter\b\_build\Angst\audit`.
