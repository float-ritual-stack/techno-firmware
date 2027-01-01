# THUMBS

A cube to play with one thumb on the walk home. Six sides, six sounds; a side's sixteen tiles are its bar, and a lit tile is a hit.

| Do | What happens |
| --- | --- |
| Drag a row or a column | It turns with the finger, a tile at a time, and its hits move in time |
| Flick it | It goes round the corner: its hits land on the next side and play that side's sound |
| Tap a tile | Lit, or not |
| Press and stay | The side is a pad for its sound: left darker, right brighter; down short and close, up long and far off |
| Tap a sound | The cube turns to it. Tap it again: off and on. The kick is off and on |
| Drift | What is flicked keeps turning, a tile a bar |
| Mix, Solve | A bar of turns; and back the way it came, landing on a one. Solved already, Solve is Fresh: as it came out of the box |
| Next | Another of the six cubes, on the next beat. Each stays as it was left |

Left alone for twelve bars it turns one row now and then, and turns it back. The kick is no part of the cube, so no flick can lose the floor.

- `cube.h` the cube: 96 tiles, 12 rings of 16, and a log of turns to undo. A ring at the edge does not turn the side beside it.
- `kits.h` the six cubes. `page.c` the sound, on the kit (`parts/k_*.h`), and what the page may call. `worklet.js`, `index.html` the page.
- `pocket/thumbs/build.sh` needs clang and wasm-ld only. `node pocket/thumbs/tests/cube.mjs` checks the rules and measures the sound (`--loud` each side
  alone, `--wav DIR`); `node pocket/tests/thumbs.mjs URL OUTDIR` plays it with a finger and takes pictures.
- iOS can lift a resting finger and put it down again some 17 ms later. A touch within 80 ms and 24 px of a lift is the same finger (`AGAIN`, `NEAR`).
