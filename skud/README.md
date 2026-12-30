# Skud 0.3

Finishes a band photo in the browser. One of the Kvantespor programs (Spor, Snit, Syn, Skud, Lydtøj); it was called Bandphoto for its first two versions. Made for hard, dark pictures (doom metal), and able to do the ordinary things too. It takes its filters from Syn and its way of making large pictures from FractalViewer, and adds what a photo needs that a video does not.

Open a photo (drop it, paste it, or Open…). Nothing is done to the photo itself: what you do is written down as a recipe and can be changed or undone at any time. The photo stays on the device; nothing is sent anywhere. What was being worked on comes back when the page is opened again.

## What is in it

- **Looks**: twenty ready-made ones (Monolith, Funeral, Ash and iron, Hard portrait, Cold grave, Blood moon, Bleach, Sabbath 1970, Last light, Fog, Thriller, Noir, Black metal, Infrared, Selenium, Lith, Tintype, Wasteland, Photocopy, Stencil), shown on the photo itself, and your own, saved by name. A look sets light, colour, filters, grain and corners; crop, retouching and local light stay.
- **Crop**: free or to a shape (1:1, 4:5, 3:2, 16:9 …), straighten, quarter turns, mirror.
- **Light**: exposure, contrast, highlights, shadows, whites, blacks; a curve for all colours or for red, green and blue; faded blacks.
- **Colour**: temperature, green to magenta, vibrance, saturation; eight colours each with shade, strength and brightness; one colour only (the rest drained), picked from the photo; toning of shadows, middle and highlights.
- **B&W**: how bright each colour becomes, with the classic glass filters (red, orange, yellow, green, blue) and two of its own (weathered skin, black sky); toning.
- **Local**: up to eight points that change the light round them and can keep to the colour they were set on; up to four slopes (a heavy sky); a brush that paints light on and off.
- **Retouch**: paint over what should go. It is filled from beside it and its light bent to fit. The piece is found by the program, or chosen by hand.
- **Detail**: noise (grain and colour speckles), clarity, structure, haze, sharpening that cannot overshoot.
- **Filters**: 52, up to six at once, each with its own sliders and strength. Twelve are Skud's own (Funeral, Hard portrait, Bleach bypass, Blood, Overcast, Wrong chemicals, Infrared, Lith print, Solarised, Stencil, Photocopy, Newsprint); the rest are Syn's dark, cinema, film and drawn ones.
- **Air**: mist, halation, dust and scratches, ash, embers, rain, lens streaks, glow, light rays and a few more. They stand still; "Another pattern" gives another throw of the dice.
- **Lens**: dark or light corners with their middle anywhere, blur away from the middle, bulge, colour fringes.
- **Finish**: film grain, burnt edges, a frame, the band's logo, a texture laid over everything.
- **Save picture**: asks where (a Save dialog, in Chrome and Edge on a computer; elsewhere the file goes to the downloads). JPEG, PNG, TIFF, WebP, and PNG or TIFF with 16 bits a colour; RGB, grey or CMYK (the last two as TIFF); full size, a ready size or any number of pixels, up to twice the photo; pixels per inch written into the file, with the size on paper shown; sharpening for the size saved.
- **Looks and work as files**: a look file (`.skudlook`) holds what a look sets and can be put on any photo; a work file (`.skud`) holds everything done to one photo. Neither holds the photo. Skud has no picture format of its own.

Before (hold), Split and Clipping show the photo as it was, half and half, and where it is burnt out or blocked up. Keys: see the ? button.

## How it is made

No build step. `js/recipe.js` is what is written down, `js/engine.js` makes the picture from it on the graphics chip (WebGL2), `js/app.js` is the screen.

- The steps always come in the same order, whatever order they were used in: noise, local light, light, curve, colour, black and white, detail, filters, toning, air, lens, sharpening, grain, edges, texture, logo.
- Every step works on sheets with 16-bit numbers where the device can, so that many steps after each other leave no bands in dark skies and vignettes; the last step to 8 bits adds a little noise for the same reason. A 16-bit PNG keeps it all.
- The preview and the saved file come from the same code at different sizes. Everything is measured in parts of the picture, so they look alike; only noise and sharpening are measured in the camera's pixels and are judged at 100 %.
- `js/tools.js` holds Skud's own tools, written as Syn's effects are (sliders 0 to 1, one shader each). `js/doom.js` holds its own filters and FX, says which of Syn's are offered, and holds the ready-made looks.
- `js/heal.js` is the retouching (arithmetic on the pixels, no AI); `js/png16.js` writes the 16-bit PNG and `js/tiff.js` the TIFFs, which a browser cannot do itself. The CMYK is a plain separation from the colours (black where all three inks are heavy, at most 300 % ink), not matched to a press: no colour profile is used.
- Syn's filters were made for video: they read the picture slightly softened and lay on grain in cells, both sized in parts of the picture. On a 30-megapixel photo that is a blur seven pixels wide and grain in blocks of ten. `js/engine.js` therefore changes two lines of their shader text when it builds them (`soft` and `grains`): the softness is held to about a pixel and the grain to two or three. Each such filter has a slider, "Soft, as on film", that brings Syn's own softness back.
- `syn/js` holds plain copies of Syn's effect files, so that a change to Syn cannot change what a saved look gives. `node scripts/take-syn.js` takes in Syn's newest. `syn/js/fractal.js` is Skud's own stand-in.
- `node scripts/check.js` checks what can be checked without a browser.

A photo larger than the graphics chip takes (about 16000 pixels on a side) or than 70 megapixels (12 on a phone) is made smaller when it is opened, and the app says so.
