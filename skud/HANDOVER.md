# Skud: handover

Called Bandphoto in 0.1 and 0.2 and kept at `vfx-apps/bandphoto/` (a page there now sends on to `skud/`).

Read README.md first. Asked for by Peter on 2026-12-30 (GODAW INPUT-LOG entry 1358): Syn's and FractalViewer's filters and tools wrapped into an app for finishing band photos, "specifically aimed at hard, dark, sinister, foreboding, dystopic, badass looking skuds but capable of all basic stuff"; everything time-based or gimmicky left out; high quality output.

## What came when

| Version | Date | What |
|---|---|---|
| 0.1 | 2026-12-30 | The first one: recipe, engine, 15 tools, 52 filters, 13 FX, 20 looks, retouching, 16-bit PNG. |
| 0.2 | 2026-12-30 | Peter: many pictures looked as if they had lost resolution and sharpness. Syn's filters blurred the photo (a reach set for video) and their grain came in blocks; both are now held to the photo's own pixels, with a slider per filter to get the film softness back. Measured with a detail count per filter at full size, and looked at as crops. |
| 0.3 | 2026-12-30 | Peter: a Save dialog, export with a choice of resolution and RGB or CMYK, the name Skud, a place in the Kvantespor collection with a scarred-wavefunction logo, and recipes and looks as files. Moved to `skud/`; TIFF writer (8 and 16 bits; RGB, grey, CMYK); any size and pixels per inch; `.skudlook` and `.skud` files; the logo is made in GODAW `design/logos-scar` (`skud.mjs`, `skud.py`). What is kept in the browser starts afresh under the new name. |

## Tested, and not

Tested in Chrome on the music PC (RTX 5070) with two of the band's own photos, 30 and 43 megapixels: every tool, filter and FX compiles and draws; the tabs were walked through with a scripted mouse (crop, curve, points, slopes, brush, retouch, filters, logo, undo and redo to the ends, 100 %, split, save, reload); the 43-megapixel photo is drawn whole in about 40 ms and saved as a 16-bit PNG in about 6 s. The looks and the detail tools were looked at as pictures.

Not tested: a phone or tablet (only a narrow window), Firefox, Safari, a computer without a separate graphics card, a pen.

## Known, and ideas

- "Before" shows the photo cropped but with the retouching in it.
- A JPEG from the browser has its colour at half sharpness (4:2:0) below the very highest quality; PNG and WebP are the way round it.
- A new logo picture replaces the old one for undo as well.
- Retouching across an edge (a collar against a neck) smears; "I choose where from" is for that.
- CMYK is without a colour profile (see README). A real one needs a profile file of the press and the arithmetic to use it.
- The Save dialog itself was tried with a stand-in (a test cannot press the real one); the files it writes were opened with two other programs.
- Not built: perspective (falling lines), text, several photos with one look in one go, blur by a painted area, Syn's "Blow away" on a still, a sky put in.
