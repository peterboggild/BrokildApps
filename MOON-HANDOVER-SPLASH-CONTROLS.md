# Journey to the Moon: handover for the finale and the controls (29 November 2026)

For the Claude Code session that picks this up. Read `MOON-HANDOVER.md`, `vr-apps/CLAUDE.md` and the root
`CLAUDE.md` first (Danish replies, branch + PR, **merge only on his explicit yes**, honest about headset testing).
This file holds the owner's new requests of 29 November, what a cloud session found in the code, and a proposed
plan.

**State (29 November, later):** the owner answered the open questions: the radio on the Moon runs by itself; P66 by
taking hold of the attitude controller; a "Not now" sign at the ladder; two pull requests. **Part 1 (§2 to §4: the
buttons, the key cards, the Y panel with the chapters, the Moon) is built** on the branch
`claude/sweet-goldberg-44o6nf` (section 12.26 of `MOON-DESIGN.md`, the README's "The buttons" section). Part 2 (§5,
the finale) is built on `claude/sweet-goldberg-44o6nf-finale` (12.28 of `MOON-DESIGN.md`).

## 1. What the owner asked for (his words, lightly trimmed)

1. **The finale, chapter 12 (`splash.html`, `src/entry.js`)**: "issues with realism (graphics mainly) in the final
   stage: how the ocean looks with clear visible waves when capsule is far (ie 20 km) above sea level. Parachutes
   and their animation is subpar. Splashdown is not great either. ... its the finale!"
2. **Simpler controls across all chapters**:
   - "sticks should only be used for moving and positioning";
   - "A and B only for speed";
   - "Triggers only for grabbing and releasing - hand like functions";
   - "X ... moving in/out of spaceship, moving in/out of car. Id like X to have that function";
   - "That means dropping the cheat window in the cabin - that breaks realism too much anyway";
   - "when looking down on the controls, two small cards with control functions appear" (one per controller).
3. **Y**: "If Y is available id like a chapter menu so that i can jump between chapters and also select where in
   the chapter timeline i enter ... If Y is needed for something now that X is move/in out, let me know."
4. **On the Moon**: "Trigger key on the moon is ok for teleportation, with the current rule: no teleportation close
   to objects (because there might be need for grabbing using the triggers)."
5. **On the Moon**: "it is strange that the astronaut cannot reenter the LM. Could that either be possible, or there
   could be a sign explaining 'Not now. You still need to ... whatever job is left to do'".
6. "check whether this can work throughout all chapters, and make the necessary changes. **Give me an update before
   merging please.**"

## 2. The controls today (survey of every page)

Gamepad indices: 0 trigger, 1 grip, 3 stick press, 4 A/X, 5 B/Y. Each chapter has its own `readControllers`.

| Page | Right A | Right B | Left X | Left Y | Left stick press | Right stick press | Triggers / grips |
|---|---|---|---|---|---|---|---|
| `briefing.js` (`controllers`) | back | next slide | back | leave for chapter 1 | – | – | trigger: next |
| `launch.js` | slower / hold real time; **at end: next chapter** | faster; **at end: break** | cheat window | outside | panel | re-seat | trigger: board |
| `orbit.js`, `lunar.js`, `leaving.js` | same as launch | same | cheat window | outside | panel | re-seat | – (floaters: grip) |
| `lm.js` | **float through by itself**; in LM slower; end: next | faster (in LM); end: break | – | outside (in LM) | panel | re-seat | grip: crawl |
| `descent.js` | **take over by hand (P66)**; else slower; end: next | faster; end: break | – | outside | panel | re-seat | – ; by hand: right stick tilts, left stick flicks rate of descent |
| `main.js` (surface, ch. 6) | **egress.go; rover step off; "ready" for the film**; end of finale: on to ch. 7 | – | **radio push-to-talk (held)** | – | panel | – | trigger and grip take hold; trigger teleports when >10 m from everything |
| `liftoff.js` | slower; end: next | faster; end: break | – | outside | panel | re-seat | – |
| `rendezvous.js` | **goUp (tunnel)**; else slower; end: next | faster; end: break | – | outside | panel | re-seat | grip: crawl |
| `homeward.js` | **evaGo (walk outside)**; else slower; end: next | faster; end: break | cheat window | outside | panel | re-seat | grip or trigger: rail, cassette |
| `entry.js` (ch. 11 + 12) | slower; end: next | faster; end: break | cheat window | outside | panel | re-seat | – |

