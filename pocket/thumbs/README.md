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
| Hold Wreck, slide up into the cube | The rows and columns the thumb crosses are pulled along, and the beat it rests on repeats. Lift, and it is home on the next beat. Slide back down and lift on the button to keep it. Or tap Keep it, in Drift's place: it stays there, also when the cube is home, until a hand turns or taps something else |
| Tap Wreck | It does that by itself for a bar or so, and goes home. The same Keep it |
| The two arrows | The buttons swap sides, for the other thumb; on its side, the whole layout does |
| Solve | Back the way it came, landing on a one. Solved already, Solve is Fresh: as it came out of the box |
| Next | Another of the six cubes, on the next beat. Each stays as it was left |

Left alone for twelve bars it turns one row now and then, and turns it back. The kick is no part of the cube, so no flick can lose the floor.

- `cube.h` the cube: 96 tiles, 12 rings of 16, and a log of turns to undo. A ring at the edge does not turn the side beside it.
- `kits.h` the six cubes. `page.c` the sound, on the kit (`parts/k_*.h`), and what the page may call. `worklet.js`, `index.html` the page.
- `pocket/thumbs/build.sh` needs clang and wasm-ld only. `node pocket/thumbs/tests/cube.mjs` checks the rules and measures the sound (`--loud` each side
  alone, `--wav DIR`); `node pocket/tests/thumbs.mjs URL OUTDIR` plays it with a finger and takes pictures.
- iOS can lift a resting finger and put it down again some 17 ms later. A touch within 24 px of a lift, and 80 ms (40 after a touch shorter than 200), is the same finger (`again`, `NEAR`).
- Every side plays at once, and shows it: a side round the corner lights its whole edge when it hits, the sides behind shine through the small cube (`shine`),
  and the step runs on every side of it.
- Safari's page zoom is kept for a whole site. At 50% a phone says it is 880 wide; `fit` makes every size (rem, and `pt` in the picture) as big as that asks for.
- Each sound has a mark as well as a color (`MARK`): lines, slashes, ring, cross, diamond, waves.
- While it is wrecked the page plays a copy of the cube (`bent` in `page.c`): the cube that is saved has none of it until Keep.
