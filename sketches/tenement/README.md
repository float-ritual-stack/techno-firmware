# TENEMENT

One groovebox out of the toys. Six sounds (kick, low, dust, voice, metal, air), eight scenes with four takes each, and four ways to be with it.
Which of the four you are in is one variable in one table, and it is always on the screen, in its own colour.

| Mode | What it is for | What moves by itself |
| --- | --- | --- |
| GENERATIVE | leave it on | each sound leans toward a relative made by the same generator and comes back; at a line of eight bars one is swapped. The kick never leaves |
| COFFEE TABLE | the place the scene is, with four dials in it, other ones in every scene | nothing; left alone for 45 seconds, the dials wander a little |
| NOODLE | one sound at a time: its voice, envelope, LFO, pattern | only its own LFO |
| PERFORMANCE | keys that do something while they are held, and dials that go round | the loops you recorded |

Hold SEL and tap HOME for the next one. Leaving GENERATIVE keeps what you were hearing: it becomes the take in your hands (OCT- goes back).

**Presets have presets.** PRESET is the scene and ALGO the take in it. On a page about one sound the same two knobs are that page's: EDIT, the
generator and its presets; ENV, short or long and which; LFO, what it moves and how; SEQ, whose patterns and which. Hold SEL there and they are
the scene's again. SAVE on EDIT, ENV or LFO makes what you have one of yours, and ALGO flips through it with the rest; anywhere else, SEQ too, SAVE
keeps the take, in the place of the one it came from.

**One sound alone.** Hold its black key for a third of a second, in any mode, and it stays alone until the key is pressed again; in NOODLE, pressing
the key of the sound in hand does it too, and it goes along when another sound is picked. On the phone: hold a sound's button, or tap it twice in
Noodle, and `Solo: KICK` in the corner ends it.

**Just the picture.** Hold HOME: six windows, each with its sound's own look, and no words; a sound that is solo has the whole screen. Every knob and
key still plays. HOME again, or a button with a page of its own, brings the dials back. On the phone: the four corners at the top, and a tap.

**The thin ring round a dial** is there when something else moves it (an LFO, one of the four dials, the wandering, a loop): the ring is how far it has
been lately, its dot where it is now; the dial itself stays where it was set.

**No dial waits for another.** Turning an envelope's ATTACK, HOLD or FADE opens it (LEFT to 0), an LFO's RATE, SHAPE or MOVES gives it a depth, and
a few of a voice's own do the same for the one they need (`WAITS` in `core.c`). `FAR` there says which dials reach further than the kit's. An LFO can
move any dial its sound has on EDIT, or its LEVEL. Some dials are read only as a hit begins (the kick's TOP, DROP and HOLD; `STRUCK` in `core.c`), and some
sounds are over before an LFO gets anywhere: there it has a place for each hit, on the clock while three hits or more fit in a round, else counting hits. What the envelope shapes is how loud each hit is, over its own length.

| Where | What |
| --- | --- |
| `modes.h` | the machine: eleven states, ten events, where each leads, and what may move by itself in each. Included by the core, the app, the phone page and the test |
| `core.c`, `core.h` | the layers a value goes through: the take in hand, the weather, the four dials, the LFO, a held key. The takes, the loops, undo, the diary |
| `scenes.h` | the 32 takes, by the kit's names for its cuts and phrases |
| `app.c` | the FM-1: its first comment lists every knob and key |
| `tests/picture_test.c` | every state with every event; the diary; undo to the byte; every preset of every voice sounds; loops; what an LFO does to each hit |
| `tests/basic.txt` | the host simulator's script, with the screens |

HOME twice is WHERE IT HAS BEEN: every state the machine was in and what moved it, newest first.

What came from where: QUARTERS, the dials that loop what a hand did; SMEAR, the hats from the tiled room; SINE WALL, PLATTER, SWEATBOX, WOE,
NOCTURNAL and GNOMON, the cuts and phrases (through `parts/`); THUMP, the kick's own page; COFFEE TABLE MODE, the four dials and the wandering;
SCAB, that it goes back to where it was by itself; OFFCUTS, that things are taken away as often as added.

It saves at flash 0xC0000. Its phone version is `pocket/tenement/`, the same core.

## The scenes' own four dials

`dials.h`: every scene names its own four (LOW TIDE has TIDE, DRIPS, PULL and FOG; BUNKER has WEIGHT, SLABS, HATCH and HALL), says what is at
their two ends, and what each end does to the sixteen things a big dial can move (`A_CROWD` to `A_AIR` in `core.h`). Every take starts them where it
wants them (`START`), and undo, KEEP and two taps on the phone go back there. `world.h` draws the eight places; the phone's are in
`pocket/tenement/worlds.js`. A dial there is something in the picture: the water, the thumb, the door.