The panel is `makeWrist` in `src/wrist.js` (on the left grip): press cycles status → settings → away; while the
settings are open the left stick is captured (`capturesStick`). Each chapter's `info()` returns `keys` (the button
list printed on the panel) - these strings must be updated too. The cheat window is `cabin.setCheat` (also `?cheat`).

## 3. Proposed new mapping (to confirm with the owner in the update)

| Control | Everywhere |
|---|---|
| Left stick | move (or nothing in a couch); while the menu is open: choose in the menu |
| Right stick | turn / look-around / outside-view orbit as today; **press: re-seat** (positioning, kept) |
| A | slower (hold: real time) |
| B | faster |
| Triggers, grips | take hold / let go (crawl, rail, ladder, flag, rocks, rover seat, floaters, switches); on the Moon the trigger also teleports when >10 m clear (unchanged, he confirmed) |
| **X** | "in/out / go on": outside view in the cabin chapters; float through the tunnel (ch. 4, 8); out of the hatch (ch. 6 egress, ch. 10 walk outside); off the rover; **at a chapter's end: continue**; in the Chapters menu page: go to the chosen point |
| **Y** | the menu: status → settings → chapters → away (replaces the left stick press) |

Things that lose their button and need a new home (decide, then tell him):
- **Take a break** at a chapter's end (was B): put it as the last row of the Chapters page ("Leave VR").
- **P66 take-over in the descent** (was A): proposal X while it is offered (outside view disabled in that window);
  alternative, more authentic but more work: grip the LM's attitude controller.
- **Moon: radio push-to-talk (was X) and "ready" for the film (was A)**: both are speaking on the radio. Options to
  put to him: (a) A held = talk on the Moon, since the surface has no fast forward (breaks "A/B only speed"
  literally); (b) talk becomes automatic (the crew's answers play by themselves); (c) talk by touching the radio
  control on the chest with a finger. Ask; this is his call.
- Briefing: map to A/B = back/next slide, X = leave for chapter 1, Y = menu.

### Control cards (his idea)

A small card on each controller, shown only when you look down at it (controller in view, angle between head
forward and the direction to the grip < ~25°, fade in/out). Left card: X, Y, left stick, grip/trigger. Right card:
A, B, right stick (+ press), grip/trigger. Content per moment from each chapter's `info()` (e.g. X says "outside" or
"back inside", "continue to chapter 8"). Suggested: `makeKeyCards(ctl)` in `wrist.js`, `cards.update(camera,
info.cards)` from each chapter's frame; attach to `ctl.grips.left/right`; render in the cabin pass like the wrist.

### Chapter menu (Y, third page)

Feasible with the current architecture. Every chapter page already has a `<select id="start">` of entry points
(e.g. `splash.html`: "before the parachutes", "the main parachutes", "the last of the way down"); launch uses
`board`, surface `egress`/`walk`. Plan:
- Build the list by fetching each page's HTML once and reading its `#start` options (no duplicated list), titles
  from `CHAPTERS` in `progress.js`.
- Stick up/down: chapter; left/right: entry point; X: go. Navigate with `location.href = page + '?start=' + value`;
  `autoEnter` re-enters VR on the Quest by itself.
- In `offerContinue` (`progress.js`): if the URL has `start=`, select that option and do not offer Continue, so
  `readOptions()` → `setTime()` starts there. Check `main.js` (surface) and `launch.js`, which read their select
  in their own way.
- Movement is blocked while the menu captures the stick (as the settings do now).

## 4. The Moon: back into the LM (request 5)

Today the ladder only takes you up at the finale (`atLadder()` / `mountLadder()` in `main.js`, `egress.js`
`mount()`). Smallest honest fix: a grip at the ladder before the work is done shows `toast.say('Not now. Still to
do: <list>', 4, true)` (an answer to his own action, so allowed when messages are off), the list from
`surface-ops.js` steps (flag, rover, samples, film). Real re-entry (up the ladder into the cabin and back out) is
possible with `mountLadder` + egress but much more work; offer it as an option in the update.

## 5. The finale: what is wrong and a plan

Pictures taken in the cloud session (flat, SwiftShader): from 20 km the sea shows big grid-like value-noise lumps and
a huge blotchy glint; under the mains the canopies look like three striped balls; on the sea the glint is a white
band and the capsule sits **on** the water, heat shield showing.

