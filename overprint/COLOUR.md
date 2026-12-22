# OVERPRINT 02 / COLOUR

The original five muted palettes were an artistic restriction in OVERPRINT, not a limit in its browser or terminal RGB renderer. This update adds eleven brighter ink sets, editable colours and playable colour transformations. It does not change the FM-1 firmware or claim to render visuals on its display.

Refresh the existing preview at port 8810. Under INKS, try **CYAN / HOT PINK**, **ULTRAVIOLET / LIME**, **COBALT / TANGERINE**, **LASER GREEN / VIOLET**, or the two phosphor sets. The original five remain available at their original indices. New sessions start with a brighter set; existing sessions retain their chosen colours.

The COLOUR panel has three full-RGB pickers: LINE, ACCENT, CLOTH. Each deck owns its colours. Palette selection resets the custom ink triplet, while keeping the four colour controls and their loops. A drawing-algorithm change retains colour.

| Control | Range |
| --- | --- |
| HUE / F5 | One complete hue rotation; the two ends meet. |
| SATURATION / F6 | 0–200% of each ink's original saturation. Grey inks remain grey. |
| BRIGHTNESS / F7 | ¼× to 4× exposure on marks and tinted backgrounds, with bounded RGB output. |
| CYCLE RATE / F8 | Stopped to a four-second circuit through the three ink roles; sixteen seconds at the middle. |

Touch a control, then record it with L or RECORD. Each can have its own loop, hesitation, direction, speed and erosion. The selected colour also responds to CTL-1 CC23. Cycling continues with DRIFT zero; HOLD freezes it exactly. KEEP/AGAIN, composition saves, take replay and retained impressions include the chosen inks and cycle phase. Terminal `;` cycles through instrument details and then colour controls.

[Colour comparison sheet](artifacts/colour/contact.png). The first row shows Canopy in four ink sets; the second shows Loom in another four. Each row keeps the same geometry. Examples use 1.65× brightness; increasing brightness is optional, not part of changing a palette.

Validation for this update:

- **109 engine/drawing tests passed**, including all sixteen presets on all three instruments, changed colour with unchanged geometry, custom inks, recorded hue, cycling, exact recall, deterministic replay and old-composition loading.
- **12 colour-control sweeps** at 0, .45, .50, .55 and 1: every middle interval changed actual rounded cell colours. Endpoints of HUE deliberately meet. See `artifacts/colour/control-response.json`.
- A composition and rendered cells captured from the still-running build 01 matched the new renderer exactly after migration (`legacy.json` and `legacy-cells.json`). Missing new parameters acquire neutral defaults; old KEEP bookmarks and impressions are migrated too.
- Real Chromium controls passed: select an extended palette, edit an RGB picker, choose HUE with F5 and turn it with an arrow, then hold/recall, resize, record and export. No page errors. Test host ran separately on port 8811.
- Strict TypeScript and the real terminal PTY/socket/resize checks passed. Physical FM-1 MIDI remains unverified.

The live composition and old action history were backed up before restarting the preview. The composition was then restored with its drawing, loops, hand ownership, palette and KEEP bookmark intact. The old action log remains in `artifacts/colour/live-before-restart-take.json`; the new session's take starts from the restored composition.
