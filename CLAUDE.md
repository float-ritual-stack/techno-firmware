# TIME MACHINE // FM-1

A generative hypnotic-techno firmware for the M-VAVE FM-1, on fm1-base. The spec is the source of truth for the
concept; ask before deviating from it. `HANDOFF.md` has the milestones: M0 is done by Evan's ears; M1 (the Salience
Curve), M2 (three beds and a space) and M3 (the control surface) are built and wait for them. So do three pages
beyond SPEC's table that Evan asked for on 2026-12-10: LOW (roll, pluck, rumble, unz), VOICE and MOD (each voice's
tune, env, tone, level, and one modulator), and an itch that gives up by itself after a quarter of the arc. And the pages
from his "Go wild" of the same evening: sends for every voice, SPACE 2, ARP, VIBES and MOTION (the outline's decision
"Pages beyond SPEC" lists them).

## Where the project is tracked

The ep0ch outline `techno-firmware` (this folder's `.ep0ch` binds it). Its page `[[TIME MACHINE // FM-1]]` shows
what waits on Evan, the milestones, ideas, decisions and listening notes; "How we work on TIME MACHINE" there has
the conventions. The outline's `[[spec]]` is the copy to edit; `SPEC.md` is its snapshot. Firmware Hub listing is
deferred (Evan, 2026-12-09).

## Layout (the fm1-base app convention, as RAND and AMB-1 use it)

| Path | What |
| --- | --- |
| `dsp/tm_core.c`, `.h` | The sound core: plain C, no libm, no malloc, no I/O, state in one struct. Same file on desktop, browser and device |
| `app.c`, `app.h` | The fm1-base app: `app_render` (audio interrupt) calls the core; `app_frame` (main loop) is knobs and screen |
| `fm1.toml`, `words.tsv` | Build settings; the screen reader's words |
| `tests/basic.txt`, `tests/emu_test.mjs` | Host simulator script; the emulator's wasm under node |
| `tools/render.c`, `tools/preview.sh` | Offline renderer with the measured report (knobs, touches, CALLs and keys at given seconds); publishes the preview site |
| `tools/trace.py` | Replays a session pasted from the emulator ("Copy session") in the host simulator, a line a gesture |
| `tools/checks.c` | The engine's checks without ears: determinism, the arc, the itch, the CALLs, the keys, and for every knob that its two ends differ. `build/checks list` |
| `fm1-base/` | Submodule (pinned). Do not edit; its toolchains live in `fm1-base/.toolchain` and `.venv` |
| `.emsdk/`, `ref/`, `build/`, `out/`, `site/` | Ignored: Emscripten, reference firmwares (RAND, AMB-1, HYP-1, DUB-1), outputs |

## Commands

    make setup      # once per machine: pinned JieLi toolchain, SDK files, Node, Python env, Emscripten 6.0.10
    make test       # engine checks + host simulator test + emulator test. Run before every commit
    make fw         # build/timemachine.fwsc, with the device linker's checks (no doubles, RAM budget)
    make preview    # emulator + a 30-minute render (mp3, spectrogram, report) into site/   (SECS=, SEED=)
    make m0         # the 30-minute WAV alone, with csv logs, into out/
    make tour       # every CALL and every kind of key in five and a half minutes (out/tour.wav); make preview-tour publishes it
    make sounds     # the voices' knobs, the roll, the rumble and the unz, one after the other; make preview-sounds publishes it
    make long       # four hours of the engine, checked (minutes; not part of make test)

## Preview

`https://float-box.tail2a183e.ts.net:7331/` (tailnet only): `/emu/` is the firmware in the browser, `/listen/` the
renders. A user service serves `site/` on 127.0.0.1:7332 (`systemctl --user status timemachine-preview`) and
`tailscale serve --https=7331` fronts it. `make preview` is all it takes to update what the URL shows.

## Rules that are easy to get wrong

- **Two contexts.** `app_render` runs in the audio interrupt, `app_frame` in the main loop. The engine belongs to
  the interrupt: the main loop writes `volatile` wants, `app_render` applies them. Never call `tm_*` setters from the UI.
- **No `double`, no libm on the device.** Single-precision FPU only; the device build refuses soft-double. Write
  `1.0f`, use `fastmath.h` in the app and nothing in `dsp/` (`make check` and `make fw` both verify).
- **Slow things need integer phase.** A float phase accumulator stalls at LFO rates; the core uses 32-bit phases
  ticked every `TM_CTRL` samples.
- **Determinism is a test.** Same seed and any block size give the same audio (`make check`). A change that breaks
  it is a bug unless the change is meant to alter the sound.
- **Nobody here can hear it.** Report what was measured (the render's report, the spectrogram) and say plainly that
  the sound is unheard. Evan listens at `/listen/`.
- **Every knob position must sound good** (SPEC): map knobs into curated ranges inside the engine, never raw.
- **Big buffers** (delay lines, reverb) go in the pool (`PLAT_POOL`), not `.bss`: 96 KB of RAM, 336 KB of pool.
- **Not yet run on a real FM-1.** CPU load on the device is unmeasured (`plat_cpu_pct` is on the screen's foot).
  If the audio path stutters there, see `PLAT_RAM_CODE` in `fm1-base/include/plat.h`.
- **`id_prefix`** is `FM-1_2019`: no listed firmware used it, or the three-digit `FM-1_201`, in the Firmware Hub
  catalogue on 2026-12-09. Nothing reserves it; check again at thefirmwarehub.com/submit/#check before a release.
- **Before a release or a public push:** `words.tsv`'s `# url:` names the tailnet preview host and must become the
  public site; `fm1.toml` still lacks author, description, install, repo and screenshot (a release build refuses).
- **The device has no libc either.** `strcmp` links on the host and not on the FM-1: `make fw` is the check.
- **Evan's words stay his.** The CALLs' names, dates and lines and the lore pools in `app.c` are copied from
  `ref/grief-tracker/src/data/` as written. Do not reword, soften or add to them; the machine's own lines are
  the lower-case ones.
- **Nothing protects the defaults** (Evan, 2026-12-10): this is a toy for one. Re-voice the engine whenever it
  makes it hit harder; the checks follow the sound, not the other way round.
- **The presets do not follow their own voice's knobs.** WHY STILL HERE's kick ignores the kick's knobs and the CALLs'
  phrases the bleep's; `build/checks kept` is the check. Other knobs still colour those bars (RUMBLE under the WHY
  kick, the sub's and the pad's knobs). The tick follows its own knobs now (four kinds), and so does the pad.
- **One clock.** Only the itch drags the tempo, and the echo is dragged with it (`echo_fit`, a bar at a time). Anything
  that bends `step_now` without the echo following puts every repeat off the beat (hands used to hurry it, and a MOTION
  hand could sit on TEMPO: either may be the train wreck Evan heard on 2026-12-11; unconfirmed by his ears). MOTION
  cannot aim at tempo, and loading a vibe drops all four hands and the mutes (`hands_off`).
- **The pad's kinds differ in the audio loop too** (ABYSS is driven; GLASS rings through a wider filter), and the pad's ENV under
  the middle chops it to the 8ths (`p_gate`); over the middle it only swells more slowly.
- **The chord's knobs are the stab loop's too** (ENV, TONE, TUNE, KIND), and the chord's TONE is read while a chord
  rings, not only when it is struck. The sub's TONE folds it over; the fold opens as the sub returns from the kick.
- **New knobs go at the end** (`TM_P_X` onward: sends, SPACE 2, the arp), never inside the voices' block: saved
  settings keep their places. A change to a choice knob's number of places (TARGET has seven) must migrate what is
  saved (`app_init`, `SET_MAGIC8`).
- **Pages behind a button** are in `STACK` in `app.c` (FX: SPACE, SPACE 2, ECHO SENDS, CAVE SENDS; ARP: LOW, ARP;
  SEQ: PATTERN, HITS, RATCHET; LFO: DRIFT, MOTION). HOME again is VIBES; OCT is MIX. New pages get new ids at the end.
- **MOTION and the mutes live in the app,** not the engine, and are not saved. MOTION is four hands (SELECT picks one,
  ALGO walks AIM a voice at a time). VIBES are tables in `app.c`; any knob there walks them. On ARP every key is a
  note (`tm_note`, through the `nq` queue): the bleep plays it and the arp stands on it.
- **Names of knobs** come from `tm_par_name` in the core (`kick.tune`, `roll`): the tools, the host script and the
  renderer's `set=SEC:NAME:V` all use it.
- **The FIELD knobs' meanings are provisional** (DEPTH leans memory, HEAT leans tension, SPIN is the drift's
  speed): SPEC names the knobs but not what they do.

## Where the ecosystem's rules are

- `fm1-base/README.md`, `DESIGN.md`, `include/plat.h` (the platform's calls), `template/` (the smallest app),
  `docs/FIRMWARE-JSON.md` (hub metadata and allowed tags)
- Firmware Hub listing needs: a `LICENSE`, a GitHub release with the `.fwsc`, its own identity, an `fmhub.json`,
  and a test on a real FM-1 (https://thefirmwarehub.com/fmhub.md)
- Closest cousins, in `ref/`: AMB-1 (generative ambient, the parent design), HYP-1 (generative hypnotic techno),
  DUB-1 (self-playing dub techno). Study how they do it; borrow no code without checking the licence.