Causes in `src/entry.js`:
- `sea` is a flat `CircleGeometry` disc, `depthWrite: false`, drawn first (`renderOrder -20`): the capsule never
  sinks into it. Wave scale is `vP * (uAlt * 14 + 900)` while the disc is scaled `alt * 30`: the waves are sized
  to the altitude, not to metres, so from 20 km you see "waves" hundreds of metres across. Value noise, no
  filtering by pixel footprint. Its colour skips the outside's `display()` tone curve and the sky table.
- The pattern follows the capsule (no offset for horizontal motion).
- Near pass far plane is 80 km (`setPlanes(0.5, 80000)`), disc up to `alt*30`: a hard edge is possible.
- Parachutes (`canopy()`): a sphere cap, Lambert, alternating vertex colours; scaled groups; drogues vanish at
  `main + 0.4`; mains rotate outward and squash after the splash, hidden at `splash + 6`.

Plan (new modules `src/sea.js`, `src/chutes.js`, wired into `entry.js`):
- **Sea**: polar grid mesh (rings from 0.5 m to the horizon, geometric), curved down by r²/2R so its edge meets the
  true horizon; a sum of ~24 directional sine waves (swell λ 80–150 m, wind sea down to 0.15 m, slope variance
  ≈ Cox–Munk for ~6 m/s); **each wave faded out when shorter than the pixel footprint (fwidth) and its slope
  variance moved into the roughness**, so from altitude the sea is smooth with a broad, correct sun glitter and
  near it has waves. Beckmann specular for the sun, Fresnel sky reflection, deep-water colour, then `col * s.a +
  s.rgb` with `skyLookup` and `display()` from `earth.js` (export `SKY_GLSL`, `DISPLAY`; `outside.shared` holds
  the uniforms) so haze and horizon match the sky. Wave phases computed in JS (double precision) per wave:
  `k·offset − ωt mod 2π`, offset = the capsule's integrated horizontal motion. Vertex displacement only for the
  long waves near the capsule; `depthWrite` on, so the capsule sits in the water. Raise the near pass's far plane
  to the horizon distance (`sqrt(2·RE·alt)`).
- **Capsule on the sea**: heave and tilt from the same waves (low-passed for a 4 m capsule) instead of the sine
  swing in `attitudeAt`; the outside-view clamp (`placeOutside`) uses the wave height under the camera.
- **Parachutes**: own shader; gores with lobes between radial tapes, apex vent, ringsail slots, orange/white
  gores, sunlight through the fabric when backlit; lines from each skirt seam to a confluence, then a riser.
  Animation: line stretch (streamer), reefed inflation, two disreef steps with overshoot, breathing (±2 %, ~3 s),
  skirt flutter, the three mains jostling; drogues cut away fly up and off instead of vanishing; at splashdown
  the mains are released, deflate and settle on the water (blend towards the water plane in the vertex shader).
  Lighting: read `vehicle.lights` (sun 2.6, hemisphere 0.8) so they match the capsule.
- **Splashdown**: spray burst (points, ballistic, fading), the capsule dipping ~1 m and bobbing back, a foam patch
  round it, and the green sea-dye marker spreading over the minute after (Apollo recovery aid; check a source).
- Not planned unless asked: clouds to fall through, helicopter/ship.
- **Frame rate**: the sea covers the whole view at the end; keep the per-pixel wave count modest and check the
  Quest 3 frame rate (the Planet Designer crash, `vr-apps/CLAUDE.md`).

Useful times (`entry-space.js`): drogue 1086472 (7.3 km), main 1086534 (3.2 km), splash 1086882; 20 km at
GET 1086398 (chapter 11). Outside view in URLs: `?out&od=60&oe=0.15` (`oe`, `oa` are radians; `oe` > 1.45 is
top-down).

## 6. Testing note from the cloud session

A local `python -m http.server` was refused in the cloud session. Screenshots worked with Playwright serving the
repository from disk through `page.route` (a small script outside the repo; on the PC the normal recipe in
`MOON-HANDOVER.md` §6 applies). Run `test/entry.test.cjs` for chapters 11/12 and every chapter's suite after the
control changes (they press buttons by index: expect test updates), one suite at a time.

## 7. Order of work suggested

1. Controls + cards + Y menu + chapter menu (touches every chapter; one PR).
2. Moon "Not now" sign at the ladder (small; can ride with 1).
3. The finale: sea, parachutes, splashdown (one PR, pictures before/after in the PR).
Bump `?v=` everywhere at once, update `README.md`, add a `MOON-DESIGN.md` 12.26 section, PR in Danish, **give him
the update and wait for his yes before merging**.
