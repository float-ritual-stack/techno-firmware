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
| `vibes.h` | The VIBES' tables, shared by `app.c` and the renderer (`vibe=SEC:N`) |
| `tools/render.c`, `tools/preview.sh` | Offline renderer with the measured report (knobs, touches, CALLs and keys at given seconds); publishes the preview site |
| `guide/music-feels-wrong.html` | Evan's field guide (symptom, word, what to turn), with live Wrong/Better demos; `make preview` publishes it at `/guide/` |
| `tools/trace.py` | Replays a session pasted from the emulator ("Copy session") in the host simulator, a line a gesture |
| `tools/session.mjs` | The same for a session shared from TENEMENT's, HANDS', THUMBS' or THUMBS 3D's phone page: what the hands did, in words, and `--wav` for the sound |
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
    make vibes      # every vibe, forty seconds each, mixed in as the VIBES page does it; make preview-vibes publishes it
    make ritual     # the five phases bleeding into each other, the temper all the way up (out/ritual.wav); make preview-ritual publishes it
    make scrunch    # SCRUNCH, JUICE, SNAP and WHO swept over three minutes; make preview-scrunch publishes it
    make sounds     # the voices' knobs, the roll, the rumble and the unz, one after the other; make preview-sounds publishes it
    make long       # four hours of the engine, checked (minutes; not part of make test)

## Shared code and lint

- **Look here before writing a helper.** `parts/p_math.h` has the arithmetic. `sketches/common/ui.h` has the words, notes, dials
  and sound-out every sketch's app uses; beside it `ui_knobs.h` (the one-screen sketches), `ui_order.h` (typed orders from the
  hands to the audio interrupt), `ui_pages.h`, `ui_note.h`. What a toy does differently stays in the toy.
