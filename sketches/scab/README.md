# SCAB

A groove you can pick at. It heals.

It remembers four bars. Knock the one that plays and its hits scatter; leave it alone and they go back one at a time, into whichever of
the four the mess is most like. That may not be the one it came from. The idea is an associative memory (a Hopfield network): `core.h`
says how it works, and what is not in the textbook (it tires of a bar, it scars).

| Where | What |
| --- | --- |
| `core.c`, `core.h` | the memory, the sounds, the fourteen bars it can learn (`SC_POOL`), the skins (`SC_SKIN`) |
| `app.c` | the FM-1: its comment lists every key |
| `tests/picture_test.c` | the memory's test: it always heals, the kick keeps its first beat, a taught bar comes back (`make sketch S=scab`) |
| `page/` | the same core as a page for a phone: `page/build.sh` makes `build/scab-page`, with no Emscripten |

It saves four bars and the dials at flash 0xC4000.

AT ONCE (LFO, second page; "At once" on the phone) is how many sounds play over the kick. The rest sit out a while and come back, one at
a time (`parts/k_rest.h`); a hand on a resting sound brings it back at once. It starts at 3. ALL is the groove as it was before there was
such a dial, to the sample.
