# OVERPRINT 03 / WET INK

The new surface gives colour an area to inhabit. It is an output of the existing deterministic drawing engine, with the same phrases, controls, clocks, ownership and memory. No native firmware was built or flashed in this pass.

![Six compositions, each shown as TYPE and INK](artifacts/ink/contact.png)

## Play it

Restart `bun overprint/server.ts` and refresh http://localhost:8810/?display=ink. The running float-box preview is the `overprint-preview` user service on loopback port 8810, accessed through the existing SSH tunnel documented in the README.

The SURFACE buttons above deck A/B switch between:

- **INK:** pixel drawing, filled pigments, continuous contours and coloured intersections.
- **TYPE:** the original terminal lettering and restrained cloth.
- **FM-1 240:** 240 × 240 pixels quantised to RGB565, scaled without smoothing. This is a browser screen study, not code running on the device. PRINT produces a 240 × 240 PNG.

For a quick taste, choose CANOPY, CYAN / HOT PINK, move the mix to A, then turn STRIPE WIDTH and SECOND FIELD under INSIDE THE RULE. Turn FOLD slowly. LOOM's WINDOW LENGTH cuts through the coloured ribbons. Hitomezashi's CLOTH brings the filled weave forward. STRIP leaves the edges. KEEP and AGAIN work across all surfaces.

Knob edits show the actual parameter name, value and deck in a small card for 1.5 seconds, including in fullscreen. Deck tabs and readouts follow the selected inks. Idle output remains quiet.

## What changed

Hitomezashi has two woven pigments with dark seams; its stitches remain legible on top. Canopy's two fields have sharp edges and shaded bodies, and their crossings mix optically. Loom has alternating coloured ribbons cut by the counter-wave, with accent-coloured edges. Phrases use continuous strokes instead of a rectangle of adjoining text glyphs; hatching follows drawing coordinates. Ghosts remain previous impressions and now read more clearly in the gaps. No random particles, screen-space blur or hidden feedback history were added.

The pure renderer is in `draw.ts`. Geometry and state remain shared with TYPE. Pixel work runs in `web/renderer.ts`, a browser worker. Only one frame is in flight; subsequent frames use the latest scene instead of building a queue. HOLD stops redundant paints. PRINT renders the current scene synchronously so it cannot export a stale worker frame. The browser caps its raster dimensions; this implementation is not an embedded memory/performance benchmark.

## Verification

- 109 engine/original-saver tests passed. Existing replay, HOLD/AGAIN, hand ownership, macro response and mix tests now also compare pixel output.
- Real Chromium: keyboard phrase, palette, RGB picker, hue keys, loop recording/reversal, exact recall, desktop/mobile resize, all three surfaces, second view and downloads passed with no page errors.
- The exported FM-1 PNG is verified as 240 × 240, with every channel restricted to RGB565's 32/64/32 levels.
- 72 TYPE renders across six compositions, three aspect ratios and four views matched build 02 byte for byte.
- Real terminal PTY checks passed: keys, Unix actions, resize, event input and terminal restoration. TypeScript check passed.
- Native device rendering, USB and phone browser performance were not verified.

A 3.5-second Chromium run of the animated CANOPY study at 240 × 240 delivered 70 worker frames (the host's 20 Hz feed). Median render time was 25.6 ms, maximum 37.9 ms; no main-thread task exceeded 50 ms. More complex layered/phrase studies were slower: host Bun medians across the six studies ranged from 23 to 83 ms. These are local measurements, not a guaranteed frame rate on a phone or the FM-1.

The live preview was restarted on build 03 after saving its composition and prior performance log. Its KEEP bookmark, manual parameter values, inks, palettes, phrases, ownership and instruments were verified unchanged after restoration. Backups and the verification receipt are in `artifacts/ink/live-before-restart*.json` and `live-restore.json`.

`bun overprint/ink-studies.ts` reproduces the six editable compositions, PNGs, comparison HTML and local render timings in `artifacts/ink/`. Open a `study-N.json` with the instrument's OPEN button to play a study; save your current composition first. Timings are host render measurements, not FM-1 frame rates. Browser frame production varies with scene complexity; input stays on a separate thread from pixel generation.

This pass takes visual direction from the supplied firmware screenshots, CORTEX's native-pixel approach and Vizard's fullscreen drawing/temporary control cards. No source was copied from those projects. References and licensing observations remain in `ASSESSMENT.md`; existing saver credits are unchanged.
