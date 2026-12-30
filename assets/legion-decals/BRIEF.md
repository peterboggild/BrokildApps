# Legion: decal brief for ChatGPT (2026-12-30)

Legion is a Brokild VST3 for voice: one singer in, up to four more voices out, each with its own pitch and formant.
Peter's direction: Borg style (Star Trek). One mind, many voices.

The panel is the inside of a dark machine ship: black and gunmetal plates in uneven layers, bundles of cable and ribbed
hose, small pipes, hundreds of tiny parts, and sick green light coming out of the gaps. The four voices are four
**alcoves**, side by side in the machine. An alcove that is off is dark. One that is on is lit green from inside.

It should be the *feeling* of the Borg, made as our own design: no Star Trek logos, no Borg emblem, no actors or known
characters, no ship from the films.

## Rules for every part (paste these with each prompt)

- PNG, sRGB, exactly the size given. The object fills the canvas edge to edge (at most 2 % margin). Do not draw it as a
  strip or a smaller object on a larger canvas.
- Transparent background with real alpha, except the two grounds, which fill the whole canvas.
- Seen straight from the front, flat, no perspective.
- No text, letters, numbers or logos, except where a part asks for them.
- Soft light from the upper left. No shadow outside the object (the plug-in draws its own).
- Photographic: real metal, rubber and glass, worn and oily. Not cartoon, not a painting, not blurred.
- Quiet where the controls go: large even areas, detail pushed to the edges. White text has to be readable on top.
- The same colours in every part: black #0a0d0c, gunmetal #252b29, worn steel #59625e, green light #58ff7a, deep green
  #0f5a2a, red laser #ff2b2b (only where asked, tiny).

## The parts

### Grounds and frames

1. **lg-ground.png** - 1024 x 1024, seamless tile, no transparency.
   "A seamless tileable texture of the inside wall of a dark machine ship: layered matte black and gunmetal plates of
   different sizes, thin gaps, small bolts, a few flat cables, very low contrast, evenly lit, no light sources, no
   focal point, no vignette. Average colour about #121614."

2. **lg-header.png** - 2400 x 200, seamless left to right, no transparency.
   "A horizontal band of dark machinery: a row of thin parallel pipes and ribbed black hose along the top edge and the
   bottom edge, a plain matte gunmetal plate between them taking the middle 60 percent of the height. A faint green
   glow in the gaps between the pipes only."

3. **lg-alcove-off.png** and **lg-alcove-on.png** - 1200 x 1500 each, transparent outside the frame. **Make the off one
   first. Then make the on one by EDITING that same picture: only the light changes. Every edge must stay on the same
   pixel, or the picture jumps when a voice is switched on.**
   Off: "A tall upright alcove in a machine wall, seen straight from the front: a frame about 90 px wide on every side
   made of black metal, ribbed hoses, cable bundles and small clamps, uneven but balanced, with cut-off corners. Inside
   the frame a plain, recessed, matte black-green panel, nearly even, with only a fine grid of tiny holes. All lights off."
   On: "The same picture, nothing moved. The narrow gaps between frame and inner panel now shine green #58ff7a, the light
   spills softly on to the inner edge of the frame and fades out 120 px into the panel. The middle stays dark."

4. **lg-plate.png** - 900 x 400, transparent outside.
   "A low rectangular machine cover, matte gunmetal, cut-off corners, an even rim about 26 px wide with a few small
   bolts and one thin cable tucked along it, the face plain and even." (Stretched in the middle by the plug-in, so the
   rim must be equally wide all round.)

### Controls

5. **lg-knob-large.png** - 512 x 512, transparent outside the circle.
   "A round control knob seen from straight above: black anodised metal, a knurled edge like a machine part, three
   concentric rings, a slightly dished matte centre. Rotationally even, light from above. NO pointer, no line, no marks."
   (The plug-in draws the pointer and a ring of green light round it.) The circle fills the canvas.

6. **lg-knob-small.png** - 256 x 256, transparent outside the circle.
   "A small round knob from the same machine: worn steel, fine knurling, flat matte black cap. NO pointer, no marks."

