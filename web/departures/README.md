# DEPARTURES

A split-flap station board that is the instrument. A web page for a phone, one file, no firmware.
https://bbs.floatbbs.net/tm/departures/

- **A train is a sound, its name is its rhythm.** A bar under the letters shows where it is. Vowels play (each vowel is
  its own note or shape), consonants are rests you can read. Most trains loop at the length of their name, so they
  slide against the kick; LOW is locked to the bar.
- **The flaps are the percussion.** Every card that falls is a clack on a triplet grid. What the station changes by itself
  is worked out so the last card lands on the one.
- **Hands.** Tap a train: it leaves. Tap it again before it's gone: it comes back. Tap an empty row: one comes. Sideways:
  late. Up and down: nearer, farther. Hold: it sticks on a letter. Tap its sound's name: another sound. The clock is
  the kick; drag it for the speed. "Where to?" takes any name. "Last train" sends them all off, one a bar.
- **Alone** it keeps one to three trains, changes one thing at a time, counts down on the board before anything leaves,
  and never touches the kick.

| Path | What |
| --- | --- |
| `src/engine.js` | The sound: hits made into buffers at the start, one tiled room, one tunnel echo |
| `src/station.js` | The trains, the flaps and what the station does alone |
| `src/view.js`, `src/page.html` | The picture (drawn from the audio clock) and the hands |
| `src/sign.woff2` | Barlow Semi Condensed, cut down to the letters used (`OFL.txt`) |

    node web/departures/build.mjs                   # build/departures/index.html
    node web/departures/tests/station.mjs           # hours of it alone, without sound
    node web/departures/tests/look.mjs OUTDIR       # plays the built page with a finger, takes pictures
    node web/departures/tests/render.mjs OUT.s16 60 1 alone      # the sound, faster than real time
    web/departures/publish.sh SITE                  # on float-box
