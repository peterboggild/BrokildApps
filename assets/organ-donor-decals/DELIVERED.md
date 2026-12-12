# Organ Donor — decal delivery

22 separate PNG assets; embedded sRGB ICC profile. Visible bounds use the nonzero alpha bounding box (right and bottom exclusive); opaque textures cover the full canvas.

| File | Canvas (px) | Visible bounds (L, T, R, B) | Notes |
|---|---:|---|---|
| `od-ground.png` | 1024 × 1024 | (0, 0, 1024, 1024) | Procedural seamless satin enamel, periodic in both axes. |
| `od-scrubs.png` | 2048 × 148 | (0, 0, 2048, 148) | Procedural cotton weave, periodic horizontally; darker lower edge. |
| `od-tray.png` | 1200 × 420 | (0, 0, 1200, 420) | Source-derived, nine-slice resampled; rim width approximate. |
| `od-plate.png` | 600 × 300 | (0, 0, 600, 300) | Source-derived, nine-slice resampled; steel edge approximate. |
| `od-syringe.png` | 120 × 1080 | (0, 0, 120, 1080) | Procedurally rendered translucent barrel, nine long ticks, no needle or liquid. |
| `od-plunger.png` | 280 × 100 | (0, 0, 280, 100) | Source-derived; slightly reshaped to target aspect ratio. |
| `od-gauge.png` | 512 × 512 | (0, 0, 512, 512) | Source-derived; tick arc and reflection retained. |
| `od-needle.png` | 512 × 512 | (230, 3, 282, 333) | Intentional horizontal and lower clearance for central rotation pivot at (256, 256). |
| `od-tab-cream.png` | 310 × 480 | (0, 0, 310, 480) | Identical source-derived geometry, recoloured with shared luminance map. |
| `od-tab-red.png` | 310 × 480 | (0, 0, 310, 480) | Identical source-derived geometry, recoloured with shared luminance map. |
| `od-tab-beige.png` | 310 × 480 | (0, 0, 310, 480) | Identical source-derived geometry, recoloured with shared luminance map. |
| `od-tab-black.png` | 310 × 480 | (0, 0, 310, 480) | Identical source-derived geometry, recoloured with shared luminance map. |
| `od-stop.png` | 540 × 540 | (0, 0, 540, 540) | Source-derived; resized to circular canvas. |
| `od-stop-reed.png` | 540 × 540 | (0, 0, 540, 540) | Source-derived companion knob; minor contour differences from standard stop. |
| `od-monitor.png` | 600 × 300 | (0, 0, 600, 300) | Source-derived frame; screen manually cleared to transparent; housing approximate. |
| `od-tape.png` | 400 × 80 | (0, 0, 400, 80) | Source-derived tape with approximate hand-masked torn edges. |
| `od-splatter-1.png` | 512 × 512 | (3, 43, 509, 469) | Source-derived red-only mask; aspect preserved, so non-square splashes have intentional clear margins. |
| `od-splatter-2.png` | 512 × 512 | (3, 88, 509, 423) | Source-derived red-only mask; aspect preserved, so non-square splashes have intentional clear margins. |
| `od-splatter-3.png` | 512 × 512 | (3, 117, 509, 395) | Source-derived red-only mask; aspect preserved, so non-square splashes have intentional clear margins. |
| `od-splatter-4.png` | 512 × 512 | (3, 63, 509, 449) | Source-derived red-only mask; aspect preserved, so non-square splashes have intentional clear margins. |
| `od-splatter-5.png` | 512 × 512 | (145, 3, 366, 509) | Source-derived red-only mask; aspect preserved, so non-square splashes have intentional clear margins. |
| `od-wordmark.png` | 1600 × 300 | (0, 0, 1600, 300) | Source-derived wordmark; letter proportions vertically stretched to target canvas; optional. |

## Deviations and limitations

- The image model produced a shared reference sheet rather than individual high-resolution renders. Assets were extracted and processed individually; the textures, syringe and needle were constructed procedurally. Some source-derived assets have upscaled detail, not native target-resolution photography.
- The syringe and needle are rendered graphics, not photographs. The needle and aspect-preserved splatters have intentional transparent clearance.
- Exact colors on three-dimensional parts vary with shading. Source-derived rim widths, physical shapes, and lighting are approximate. The two stop knobs are not pixel-identical in geometry.
- Texture periodicity is procedural; integration with the plugin has not been tested.
