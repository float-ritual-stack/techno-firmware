# OVERPRINT 01 — playable build

Historical report for the first prototype, built on 20 December 2026. **Current home: `techno-firmware/overprint/`**, corrected on 22 December; see [RELOCATION.md](RELOCATION.md). The earlier placement in saver was a misunderstanding of the reference. Source reference: saver `5c425de55490135dd2435767956ed6acae013e2a`. The first preview identified itself as **OVERPRINT 01** at `/hello` and **01 / A DRAWING INSTRUMENT** on screen. No hardware was flashed, and no OVERPRINT route was published or exposed through Tailscale.

## Play now

The host is running on **http://127.0.0.1:8810/** on float-box, managed by the transient user service `overprint-preview`. It survives this tool session but is not installed to start at boot. Stop it with `systemctl --user stop overprint-preview`; start manually from the checkout with `bun overprint/server.ts`.

From the laptop, leave this SSH tunnel running:

```sh
ssh -N -L 8810:127.0.0.1:8810 evan@float-box.tail2a183e.ts.net
```

Then visit **http://localhost:8810/**. Start with keyboard and mouse. The [README](README.md#your-first-minute) gives the complete first-minute path: DRIFT zero, A alone, PHRASE ALONE, `1 2 W E D S X`, KEEP, FOLD, SLIP, interference, seven- and eleven-second movement recordings, AGAIN.

The terminal starts with `bun tty/saver.ts --overprint --text`. A terminal or browser output window can follow the same live session. It can show the mix, either source, a crop, or decaying impressions.

## What is playable

- **Hitomezashi, Canopy, Loom**, each with eight specific controls, four macros and phrase transformations. Five ink palettes. Row/column starting bits are available on Hitomezashi; the initial selection falls within its visible cloth. Other bit addresses can belong to offscreen regions.
- **Two independent decks**, six geometric mixes, and a third-drawing isolation control. Hidden decks continue to evolve. The same portable renderer produces cells for browser, terminal and frame export.
- **Sixteen-point phrases** drawn by keys, mouse/touch or MIDI; folding, rotation, tiling, outline echoes, hatching, masks and one-point mutation.
- **Independent movement loops** with millisecond input timestamps, interpolation through hesitation, reverse, speed, erosion and overdub. Manual control takes ownership. LET GO releases it explicitly.
- **HOLD, KEEP/AGAIN, GHOST, TEAR, BREATHE, STRIP, ECHO and FUCK IT**. One exact KEEP bookmark; four retained impressions, with at most two drawn as ghosts. The player's parameter baseline is separate from machine deviations.
- **Gentle autonomy**, simulated 122-BPM kicks, MIDI clock, semantic musical events and opt-in Claude Code session pulses. Local HTTP, WebSocket and Unix-socket controls use the same validated action vocabulary as the player.
- **PNG, composition JSON, timed-action performance JSON and PNG frame sequences**. Fullscreen and clean output windows remove the controls.

## The example performance

[Watch the 60-second recording](artifacts/overprint-one-minute.mp4), inspect the [contact sheet](artifacts/contact.png), or open the [reproducible performance](artifacts/demo/performance.json) in the instrument. Video: H.264, 1024×768, 12 fps, exactly 60 seconds. It contains original generated geometry and no audio.

| Time | Intervention |
| --- | --- |
| 00:00–00:04 | Seven dots become the original angular phrase; KEEP. |
| 00:05–00:08 | A hand turns FOLD. |
| 00:09–00:11 | The phrase becomes a window; the second field enters through DIFFERENCE. |
| 00:12–00:19 | Record seven seconds of SLIP, including a 1.5-second hesitation. |
| 00:19–00:30 | Record eleven seconds of FOLD against the first loop. |
| 00:31–00:39 | Reverse FOLD, expose an impression, LET GO, bring Loom into the other deck. |
| 00:39–00:48 | No further hand input; loops and autonomous deviations continue. |
| 00:48 | AGAIN recalls the exact original phrase and holds it. |
| 00:53–01:00 | Strip back to three points and leave the small mark alone. |

The PNG contact sheet and live-browser screenshots were inspected visually. The simple phrase remains identifiable through the folds and exact return. The restrained colour/line weight is a deliberate starting point; a test detecting changed cells does not establish that every position is aesthetically satisfying.

