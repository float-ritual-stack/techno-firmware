# Sketches

Small, playable instruments on the same FM-1 foundation. Each one tries a different idea. The experience is what
counts, not the code. The first engine is kept as a record on the branch `archive/time-machine-1`.

## Where the first ones started

These are how the first sketches were made after TIME MACHINE sprawled, not law. They grew out of a brief Evan pasted for
the restart on 2026-12-14 ("four genuinely expressive controls", "no elaborate navigation"), and we hardened it into
rules it never was. A sketch does whatever suits it: GNOMON has eleven pages of values and saves its sounds, because
what was wanted there was to get at the sound.

1. **Four knobs.** K1 to K4, and every one worth exploring. The first sketches have no pages, modifiers or menus.
2. **Every knob is audible alone, at every position.** `make sketch-check` fails any quarter turn that moves nothing.
3. **No knob depends on another.** A knob that does nothing at 0 leaves the others dead (JUICE at 0 made SNAP dead).
4. **One knob, one thing.** A knob never acts on a voice that is not playing, and never does three jobs.
5. **Groove first.** Start from a kick, a sub, one percussion voice and one strange voice. Add a sound only when it
   makes a relationship better.
6. **The process must be worth hearing as it is.** Use established methods (Euclid, In C, phasing, Turing Machine,
   Grids-style maps). Do not add a system to rescue a dull one.
7. **A still hand is listening.** Left alone, the sketch sits in its groove. It is not obliged to change.
8. **The hand wins at once.** A turn is heard immediately. The machine never overrides the hand.
9. **The screen is quiet.** It shows the knobs and where the groove is, without banners or shaking.
10. **Nothing is saved.** Each boot starts at the defaults (`SK_DEF`), unless the sketch brings its own `app.c`.
11. **Dark and recessive by default, never bright and forward** (Evan, 2026-12-14: "you tend to drift towards very
    bright forward"). The references are T. Raumschmiere (Zartbitter, Bittersüß), Sleeparchive, Plastikman's Closer
    and Consumed, and Low Blow: sludge, murk, sounds that sit back in the dark and come forward rarely. Upper mids and
    highs are a treat, not the default; a new sound starts dull and close to the floor, and is brightened only if it
    disappears. Never reinterpret his references through a brighter genre (house, 90s, acid, trance).
12. **Report what was measured.** Nobody here can hear it. `render.txt` carries the numbers, and Evan's ears decide.

## Making one

Copy `sketches/zero/`. A sketch needs `core.h`, `core.c` and `app.c`. Optional: `tests/basic.txt` (the host
simulator script), `fm1.toml`, `words.tsv`, and an `app.h` of its own.

- **The core contract** is in `common/sk.h`: `sk_init`, `sk_set`, `sk_render`, `sk_step`, plus `SK_KNOB[]`, `SK_DEF[]`,
  `SK_NK`, `SK_TITLE`, `SK_ABOUT`, `SK_MEM_FLOATS`. A sketch that opens up the values under its knobs also has `SK_DEEP`,
  `SK_PAR[]` and `sk_deep` (see `gnomon/`): the renderer then takes them by name, `kick.start=300`.
- **Core code** is plain C with single-precision floats only: no libm, no libc, no malloc, no double.
- **`sk_init` sets every field.** The renderer fills the struct with junk first, to catch fields left unset.
- **Zero things with `sk_zero`,** not with `= {0}` or a plain loop. Either can compile to `memset`, and the FM-1 has no
  libc.
- **Count everything slow in samples,** never in calls. The same seed must give the same audio at any block size.
- **Big buffers** come from the `mem` pointer. The app keeps that memory in the pool.
- **Parts** are in `parts/` (see `parts/README.md`), header-only. Include what you use.

## The commands

```
make sketch S=NAME          host simulator + emulator, the host test, the emulator test
make sketch-fw S=NAME       the firmware image, under the device linker's checks
make sketch-check S=NAME    determinism, NaN, peak, the audibility table, nothing linked, frame size
make sketch-render S=NAME   SK_SECS=180 SK_SCRIPT="k1=30:0.8 k2=0.1" -> out/sketch-NAME.wav and the report
make preview-sketch S=NAME  site/sketch/NAME/ (play it) and a 3-minute render, listed on site/sketch/
make parts-check            every part compiles clean, links nothing, runs finite
```
