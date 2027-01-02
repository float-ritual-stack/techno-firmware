# THUMBS / PRISM

A separate, playable browser surface for THUMBS: an opaque, rounded cube you touch, with halftone tiles, coloured sound symbols and a trace of the actual sequencer path. Based on THUMBS 3D at `4f34268`; it shares that instrument's C engine, AudioWorklet, gesture handling, kits and sound library. It does not replace THUMBS or THUMBS 3D.

This is a web prototype, **not an FM-1 firmware package**. Three.js draws the instrument; it does not schedule notes. No new synthesis voices were added for this version.

## Play

Public preview: <https://bbs.floatbbs.net/tm/pocket/thumbs-prism/>. Find it beside THUMBS 3D in [All the toys](https://bbs.floatbbs.net/tm/toys/). The current build identifier appears in the lower-right corner and `build.json`.

The separate tailnet preview is <https://float-box.tail2a183e.ts.net:8766/thumbs-prism/>.

1. Press **Play**. Tap a tile to change a hit. Drag a row slowly to shift it; flick to throw it around a corner.
2. Press **Drift**, then flick a row. Open the **Right · All six ↗** button to choose **In turn**, then **Hit**, **Beat** or **Bar**. Only flicked rows participate.
3. Try **Snake** or **Spiral**, and **1+2 / 3+4 / 5+6**. Enable **Trace path** to see how the active face is read. Drag empty space, use **Rotate**, or select a sound to bring another face forward. Wide screens also offer six live pattern cards.
4. Choose **Bends** and draw across a row. Flick to move those bends independently of the hits. In **Hits**, hold a tile and move to change its sound's brightness and length.
5. Hold **Wreck**, slide into the cube, then release. The result remains. **Keep / Undo** waits for an explicit decision; Undo includes changes made by the other thumb during Wreck.
6. **Sounds** opens kits and individual sounds. Choosing a kit preserves the rhythm and bends. Tap a selected sound again to mute it. A muted sound stays silent while edited; unmute to hear your retained changes.

The kick lives outside the cube. **New** on Hits empties the cube while keeping that pulse; another press restores the phrase. Stop exposes **Share session** and **Copy session**. PRISM uses its own browser save/session namespace, separate from THUMBS 3D.

## Ownership

| Concern | Owner / rule |
| --- | --- |
| Clock, read order, hits, synthesis, shared room | C engine inside one AudioWorklet. Commands are handled between audio blocks. |
| Picture, camera, interaction | Main thread. Sends gestures, reads snapshots. The silent WASM instance supplies metadata and the pre-play view; its output is never connected to audio. |
| Read trace | `th_route_cell` calls the same C planner as playback, including Snake's different face orientations. No independent JavaScript sequence. |
| Sound identity | Symbol mode carries sound with the tile; Side mode uses the destination face's sound. |
| Human sound edits | Retained settings. Per-hit bends are a separate layer; changing a kit does not rewrite the rhythm or bend field. |
| Mute | Explicit user mute wins, including held edits. PRISM enables `THUMBS_STRICT_MUTE`; the older variants retain their existing audition behaviour. Existing effect tails may decay after muting. |
| Drift | Only flicked rings, at the selected clock boundary. A held ring yields to the hand. Wreck pauses drift. |
| Wreck | One reversible transaction, including concurrent gestures. No automatic Keep timeout. |
| Effects | Existing shared, bounded room and voice sends. PRISM adds no second processing graph or feedback loop. |

The shell deliberately uses opaque surfaces: only geometrically visible faces appear. Pattern cards provide an honest view of the hidden faces on a wide screen. The RGB references informed strike edges and fine texture; the playing surface remains readable at rest.

## Build and check

Requires Node, a Clang with the wasm32 target, and the repository's pinned `fm1-base` submodule. If Clang comes from Emscripten, add its `upstream/bin` directory to `PATH` first.

```sh
pocket/thumbs-prism/build.sh
python3 -m http.server 8766 --directory build/pocket/site --bind 127.0.0.1
# Open http://127.0.0.1:8766/thumbs-prism/

node pocket/thumbs3d/tests/plan.mjs build/pocket/site/thumbs-prism/thumbs.wasm
node pocket/thumbs-prism/tests/mute.mjs
node pocket/thumbs-prism/tests/browser.mjs
make lint
```

The browser check requires Playwright and its Chromium installation, resolvable through Node (or `NODE_PATH`). It exercises actual touch input, the AudioWorklet and WASM. `LAYOUT_ONLY=1` runs just its five viewport checks. Build output goes under ignored `build/`; dependencies are copied there from shared source rather than duplicated in this app.

Publish from a checkout on the preview host with `pocket/publish.sh thumbs-prism /path/to/served/site`. This uses the shared publisher, adds the catalog entry from `toys/toys.json`, and preserves other toys. Built files remain under ignored `build/` and `site/`.

Session replay uses the existing tool:

```sh
node tools/session.mjs thumbs-prism-session.txt --site build/pocket/site --wav replay.wav
```

## Validation for ae6d689e0d

- WASM compiles with warnings treated as errors; repository lint passes without increasing its baseline.
- Planner suite passes all 32 read-path/face-order combinations, sequential drift, hand priority, Wreck timing, bends and saved choices. The original THUMBS 3D suite also passes.
- New audio checks verify all seven edited/muted sounds remain silent after tails settle, edits persist after release, and the kick can be unmuted. The displayed Snake trace agrees with actual playback across all six faces.
- Chromium touch checks pass tap, row drag, routing, pairs, drift timing, two-thumb Wreck/Undo, bend drawing, kit preservation and reload. Layout assertions pass at 320×568, 390×750, 844×390, 1280×650 and 1440×940; the smallest measured front-face tile is about 41×40 px.
- A session exported through the preview's Share button replays through PRISM's build; two replays produce byte-identical WAV files.
- A 48-second original engine render measures **−3.24 dBFS peak**, **−15.44 dBFS RMS**, with zero non-finite samples. [Listen](https://float-box.tail2a183e.ts.net:8766/thumbs-prism/prism-take.mp3): Snake at 0:08; pairs and a bend at 0:16; sequential beat drift at 0:24; freeze and bass edit at 0:36; kick alone from 0:40.

Audio is measured, not heard by the agent. Real iPhone Safari touch/audio behaviour, sustained mobile GPU performance and FM-1 device performance are unverified. Headless checks use software WebGL and do not establish device performance.

## Credits

THUMBS, THUMBS 3D and their shared audio/gesture code: techno-firmware contributors, MPL-2.0. This variant preserves that license. Three.js: MIT, copied with its [license](../thumbs3d/vendor/LICENSE). Drum recordings: MckAudio / HenriCSHC, CC0; see the full [sample provenance](../thumbs/samples/CREDITS.md). Inter font license is copied alongside the font.
