# OVERPRINT 03 / WET INK

A drawing instrument in **techno-firmware/overprint/**, alongside FETCH, Wiggle, Underpass and TIME MACHINE. Two independent plates; a small geometric phrase can become a textile, a window, or the thing two drawings disagree about. **HITOMEZASHI, CANOPY, LOOM.** This is the playable browser/terminal instrument; native OVERPRINT firmware is not built yet.

Saver is a visual reference and the source of a few credited, locally included helpers—not the home of this app or a checkout dependency. See [source provenance](vendor/saver/NOTICE.md). WET INK is OVERPRINT's build 03 visual update.

Build 03 adds **INK**, a pixel surface with coloured cloth, shaded interference bands, cut ribbons, continuous phrase strokes and brighter overlapping inks. **TYPE** retains the terminal drawing. **FM-1 240** renders a square 240 × 240 RGB565 screen study and exports a native-sized PNG. These are three views of the same composition; changing view does not change your hands, loops or bookmark. See [the visual update and comparison sheet](WET-INK.md).

Build 02 expands colour to **16 palettes and three editable RGB inks per deck**, plus recordable HUE, SATURATION, BRIGHTNESS and CYCLE RATE. See [the colour update](COLOUR.md) for examples and verification. Build 01 compositions retain their original colours.

## Start playing

From the techno-firmware repository:

```sh
bun overprint/server.ts
```

Open **http://127.0.0.1:8810/**. Bun builds the browser bundle at startup. There are no production package dependencies. The server binds to loopback only; it is not publicly published.

If the checkout is on float-box and you are at your laptop, connect through SSH:

```sh
ssh -N -L 8810:127.0.0.1:8810 evan@float-box.tail2a183e.ts.net
```

Then open **http://localhost:8810/** on the laptop. Chrome or Edge is needed for Web MIDI; keyboard and mouse work without MIDI. `OVERPRINT_PORT` and `OVERPRINT_SEED` change the port and initial seed.

### Your first minute

1. Turn **DRIFT to zero**. Move the A/B slider fully to **A**. Under **DRAW A PHRASE**, select **PHRASE ALONE**.
2. Tap dots **1 → 2 → 6 → 7 → 11 → 10 → 14**. For the keyboard, click the drawing to leave the select menu, then type **1 2 W E D S X**. Press **K / KEEP**.
3. Turn **FOLD** a little, then **SLIP**. Add outline echoes. Change the phrase treatment to **CUT A WINDOW**. Move the mixer towards the middle and try **DIFFERENCE**, **WEAVE**, or **INTERSECTION**. **THIRD DRAWING** shows only the intersections.
4. Touch SLIP, press **L / RECORD**, move it, hesitate, pull it back, and press **L** again after about seven seconds. Touch FOLD and record eleven seconds. Both loops continue independently. Reverse one or change its speed.
5. Press **H / HOLD** when you want to inhabit the result. **PRINT PNG** captures it; **SAVE COMPOSITION** lets you reopen and continue. **J / AGAIN** restores the last KEEP exactly, held. **Y / LET GO** releases ownership; bring DRIFT up to let it wander.

**INK** changes the occupied field and intensity. **FOLD** reflects around travelling hinges and repeats the phrase. **SLIP** changes registration between regions and fields. **DRIFT** grants freedom to both decks; zero freezes autonomous movement and residue. Explicitly recorded loops and incoming musical events remain active; HOLD freezes all visible movement. Hands can still edit a held drawing.

All three drawings have eight specific controls under **INSIDE THE RULE**. Hitomezashi exposes starting bits, stitch size, mirror tension and a travelling disturbance; Canopy exposes two vanishing points, stripe frequency/width, direction and curvature; Loom exposes thread count, phase, counter-wave, window length, tension and a hole. The numbered LINE selector addresses Hitomezashi's stored rows/columns, including offscreen regions; it starts on a visible line.

## Hands, memory and loops

**COLOUR** sits below the four main knobs. Choose an INKS palette, then click LINE, ACCENT or CLOTH to choose any RGB colour. Changing the preset resets those three swatches; your hue/saturation/brightness and movement stay as set. Each deck keeps its own colours, including when you change its drawing algorithm.

HUE rotates the ink relationships through 360°. SATURATION runs from monochrome to twice the original saturation. BRIGHTNESS runs from ¼× to 4× exposure, including tinted cell backgrounds; the unmarked ground stays dark. CYCLE RATE moves the three inks through their roles, from stopped to a four-second circuit. At the middle it takes sixteen seconds. It runs independently of DRIFT, like a recorded gesture, and HOLD freezes its exact position. Use **F5–F8**, then arrows, or touch a colour slider; **L** records it. CTL-1 bank D's fourth knob controls the selected colour parameter. KEEP, AGAIN, ghosts, exports and replay include colour.

Manual values are the starting point. Temporary machine deviations live separately. Touching a parameter takes it out of automation and prevents autonomous crossfades from hiding your work. **LET GO** explicitly releases it. Automation does not select a new algorithm or reseed a drawing behind your back.

Each deck owns its algorithm, seed, palette, bits, phrase, phases, parameters, ownership and movement loops. An invisible deck keeps advancing. The machine changes a quiet deck slowly, leaves long rests, and can move the crossfade only after you release it. This is a restrained rule-based arranger, not a system that evaluates aesthetic quality.

**KEEP** stores one exact composition. **AGAIN** restores it and holds. **GHOST** exposes up to two previous impressions from a four-entry memory; they retain their phrase and slowly slip out of registration offstage. **REMEMBER LONGER** extends decay from roughly 20 seconds to 15 minutes. **TEAR** recovers over seconds; **BREATHE** opens negative space and relaxes more slowly. **STRIP** removes the cloth and leaves the rule. **ECHO** repeats the phrase's outline. **FUCK IT** changes one bit or one point and its registration, keeping the rest.

Select any parameter in MOVEMENT LOOPS, or touch its slider. Recordings preserve millisecond timestamps and repeated values: hesitation stays in the curve. **OVERDUB** replaces the covered portion of the current loop, retaining its duration. Each loop has independent speed, direction and erosion. Touching a looped parameter takes manual ownership; **PLAY / STOP** resumes it, or LET GO releases everything. Loops are limited to 12,000 samples each; a phrase to 256 points. Long action logs rebase after 60,000 entries instead of growing indefinitely.

### Keyboard

The dot grid is `1234 / QWER / ASDF / ZXCV`. Other controls:

| Key                              | Action                                                                |
| -------------------------------- | --------------------------------------------------------------------- |
| F1–F4, then arrows               | Select and turn INK / FOLD / SLIP / DRIFT                             |
| F5–F8, then arrows               | Select and turn HUE / SATURATION / BRIGHTNESS / CYCLE RATE            |
| H or Space / K / J               | HOLD / KEEP / AGAIN                                                   |
| G / T / B / N / Y                | GHOST / TEAR / BREATHE / STRIP / LET GO                               |
| I / U                            | ECHO / FUCK IT                                                        |
| O / M                            | Next algorithm / mixer operation                                      |
| Tab on the drawing, or Shift Tab | Other deck; regular Tab inside controls keeps normal focus navigation |
| L / Shift L                      | Record-stop / overdub                                                 |
| Backslash / minus / equals       | Reverse / slower / faster selected loop                               |
| Comma / period                   | A/B crossfade                                                         |
| Backspace / Delete               | Remove last point / clear phrase                                      |
| P / Escape                       | Print / hide controls                                                 |

## FM-1 with CTL-1

Verified against [CTL-1 revision 57fac24b](https://github.com/charlesvestal/fm1-ctl/blob/57fac24b5c1c6f1d013f655cdc703e17ca0120f9/app/project.c): Play bank C defaults to **CC 16, 17, 18, 19**, bank D to **20, 21, 22, 23**. The [manual](https://github.com/charlesvestal/fm1-ctl/blob/57fac24b5c1c6f1d013f655cdc703e17ca0120f9/docs/MANUAL.md#6-knobs-and-banks) agrees. These can be reassigned in CTL-1, so use its defaults or restore those CCs.

With CTL-1 already running, plug in the FM-1, choose **CONNECT MIDI**, select its input and channel, and use bank C. C controls the four performance knobs. D controls **crossfade, memory length, selected loop speed, selected detailed parameter**. Click LEARN LOWEST WHITE KEY and press that key; then use a chromatic keyboard mapping. The default assumes F3 / MIDI 53. Scale quantisation or transposition changes note-to-dot correspondence and must be disabled/recalibrated.

The first sixteen white notes address the 4×4 grid. Black notes from the bottom: HOLD, KEEP, AGAIN, other deck, momentary GHOST, BREATHE, STRIP, LET GO, RECORD. The GHOST button latches; holding its MIDI key reveals it until release. MIDI clock accepts start/continue/stop and 24 pulses per beat. Every seventh beat re-stitches one line when that source is enabled.

**Physical USB/MIDI has not been tested here.** Byte-level adapter and browser control paths were tested. FETCH and CTL-1 are different firmwares: FETCH does not currently emit these controller CCs or the semantic visual events. No hardware was flashed. A dedicated controller screen is deferred.

## Terminal and multiple surfaces

```sh
bun overprint/cli.ts --text
bun overprint/cli.ts --pixels       # on a Kitty-capable terminal
bun overprint/cli.ts --follow http://127.0.0.1:8810 --view mix --text
bun overprint/cli.ts --follow http://127.0.0.1:8810 --view a --text
bun overprint/cli.ts --follow http://127.0.0.1:8810 --view crop --pixels
bun overprint/cli.ts --follow http://127.0.0.1:8810 --view residue --text
```

Followers share the browser session, polling at 10 Hz. Controls from any follower go to the common host. Each pane adapts geometry to its dimensions; resize does not replace state. Wide/narrow surfaces repeat along their long axis. Browser links open the same four views in clean output windows; fullscreen and Escape remove the controls entirely.

Terminal keys match the browser. `[` / `]` select a macro; `;` cycles detailed parameters followed by the four colour controls; arrows turn it. Ctrl C exits and restores the terminal. **P** writes PNG plus composition JSON into `~/.cache/overprint/captures/`. A terminal running independently exposes `/state` and `/action` on `~/.cache/saver/PID.sock`. That socket directory retains compatibility with the optional Claude event broadcaster; running OVERPRINT requires no saver installation. Unicode text, tinted backgrounds and Kitty pixel mode remain available.

## The same controls for agents and events

`model.ts` defines the action union and JSON validation. Keyboard, MIDI, HTTP, Unix sockets and recorded takes use it. Examples from the repository root:

```sh
bun overprint/control.ts action '{"type":"point","point":5}'
bun overprint/control.ts action '{"type":"param","key":"slip","value":0.55}'
bun overprint/control.ts action '{"type":"gesture","name":"keep"}'
bun overprint/control.ts state > composition.json
bun overprint/control.ts take > performance.json
bun overprint/control.ts load composition.json
bun overprint/control.ts --socket ~/.cache/saver/1234.sock action '{"type":"gesture","name":"hold"}'
```

`GET /state`, `/take`, `/render?cols=120&rows=40&view=mix`; `POST /action`, `/composition`, `/replay`, `/pulse`. Browser console: `overprint.action(action)`, `overprint.snapshot()`, `overprint.print()`. An explicit `deck: 0|1` targets either deck; an explicitly addressed DRIFT affects just that deck. POSTs require same-origin JSON. The service uses no external services and binds to localhost.

Events: `kick`, `sub`, `wood`, `insect`, `echo`, `phrase`, `mute`, `return`, plus existing `tool`, `message`, `agents` pulses. Their initial mappings are small: every seventh kick flips a stitch line or advances a stripe/thread; wood and insect plant/re-stitch; echo leaves an impression; return retrieves its phrase/bits. Sub curvature applies to Canopy. The simulated 122-BPM source needs no audio or MIDI. This is the vocabulary and transport for a future FETCH bridge, not an implemented audio-analysis connection.

The server registers a socket in saver's existing cache directory. Claude Code events reach it through the unmodified broadcaster. **CLAUDE EVENTS** is opt-in.

## Capture and replay

PRINT makes a still PNG of the visible drawing; FM-1 240 exports the exact 240-pixel square without its surrounding margins. SAVE COMPOSITION writes editable state including loop phases and memory. SAVE PERFORMANCE writes the initial state plus timed public actions; OPEN accepts either. Surface choice is local to each browser and can be set with `?display=ink`, `?display=type` or `?display=fm1`; it is not part of the composition. Replaying a take leaves its final state available for continued playing. Keep the same build and surface for exact pixels. Pixel and text views share the engine, geometric rules and mix operations.

```sh
bun overprint/demo.ts
bun overprint/render-take.ts performance.json overprint/artifacts/my-frames 60 12
ffmpeg -framerate 12 -i overprint/artifacts/my-frames/frame-%06d.png \
  -c:v libx264 -pix_fmt yuv420p -crf 18 my-performance.mp4
```

The supplied demo is a 60-second performance. `artifacts/demo/performance.json` is editable/replayable. `artifacts/contact.png` shows eight moments; `artifacts/overprint-one-minute.mp4` is the recording.

## Code and validation

The portable engine is `model.ts`, `validate.ts`, `engine.ts`, `draw.ts`, `input.ts`. It has no Node, DOM, Web MIDI or operating-system dependency. The browser, Bun HTTP/socket host and terminal adapter sit outside it. The shared pieces still use their original `Piece` / `PieceInstance` lifecycle. Three geometry kernels live in `vendor/saver/rules.ts`; the performance versions add controlled state around those same rules. Core cells, colour helpers, seeded RNG, glyph rasterisation and terminal renderers are reused from the credited local helpers.

For checks (development dependencies only):

```sh
cd overprint
bun install --frozen-lockfile
bun run check
bun run test
bunx playwright-core install chromium
bun run check:browser       # server must be running; resets that session for the test
bun run check:terminal
cd ..
```

The 13 engine tests belong to OVERPRINT. The browser test uses actual keyboard, range inputs and downloads, and supports `OVERPRINT_URL` / `CHROMIUM_PATH`. It has its own checked-in starting composition, so generated demo artifacts are not prerequisites. The terminal test starts an isolated PTY and real Unix socket. See [WET-INK.md](WET-INK.md) for the visual checks and [RELOCATION.md](RELOCATION.md) for the move into this repository. [REPORT.md](REPORT.md) records the historical first prototype.
