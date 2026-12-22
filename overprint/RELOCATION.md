# OVERPRINT belongs in techno-firmware

On 22 December 2026 Evan clarified that `techno-firmware` is the container for these related instruments. Saver was a reference for the kinds of visuals, not the destination for OVERPRINT.

The app's canonical location is now **`techno-firmware/overprint/`**, alongside `fetch/`, `wiggle/` and `underpass/`. WET INK remains OVERPRINT build 03. This move changes repository layout, not the sound or visual algorithms, and does not add native device firmware.

- The complete app, editable compositions, rendered examples and local evidence moved together. Generated outputs, installed dependencies and build bundles remain ignored.
- A few helper files are included locally under `vendor/saver/`, with [provenance and credits](vendor/saver/NOTICE.md). Runtime and build imports stay within OVERPRINT. A saver checkout is not required.
- `bun overprint/cli.ts` is the independent terminal entry point. Its input, rendering, following, resize and event behavior use the existing OVERPRINT adapter and credited renderer.
- Browser checks have a checked-in initial composition under `fixtures/`, rather than depending on ignored demo output. The package's test command now runs the 13 OVERPRINT tests; saver's 96 unrelated tests stay with saver.
- Current instructions are in [README.md](README.md). The older reports retain their historical results and are marked accordingly.

The local preview keeps port 8810 and the same build identifier. Its service working directory is the techno-firmware checkout. The live composition and prior performance log are backed up before switching the service, then the scene is restored and checked. Saved states and traces use the same schema and remain compatible.

The mistaken saver integration has been removed after checking the new app. The original source and the prior saver diff are retained outside both checkouts in `~/.cache/overprint/relocation-20261222-142456/` for recovery. Evan subsequently requested source commits and a push for both OVERPRINT and FETCH. Generated artifacts remain local; firmware flashing and release publication remain separate.

Validation: the 13 OVERPRINT tests, TypeScript check, browser interaction checks and terminal resize/input checks pass. Across six studies, three views and two surfaces, all 36 before/after renders are byte-identical. The live preview's composition was restored and checked. Saver is clean again and its original 96 tests pass.
