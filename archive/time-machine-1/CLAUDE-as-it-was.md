# TIME MACHINE // FM-1

A generative hypnotic-techno firmware for the M-VAVE FM-1, on fm1-base. The spec is the source of truth for the
concept; ask before deviating from it. `HANDOFF.md` has the milestones: M0 is done by Evan's ears; M1 (the Salience
Curve), M2 (three beds and a space) and M3 (the control surface) are built and wait for them. So do three pages
beyond SPEC's table that Evan asked for on 2026-12-10: LOW (roll, pluck, rumble, unz), VOICE and MOD (each voice's
tune, env, tone, level, and one modulator), and an itch that gives up by itself (he asked for a quarter of the arc; it is
a sixteenth now, see the rules). And the pages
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
| `dsp/tm_defaults.h` | Every knob as built, in the device's hundredths: the one table, read by the core (`tm_init`) and by `app.c` (`par0`) |
| `vibes.h` | The VIBES' tables, shared by `app.c` and the renderer (`vibe=SEC:N`), and `VIBE_KEEPS(p)`: the knobs no vibe touches |
| `tools/render.c`, `tools/preview.sh` | Offline renderer with the measured report (knobs, touches, CALLs, keys, `anchor=`, `hold=`, `mutate=` and `drop=` at given seconds; how far each row of the weather moved its knob); publishes the preview site |
| `guide/music-feels-wrong.html` | Evan's field guide (symptom, word, what to turn), with live Wrong/Better demos; `make preview` publishes it at `/guide/` |
| `tools/trace.py` | Replays a session pasted from the emulator ("Copy session") in the host simulator, a line a gesture (`--before-room`: one played before 2026-12-14, its white keys under SEL) |
| `tools/checks.c` | The engine's checks without ears: determinism, the arc, the itch, the CALLs, the keys, a key's note on every voice (`play`), the weather, the kept hats, the top, and for every knob that its two ends differ. `build/checks list` |
| `tools/unattended.py` | How a render goes with nobody at it (levels and bands a window, repeats, abrupt bars, and the engine's own bars from `OUT.wav.bars.csv`); `--median` over several seeds, `--against` another stage's rows beside them |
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
    make lowblow    # LOW BLOW from the first one, left alone for three minutes (out/lowblow.wav)
    make ritual     # the five phases bleeding into each other, the temper all the way up (out/ritual.wav); make preview-ritual publishes it
    make scrunch    # SCRUNCH, JUICE, SNAP and WHO swept over three minutes; make preview-scrunch publishes it
    make sounds     # the voices' knobs, the roll, the rumble and the unz, one after the other; make preview-sounds publishes it
    make long       # four hours of the engine, checked (minutes; not part of make test)
    make san        # every engine check and four renders under the sanitizers (a quarter of an hour; not part of make test)
    make unattended # six seeds, forty minutes each, as built, measured: out/unattended-s2-N.measure.txt and -summary.txt, stage 1's medians beside them (UTAG=, UBASE=, USEEDS=, USECS=)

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
- **The device has no libc either.** `strcmp` links on the host and not on the FM-1: `make fw` is the check. A plain
  zeroing loop becomes `memset` once the struct passes some size (`tm_init` stores through `*(volatile uint8_t *)&p[i]`:
  `make fw` refuses any other volatile cast outside the BSP); `make check` runs `nm -u` on the core.
- **Small frames in the audio interrupt** (its stack is 7936 bytes, `fm1-base/device/app.ld`). No array a slot or a knob
  on the stack in `ctrl_tick` and what it calls: the weather sums a slot at a time through its row list (`wx_r0`,
  `wx_rn`, in the table's order, so the sums are the same floats). Measure with `-fstack-usage`; the largest is `ctrl_tick`'s, 192 bytes (the hats' re-voice).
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
- **The chord's knobs are the stab loop's too** (ENV, TONE, TUNE, KIND, the SOUND four), and they are read every control
  tick while it rings, not only when it is struck (`matter_ctrl`). The sub's TONE folds it over; the fold opens as the sub returns from the kick.
- **The unz is a voice of its own** (`unz_play`, `z_*`): over 0.6 it takes every off-beat, the kick shuts it, and it
  follows the hats' LEVEL, ENV, KIND and mute, and runs through a band of its own that every hats knob shapes (below). It fills the top stem, so checks that measure another voice there
  run with `unz` at 0. With the arranger it and the clap have a fader of their own (`top_g`, below), and outside a PEAK
  the tension fills its figure: the knob counts for 0.35 + 0.65 x `tens` of itself (`z_fill`), unless a hand holds the
  hats or THE WALL is up. The figure is read on a bar's line (`bar_start`) and only while that fader stands where the
  section holds it: under a moving fader, and in the bar it arrives in, it is the one it had (it thinned from four
  off-beats to one as a wall let go, -9 dB in the top on no mark). `build/checks top` counts the reads off that rule.
- **The hats are re-voiced** (Evan, 2026-12-14: "most things i tried to do to the hats here made no noticable impact on
  sound"; `hat_play`, `hats_coef`, `hband`, `tm_hband`). A source by KIND (noise; the metal's six squares, heard as their
  edges; dusty, noise cubed; the click), level-matched (`HATS_GAIN`, `HL_*`), into one band: TUNE its low corner (2.2..11.5
  kHz), AIR that corner's resonance (soft, peaked, whistling), GRIT after it (held and crushed finer to coarser the whole way,
  a metal comb past a third, then a high-pass of its own so TUNE, TONE and AIR still shape it), TONE a low-pass and a tilt.
  WIDTH puts the hats and the unz in the side (none at 0, it cancels in mono) and over the middle leans each hit. OPEN is
  the foot: under the middle every hit tighter, over it looser and the off-beats a wash (`h_oamp`, an envelope the closed
  hits do not choke), 1.5 s at the most. The unz runs through a band of its own (`zb`) that every hats knob shapes, at
  `Z_GAIN` 0.37. **The loud end:** a hit over 60 ms (the click counted at 7.4 times its length) and a wash over 0.3 s are
  struck softer by the square root of their length. `tm_run(e, 0)` chokes the hats and the unz within 20 ms. DEPTH reaches
  OPEN by 12. `build/checks hatknobs` (Evan's state: every quarter turn of every hats knob heard, at each KIND; `hk_verdict`
  also counts an octave band of the hats moving 3 dB against their whole), `hatknobs:dev`, `:peak`, `:free` (allowances 24,
  20 and 25, fit to the counts of 2026-12-14: a re-voicing that masks the hats again fails), `hatknobs:scrunch` (counted
  only), `corner:hats` (with a stop test); `HATKNOBS_ALL=1` prints every row. Unheard by anyone.
- **A vibe is mixed in, never cut in** (Evan, 2026-12-11: switching "sounds like a dj trainwrecking"). `vibe_load`
  stages the whole set (`tm_stage`) and `tm_swap` brings it in: no kick, the hats roll, the echo takes nothing new; on
  the next one the set lands, the echo is emptied, and THE WALL (reason 5). `build/checks swap` is the check. Anything
  that loads many knobs at once must go this way; a tempo or echo-time jump in the middle of a bar is the train wreck.
- **The spec was a seed, not a contract** (Evan, 2026-12-11: "you have permission to fuck shit up and deviate from the spec
  in the name of awesome"; "fail spectacularly, not succeed boringly"). Make the interesting decision, render it, say what
  is unheard. Keep the hardware safe and the firmware recoverable; everything else is expendable.
- **The machine has a temper** (`TM_P_TEMPER`, `temper_bar`): rage builds with every kick that lands; past a fifth the kick
  has children (`eco`, rule 30 sown from the kick's own bar), past 0.6 its bar rots (`rot`), at 1 it loses it: a bar of
  nothing, tender bars with no floor (but under a hand on the kick: below), then it comes back (WALL reason 6; quietly on odd fits). Three fits and it is spent
  for a while. A fit waits until no hand has turned anything for 4 s (it ate the hats Evan was turning, 2026-12-12), and
  hats a hand holds (`keep`) play on through the tender bars. Silence is counted (`hunger`) and hands are held against it (`grudge`). `build/checks temper`; every other
  check runs with TEMPER at 0 (the `tm_init` macro at the top of `tools/checks.c`) but those that say so: `sec`, `top`, `drop`, `weather`.
- **A vibe bleeds in, or cuts** (`tm_bleed`, BLEED on the VIBES page; 0 is the cut on the one). The knobs cross in five lanes
  (`tm_lane`: top, space, middle, low, floor), choices flip on a one, the tempo moves only on a one and a tenth at most.
  `tm_set` takes a knob out of a crossing: `app_render` therefore sends only the wants that changed (`sent[]`), and what a
  crossing moves flows back into `set.par` (`flowed[]`). Sending every want every block kills the crossing.
- **VIBES page:** K1 TEMPER (SCRUB while a crossing runs), K2 PACE, K3 BLEED, K4 walks a cursor that loads where it rests;
  SEL and a white key load one (a key alone is a note here too). RITUAL (SEL and white key 15) walks INSECTS, WOBBLE, THE
  WALL, INDIA, PYTHON by PACE, and moves on when the machine loses it (the tender
  bars are the way there); a knob turned by hand is kept through the next two places (`mine[]`). SKELETON is SEL and white key 16 (down to kick and sub; `tm_bones`); SURPRISE is gone (its branch in `vibe_go` could no longer run).
  The sixteen keys are full: a vibe past the first twelve (LOW BLOW) has a place after SKELETON, on the cursor alone
  (`VIBE_KEYED`, `VIBE_SLOT`, `SLOT_VIBE` in `vibes.h`: a vibe keeps its index in `VIBE[]`, the renderer's `vibe=`).
- **The arranger** (`ar_sec`, `cast_bar`, `cast_g`) is one state for the whole, after `guide/music-feels-wrong.html`
  (Evan's field guide, 2026-12-11): FOUNDATION (kick and sub over the pad's dark bed), DEVELOPMENT (hats or tick, the pad
  forward under it), PEAK (32..48 bars, the longer when it is entered with `tens` at 0.9 or more, never a coin; the pad
  steps back, the chord and the bleep come, one in front, and the hats rather than the tick when they have rested),
  RELEASE (all out but the pad, all of it). Budgets
  0/2/3/1 voices; sections are whole 16-bar phrases and change only on a 16-bar line; a voice that leaves rests 16..32 bars,
  one comes only after another has left, on a line of four. A DEVELOPMENT that leads to a PEAK breaks its last four bars
  and the PEAK lands with THE WALL; a PEAK's last break comes back into RELEASE with no wall; the breaks are the
  section's own, planned from its age (below). The bleep plays a motif (`mo_*`: a call bar, then the chord answers where it began, or the bleep
  answers itself an octave down); it changes rarely, only on a call bar the bleep is heard in, and a PEAK brings back the one
  before half the time. The chord answers on the answer bar only. The foot shows
  the section and the phrase. Layers: voice > the player's LEVEL and mute > the arranger. A voice a hand works on (its
  VOICE or SOUND knobs, its HITS or RATCHET, a level turned up, a mute let go, a key on ARP, an agent) is HELD in for 64 bars (`tm_keep`,
  `want_keep`) and counts against the budget. The voice tabs show it. `build/checks cast` and `sec` (and `hats`, `top`, `call`, `key`, `weather`, `anchor` run with it on); every other check
  runs with `cast_free` (the macro at the top of `tools/checks.c`).
- **SOUND** (EDIT again; EDIT: VOICE > SOUND > MOD) is each voice's own four, `TM_DP(voice, n)` from `TM_P_DEEP` on, named in
  `tm_par_name` (the screen's `DP_NAME` in brackets where it differs): kick CLICK SNAP DROP FALL, sub GLIDE DRIVE BODY DUCK (PUMP),
  pad ATTACK (FADE IN, 20 ms..90 s) RELEASE (FADE OUT, to 2 min) DRIFT FILTER (COLOUR: low band high notch, DARK MID THIN SCOOP),
  chord (MATTER) its kind's own four (below; the engine still names them `chord.hollow` `.metal` `.swell` `.bite`), bleep RES
  (SQUEAL) GRIT SWEEP NOISE, hats GRIT WIDTH OPEN AIR, tick RATIO (TWANG) INDEX (EDGE) PAN (WIDTH) CHIRP. Vibes and RITUAL leave them alone (they are yours, like TEMPER).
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
- **Six seconds without a hand and the screen goes home** (`draw_idle`): THE ROOM from any page, the field for the dark
  and the eclipse for a fit only; except on VIBES while a crossing runs. Keys and knobs still act by the page under it, so
  over VIBES, MIX and ARP one dim line says what the keys do there. The loom and the venn are drawn only on their own
  pages now (and by the host's `expect scene2`, `scene3`); the mandala is on AGENTS.
- **BEAT and BASS** (the BASS page, third behind ARP) are the floor's shape: BEAT is where the kick falls (FOUR, HALF,
  DEMBOW, WALL), BASS the bassline (the machine's roll, OFFBEAT, BUNKER, PHASE 12, LIMP 7; the last four are from Evan's
  Low End Lab). Every vibe should differ in these, in tempo and in the kick's kind: they sounded alike while only
  the decoration changed.
- **LOW BLOW** (the vibe last in `VIBE[]`, 12, on the cursor after SKELETON; 2026-12-14, after Bug vs Hawtin, measured from
  Hard Wax's previews) is a short kick and a 41 Hz sub on E, an off-beat low pulse (OFFBEAT), the unz and the hats, the tick
  now and then, at 122, held there by **PATIENCE** (`TM_P_PATIENCE`, the last knob; a vibe's, not kept by `VIBE_KEEPS`: every
  other vibe puts it back to 0, and MOTION never takes it). **The variation is inside the groove** (`gv_*`, `gv_bar`): five
  slow walks from their own rng, stepped on bar lines (periods of 5, 7, 11, 13, 9 bars), scaled by PATIENCE: the pocket
  (added to SWING, the off-beat some 5 ms early or late; latched on the one, `gv_swn`, since a swing that changes inside a
  beat changes the bar and the echo loses the one), the kick's length (its level gives a quarter back), the sub's swell
  back after the kick (`duck_d`, up to an octave each way; its level gives back what a slower swell takes, `gv_sg`), the off-beat's (unz and hats) length, the roll's length; and the unz's accents (a figure
  of four, a cell changes on an 8-bar line). **The top is wide inside each hit**: a side of its own noise, high-passed where the
  hats were before their band (`gv_hc`), as loud as the hats and as the unz before its `Z_GAIN` (some 8.6 dB over the unz as
  heard: scaled with it, the top in 10 ms measured 0.73, at `lowblow`'s 0.75 edge), + on the left and - on the right (it cancels in mono), and each unz
  lands at its own lean. The renderer's bars.csv has the walks (`pocket_ms`, `g_kick`, `g_swell`, `g_off`, `g_roll`).
  At 0.5 and over (`TM_PATIENT`: `pat_on`, latched on a bar's line) the arranger alternates FOUNDATION and DEVELOPMENT only
  (no PEAK or RELEASE, no trades in `ar_local`), sends what it had beyond the groove out over four bars and always wants the
  hats (the tick too in a DEVELOPMENT); the pad has no floor, the unz takes its whole figure, the top's fader stands at
  0.8..1, the kick never halves, the sub moves a tone at the most (never the fifth down), and a CALL comes half as often (a deviation from the CALLs'
  timing; nobody has heard it). **PATIENCE does not stop breaks**: the vibe's DROPS 0 does, and DROPS stays the hand's
  (turned up under LOW BLOW the section's breaks and their walls come). The rage grows by (1 - it) squared, the itch is
  (1 - it) of itself and giving up has no dark (`TM_EV_PHASE` b 2). At 0 it is the machine as before, to the sample.
  `build/checks lowblow` (two seeds, five minutes as shipped: bands against the record's, correlation, the top's width as |r| in
  10 ms windows (a hard pan a hit fails it), steadiness, the walks moving and heard in the stems (kick, sub, the off-beat's onset), the kick an impact, the sub swelling after it and a low pulse on the off-beat, DROPS heard) and
  `knob:patience`; `make check` loads it in the renderer's vibes line.
- **New knobs go at the end** (`TM_P_X` onward: sends, SPACE 2, the arp), never inside the voices' block: saved
  settings keep their places. A change to a choice knob's number of places (TARGET has seven) must migrate what is
  saved (`app_init`, `SET_MAGIC8`). A new knob needs its line in `dsp/tm_defaults.h` (the one table of defaults, in hundredths: the core and `app.c` both read it), its name in `tm_par_name`, in `X_NAME` and in `X_DOES` (PATIENCE, the last one now: `SET_MAGIC` TMAF. A TMAE record (MATTER's) is read with PATIENCE and anything after it as built,
  and its deep-end byte read from where it lay, `par[SET_NPAR_D]`; a TMAD record the same, and with the chord's KIND and SOUND four
  as built (MATTER gave them other meanings); a TMAC or older one with both as built), and a
  new `SET_MAGIC` with the old one read in `settings_read` (TEMPER: `SET_MAGIC9`).
- **SCRUNCH** (GLO again; Evan, 2026-12-12: "the juiciest scrunchiest track ever") crumples the middle: SCRUNCH drives it warm
  from the first detent, folds it over itself from 0.15 (all fold at 1) and holds its samples (up to four), JUICE is a resonant low-pass that squelches open on every 16th, SNAP how fast it
  shuts, WHO what goes in (the middle, + the sub as built, + the top). It is applied before the taps, so the MID stem hears it.
  Its four are at the end, before GRAVITY (`TM_P_SCRUNCH`, `SET_MAGIC` TMAC then); vibes and RITUAL leave them alone. `build/checks knob:scrunch`.
  The fold never takes the hats or the unz (they are written to `tl`/`tr`), but its hash fills 4..8 kHz: with SCRUNCH, JUICE
  and WHO high the hats' knobs are harder to hear (`hatknobs:scrunch` counts it and does not fail).
- **A hand is heard exactly; only a throw runs on** (`knob_turned`, `fly_run`; Evan: "i keep wanting to nudge things", and
  on 2026-12-14 spins that moved a value on no net detents, or the wrong way). Every detent is a step on a stack (`gs_st[]`):
  a turn back takes the last step out back, in its size, so out and back is home; an end, another knob, 1.5 s of rest or the knob
  moved under the hand (a crossing, an anchor: `gs_v` is where the last step left it) begins a new gesture, a step back is
  clamped to the knob's ends (it wrapped to 255, which a SAVE then refused), and acceleration sizes only the steps on new ground. A throw (never once the knob has met an end in the turn) is sixteen fast detents and more
  (`fly_n`), over 250 hundredths a second with the hand still at that speed at the last (`fly_last`): it runs on and stops
  within some 80 ms, or at an end. A choice knob, the seed and TEMPO never run on (one clock); another knob or page stops
  it. His session replayed (`tools/trace.py DIR --before-room`, 103 gestures) had 3 detents against their sign, 4 run-ons
  after the hand let go and an out-and-back that did not come home; it has none now. A choice knob still eats detents at
  its ends (it does not wrap). The host's `expect flies` counts what a throw moved.
- **Pages behind a button** are in `STACK` in `app.c` (FX: SPACE, SPACE 2, ECHO SENDS, CAVE SENDS; ARP: LOW, ARP, BASS;
  SEQ: PATTERN, HITS, RATCHET; LFO: DRIFT, MOTION). HOME again is VIBES; OCT is MIX. New pages get new ids at the end.
  While the deep end is shut its pages (`IS_DEEP`) are skipped by `go_stack` and the header's dots: FX is SPACE alone, SEQ
  PATTERN alone, and SEL and LFO are gestures (below).
- **`tm_set` is no hand; `tm_turned` is** (stage 3's review). MOTION sends its knob every frame and a crossing writes
  knobs too, so what answers only a hand is in `tm_turned(e, p)`: the kick's floor (`k_hand`), SPACE 2's throw, AGENTS'
  plate on the next bar. The app counts a turn in `want_turn[p]` from `knob_turned` (after every branch: TIME and BEAT are
  choices) and `fly_run`, and `app_render` calls `tm_turned` after the `tm_set`s. The renderer's `set=SEC:` and the checks'
  hand scripts call both. With them in `tm_set` a MOTION hand on SPACE 2 held the throw up for as long as it ran and one on
  the kick held the floor for good. `build/checks floor` and `throw`, the host's `expect khand`, `thrown`, `hands`.
- **The floor is the hand's** (`k_hand`, `k_held`; Evan, 2026-12-14: the kick went for a break mid-turn): 32 bars after a
  turn of a kick knob, its SOUND four or BEAT, or while every voice but the kick is muted, no break, fit, dark, dropped
  beat, half time or rot takes the kick (a fit's gate stays up). Only the player's own mute and DROP take it then.
- **SPACE 2 throws** (`thr`, `thr2`, `thr_up`): a hand's turn on TIME, TONE, DUCK or WET sends everything into the echo
  (the send up to four times) and holds its loop up. It rises over some 6 ms from where it stands (a one-sample step
  clicked), falls by itself and is set to exactly 0 under 1e-5: left alone it stalled in subnormals for good.
- **WET and TONE's laws** (stage 3): WET is dry .. as built at the middle .. two and a half times at 1, bending up only near
  the end (`1 + d (1 + 4 d)`), so the vibes at 60 and 65 are where they were. The throw adds at most the return as built
  (x1) on top. Four times drove the master into its ceiling some ninety times as often. TONE is the loop's damping and a
  high-pass (`d_hpk`): dark mud .. the machine as it was at 0.5, exactly .. a thin metallic ring.
- **The world steps back** (Evan, 2026-12-14: "the world sounds eat too much into the mix"): siren, clang, wind and doom
  are 30, 35, 30, 25 as built (`dsp/tm_defaults.h`), the world ducks to 0.05 under the kick (`1 - 0.95 duck`), the doom
  has no floor of its own outside a break (0.025) and the siren feeds the echo at 0.6.
- **A new seed is heard** (`re_new`): `tm_reseed` remakes the hats' pattern, the stab's loops and the motif on the next bar.
- **MOTION and the mutes live in the app,** not the engine, and are not saved. Shutting the deep end lets MOTION's hands go
  and sends their knobs back where the hand left them (its page is out of reach). MOTION is four hands (SELECT picks one,
  ALGO walks AIM a voice at a time); no hand takes a choice, TEMPO or the four macros (`motion_may`, the one test for
  its three places). The mutes are SEL and a white key on MIX. VIBES are tables in `app.c`; any knob there walks them.
  On ARP every key is a note (`tm_note`, through the `nq` queue): the bleep plays it and the arp stands on it.
- **The engine alone starts where the device does** (stage 1 of `docs/SWING.md`, 2026-12-12). `dsp/tm_defaults.h` is the only
  table of defaults; there were two and they had drifted (the unz, the echo's time, the modulators' TARGET, SHAPE, KIND).
  A check never compares a knob with a literal like `0.4f`: `40 * 0.01f` is not it. Ask the engine after `tm_init`.
- **No float goes to an integer unclamped** in `dsp/`: `tm_pm` (a phase offset, either sign) and `tm_inc` (an increment).
  Out of range is undefined in C: the desktop gave half a turn, and what the device gives nobody has measured. Now both
  clip at half a turn (a tick INDEX or pad TONE past pi). The insect ends when its glide reaches half the
  sample rate. `make san` is the test.
- **A knob's place in the voices' block is tested at both ends** (`p >= TM_P_VOICE && p < TM_P_X`). `par_apply` had no upper
  end: every ninth knob after the block was taken for a voice's RATE and wrote past `vlfo[]`, chord BITE onto the kick's
  live ENV and tick RATIO onto its LEVEL (a kick struck within a control tick of the turn was silent), and a knob
  appended later would have done the same. No check heard it. `make san` builds the checks and the renderer with the
  address, undefined-behaviour and float-cast sanitizers and runs them all; `make check` runs `key` and `swap` that way.
- **The middle cannot blow up** (the old chord's filter went to NaN at TONE 1 and took the whole mix with it for good; MATTER's
  filters are held under their stable corners and its loops' gains under 1), and if the middle is ever not finite MATTER,
  the stab and the swells are emptied (`mid_empty`).
  `build/checks corner:chord` is the check: `corner:VOICE` runs every KIND with the voice's SOUND four at 0 and at 1.
  That guard and the pad's keep a blow-up out of the output, so "no non-finite sample" proves nothing by itself: the host
  build counts their firings (`bad_n`), every check wants 0, and the renderer's report has them (`guards`, and a line in
  capitals; `tools/unattended.py` reads it).
- **The chord voice is MATTER** (2026-12-14; `matter_*`, `tm_matter mt`, `MT_*` in `tm_core.c`): eight engines on its KIND,
  the only voice with eight places (`tm_kinds`, `tm_kind`; the app's `par_zone` and `MT_KIND_NAME` read the same). The
  engine keeps the names `chord.*` and the kinds' own (`TM_MK_*`, `tools/checks.c`'s report: INTERFERENCE, RESONATOR, MUTANT
  FM); the screen says MATTER, BEATING, RESONANT, MUTANT. Each kind's SOUND four in plain words (`MT_DP_NAME`, `MT_DP_DOES`;
  the engine's in `tm_core.h` in brackets): GHOST (the default; DUB ROOM's) HIT (impulse) REPEATS (feedback) SMEAR (diffuse)
  DARKNESS: a dark impulse never heard dry, its 3/16 echo (`gd` and two all-passes `ga[]`, fitted by `echo_fit` with the
  main echo: one clock) is the sound. BEATING SEPARATE CROWD (partials) DRIFT SQUEEZE (pressure): close sines whose beat is
  the pulse. RESONANT MATERIAL STRIKE (excite) DAMP TUNING: a click or noise into four tuned modes. MUTANT TWANG (ratio) EDGE
  (index) GRIT (feedback) DROP (envelope), the tick's words and the bleep's and the kick's for the same things: inharmonic
  FM, a falling blip at low index. STRING PLUCK DAMP DRONE BUZZ: Karplus-Strong in the pool (`cb[0]`) and a drone on the
  root (`cb[1]`). FORMANT VOWEL THROAT SLIDE (morph) TALK (articulation): three formants on a buzz; TONE moves the vowel
  too. EROSION AGE WANDER (unstable) FADE IN (emerge) ERODE (erosion): three worn sines, wow, dust and dropouts. The plain
  words are Claude's (2026-12-14), unheard against the sound. VOID: nothing sounds, no strike is counted; the arranger
  may still cast it, but a key or a poke on it holds nothing in (`TM_EV_KEY` b 0, the screen says NOTHING). ENV reaches from
  milliseconds to tens of seconds (GHOST to 20 s, EROSION to 64 s). MATTER draws on its own LCG (`mt.z`): `chord_strike`
  keeps its four draws from the main rng, so no kind moves the arrangement. `MT_GAIN` levels the kinds (the middle within
  a few dB of each other, `build/checks matter`); the swells keep their own bus and sound over VOID. Settings from before
  it (`SET_MAGICD`, TMAD) take the chord's KIND and four as built. KIND is kept by a vibe with its four (`VIBE_KEEPS`):
  they mean that kind's own things, and no vibe sets a kind. A change of kind empties only the lines of the kind it
  leaves (`matter_empty`); a strike re-reads the knobs (`matter_ctrl` tick 0) without moving the walks. The main echo hears GHOST's impulse high-passed (its loop
  has no bottom) and 0.3 of GHOST's own repeats (`gs`): with all of them DELAY moved its stem 1.5 dB, `knob:delay` wants 2
  (it has 2.4 now, chosen by a sweep). MATTER's sum is soft-clipped near 1.5 before LEVEL. Tabs and MIX's strips say MATTR
  (`VOICE_TAB`: MATTER does not fit 30 px); the journal says "matter comes in".
- **A CALL sounds whatever the cast says.** The swells (UNCLE HANDSOME, STEREO BAPTISM) have their own bus (`swl`, `sw_g`:
  a half, only the chord's mute shuts it) and no longer pass the chord's gain; a phrase CALL (CRYING, BBS) sets the
  bleep's gain at once unless a hand muted it. The bleep's NOISE is held at 0 while a CALL speaks. `build/checks call`
  runs with the arranger ON; `kept` turns the SOUND four too.
- **The tick's pattern follows its cast** (`tick_cast`): on while the arranger has the tick in, or its gain is still up,
  or a hand keeps it, or the itch or dust has it. The phrase's roll is still drawn (no later draw moves) and decides only
  under `cast_free`. It used to be cast in for 56..156 bars a run with its pattern off.
- **A fit's FOUNDATION lasts sixteen bars at least** (`ar_sec`, `bones`).
- **With the arranger a break is the section's own,** planned from its age (`brk_n`, `brk_len`, `brk_kind`, `brk_pre`,
  `sec_brk`; the phrase's `drop_start` plan is only for `cast_free`, where `knob:drops` reads it). DEVELOPMENT before a
  PEAK: the line's last four bars (`(bar & 15) == 12`) break and build, and THE WALL is on the PEAK's one, unless a fit
  comes between. PEAK: its last four bars (eight in one of 48 or more with DROPS over the middle) are the break, with no
  build, and RELEASE follows with no wall. One break of four in the middle at the most (a DEVELOPMENT's, at three
  quarters of the odds; a PEAK of 48 or more, ending on its line at 32), by DROPS: it is decided two bars ahead so those
  build, and it comes back with THE WALL. A FOUNDATION and a RELEASE have none, so no build leads nowhere (stage 1
  counted 62). A fit, the dark and SKELETON cancel what was planned. `build/checks sec`.
- **A key's voice is in at once** (`key_in`, from `tm_agent` with a voice: CHORD and SEED). Its fader goes to the arranger's
  aim for a held voice in the same call (0.75, a gain of 0.56), as a CALL's phrase does, and what rang unheard on that
  fader is emptied first. The entrance took a bar, so the struck note was over before the fader was up; stopped, the
  arrangement waits where it is, and a key or a turned knob (which makes its voice speak) on a cast-out voice made no
  sound at all. The pad gets the aim and comes with its ATTACK. `tm_keep` alone (a sculpted knob, a level, a mute let
  go) still comes in over a bar. `build/checks key`.
- **`hat_n`, `clap_n` count what sounded** (the voice played above `TM_HEARD`, -34 dB): the screen no longer shears for
  hats nobody hears. `hit_n[TM_NV]` counts every voice's strikes the same way (the stab is the chord's): the app's event
  queue is 32 long with no full test, so a screen should count these and not events. The host build also counts ticks and the kicks the itch took (`bar_c`, for the renderer).
- **The renderer's bar is the engine's** (16 of its steps; it was a fixed 2 s). `OUT.wav.bars.csv` has a row a bar: where
  it began, its length, section, cast, itch, erosion, and what of the top sounded in it. `tools/unattended.py` reads it.
- **A vibe's kept knobs are one macro,** `VIBE_KEEPS(p)` in `vibes.h` (TEMPER, everything from `TM_P_DEEP` on, and DEPTH, HEAT,
  SPIN: with GRAVITY the four macros; and MATTER's KIND, which says what its four mean): `vibe_go`
  and the renderer's `vibe=` both use it. A kept knob is staged where it stands, never skipped: a knob nobody staged
  lands on the engine's `stage[]`, which is 0 (`make vibes` and `make ritual` ran with TEMPER and every SOUND knob at 0
  from their first vibe). A render with a `vibe=` ends by counting the kept knobs that moved and fails on any;
  `make check` runs it as a cut and as a bleed.
- **ALGO on MOTION steps over TEMPO** as K4 does, and `motion_run` skips a hand aimed there whatever aimed it. PACE, BLEED and
  the cursor on VIBES are hands (`hand_ms`, `want_touch`). A black key held on the way to ARP is let go there. The host's
  `expect aim`, `idle` and `held` are for these.
- **The weather is a layer under the knobs** (stage 2 of `docs/SWING.md`, 2026-12-12; `WX[]`, `lv()`, `tm_live`, `tm_wx_row`).
  It never writes `par[]`: a knob with a row in `WX[]` has a slot (its shares in knob units, slewed: the walks', the
  tension's, the macros', an entrance's) and whoever reads such a knob reads `lv(e, p)`. A new reader that takes
  `e->par[p]` has no weather and no macro on it. Sources: three walks (`wx[3]`, periods of 17, 29 and 43 bars, their own
  rng so no other draw moves for them), the arranger's tension, and DEPTH, HEAT, GRAVITY. Three sources for some 25 knobs,
  correlated on purpose: never an LFO a knob. **The edge rule:** an offset is scaled by the knob's distance from its nearer
  end (a quarter of the way is full) and the sum is held inside 0.25 (0.06 on the kick's), so a knob at 0 or at 1 stays
  exactly there: 0 is a gate in a dozen places (a send at 0 is none), not a small value. An entrance's share is outside
  that cap and under the edge rule all the same (`wx_enter`: +0.5 on a voice's echo send, -0.15 on the hats' AIR, -0.2 on
  their ENV, falling over the ramp), so the renderer's weather table shows knobs further out than 0.25. Two exceptions, both a macro's:
  FXDUCK by DEPTH, SCRUNCH by HEAT past three quarters. Never moved (the list is over `WX[]`): TEMPO, TIME, SWING, any
  choice or stepped knob, the modulators, LEVEL of kick and sub (the tick's by GRAVITY alone), the master FILTER
  (GRAVITY's heavy half shuts its low-pass a little, through `fmod`, only while FILTER is at 0.50 or under: 51 is the
  high-pass side already (`mf_hp`); the high-pass half clicks on each crossing of the middle and no macro uses it).
- **The master low-pass is primed while open** (`mf_open`: the audio loop writes its input to `mf_s2`, `mf_s1` stays 0), so
  GRAVITY or a hand leaving 50 brings it in where the signal is; it came in from 0 and stepped a fifth of full
  scale more than the signal did. Into the high-pass it still starts from 0 (at a low corner that is the signal). `knob:gravity` turns it.
- **A hand is heard exactly** (elastic). The public `tm_set`, with a value that changed, takes that knob's walk and tension
  shares to 0 at once; they fade back in over four seconds. The macros' share does not duck. Inside the core a knob is
  written with `par_put` (a cut that lands, the anchor), never `tm_set`. So a knob under a MOTION hand has no weather
  (the app sends it every frame: the hand is the mover there), and boot has four seconds without any.
- **SPIN is the weather's knob** (0: none at all; the reaches in `WX[]` are for the middle; 1: twice the step and twice
  the reach, inside the cap), and its old meaning stays under it. FREEZE is `tm_wx_hold`: not a knob, not saved, no vibe
  stages it. **DEPTH (wash), HEAT (grit and urgency) and GRAVITY (tilt) are macros** on the same layer: bipolar, nothing
  inside 0.48..0.52, offsets on knobs and never a gain. The four are the player's, as TEMPER is: the vibes' rows that set
  them were dropped (WAREHOUSE and INDIA HEAT, DEEP END DEPTH, STATIC SPIN lose that lean until someone hears what to
  re-aim them at). `knob:gravity` compares the master's lo band with its hi band: the MID stem cannot see a tilt.
  `macros`: DEPTH 1 with HEAT 1 stays within 1.5 dB rms and 1 dB lo band of the machine as built.
- **`tm_anchor`** (THIS ONE): on the next one every walk row's knob takes its walks' share for its own (to a hundredth) and
  the walks stand at 0 until their periods end. `tm_live` does not step across it. Only the walks fold: a macro's share
  would be added again on every press. A knob strictly inside 0..1 folds to 0.01..0.99, never onto an end it was not at
  (a gate). Refused while a set bleeds or waits to land, and when a cut lands on the same one (`anchor_land` runs before
  `swap_land`; `TM_EV_ANCHOR` b 0). It bumps
  `x_gen`, so the app reads the knobs back as after a crossing. `build/checks anchor`.
- **`wx_free`** (`wx0` at the top of `tools/checks.c`, beside `cast0` and `temper0`): no walk, no tension row and no entrance
  moves a knob. It does not gate the macros, the entrances' lids, or the tension as structure. Every check runs with it
  but two: `weather` (the machine as shipped, arranger, temper and weather on, with a set, an anchor, a hold, three
  mutations and a drop in its script: the same hash at blocks of 64, 256 and random over 30 minutes and of 1 over two;
  no other check hashes the shipped machine) and `anchor`.
- **One tension** (`tens`, 0..1, a bar at a time in `cast_bar`): up a fortieth a bar in DEVELOPMENT and a ninety-sixth in
  PEAK, down a sixteenth in RELEASE and FOUNDATION. The break before a PEAK lifts it to 0.7 at least (it is the tension,
  it does not spend it), a PEAK's last break spends it, one in the middle takes 0.3, a fit and the dark take all. It is a
  source in `WX[]` (shorter, brighter, more into the echo), adds to the hats' 16ths, doubles the hats' and the stab's
  ratchet odds at the most (never the kick's or the roll's: a ratcheted kick feeds the rage), fills the unz's figure, and
  picks the PEAK's line. The temper's rage is another thing. Without the arranger it is 0.
- **The hats' pattern is kept** (`h_th[16]`, `h_cond[16]`, `z_th[4]`; `hats_make`, `hats_one`, `hat_sets`, `hat_fill`): a
  threshold a step and a condition (every bar, the first of two, the second, a fourth bar, not after the step before).
  A step sounds while the bar's odds are over its threshold, and the odds are read live every bar, so DENSITY, TEND and
  HITS still land at the next bar and steps come and go in one order. Made for a section (a 32-bar phrase without the
  arranger), and one threshold is drawn again on an 8-bar line. Builds, walls, dust and the itch write the bar's mask on
  top (`hat_mask`): compare `h_set`, never the mask. Nothing is drawn in `hat_fill`: every draw there would move every
  later one. The kick's half-time and dropped beat are decided on the 8-bar line too (`k_half`, `k_drop`, `k_beat`).
  `build/checks hats`.
- **The top has lives of its own.** The clap and the unz left the hats' fader for `top_g`: by section 0, 0.6, 1, 0.4
  (`SEC_TOP`, `top_s`), moving 6 dB a bar (a quarter-second slew stepped 19 dB on a one), up at once for THE WALL, shut in the dark,
  times the hats' mute and a CALL's halving; 1 without the arranger. THE WALL has hats whoever is cast (the override path
  in `ctrl_tick`: no cast bit, no event, no rest), but inside a fit's tender bars: the dark can come back there, a crash
  over no floor (one wall in 46 of the check's two hours). `build/checks top`: bars with no top percussion, by section.
- **The clang has no event** (the world's one-shot, some 0.07 x CLANG a bar, outside the cast and the top's fader): where
  the top is shut it is a bar that jumps 12 dB in the highs on no mark. The host counts them (`clangs`, the `clang`
  column of bars.csv) and `tools/unattended.py` names them among the abrupt bars; it also takes a fit's tender bars as
  beside the fit.
- **The pad stays under every section.** Its cast bit still means "forward" (budgets, events, rest and `cast` stand).
  Under it its level has a floor (0.35 of the fader; 0.2 with its FILTER on HIGH or NOTCH, where the corner does not
  follow) and its filter follows the fader without the floor (`p_fol`), so out of the cast it is a dark bed. No floor
  after SKELETON until the next section (`p_bare`: a hand asked for kick and sub), and none without the arranger.
- **Entrances and exits are shapes** (`shape[]`, `thin[]`, `wx_enter`), on the arranger's own aims over four bars or more:
  the chord, the bleep and the tick are in the echo first (+0.5 on that voice's echo send, falling over the ramp; a send
  at 0 stays none); the hats come one step in four, then two, then all, airy and short; the tick a step at a time in a
  fixed order (`tick_steps`). Exits mirror. Whatever forces a voice in has none (a CALL, the tender bars, a key,
  `tm_keep`, THE WALL): a CALL's first notes are never thinned, and a held voice (`keep[]`) is not thinned on through an
  entrance already running. A re-aim of a voice still coming in (a new section, the front) keeps its entrance. The
  entrance's share (`wx_en`) is slewed as the other shares are: cut short, it lets go over a quarter of a second.
- **The stab keeps three loops** (`st_loop[3]`: a mask and a ring of 5 or 7 cells read by the 16th's count, so the ring
  walks against the bar), and a wall brings another of them back (`stab_wall`). One cell changes on an 8-bar line
  (`stab_vary`) and a cell that strayed goes home three times in four. `st_note[]` is this bar's notes for the screen:
  40..60 now. **The root is followed in the callers only:** the stab's root is the sub's (`root_ix`: A, G, C, E) and the
  motif shifts by places in the corridor (0, -1, +2, -2: a shift in semitones would put E flat against the chord's E over
  C). Never inside `bleep_note` or `swell_play`: a CALL's phrase keeps its own notes, and `kept` holds it: the same notes
  with the sub on A and on C, and the top stem the same sample for sample once the bleep begins the phrase from the same
  state (it is one oscillator fed back into itself: what the motif's last note left is in every sample after, so the
  check puts that state back: `kept_bl`). The walks at either end do not reach it either.
- **The itch is smaller** (stage 2; the quarter was Evan's ask of 2026-12-10, so this is provisional and the other branch
  is one constant): it begins at 0.88 of the arc (`TM_ITCH_FROM`) and holds a sixteenth (`TM_ITCH_HOLD`), 13.7% of the
  bars of an untouched forty minutes against 34.6%. It takes hats only from the kept pattern's steps, never more than
  half of a bar's, and gives them back; the unz keeps its off-beats; its kick is late and never dropped. The dark after it
  says `TM_EV_DROP` (8, b 2). `arc`, `itch` and `gives` were re-timed with it.
- **Gestures in the core** (the room's keys call them; all go through wants in `app_render`): `tm_mutate(e, voice)`
  changes one step now (the hats' thresholds, the stab's ring, the motif; anything else: the voice in front in a PEAK, the
  hats elsewhere) and says `TM_EV_MUT` (`TM_EV_MUTATE` is the plate's). `tm_drop(e, on)` is a level sent every block:
  the kick is out (16 bars at the most), everything else plays on, it is no break; `TM_EV_DROP` (0, b 1) as it begins,
  and the return is `TM_EV_WALL` reason 7 by how long it was held (b 1 under two bars: simply there again; b 2 from two:
  a wall that rose with the bars; b 0 from four: a crash and THE WALL). `build/checks drop`. The app greets b 1 (NO
  KICK FOR NOW) and leaves b 2 to the dark's own lines; its wall line has reason 7 (no line under two bars).
- **The sum makes room** (`TM_ROOM` in `tm_core.h`, 0.935 on the master's drive): the top that is there in most bars and
  the pad that came forward were a third of a dB of the whole. Nothing enforces it: `make unattended` measures the whole
  rms beside stage 1's (the aim is within 1 dB and not over it); turn `TM_ROOM`, not a voice, when a re-voicing moves it.
  `drive_now` carries it, so the app's DRIVE bar divides it out again.
- **Names of knobs** come from `tm_par_name` in the core (`kick.tune`, `roll`): the tools, the host script and the
  renderer's `set=SEC:NAME:V` all use it.
- **The screen says plain words, the engine keeps its names** (Evan, 2026-12-14: "we are not trying to recreate a DAW on
  the device"). `VP_NAME`, `DP_NAME`, `MT_DP_NAME`, `X_NAME`, `PAR_NAME` in `app.c` say what you hear (PITCH, LENGTH, BRIGHT, SPEED,
  SWAY, AIM, WAVE; PUMP, SOAK, CAVE, REPEATS, ECHO, ITCH), so a knob's name elsewhere in this file is the engine's
  (`tm_par_name`) unless the screen's stands beside it. A new word on the screen gets its line in `words.tsv`; nothing checks that. MATTER's four say
  plain words too (above). A label must fit the foot strip (label, a space and the number in 60 px of FONT_T: NEW NOTE,
  SEPARATE and DARKNESS, 42 px, are the widest; "NEW NOTE 100" is 59).
- **THE ROOM's knobs (FIELD's in SPEC) are the four macros,** DEPTH, HEAT, SPIN and GRAVITY; the seed is PRESET, as on every
  page. DEPTH, HEAT and GRAVITY read signed from the middle (nothing leant); SPIN is an amount (0: no weather). Their
  meanings are provisional (DEPTH leans memory, HEAT leans tension, SPIN is the drift's speed): SPEC names
  the knobs but not what they do. Since stage 2 they are also the weather's hands: DEPTH is the wash, HEAT the grit, SPIN
  how far the weather goes; the old leanings stay under them, and `PAR_DOES` says the new ones.
- **THE ROOM** (stage 3 of `docs/SWING.md`, 2026-12-14; `draw_room`, `body`, `BODY[]`) is PG_FIELD's picture and home: the
  seven voices as bodies (a disc in the cast sized by its fader, `cast_g`, larger in front in a PEAK; a ring out of it,
  but the pad, which is never a ring: a dark bed lit from the bottom by `p_fol`; an entrance or exit of the arranger's
  own is a shape, by `shape` and `thin`: the chord and the bleep in echo rings, the hats and the tick dotted; DEPTH dims
  the pad and the hats a step; a white mark while a hand holds it, a red cross muted; a body jumps when its voice sounds,
  by `hit_n`), the stab's ring round the chord (a mutated cell
  flashes), the hats' kept steps, three shafts from the walks (`wx[]`, icy under FREEZE), SPIN's motes (still under FREEZE: `mote_f`), GRAVITY's floor,
  the TEMPER lamp, the light by the tension and HEAT. All of it is read from the engine; the main loop never writes it. A
  turn stays in the room, whose strip is the macros as the engine has them. VOICE, SOUND and MOD draw their voice's body.
  Its label row names each voice over its body (white held, dim out of the cast, MUTED in red); the host's small lines
  (`ban_small`) take that row while they are up, since the band would hide the entrances. Left alone it has no words.
  Its words (`room_words`) are drawn after the kick's swell, the hats' shear and the clap's flip: they stand still.
  What a hand holds outlives its small line in the foot, on every page: DROP, THIS ONE (an anchor waiting for the one),
  FREEZE. An anchor's knobs are the hand's for RITUAL (`mine[]`): the line marks what flowed back before it was read
  (`anchor_was`), `anchor_flow_until` what flows after; the host's `expect mine` counts them.
- **Every knob shows where the engine has it** (`weather_mark`, `live_of`): a teal "~value" in the knob's own units beside
  the hand's, and a tick on its bar, on every page (the knobs, MIX, the foot, the journal pages' strip), when the weather
  or a macro has it elsewhere. `par_text` is lent the live value: `set.par` is the main loop's alone.
- **A white key is a note** (Evan, 2026-12-14; `tm_play`, `play_key`, `TM_EV_KEY`): its place in the corridor from the
  sub's root (`tm_key_note`: w0 is the root, sixteen places climbing; `ROOT_PLACE`, as the motif has it), played by the
  voice VOICE, SOUND or MOD shows (the kick, the hats and the tick are struck pitched to it: `pc_near` folds a note into
  the voice's own octave), elsewhere by the bleep. It is in at once (`key_in`) and HELD 16 bars; a muted voice says MUTED
  and is not struck (`TM_EV_KEY` b 0). On ARP the arp keeps the keys. `build/checks play` (every root, every voice stopped
  and running, a mute, block sizes) runs under the sanitizers in `make check` (`SANQUICK`).
- **SEL is a modifier** (the bare keys are notes): SEL and a white key is the page's old key: a vibe on VIBES, a mute on
  MIX, the voice on VOICE, SOUND and MOD, a poke elsewhere (CALL CHORD on it). SEL tapped alone (under half a second, no
  key) is MUTATE while the deep end is shut and AGENTS while it is open. Agents on a held black key are as they were.
- **Gestures** (wants in `app_render`, never `tm_*` from the UI), on the black keys the host calls b5 (the sixth) MUTATE
  (`tm_mutate` on the voice a voice page shows, else the one a key played or poked within 8 s, else the engine's pick), b6
  held 0.7 s ANCHOR (`tm_anchor`, THIS ONE), b7 FREEZE (`tm_wx_hold`; LFO too while the deep end is shut), b9 held DROP
  (`tm_drop`: the kick waits for the hand); the rest are agents. MUTATE keeps the full touch (new decisions); the keys,
  ANCHOR, FREEZE, DROP and the HOME hold send `want_touch = 2` (`tm_hand`: nothing is re-rolled). The host has
  `expect gestures`, `mutated`, `freeze`, `dropped`, `mine`.
- **DROP is level 1** (`hand_drop`): at 2 the engine has brought the kick back after sixteen bars though the key is still
  held. The room's kick, the foot's DROP and `expect dropped` read `== 1`.
- **The deep end** (`ui.under`, saved in `set.rsv[0]`): HOME held a second opens or shuts it (HOME acts on release now) and
  the host says which. Shut, AGENTS, DRIFT, MOTION, SPACE 2, the sends, HITS and RATCHET are out of reach. VOICE, SOUND,
  MOD and MIX stay on the surface (Evan, 2026-12-14: he lives there): EDIT walks VOICE > SOUND > MOD, ENV is MOD, OCT is
  MIX. `expect under`.

## Where the ecosystem's rules are

- `fm1-base/README.md`, `DESIGN.md`, `include/plat.h` (the platform's calls), `template/` (the smallest app),
  `docs/FIRMWARE-JSON.md` (hub metadata and allowed tags)
- Firmware Hub listing needs: a `LICENSE`, a GitHub release with the `.fwsc`, its own identity, an `fmhub.json`,
  and a test on a real FM-1 (https://thefirmwarehub.com/fmhub.md)
- Closest cousins, in `ref/`: AMB-1 (generative ambient, the parent design), HYP-1 (generative hypnotic techno),
  DUB-1 (self-playing dub techno). Study how they do it; borrow no code without checking the licence.
