# JOURNEY TO THE MOON: an Apollo-style flight to Taurus-Littrow in VR

Design and handover for `vr-apps/moon/`. Written 24 November 2026, before any code. The owner's decisions are in §1
and are binding; everything else is a proposal that the stages in §12 may refine. Where a later stage changes the
design, update this file in the same pull request.

---

## 0. What it is, and what it is not

A seated-then-standing VR experience for the Meta Quest 3 browser: you board an Apollo Command Module on the pad,
fly a Saturn V to orbit, leave Earth, coast to the Moon, crawl through the tunnel into the Lunar Module, descend
to the Taurus-Littrow valley and step out onto the surface.

It is **not a game**. No score, no lives, no arcade controls, no glowing toy interface, no hyperspace. The only
liberty with time is a time-acceleration control and a chapter menu. It is the adult, space-enthusiast sibling of
*Rejsen til guldplaneten* (`vr-apps/guldplaneten/`), and it must look and feel a clear step above it.

### 0.1 Owner's direction (24 November 2026, binding)

> Move away from game/toy look and controls, to realism and immersion. The view through the windows, the view of
> the Moon and walking on the Moon should be a step up from the child's game.

Consequences that apply everywhere:

- **True scale.** Real radii, real distances, real hardware dimensions. Guldplaneten scaled planets down so the
  horizon would sit in its windscreen; we do not.
- **Real proportions and materials.** The spacecraft are modelled from published drawings and photographs, not
  invented.
- **Diegetic interface.** What you read or operate is something that existed: the panel, the DSKY, the mission
  clock, the cuff checklist on your wrist (§8.2). No floating menus in the experience itself. The start page (a
  normal web page before entering VR) is the only out-of-world UI.
- **Light as it really is.** A low Sun, no air, hard shadows, regolith that brightens around your own shadow.
- **Sound as it really is.** Inside the cabin: radio, fans, pumps, the rocket through the structure. On the surface:
  your suit and the radio, nothing from outside.

---

## 1. Decisions (owner, 24 November 2026)

| Topic | Decision |
|---|---|
| Title and folder | **Journey to the Moon**, `vr-apps/moon/` in BrokildApps, a "Test" card on the Brokild VR page while in development |
| Mission | Apollo 17-style J mission to the **Taurus-Littrow valley** (later, larger LM; Lunar Roving Vehicle) |
| Launch | **By day.** Not historical (Apollo 17 was the only night launch); chosen for the view. See §2.2 for how the timeline absorbs it |
| Launch windows | **Historical**: the boost protective cover blinds the CM windows except one small window; the windows clear when the escape tower is jettisoned |
| Landing | **Autopilot with optional takeover** for the final phase (P66), as every Apollo commander did. Doing nothing lands safely |
| NASA material | May be downloaded and used: public-domain data, imagery, reference models, mission photos. Sources listed in the README. **No NASA insignia** (meatball, worm) |
| Language | **All English**: radio, panels, start page, README for players. Code comments English; this file English |
| Moving on the surface | Room-scale walking **plus stick locomotion; teleport as an option**. Comfort: vignette, snap turn 30°/15° or smooth, possibly one comfort slider that sets them together |
| Stars | A setting; **faint stars by default**; "realistic (none in daylight)" and "full" available |
| Pacing | **Time acceleration** (×1 to ×10 000) with a mission clock, plus **chapter jumps** from the start page and the cuff checklist |
| Ending | Version 1 ends with **free time on the surface**. LM liftoff, rendezvous and the trip home are a later stage |
| Rover | **Parked** beside the LM as scenery; driving it is a later stage |

### 1.1 Proposed, not yet confirmed

- **Crew names.** Roles only (Commander, Command Module Pilot, Lunar Module Pilot, CAPCOM, Launch Control), no real
  astronauts' names attached to lines they never said. The player is the Commander. If the owner later supplies
  actual NASA mission audio (public domain), real names come with it naturally.
- **Mission name.** The radio says "Apollo" with a fictional flight number or none; the hardware is J-mission
  hardware. No mission patch, or an original one.

---

## 2. The journey

### 2.1 Chapters

GET = ground elapsed time (mission clock). Times are the historical Apollo 17 values where known, marked ≈ where
not yet checked; stage 1 pins them against the *Apollo 17 Mission Report* and the *Apollo Flight Journal*.

| # | Chapter | GET (≈) | Real time in VR | You are | What happens |
|---|---|---|---|---|---|
| 1 | The pad | −00:05:00 → 0 | ≥ 3.5 min | in the White Room, then lying in the left couch | Walk the last metres of the access arm into the White Room, climb through the hatch, lie down. Radio checks, Launch Control's count, the hatch closed, the arm swings away (felt and heard), T−8.9 s ignition sequence, holddown release |
| 2 | Ascent | 0 → 00:11:50 | ~12 min, ×2/×4 allowed after the tower jettison | strapped in | Liftoff, tower clear, roll and pitch program, max Q, S-IC cutoff (the jolt), S-II ignition, **escape tower jettison: the windows clear**, the sky goes black, S-IVB to orbit. Thin blue limb |
| 3 | Earth orbit | 00:12 → ≈03:12 | free, time warp | weightless in the CM | One and a half orbits; sunrise and sunset on the limb; the night side; TLI checklist |
| 4 | Translunar injection | ≈03:12 → 03:18 | ~6 min (warp allowed) | strapped in | S-IVB relight, Earth visibly shrinking during the burn |
| 5 | Transposition and docking | ≈03:40 → 04:30 | ~5 min condensed | at the window | The CSM separates, turns round, the SLA panels fall away, the LM is revealed on the S-IVB, docking, extraction |
| 6 | The Blue Marble | ≈05:00 | free | at the window | The whole Earth fits in the window for the first time (see §2.2 for which face) |
| 7 | Coast | → ≈86:00 | time warp | weightless, free to float in the CM | Earth recedes, the Moon grows. Midcourse corrections as short events. Passive thermal control roll ("barbecue") makes Sun, Earth and Moon wheel past the windows |
| 8 | Lunar orbit | ≈86:14 → ≈110:00 | time warp | at the window | Behind the Moon (radio silence), LOI burn, Earthrise, the descent orbit; the Moon at full quality from 110 km and from the 15 km low point |
| 9 | Into the LM | | ~3 min | crawling | Hand over hand through the docking tunnel; the LM cabin; standing at the left station with restraints; undocking, the CSM drifting away |
| 10 | Descent | PDI → landing ≈ 12 min | real time, ×2 offered before high gate | standing, flying or watching | Braking phase windows up (Earth and black sky), pitch-over at high gate: **the valley swings into view** between the massifs. Approach phase with the landing point designator, P66 takeover offered, dust, contact light, engine stop |
| 11 | On the surface | after landing | free | EVA suit | Post-landing condensed, hatch, porch, ladder, the last drop to the footpad, first step. Free walk around the LM, the rover, the flag, out to the edge of the play area |

Chapters can be started from the start page and from the cuff checklist. Starting mid-mission sets the vehicle
state by script (no physics history needed).

### 2.2 Day launch, the timeline, and the Earth's face

- The landing keeps the historical Sun: **elevation 13.3°, azimuth 95.5°** at the site (Sun low in the east, behind
  the approaching LM; its shadow on the ground is the altitude cue the crews relied on).
- So the landing time stays historical and **the launch moves to daylight** with a correspondingly longer coast.
  This has precedent: Apollo 17's own 2 h 40 min launch delay was absorbed by a modified trajectory that still
  arrived at the Moon on schedule. Proposed: launch ≈ 12 h earlier (early afternoon local time, 6 December 1972).
- Consequence, stated honestly: the famous *Blue Marble* view (Africa, Arabia, Antarctica) was a product of the
  real launch time. With a day launch the Earth turns a different face to the window at that moment. We show the
  physically correct face for our timeline, not the photograph.

### 2.3 The pad, the cover and what you see (chapter 1–2)

- Start in the White Room at the end of the crew access arm, about 98 m above the pad. The arm is enclosed, so the
  outside view is through its windows and the open end: the upper Saturn V, the coast, the sea. A narrow view keeps
  the ground-rendering problem small.
- In the CM you lie on your back in the left couch. In VR the player sits upright in a real chair; the cabin is
  oriented so the main display console is in front of and above the player, as it was in front of the crew's
  faces. The couch is drawn reclined around the player's body, legs up.
- **The boost protective cover** covers the CM and its windows during ascent. It had one window of about 20 cm.
  Sources differ on whether it sat over the hatch window or the Commander's forward window; stage 1 decides from the
  Apollo Operations Handbook drawings. Through it: sky, the tower moving down past it at liftoff, steam and smoke,
  then a blue sky darkening.
- **Tower jettison** (≈ T+3 min): a bang, the cover pulled away, and all five windows open onto a sky that is already
  deep blue to black, with the horizon below. This is the reveal the owner chose.
- After S-IVB insertion the view is Earth from about 170 km: the curvature, the thin atmosphere, clouds, the
  terminator (§5.2).

### 2.4 Shaking and noise without making people ill

- **The view is never shaken.** The head stays where the player's head is. Shaking the camera against a still
  inner ear is the fastest way to nausea. What shakes is the cabin around you, at small amplitude (millimetres)
  and high frequency (≥ 8 Hz), plus the couch and loose cables.
- **Controller haptics** carry most of the feeling: both controllers rumble with the rocket, with the S-IC cutoff
  jolt as a sharp pulse.
- **Sound** carries the rest: low-frequency rumble through the structure (synthesised), the crackle of the F-1s
  through the hull, the hiss of the cabin fans, the pumps. The cutoff silence after S-IC is a beat of its own.
- Staging accelerations are shown by things in the cabin (checklist strings, the cuff checklist swinging), never
  by moving the player.
- Comfort setting reduces all of it.

---

## 3. Spaces and scale

| Space | Player posture | Size | Notes |
|---|---|---|---|
| Access arm and White Room | standing, walking | a few m | Enclosed; real handrails |
| Command Module | seated (couch), later floating | ~6 m³ habitable | Three couches; the player in the left one. In coast the couch can be "left": floating with hand-over-hand movement on handholds |
| Docking tunnel | crawling, hand over hand | ~0.8 m diameter, ~1 m long | Grab-and-pull locomotion only, no stick (natural and comfortable) |
| LM cabin | standing at the left station | ~4.5 m³ | The real crew stood. Restraint cables at the waist. Triangular forward windows looking down-forward |
| LM exterior and surface | standing, walking | the play area plus stick | High detail to ~300 m from the LM, decreasing to the horizon and the massifs |

