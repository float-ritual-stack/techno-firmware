# QUARTERS

Four panes, two knobs a pane, and what your hand does goes round and round, at a quarter of the speed you did it at.

A pane is two values, one across and one up. Knobs 1 and 2 have one pane, 3 and 4 the one beside it; SELECT swaps to the other two.
Press REC, fiddle, press REC: every pane your hand touched repeats the move. It is the knobs that are recorded, not the sound, so a slower
loop is a slower hand and the beat stays where it is. Each pane has its own loop, its own speed (1/16 to 8 times) and its own way of
going round (on, back, to and fro, jumps), so four short fiddles drift apart unless GLO's LOOPS is set to BARS.

| Where | What |
| --- | --- |
| `core.c`, `core.h` | the sounds (`parts/k_play.h`'s band), the tapes, the six grooves |
| `app.c` | the FM-1: its comment lists every knob and key |
| `tests/picture_test.c` | the tapes' test: a quarter of the speed is what the hand did, no jump at the seam, undo (`make sketch S=quarters`) |
| `tests/basic.txt` | the host simulator's script, with the screens |

A dial's middle is the groove as it was made. (Except a drive that is off in the groove: in a pane it goes up from the very bottom.) A take is at most 35 seconds of hand. Turning a knob on a loop that goes round moves the
whole loop. It saves the panes, the loops (thinned to 256 points) and the dials at flash 0xC2000.
