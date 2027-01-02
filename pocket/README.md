# Pocket

A toy played with fingers on a phone: https://bbs.floatbbs.net/tm/pocket/quarters/ and https://bbs.floatbbs.net/tm/pocket/tenement/

The firmware is the toy's own, all of it: its sources are staged and built for the browser as `make sketch-web` does, with
`NAME/web.c` compiled in beside them (fm1-base's `APP_WEB`). Only the way in is new. Asked for by lf1m, 2026-12-25: "like a experience
designed for mobile, not a fatter select wheel". So nothing here is a knob, a button or a page of the FM-1.

HANDS, a looper inside TENEMENT, has its own way in and its own README: `hands/`.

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

### The looks

The page wears one of four, changed with the name at the top right (or under the groove's name) and kept: INDEX, SURFACE, VECTOR and TEXTURE,
the one described above. The first three are lf1m's own redesign, sent as a silent prototype on 2026-12-25 ("Three visual studies") and
ported to the real firmware; reading it as "make the page look like this" was Claude's. `quarters/looks.js` has the drawings, moved by where
a square's dot is, its loop and its sound's level. They are 400 units (`--u`) wide, as the prototype is; the words are the page's own elements.

| In those three | What |
| --- | --- |
| FOCUS / 4 PADS, or a square's name | one square up close; its name again: the next one |
| The line on top, up close | what the square moves (the sheet the name opens in TEXTURE) |
| The two bars, up close | the whole loop along one value (`ph_move`), or the dot when there is no loop |
| The 16 marks | the bar that plays now, read from the firmware (`bar_of` in web.c), so START and MANY show |
| The clock | the middle's tap and slide; a ring round its center while the four wait to start over (`WAITS`) |

What the prototype has and the firmware does not: an Undo many steps deep (here it is the last take, or Fresh), and one that also undoes
speed, direction and the bars. The firmware has more in two places: thirteen speeds, and "in jumps" as a fourth way round.
Two of the four squares are drawn anew on each picture, a wire ball in 24 flat colors (one gradient took three times as long), and VECTOR's
glow is its own drawing made small and laid under itself: Safari has no blur on a canvas. The fonts, Inter and DM Mono, are under
the OFL; their licenses are in `quarters/fonts/` and go out with the page.

It saves by itself, as the firmware's SAVE does, in the browser; the FM-1's page keeps its own. A finger is finer than a knob's
hundredths, so `web.c` puts its place straight into the pane's `hand`; the takes, loops and sound are the core's.

## TENEMENT

The same core and the same table of states (`sketches/tenement/modes.h`) as the FM-1's, with a page for each of its four modes. A wide window puts
everything that chooses on the left, with the map of the states in sight, and the picture on the right.

| Where | Fingers |
| --- | --- |
| Always there | The four modes. The scene: on a phone one strip, a drawer (`tenement/drawer.js`): swipe up on it or on the bar under it, or tap it, and there are its four takes, its arrows, and its name to tap for all 36; swipe down or the arrow shuts it; sideways on the strip is the next scene. Hide dials, at its end, leaves a mode its picture and nothing else, each mode its own way. Both stay as they were left. A wide window has all of it, always. UNDO, FRESH, KEEP, the clock (everything that is off comes back), SOUND (levels, room, time) |
| The word at the top right | Which state it is in; tap: the map of all of them, and where it has been |
| The four corners beside it | Just the picture: the six sounds over the whole screen, or the one that is solo. A tap anywhere brings the rest back |
| Generative | Tap a sound's picture: `Back soon`, it is out and comes back by itself. Again while the page still says so: `Off` until you tap it. A tap on one that is out or off has it back. Press and stay: solo, and it stays; a tap on any sound, or on `Solo` at the top, ends it. Up or down on it: how loud that place is, whatever sound is there (6 px a dB, it holds a little at 0; up and down keys do it too), shown at the tile's edge when it is not 0. Its name: that sound in Noodle, with `Back to Generative` at the foot. While tiles are being played a name counts as its picture. A tile acts as the finger leaves. Over a catch, what you do here goes into the catch: a tap on a sound it has out clears that one outage, and UNDO has it back. The dotted arc round it is how far it has come toward a relative, in that one's color |
| Coffee table | The place the scene is (`tenement/worlds.js`), and its own four dials over its foot. Drag across a dial; two taps: back where it starts. Drag the place itself: two of the four |
| Noodle | Pick a sound; drag its dot (two of the dials under it: tone and push, or fade and left, rate and depth, start and thin; the envelope has a second one, its attack) or tap it to strike it. Its button again: solo (or press and stay). At DEPARTURES a train has a tab of its own (near, late, name, stuck), and its button again sends it off or calls it back. Voice, envelope, LFO, pattern: arrows or a swipe go through its presets, `>` to another kind, `+` keeps yours |
| Noodle and Performance | The loops (`tenement/loops.js`, the same as HANDS'; what each button does is in `hands/README.md`). `Rec`: every dial, pad, preset arrow and held key goes into the loop that is open, layer over layer, round and round. `Catch the last bars`: without Rec, what the hands did; or all that was heard, if they did nothing or threw it. `Loop 1 ›`: the open view, a row for each thing that moves. They stand over the pads and the picture, so the hand that plays doesn't cover them; while Rec is lit the loop's own box fills as it goes round |
| Performance | A finger in a pad: the dot comes to it in a third of a second, it doesn't jump. The eight loops. Eight keys, as many at once as there are fingers |
| Loops on, at the top | There are loops: they go on in every mode. Tap: they wait. While Rec is lit in Generative or Coffee table it says which loop, and a tap ends it |
| Sound, at its foot | Empty every loop; Share this session; Open a session: what is in HANDS in this browser, or a shared file from either page. `Back to your own` swaps, and `The one you opened` swaps back |
| Keys on a computer | 1 to 4 modes, arrows scene and take, QWER ASDF the eight held keys, Z undo, V just the picture, space stop |

What the page says in words goes on one quiet line that covers nothing (`say` in `index.html`), and only what can't be seen: a way back, a thing that failed, what to do
in the first loop ever. A button that shows its state doesn't say it too.

It opens clean, as the FM-1 does when it is switched on (Start), with what was kept; the other button goes on where it was left. It plays as loud as the
FM-1 page does (`web_master`), a good way under the limiter. A slider that something else moves (an LFO, a big dial, the wandering) keeps its handle
where it was set and shows a thin outline: how far it has been lately, and where it is now.

**A session.** The page writes down every message it sends its worklet, with the block of sound it came before, and the state it began with
(`tenement/session.js`; HANDS has it too). The engine is the same every time, so that text is the whole session, to the sample; some 4 KB a busy minute. It stays in the browser
until `Share this session` or `Copy it`; the one before this is kept too. To read what the hands did, and to hear it:

Its last line (`#ended`) is how it stood when it was shared: every scene's loops, the take, the dials, what was off. TENEMENT opens that, so a set made in
HANDS can be played on there, and what was there waits untouched (`kept.other`). What GENERATIVE was doing by itself at that moment is not in it, as after
a reload. `pocket/tests/open.mjs` holds all of this.

    node tools/session.mjs FILE --wav out.wav                # against build/pocket/site; --site DIR for another build

Every phone page has a link to the toy's FM-1 page at its top, and `tools/way_back.py` puts a button to the phone page and to the coffee table at the
top of the FM-1 page. SCAB's phone page is its own (`sketches/scab/page/`); `pocket/build.sh scab` and `pocket/publish.sh scab` take it from there.

Seven places have one of lf1m's own pictures too (`tenement/shapes.js`), from the SVG generator EP0CH (svg-generation-of-fun): LOW TIDE 36 / AMBER TIDE,
SINE WALL 08 / MOIRÉ, PLATTER 47 / SIDE A, BUNKER 43 / THE CANOPY, WOE 45 / VEGA, NOCTURNAL 35 / VIOLET SKYLINE, BASEMENT 46 / PHOSPHOR TUNNEL. The
geometry, cells and palettes are the generator's (Side A and Vega on a dark ground), redrawn on the canvas: it writes finished SVGs, and here the four
dials bend the picture and the six sounds move it. Which piece goes with which scene is Claude's choice. Its name, top left in Coffee table, swaps it for
the place's own picture, scene by scene (`kept.looks`). The first two open on lf1m's, the others on the place (`OPENS`). SWEATBOX keeps its bears.
The generator's newest source on float-box is the snapshot of 2026-11-09 in
`~/float-2-overflow/scratch/svg-banner-suite/textslots/work/src`; the GitHub repo stops two days earlier, before most of its families.

DEPARTURES is a board (`tenement/board.js`) in every mode but Performance; what it says comes from `sketches/tenement/board.h`. How many scenes and dials
there are, and where a sound's numbers begin, the page asks the firmware (`ph_count`).

The sounds' other dials change the pictures too, the same way everywhere (`tenement/look.js`; lf1m, 2026-12-29: "more dynamic but not so drastic that its
flashy"). In a scene each thing belongs to a sound, and that sound's dials work on it (`whose()` in `worlds.js`, `HUES` in `shapes.js`).

| Dial | What it does to a picture |
| --- | --- |
| Tone | Its color, up to 32 degrees round the wheel either way |
| Push (drive, dirt, density) | How thick its lines are |
| Length, level | How far it reaches; its size and how strong it is |
| LFO | Depth breaks its lines into dashes, rate is how fast those go along, shape which dashes. At depth 0 they are whole |
| Envelope | Attack and fade: its light comes up and goes as slowly. Hold and fade: outlines a hit leaves round it |
| Start (pattern) | Turns a sound's own picture (a scene's things stay upright) |
| The rest of its voice | Its form, sound by sound (`figures.js`): the throat's tilt and lean, how fine the cloth is, where it fills from and with what, which way VOICE's rings face and how their arms wind (there push, a filter's Reso, leaves the lines alone and makes one band of rings swell where Tone is), how METAL's ball rings and where the blow lands on it, the wind's dots |
| Room, echo, lid, ring | The whole scene (`round_` in `index.html`): what it leaves behind it, how that drifts off, the dark that comes down from the top, the line at its edge |
| The mixer's weight | Every line in a scene |

A look follows its dials softly and never jumps, and a value that is no number changes nothing: one frame of a value under its lowest used to lose METAL's
picture for good. New slots for it are at the end of a sound's numbers in `web.c` (`EACH`).

VECTOR is the look the page opens in (`tenement/vector.js`; lf1m, 2027-01-01, on phone QUARTERS' VECTOR: "inject this into my veins"). Each sound has a wire
machine of its own: KICK a gate, LOW a globe in its orbits, DUST a rotor, VOICE a crystal in its hull, METAL a wire ball, AIR a field of cubes. They move by
the same numbers as the others (what is heard, never what is set). Each sound has one color, and its name, its bar, its dials and its dot are all in it.
`VECTOR`, top left of Noodle's picture, swaps them for the pictures as they were; `Sound` has the same switch. It is kept in `kept.asBefore`. Coffee table's
places and DEPARTURES' board are the same in both. The glow is the canvas itself, small, laid under itself (Safari has no canvas blur); which machine is
which sound's is Claude's choice.

Each of the six sounds has a kind of picture of its own (`tenement/figures.js`), drawn from its own eight values, so another preset is another shape. A key, a tape or a sound alone that no finger holds any more
lets go by itself (`loose`). The page finds the core's orders by number (`DO`, `EV`, `S`): change `core.h`'s list and those follow by hand;
`tests/tenement.mjs` fails when they don't.

## ROSIN

The way in is the crank. A finger that goes round clockwise turns it (16 clicks a turn), the other way drags it, and one that rests on the wheel holds it
back. `Hold: flat out` keeps it at full speed. `Sound` has the pins on the rim and all 36 dials, with the firmware's own words. Dials, rim and cellar
are kept by themselves. On a computer: scroll or the arrow keys to crank, space for flat out. Its test: `pocket/tests/rosin.mjs`.

## THUMBS

No FM-1 behind this one: a cube of six sounds turned with one thumb, on the kit alone. `thumbs/README.md`.

## THUMBS 3D

The same engine with the cube itself to hold, in three.js, and more ways to read it and to drift. `thumbs3d/README.md`.

## Another toy

`NAME/web.c` (what the page may ask, and what it draws from), `NAME/worklet.js`, `NAME/index.html`. The way in should come from what that toy
is about: QUARTERS is a hand's movement, so here it is drawing.

## Build, check, publish

    pocket/build.sh quarters                                          # build/pocket/site/quarters
    python3 -m http.server 8000 --directory build/pocket/site         # in another terminal, for the next one
    node pocket/tests/fingers.mjs http://localhost:8000/quarters/     # real touches, several at once, in a phone-sized Chromium
    LONG=1 node pocket/tests/fingers.mjs http://localhost:8000/quarters/   # only the take that fills the tape: 45 seconds
    pocket/build.sh tenement                                          # build/pocket/site/tenement
    node pocket/tests/tenement.mjs http://localhost:8000/tenement/    # the same for TENEMENT
    node pocket/tests/held.mjs http://localhost:8000/hands/           # a held finger the phone keeps losing is one touch (fingers.js); TENEMENT's page too (seconds)
    node pocket/tests/tiles.mjs http://localhost:8000/tenement/       # Generative's tiles: names, swipes, over a catch (2 minutes)
    node pocket/tests/drawer.mjs http://localhost:8000/tenement/      # the scene drawer and the dials put away, by swipes, in every scene (a minute)
    node pocket/tests/blocks.mjs http://localhost:8000/tenement/      # presets in a loop as blocks, by finger and by mouse; HANDS' page too (a minute)
    node pocket/tests/solo.mjs http://localhost:8000/tenement/        # a sound alone in Noodle: Hold and Live (half a minute)
    node pocket/tests/travel.mjs FOLDER_OF_THE_BUILT_PAGE              # home moves on by itself and the loops come along (10 seconds, no browser)
    node pocket/tests/agrees.mjs build/pocket/site                   # the screen says what is heard: TENEMENT and HANDS, no browser (half a minute)
    node pocket/tests/named.mjs build/pocket/site                    # a dial that is a list (THING, CHORD) says what it picks, at every place, no browser
    node pocket/tests/visible.mjs                                    # TENEMENT's six pictures stay plain to see while heard, whatever the dials (seconds, no build)
    pocket/publish.sh quarters ~/projects/techno-firmware/site        # on float-box, from a worktree of its own