- **One rig, metres, Y up locally.** The world moves around the rig for orbital scales (floating origin): the
  spacecraft is always at the origin, Earth and Moon are placed relative to it in double precision on the CPU and
  sent to the GPU as small numbers.
- **Seated vs standing.** Chapters 1–8 assume seated, 9–11 standing. A "recenter" action on the cuff checklist and
  on the controller's menu button; the start page asks whether the player is seated or standing for the standing
  chapters (room-scale floor vs seated height offset).

---

## 4. Rendering architecture

- **three.js r170, vendored** (as the other VR apps), plain ES modules, no build step for the app. Plus
  `KTX2Loader` with the Basis transcoder, `GLTFLoader` with `meshopt` decoding.
- **Offline asset pipeline** in `vr-apps/moon/tools/` (Node scripts, Blender Python scripts, a PowerShell TTS
  script). Raw source data (gigabytes) is downloaded to a cache **outside Dropbox and outside the repository**
  (`%LOCALAPPDATA%\moon-data`); only the processed, compressed results go into `vr-apps/moon/assets/`.
- **Compressed textures everywhere** (KTX2: UASTC for normal maps and the Moon's colour, ETC1S for big albedo).
- **Per-chapter loading.** The launch chapters never load the Moon tiles; the surface chapter never loads the
  Saturn V.
- **Quest 3 settings:** 72 Hz default (90 Hz option), fixed foveation on, framebuffer scale 1.0–1.2 (the panels need
  sharpness), a frame-rate guard that lowers the scale before anything else. Stage 0 checks whether r170's
  multiview path works in the Quest browser; if it does, it roughly halves CPU draw cost.
- **No per-pixel procedural terrain functions** in VR. Planet Designer crashed a real Quest 3 doing that. Everything
  heavy is baked into textures, offline or progressively at load.

### 4.1 Performance budget (Quest 3, both eyes, 72 Hz)

| Item | Budget |
|---|---|
| Draw calls | ≤ 150 (instancing for switches, rocks, rivets) |
| Triangles in view | ≤ 600 k |
| Texture memory | ≤ 700 MB resident (compressed) |
| Download per chapter | ≤ 60 MB; total ≤ 200 MB in the repo |
| Fragment cost | One texture-lookup-heavy shader on the big surfaces; no loops over noise octaves |

---

## 5. Earth

### 5.1 Sources

- **NASA Blue Marble Next Generation** (public domain): monthly true-colour mosaic (December), 8k for orbit views
  with higher-resolution tiles for the Florida region seen during ascent.
- **NASA Black Marble** (night lights) for the night side, dimmed to 1972 levels (far fewer lights than today:
  a global dimming factor, and the brightest modern clusters reduced more).
- **Clouds:** a public-domain global cloud composite, as a separate layer with its own shadow on the ground.
- **The Cape and the ascent ground track:** Landsat (public domain) for the region seen from 10–100 km; the White
  Room view uses a handcrafted near field (pad, the other tower, the coast) over aerial imagery.

### 5.2 Atmosphere

- From the pad to orbit: the sky colour by single scattering along the view ray (Rayleigh per channel, Mie haze),
  as a function of altitude and Sun angle. **Reuse Planet Designer's scattering model** (`scene/planet.js`, the
  "Sunlight through the air" and "The atmosphere" shaders) at true Earth scale, baked into small look-up tables per
  chapter instead of evaluated per pixel per frame.
- From orbit: the limb as a thin bright blue band with the black sky above, the terminator band reddened. Guldplaneten's
  *limb proxy* technique (a sphere at fixed distance with the true angular size, `LIMBS`/`setLimb` in
  `guldplaneten/index.html`) carries over, but with true radii.
- From cislunar space: Earth as a small disc with its atmosphere rim, clouds, specular glint on the oceans,
  night lights on the dark side; the sizes follow the real distance.

---

## 6. The Moon

The hardest part, and the one the owner asked for extra care with.

### 6.1 How much detail the eye can see

Quest 3 resolves about 25 pixels per degree. From the 110 km lunar orbit, looking straight down, one pixel covers
about 75 m; at the 15 km low point of the descent orbit, about 10 m; on the surface, centimetres. So the Moon needs
**different data at every scale**, cross-faded so no seam is visible.

### 6.2 Data sources (all NASA / USGS, public domain)

| Scale | Data | Resolution | Use |
|---|---|---|---|
| Global | **CGI Moon Kit** colour (LROC WAC based, `lroc_color_16bit_srgb`, up to 16k) and LOLA displacement (4, 16, 64 px/degree) | ~470 m (64 px/°) height; ~650 m colour at 16k | The whole Moon from cislunar space and from orbit |
| Approach corridor | LROC WAC GLD100 elevation and the WAC global morphologic mosaic, cut to the last ~1200 km of ground track before landing | ~100 m | Lunar orbit and the braking phase |
| The valley | **LROC NAC DTM of Taurus-Littrow**: 5 m/px over 47 × 50 km | 5 m | The massifs, the valley floor, the approach |
| The traverse area | LROC NAC DTM 2 m/px mosaic, NAC orthophotos (0.5–0.6 m/px) | 2 m height, 0.5 m albedo | The landing site and the walkable area |
| Below 0.5 m | Generated: small craters with the real size–frequency distribution, rocks and boulders with the real size distribution, regolith micro-relief | cm | Everything within ~50 m of the player |

The NAC orthophotos contain the shadows of the Sun they were taken under. The albedo is recovered by dividing out
the shading computed from the DTM for that image's Sun (photometric normalisation), or by picking images taken
near local noon. Stage 0 decides which.

The real site today shows the Apollo 17 descent stage, the rover and the tracks at sub-metre scale in the NAC
images; at the scale we use they are below a pixel or are removed by hand.

### 6.3 Geometry

- **Global:** a cube-sphere with a quadtree of chunks (each chunk one draw call), heights from the displacement
  map, skirts to hide cracks. Chunks split by screen-space error, budgeted for two eyes.
- **Corridor and valley:** the same quadtree, fed from the higher-resolution tiles where they exist. The data is
  pre-cut into tiles by `tools/` (KTX2 colour, 16-bit height as PNG or KTX2 R16).
- **Walkable area:** a dedicated mesh around the LM (~600 × 600 m) at 0.5 m vertex spacing near the LM, decreasing
  outwards, with the generated small craters stamped into the heights offline. Rocks as instanced meshes (a library
  of ~12 scanned-looking rock shapes made in Blender, with LODs), placed by the size distribution and by the DTM
  (more on crater rims and slopes, the North Massif boulder tracks where the data shows them).
