# THUMBS

A cube to play with one thumb on the walk home, or with two. Six symbols, six sounds; a side's sixteen tiles are a bar, all six sides play at once, and a lit tile is a hit.

| Do | What happens |
| --- | --- |
| Drag a row or a column | It turns with the finger, a tile at a time, and its hits move in time |
| Flick it | It goes round the corner and a step on: its hits keep their sounds and play at another time. (With Side on: it goes round the corner, and they play that side's sound) |
| Tap a tile | Lit, or not |
| Press and stay | A pad for the sound of the tile under the thumb: left darker, right brighter; down short and close, up long and far off. A sound that is off is heard meanwhile |
| Two thumbs | Each does its own job. While one wrecks or bends, the other lights tiles, turns rows, or puts a sound off and on. What is tapped during a wreck is part of it: Keep keeps both, Undo takes both back |
| Symbol, Side | What a tile sounds like: the symbol it carries, wherever it lands, or the side it is on. The switch moves nothing, and the tiles show what they play |
| All, Around, Snake, Mine | The path. All: every side at once, a bar each. Around: one line round the cube, a row at a time, then under and over it. Snake: back and forth over a side and on to the next. Mine: the tiles you tap, in that order; tap one again and it is off the path |
| Order | Only in Mine. Tap it, and taps make the order until Keep or Undo; with none yet it is on by itself. The rest of the time taps light tiles or put them out, and the order stays; one that is out is a rest |
| Tap a sound | The cube turns to it. Tap it again: off and on. The kick is off and on |
| Drift | What is flicked keeps turning, a tile a bar. Switched on, the rows give a little: they wait for a push |
| Hold Wreck, slide up into the cube | The rows and columns the thumb crosses are pulled along, and the beat it rests on repeats. Let go, and it stays wrecked, and Drift, New and Solve make room for Keep and Undo. Undo is the cube from before, on the next beat. They wait; turn or tap anything else, and it is kept |
| Tap Wreck | Nothing moves. The rows wobble, to say that it wants to be held |
| The two arrows | The buttons swap sides, for the other thumb; on its side, the whole layout does |
| Solve | Back the way it came, landing on a one |
| New | An empty cube, home, its sounds as made, quiet but for the kick. Again, before anything else is moved: the old one back. On a cube emptied by hand: as it came out of the box |
| Drag or flick the small cube | It rolls, and the side that comes to the front is the one to play. A tap on one of its sides goes there |
| Bends | The second cube, under the same thumbs. Draw along a row: up from the middle is brighter and longer, down darker and shorter, for the hit on that place. Flick a row to throw it, or pull it by its edge; the tiles stay where they are. New makes it flat, and again brings it back. Hits is the first cube |
| Sounds, Kits | Sixteen tiles of whole kits: 808, 909, Dirt, All hats, four more of ours, and what each cube came with. A tap puts all seven sounds on, and what is lit, bent, loud and its path stay. The last tile is Mine: the kit you put together yourself, kept when a whole one goes over it |
| Sounds, the other shelves | What each side plays, and the kick. Pick one below, then tap a sound: it sits there from the next 16th on, and is heard. A flick goes to the next shelf (Kicks, Hats, Drums, Notes, and Samples: three pages, tap it again for the next). Any sound can go anywhere, a tom in Air or six hats at once; the mark and the name follow the sound, the color stays with the side, and no tile moves |
| In Sounds, drag one of the seven below | Onto another: the two change places, each as bent and as loud as it was. Up or down: louder, softer |
| In Sounds, press and stay | Bends the sound picked below. For the kick, left is lower and right higher, down short and up long |
| In Sounds, New | The cube's own sounds; again, yours |
| Stop | It stands still, and the session is there to share as a file or to copy as text; the one before it too. Nothing leaves the phone by itself |
| Next | Another of the six cubes, on the next beat. Each stays as it was left |

Nothing turns that a hand has not turned: only what was flicked with Drift on goes on. The kick is no part of the cube, so no flick can lose the floor.

- `cube.h` the cube: 96 tiles, 12 rings of 16, and a log of turns to undo. A ring at the edge does not turn the side beside it.
- `path.h` which tile is next. `kits.h` the six cubes. `page.c` the sound, on the kit (`parts/k_*.h`), and what the page may call. `worklet.js`, `index.html` the page.
- `sounds.h` the shelves: which sounds, how loud, and how long, so that each is as loud in one place as in another.
- `pcm.h` plays a recording in a lane of the kit; `samples/` has the recordings (drum machine recordings by MckAudio (HenriCSHC), CC0: `samples/CREDITS.md`) and
  `pack.mjs`, which the build runs to make a table for the C and one file a kit, fetched when a kit is worn or the shelves are open.
- `pocket/thumbs/build.sh` needs clang and wasm-ld only. `node pocket/thumbs/tests/cube.mjs` checks the rules and measures the sound (`--loud` each side
  alone, `--wav DIR`); `node pocket/tests/thumbs.mjs URL OUTDIR` plays it with a finger and takes pictures.
- iOS can lift a resting finger and put it down again some 17 ms later. A touch within 24 px of a lift, and 80 ms (40 after a touch shorter than 200), is the same finger (`again`, `NEAR`).
- Every side plays at once, and shows it: a side round the corner lights its whole edge when it hits, the sides behind shine through the small cube (`shine`),
  and the step runs on every side of it.
- Safari's page zoom is kept for a whole site. At 50% a phone says it is 880 wide; `fit` makes every size (rem, and `pt` in the picture) as big as that asks for.
- Each finger on the cube is its own `Finger` in `fingers`; two on the same row, and the later one waits. A phone makes no click while another finger is down, so buttons go by `press`.
- Around and Snake are 96 tiles, six bars, and most of them dark: they pass over a beat with nothing lit (`path.h`). In Mine the way between two tiles is the
  time between them, a 16th when they touch and up to a beat, and it starts again on a beat. A path is made of places: a turn brings other tiles onto it. Wreck's Undo and New's second tap bring the path back too.
- Each sound has a mark as well as a color (`MARK`): lines, slashes, ring, cross, diamond, waves, and a dot, a bowl and an X for kicks, toms and snares.
- While it is wrecked the page plays a copy of the cube (`bent` in `page.c`): the cube that is saved has none of it until the thumb lets go. Then the two change places, and the copy is what Undo puts back.
- Wreck snapped home on letting go for its first evening, with a Keep to have the mess back. Evan: "very confusing". What a hand has done stays until a hand undoes it.
- A loose metal (LOCKER, MAIN PIPE) is shaken by every kick and rattled on for half a minute after its last hit; `loose` lets the kick shake it only while its side has hits, and a fifth as much as in the kit: shaken in full, LOCKER was 16 dB more hiss than its own hits.
- With Symbol, one of a sound's tiles can meet another on the same step. The harder hit plays there, the other one half a step later and softer (`second`), so neither is lost.
  A turn of exactly four would put every tile back on its own step and change nothing to hear, so a flick, Drift's and Wreck's whole sides go five.
- A session is what was kept at the start and every message since, with its block of sound (`pocket/tenement/session.js`, as TENEMENT and HANDS). `node tools/session.mjs FILE [--wav OUT] [--all]` plays it
  again to the sample and says what the hands did. Its first line names the build and the commit; on another build the hands are the same and the sound may not be, and the tool says how to have the old one.
- No button changes its name, and nothing says in words what the tiles already show.
