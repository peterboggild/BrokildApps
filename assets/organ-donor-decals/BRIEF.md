# Organ Donor - decal brief for ChatGPT (2026-12-12)

The panel of Organ Donor (a Brokild VST3 organ: Hammond, Vox Continental, Farfisa, pipe organ) is an operating theatre:
scrub green, white enamel, stainless steel, a heart monitor, and a little discreet red. Not horror: a play on the name.

Every part is made on its own and placed by the plugin's code, so each one must be exactly the size asked for. Make one
part at a time, as a PNG, with the file name given.

## Rules for every part (paste these with each prompt)

- PNG, sRGB. Transparent background (except the two textures, which fill the whole canvas).
- The canvas is exactly the size given, and the object fills it edge to edge (at most 2 % margin). Do not shrink the
  object into a strip or a corner of a larger canvas, and do not add empty space above or below.
- No text, letters, numbers or logos, unless the prompt asks for them.
- Light from the upper left, soft. No cast shadow outside the object (the plugin draws its own).
- Photographic, clean, clinical: real hospital equipment, slightly used, never dirty or gory.
- Same palette in every part: scrub green #2c5d52, white enamel #f3f6f4, stainless steel #b9c3c1, blood red #a8242a
  (only where asked, small).

## The parts

1. **od-ground.png** - 1024 x 1024, seamless tile (no transparency).
   "A seamless tileable texture of a pale grey-green painted hospital wall panel, satin enamel, very fine orange-peel
   texture, faint even wear, no objects, no seams, no vignette, evenly lit, colour around #d5dedb."

2. **od-scrubs.png** - 2048 x 148, seamless left to right (no transparency).
   "A seamless horizontal strip of surgical scrub fabric, scrub green #2c5d52, fine cotton weave seen close up, soft
   even light, slightly darker at the bottom edge, no folds, no seams, no objects."

3. **od-tray.png** - 1200 x 420, transparent outside the tray.
   "A white enamel surgical instrument tray seen straight from above, rectangular with rounded corners (corner radius
   about 30 px), a rolled rim about 24 px wide all round, two or three tiny chips in the enamel near the rim showing dark
   steel, the floor of the tray plain and even white. Flat top view, no perspective, no instruments in it." (The plugin
   stretches the middle and keeps the rim, so the rim must be even all round.)

4. **od-plate.png** - 600 x 300, transparent outside.
   "A small white enamel equipment plate with a thin brushed stainless steel edge (about 10 px), rounded corners, seen
   flat from the front, the face plain, two tiny steel screws in the top corners." (Stretched in the middle like the tray.)

5. **od-syringe.png** - 120 x 1080 (exactly 1 : 9), transparent.
   "The glass barrel of a large medical syringe, standing upright, seen flat from the front, empty and mostly see-through
   (the inside clear, only reflections and edges visible), a flange at the top, the tip narrowing at the bottom, thin
   black graduation marks along the left edge: 9 long marks evenly spaced from top to bottom with short marks between.
   No plunger, no needle, no liquid, no numbers." (The plugin draws the coloured liquid behind the glass.)

6. **od-plunger.png** - 280 x 100, transparent.
   "The black rubber plunger head (the thumb press) of a large syringe, seen flat from the front, a wide flat disc
   seen from the side, matte black rubber with a soft highlight on top. Only the thumb press, no rod."

7. **od-gauge.png** - 512 x 512, transparent outside the circle.
   "The face of a round medical pressure gauge (sphygmomanometer dial), seen straight on: a polished chrome bezel ring,
   a white dial face, a ring of thin black tick marks around the edge covering the bottom-left to bottom-right (a 270
   degree arc open at the bottom), a small red band at the far right end of the arc, a domed glass reflection. NO needle,
   no numbers, no text. The circle fills the canvas."

8. **od-needle.png** - 512 x 512, transparent.
   "A single thin black gauge needle pointing straight up, its round pivot cap exactly at the centre of the canvas, the
   needle tip near the top edge, a short tail below the pivot. Nothing else." (The plugin turns it about the centre.)

9. **od-tab-cream.png**, **od-tab-red.png**, **od-tab-beige.png**, **od-tab-black.png** - 310 x 480 each, transparent.
   "A plastic rocker tab switch from a 1960s Farfisa combo organ, seen straight from the front, rounded top and a
   slightly wider rounded bottom, glossy injection-moulded plastic, in [cream #f1ede4 / red #c62b2b / beige #e6ddc9 /
   black #202020], a soft highlight along the top edge, the face plain without text." (Four files, the same shape and
   size, only the colour changes.)

10. **od-stop.png** - 540 x 540, transparent.
    "The round face of a pipe organ stop knob (drawknob) seen straight on: an ivory porcelain disc with a slightly domed
    face, set in a turned dark wooden ring (rosewood), the ivory face plain with no engraving. The disc fills the canvas."

11. **od-stop-reed.png** - 540 x 540, transparent.
    "The same pipe organ stop knob as before, but the porcelain face is pale rose-tinted ivory and the turned wooden ring
    is a dark red-brown." (The reed stops.)

12. **od-monitor.png** - 600 x 300, transparent inside the screen.
    "The frame of a hospital patient monitor seen straight from the front, off-white plastic housing about 24 px wide on
    every side with rounded corners, a small green power LED in the lower right corner of the frame. The screen area
    inside the frame is fully transparent." (The plugin draws the live heart-monitor trace behind it.)

13. **od-tape.png** - 400 x 80, transparent.
    "A strip of white surgical paper tape seen from above, slightly translucent, the two short ends torn irregularly,
    a faint crease, plain with no writing." (Behind the section names.)

14. **od-splatter-1.png** to **od-splatter-5.png** - 512 x 512 each, transparent.
    "A small, discreet splash of dried blood on a white surface: [1: a single round drop with a few tiny satellite dots /
    2: three small drops in a short line / 3: a faint smear left by a fingertip / 4: a tiny cluster of fine spatter dots /
    5: one teardrop-shaped drop that has run a little]. Dark red #a8242a, slightly glossy where thick, tasteful and
    understated, not gory. Only the red, nothing else." (Placed sparsely on the trays and the header.)

15. **od-wordmark.png** - 1600 x 300, transparent. Optional: the plugin uses its own lettering if the letters come out
    wrong.
    "The words ORGAN DONOR in heavy, clean, condensed capital letters, white enamel #f3f6f4 with a thin steel edge, a
    small red medical cross before the first word and two tiny red drops falling from the last letter. Exactly these
    letters: O R G A N   D O N O R. Nothing else."

## When delivering

Put all files in one folder with a DELIVERED.md listing each file, its canvas size, and the box the visible part
covers (left, top, right, bottom in pixels). Before writing "deviations: none", check that the visible part really
fills the canvas: an image drawn into a strip of a larger canvas is the commonest fault.
