# HANDS, a looper inside TENEMENT

https://bbs.floatbbs.net/tm/pocket/hands/ . TENEMENT's own sound core with a looper for the hands in it. It was made as a page by itself so the looper could be felt first.
TENEMENT's phone page has it since 2026-12-29 (`pocket/tenement/loops.js`); the FM-1 has a smaller one (below).

Asked for by lf1m, 2026-12-29: loops that keep recording, "so you can use it as a looper to build up multiple changes"; in order or
randomly; noodle dials and held keys too; "full screen/maximized loop view"; "should be easy to delete an automation/etc"; a mutate mode.

| On the page | What |
| --- | --- |
| Rec on an empty loop | an empty loop stands at its start. Rec counts to the next bar (● in 3) and it begins there, at step 1; what you hold on that bar goes in from the start. Emptied while Rec is lit, it does so again |
| Rec on a loop with something in it | records from wherever it is, and goes round and round. A dial not used yet gets a layer; one that has one is played over only while it is touched |
| ‹ a preset › with Rec lit | put into the loop at that moment, with every value of that part of the sound. It holds until the next one; the last holds over the loop's end. Over a caught loop the first one takes the place of what was caught of that part of that sound, all the way round (Undo has it back); the next go in among each other as ever. In the open loop each part of a sound (Voice, Envelope, LFO, Pattern) is a row, and each preset in it a block, as long as it holds |
| ‹ a block › | drag it to another place among its neighbours, or drag the edge between two. Tap it: what it is made of, a line for each dial. While it is open its sound is in front and the others are further back. That is only for listening: no dial, mix or catch knows of it, and closed, all is as it was. Draw along a line and the block is "bent": here, and nowhere else, the preset stays as it is. A tap makes a line level. Another preset in its place, Split, As it was, Delete. With the keys: left and right move it, Delete takes it out. Below: how one goes over to the next, in this loop: cut, over a beat, over a bar, or all the way. What has no way between two values (another kind of voice, an LFO's shape) switches |
| A choice (LFO's Shape, Moves) with Rec lit | stays where it was put; only sweeps go round |
| The numbers | sixteen loops; the second eight come into sight once the first are used. Tap: that one next, on the bar |
| bars, speed | 1 to 16 bars; 1/4, 1/2, 1 or 2 times, for this loop or all of them at once (All). Held keys stay as short as they were played, whatever the speed |
| Next, Under, Once | takes turns; goes on under the others; comes when its number is tapped, or every so many turns, and leaves |
| Stay, In order, Wander | what the Next loops do after 1, 2, 4 or 8 rounds |
| Mutate | how far each move strays, always from what was made. Keep: this variation is the original now |
| How much | how much of the loop there is, for a loop that should nudge a preset and not take it over. Amount: at 100% it is as you made it, at 30% it goes a third of the way from the preset. Chance: how often it comes, thrown anew each beat, bar or round; when it does not, that stretch is the preset. A held key counts from 50% up. All of it, always, is the start |
| the row of steps | in the open loop, up to 16: tap or drag over the ones to skip, and the preset plays there. × at the end: all back on |
| Reset, Reset both | under the big pads: the dot goes back to where the preset has it (the small cross), and what any loop here does to it is gone. Undo brings that back. In TENEMENT two taps on a pad do it too |
| Whole loop | under the big pads: where the dot is now holds for all of the open loop; no finger has to |
| Catch the last bars, Catch round | a new loop of what was just done without Rec; or of all that was heard, if the hands did nothing, or a sound was thrown or put out and back in those bars; as many bars as it says (- and + beside it; the open loop's own length is up at "Loop 4"); the round that has just gone by, Mutate's doing in it |
| Erase | held with a dial or a key: what goes by is wiped |
| Find | then touch a dial, a key or a sound: its row |
| Open | a row for each thing that moves. Swipe left or ×: gone. Tap: large, to draw, wipe, turn down or upside down, shift, smooth, lock, switch off, lift out |

A dial turned on a sound that is off brings the sound back; a loop never does. A hand always wins over a loop; let go, and the loop has it again. A loop stays with the scene it was made in. It is all kept in the browser.
Undo goes back 16 steps. When a sound is swapped its dial's move goes to the dial that matches, or sleeps until the sound is back.

`hands.h` (in `sketches/tenement`) is the looper: 32 points a bar, no malloc, no libm, the same for any block size. `page.c` is the page's way in, `worklet.js`
runs it. The buttons, the open loop and their look are `pocket/tenement/loops.js`, the one TENEMENT's page uses: change them there, for both. `index.html` has only what is HANDS' own (pads, dials, keys, scenes).
`build.sh` needs clang and wasm-ld and no Emscripten.

    pocket/build.sh hands
    node pocket/tests/hands.mjs URL [shots folder]           # touches, in a phone-sized browser; about a minute
    sketches/tenement/tests/hands_test.c                     # the looper without a page

## On the FM-1

The same looper with smaller tables (the pages are built with `-DTN_ROOMY`), in place of PERFORMANCE's old four loops.

| | on the pages | on the FM-1 |
| --- | --- | --- |
| things recorded, in all loops together | 72 | 40 |
| bars of movement | 512 | 192 |
| held presses | 192 | 96 |
| presets in loops | 96 | 40 |
| what Catch the last bars remembers | 1024 movements | 384 |
| Undo | 16 steps, the page's own | one, there and back (in the pool) |

| Button | Does |
| --- | --- |
| REC, in PERFORMANCE, NOODLE and THE LOOP | records, layer over layer (a new loop begins on the next bar: REC IN 3): the big dials, a sound's own dials, the levels, the held keys. Again: it only plays |
| REC, held | catches the bars just played as a new loop, whether REC was lit or not |
| OCT-, OCT+ | the loops as they were; put back (in PERFORMANCE and THE LOOP, and in NOODLE while REC is lit) |
| SEQ, in PERFORMANCE | THE LOOP: all eight on top, the open one's lines under them. SEQ again: out. In NOODLE, SEQ twice |
| SEQ, just after turning a dial that goes round | its own line, in any mode |
| GLO, and again | all of them wait, or go round |

In PERFORMANCE, SEL held and white 13 to 16: that dial goes back to where the preset has it (the small cross on the pad), and no loop here pushes it any more. The same keys do it in COFFEE TABLE without SEL.

On THE LOOP, SELECT walks down the lines; the first place is the loop itself, the second HOW MUCH OF IT: knobs AMOUNT, CHANCE and EACH (what a throw is for: a bar, a beat, a round), and the white keys are its steps, lit where the loop plays and dark where the preset does. A preset picked while REC is lit is a line too: there knob 1 is GLIDE (CUT, 1 BEAT, 1 BAR, ALL) for every preset in the loop, and white 16 deletes that one.
A dial turned on a sound that is off brings it back.

| | the loop itself | a line |
| --- | --- | --- |
| the four knobs | BARS, SPEED, MUTATE, AFTER (stays, in order, wanders) | AMOUNT, LATER, SMOOTH, LOCK |
| white 1 to 8 | the loops. A ONCE loop's key, when it is open: it comes on the next bar | the same |
| white 9, 10, 11 | goes round, UNDER, ONCE | the same |
| white 12 | KEEP: this variation is the original now | it rests, or moves again |
| white 13, 14, 15 | speed 1/4, 1/2, 1. The same key again: all eight loops | the same |
| white 16 | empty the loop | delete the line |
| ARP | | lift it out, into a loop of its own that comes ONCE |

Not there: drawing (no finger on the glass), Whole loop, Erase, Every so many turns, how many rounds before the next, and loops kept while it is off.

**Play this on in TENEMENT** (the Scenes sheet, once there are loops) opens all of it there as it is now, in the six-sound page with every mode. It stays here too,
and TENEMENT's own loops wait: its Sound sheet has `Back to your own`.