- **Name the cases.** A mode or an order is an enum, and a `switch` over it has every case and no `default`: `-Werror=switch`
  turns a forgotten one into a build error. A list of facts is a table (`app_expect`'s `sk_fact`), not an if-chain.
- **A phone page's messages are typed** (`pocket/*/orders.d.ts`): the calls are read from the C, so a misspelt `ph_` name or a
  missing argument is a lint error.
- **`make lint`** (about 10 s; the first time it installs its tools) counts type errors, long or branchy functions and copied functions, file by
  file, against `tools/lint/baseline.json`. A count may go down and never up; after lowering one, `make lint-lower`. `node
  tools/lint/lint.mjs --show FILE` lists what a file has.
  It also runs `sketches/device_names.sh`: a shared function inside `#ifdef PLAT_HOST` builds in the simulator and not on the FM-1. If a count must go up, change the baseline by hand and say why in the commit.
- **Old toys are kept as references** (Evan, 2027-01-01). Simplify the code in them; don't remove them for being unused.

## Preview

`https://float-box.tail2a183e.ts.net:7331/` (tailnet only): `/emu/` is the firmware in the browser, `/listen/` the
renders. A user service serves `site/` on 127.0.0.1:7332 (`systemctl --user status timemachine-preview`) and
`tailscale serve --https=7331` fronts it. `make preview` is all it takes to update what the URL shows.

The same site is at `https://bbs.floatbbs.net/tm/`, public and with no login (Evan, 2026-12-11: the app's built-in browser
blocks the tailnet URL, and a login kept prompting). The route is in `/etc/caddy/Caddyfile`.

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
  cannot aim at tempo, and loading a vibe drops all four hands (`hands_off`); the mutes are the player's and stay.
- **The pad's kinds differ in the audio loop too** (ABYSS is driven; GLASS rings through a wider filter), and the pad's ENV under
  the middle chops it to the 8ths (`p_gate`); over the middle it only swells more slowly.
- **The chord's knobs are the stab loop's too** (ENV, TONE, TUNE, KIND), and the chord's TONE is read while a chord
  rings, not only when it is struck. The sub's TONE folds it over; the fold opens as the sub returns from the kick.
- **The unz is a voice of its own** (`unz_play`, `z_*`): over 0.6 it takes every off-beat, the kick shuts it, and it
  follows the hats' LEVEL, ENV, KIND and mute. It fills the top stem, so checks that measure another voice there
  run with `unz` at 0.
- **A vibe is mixed in, never cut in** (Evan, 2026-12-11: switching "sounds like a dj trainwrecking"). `vibe_load`
  stages the whole set (`tm_stage`) and `tm_swap` brings it in: no kick, the hats roll, the echo takes nothing new; on
  the next one the set lands, the echo is emptied, and THE WALL (reason 5). `build/checks swap` is the check. Anything
  that loads many knobs at once must go this way; a tempo or echo-time jump in the middle of a bar is the train wreck.
- **The spec was a seed, not a contract** (Evan, 2026-12-11: "you have permission to fuck shit up and deviate from the spec
  in the name of awesome"; "fail spectacularly, not succeed boringly"). Make the interesting decision, render it, say what
  is unheard. Keep the hardware safe and the firmware recoverable; everything else is expendable.
- **The machine has a temper** (`TM_P_TEMPER`, `temper_bar`): rage builds with every kick that lands; past a fifth the kick
  has children (`eco`, rule 30 sown from the kick's own bar), past 0.6 its bar rots (`rot`), at 1 it loses it: a bar of
  nothing, tender bars with no floor, then it comes back (WALL reason 6; quietly on odd fits). Three fits and it is spent
  for a while. A fit waits until no hand has turned anything for 4 s (it ate the hats Evan was turning, 2026-12-12), and
  hats a hand holds (`keep`) play on through the tender bars. Silence is counted (`hunger`) and hands are held against it (`grudge`). `build/checks temper`; every other
  check runs with TEMPER at 0 (the `tm_init` macro at the top of `tools/checks.c`).
- **A vibe bleeds in, or cuts** (`tm_bleed`, BLEED on the VIBES page; 0 is the cut on the one). The knobs cross in five lanes
  (`tm_lane`: top, space, middle, low, floor), choices flip on a one, the tempo moves only on a one and a tenth at most.
  `tm_set` takes a knob out of a crossing: `app_render` therefore sends only the wants that changed (`sent[]`), and what a
  crossing moves flows back into `set.par` (`flowed[]`). Sending every want every block kills the crossing.
- **VIBES page:** K1 TEMPER (SCRUB while a crossing runs), K2 PACE, K3 BLEED, K4 walks a cursor that loads where it rests.
  RITUAL (key 15) walks INSECTS, WOBBLE, THE WALL, INDIA, PYTHON by PACE, and moves on when the machine loses it (the tender
  bars are the way there); a knob turned by hand is kept through the next two places (`mine[]`). SKELETON is key 16 (down to kick and sub; `tm_bones`); SURPRISE has no key now.
- **The arranger** (`ar_sec`, `cast_bar`, `cast_g`) is one state for the whole, after `guide/music-feels-wrong.html`
  (Evan's field guide, 2026-12-11): FOUNDATION (kick and sub alone), DEVELOPMENT (hats or tick, the pad under it), PEAK
  (32..48 bars; the pad leaves, the chord and the bleep come, one in front), RELEASE (all out but a little pad). Budgets
  0/2/3/1 voices; sections are whole 16-bar phrases and change only on a 16-bar line; a voice that leaves rests 16..32 bars,
  one comes only after another has left, on a line of four. A DEVELOPMENT that leads to a PEAK breaks its last four bars
  and the PEAK lands with THE WALL; other breaks only in a PEAK past its eighth bar; a PEAK's last break comes back into
  RELEASE with no wall. The bleep plays a motif (`mo_*`: a call bar, then the chord answers where it began, or the bleep
  answers itself an octave down); it changes rarely, and a PEAK brings back the one before half the time. The foot shows
  the section and the phrase. Layers: voice > the player's LEVEL and mute > the arranger. A voice a hand works on (its
  VOICE or SOUND knobs, a level turned up, a mute let go, a key on ARP, an agent) is HELD in for 64 bars (`tm_keep`,
  `want_keep`) and counts against the budget. The voice tabs show it. `build/checks cast` and `sec`; every other check
  runs with `cast_free` (the macro at the top of `tools/checks.c`).
- **SOUND** (EDIT again; EDIT: VOICE > SOUND > MOD) is each voice's own four, `TM_DP(voice, n)` from `TM_P_DEEP` on, named in
  `tm_par_name` and `DP_NAME`: kick CLICK SNAP DROP FALL, sub GLIDE DRIVE BODY DUCK, pad ATTACK (20 ms..90 s) RELEASE (to 2 min)
  DRIFT FILTER (low band high notch), chord HOLLOW (combs on the root and fifth) METAL SWELL BITE, bleep RES GRIT SWEEP NOISE,
  hats GRIT WIDTH OPEN AIR, tick RATIO INDEX PAN CHIRP. Vibes and RITUAL leave them alone (they are yours, like TEMPER).
  The kick's four do not touch WHY STILL HERE's kick; the bleep's do not touch the CALLs' phrases.
- **A CALL rides the floor** (Evan, 2026-12-12): the kick goes on under the memory, a crash marks its one, the hats and
  the chord drop to half and the unz to 0.4 while it speaks. No break, no WALL after it. WHY STILL HERE keeps its own empty bars.
- **The screen jumps on the kick** (`thump`, `kick_swell`): the canvas swells from its centre (14% on the pictures, 3% on a
  page, none while FX or SEQ is held) and falls back over 120 ms, redrawn every 30 ms meanwhile; the arc flashes white. On the picture a hat slides its rows apart in bands of three, 6 px falling over 45 ms (`shear`), and the clap
  turns it to its negative for 80 ms (`flip`; on a page the arc goes pink). The engine counts them (`hat_n`, `clap_n`). The host
  shouts on what changed (`shout`, `draw_banner`, FONT_M, upper case only)
  in Ann Steel's register (Evan, 2026-12-11: "kAren brings the ann steel vibes"): chipper, deadpan, pleased with everything,
  red on a yellow band over a purple curtain, and a second voice answers in brackets a beat later. The section, NEEDS A MINUTE,
  THE WALL and IT LOST IT ("(EVERYTHING IS FINE)") talk over the small lines: voices greeted in and thanked out ("(THAT WAS
  ME)"), and on the idle picture a pleasantry every 32 bars ("THANK YOU, MY TIME"). A CALL's name stands alone on the
  curtain: nobody answers his words.
- **Six seconds without a hand and the screen is a picture** (`draw_idle`; the eclipse is the temper), except on VIBES
  while a crossing runs.
- **BEAT and BASS** (the BASS page, third behind ARP) are the floor's shape: BEAT is where the kick falls (FOUR, HALF,
  DEMBOW, WALL), BASS the bassline (the machine's roll, OFFBEAT, BUNKER, PHASE 12, LIMP 7; the last four are from Evan's
  Low End Lab). Every vibe should differ in these, in tempo and in the kick's kind: they sounded alike while only
  the decoration changed.
- **New knobs go at the end** (`TM_P_X` onward: sends, SPACE 2, the arp), never inside the voices' block: saved
  settings keep their places. A change to a choice knob's number of places (TARGET has seven) must migrate what is
  saved (`app_init`, `SET_MAGIC8`). A new knob needs a line in BOTH default tables (`X0` in the core and in `app.c`) and a
  new `SET_MAGIC` with the old one read in `settings_read` (TEMPER: `SET_MAGIC9`).
- **SCRUNCH** (GLO again; Evan, 2026-12-12: "the juiciest scrunchiest track ever") crumples the middle: SCRUNCH folds it over
  itself and holds its samples (up to eight), JUICE is a resonant low-pass that squelches open on every 16th, SNAP how fast it
  shuts, WHO what goes in (the middle, + the sub as built, + the top). It is applied before the taps, so the MID stem hears it.
  Its four are the last knobs (`TM_P_SCRUNCH`, `SET_MAGIC` TMAC); vibes and RITUAL leave them alone. `build/checks knob:scrunch`.
- **Knobs have momentum** (`fly_run`; Evan: "i keep wanting to nudge things"): a knob let go faster than some 90 hundredths a
  second, eight fast detents in a row, runs on, slowing over a sixth of a second, until it stops or meets an end. A choice knob, the seed and TEMPO
  never run on (one clock); another knob or another page stops it. The host's `expect flies` counts what it moved.
- **Pages behind a button** are in `STACK` in `app.c` (FX: SPACE, SPACE 2, ECHO SENDS, CAVE SENDS; ARP: LOW, ARP, BASS;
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