## Checks completed

| Check | Result and boundary |
| --- | --- |
| Existing drawing tests plus new engine tests | **107 passed**: 96 existing, 11 new. Deterministic replay across differently batched clocks, resize without state mutation, exact hold/recall, 7/11 loops, reverse/overdub/manual ownership, MIDI byte mapping, six different mixes, damaged-import rejection, zero DRIFT and seventh-kick changes. |
| Claude plugin tests | **4 passed**, including actual pane rendering and timed animation. |
| Strict OVERPRINT TypeScript | `bun run --cwd overprint check` passed. |
| Existing snapshots | **12 byte-identical outputs** before/after extraction: Unicode HTML, Kitty HTML, glow PNG and pixel PNG for Hitomezashi, Canopy and Loom at seed 4242, 100×36, time 20 s. |
| Control ranges | **48 instrument/parameter combinations**, sampled at 0, .45, .50, .55 and 1 on a 160×80 cell output. All changed at the ends and within the .45–.55 region, measured in actual glyphs/rounded colours. All four main knobs changed at every adjacent sample. Five detailed-control sweeps had one unchanged middle interval: stepped starting bias, stepped echo count on each instrument, and disturbance width at this cell resolution. DRIFT was allowed 16 seconds to act. The sweep found and corrected a mirrored FOLD dead range and weak middle response in mirror tension. |
| Aspect ratios | All three at **23×11, 120×13, 36×50, 180×60 and 211×55**: bounded colours, supported single-width glyphs, nonempty output. More sizes were covered by the existing suite. |
| Real browser | Chromium: actual keyboard phrase, visible default stitch flip, context-specific controls, canvas-pixel equality after AGAIN/HOLD, a recorded/reversed movement, PNG/JSON downloads, clean second output, desktop-to-390×844 resize without state loss or horizontal overflow. **No page errors**. |
| Real terminal | PTY input and Unix socket actions, batched arrow-key input, **80×24 → 120×40** resize with preserved state, opt-in tool pulse, Ctrl-C restoring the screen and removing its socket. |
| Long duration | **Two simulated engine hours**, not a two-hour physical installation: hidden deck advanced, owned INK stayed at .72, retained memory stayed at four impressions or fewer and serialized state below 40 KB. |
| Frame replay | Saved take replayed through the generic renderer to 12 PNGs; supplied video verified with ffprobe. |
| Plugin validation | Passed with the **same baseline warnings**: two strict-type diagnostics in existing `pen.ts`, missing license metadata and icon for plugin-directory submission. No license was invented. |

Detailed evidence is in `artifacts/tests.log`, `plugin.log`, `types.log`, `validate.log`, `control-response.json`, `browser-check.json`, `terminal-check.json` and `preserved-check.json`. Tests that mutate a live host are explicitly marked in the README.

## Hardware and practical limits

CTL-1 defaults were verified from source and its manual at `57fac24b5c1c6f1d013f655cdc703e17ca0120f9`: **bank C CC16–19**, **bank D CC20–23**. The C bank controls INK/FOLD/SLIP/DRIFT. D controls crossfade, forgetting, selected loop speed and selected detailed parameter. Chrome/Edge Web MIDI, an input/channel selector and lowest-white-key calibration are provided. Physical USB enumeration, device key layout/transposition, latency and the actual FM-1 knobs remain unverified here.

There is **no new controller firmware**, simplified FM-1 geometry display, hardware flashing, actual audio analysis or live FETCH event bridge. FETCH and CTL-1 are different firmwares. The musical event API, internal simulated source and MIDI clock are the integration boundary. Kitty protocol/raster generation was checked, but no physical Kitty terminal or projector was viewed.

Autonomy applies timed, restrained rules; it does not judge beauty or select its own KEEP moments. The memory is bounded geometric impressions, not a persistent framebuffer or an unlimited composition library. State lives in the running process; use SAVE COMPOSITION before stopping it. Rendered cells replay deterministically in this build, while exact pixels can differ between terminal glyph rasterisation and browser fonts.

The assessment and reuse decisions are in [ASSESSMENT.md](ASSESSMENT.md). Existing saver modes remain available, and this work made no changes to the techno-firmware checkout or its running previews.
