# TENEMENT

One groovebox out of the toys. Six sounds (kick, low, dust, voice, metal, air), nine scenes with four takes each, and four ways to be with it.
Which of the four you are in is one variable in one table, and it is always on the screen, in its own colour.

| Mode | What it is for | What moves by itself |
| --- | --- | --- |
| GENERATIVE | leave it on | small loops pass over the preset and go home again ([below](#small-loops-generative-and-coffee-table-go-home-again)). At a line of eight bars, as often as OFTEN says (every line at the top, every three or four minutes at the bottom), one thing changes: one time a sound becomes another, the longest unchanged first, the next time one leaves or one comes back. So half an hour alone at a low OFTEN has changed most of the kit, and at the middle all of it. And home itself moves on: the new sounds are those of one take of another scene (of this one, where FROM looks no further), and when two to four of them have come that take lands, with its beat, dials, tempo and picture, and the next is on its way; every scene once before any comes again. About every three minutes with OFTEN at the top, every seven or so at 75, a quarter of an hour at 20. The loops of whoever plays come along, all the way BACK is where a hand last had it, and a hand on anything gives it a whole leg more. STAY, AGAIN, a held catch, OFTEN at 0, no sounds lit or no small loops lit: home stays (`heads_for`, `moves_on`). Who leaves and who comes: it thins out to one over the kick, holds, fills up to HOW MANY (3), holds (at 1 that is one sound, then the kick alone, then another). What comes back is what went, or every other time something in its place, if FROM lets it. CHANGE NOW always brings another sound, from where FROM says: the one that has been the same for longest becomes another, the kick too (it keeps its pattern). With no small loops in FROM it is as it was before them: changes nearly twice as often, every fourth one another kick or low, and the sounds lean toward a relative and come back, the kick and one more holding still |
| COFFEE TABLE | the place the scene is, with four dials in it, other ones in every scene | nothing but the small loops, as far as HOW FAR FROM HOME says |
| NOODLE | one sound at a time: its voice, envelope, LFO, pattern | only its own LFO |
| PERFORMANCE | keys that do something while they are held, and dials that go round | the loops you recorded; they go on in the other modes too |

HOME goes home, and from home to the next one (or hold SEL and turn SELECT). Leaving GENERATIVE keeps what you were hearing, on top of the take: nothing jumps, and the take is as it was (OCT- in NOODLE and PERFORMANCE takes what is on top away).

**Presets have presets.** PRESET is the scene and ALGO the take in it. On a page about one sound the same two knobs are that page's: EDIT, the
generator and its presets; ENV, short or long and which; LFO, what it moves and how; SEQ, whose patterns and which. Hold SEL there and they are
the scene's again. SAVE on EDIT, ENV or LFO makes what you have one of yours, and ALGO flips through it with the rest; anywhere else, SEQ too, SAVE
keeps the take, in the place of the one it came from.

**One sound alone.** Hold its black key for a third of a second, in any mode, and it stays alone until the key is pressed again; in NOODLE, pressing
the key of the sound in hand does it too, and it goes along when another sound is picked. On the phone: hold a sound's button, or tap it twice in
Noodle, and `Solo: KICK` in the corner ends it.

**Out for now, or off** (GENERATIVE), after lf1m on 2026-12-29: "is it possible to set 'off for now' myself?" A sound's key puts it out for now, as the
weather does, and it comes back in its turn: not within the next eight bars, and at the latest at the first 8-bar line after 32, also with OFTEN at
NEVER. The kick is back on the first such line after eight. STAY and AGAIN hold it out. The same key again while the note is up: off until a hand has
it back. In the other three modes a key is off and on, as before (`O_OUT`, `put_out` in `core.c`).

**A take opens with one to three sounds over its kick** (`OPENS` in `scenes.h`), after lf1m on 2026-12-25: "don't start every new scene with like all
voices and audio spectrum occupied". The rest of its six wait. A tap on a sound's key brings it in, and so does a dial of its own; ALL brings in the lot,
once nothing is put out. A scene's dial that is about a sound that waits (PIPES, SLABS) brings it in when it is turned far enough, and who sits in
the same place steps out for as long; one about how much there is (BARS, DRIPS) brings one more in, or sends one out. Never dust and air, or voice and metal, from the start: each pair sits in one place. A dial that fills a scene up gives the
extra hits to one sound and turns the other two down.

**SINE WALL floods.** Its sounds are not sent away by the weather. As in the toy (`sketches/sinewall`, THE WALL), kick, clicks and hum stay, and buzz,
wall and pips are each gone and then all there on a round of their own, 26 to 56 bars long: an LFO of the shape FLOODS on LEVEL (`FLOOD` in `scenes.h`),
which any sound can have. (At a RATE of 8 bars or less FLOODS is a shape like the others: by the clock, and heard moving when it is alone.) Such a sound opens out, whatever `OPENS` says, and a hand on it brings it in. After lf1m on 2026-12-26: "get the one in tenant
more alinged with what the older one was like".

**DEPARTURES, the ninth scene** (after `web/departures`; lf1m, 2026-12-28, picked "One train at a time"). Every sound but the kick is a train, and its
name is its rhythm: the vowels are the hits, and it goes round at the name's own length (`k_phrase.h`). White key 8 again reaches it, or PRESET, one past
BASEMENT. In NOODLE a train's key takes it in hand; again, it leaves, letter by letter, or comes back; held, it is alone. The four knobs are NEAR (how
far down the platform), LATE (up to 95% of a step behind), NAME (another of eighteen) and STUCK (it says one, two or four steps over and over). Its voice's
own dials are on EDIT, as ever. The scene's dials: TRAFFIC, DELAYS, PLATFORM, TANNOY. The low is locked to the bar; the falling flaps are heard. The kick
is the clock and never leaves by itself.
TANNOY, the announcer, says its name once and then leaves a gap: every four bars, every eight with TANNOY low, every two with it full or a hand on it
(`announce` in `core.c`, `every` in `k_play.h`); TRAFFIC gives it no extra syllables, and only its last one goes far into the echo. (lf1m, 2026-12-29:
"the voice sounds like its trying top fill in as a 1/16th high-hat".)
lf1m, 2026-12-31: "nothing really invites me to stay and fiddle", "the highs get too high, the brass to brassy", though "as a stand-alone toy it
sounded good". Measured beside `web/departures`, the scene had 5 to 15 dB more between 250 Hz and 2 kHz over a floor 2 to 3 dB weaker, and FIRST TRAIN's
lid stood at 430 Hz, so its hats were knocks. Now all four takes open on the kick, the low and one soft train; the hats are WET FLOOR, air mostly heard from the
hall; RAILS are a thud; STATION BELL is an octave down and plainer; the hum is UNDER THE HALL, PLATFORM HUM an octave down with its loudspeaker nearly
shut (PLATFORM HUM itself is as it was: a sound of lf1m's depends on it). In GENERATIVE the hum doesn't come in while the voice or the bell is there,
nor they while it is, unless nobody else is left (`TWO_TONES` in `core.c`). TANNOY's right end is half as strong as it was: it put
the bell over everything.
Later the same day, of a clip of the kick, the low and WET FLOOR: "it might just be a boring beat also", and "why this sound for the high end". That
puff was the high end of all four takes. Two have their own now: FIRST TRAIN has SMEAR's hats, each hit a little different, over a kick that leans;
LAST TRAIN has LONG DROP on the back beat of its half time, a drip where a snare would be, and LOCKER with it as the crack to its whoop: near, dry and
over at once ("its like all 'whiiiii' of a whip, but no crack to make it actually connect"). Its LID is higher than the others', or nobody would hear it. The other two keep WET FLOOR.

**From THUMP and SMEAR.** The kicks run on `k_kick.h`; SIMMER is THUMP's, with its bend, glue, dark top and its own rumble under it, so its takes leave
the low to it, and the rumble steps back when LOW comes in. The hats play the bar lf1m kept in SMEAR (`BAR` in `core.c`): each of the sixteen a little
different, the same every time round, with the swell on 2 and 4.

**The low comes back by itself.** In GENERATIVE the LOW used to be out for up to five minutes with tones going on over it: "just meandering with
dissonant tones and no low end" (lf1m, 2026-12-26). After 24 bars of that (40 over SIMMER's own rumble) it is the next to come in, and the longest there
goes out if it is full. Not when a hand put it out (`dry_for`, `comes` in `core.c`).

**The mixer** (`mixer` in `core.c`; first in BUNKER, in every scene since 2026-12-26). One sound over the kick and the low is in front, or none; the others
step back a few dB, over two bars or so (0.55 dB a beat at the most), and it moves on after 6 to 10 bars. The one a hand turns or puts alone is in
front within a beat, and still is when the rest comes back. In NOODLE and PERFORMANCE only a hand moves it, and in SINE WALL too, whose sounds have the toy's own way
to come and go (`FLOOD`): with the dials in the middle and no hand on anything, it is mixed as it was written. SPACE is how far the others step
back, WEIGHT the low against the rest, DEPTH how much room there is and how far into it, and how dull, the ones behind are. On the phone it is in Sound.
Under a hand the others also make way, some 7 dB for four bars, and come back over four more.
Where only a hand moves the front (NOODLE, PERFORMANCE) they stay 3 dB or so back until it takes another sound; SPACE at 0 turns that off.
Who plays, and when, is not its business. What was measured and left out: a high-pass on the small sounds (they hold next to nothing down there) and one
into the room (1 dB, in one take).

**JOBS** (`jobs.h`; the mixer's fourth dial). Dust, voice, metal and air "all tend towards the higher sounds --but not feeling defined like if they are a
lead, pad, stab, perc, snare, hat type sound" (lf1m, 2026-12-29). Each cut has a job there (tick, hit, stab, lead, bed) and the octaves it was measured
to be strongest in. A job has its own share of the one echo and the one room, a bed dips while something is struck where it lies, and GENERATIVE listens
before it brings something in: of six it could bring, the one that covers least. Two that would start on the same 16th in the same octaves take turns
there, in GENERATIVE only, never the same one twice in a row. The fewer sounds there are, the less of all this. METAL's sound and sends are left alone.
And the echo, the room and the tiles step back for a sixth of a second when a voice or a pipe is struck, as far as they stand over it (`parts`): "washed
out and undefined, like everything is routed into a wet room" (lf1m, 2026-12-30, of LONG DROP). Between the hits they are as wet as they were.
At 0 it is all off, to the bit. Each sound also has an ECHO and a ROOM of its own (FX again; on the phone under Envelope), on top of what it sends anyway.

**METAL has drums too**, on the phone pages (the FM-1 has no room for another voice): KNOCK, LOW TOM, OLD SKIN and DULL SNARE come right after the pipes in
METAL's presets, with three one-bar patterns (HOLD IT, HANDS, THREE TOMS). No take has one by itself: a hand picks them. `studies/drums/` says why and how measured.

**Air behind the rest, not in front of it.** "the air is starting to sound a bit harsh and not sitting well in the mix - some of the presets are, but even the good
ones are feeling a little out of place" (lf1m, 2026-12-31, after an hour mostly hands off). Replayed, with AIR alone and with everything but AIR. STEAM PIPE had 13 dB
more at 2 to 7 KHZ than any other AIR preset: it bent THE AC, which is made up for being shut at 420 HZ; it bends WHITE WALL now, lower and softer. SPECKS is an octave duller here
than in PLATTER (`K_SPECKS`), and quieter in its takes. TEST TONE and LINE OUT have WHITE WALL, as lf1m set that by hand; ONE HEARTBEAT keeps FULL WALL as the toy has it. And
noise (`KV_WALL`) opens no further by itself: a stray and a lean only shut it, an LFO opens it an octave at most, a dial that clears the water does so a third as far. Before,
it stood open over its preset for up to two thirds of the time. JOBS leaves a bed its share of the room: it was 10 dB drier than the room everybody else is in.

**Another dust, not a louder one** (`no_louder` in `core.c`). "dust gets sounding harsh again" (lf1m, 2026-12-29). Replayed: a loop had WET
CLOTH's LENGTH at five times what it was made at, and GRIT turned to drops with little VARY was a 1.5 kHz whistle 17 dB over the dust before it. Not HEAT or
DOOR. SMEAR's hats got louder with LENGTH (4 dB a doubling), GRAINS to the left (up to 11 dB) and less VARY (5 dB), and NARROW the wrong way with drops. Now what a hand or a
loop makes of them comes to no more than a dB or two over the loudest that cut is written here (LONG DROP's length: 7). Everything written, presets and takes, is
untouched, to the bit; so is what the big dials and the LFO do.

**A pipe struck harder, not a spit** (`spat` in `core.c`). "glitch overload crunchy not just oh this sound is crunchy" (lf1m, 2026-12-30). Replayed: LONG
DROP, a loop on BURY, and LOCKER clicked eight times in twelve seconds, 40 dB over what was round it above 4 kHz. METAL's WITH opens the filter its blow goes
through and raised the blow too, and past 100 the kit's HAND law multiplies: with BURY at DUG UP, or the dial that lifts the lid in most other scenes, the
blow's top came to 2 to 14 times what the preset has. Now it stays what the preset has there (a softer pipe's may go up to LOCKER's). First
the whole blow was held back, and the pipe lost its body with its spit; now only the top is, and the hand. As written it is the same, to the bit.

**Every knob is heard, with all the rest playing.** (2026-12-29, after lf1m: "been a few times have been trying to adjust a sound but nothing seems to
be changing until i solo it".) Each knob was turned in fifths of its way with all six sounds on, and what moved was listened for during the turn and
twelve bars after. Dials have no flat ends (`ENDS`, `FAR` in `core.c`); an envelope longer than its sound lengthens the sound; THIN fades a hit
out before it takes it; ECHO is how much goes into the echo as well as how often it comes round. In GENERATIVE the sound a hand was last on holds still,
lean and all, and the weather takes others out first. Still hard to hear: most of the drowned low's dials (RUMBLE), under the kick, and ECHO in DOOR SHUT.

**Just the picture.** Hold HOME: six windows, each with its sound's own look, and no words; a sound that is solo has the whole screen. Every knob and
key still plays. HOME again, or a button with a page of its own, brings the dials back. On the phone: the four corners at the top, and a tap.

**The scene's other picture.** In COFFEE TABLE with just the picture, SELECT changes the place for lf1m's own drawing of it, from the SVG generator, and
back: 36 / AMBER TIDE for LOW TIDE, 08 / MOIRE for SINE WALL, 47 / SIDE A for PLATTER, 43 / THE CANOPY for BUNKER, 45 / VEGA for WOE, 35 / VIOLET SKYLINE
for NOCTURNAL, 46 / PHOSPHOR TUNNEL for BASEMENT. Each scene remembers its own, the small window above the dials shows it too, and SAVE keeps the choice.
SWEATBOX has its bears, and there SELECT walks the pages as it does elsewhere.

**The thin ring round a dial** is there when something else moves it (an LFO, one of the four dials, the wandering, a loop): the ring is how far it has
been lately, its dot where it is now; the dial itself stays where it was set.

**Only a hand writes the take.** (lf1m's pick, 2026-12-29, after "some of the sounds are not behaving quite as they used to even when nothing is being
automated".) A hand writes the one dial it moved, from where it was heard. What moves by itself, the
lean, the big dials' sway, the loops, the LFO, is worked out on top in `hear`, and adds exactly nothing when it is not there. So:
- leaving GENERATIVE stops the lean where it is and stores nothing; UNDO takes it away, big dials too; KEEP keeps what is heard. A reload gives the take as written.
- a sound that leans to a relative of another kind keeps its own pipe, chord or wave (`between`): only what can go there gradually does.
- a sound that is off stays off until a hand turns one of its dials. A note, or a dial put where it is, is not that.
- where only hands act, what was turned is in front for ten bars, then all six are mixed as written. One that is alone stays as loud as it was put there.
- a preset plays what it says. `FAR` reaches further only over what the preset has. The pipes alone are other than written (`piped`): picked by ear.
- in GENERATIVE a sound a loop has something of says which loop;
- the small loops are on top too, and are worked out from which four bars these are: nothing of them is stored, and KEEP doesn't keep them;
- a loop can be a nudge: AMOUNT, CHANCE and skipped steps let the preset through, exactly as it is written.

`tests/take_test.c` holds to this. A new thing that moves the sounds gets its line there: with it off, nothing changes.

**One hand, one dial.** (2026-12-31, lf1m: "i touch attack, and put it back to 0 [...] the settings in both the screenshots are the same - so that
curve should look the same".) A dial moves itself and no other, and put back where it was, everything is as it was. The envelope is the usual one: up over
ATTACK, full over HOLD, down over DECAY to SUSTAIN. ATTACK is heard at any SUSTAIN: a hit goes down first by as much as SUSTAIN is over 25 (`dip` in
`parts/k_play.h`). A dial that does nothing as things are is dim and says which one it needs (`TN_WAIT` in `core.c`): HOLD and DECAY want less SUSTAIN,
RATE, SHAPE and MOVES more DEPTH. It goes by what is heard, loops and all (`tn_waits_now`), and `says` in that table was measured on every sound of the 36
takes: a SWELL is silent only while the notes run into each other (`let_go`), a sound's own ECHO and ROOM only where the scene has none to send to. A dial
that is heard must never be gray. The dials of the whole go by `tn_quiet` (`core.c`), measured in 18 situations: LINGER wants WANDER or TWO MINDS; a solo leaves the others'
LEVELs, JOBS and the habits without a say; STAY holds OFTEN; ECHO wants ROOM; SWING a hit between the eighths; KEY a sound with a note. (To measure
SWING, turn it as an even step begins: turned inside an odd one it moves the beat itself, once.) The words are in `OTHER`, `pocket/tenement/loops.js`. A dial that a preset has set past its ends can go back there (`tn_ends_of`). Before that a hand on one of these moved
the other as well (`wake`, from PR 45); a session or a loop from then is still played so (`HS_OLD`). `FAR` there says which dials reach further than the kit's. An LFO can
move any dial its sound has on EDIT, or its LEVEL. Some dials are read only as a hit begins (the kick's TOP, DROP and HOLD; `STRUCK` in `core.c`), and some
sounds are over before an LFO gets anywhere: there it has a place for each hit, on the clock while three hits or more fit in a round, else counting hits. What the envelope shapes is how loud each hit is, over its own length.

| Where | What |
| --- | --- |
| `modes.h` | the machine: nine states, nine events, where each leads, and what may move by itself in each. Included by the core, the app, the phone page and the test |
| `k_line` in `parts/k_phrase.h` | on the phone's page only (`K_STEPS`): what a hand has drawn on a pattern's steps, how hard (HIT), how high (PITCH) and which are slid into (SLIDE). HIT and PITCH can each go round at a length of their own; a harder hit opens the sound too, and THIN takes the quietest drawn first. A step nobody drew is as written. Whatever plays is as bright; what a hand has changed has a small square, and a line where the preset has it (`preset_has` in `web.c`, the one place that says what that is). Orders 31 to 34; `tests/steps_test.c`, `pocket/tests/steps.mjs` |
| `hd_heard` in `hands.h` | THE SCREEN SAYS WHAT IS HEARD. A sound has several versions (where a hand set it, with the scene's lean, with what loops and hands do to it) and the last is what plays. Whatever is said or drawn of a sound goes by `hd_heard`, on the FM-1 (`heard()` in `app.c`), on the phone page and in HANDS. `mine()` is only where a hand set a dial and goes on from. The pages send words again when the words differ (`pg_words`), never by a guess at what could have changed them. `pocket/tests/agrees.mjs` plays at random and holds all of it to the engine |
| `throw.h` | on the phone's page only (`K_STEPS`): Throw it on a pattern, an envelope or an LFO. What is there when it is first thrown is the seed, and every throw is another take of that, never of the take before; a hand's change makes a new seed. A pattern keeps what carries it (`th_holds`) and changes two to four small things, likely ones by the sound's part (`TH_ROLE`): ghosts, gaps, a hit moved, Hit, Pitch, Slide. One Undo has the seed back. `tests/throw_test.c show` draws seeds and takes; `pocket/tests/throw.mjs` is the page's |
| `ROWS` in `scenes.h` | on the phone's page and in HANDS: the five takes that come with a row drawn, on one sound each. LINE OUT and GENERATOR (PITCH, drifting against the pattern), LIGHTS UP (HIT, twelve strengths over sixteen steps), THE STONES (HIT, a dip and a slide home), SCRAP (HIT and SLIDE). MAKE PLAIN takes a row off and PUT BACK returns it (`O_ROW`, -1 and -2). A session from before (`HS_PLAIN`; the pages say `ways: 3` since) and loops kept before (`hd_set.rows` is 0) play the plain takes, as they did |
| `who.h` | who may move a sound: a row for each thing that can be so (a solo in NOODLE, a hand, REC, ERASE, PIN, loops that wait, AGAIN, STAY, a catch), in the order in which they win, and what each stops or lets through. A new "may this move now" goes in there (`tn_lets`), not in an if of its own; `tests/who_test.c` walks it |
| `core.c`, `core.h` | the layers a value goes through: the take in hand, the weather, the four dials, the LFO, a held key. The takes, the loops, undo, the diary |
| `hands.h` | the looper |
| `blocks.h` | on the phone's pages: a preset in a loop as a block, moved, stretched, split, swapped, and bent dial by dial. The bend belongs to that block; the preset it came from is remembered (`spare` of an `hd_sign`), so it can go back. While one is open its sound is in front (`hd_ear`, and `ear` in `k_play.h`): a gain after everything that knows a level, so nothing can catch it; not in a solo, nor for a sound that is off |
| `tests/blocks_test.c` | that, and that no preset changes |
| `tests/hands_test.c` | the looper, without a page or a screen |
| `hd_owned` in `hands.h` | on the phone's pages: which parts of a caught sound are a hand's by now. The first preset pressed over a caught part replaces it all round; whoever has moved, cut or drawn on its blocks has made them theirs, and a preset goes in among them. Sessions from before play as they were (`HS_BURIED`; the pages say `ways: 4` since) |
| `catch.h` | on the phone's pages: the last bars as they were heard, whoever did it, made into a loop. In NOODLE and PERFORMANCE, CATCH (`hd_take`) takes what the hands did, as a loop that others go on beside; and this one if they did nothing, or a sound was thrown or put out and back. It has every sound for as long as it plays, and nothing else moves by itself. It is held until Wander is tapped; loops that take turns still do. AMOUNT and CHANCE pull at what moves in it, never at the kit; steps skipped by hand take all of it out |
| `trim` in `core.c` | on the phone's pages: a volume for each place (DUST, not the BRUSH in it), -12 to +3 dB. It stays when the sound there changes, no loop or drift moves it, and at 0 the sound is what it was to the bit. The FM-1 has neither the knob nor the bytes in it |
| `comes_in` in `jobs.h` | on the phone's pages: a sound that comes in by itself, or by CHANGE NOW, louder than the one it replaces is held down most of the way (12 dB at most), for as long as it stands there. Never up; never the kick or DROWNED. The preset, LEVEL and that place's volume are left alone, and one a hand picks is as written. `TN_COMES` at 1 is the way it was |
| `tests/spot_test.c` | that volume, what comes in held down, and a hand over a catch: what a hand turns, swaps or calls back goes into the catch, one outage at a time |
| `weight` in `core.c` | a RUMBLE (DROWNED and its kin) that a hand has thinned keeps its weight: what FROM, a short LENGTH or an envelope takes from its power is worked out and mostly given back, 15 dB at most. No dial moves, and every preset as written is untouched. What an LFO, a pattern or LEVEL takes is left as it is |
| `tests/low_test.c` | that: DROWNED alone, thinned each way, against itself as written |
| `tests/solo_test.c` | one sound alone stays as loud as it was, with a hand on the others' LEVEL, and it is still in front when they come back |
| `tests/reset_test.c`, `pocket/tests/reset.mjs` | Reset, on the phone's page (`hd_reset`): the open sound's voice, envelope, LFO and pattern as its preset made them, in one press. Loops let go of that sound and keep the others. One Undo has all of it back |
| `tests/catch_test.c` | a caught loop against what was heard: every dial, who is in or out, the presses, how loud, and when |
| `scenes.h` | the 36 takes, by the kit's names for its cuts and phrases |
| `app.c` | the FM-1: its first comment lists every knob and key |
| `tests/picture_test.c` | every state with every event; the diary; undo to the byte; every preset of every voice sounds; loops; what an LFO does to each hit |
| `board.h` | what each row of DEPARTURES' board says: one place for the FM-1's screen and the phone's |
| `tests/take_test.c` | the take is a hand's: modes, loops, mutes and leans leave it as it was, and it plays as written |
| `tests/air_test.c` | AIR stays behind the rest: none of its presets stands out over the others, no take's noise is brighter than the take, and noise does not open by itself in GENERATIVE |
| `tests/odd.c` | the odd ones out: every preset against the others of its place, every take against the others, LOW under every envelope, and every take left alone for eight minutes. Run it before publishing a change to a sound (`build/sketch/tenement/odd`, under two minutes; `alone`, `takes`, `low`, `left` for one part, `-v` for its numbers, `dials` for every dial at both ends). What is odd on purpose goes in its `ALLOW`, with why |
| `tests/harsh.c` | METAL does not turn harsh by itself: its presets under HEAT, and its blow in every take under the dial that digs it up |
| `tests/knobs.c` | every knob of a scene, turned with everything in it playing: is it heard, and does it stay when the hand has gone |
| `tests/basic.txt` | the host simulator's script, with the screens |

SEL walks two pages of levels, the mixer (SPACE, WEIGHT, DEPTH, JOBS), the habits, the echo and the room, each sound's own share of them, then WHERE IT HAS BEEN (every state the machine was in and what moved it, newest first), then the keys, then home.

What came from where: QUARTERS, the dials that loop what a hand did; SMEAR, the hats from the tiled room; SINE WALL, PLATTER, SWEATBOX, WOE,
NOCTURNAL and GNOMON, the cuts and phrases (through `parts/`); THUMP, the kick's own page; COFFEE TABLE MODE, the four dials and the wandering;
SCAB, that it goes back to where it was by itself; OFFCUTS, that things are taken away as often as added.

It saves at flash 0xC0000. Its phone version is `pocket/tenement/`, the same core.

## Habits: what a pattern does by itself

All off as it comes: with REACT, WANDER and TWO MINDS at 0 and every HABIT at AS WRITTEN it sounds as it did, to the sample. On the FM-1: SEL until the two pages HABITS.
On the phone: SOUND, Habits; a sound's own habit is in NOODLE, Pattern. They work in every mode, and are kept with the rest (what was kept before them still loads).

| Dial | What it does |
| --- | --- |
| WANDER | the four small sounds stray from their patterns: one hit left out, moved by a 16th or added, one sound a bar at most. Then the changes come off one by one and it is home, exactly. The kick and the low never stray, nor does a hit on a beat or an accent. A step written by hand, or another pattern, is the new home |
| LINGER | how long each change stays before the next. It says so in bars, the shortest and the longest of the sounds: 1-3 all the way down, 7-13 as it comes, 37-53 all the way up; the lengths do not line up |
| REACT | sounds mind each other, by the scene (`reacts.h`): most let a hit ring as long as the gap before the next one; SWEATBOX's kick sets the pipes shaking, and they settle when it is muted; NOCTURNAL's insects draw in while the tabla plays; BASEMENT's drips grow with the wait |
| TWO MINDS | the whole of it drifts, over eight bars, to another state of itself, stays there a while and drifts home (`turns.h`). Over there REACT is at its other end (from 0: SWEATBOX's kick sets the pipes shaking) and the density is another: thinner the first time, fuller the next, in GENERATIVE and COFFEE TABLE also by a sound. The dial is how far off that state is, LINGER how long it stays at each end (21 bars as it comes). The take and the dials are never written to; STAY holds it where it is, a new take begins at home, and KEEP keeps the density it has just then, but not the REACT |
| HABIT | of one sound (`habits.h`): some of its hits, by a rule that counts laps, are given to the echo, thrown into the room, moved, or left out |

`parts/k_when.h` has the rules (which lap, which hit, what the others did), each hit has its own echo and room (`k_hit`), and `strays.h` the straying.
`tests/echo.c` renders one habit against the pattern as written; `tests/played.c` plays a take by a list of orders and prints who strays.

## Small loops: GENERATIVE and COFFEE TABLE go home again

lf1m, 2026-12-29, with nine minutes of their own loops going round and no hand on anything: "this is like almost exactly what i had in mind for the
automation/genrrstive stuff / the amount it pulls makes such a nice difference and the chance settings stops it from becoming chaos instantly". So the
preset is home, and what moves by itself is a short way out and back (`nudges.h`). Every four bars one small loop passes, on a dial or two, softer than a
hand would, and not in every bar. A hand on a dial always has it. A small loop on a big dial never brings a sound in or sends one out.

FROM is four things, each on or off ("would a multi select or checkboxes or something make more sense than a slider?"). FM-1: SEL + keys 13 to 16, or the
fourth knob; phone: the four buttons.

| FROM | What comes by itself |
| --- | --- |
| This scene, other scenes | now and then a sound takes another's place |
| My loops | one that isn't playing now passes, at some 60% of its AMOUNT, with its own CHANCE and skipped steps. It is only read, never changed |
| Its own loops | it makes one up: a dial or two of one sound, or two of the big four. Never the kick, a note or a kind |
| none of them | nothing: the preset plays |

HOW FAR FROM HOME is how much of the small loops there is: 0 is home, 55% is lf1m's walk as measured, over that it goes further, more often, and two at a time.
It is the first knob in GENERATIVE and the one more in COFFEE TABLE (FM-1: SEL + the first knob). Only sounds lit, no loops: GENERATIVE is what it was
before, to the bit, and the knob is LEAN again. HANDS always is.

The dials that say how this goes (HOW FAR, HOW MANY, OFTEN, FROM) don't send it home, so it is heard while they are turned. Every other dial does: the
small loops are home in a beat, and wait until no hand has turned anything for 6 seconds (4 in COFFEE TABLE).

## Stay, back, again, keep: when it is good as it is

For leaving it on. In GENERATIVE and COFFEE TABLE, the two modes that go on by themselves (`stays.h`):

| | FM-1 | Phone | What it does |
| --- | --- | --- | --- |
| STAY | REC | Stay like this | nothing comes, goes, leans, strays or steps to the front by itself any more. The hits, LFOs, habits and loops go on, and so does every hand. Again: let go |
| BACK | OCT- | BACK | to how it was before this, on the next beat; again: further, up to eight. It stays there (STAY). All of it is written down at every 8-bar line, and before a take or a dial changes it, if it is another thing than the last time |
| AHEAD | OCT+ | AHEAD | the other way, home to where you were. With nowhere to go ahead to it is the take as it came (phone: FRESH) |
| AGAIN | hold REC | The last 8 bars again | they go round, and what changed by itself in them changes again at the same place. What a hand does meanwhile is kept. The clock runs on: LFOs and dial loops keep their own length |
| KEEP | SAVE | KEEP | what you hear, walks and all, goes in the place of the take |

**Your loops go on.** What your hands did goes round in every mode, so GENERATIVE can change the sounds under a slow loop. A loop moves a dial from
where it stands, so the dial can still wander under it; a hand on it has it for as long as it turns. A preset picked while REC is lit stays in the loop at that place, cut or gliding to the next. FM-1: GLO, and GLO again, makes them all wait; again, and they go round. Phone: "Loops on" at the top, there
while you have any. All of the looper, and what each button does to it: [pocket/hands/README.md](../../pocket/hands/README.md).

In NOODLE and PERFORMANCE REC and OCT are the looper's, UNDO and the take as it came. Nothing of this is saved but KEEP. Left alone it changes no sample.

## The scenes' own four dials

`dials.h`: every scene names its own four (LOW TIDE has TIDE, DRIPS, PULL and FOG; BUNKER has PRESS, SLABS, HATCH and HALL), says what is at
their two ends, and what each end does to the sixteen things a big dial can move (`A_CROWD` to `A_AIR` in `core.h`). Every take starts them where it
wants them (`START`), and undo, KEEP and two taps on the phone go back there. `look.h` is what a sound's own dials do to every picture: tone its color, push how
thick its lines are, level how strong, the LFO gaps that go along them, the envelope how long a hit stays on the edge of its cell. `world.h` draws the eight places and `shapes.h` lf1m's
own pictures; the phone's are in `pocket/tenement/worlds.js` and `shapes.js`. A dial there is something in the picture: the water, the thumb, the door.
SINE WALL has the toy's sixteen columns, each as bright as what is heard in it. SWEATBOX has SWEATBOX's bears (`parts/k_bears.h`, the same drawing).
