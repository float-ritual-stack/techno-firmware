# FLIP: three sketches in one firmware

SINE WALL, WOE and GNOMON, whole and untouched (`SCENES` names them, `sketch-stage` copies them in), and what they share:
the tempo, the key, what OCT and REC do, and one dark echo that the joins sink into.

| Hand | What |
| --- | --- |
| OCT- / OCT+ | the scene before, the scene after. Hands and screen go at once; the sound from the next bar, over eight bars |
| the same again | hurry: done in a bar. A third time: the scene after that, too |
| the other OCT | turn back |
| OCT held | the join's page. K1 by hand (stop half way and both stay), K2 bars, K3 one tempo and key or each its own, K4 the room |
| REC held | break it. SINE WALL has its own way; WOE and GNOMON lose their low end and go into the room. What was turned springs back |

HOME, held, is the scene's (WOE: only the art). Every other button, all the keys and every page are the scene's.

## The join (`core.c`, `app.c`)

- Both cores run. The new one starts on its own first beat, on the old one's bar line, to the sample.
- There is one low end (under 180 Hz) at a time, never faded: it changes hands in 8 ms on the beat half way. If the kick of the one
  that has it stops by itself, the other's takes over on the next beat.
- All over 180 Hz fades, darkens and goes to the echo, the one mirrored on the other.
- With one scene there and the echo rung out, `app_render` gives out that scene's samples at its LEVEL, and nothing else touches them.
- LEVEL (`scene_NAME_app.c`) makes them as loud as one another: WOE, the quietest, as it is, SINE WALL 3.1 dB down, GNOMON 5.6. They were up to 6 dB
  apart, which jumped at a flip.
- Over 92 % load in a join (`plat_cpu_pct`), it is over within half a bar. The load is always at the top right.

## A fourth scene

Its folder's name in `SCENES`; `scene_NAME_core.c` and `scene_NAME_app.c` like WOE's (what `scene.h` asks: where its next beat is, how to
put it on a bar, tempo, key, twelve rows of its screen that are empty); a line in `SCENE[]` (`app.c`), `FL_SCENES` (`core.h`), and an object in
`APP_STORE_MAP` (`app.h`). Read the memory report of `make sketch-fw S=flip` first: three is nearly all of it.

## Checks

`make sketch S=flip` (hands, in the simulator), `make sketch-check S=flip` (each scene against its own sketch, sample by sample, and all six
joins: nothing clipped, no half second of near silence). The flash: saves at 0xC8000, 0xCA000, 0xCC000, apart from the sketches' own.
