# Parts

These are taken from the first engine's `dsp/tm_core.c` (branch `archive/time-machine-1`). They are rewritten as
small header-only C, with no engine struct behind them.

- **Rules:** the same as a sketch core. No libm, no libc, no double. They run identically on the desktop, in the
  browser and on the device.
- **What is checked:** `make parts-check` compiles them with the core's warnings as errors, checks that they link
  nothing, and runs each one for finite, in-range output.
- **What is not checked:** nobody has heard them, and they are not compared sample for sample with the archive.

| File | What it is |
| --- | --- |
| `p_math.h` | Sine of a 32-bit phase, `2^x`, a soft clip (a rational tanh that reaches ±1 at 3), a safe float-to-phase (`p_hz`, `p_inc`, `p_pm`), a note's Hz, the per-sample fall factor, a denormal flush |
| `p_rng.h` | xorshift32 for decisions and an LCG for audio noise. Keep the two streams apart |
| `p_lfo.h` | A slow cycle on an integer phase, ticked at a control rate: sine, triangle, ramp |
| `p_filter.h` | One-pole low-pass and high-pass, a 20 Hz DC blocker, and the zero-delay state-variable filter the hats were built on (low-pass, band-pass and high-pass; stable at any corner and Q) |
| `p_kick.h` | The first engine's kick. `p_kick_lowblow` is LOW BLOW's: 196 Hz falling to 38 Hz, a 13 ms knock, an 80 ms body, a 2 ms click, driven |
| `p_sub.h` | LOW BLOW's sub: a sine on E1 (41.2 Hz) that ducks under the kick, swells back over 0.17 s and folds a little |
| `p_hats.h` | The re-voiced hats' band (TUNE corner, AIR resonance, TONE low-pass and fizz tilt, level held), and a strike of noise or the 808's six squares. Without GRIT or WIDTH |
| `p_echo.h` | A delay on a buffer the caller owns (put it in the pool), with feedback and a damped, high-passed loop |
| `p_chitin.h` | CHITIN, a whole voice (2026-12-14, not from the first engine): something alive in the walls, articulated limbs of clicks into narrow resonators and inharmonic FM, a rasp, a distance. SHELL, CRAWL, SWARM, THREAT, PRESENCE, LEASH (feral at 0, as it was; a two-bar figure in the groove, on E, at 1: the host gives it the swing and a two-bar step). Its memory is the caller's (`CHITIN_MEM_FLOATS`). The one copy: `sketches/chitin` plays it alone, `sketches/lowblow` as a visitor. Not in `make parts-check` |

## The kit: voices, cuts, phrases, looks

`k_*.h` are the parts the toys turned out to share (2026-12-23). Think of components: a **voice** is the component, its eight
**props** have a name, a unit, a range and a plain sentence each; a **cut** is a variant (a voice, eight numbers, the toy it came
from, a level, a look); a **phrase** is when it is struck, written as text; a **look** is how a hit is drawn.
`sketches/offcuts` and `sketches/kindling` are built from nothing else, and `kit/` is the page where each can be played.

| File | What it is |
| --- | --- |
| `k_voice.h` | What a voice is (`strike`, `run`, props that may change at every call), and the helpers they share |
| `k_low.h` | KICK, BASS, RUBBER, MURK, RUMBLE |
| `k_kick.h` | The same KICK opened up: BEND, GLUE, SQUARE, FOLD, GROWL, SKIN, DARK, SHUT, NOISE, SHAPE, DRIFT, and a soft or a hard touch. With those at 0 it is `k_low.h`'s, sample for sample. `sketches/thump` plays it |
| `k_hiss.h` | One small airy hit: noise, thin metal, grains or a drop, in a band, with a front edge as soft as you like. Made to be heard through `k_tile.h`. `sketches/smear` plays it |
| `k_smear.h` | HISS: `k_hiss.h` as a voice of the kit, with SMEAR's touch per 16th: no two hits alike, the same line all the same. It can say how much of each hit a room should get (`kv_hiss_in`) |
| `k_tile.h` | A tiled basement for such hits: reflections that thicken and thin over up to 120 ms so there is no front edge, a small dull room that sways, two bare walls. Its two sides share next to nothing. 98 KB of pool |
| `k_top.h` | GRAIN (clicks, hats, shakers, brushes), PING (pips, bells, skins), DRIP, METAL (sixteen ducts, pipes and sheets), BUZZ |
| `k_air.h` | HUM, WALL (noise in slabs), STRINGS |
| `k_cuts.h` | The table of voices and the table of cuts |
| `k_phrase.h` | The patterns, and how one is read: turned, shortened, trimmed of its least hits |
| `k_room.h` | One echo, one warehouse, and the low room that drowns a kick into a rumble |
| `k_when.h` | Hits that are not like the others: rules by lap, by hit and by what another lane did, each with its own echo and room. Off, it costs nothing and changes nothing |
| `k_play.h` | The lot, playing: six lanes on one clock, put a cut and a phrase in each. Start here. Each lane may also have an envelope over its hits, a hit by hand (`poke`), a send; the band a swing, a bar that stutters (`loop_n`), HISS through the tiled room (`tile`), a rumble that outlives a muted kick (`ghost`). All of them off unless set |
| `k_look.h` | Ten ways to draw a hit; needs only `cv_rect` and `RGB`, so it draws on the FM-1 and on a web page |
| `k_rest.h` | Which of a groove's sounds are here, so that they are not all here at once: the kick always, the low hardly ever away, the rest coming and going one at a time. SCAB and QUARTERS use it |
| `k_bears.h` | Four line-drawn bears in towels on a sauna bench, drawn by code from what is heard. SWEATBOX and TENEMENT draw them |

- **A new toy** is a list of what plays and what the knobs do to it. `sketches/kindling` is one, in some 50 lines: copy the folder,
  change its names, `make sketch-host S=NAME`, `make sketch-check S=NAME`. It gets the plain screen of `sketches/common/sk_app.c`.
- **A new sound** is one line in `K_CUT[]`. Put 0 for its level, then `build/kit_level write parts/k_cuts.h` (the command is at the
  top of `tools/kit_level.c`) measures it against the others and fills it in. Keep the lanes' cuts together. A HISS is the exception: most of it is
  the room, which `kit_level` has none of, so it leaves those levels alone. Set them by ear or by measuring in OFFCUTS.
- **A new pattern** is one line in `K_PHRASE[]`: `X` loud, `x`, `o` soft, `~` slides, `-` held, `.` nothing.
- **A new voice** is a struct, a `strike`, a `run` (0 when it added nothing: then it isn't mixed), a row in `K_VOICE[]` and a place in `k_state`.
- `make parts-check` plays every cut with every prop at both its ends, and fails on a prop nobody can hear.
- The numbers are the toys', the code is one voice where they had several: near them, not sample for sample. The toys keep
  their own engines.
