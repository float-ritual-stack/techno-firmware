# THUMBS 3D

The cube itself is what you play. Same sounds, kits and kept rules as [THUMBS](../thumbs/README.md), which stays as it is on its own page.
lf1m, 2027-01-01: "could we have like the 3d cube be the interactive thing"; "something from the future but still intuitive and playable".

Page: https://bbs.floatbbs.net/tm/pocket/thumbs3d/

## Playing it

| Hand | What it does |
| --- | --- |
| Drag a row or column | It turns with the finger, on any side you can see |
| Flick it | Its hits go round the corner |
| Tap a tile | Lit, or not. On a side at an angle: that side comes to the front |
| Press and stay | The sound is under the thumb |
| Drag beside the cube | It rolls |
| Hold Wreck, slide up into the cube | It is wrecked until you let go; then Keep or Undo |

- **The way across a side:** right, left, down, up, snake, zigzag, spiral, slant. The icons are drawn from the engine's own order.
- **How the sides take turns:** all six at once; 1 and 2, then 3 and 4, then 5 and 6; one after the other; round and round, a row each.
- **Drift:** All or In turn, by the Hit, the Beat or the Bar. All with Bar is THUMBS' Drift, to the sample. It begins with In turn and Bar.

## Files

| File | What |
| --- | --- |
| `page.c` | The engine: THUMBS' `page.c` with `THUMBS_3D` on |
| `owner.h` | Who may change what in the sound, and who wins. Read it before adding anything that moves |
| `plan.h`, `drift.h` | The order tiles are read in; when a drifting row goes on |
| `scene.js`, `glass.js` | The cube in three.js, and its shaders |
| `hands.js`, `sounds.js`, `sound.js`, `page.js`, `state.js` | Fingers; the sounds below and the shelves; audio and sessions; the page; what they share |
| `vendor/` | three.js, only the parts used (`make.sh` remakes it), MIT |

## Checks

    pocket/thumbs3d/build.sh                                       # into build/pocket/site/thumbs3d
    node pocket/thumbs3d/tests/plan.mjs                            # orders, drift, ownership and cross-talk, no browser
    node pocket/tests/thumbs3d.mjs http://SERVED/thumbs3d/ [DIR]   # touch, one and two fingers, and pictures
    node tools/session.mjs FILE                                    # a shared session, in words

## Traps

- A change in `pocket/thumbs/page.c` is a change in both. Outside `THUMBS_3D` it must not alter THUMBS' sound.
- Each module is loaded as `./x.js?b=BUILD` (build.sh writes it). One without it would be a second copy, with a state of its own.
- A mark's number reaches the shader a hair off after interpolation: round it before using it as an index.
- It draws fewer points by itself on a phone that falls under 45 pictures a second.