- **Collision and walking** use the same heights on the CPU (one function, as Guldplaneten's "the map and the
  ground are one function").

### 6.4 Light and shading

What makes the Moon read as the Moon rather than grey plaster:

1. **No limb darkening.** The full Moon is as bright at its edge as at its centre. Lambert shading is wrong. Use the
   **Lommel–Seeliger** law (with a small Lambert share) for the reflectance.
2. **The opposition surge.** The regolith brightens sharply towards the direction exactly opposite the Sun (around
   your own shadow on the surface, around the LM's shadow seen from above). A Hapke-style opposition term, a few
   lines of shader.
3. **Hard, long shadows** at 13° Sun, black where nothing scatters, but **not pure black near sunlit slopes**: the
   regolith lights the shadows with a faint, warm-grey bounce (≈ 10 % albedo). One bounce term from the sunlit
   ground, baked.
4. **Cast shadows without per-frame shadow mapping of the terrain.** The Sun hardly moves during the mission
   (≈ 0.5° per hour). So:
   - For the terrain, bake a **horizon map**: for each texel, the elevation angle of the terrain horizon in the
     direction of the Sun's azimuth. The shader compares it with the Sun's current elevation: correct cast shadows
     and soft penumbrae for any time in the mission, from one texture channel. Computed offline from the DTMs and
     the global LOLA heights (the massifs' shadows on the valley floor).
   - For the LM, the rover, rocks and the player: a conventional shadow map, but only near the player (~50 m),
     where it is needed.
5. **Exposure.** The sunlit surface sets the exposure; looking into the LM's shadow or out at the black sky slowly
   opens it up (eye adaptation over a few seconds). With the stars setting on "realistic", stars appear only when
   the exposure has opened far enough.
6. **Earthshine** lights the night side seen from lunar orbit, faintly blue-grey.

### 6.5 The surface close up

- **Regolith shader:** a tiling micro-relief normal map (fine granular soil, the "fairy-castle" texture), detail
  albedo variation, and the opposition surge. No noise loops: a few texture reads.
- **Footprints:** the player's boots press prints into the soil as they walk. Prints are a decal texture with the
  Apollo overshoe tread pattern (the characteristic ribbed sole), written into a local displacement/normal buffer
  around the LM and kept for the visit. The descent engine's scoured area around the LM is smoother and brighter.
- **The rover's tracks** from where it was driven off (it is parked: a short track from the LM).
- **Dust** kicked by the player: low arcs that fall in vacuum ballistic trajectories (no billowing), as a small
  particle system.

---

## 7. The spacecraft

### 7.1 Lunar Module (J-mission, extended descent stage)

The hero object: seen from inside during descent and walked around on the surface.

- **Built in Blender by Python script** (`tools/blender/lm.py`) from published dimensions and drawings
  (descent stage ≈ 4.2 m across the octagon, ≈ 9.4 m across the footpads, ≈ 7.0 m high), cross-checked against
  NASA 3D Resources models and photographs, exported to glTF with KTX2 textures and meshopt.
- **Materials are the whole look:**
  - Descent stage: the amber-gold and the black aluminised Kapton blankets, **crinkled**, with seams, tape and
    tie-downs. A generated crinkle normal map with large-scale variation so it never looks tiled; strong anisotropic
    specular, the gold tint in the reflections.
  - Landing gear: struts wrapped in gold and black foil, the footpads with their foil, the probes on three legs.
  - Ascent stage: the faceted cabin in grey-black anodised panels and black thermal blankets, the RCS quads with
    their plume deflectors, the rendezvous radar dish, the antennas, the docking target, the forward hatch and porch,
    the ladder on the forward leg.
  - Decals: "UNITED STATES" and the flag, as on the real LMs. No NASA insignia.
- **Baked ambient occlusion** and cavity in the textures; real-time sunlight and one shadow map.
- **Inside:** the two stations, the panels (same approach as §7.2), the triangular windows with their reticle (the
  landing point designator scale), the restraint cables, the hatch.
- Simplified where the eye cannot tell: the interior of the descent stage bays, wiring behind panels.

### 7.2 Command and Service Module

- **Exterior** (seen at docking from inside and at undocking from the LM): the conical CM with its reflective
  Mylar-tape finish, the SM with radiator panels and the high-gain antenna, the SPS engine bell. Same pipeline.
- **Interior:** the main display console is several hundred switches, gauges and the DSKY. A panel that is a flat
  photo looks fake in VR because it has no depth; a fully modelled panel is too heavy. Proposed: the panel layout
  redrawn as a texture from the Apollo Operations Handbook panel drawings (labels sharp, generated by script), with
  every toggle switch, guard and rotary knob as **instanced 3D geometry** on top (a few hundred instances, one draw
  call per type), gauges with live needles, and a working DSKY showing real programs, verbs and nouns
  (P11 at liftoff, P15 for TLI, P63–P66 in the LM).
- Only switches with a role in the story operate. The rest are real objects that do nothing when touched (they click).

### 7.3 Saturn V and the pad

- Seen from the White Room (upper stages and the arm), through the cover window during ascent (the tower, smoke) and
  at staging (the interstage falling away, seen later through the windows when the S-IVB is separated). A medium-
  detail model.
- **Smoke and steam at liftoff:** lit billowing clouds as soft particles with a flipbook of pre-rendered volumetric
  puffs (rendered offline in Blender, with normal maps so they light correctly). True volumetric smoke is not
  affordable on a Quest and would not convince at the frame rate we could afford.
- **The F-1 plume** seen from above at staging: bright core and dark fuel-rich exhaust sheath; the S-II and S-IVB
  plumes are nearly invisible in vacuum (hydrogen), as they were.

### 7.4 The rover, the flag

- The LRV parked beside the LM, modelled from drawings, with its wire-mesh wheels, the fenders (one famously
  repaired with maps and tape on Apollo 17), the high-gain antenna, the TV camera. Same pipeline as the LM.
- The flag on its telescoping crossbar, unmoving.

---

## 8. Interaction and comfort

### 8.1 Hands

- Gloved hands around the controllers (Portalkniven's `hands.js` approach: the WebXR generic hand model posed by our
  own kinematics), with suit gloves: intravehicular gloves in the cabins, EVA gloves with the blue rubber
  fingertips outside. Hand tracking where the Quest offers it.
- **Grab** (grip) holds handrails and handholds, the ladder rungs, the tunnel. **Press** (trigger with the index
  finger near a switch) flips switches. No laser pointers.

### 8.2 The cuff checklist (the only menu inside the experience)

Apollo crews wore a small spiral-bound checklist on the left wrist. Ours is the same object: turn your left wrist
to read it, flip pages with the right hand. It holds the mission clock, **time acceleration** (×1, ×10, ×100,
×1000, ×10 000, with automatic return to ×1 before every event), the chapter list, comfort settings and the stars
setting. It looks like paper and ink, not a screen.

### 8.3 Landing controls (chapter 10)

- The autopilot flies P63 (braking) and P64 (approach). During P64 the player may **redesignate the landing point**
  with the right stick, reading the result against the window's LPD scale as the real Commander did.
- At any time below ≈ 150 m the player may **take over** (P66): the right stick is the attitude hand controller
  (tilting the LM to move over the ground), clicks on the left stick change the descent rate in steps of 1 ft/s,
  as the real rate-of-descent switch did. The LMP voice calls altitude, rate, forward speed and fuel ("60 seconds",
  "30 seconds").
- **Physical hand controllers optional:** grab the modelled hand controller in the cabin and tilt it with your hand.
  More immersive, less precise; a setting.
- **Failure:** a player who never takes over always lands safely. Once the player has taken over, the autopilot does
  not silently save them: at a contact speed above the landing gear's limit the view fades and the chapter restarts
  at high gate. A button on the hand controller hands control back to the computer at any time. (The real
  alternative, an abort-stage burn back to orbit, belongs to the later liftoff stage.)
- **Assist** setting: "Standard" (as above) and "Steady" (wind-free, limits the tilt rate) for first-timers.
- **Dust** from ≈ 30 m: the plume scours the surface and sheets of dust race outwards along the ground, hiding the
  surface texture (radial streak shader on the terrain plus a few low, fast sheets); the LM's shadow growing towards
  the LM is the last altitude cue. Contact light, engine stop, silence.

### 8.4 Moving on the surface

- **Room-scale** walking as the base.
- **Stick locomotion** (left stick) with a **slow lunar gait**: a gentle, damped rise and fall at the 1/6 g bounce
  rhythm, amplitude adjustable to zero.
- **Teleport** as an option (point at the ground, release).
- **Turning:** snap 30°, snap 15°, or smooth.
- **Vignette:** shown during stick movement and turning. Drawn as the **inside edge of the helmet**, so it belongs in
  the world.
- **Comfort slider** on the start page and the cuff checklist: one control that sets vignette strength, turn mode,
  gait amplitude and the cabin shaking together; individual settings below it for those who want them.
- **The gold visor:** lower it with a hand gesture at the helmet; it tints the world gold and dims it, as the real
  sun visor did.
- **The play area:** a few hundred metres around the LM. At the edge, the CAPCOM voice reminds you of your walk-back
  limit; you are not stopped by a wall.

### 8.5 Safety

- The Quest guardian stays authoritative. The experience never asks the player to walk while seated chapters run.
- Stick movement is off during standing chapters if the player chose "seated" on the start page.

---

## 9. Sound

- **Voices for now: Windows TTS, pre-rendered** (`tools/tts.ps1` reads the script file, one WAV per line, a
  different installed voice per speaker, converted to Opus/OGG). Not live browser speech: whether the Quest
  browser's speech synthesis works, and with which voices, is uncertain, and pre-rendered files let the owner's
  own recordings drop in later file for file.
- **The script** (`assets/script/mission.json`): one entry per line with GET, speaker, text, and the event it
  belongs to. Lines are original, in the style of Apollo air-to-ground procedure, not quotes attributed to real
  people (§1.1).
- **The radio** is processed live in Web Audio, so it applies to TTS and recordings alike: band-pass (≈ 300–3000 Hz),
  mild distortion, a noise floor rising with distance to Earth, the **Quindar tones** (2525 Hz intro, 2475 Hz outro)
  on every CAPCOM transmission, and the **signal delay** growing to ≈ 2.6 s round trip at the Moon (Houston answers
  late, as it did).
- **Synthesised:** the rocket rumble and crackle through the structure, the staging thumps, the cabin fans, the
  glycol pumps, the RCS thruster bangs (heard through the hull, loud in the LM), the descent engine's roar through
  the structure, the suit fan and breathing on the surface, the boots felt as thumps through the suit.
- **No outside sound on the Moon.** What you hear is the suit and the radio.
- Quest audio budget as learned in Portalkniven: few simultaneous HRTF sources, short reverbs, free sounds when done.

---

## 10. Trajectory and physics

- **Ephemeris:** Earth, Moon and Sun positions for December 1972 from a compact analytic theory (truncated lunar
  theory, low-precision solar position); accurate to well under a degree, which is what the views need.
- **The spacecraft's path:** numerically integrated in the Earth–Moon–Sun field (simple RK4 with adaptive step;
  ×10 000 warp is a few hundred steps per frame at most). The TLI is solved once offline (`tools/`) to hit the
  historical lunar orbit with the day-launch departure, and stored as initial conditions. Midcourse corrections are
  scripted Δv events.
- **Ascent:** the Saturn V's trajectory (altitude, velocity, pitch versus time) from published flight data as a
  table, not simulated; the vehicle follows it.
- **Lunar orbit and descent:** two-body around the Moon; the powered descent follows the Apollo guidance's
  polynomial targets for P63/P64 (simplified), with the LM's mass, thrust (throttle limits as on the real descent
  engine) and attitude dynamics; P66 holds the commanded descent rate while the player sets attitude.
- **Surface:** walking on the height function; 1/6 g; no physics engine.

---

## 11. Data sources and licences

All material below is from US government agencies (NASA, USGS) and is in the public domain unless the stage that
adds it finds otherwise; each item is listed with its URL in `vr-apps/moon/README.md` when added. **NASA insignia
(the "meatball" and "worm" logos) are not public domain in the same way** (their use is regulated) and are not used.

| Item | Source |
|---|---|
| Moon colour and elevation (global) | NASA SVS CGI Moon Kit (svs.gsfc.nasa.gov/4720) |
| Corridor elevation and mosaic | USGS Astrogeology: LROC WAC GLD100, WAC global morphologic mosaic |
| Taurus-Littrow terrain | LROC NAC DTM Apollo 17 (5 m and 2 m) and orthophotos (data.lroc.im-ldi.com) |
| Earth | NASA Blue Marble Next Generation, Black Marble, cloud composite |
| Florida from altitude | Landsat (USGS) |
| Spacecraft references | NASA 3D Resources models; Apollo Operations Handbooks; LM and CSM drawings and photographs (Apollo Lunar Surface Journal, Apollo Flight Journal) |
| Mission timeline | Apollo 17 Mission Report; Apollo Flight Journal; SP-4029 Apollo by the Numbers |
| Stars | Yale Bright Star Catalogue, 5th revised edition, from NASA HEASARC (heasarc.gsfc.nasa.gov, `heasarc_bsc5p`), added with the stars setting (25 November 2026) |
| Audio (optional, owner's choice) | NASA mission audio (public domain), only if the owner decides to use it |

---

## 12. Stages

Each stage ends in a pull request the owner reviews and tests in the headset. "Fable" marks stages where the
quality of visual and numerical judgement decides whether the result looks real; "Opus" marks well-trodden work.

| Stage | Content | Model | Done when |
|---|---|---|---|
| **0. Foundations and the Moon test** | Folder, vendored libraries, rig, flat preview and test hooks, frame-rate guard, KTX2 pipeline. Data downloader and tile cutter. A test chapter: the Moon from 110 km and from 15 km (global and corridor data, Lommel–Seeliger, opposition, horizon-map shadows) and the Taurus-Littrow valley from the surface (5 m and 2 m DTMs, generated detail, rock instances, placeholder LM box). Multiview checked | **Fable** | The owner has seen it in the Quest 3 at a stable 72 Hz and judged the Moon convincing |
| **1. Pad and ascent** | Access arm and White Room, CM interior (panel, DSKY, couches), hands, the script and TTS pipeline, radio processing, countdown, liftoff, smoke, shaking and haptics, staging, the cover and tower jettison, Earth atmosphere from pad to orbit | Opus | The 3.5 min pre-launch and the whole ascent play through; the owner has felt the launch in the headset |
| **2. Earth orbit to the coast** | Earth from orbit and from afar (clouds, night lights, glint), ephemeris and trajectory, TLI, transposition and docking (S-IVB, SLA panels, LM extraction), time warp, cuff checklist, chapter jumps, the coast with its thermal roll | Opus | One can go from orbit to the Moon's sphere of influence with warp, and docking reads as real |
| **3. Lunar orbit and the tunnel** | The Moon at full quality from orbit (built on stage 0), Earthrise, LOI and the far-side silence, the tunnel crawl, the LM cabin, undocking | **Fable** for the Moon views, Opus for the rest | The orbit views hold up at full warp and at ×1; the crawl is comfortable |
| **4. Descent and landing** | LM flight model and guidance (P63/P64/P66), LPD, takeover controls, callouts, dust, the LM shadow, contact, the seams between terrain scales during the descent, the valley swinging into view | **Fable** | A full descent by autopilot and by hand, without a visible seam between terrain scales, at 72 Hz |
| **5. The LM and the surface** | The hero LM model and materials (Blender), its interior, the hatch, porch and ladder, the rover and the flag, footprints, the gold visor, locomotion and comfort, the walkable area at full detail | **Fable** for the LM model, materials and surface; Opus for interactions and comfort | The owner has walked round the LM and judged it convincing up close |
| **6. Polish** | Sound pass, comfort pass, start page, the Brokild VR card and site sync, README with sources, performance pass across all chapters | Opus | Live on the Brokild VR page |
| Later | LM liftoff and rendezvous; the trip home and re-entry; driving the rover; the owner's own voice recordings | | |

Opus can do all of it; Fable earns its cost in stages 0, 3 (Moon), 4 and 5 (LM, surface), where an approach that
looks fine in a flat screenshot can still fail in the headset and costs several rounds to recover.

### 12.1 What the owner can supply

- His own voice recordings for the script, when ready (the file layout of §9 makes this a drop-in).
- If he has them: photographs or drawings he wants followed (as with the ship in Portalkniven, his references are
  the brief).
- His headset verdicts, after each stage (frame rate, comfort, realism, sound).

---

### 12.2 Stage 0 as built (24 November 2026)

Built and tested in the flat preview and in an emulated Quest 3; **not yet in a real headset**. See
`vr-apps/moon/README.md` for how it works. What stage 0 settled, and where it departs from the plan above:

- **Nested fixed levels instead of a quadtree** (§6.3). Seven lat/lon-aligned levels centred on the site
  (whole Moon, ±12°, ±4°, ±22 km, ±5 km, ±1 km, ±150 m), each one mesh and one map. Simpler and cheaper than
  a general quadtree, and right for an experience with one landing site. The orbit views away from the site
  (chapter 8, behind the Moon) will see only the 1.4 km whole-Moon level: stage 3 must add levels along the orbit
  track or accept that.
- **The intermediate data is SLDEM2015 (59 m)**, not WAC GLD100: it is a height model, and at a 13° Sun the relief
  carries the picture.
- **Albedo comes from the CGI Moon Kit colour map only** (about 400 m). The NAC orthophotos (0.5 m, 3.3 GB) are not
  used yet: they have the Sun's shadows in them and need photometric normalisation. On the surface the albedo is
  therefore uniform except for generated fresh-crater halos. Candidate for stage 5.
- **Baked horizon maps work** (§6.4): cast shadows for any Sun height from one texture channel, including the rocks'
  and the stand-in LM's shadows on the finest level. 8-bit normals need exact zero and dithering: one step is a
  fifth of the brightness next to the terminator.
- **Two depth passes** when standing on the surface (distant terrain, clear depth, near terrain), with the XR
  projection matrices patched per pass. Works in the emulator.
- **Multiview is not available**: three.js r170 has no OCULUS_multiview path. Not pursued.
- **The frame-rate guard can only strengthen foveation**; three.js cannot change XR resolution mid-session.
  Resolution and 72/90 Hz are chosen on the start page.
- **Tools are Python** (numpy, scipy, tifffile), not Node: the raster work needs them. KTX2 encoding uses the
  WebAssembly Basis encoder from Node, because the KTX-Software installer needs administrator rights here.
- **Cost, emulator counts per eye:** surface about 115 draw calls and 385k triangles; orbit about 130 and 250k.
  Over the §4.1 triangle budget on paper; whether the Quest 3 holds 72 Hz is the first thing to learn in the headset.
- **Size:** the Moon chapter is about 100 MB of KTX2, over the 60 MB per chapter of §4.1. If the headset shows the
  finest levels can be 2048², that halves it.
- **Stand-ins:** the LM, the Earth (NASA's Blue Marble server was unreachable on the day), no stars.

Added after the owner's first headset test (frame rate and realism judged great, also at high resolution):
bootprints, steps and fan heard inside the suit, teleport, rocks standing on the drawn ground (PR #107); and
**the whole valley walkable** (±4.8 km): the detailed ground is generated round the walker in a Worker, as detail
on top of the baked levels, a pure function of position (see the app's README, "The ground round the walker").
Stage 4 (descent) and stage 5 (surface) build on this: the landing can come down anywhere in the valley, and the
moonwalk is not tied to 150 m round the lander.

### 12.3 Stage 1, part 1 as built (24 November 2026)

The launch from the couch (`vr-apps/moon/launch.html`), T−3:30 to orbit. Not in it yet: the White Room walk-in
(part 2), Earth orbit and beyond (stage 2). Departures from §2–§9: one chapter page per chapter rather than one
page for all; the crew are present (suits, visors down) rather than voices only; the clouds are generated because
NASA's cloud composite is no longer published. Weak points the owner should judge: the clouds and the open ocean
from orbit (candidates for a Fable pass, or real cloud imagery), and the cabin walls, which are bare.

### 12.4 Stage 2 as built (25 November 2026)

Chapter 2 (`vr-apps/moon/orbit.html`), Earth orbit to the Moon's sphere of influence; the README describes it.
Departures from §10: the coast is two-body Kepler round the Earth with the Moon on a circle placed to meet it, not
an ephemeris with the Moon's pull (honest enough to the Moon's distance; chapter 3 needs the patched conic or a
proper integration); the Sun is fixed. Not built from the stage's list: the cuff checklist (A/X, Y and B do the
work), night lights. Found on the way and fixed in chapter 1 as well: the Command Module's hull and the boost
cover were wound inside out (from the front you saw through the CM). Weak points the owner should judge: how
docking reads from the couch (the rendezvous windows look forward along the nose, so one must lean up to them),
and the coast's long stretches at high warp.

### 12.5 Stage 3, part 1 as built (25 November 2026)

Chapter 3 (`vr-apps/moon/lunar.html`), lunar space to the first low pass; the README describes it. Built on Opus,
not Fable: the Moon views reuse stage 0's renderer unchanged, so the part Fable was reserved for already existed.
Departures from §10: stage 0's site frame serves as the inertial frame (the Moon's rotation, 0.55° an hour, left
out); no libration. Comfort rule added for all chapters: the attitude as seen never turns faster than 1.5° a second.
Weak points the owner should judge: how much of the near side lies in night at this time of the lunar day (set by
stage 0's landing Sun, so the approach shows a crescent and the first passes over the site are near the
terminator), the Earth's size and brightness, and whether the side window is enough or the hatch window should face
the Moon. Part 2: the crawl through the tunnel, the LM cabin and undocking.

### 12.6 Stage 3, part 2 as built (25 November 2026)

Chapter 4 (`vr-apps/moon/lm.html`), design chapter 9; the README describes it. Locomotion through the tunnel is
grab-and-pull (the hand stays where it took hold), with an automatic float and the stick as alternatives; the
change of attitude from lying in the couch to standing in the LM happens in a fade, never as a turn of the view.
The LM's cabin is primitive geometry with the CM's panel textures: stage 5 (Fable) should replace it together with
the LM's outside. Weak points the owner should judge: whether pulling yourself along feels right in the headset
(tested only with an emulated controller), the LM cabin's proportions at your own height, and how the
Command Module reads in formation through the small windows.

### 12.7 Stage 4 as built, on Opus (25 November 2026)

Chapter 5 (`vr-apps/moon/descent.html`), design chapter 10; the README describes it. This stage was marked for
Fable; it was built on Opus while the owner was away, to close the chain from the pad to the surface, and should
get a Fable pass. What was checked: the guided flight against Apollo 17's timeline (contact +1 s), the pitch-over
(60° to 25°), the view at braking, after the pitch-over, at low gate, at 30 m and on the ground (flat screenshots and
the emulator), a gentle and a hard landing by hand. What was not: seams between terrain levels in motion during the
descent (screenshots are stills), the frame rate in the headset with the ground and rocks on, and how flying by hand
feels. The LM's shadow is a draped silhouette, not a true shadow (stage 0's terrain shader casts none); the
landing point designator is not built. Departures from §10: no mass or throttle model (the guidance's
acceleration is the thrust), the windows made deeper than the cabin of chapter 4 first had them.

### 12.8 To check in the headset (written 25 November 2026)

Everything from chapter 2 on was built in one night and seen only on a flat screen and in an emulated Quest 3. In
the order of the journey:

1. **Frame rate** (the left wrist): chapter 3 at the low pass, chapter 5 below 2 km with the ground and rocks, the
   Moon page beside the new LM. If one drops, say which.
2. **Comfort**: in chapters 2 and 3 the spacecraft never turns faster than 1.5° a second as you see it (at high
   warp it holds still); in chapter 5 the pitch-over turns at 2.5° a second. Too much, too little?
3. **Chapter 2, docking**: the LM through the rendezvous window (raise your head to it), or Y for outside.
4. **Chapter 3, Earthrise** in the window beside you (left), at GET 89:25; the crescent's night side in earthshine
   on the approach; the low pass at 15 km.
5. **Chapter 4, the crawl**: grip and pull (does the direction feel right, the speed, the walls holding you?), or
   A to float; the fade into the LM and standing at your own height; the CSM backing away over the docking
   window, then in front through the triangular window.
6. **Chapter 5, the descent**: the windows to the sky while braking, the valley after the pitch-over (lean in to
   the window), the shadow running in, the dust; P66 by hand (A, right stick tilts, left stick flicks the rate);
   **seams between terrain levels while moving** (a Fable item).
7. **Stars**: is "Faint" visible on the Quest's screen, or too strong? (One number: `LEVELS` in `src/stars.js`.)
8. **The surface**: the LM you landed in, its long shadow, the walk.

### 12.9 The owner's first headset run of chapters 2-5, and what came of it (25 November 2026)

His notes, and what was done (PR "moon-crew-life"; tested in the flat preview and the emulated Quest 3 only):

- **The crew were statues that talk.** Now they live (`src/crew-life.js`): real-sized eyes behind openings in the
  scan's lids (set back so the skin covers them from the side, his second note), saccades, blinks, the lids
  following the eyes, eye contact (both eyes converge on you); the head turns at the neck, a little towards whom
  they speak to; the jaw opens with the loudness of their own voice; jointed arms that rest, reach and gesture.
  Your hand on one of them stops at his suit, turns red, and he answers (16 lines). 50 lines of small talk, now and
  then (not authentic, his wish; `tools/script/crew.json`, `src/chatter.js`).
- **The DSKY and the event timer sat on switches.** The panel keeps their places clear. And the panels were
  redrawn in the style of the real ones (his photographs): CM light blue-grey, LM darker; plates with screws, white
  group lines with names, chrome switch rings, guards, black instruments with white scales, talkbacks. Made up, not
  the real layout switch by switch.
- **The hands swapped sides** after the headset was off and on: they now follow each controller by its handedness,
  read from the XR frame every frame (`makeControllers` in `src/hands.js`).
- **The index finger pointed 15-20 degrees low**: the hand is tipped up 17 degrees, and it is a setting ("Hand angle",
  0-32) to match in the headset (no documented offset for the Quest 3 in WebXR). Then the same for Portalkniven.
- **The floating things**: taken with the grip, carried, let go with the hand's speed and spin; a real pen.
- **The status panel spoiled being there**: hidden; a left stick press shows it (redone: phase, what comes next,
  figures, buttons), again the settings, a third time away. A faster, B slower (his wish: one press back, not round
  through the fastest), X the cheat window, Y outside (both latch).
- **Settings in the experience** (`src/settings.js`): fast forward, turning comfort, frame rate, foveation, the two
  volumes, your body, the hand angle. Resolution cannot change in a running WebXR session.
- **Fast forward did not work, without saying why.** `src/clock.js`, the same everywhere: by default it stops at events
  and radio lines and says why, A goes on past them; x10 at most through an event, the big steps for quiet stretches;
  or major events only; or free.
- **The left eye saw two Earths** from far out: the sky dome worked its directions from the middle of the head, not
  from each eye; now from the eye (`src/earth.js`).
- **The CM and LM did not dock**: the probe only touched. Now it retracts after capture and pulls them ring to ring
  before the latches fire; chapter 3 starts hard docked. Chapter 4 keeps the old spacing: the inside of the CM and
  its outside do not match, and hard docked the tunnel you crawl through would be 40 cm. To do: align them.
- **The hands tore into random shapes** at the start of chapter 3: the skinned hand was skinned in world coordinates
  in 32-bit floats, 66,000 km out; now relative to the hand (`src/hands.js`).

**His second run (same day)** and what came of it (PR "moon-round2"):
- B faster, A slower (hold A for real time); a small clock low in the view while fast (the hand faster with the
  speed, 1-4 for the power of ten).
- "It crashed" at the switch to the Moon's pull: that is chapter 2's end, where the clock stops and the way on was only
  on the panel (which he had not found: it is the left stick press; the flat menu button belongs to the browser).
  Now the end is said in front of you, a hint where the panel is comes on entering VR, and Continue
  (`src/progress.js`) picks up where you were after a real crash.
- Hand angle "nearly perfect" at 17. Thumbs were too long and pointed at each other: 85 % long, opposition 46 -> 15
  (they lie forward along the top of the controller); `tools/hands.html` to try values.
- The two crewmates were twins: the LMP now has his own profile (uShape in the face shader: longer nose, narrower
  lower face, stronger chin and brow), warmer skin, brown eyes.

**To check in the headset**, besides §12.8: the faces close up and from the side (eyes, lids, the jaw), whether eye
contact feels right or too much; the hand angle (set it to match, tell me the number); touching a crewman; taking
and throwing the pen; the panel (left stick press) and the settings with the stick; B faster and A slower, the small clock; fast forward through chapter 2; the panels'
new look; the docking from outside; chapter 3's start with your hands in view.

### 12.10 Stage 5, part 1: the Lunar Module itself (25 November 2026, Fable)

The owner chose the LM built in code over waiting for a model, "starting with the hatch". Built: `src/lm-model.js`
(see the README): legs on the axes with every rod joined, the ladder and the porch on the front leg, foil, the flag
and UNITED STATES, the ascent stage's parts; the forward hatch as a real opening inside with its door. It replaced
the stand-in everywhere (same frame, same top at 4.75 m, same pad soles). On the surface the ladder faces west,
away from the Sun, as on Apollo 17.
**Part 2, the egress, built the same day** (`src/egress.js`, `index.html?egress`; see the README): cabin, hatch,
porch, ladder, the drop to the pad, the first step, then the free walk. Open: voices for it (messages only now),
the Lunar Module Pilot following you out, EVA gloves and the gold visor, your hands snapping to the rungs, not
walking through the LM in the free walk. **To check in the headset:** the scale of the cabin and the hatch, the
blink and the turn when you set out, how pulling along the porch and down the ladder feels (speed, direction),
the drop, comfort on the ladder looking down. **Part 3:** the rover parked by the LM, the flag. Not built: the MESA, the rover stowed on the descent stage, the real quad doors.
**To check in the headset:** the LM from the surface (scale, the foil in the low Sun, the ladder and porch), from
outside in chapters 3-5 (Y), the docking in chapter 2 with the new model.

**His third run (chapters 4-5, same day)** and what came of it (same PR):
- The LM's window frames flickered, "a shadow that follows where I look": each frame box had a face lying exactly in
  the wall's plane (z-fighting, its pattern moving with the head). Frames, hatch frame and the docking window's
  reveal now start a centimetre inside the wall. **Never leave two faces in one plane.**
- The LM's panels were "at the knees": raised to just under the windows and leaned back 26 degrees towards the eyes.
  The side panels were tilted plates with their controls cut off: the panel drawing now lays its sub-panels out
  within each panel's own stretch (`sections`), and the side panels top consoles standing against the walls.
- No body in the LM: your own suit stands at the Commander's station (`setBody`, the "Your own body" setting).
- The engine bell was see-through from some angles (the stand-in's one-sided bell): two-sided in the new model.
- The rods under three footpads are real (the contact probes); they go at touchdown now.
- The DSKY is gone from the Command Module (it broke the panel for him); the LM keeps its one.
- **Chapters without leaving VR**: at a chapter's end a card: A continues, B takes a break; a title card at each
  start. The page changes while in VR and the next enters VR by itself on the Quest's 'sessiongranted' event
  (`autoEnter` in `src/progress.js`). Not testable in the emulator: **the first thing to check in the headset**.
  If it does not work there, you land on the next chapter's start page as before.

**After his first landing (same day, same PR):** the footpads hung in the air: the LM now settles on to all four
(`settleLM` in `src/lm-model.js`: it leans with the ground, pads 4 cm into the dust), at touchdown and on the surface
page. The outside camera could go under the ground: held half a metre above the terrain, every frame. Dust: besides
the sheets, grains thrown out in the last 8 m and at touchdown, each on its own arc in lunar gravity (no cloud: there
is no air). No exhaust plume, on purpose (nearly invisible in vacuum). The crew turn to whom they speak to first.
Chapter 4's start: a message after 10 s in the couch (and a card from the second time), the stick sets you off, and
the way to the tunnel rises over the instrument panel. Briefing: B or trigger forward, A back, Y leaves.

**Chapter 6 is a chapter of its own** (`surface.html`, 25 November 2026): the owner could not reach the climb-out on the
Moon page (its buttons were under the browser window's edge in the headset) and asked for a real chapter. Title
card, a start list (cabin or ground), its place kept for Continue, in the chain test and the site's tables. The Moon
page (`index.html`) stays as the hub and the three test views.

**After his first walk outside (25 November 2026):** the cabin was drawn in front of the LM near the hatch: its front
wall lay in the plane of the model's front face and its box poked through the hull. The cabin's walls are now drawn on
their inner side only where it stands inside the model (`makeLMCabin({ inwardOnly })`), the model's front face stands
2 cm clear, and the windows' deep frames are not drawn from outside. A long shadow lay at the landing spot before the
LM arrived: the terrain's baked shadows still held stage 0's stand-in LM (`tools/build.py`); taken out, L6 baked
again. In the LM your eyes are put at standing eye height (1.6 m), level with the other man's, whatever your own
height or posture (chapters 4-6; on the ground your own height returns). **Agreed next (Fable):** real EVA suits in
code (PLSS, chest unit, LEVA helmet with the gold visor, the NASA patch and flag: the owner wants them, for
history's sake), then the Lunar Module Pilot coming down and loping about, then the flag and the rover.

**The cabin over the LM, second round (same day):** inward-only walls were not the cause. The Quest does not keep the
depth buffer from one render call to the next (a PC does), so the cabin's pass, relying on the LM's depth from the
pass before, lay over the LM "like a lift cage". Now the cabin's pass draws the LM's outside into the depth buffer
only (colorWrite off) in the same call, after a clearDepth: nothing depends on an earlier pass. **Every pass on this
app starts with a fresh depth buffer; check multi-pass effects with a clearDepth before each pass on the PC.** The
hull's parts show no face towards the cabin inside them (`boxNo` in `src/lm-model.js`). The LM's side panels: the
second box that hid them is gone.

### 12.11 The surface suits, and the owner's first walk round the LM (25 November 2026, Fable)

- **The suits** (`src/eva-suit.js`): the A7LB with the PLSS, in code, jointed. The owner's corrections on the way,
  from the viewer and a training photograph: the arms bent the wrong way (a sign error), the helmet was too small
  (the LEVA is nearly as wide as the chest), and the whole suit was too slim ("a small spacecraft in its own
  right"). The NASA insignia and the flag are worn, by the owner's decision. In chapter 6 the Lunar Module Pilot
  wears one in the cabin, and you wear the Commander's, in the cabin and on the ground.
- **From the owner's headset run of chapter 6**, fixed in the same change:
  1. The hull was hidden by the cabin from three sides: the test for "outside" only knew the front. It is now
     "anywhere but in the cabin's box".
  2. The hands were black near the LM: their pass had no light at all (the lights hang on the LM's group, which
     that pass hid).
  3. Holes in the LM's shadow: the ground's bumps poked through a coarse drape, and the silhouette was a drawing.
     It is now the model as the Sun sees it, baked once, on a fine drape.
  4. The crewman is not seen through the windows from outside: the glass is dark and mirrors, as on the real LM in
     sunlight. Left so; he is seen through the open hatch.
  5. The ladder was two or three feet beyond the hands: it leans, and you do not. Your eyes' column is moved in.
- **Next**: the Lunar Module Pilot down the ladder and moving about (the lope), the flag, the rover.

### 12.12 The second man down (25 November 2026, Fable)

`src/lmp.js`: the Lunar Module Pilot follows you out and down, then lopes about in front of the LM, with his
shadow, prints and dust; you have your own shadow too, and the LM's shadow dims whoever stands in it. Motion is
procedural (poses eased towards targets), no clips. To judge in the headset: the lope's rhythm (0.85 s a hop, up to
1.3 m/s), whether the shadows cost frame rate (they are redrawn into small textures during the XR frame, as mirrors
are), and how he looks close up. The owner asked when the helmets go on: the journey is flown bare-headed (he chose to
keep the faces in the launch and the descent, against history), so chapter 6 now opens with a suiting-up beat (his
helmet, then yours), and your own helmet frames your view from then on. To judge in the headset: whether the
helmet's edge and the visor's amber are too much or too little, and whether the chin hides too much of your own
suit. Still to come: his voice, the flag, the rover.

### 12.13 The owner's verdict on the second man, and the plan to the finale (25 November 2026)

Headset: "looks great, frame rate is ok". Asked for and done next: a live reflection in the other astronaut's
visor, the LM and the astronaut made solid, and (noted as minor) his own shadow lifting its arms.

The owner's plan for the rest of the Moon, in order:
1. The flag, planted.
2. The rover, parked by the LM, then set up and driven.
3. A few missions, as on Apollo 17: set up the rover, collect rock samples (the crew brought home some 110 kg),
   record the two astronauts waving at the camera in front of the LM, carry the rocks into the LM, lift off.
4. The finale: the film. The two astronauts waving and the lift-off as the rover's camera saw it, cut together, as
   the proof that this part of the journey was done; to be kept as a video file on the headset if the browser
   allows it (a render target to a 2D canvas to MediaRecorder; to be tried, not promised).
   The owner's shape for it: the wave is filmed while you look at the camera, from the astronaut's own eyes; the
   chapter stops with the LM some 50 m up; then the film is shown as the prize, played back on a console in Mission
   Control at Houston: a realistic but static picture of the console as the frame (not modelled in 3D for now, no
   room, no people), the film enlarged in its screen, in muted colour, and the words "You completed the first part
   of the Apollo 17 mission. Have a safe trip back."
5. The radio on the Moon (the owner's wish): contact with the other astronauts. A push-to-talk control; they cannot
   understand you, so the answer is general ("Roger that"); the radio's voice says what should happen next; and the
   small talk goes on, on the Moon too.
The journey home (the owner: "later") waits on how that turns out; all its parts exist but re-entry, the
parachutes and the splashdown.

### 12.14 The radio, the ladder both ways, the moon walk (25 November 2026)

From the owner's headset run: the triggers jump, which got in the way at the ladder, so near the LM they grip
instead (and say why they do not jump); stepping off the pad took several pushes, now one; and he asked for the
ladder upwards too, for a "Moon walk" gait as the default (a comfort setting), and for the radio (5 above). Voice
ids: the surface's lines are `sf...`; an earlier run with short ids overwrote other chapters' voice files in the
working copy (restored from git before anything was committed): new scripts must take a prefix no other script
uses, since all voices share one folder.

### 12.15 The flag, the rover, the missions and the finale (25-26 November 2026, Fable)

Built in one run at the owner's word ("merge when you have done it"), each piece merged when its tests were green:
the flag and the rover (#138), then the samples, the film, the lift-off and the console finale. What the owner
asked for and how it came out: the film is taken while you look at the camera, from where you stand; the chapter
stops with the LM some 50 m up; the film is the prize, on a console at Houston, a static picture with the tube
enlarged and the colour muted. Not done: a video file on the headset (the film is drawn live from kept motion, so
there is no file; a recording of the tube's texture could be tried later), the LM's shadow split in two at
lift-off, the LMP walking to the ladder and climbing in (he is simply aboard after you), voices of the owner's own.
To judge in the headset: the whole run's length and pacing, whether the tongs' reach is right, the film's
framing from wherever the rover was parked, and the frame rate while the film plays (the valley is drawn a third
time for it, small).

### 12.16 The owner's notes on the finale, and what came of them (26 November 2026, Fable)

The owner read the list of what was not done and asked why, then asked for it: "if you could make these adjustments
it would be perfect". And of the film: that it is redrawn is fine, but "it would be important that waving or anything
like that is also recorded, i.e. that it's an accurate scene reproduction, looking exactly as it would. Maybe video
recording is easier? You decide. There must be a video to show in the console at the end." While it was being built
he added: a message when the recording starts and ends, or a "ready" button; and more shots "as credit roll video,
i.e. landscape, astronauts setting up the flag, picking up rocks etc."

Decided and built:
- The film stays motion drawn again, not a video: the same scene from a camera's place is what a camera would have
  seen, and it costs nothing while you play. What was missing was how much of you was kept: arms only, 15 times a
  second, unblended. Now 48 numbers 30 times a second, blended on playback: the arms as before, and the legs and
  waist, which your suit now moves at all (a crouch, a jump, a stride).
- Recording on your word: A or a radio transmission when you stand by him; a count of three; a red dot with the
  seconds left; "Cut". Twelve seconds.
- More scenes, in the order they happened: the valley, the flag going up, a rock lifted and stowed (both kept as
  they happen, with the flag, the rock and the rover as they were), the wave, the lift-off.
- He goes up the ladder first, as on Apollo 17 (the Commander was the last one on the Moon); the ladder is yours
  when he is in.
- The LM's shadow in two at lift-off; the gloves dimmed in the LM's shadow.
- Found on the way: in the headset the film had lost its mountains, stars and sky since #139 (the film's texture was
  multisampled, and its picture is given up between the far pass and the near one); it is a plain 800 x 600 texture
  now, and the test looks for the sky. And an answer to your own transmission was dropped when someone spoke for more
  than 8 s; it waits 25 s now.

Still not done: the fingers and the wrists' turn in the film, a bow from the waist, his backpack through the hatch
frame (the owner: "ok"), voices of the owner's own. To judge in the headset: whether a crouch and a jump look right
in your shadow and in his visor, the stride of your own legs seen from above, the wait while he climbs (about 25 s
from the footpad), the count and the red dot, each scene's framing in the film, the film's length (about a minute).

### 12.17 The owner's first drive, and what came of it (26 November 2026, Fable)

His words: "fantastic work on the rover and flag experience", and three things. Sound when driving: "vibrations
from motor and bumps transmit via spacesuit". "I dont know where the boulder field is, can there be a compas or an
arrow?" "Can the rover leave tracks?"

Built: the rover heard through the suit (motors, rumble, bumps) and felt in the controllers; wheel tracks; the
rover's console as its navigation display (the real rover had one: heading, bearing and range), the same arrow and
distance on the wrist panel on foot, and real boulders at station 1 so that the place can be seen from the LM.
No marker floats in the world: the arrow is on instruments the crew had or could have had.

To judge in the headset: the sound's level against the suit fan and the radio, whether the tremor in the
controllers is pleasant or tiring on a long drive, whether the console's display can be read from the seat (the
LMP's arm lies near it), the tracks' look close up and their cost with many laid, the boulders' look close up
(they are angular lumps, flat-shaded).

While that was being built he added four more, all done in the same change:
- The rover's panel "although not authentic" should show the arrow to the rock field, the arrow back to the lander,
  and the load. It does: yellow arrow and range to the target, blue arrow and range to the LM, the load in kg.
- "The text messages on the screen are distracting, also they are very compressed (hard to read) - very narrow.
  Can it be a choice all the way through, to be set in settings and off by default?" A setting in every chapter,
  'Messages on screen', off by default: hints and the radio's words in text are then not shown. A few things are
  shown whatever it says (`toast.say(text, secs, true)`): answers to your own button (why the clock stopped, why
  a trigger did nothing), how to get on the rover and drive it, the recording's prompt, count and cut, and once at
  the start where the settings are. Long messages go on two or three lines at their natural width.
- "Its not clear how to enter the rover." A trigger or grip anywhere beside it; the console and a message say so.
- The pistol triggers grip and work things whenever you are close to something; they teleport only when more than
  10 m from everything; in between, "Cannot teleport close to other objects or astronauts".

### 12.18 The owner's notes on entering the LM (26 November 2026, Fable)

From his headset run of chapter 4 (into the LM):
1. "My co-astronaut in the LM did not note that I was there, he was still telling me to drag myself via the
   tunnel", and voices clashing right as he got in. The tunnel's three lines are timed, and went on playing after
   an early arrival, over the welcome. Now they are dropped on arrival (`radio.drop`), the welcome waits for
   whoever is speaking (`radio.busyFor`), and the crew's own remarks wait 18 s.
2. "The LM and command module are connected via 1 inch thick rod, not a tunnel ... barely connected." While you
   are in the tunnel the ships are drawn the probe's length apart (0.47 m), because the tunnel inside is drawn to
   that spacing; from outside only the probe's rod then joined them. Once the hatches are shut (or you look from
   outside) they are drawn in to hard dock, ring on ring, the probe gone (`spacing(k)` in `lm.js`).
3. "The panels are impossible to read. The one in front is tilted downwards facing my knees, and the sidepanel
   looks like a rectangular panel angled 20 degrees for no reason." Both were mistakes in the turning: the flight
   panels' tilt had the wrong sign, and the side panels were turned in their own plane. The flight panels now hang
   from the wall under the windows with their faces turned up to a standing man's eyes; the side panels are flat
   on the side walls, upright, at shoulder and eye height. He asked for the front panel "at least mounted flat on
   wall": flat it would be seen almost edge on from where you stand (35 cm from the wall, 60 cm above it), so it
   slopes towards the eyes instead; to be judged in the headset.
4. "Right after docking I reset the view, and ended up outside the spacecraft." The headset's reset moves its
   origin; the seat was set from the old one. Every seated chapter now seats you again by itself when that happens.

### 12.19 The owner's notes on the ending and the samples (26 November 2026, Fable)

After #143 and #144 (chapter 4 started a second time on the same page kept the LM's hatch shut from the first, so
no tunnel was drawn: fixed by resetting that state when you start from the couch) he played chapter 6 to its end:
"I love the ending", with these notes.
1. "I waved with both arms up, and that did not show." The arms were kept and played back (now a test: the
   stand-in suit's upper arms point up in the film's wave scene). They could not be seen: the rover's camera stayed
   at its wide setting, and from 20 to 30 m the two of you were a few millimetres tall on the tube. The camera now
   zooms in during the wave, as the real one could (a 6:1 zoom lens): wide for two seconds, then in until you both,
   arms up, fill most of the picture. Also: an arm whose hand the headset loses sight of (above or behind the head)
   keeps its last pose for two seconds instead of dropping at once (`armLost` in `main.js`).
2. "A bit of explanation, or speak from Houston, commenting on the videos." Houston speaks over each scene of the
   film (`film-pan`, `film-flag`, `film-rock`, `film-wave`, `film-liftoff`, `film-end`; cued from `enter(p)`).
3. "When the LM took off, I think it left with some floor boards from the lower part." Two faults. The cut between
   the stages was level with the horizon, while the LM stands a little tilted, so a wedge of the descent stage's
   deck went up with the ascent stage: the cut is now made in the LM's own frame (`setClips`). And the four plume
   deflectors, which stand on the descent stage but above the joint, went up too, their braces cut: they are their
   own group (`userData.descentTop`) and stay. The ascent stage has its engine's bell (`userData.ascentOnly`).
4. "The other astronaut did not help collecting rocks." He does now (`help()` in `surface-ops.js`): while the rover
   stands at the station he fetches the rock furthest from you, carries it to the bags, and goes for another.
5. More on the radio about the samples, "because the first time I store a rock, I can't see if it is stored":
   the first one, twenty kilograms, half, eighty with twenty to go; a stowed rock is also said on the screen
   whatever the messages' setting, with a thump and a tremor in the hand.
6. "When within 10 meter of the rock site, the radio can tell me this is it." `samples-at` is now said within ten
   metres of the field's rocks, on the rover or off it, and says you can step off.
7. "The video at the end can get a small degree of noise and glitches." The tube's shader has torn bands of lines,
   a hair of jitter, white drop-out lines, a rolling hum bar and now and then a sag into snow.

### 12.20 The journey home, part 1: the lift-off (26 November 2026, Fable)

The owner: "are you up for finishing the adventure, and taking me home?" Chapter 7, `liftoff.html`
(`src/liftoff.js`, `src/liftoff-space.js`, `tools/script/liftoff.json`, `test/liftoff.test.cjs`). The names are
"liftoff", not "ascent": `src/ascent.js` is the Saturn V's ascent table of chapter 1.

- The flight (`liftoff-space.js`) is simulated, not a table from data: the ascent engine's fixed 15.6 kN on a stage
  of 4950 kg burning 5 kg/s; ten seconds straight up; then every moment the thrust's vertical part is what brings
  the LM level at 18.3 km when the horizontal speed is there, the rest of the thrust forward. That gives a 440 s
  burn (Apollo 17: 441 s), a pitch-over to 50 degrees (52), 312 km downrange, and a 16 by 89 km orbit (9 by 48
  nautical miles).
- `liftoff.js` was made from `descent.js` (the same page skeleton and passes). You stand at the Commander's
  station; nothing is flown by hand. The LM's +y follows the thrust, the windows forward on the way up and turned
  down to the Moon after the pitch-over (4.5 degrees a second).
- The two stages are two copies of the model, each cut at the joint by a world plane set every frame from its own
  matrix (12.19's lesson); each has its own baked shadow, together the whole LM's while it stands.
- Fast forward drops to real time for the lift-off and for the cut-off; the long burn between may be run faster.
- Chapter 6's finale now leads on to it (A), and saves it as the place to continue.
- Not there yet: the rover and the flag left in the valley are not drawn in this chapter; the crew is bare-headed
  as in the descent; the chapter ends 45 s after the cut-off, where the rendezvous will begin.

### 12.21 The journey home, part 2: the rendezvous and the docking (26 November 2026, Fable)

First his notes on chapter 7 and the front page (#147): seven minutes of burn "is too long without fast forward",
so fast forward opens thirty seconds after lift-off with the word "Fast forward enabled (B)", and B goes straight to
ten times; the front page's buttons were too tall, the briefing goes first and unnumbered, and "Moon should be
deleted": `index.html` is now the chapters only, and the Moon's test views live on in `moon.html` (unlinked; the
tests and the picture tools use it). The same day he gave a standing yes: "merge, merge, merge".

Chapter 8, `rendezvous.html` (`src/rendezvous.js`, `tools/script/rendezvous.json`, `test/rendezvous.test.cjs`), is
chapter 4 run the other way, and was made from `lm.js`.
- GET 185:30 to the docking at 187:37:15. You stand in the ascent stage (the model cut at the joint, as in chapter
  7). America is a point of light 220 km ahead (`star`, bold, placed where the windows look: a first try put it
  behind the window frame), then a ship; for five minutes it stands 30 m before the windows nose on, then swings
  overhead and comes down on the drogue (`csmRel`, chapter 4's path backwards with a far leg added).
- The pair fly a circular orbit 113 km up in the earlier chapters' plane (`where`), over the landing site four
  minutes after the docking.
- Forty seconds after the docking the tunnel is opened; the clock is real time from there and the chapter waits.
  A, a grip or the left stick takes you up (through black into the tunnel's foot); in the tunnel you are turned to
  face the way you go (half a turn against how you sit: `flip`); by the couches, through black again, you sit.
- While the tunnel is shut, or seen from outside, the ships are drawn hard docked; with it open, the probe's
  length apart, the spacing the tunnel is drawn to (chapter 4's compromise).
- Fast forward runs to a thousand times on the way in; it drops to real time at each line said and at seven
  minutes before the docking.
- Not there yet: the sample boxes are spoken of, not seen; the LMP does not follow you up; the CMP's voice comes
  over the intercom from the start.

### 12.22 The journey home, part 3: leaving the Moon (26 November 2026, Fable)

Chapter 9, `leaving.html` (`src/leaving.js`, `src/leaving-space.js`, `tools/script/leaving.json`,
`test/leaving.test.cjs`), is chapter 3 run the other way, and was made from `lunar.js`.
- You sit in your couch in the Command Module. Challenger (the ascent stage alone, the model cut at the joint) is
  cast off at Apollo 17's time, GET 191:18:31, and drifts away along the docking axis (`lmAt`).
- `leaving-space.js`: chapter 8's circular orbit, timed so that the middle of the burn is at the middle of the far
  side; transearth injection at GET 234:02:09, 144 s along the motion, scaled for the real gain of 928 m/s
  (`conic` and `burn` are now exported from `lunar-space.js`); then the hyperbola away, 1.1 km/s left at a distance.
  The signal is lost 21 minutes before the burn and comes back 10 minutes after it; both are worked out, and the
  lines about them are cued by what happens, not timed.
- Attitude: in orbit as chapter 3; for the burn the nose along the motion; then your window on the place where the
  Earth comes up; four minutes after the signal's return, on the Moon, which falls away to a disc 22 degrees
  across at the chapter's end, 90 minutes after the burn.
- Fast forward to ten thousand times for the two days between; real time (ten times at most) while Challenger
  goes, at the loss of signal, round the burn and at Earthrise.
- Not there yet: the two days of orbital science are only time passing; the Earth is a thin crescent at that date
  and small in the window.

### 12.23 The journey home, part 4: the coast home and the walk outside (26 November 2026, Fable)

First a miss of mine: the Brokild VR page (`vr-apps/index.html`) has its own Moon card with a button for every
chapter, and it stopped at chapter 6 while chapters 7 to 9 went live; the owner could not reach them from it
(#150). A new chapter goes in three places: `vr-apps/moon/index.html`, the card on `vr-apps/index.html`, and
`sitemap.xml` with the list in `tools/sync-site.js`.

Chapter 10, `homeward.html` (`src/homeward.js`, `src/home-space.js`, `tools/script/homeward.json`,
`test/homeward.test.cjs`), is chapter 2 run the other way, and was made from `orbit.js`.
- `home-space.js`: chapter 2's ellipse flown backwards (the mirrored time, the velocity turned round), timed to
  Apollo 17's entry. GET 250:00, 300,000 km out, to 25,000 km up, 80 minutes before the entry.
- The Command and Service Modules alone; passive thermal control's slow roll, as on the way out.
- The walk outside at GET 254:54 (Apollo 17's was the Command Module Pilot's; the owner asked for it: "Deep space
  walk, yes"). Fast forward drops to real time 100 s before; the hatch is opened and the clock waits. A, a grip or
  the left stick takes you out, through black. `RAIL`: from the hatch down the cone and along the Service Module
  to the instrument bay (`bay`, a twelfth of the way round, clear of the thruster quad under the hatch); you float
  0.8 m off the hull, facing it, your head towards the nose (`placeEVA`). A grip holds the rail and you move the
  other way from your hand; the stick moves you; A goes by itself. At the bay a grip by the cassette takes it (A
  does it for you); back at the hatch with it, through black, you are in your couch. For the walk the ship is held
  still with the hatch's side in the sunlight.
- Not there yet: no suit, helmet or umbilical is drawn on you (your hands are the cabin's); the hatch does not
  show as open from outside; one cassette of the real three; the Moon's pull is not in the flight.

### 12.24 The owner's notes on chapter 10 and the cabin (26 November 2026, Fable)

1. "The red LED display in the cockpit cannot show the number when it's great enough, and also sits awkwardly on top
   of some controls." The Command Module's clock was laid out for the launch's minutes and seconds. It now shows
   hours:minutes:seconds after the first hundred minutes, wider, in a bezel of its own (`makeTimer`, #152).
2. "Before the moonwalk, the hatch is open when astronauts don't have helmets on." And: "the 'Not now' suggests that
   there is a 'now', and the panel right in front of me says 'suit' ... They could light up in the sequence they
   need to be flipped." Both answered by one thing, `src/procedure.js`: at the walk's time the SUIT switches of
   the group nearest your couch (`cabin.controls.group('SUIT')`) light one after another with an amber ring; a
   fingertip on the lit one flips it, with a click in the hand; A does the rest. When they are done the helmets go
   on, the cabin is let down, and only then is the hatch opened. The panel's art is random but seeded, and every
   switch now knows its group's name, so other procedures can be given the same way (the owner: "this does not need
   to happen often").
3. "I cannot move - the stick is not working, so I cannot approach the hatch." A fault of timing. Going out is a
   fade to black that ends at 0.92; `updateOutside` turned any fade back at 0.9. At the emulator's few frames a
   second the fade stepped over that gap and the test passed; at 72 frames a second it never got through.
   **A test at two frames a second proves nothing about anything that depends on small steps**: such things need
   a check that sets the state by hand (the test now puts the fade at 0.905 and looks at the next frame).
   Chapters 4 and 8 had the guard; chapter 10 did not.
4. "Can the pen, paper and other objects please not pass through the astronauts - they should bounce off."
   `floaters.js` now finds the crew's bodies (the spheres cabin.js gives each crewman for touching, yours too)
   and pushes a floating thing out of them, turning its speed back. It is the shared module, so every chapter with
   the cabin has it.

### 12.25 The journey home, parts 5 and 6: the entry and the splashdown (26-27 November 2026, Fable)

The owner, going to bed: "see if you can take us all the way home ... Be careful about small mistakes like the 'stick
not working'." And for the entry: "Make sure the plasma looks good and the crew notice the temperature increase.
It's a tense moment." Chapters 11 and 12 are one module on two pages (`document.body.dataset.chapter`):
`entry.html` and `splash.html`, `src/entry.js`, `src/entry-space.js`, `tools/script/entry.json` and `splash.json`,
`test/entry.test.cjs` (both chapters; a third argument 11 or 12 runs one).

- `entry-space.js` works the flight out step by step: the interface 122 km up at 11.0 km/s, 6.5 degrees down; the
  capsule's drag and a lift a third of it, rolled up to pull out, down when it would climb out of the air again,
  then holding a gentle descent. It gives 6.7 g at 82 s, a glide near 55 km, the drogues at 7.3 km after 554 s, the
  mains at 3.2 km, the sea at 8.5 m/s after 964 s (Apollo 17: 801 s; the glide here is longer). The place is
  chosen for the light: the Sun 8 degrees up and ahead at the interface, 30 degrees up at the splash (a morning
  landing, as it was). The Earth's turning is left out.
- The fire (`fire`, `sparks`): a shell of additive light round the capsule, drawn out into a tail down the wake,
  streamers running from the shield's rim towards the nose, rose, then orange, then nearly white with the heat
  (`w.heat`: the square root of the air's density times the speed cubed, scaled to its peak). From your couch you
  look back up the wake through it. Sparks of char go by. Two lamps in the cabin flicker in its colour.
- The load: the cabin shakes, the roar follows the load, you are pressed back a centimetre and a half for every g,
  and above four g your sight greys (the veil, to 0.42 at the peak).
- The crew notice the heat: lines cued by what the capsule feels (the glow, 0.05 g, the fire, two, four and six g,
  "I can feel it coming through the hatch", the easing, the cabin five degrees up); the panel shows the heat
  shield's temperature and the cabin's, which rises from 22 to 31 degrees. Houston is silent from the loss of the
  radio (28 s) to its return (257 s), then calls.
- Chapter 12: the apex cover, two drogues, the swing nose-up (a swing at 0.6 rad/s, tested not to jump), the
  three mains out reefed and opening in two steps, six minutes under them (ten times faster if you like), the sea
  (`sea`: a disc of water with a swell, the Sun's path on it), the splash, the capsule riding the swell upright,
  Houston's welcome, "Apollo 17 is home".
- A fault found on the way: the far pass (the sky, the Sun, the Earth) takes its depth range from the Moon's
  distance; the new flight did not give one, and nothing far was drawn (a black sky over the sea).
- Not there, by agreement: no helicopter and no ship (the recovery is heard). Also not there: clouds to fall
  through, the heat shield's own glow from outside, uprighting bags, the hatch opening on the sea.

### 12.26 One set of buttons for the whole journey (29 November 2026)

The owner, after playing the journey home: "sticks should only be used for moving and positioning; A and B only for
speed; triggers only for grabbing and releasing, hand like functions; X moving in/out of spaceship, in/out of car";
"dropping the cheat window in the cabin, that breaks realism too much anyway"; "when looking down on the controls,
two small cards with control functions appear"; Y "a chapter menu so that I can jump between chapters and also
select where in the chapter timeline I enter"; on the Moon, the trigger's jump stays as it is; and "it is strange
that the astronaut cannot reenter the LM". The plan is `MOON-HANDOVER-SPLASH-CONTROLS.md`. He chose (asked as
options): the radio on the Moon **runs by itself** (no talking button); P66 by **taking hold of the attitude
controller**; at the ladder before the work is done **a "Not now" sign**, not a real way back in; the work in **two
pull requests** (this one, then the finale's sea, parachutes and splashdown).

What came of it (every chapter, the briefing too):
- **X**: in and out, and go on (outside view and back; the tunnel by itself; out of the hatch; board at the hatch;
  off the rover; on to the next chapter at the end). **Y**: the panel. The left stick's press does nothing now; the
  right stick's press still seats you (positioning). The triggers no longer turn the briefing's boards or board the
  spacecraft (X does). The end card says X: continue, Y: menu.
- **The panel** got a third page, **the chapters** (all twelve and the briefing, each with its start points, read
  from the pages; X goes there, the last row leaves VR). `?start=<value>` on any chapter page picks that point.
- **The key cards** on both controllers, from each chapter's own button list.
- **The cheat window** is out of the headset (the screen's `C` remains).
- **P66**: the Commander's attitude controller is on a pivot (`lmc.aca`) and tilts as you fly; a grip with the hand
  on it below 150 m takes over; the hand's tilt flies the LM; A and B are the rate of descent switch (1 ft/s). No
  button gives it back in the headset.
- **The Moon**: the radio plays its lines by itself and the film rolls about five seconds after you stand by your
  crewmate; X steps off the rover and runs the hatch; a grip at the ladder before the bag is in your hand says
  "Not now. Still to do: ..." (`ops.todo()`), and the ladder is yours only once the work is done.
- The briefing's last board and its spoken line describe the new buttons. **The spoken line `s12` is the old one
  until it is made again** (`pwsh -File tools/tts.ps1 briefing.json` on the PC; the text is changed in the script).

Tested in the emulator only (see the pull request). For the headset: whether the key cards come up when wanted and
not otherwise (25° from the middle of the view, head pitched down), their size and legibility; whether taking the
stick in the descent is easy to find in the dark of the cabin, and the 5 cm of hand travel for full tilt; X as the
one "go" button everywhere.

### 12.27 Find this button (29 November 2026)

The owner, after 12.26: "a mode where, if there is something important to do with the controllers, the timeline
stops and a text checks that you have found the button ... with a map of the controllers ... if you sit long enough
in the car without getting out, a card says press this button and highlights it ... the program guesses when you need
to see a map of the buttons". Asked for an assessment first (medium: a card, a pause, a list of about fifteen moments,
a timer each, a setting), then "make it as an extra pull request after the buttons".

Built as `src/coach.js` (see the README). Choices made here, for him to judge in the headset: the default is "when I
seem stuck"; the waits are guesses (25 to 60 s); the clock is not stopped but set to real time, x1 (the owner's
change: "set the time to x1 when the card comes up, then there is usually time enough"); the launch has no moment (nothing to press in the couch); in the descent the stick is
offered only in "show each new button once" (taking over is optional). Pressing the lit button anywhere counts as found: the card checks you know the button, the press then does
what it always does there.

### 12.28 The finale: the sea, the parachutes, the splashdown (30 November 2026)

The owner, 29 November: "issues with realism (graphics mainly) in the final stage: how the ocean looks with clear
visible waves when capsule is far (ie 20 km) above sea level. Parachutes and their animation is subpar. Splashdown
is not great either ... its the finale!" The causes and the plan are §5 of `MOON-HANDOVER-SPLASH-CONTROLS.md`; built
as planned (`src/sea.js`, `src/chutes.js`; see the README). He asked for it as the third pull request, after the
buttons (#155) and "find this button" (#156).

Not done (as planned, not asked for): clouds to fall through; the helicopter and the ship. Left to the headset: the
frame rate with the sea filling the view at the end (fifteen waves, two noise lookups and three sky lookups a pixel,
the fine waves skipped where they cannot be seen), the colour of the sea against the sky, and whether the capsule's
rocking on the swell is comfortable.

### 12.29 Split Rock (14 December 2026)

The owner sent the photograph of Harrison Schmitt beside the split boulder of Station 6: "shouldn't this boulder be
there somehow? Can you integrate this in a realistic and authentic way? There doesn't have to be a quest, but you
could position it in visible distance from landing site." First put where it really is: 3.09 km from the LM at a
bearing of 12 degrees, 75 m up, on a slope of 18 degrees (the Journal: 3.1 km, about 76 m, slopes of 11 to 20 degrees
round the boulder); from the LM a fifth of a degree, a speck. Told so, he answered: "it may well lie closer, if that
helps". Now on the same line, 700 m out on the valley floor: about a degree across from the LM, a pale knob with a dark
shadow (the low Sun lights its face much as the ground, so it is plain but not loud). Not done: the
boulder's track down the North Massif (seen from orbit, not from the ground), the other Station 6 and 7 rocks.

## 13. Testing

- As the other VR apps: serve the repository root, open `/vr-apps/moon/?flat`, Playwright with Chromium and
  SwiftShader (`--use-gl=angle --use-angle=swiftshader --enable-unsafe-swiftshader --ignore-gpu-blocklist`), wait by
  frames, not by time; the IWER emulator for XR (`test/xr.test.cjs`, after Lysrytme and Planet Designer).
- Test hooks on `window.__moon`: chapter jump, set GET, set time warp, pause, set the head pose, set the LM state.
- **Look at the screenshots.** For the Moon, compare against real photographs from the same geometry (Apollo 17
  orbital photos of the valley, surface photos at the LM) side by side: the reference strip method used for the
  growth lecture visuals.
- **Every report says what was tested in the flat preview and what must be checked in the headset.**

---

## 14. Risks and honest limits

- **Quest memory and download size.** The data is large; the per-chapter budget (§4.1) is a hard limit. If the 2 m
  DTM plus orthophotos do not fit, the walkable area shrinks before the quality does.
- **Seams between terrain scales** during the descent are the most likely visual failure. Stage 4 owns them.
- **Volumetric smoke and clouds** cannot be real volumes on a Quest at 72 Hz. Pre-rendered puffs lit with normal
  maps are the plan; if they do not convince up close, they are kept further away (the cover window helps).
- **Human figures.** Crew mates in the cabins are a risk (the uncanny valley at arm's length). Proposed: present but
  in suits with helmets, faces not lit, small idle motion; their voices come from their positions. If they do not
  convince in the headset, they become voices only.
- **The CM panel's density** (hundreds of labels) is at the edge of what the Quest's resolution can show; labels may
  have to be slightly enlarged relative to the real ones.
- **The TTS voices** will sound synthetic however processed; the radio band hides some of it. The owner's recordings
  are the real fix.
