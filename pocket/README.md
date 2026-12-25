# Pocket

A toy played with fingers on a phone: https://bbs.floatbbs.net/tm/pocket/quarters/

The firmware is the toy's own, all of it: its sources are staged and built for the browser as `make sketch-web` does, with
`NAME/web.c` compiled in beside them (fm1-base's `APP_WEB`). Only the way in is new. Asked for by lf1m, 2026-12-25: "like a experience
designed for mobile, not a fatter select wheel". So nothing here is a knob, a button or a page of the FM-1.

## QUARTERS

| Fingers | What |
| --- | --- |
| Draw in a square, lift | that is a take: no REC. It goes round at a quarter of your speed. Two thumbs in two squares are one take, which ends with the last. A flick, however quick, goes round too |
| Tap a square | its loop waits, or goes on; in a square without a loop the dot goes there |
| Fresh | everything as it came. Undo brings yours back, after a reload too. The first screen offers the same when something was kept |
| Press and stay | the loop is caught there (the FM-1's white keys); drag it along its line |
| Two fingers in a square | move the whole loop; stretch it or shrink it (SIZE) |
| A square's speed | slide it; tap it for backward, to and fro, jumps |
| A square's name | what it moves, on a sheet over the other half, so the square stays in reach |
| The middle | tap: all four start over on the next one. Slide: all faster, all slower |

A texture lies in every square (lf1m, 2026-12-25: "what about if we used some of the textures from textures.dev ... animated and moving in
response"). It gathers where the square's dot is, heaves when that square's sound does (`LIT`), and lies flat when nothing sounds. The six
are Swell, Ripple, Cells, Cubo, Rip and Lift, chosen in a square's sheet; `quarters/textures.js` has them on the page's canvas, not as the
React and SVG components they come as: four of those at once is too much for a phone that makes the sound too. **Ripple, Rip and Cubo are
Textures Pro**, licensed to lf1m's account: keep the notice at the top of that file, and leave them out if this folder ever goes public.

The loop is a mask over it (lf1m, the same night: "after lifting the finger the drawn path fades out so just the pattern remains ... spots of
the pattern touch change colours like a mask"; then "a colour gradient to represent time", "not even have the dot display after awhile"). Where
the line ran, the texture has other colors, from the start of the take to its end (`TIME`), brightest where the loop is now. The line is
there while a finger is, and fades in 1.3 s; a square on Plain keeps it. The dot goes when its square has had no finger for 8 s (`AWAY`). The texture is drawn again inside the line's
shape (`wide`): a second canvas to cut on took seven times as long.

It saves by itself, as the firmware's SAVE does, in the browser; the FM-1's page keeps its own. A finger is finer than a knob's
hundredths, so `web.c` puts its place straight into the pane's `hand`; the takes, loops and sound are the core's.

## Another toy

`NAME/web.c` (what the page may ask, and what it draws from), `NAME/worklet.js`, `NAME/index.html`. The way in should come from what that toy
is about: QUARTERS is a hand's movement, so here it is drawing.

## Build, check, publish

    pocket/build.sh quarters                                          # build/pocket/site/quarters
    python3 -m http.server 8000 --directory build/pocket/site         # in another terminal, for the next one
    node pocket/tests/fingers.mjs http://localhost:8000/quarters/     # real touches, several at once, in a phone-sized Chromium
    LONG=1 node pocket/tests/fingers.mjs http://localhost:8000/quarters/   # only the take that fills the tape: 45 seconds
    pocket/publish.sh quarters ~/projects/techno-firmware/site        # on float-box, from a worktree of its own
