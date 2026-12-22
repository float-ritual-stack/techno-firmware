# Saturday on the FM-1 · 2026-12-12

Two independent instruments live beside TIME MACHINE. Each builds its own firmware against the same pinned `fm1-base`. HOME switches modes **within** an instrument. Neither has been tested on physical hardware. These are development builds, not flash instructions.

## Rebuild from a clone

From the repository root on Linux, run `make setup` once for the submodule and toolchains. Then:

```sh
make test                    # TIME MACHINE only
make -C wiggle test fw
make -C underpass test fw
make -C wiggle preview       # requires ffmpeg; writes site/wiggle/
make -C underpass preview    # writes site/underpass/
python3 -m http.server 8000 --bind 127.0.0.1 --directory site
```

Open `/wiggle/` or `/underpass/` on localhost:8000. Packages land in each app's `build/` directory. Generated audio, web builds, toolchains and reference recordings aren't source. Optional: `make -C underpass bench FM1_LIVE=/path/to/fm1-live` runs the compiled package at two simulated clock rates. We used fm1-live 0.6.0; it does not measure real device load. Before release, check identities, replace private preview URLs, complete metadata and establish hardware recovery.

## [Little Fucker Wiggle](wiggle/) · 07 / Songbook

![Six views of Wiggle](underpass/guide/wiggle.png)

- **Locked Groove** starts with Side Street alone. Layer up to three of sixteen records. Turn SELECT to SHAPE, then change the tail and tone. `decks.h` is the sound and `editor.h` is the working copy. SAVE/REC stores and recalls one RAM snapshot; a restart loses edits.
- **Filthy Creature** (HOME once): PRESETS changes the song. White keys feed it phrases; leave space for the reply. The first four black keys mute parts. Keep the visible mute feedback and the softened vocal drive. Folding the entire mix made SCRUNCH painful. See `zoo.h`, `calls.h` and `songbook.h`.
- **SWAT** (HOME twice): play the illuminated targets before the bug moves. The gates show the knobs. See `art.h` and `crate.h`.

[Performance guide](wiggle/guide.html). `wiggle/underpass.c` and `afterimage.h` are the original desktop studies, not the current Underpass firmware.

## [Underpass](underpass/) · 03 / Crank

