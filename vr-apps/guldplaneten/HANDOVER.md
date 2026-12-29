# Guldplaneten: handover

State on 2026-12-29. The last change to the game is PR #163 (merged as `26a6404` on 2026-12-20). Everything below is
live at `https://peterboggild.github.io/BrokildApps/vr-apps/guldplaneten/`.

Read `vr-apps/CLAUDE.md` first for the rules that hold for every VR app here (branch, PR, wait for an explicit yes;
Danish in the game; honest testing reports).

## What the game is

A WebXR cockpit game for the Meta Quest 3 browser and any desktop browser. You start outside on the launch pad,
board the ship, run the start sequence, fly to orbit and pick a destination: the Moon, Mars, Guldplaneten, home
(Jorden) and an unknown generated world. Everything (geometry, textures, sound) is made in the page.

- One file: `index.html` (about 9,400 lines, CRLF), plus `src/` with two small helpers. three.js **r128 from
  cdnjs**, not vendored (unlike the other VR apps).
- No build step. No cache-busting number to raise: the page is the whole game.
- Players are children. The owner's measure is a child's short arms in the pilot's seat.

## What changed in PR #163 (the owner's requests, 2026-12-20)

1. **Two ways to play** (start page, row "Spil"; `GAME.mode`):
   - **Fri leg** (`"free"`, the default): every world is open from the first orbit, the tank never empties
     (`jumpCost` returns 0), all five tasks are out on Guldplaneten, and the survey waits on the unknown world. The
     fuel cores on the Moon and the map on Mars are still there to find.
   - **Historie** (`"story"`): the old sequence. Fuel from the Moon and the map from Mars open Guldplaneten; the
     favours there give the crown and the fuel home; home gives the medal and the unknown world.
   - The old "Test" mode is gone; Fri leg took its place.
2. **Start ved** (only shown in Historie; `STAGES`, `startStage`): Begyndelsen, Efter Månen, Efter Mars, Efter
   Guldplaneten. A later stage puts you in the pilot's seat, in orbit over that world, with the fuel, map and crown
   you would have had, and the destination board up. Nothing is saved between visits, which is why this exists.
   Leaving VR and going back in keeps the trip; only clicking a stage button resets it.
3. **STOP MISSION** (`stopBtn`, `askStop`, `stopMission`): a red button on the port wall, in every cockpit phase.
   It asks JA/NEJ, then puts you in orbit round Jorden with the board up. What you have earned is kept.
