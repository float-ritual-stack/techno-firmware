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