**Underpass** (126 BPM) leaves a gap after the pulse. **Half Light** (102) sustains a low note across it. `engine.h` runs these two. The listening reference was [Zartbitter](https://t-raumschmiere.bandcamp.com/album/zartbitter-ep), particularly the warm melancholy of Bittersüss. No reference samples are embedded.

**Crank** (HOME twice): seven pins against four kicks. Hold ARP to wind up, release, then hold FX to drop the kick. `crank.h` contains the wheel and `wheel_ui.h` the controls. Preserve this kick as a listening baseline: the first version disappeared behind the drone. The revision lengthens the body near 68 Hz, adds pitched attack and ducks the surrounding voices. Evan: “that sounds better”. Still to hear: long sessions with the reeds wide open, and whether Creature's fatigue pass was enough.

![Crank, Voice, Wheel and Arc](underpass/guide/pages.png)

In the browser, scroll SELECT to change pages, or [latch SEL with right-click or Shift-click](underpass/guide/mouse.png), click ENV / EDIT / LFO / GLO and click SEL to release. [Full panel](underpass/guide/panel.png) · [Compiled package in the emulator](underpass/guide/fm1-spin.png).

## [Same Room](underpass/SAME-ROOM.md) · 04 / the fourth side

The Fidget idea below became one band playing seven scores. The question was how to jump from one to another and still sound “like they are in the same universe”. Turn PRESETS one notch left from startup, or HOME three times. The three original sides are still separate; the continuous transitions are **inside** Same Room.

## [FETCH](fetch/) · 01 / a252a99d

A generative techno fidget instrument: a dry kick and delayed sub swell, wooden taps captured without snapping, and a rubber creature that answers with their spacing. KEEP pins a phrase; THROW BACK changes it offstage; BONES leaves the kick and sub. The same sound engine runs on desktop, in the browser and in the FM-1 development package.

Run `make -C fetch test fw preview` with the repository's pinned toolchains, then serve `fetch/build/` and open `/play/`. [Playing and build guide](fetch/README.md) · [listening timestamps and validation](fetch/REPORT.md). Build outputs and recordings are generated locally and excluded from Git.

## [OVERPRINT](overprint/) · 03 / Wet Ink

A visual instrument alongside the firmware apps: two geometric decks, playable dot-grid phrases, four macros, gesture loops, memory, MIDI and autonomous movement. WET INK is its pixel rendering update, with a 240 × 240 RGB565 screen study. The browser and terminal are playable; native OVERPRINT firmware is still pending. Saver supplied a visual reference and credited helper code; this repository is the app's home.

From this repository root, `bun overprint/server.ts` starts the browser on localhost:8810 and `bun overprint/cli.ts --text` starts its terminal instrument. For development checks, run `cd overprint && bun install --frozen-lockfile && bun run check && bun run test`. [Playing and MIDI guide](overprint/README.md) · [visual update](overprint/WET-INK.md).

## [Sketches](sketches/), [studies](studies/) and [parts](parts/) · the restart

Small dark instruments with four knobs each: zero, inc, map, recall, interference, lowblow, chitin and chitin-feral (the balloon-dog strangler before it had a leash). `studies/` is the sound lab behind them: WHOMP, TOK, SMEAR, CHITIN, SLUDGE and GHOST, one voice at a time. `parts/` holds the shared voices. Nobody has run any of them on a real FM-1.

Run `make sketch S=chitin` or `make study S=ghost`. The engine they restarted from is kept in [archive/time-machine-1](archive/time-machine-1/).

## Fidget · original design sketch before Same Room

Open [the silent 240×240 display study](underpass/guide/fidget.html) locally in a browser. Tap the wheel, click the tunnel to fold it, drag a tile vertically. The study has one eight-step pattern and four controls shared across the tile rows. It doesn't yet implement four independent rings or twelve distinct parameters.

- [Hypno-fidget v3 / DFAM](https://my.ep0ch.sh/pub/o/gurgle/p/0ce999a9-0060-4479-86b5-01dda269a856/artifact/10): angle picks a step, radius biases the groove. A tap sounds immediately and leaves an accent as the pattern slowly changes shape.
- [FLOAT.TERMINAL / Hypno-Fidget](https://hypno-fidget-terminal.ritualstack.ai): independent Euclidean rings and a playable FX core. Try 16 / 7 / 11 / 13 sixteenths for kick, percussion, reed and strings. The counters realign after 16,016 steps (31:47 at 126 BPM); the audible pattern can repeat sooner. Start sparse. Keep the kick grounded.
- [The Maw](https://my.ep0ch.sh/pub/o/gurgle/p/986c3561-f928-4695-829d-b0121e5b7105/artifact/9): four knobs across, SELECT down three rows. Make each tile show the actual effect of the control. [Culture Medium](https://my.ep0ch.sh/pub/o/gurgle/p/b5027194-4a4b-4236-830e-2241ae51c6aa/artifact/10) suggests letting gestures leave rhythmic traces.
- [Grotto](https://github.com/e-schultz/i-should-be-sleeping-but-techno), [Sound Shapes](https://github.com/e-schultz/sound-shapes) and [Neo Artifacts](https://pixelated-mystic-artifacts.ep0ch.sh/) supply the orbital, contour and tunnel vocabulary.
- [Copy of a Copy Grotto](https://copy-of-a-copy-grotto.ritualstack.ai/) ([source and screenshots](https://github.com/ep0ch-artifacts/copy-of-a-copy-grotto/tree/78d9685)) is a different Grotto. The drawing changes from a paper blueprint to a luminous knot on PLAY. Try that transition as a legible transport state; let the spines follow the kick envelope, not a decorative timer.

- [Plastik Loop](https://github.com/ep0ch-artifacts/plastik-loop/tree/bb86a8c) has a visual scene timeline. Pair it with FLOAT.TERMINAL: keep the orbital score visible while the backdrop changes. Let the player hold a view. If it moves unattended, use a musical boundary (e.g. the return of the seven-step ring to the downbeat after seven bars), rather than a fixed 15-second timer. No change to the notes.

**Two reference screens, not firmware captures.** The thin wave lines and dim bars in Plastik Loop could show the same notes as the orbits: one line per voice, a faint bar per step, and an expanding circle at each strike. Keep this quiet view available when the player wants to let it run.

[![Plastik Loop: waves over dark bars](underpass/references/plastik-loop.png)](underpass/references/plastik-loop.png)
[![FLOAT.TERMINAL: orbital sequencer with a cyan core](underpass/references/hypno-fidget.png)](underpass/references/hypno-fidget.png)

[Listening history and handoff in gurgle](ep0ch://gurgle@float-2/b/236108f8-bbc7-4674-b41c-e3d86e23126a) · [Illustrated guide](ep0ch://gurgle@float-2/b/abb07bae-9641-46c2-bda0-d4ef5b1d1be3)