4. **The laser answers every card** (`cardTargets`, `cardHit`, `updateCardRays`): JA/NEJ, OK, and the destination
   board. The trigger used to grab the wheel or throttle (the pilot's hands are right by them), the laser was hidden
   in the cockpit, and an invisible button in the way ate the click. Now a card is checked first in `onSelect`; a
   dot shows where you point (gold on a button) with a small tick in the hand. With no card up, the trigger takes the
   wheel as before.
5. **Only Autopilot and Let.** Svær is removed everywhere (start page, cockpit switch, the M key).
6. **No start sequence on Let** (`skipSequence`): the red button by the throttle is live at once, on the pad and on
   every planet (START, then the red button). The five switches and the seat change are out of a child's reach.
7. **GÅ UD is lower and further forward** (port wall, `y .97, z .10`, measured 37 cm from a child's shoulder and 18 cm
   below the eye). The Autopilot/Let switch took its old place.
8. **Two faults fixed on the way:**
   - The map from Mars was not installed if fuel cores were still in the hold (the boarding code asked about the
     cores and never got to the map), so Guldplaneten stayed shut in Historie.
   - Landing on Guldplaneten with all five tasks out threw an error: only three task-givers had a place to stand.
     `Q.homes` now has one place per task, and the counts that said 3 now use `Q.order.length`.

## Testing

```
PLAYWRIGHT=<dir>/playwright-core IWER=<dir>/iwer/build/iwer.min.js node vr-apps/guldplaneten/test/stages.test.cjs [flat|xr]
```

On the music PC: playwright-core is in `%LOCALAPPDATA%\album-cover-build\node_modules`, IWER in
`%LOCALAPPDATA%\ulam-build\node_modules`. The test serves the page itself on 127.0.0.1:8791 and uses the installed
Chrome with software GL. Screenshots go to `SHOTS` or the temp folder. On 2026-12-20: flat 46 checks, xr 13 checks,
all clear.

- **flat**: both modes, every stage, the whole Mars-to-Guldplaneten leg, the medal at home, Fri leg straight to
  every world and STOP MISSION from each, a stop during hyperspace, the map-with-cores fault, all five tasks and the
  crown only after the fifth, Let without the sequence, the cockpit switch, no errors.
- **xr** (emulated Quest 3): seated in orbit after a stage, the laser from a hand at the wheel opens a question and
  answers JA, the refuelling card and an OK card by laser, the trigger still takes the wheel with no card up,
  STOP MISSION by laser, GÅ UD within reach and by fingertip, leaving VR and back.

**Not tested in a real headset.** What the owner should look for:
- can a child reach GÅ UD, STOP MISSION and the red button from the pilot's seat;
- does anyone hit STOP MISSION by accident when going for GÅ UD (it always asks first);
- is the laser easy to aim at JA and NEJ;
- is the seat height right when starting straight into orbit.

## Open, waiting on the owner

- **Autopilot still has the five-switch start sequence**, out of a child's reach. He said "easy", so only Let skips
  it. Asked whether Autopilot should skip it too: no answer yet. One line: `skipSequence()` returns true for
  `"auto"` as well.
- **Saving progress** (a "Fortsæt" button that remembers where you were): offered, not built.
- **BRÆNDSTOF** sits on the passenger side, about 1.5 m from the pilot's eye. The refuelling question comes up by
  itself when you board with cores, so it is only needed if the child answers NEJ.

## Wanted next: Autopilot until the pilot takes the wheel (the owner, 2026-12-29)

Not built. The owner's words: "let the spaceship be on Autopilot, until the pilot grabs the steering wheel - then
it switches to Let. After 5 seconds, it switches back to Autopilot. Please put that in handover document, to figure
out the logic for that."

The idea: no mode to choose for a child. The ship flies itself; grabbing the wheel hands it over; letting go hands
it back. What has to be worked out before building:

- **When the 5 seconds start.** Most likely from letting go of the wheel (grip released, in VR; keys released, in the
  browser), not from grabbing it, or the ship would take the wheel out of the pilot's hands mid-turn. Holding the
  wheel keeps it in Let for as long as it is held.
- **How the handover feels.** Today `MODE` is switched in one go (`setMode`). From Let back to Autopilot the
  autopilot steers from wherever the ship is (it already eases with `aimPitch` / `levelWings` / `aimAt`), so a soft
  return should come for free, but check the approach and descent phases, where the two modes control the ship
  differently: Autopilot commands a sink rate and flies to `St.touchAt`; Let flies on thrust and lift. A handover in
  the last hundred metres of a landing must not drop the ship.
- **The throttle.** In Let the pilot also has the throttle. Does grabbing the throttle count as taking over too?
  Probably yes, the same rule as the wheel.
- **What is shown.** The cockpit switch (`modePlate`) and the readouts should say who is flying ("AUTOPILOT" /
  "DU FLYVER" with the seconds counting down), so the child understands why the ship stops answering.
- **The start sequence.** Autopilot has the five switches; Let does not (`skipSequence`). With this behaviour the
  ship would be on Autopilot on the pad, so the sequence would come back for children. Decide together with the
  open question below: probably no start sequence at all in this new behaviour.
- **The start page and the cockpit switch.** Is this a third choice beside Autopilot and Let, or does it replace
  both? Ask the owner.
- **The wheel already grabs with the trigger** when the hand is within 30 cm (`onSelect` / `onSqueeze`,
  `startGrab`). The handover hook belongs in `startGrab` (take over) and where `grabs` loses the wheel (start the
  5-second clock). In the browser, the A/D/W/S keys in `updateFlight` are the wheel.

## Where things are in index.html

Search for these names (line numbers move):

| What | Name |
|---|---|
| The two modes, which worlds are open | `GAME`, `setGameMode`, `destOpen`, `jumpCost` |
| Later stages | `STAGES`, `startStage`, `showStage`, `seatInOrbit`, `enterOrbit` |
| Stop mission | `stopBtn`, `askStop`, `stopMission`, `drawStopCard`, `stopEverything` |
| Cards and the laser | `overlay`, `showOverlay`, `showChoice`, `cardTargets`, `cardHit`, `updateCardRays`, `onSelect` |
| Start sequence | `skipSequence`, `newSequence`, `pressControl`, `pressBig`, `pressLift` |
| Flight modes | `MODES`, `setMode` |
| Cockpit buttons | `consoleButton`, `btnMount` (red button + START on the throttle), `hatchBtn` (GÅ UD), `modePlate` |
| Tasks on Guldplaneten | `startQuests`, `Q`, `GIVER`, `finishQuest`, `crownOnGold` |
| Boarding (map and fuel handed in) | `enterShip`, `askRefuel` |

## Pitfalls met here

- The overlay hangs off the camera; its hit planes are bigger than the drawn buttons on purpose (what the laser has
  to hit). A finger poke is measured to the centre, so the size does not change poking.
- `raycaster.intersectObjects` also returns invisible objects. Filter with `chainVisible` before taking the first hit.
- A card that is fading in or out (`overlay.state` "wait" or "out") is not answerable; only "in" and "up" are.
- Anything new placed in the cockpit for the player: measure its distance from the pilot's eye (pilot seat
  `x -0.46`), and keep it within reach or on the laser.
