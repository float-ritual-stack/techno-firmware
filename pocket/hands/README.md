# HANDS, a looper inside TENEMENT

https://bbs.floatbbs.net/tm/pocket/hands/ . TENEMENT's own sound core with a looper for the hands in it. It was made as a page by itself so the looper could be felt first.
TENEMENT's phone page has it since 2026-12-29 (`pocket/tenement/loops.js`); its firmware is built without it (`TN_HANDS`) and plays what it played.

Asked for by lf1m, 2026-12-29: loops that keep recording, "so you can use it as a looper to build up multiple changes"; in order or
randomly; noodle dials and held keys too; "full screen/maximized loop view"; "should be easy to delete an automation/etc"; a mutate mode.

| On the page | What |
| --- | --- |
| Rec | goes round and round. A dial not used yet gets a layer; one that has one is played over only while it is touched |
| The numbers | eight loops. Tap: that one next, on the bar |
| bars, speed | 1 to 16 bars; 1/4, 1/2, 1 or 2 times. Held keys stay as short as they were played, whatever the speed |
| Next, Under, Once | takes turns; goes on under the others; comes when its number is tapped, or every so many turns, and leaves |
| Stay, In order, Wander | what the Next loops do after 1, 2, 4 or 8 rounds |
| Mutate | how far each move strays, always from what was made. Keep: this variation is the original now |
| Catch hands, Catch last | a new loop of what was just done without Rec, as many bars as it says (- and + beside it; the open loop's own length is up at "Loop 4"); the round that has just gone by, Mutate's doing in it |
| Erase | held with a dial or a key: what goes by is wiped |
| Find | then touch a dial, a key or a sound: its row |
| Open | a row for each thing that moves. Swipe left or ×: gone. Tap: large, to draw, wipe, turn down or upside down, shift, smooth, lock, switch off, lift out |

A hand always wins over a loop; let go, and the loop has it again. A loop stays with the scene it was made in. It is all kept in the browser.
Undo goes back 16 steps. When a sound is swapped its dial's move goes to the dial that matches, or sleeps until the sound is back.

`hands.h` (in `sketches/tenement`) is the looper: 32 points a bar, no malloc, no libm, the same for any block size. `page.c` is the page's way in, `worklet.js`
runs it, `build.sh` needs clang and wasm-ld and no Emscripten.

    pocket/build.sh hands
    node pocket/tests/hands.mjs URL [shots folder]           # touches, in a phone-sized browser; about a minute
    sketches/tenement/tests/hands_test.c                     # the looper without a page

## On the FM-1: worked out, not built

Bytes, by the compiler's own sizes (32 bit). Free now, by the last device build (PR 70): 23,772 of RAM, 24,540 of pool over the 8 KB that must stay.

| | as on the page | cut for the FM-1 |
| --- | --- | --- |
| dials recorded at once, in all loops | 72 | 40 |
| bars of movement | 512 | 192 |
| held presses | 192 | 96 |
| Catch hands remembers | 1024 movements | 384 |
| the looper | 41,168 | 17,360 |
| one step of Undo | 21,560 | 9,144 |

It takes the place of PERFORMANCE's four dial loops (8,192), so the cut one with one step of Undo costs 18,312 more. In RAM alone that leaves about 5 KB; with the Undo
copy in the pool, about 14 KB of RAM and 15 KB of pool. The page's size does not fit. Not measured: the CPU it takes, the room in flash for loops that are saved, a device build.

| Button, in PERFORMANCE | Does |
| --- | --- |
| REC | records, layer over layer; again: only plays. Held: Catch last |
| OCT-, OCT+ | Undo; put it back |
| the four knobs | the big dials, as now. NOODLE's pages record too while REC is lit |
| the held keys | record too |
| SEQ | the open loop, all 240 lines of the screen: its number and length on top, five rows under it. SELECT walks the rows, the white keys 1 to 8 pick a loop |
| SEQ, no row chosen | knobs: BARS, SPEED, MUTATE, AFTER (Stay, In order, Wander). PRESET: Next, Under, Once |
| SEQ, on a row | knobs: AMOUNT, SHIFT, SMOOTH, LOCK. ARP: lift it out. OCT- held: delete it |
| hold SEQ, touch a dial or a key | Find |
| SAVE, there | Keep |

Drawing stays the phone's: the FM-1 has no finger on the glass. There SEQ leaves PERFORMANCE for NOODLE today; from PERFORMANCE it would open the loop instead.
