# DESIRE LINES

Roads you draw with a finger, and something that walks them. A web page for a phone, one file, no firmware.
https://bbs.floatbbs.net/tm/desire-lines/

After PATHS in lf1m's [techno-breakout](https://github.com/e-schultz/techno-breakout) (Godot): distance is time, corners
are hits, every nth visit goes another way, and the fog walks too. Written new for a finger; no code from there.

- **One square is a sixteenth.** A 4 by 4 road is four on the floor; push one side out by two and it is 20 steps against
  everyone else's 16. Push it back and the groove is back, in the same place: where a walker is depends only on the
  clock and the shape. Corners that turn inward are quieter. A line that doesn't close is walked there and back.
- **Where it lies is how it sounds.** Up is higher (minor pentatonic for sounds that have a note), left and right are left
  and right.
- **Side roads.** Tap a road, pull the plus. It is taken every third lap; tap its number for another count.
- **The fog** wanders over the map. A hit inside it steps back into the room. Drag it anywhere.
- **Left alone** for eight bars (Wander), one side of one road moves a square, with its old place dotted, and goes home
  again. Never the kick, never the road you have picked.

| Path | What |
| --- | --- |
| `src/roads.js` | The ground: shapes, hits, side roads, fog, the starting maps. No sound, no picture |
| `src/engine.js` | `Walks`, on top of DEPARTURES' engine, and `Clock`, which hits what the walkers reach |
| `src/view.js`, `src/page.html` | The picture (drawn from the audio clock) and the hands |

`build.mjs` puts `../departures/src/engine.js` and its lettering in front: a change there changes this page too.

    node web/desire-lines/build.mjs                 # build/desire-lines/index.html
    node web/desire-lines/tests/roads.mjs           # the ground alone: 4,000 scribbles, hours of wandering
    node web/desire-lines/tests/look.mjs OUTDIR     # plays the built page with a finger, takes pictures
    node web/desire-lines/tests/render.mjs OUT.s16 60 1 0        # the sound of map 0, faster than real time
    python3 web/desire-lines/tests/bands.py OUT.s16              # how loud each part of the spectrum is
    web/desire-lines/publish.sh SITE                # on float-box
