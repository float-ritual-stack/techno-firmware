# ROSIN

A heavy wheel in a cellar, and you are the motor. Turn the crank and it runs, roughens and rattles; let go and it coasts down to a crawl.

There is no tempo. The wheel's place is the clock: one turn is a bar of sixteen places, and it goes as fast as what you put in. It hangs off its
centre, so it lurches, and the slower it turns the more it does. Four sounds: a kick (nails in the rim), two strings rubbed by the rim, a loose
bridge that rattles where the rim has pins, and now and then a pipe down the wall. The idea is a hurdy-gurdy's: the strings are bowed by the wheel, and
a jerk of the crank makes the loose bridge (the trompette's "dog") bark, which is how its player makes a rhythm.

| Where | What |
| --- | --- |
| `core.c`, `core.h` | the wheel, the four sounds, the five cellars (`RO_SKIN`), the drift, whoever comes to crank it when you don't |
| `app.c` | the FM-1: its comment lists every key |
| `tests/basic.txt`, `tests/picture_test.c` | the screen and keys; the wheel itself (`make sketch S=rosin` runs both) |
| `../../pocket/rosin/` | the same firmware with a crank for a finger; `pocket/tests/rosin.mjs` is its test |

- **The kick is never gone by itself.** It slows and sags with the wheel. Only PLAY and black key 8 silence it.
- **Left alone, somebody else comes** down the stairs and gives it a few turns (SOMEONE; 0 is nobody). The screen counts the turns until then.
- **The drift**: four walks of 17, 23, 29 and 43 turns lean on the strings' tone, the rattle, the heavy side and the cellar. A hand on one of those stills its
  walk for four seconds. A thin line outside the dial shows where it is now; REC makes that home.
- Dials and rim are saved at flash 0xBE000.
- Nobody had listened to it when it was built, and it had not run on a real FM-1.