7. **lg-knob-seat.png** - 640 x 640, transparent outside the circle and in the middle.
   "The round socket a knob sits in: a ring of black metal with 31 small dark slots evenly spaced over 270 degrees, open
   at the bottom, and two thin cables leaving at the lower left and lower right. The middle, 460 px across, is empty
   and fully transparent." (The plug-in lights the slots.)

8. **lg-node-off.png** and **lg-node-on.png** - 256 x 256 each, transparent outside. Off first, then on as an edit of
   the same picture, nothing moved.
   Off: "A round push button on a machine: a heavy steel ring with four tiny clamps, a domed dark green glass lens, unlit."
   On: "The same, the lens lit bright green #58ff7a from inside, a small white-green hot spot, light on the inner edge
   of the ring." (Turns a voice on and off.)

9. **lg-key-up.png** and **lg-key-down.png** - 480 x 160 each, transparent outside. Up first, then down as an edit.
   Up: "A flat rectangular machine key with cut-off corners, matte black metal, a thin worn steel edge, plain face."
   Down: "The same key pressed in: darker, the upper edge in shadow, a thin green line of light all round it."
   (For DETAIL, the BWFX button and other choices.)

### Displays

10. **lg-visor.png** - 1400 x 420, the screen area fully transparent.
    "The frame of a wide, low display in a machine wall: black metal about 46 px wide on every side, cut-off corners,
    three thin cables entering at the left, a tiny red laser #ff2b2b in the upper right corner of the frame. The screen
    inside is empty and fully transparent." (The plug-in draws the voices and their pitch behind it.)

11. **lg-glass.png** - 1400 x 420, transparent.
    "Only the reflections of a dark glass plate: two faint diagonal streaks and a soft light edge at the top, at most
    15 percent opaque, everything else fully transparent."

12. **lg-meter.png** - 120 x 900, the slot fully transparent.
    "An upright tube holder: black metal clamps at the top, the middle and the bottom, joined by two thin steel rods, the
    slot between the rods, 56 px wide, empty and fully transparent." (Level meters and the leveller's meter.)

### Character

13. **lg-drones.png** - 2048 x 512, four pictures side by side in equal cells of 512 x 512, transparent background.
    "Four busts of half-machine singers seen straight from the front, one centred in each cell, each filling its cell with
    a small clear margin: pale grey skin, black tubes from neck to temple, one eye replaced by a small optical device
    with a tiny red light, mouths open as if singing the same note. From left to right a large heavy man, a woman, a slim
    man, a young woman. Invented faces, not like any actor. Calm, not gory. Same light and same scale in all four."
    (One in each alcove, dark when the voice is off.)

14. **lg-cables.png** - 1600 x 300, transparent.
    "Four black ribbed hoses starting together at the left edge, spreading out and leaving at the right edge evenly
    spaced from top to bottom, a few thin wires among them, steel couplings." (One voice in, four out.)

15. **lg-wordmark.png** - 1600 x 300, transparent.
    "The word LEGION in one line, spelled L-E-G-I-O-N, wide heavy angular capitals cut out of black machine plate with a
    worn steel edge, green light #58ff7a shining out from behind the letters. The whole of every letter is inside the
    canvas, with at least 25 px clear above and below. No other text, no plate behind it."

16. **lg-icon.png** - 1024 x 1024, transparent.
    "A single open mouth made of black machine parts, seen from the front, four thin beams of green light coming out of
    it. Simple enough to read at 32 pixels."

## What comes with the delivery

A **DELIVERED.md** with, for each file: the size, the bounding box of what is actually drawn (measured, not assumed),
and whether the background is really transparent. For each off/on and up/down pair: whether the outlines are on the
same pixels, measured. Say what differs from this brief. "Deviations: none" has been wrong before.

## Order

First 3 (the alcove pair), 5, 13 and 15: they set the style. Peter looks at those four before the rest is made.

## Controls the parts are for

**The panel is built (2026-12-30) and drawn in code; every part here replaces a drawn one.** Put the files in
`vst3-apps/legion/plugin/assets/decals` under the names above. Parts 14 (cables), 12 (meter) and 16 (icon) have no place on the
panel yet and can wait.

The sound review is done (`vst3-apps/legion/REVIEW-2026-12-30.md`). It adds a SIBILANTS knob (part 6), a LOW warning lamp
(part 8, small, lit by the plug-in) and perhaps a two-position ENGINE switch (part 9). No part is added or changed.
