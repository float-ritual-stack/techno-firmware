# THE SWING, 2026-12-12: weather under the knobs, a room for a home

Evan's brief (his words): "a big swing for another pass at the current time machine, like rip out screens if we need
to, but how to make a more cohesive and engaging experience that also sounds nice when fucked off and letting it do
its own thing"; "living sonic environments as control panes. we are not trying to re-create a desktop daw or a
'serious instrument'"; parts evolving at different speeds so the ear does not tire; fun to fiddle, immediate on the
surface, deeper underneath. Held from his earlier words: a UI that matches the music, not fatiguing over time, a
kick with room around it, personality.

The review that led here is in the session's scratchpad (`r1/*.md`). Its three facts:

1. **Nothing autonomous moves a knob's target.** Every voice's TONE, ENV, LEVEL, sends and SOUND four are flat for
   30 minutes; the only modulation is twelve sines into four state values. MOTION lives in the app, so renders and
   checks never hear it.
2. **The unattended machine undoes itself.** The itch is over 0.05 for 37..41% of a half hour; the top (hats, unz,
   clap share one cast slot) is empty about half the time; the tick is cast while its pattern is off; hats are
   re-diced every bar; sections are within 1.5 dB of each other; nothing new at the coarse scale from minute 14 to 24.
3. **The screen is a readout, and the picture cannot be played.** 22 pages, about 180 controls. The idle picture is
   the only place the whole screen follows the engine, and any knob turn leaves it.

Three attackers read this plan against the code on the same day. What they changed is worked in below and listed
at the end ("Amendments after the attack"). Line numbers are today's `dsp/tm_core.c` ("core:N"), `app.c` ("app:N") and
`tools/checks.c` ("checks:N"); they move as soon as stage 1 lands.

## What is built, in stages. One writer. `make test` and `make fw` after each.

### Stage 1: fixes, so the swing is measured on a sound machine

Core: F1 (clamp `c_q`, NaN guard on `mid`), F2 (the swell CALLs sound whatever the cast says), F5 (below), F6
(pre-peak break on the bar line; FOUNDATION after a fit at least 16 bars), F11 (`ar_inc` initialised), F12 (clamp
before every float-to-int cast named in the review; the FM index at core:504 and 2010 too: stage 2's rows on
tick INDEX and pad TONE depend on it), F13 (flush `vgain`), F4's counters (`hat_n`, `clap_n` count only audible
hits). App: A1 (ALGO cannot aim at TEMPO), A2 (VIBES K2..K4 are hands), A3 (TMA9 migration keeps BEAT and BASS), A4
(the stuck agent), A8 (read `cell` once). Tools: the renderer's `BAR` follows the tempo; `make unattended` runs
`tools/unattended.py` on six seeds at 2400 s.

- **F5, with the checks in mind.** With the arranger on, `tk_on` = the tick's cast bit, or `keep[TICK]`, or itch, or
  dust, set where the bit changes (`ar_aim`) and at the bar. The phrase's `tm_rndf` at core:1154 is still drawn and
  thrown away, so no later draw shifts. Under `cast_free` the old roll decides as today: checks:818, 995, 1024 and
  1047 seed the tick once and need it to stay.
- **`corners` already draws the SOUND knobs** (checks:408-415); what it missed is F1's place. Add a loop per voice:
  every KIND zone of that voice with its SOUND four at 0 and at 1 and TONE at 1. F1 needs the chord's KIND in
  0.25..0.5 with BITE near 0, which a 0/1 corner never has.
- **One defaults header, in the device's hundredths** (`dsp/tm_defaults.h`, `uint8_t`; the core takes `0.01f *`).
  The two tables differ today (unz 86 against 0.85, echo time 87 against 0.875, the modulators' TARGET, SHAPE,
  KIND), so the core's defaults move to the app's. This is meant: every figure is re-baselined after it.
  checks:776 compares the tempo with the engine's value at init, not with the literal `0.4f`; grep the checks for
  other literals. `out/unattended-boot-options.txt` is then not needed.
- **The renderer keeps what the device keeps.** `tools/render.c:181` stages every knob of a vibe; `vibe_go` keeps
  TEMPER and everything from `TM_P_DEEP` on (app:452-454). One macro in `vibes.h` (`VIBE_KEEPS(p)`) says which,
  and both use it. Stage 2 adds the four macros to it.
- **A new check, `call`** (`cast0 = 0`, `temper0 = 0`): a CALL's stem level in DEVELOPMENT is within 1 dB of its
  level under `cast_free`. `kept` runs under `cast_free` and could not see F2.
- **To confirm, by reading only:** the bleep's NOISE (`bl_nz`, core:1853) is read while a CALL's phrase rings. If
  `kept` shows it, hold `bl_nz` at 0 while `call >= 0`.

Then re-baseline: the six-seed measure, saved as `out/unattended-s1-*.measure.txt`, and the hashes that
`determinism`, `cast`, `temper`, `bleed` and `swap` print, saved as `out/s1-hashes.txt`. `temper`, `cast` and `swap`
print theirs today (checks:644, 684, 791) and none of the three moves a macro; `determinism` and `bleed` were not
read for this plan: where one prints no hash, stage 1 adds the print.

### Stage 2: WEATHER (the core), in two halves

**2a is the layer alone** and must not change a sample while it is off: with `wx_free` set and the macros at their
default, the five hashes equal `out/s1-hashes.txt`. **2b is the re-voicing**: it changes the sound on purpose, the
checks named in it are edited on purpose, and it is re-baselined. Each bullet says which half it is.

#### 2a: the layer

A layer of offsets under the knobs. It never writes `par[]`; it is added where a knob is read.

- **Three sources, not eighteen** (the field guide: correlated modulation; never a free LFO per parameter). W17, W29,
  W43: bounded walks, -1..1, counted in bars in `bar_start`. At its period's end each picks a new point one step
  from the last (a step is at most 0.6 x 2 x SPIN), less a quarter of where it stands (it leans home), and crosses
  to it linearly over the whole period, the bar's share recomputed each bar from the bars left; a control-rate
  one-pole rounds the corners. The periods are 17, 29 and 43 bars and nothing scales them (17 halved is an 8-bar
  line). Integer bar counters; a private rng (its own LCG state, seeded from the seed) so no existing draw shifts.
  `tm_reseed` reseeds it; `tm_touch` does not.
- **A table of movers** (`WX[]`: source, target knob, reach). 21 walk rows, in knob units at SPIN 0.5:

  | Source | Target: reach |
  | --- | --- |
  | W17 | hats.env +0.12; hats.air -0.12; tick.tone +0.12; tick.env +0.08; bleep.sweep +0.15; return +0.06 |
  | W29 | chord.tone +0.10; chord.bite +0.08; bleep.tone +0.12; bleep.res -0.10; pluck +0.12; delay -0.06; hats.open +0.10 |
  | W43 | echo.chord +0.10; echo.bleep +0.10; echo.tick +0.08; cave.chord -0.08; cave.bleep -0.08; pad.tone +0.10; rumble +0.08; kick.tone +0.03 |

  The core attacker held these rows and stage 2b's `tens` rows at their ends in a scratch harness (the core
  unchanged, seeds 1 and 2, 300 s, knobs still, so a steady state and not a moving walk): rms within 0.36 dB of the
  defaults either way, hi band +0.9 to -1.1 dB, lo band +0.4 to -0.8 dB, the echo stem over a 9 dB range, no NaN.
- **Never moved by any source:** TEMPO, TIME (echo), SWING, every choice knob (`par_choice`), and the knobs that are
  steps though `par_choice` does not name them: TUNE of sub, pad, chord and bleep (core:181-186), hats TONE
  (core:1834), hats GRIT (core:1836-1838). Also chord METAL (it detunes: +0.2 is 58 cents on the top note,
  core:739-742), bleep NOISE, pad ENV (under the middle it chops the pad, core:1831), sub TONE and ENV, the MOD
  block, LEVEL of kick and sub, the kick's pattern, KIND and SOUND four, and the master FILTER (below).
- **Where it is read.** One function gives a knob's live value. Its callers: the voices' four at core:1805 (the
  `q[k]` that become `vp[][]`), `dp()` for the SOUND knobs, the sends at core:1808-1809, DELAY, RETURN and REVERB at
  core:1942-1945, FXDUCK at core:1961, RUMBLE at core:1947, PLUCK where the roll reads it, SCRUNCH at core:1527, and
  the master DRIVE: core:1912 reads `e->drive`, which only `par_apply` computes (core:2080), so that curve becomes
  a function core:1912 calls with the live value. Knobs a voice reads at its strike take the live value at the
  strike, so a moving offset cannot click them. Offsets are recomputed once a control tick for the slots that have
  a row (about 45), never per sample.
- **The edge rule.** `live = par + s x off`, with `s = clamp(min(par, 1 - par) / 0.25, 0, 1)` and the summed `off`
  held inside +-0.25 (+-0.06 on the kick's knobs) before it is added. A knob at an end stays exactly there: 0 is a
  gate, not a small value (a send at 0 is none, core:1808-1811; ratchets, core:1386; SCRUNCH and JUICE switch the
  per-sample path, core:1529; CLAP, STAB, ROLL). With the cap equal to the edge's width `live` never leaves 0..1 by
  itself. Two named exceptions, both a hand's macro and never the weather: FXDUCK by DEPTH and SCRUNCH by HEAT
  (below).
- **Elastic.** A hand's set takes that knob's walks' share (and, from 2b, its `tens` share) to zero at once and lets
  it fade back in over
  about four seconds after the last set. The hand is always heard exactly. It fires only in the public `tm_set`
  and only when the value changes (after core:2118). `swap_land` (core:2136-2137) uses an internal put (`x_live`
  cleared, `par`, `par_apply`), so a cut does not flatten the weather while a bleed (`x_walk` writes `par`,
  core:1493-1495) leaves it alone. The macros' share is steady and does not duck: the second mark shows it.
  Stated consequence: MOTION sends its knob every frame (app:1430), so a knob under a MOTION hand has no weather;
  the hand is the mover there. `app_init` sets every knob (app:539-541): four seconds without weather at boot.
- **SPIN is the weather's knob** (FIELD K3): it scales reach and step (0: no offset at all, 0.5 the reaches above,
  1 twice the step and twice the reach inside the cap). Its old meaning (the state sines' speed, core:2050-2056)
  stays under it. FREEZE is a different thing: `tm_wx_hold(e, on)` stops the three walks where they stand. It is
  not a knob, not saved, never staged by a vibe.
- **Macros are core knobs** on the same layer, so `set=` and the renders hear them. Each is bipolar round 0.5 and
  adds nothing inside 0.48..0.52 (a knob that left 50 by an odd step cannot come back to exactly 50, app:1211).
  Their old leanings on tension and memory stay. They act only as capped offsets on knob values, never as extra
  gain, so `corners`' all-low and all-high settings are unchanged by construction. Throws at the top end:
  - **DEPTH** (FIELD K1), wash: echo sends +0.15, cave sends +0.10, DELAY +0.15, REVERB +0.15, RETURN +0.08, hats
    OPEN +0.20, and FXDUCK +0.30 so the kick pushes the wash down as it grows (exception to the edge rule: FXDUCK
    stands at 0 by default and 0 is no switch there, core:1961, 2978). Below the middle the same, negative, without
    FXDUCK. A send at 0 stays none.
  - **HEAT** (FIELD K2), grit and urgency: the master DRIVE +0.12 (the harness: 0.5 to 0.7 is +0.8 dB rms),
    tick.index +0.15, pad.tone +0.08, chord.tone and bleep.tone +0.10, hats.env and chord.env -0.10, bleep.env
    -0.08, kick.env -0.04, the hats' and the stab's ratchet odds x 1.5 (clamped at 1), and past 0.75 SCRUNCH up to
    +0.25 (the
    second exception: it switches the scrunch path on from 0; the hold stays at one sample, core:1533; its cost on
    the device is unmeasured). Its variable is not `e->heat`, which is the hands' warmth (core:608, 1321, 1597).
  - **GRAVITY** (new knob, at the end; FIELD K4, the seed is already on PRESET), tilt. Heavy: RUMBLE +0.20, sub
    BODY +0.10, hats and tick LEVEL -0.10, and the master filter on its low-pass side only: `mf_v = min(par, 0.5) -
    u`, `u` 0..0.10, added to `fmod` at core:1813, and nothing while the hand has FILTER over 0.50 (51 is a high-pass already: `mf_hp` is `mf_v > 0.5`). Light: the
    same rows the other way and no filter. The high-pass half is never used by a macro: the harness measured
    one-sample steps of 0.33 to 0.71 of full scale on each crossing of the middle (core:1953-1956), and none from
    bypass into the low-pass and back. That last was wrong (stage 2's review): the low-pass came in from a state of 0, a
    step of a fifth of full scale over the signal's own, by GRAVITY and by a hand alike. It is primed while open now (below).
  - **The master FILTER has no walk row and no `tens` row.** Only GRAVITY's heavy half reaches it.
  - **The four are the player's**, as TEMPER is: `VIBE_KEEPS` gains DEPTH, HEAT, SPIN and GRAVITY, so vibes,
    RITUAL and the renderer leave them alone. Four rows in `vibes.h` set them for their old meaning (WAREHOUSE and
    INDIA HEAT, DEEP END DEPTH, STATIC SPIN): dropped, on purpose; those vibes lose that lean until re-voiced.
  - **GRAVITY is five places, not two:** both default tables (now one header), `tm_par_name` (a missing name is a
    null in `strcmp`, checks:1090), `X_NAME` and `X_DOES` sized 16 (app:81, 86), and a branch of its own in the
    checks (`t_sknob` reads the MID stem, which a tilt does not reach: `knob:gravity` compares lo band against hi
    band of the master). A new `SET_MAGIC`; the TMAC record gets its own branch in `settings_read` (app:400
    refuses a short record) and its GRAVITY is the default.
- **`tm_anchor`** (on the next one): each walk row's knob takes its walks' share, `par' = ` the live walk value
  rounded to a hundredth, the remainder (under 0.005) stays as that share, and the three walks re-centre at 0. Each
  slot keeps its three shares (walks, `tens`, macros) as slewed values in knob units, after the edge rule; the fold
  moves `par` and takes the walks' share out in the same tick, so `tm_live` does not step. Near an end the new
  `par` has another edge scale, and the `tens` and macro shares then slew to their new size: a drift, not a step
  (echo.chord at 0.80 with W43 full folds to 0.88, and DEPTH's +0.15 share shrinks by about 0.05 over the slew).
  Only the walks fold: the macros' and `tens`' share would be added again on
  every press while the macro stands. It writes `par` and `par_apply`, not `tm_set` (which would clear `x_live`
  and write `stage`). It is refused (returns 0, an event with b = 0) while `x_on` or `swap`: a crossing rewrites
  `par` on the next step and a cut lands over it. When it lands it bumps `x_gen`, so the app's read-back runs
  (app:319-327), and emits `TM_EV_ANCHOR` (a = knobs folded, b = 1).
- **For the screen:** `tm_live(e, p)`; the engine exposes `wx[3]` and whether they are held.
- **Switches and checks.** `wx_free` beside `cast_free` and `temper0`: every walk, `tens` row and entrance offset
  is exactly 0. It does not gate the macros (the listed `knob:gravity` would fail and `corners` would never see a
  macro's ends), nor `tens` as structure in 2b. New in 2a:
  - `weather` (`cast0 = 0`, `temper0 = 0.5`, `wx_free = 0`): the shipped machine for 30 minutes at block sizes 64,
    256 and random (and at 1 for its first two minutes), with a `set`, an anchor and a hold in the script, hashes
    equal (2b adds a mutate and a drop).
    Every row's `tm_live` stays inside its reach; a set knob's weather is 0 at once and back within 6 s; every
    knob without a row has `tm_live == par` at every bar; a knob at 0 or 1 stays there (the two exceptions
    tested with their macro up); at SPIN 0 `tm_live == par` on every walk row (knob values, not audio: SPIN still
    speeds the state sines).
  - `anchor` (`cast0 = 0`, `temper0 = 0`, `wx_free = 0`): no row's `tm_live` moves by more than a hundredth across
    the one, nor by more than 0.08 in the two seconds after, also with a row's knob at 0.8 and DEPTH full; refused
    with a bleed running and `par` untouched.
  - `kept` gains a run with the walks held at their ends (`tm_wx_hold`, then `wx[]` written): the only check that
    would show weather reaching a CALL's phrase or WHY STILL HERE's kick.
  - `macros` (`cast0 = 1`, `temper0 = 0`, `wx_free = 1`): DEPTH 1 with HEAT 1 is within 1.5 dB rms and 1 dB lo
    band of the defaults. The harness's reason: every send, DELAY, RETURN, REVERB and DEPTH at 1 by hand is +4.3 dB
    rms with the lo band down 3.2 dB.
  - The renderer takes `anchor=SEC` and `hold=SEC:ON`.

#### 2b: the re-voicing

- **`tens`, one tension value**, 0..1, a bar at a time in `cast_bar`: +1/40 in DEVELOPMENT, +1/96 in PEAK, -1/16 in
  RELEASE and FOUNDATION. The pre-peak break (core:1181-1185) does not spend it: it lifts it to at least 0.7. A
  PEAK's last break spends it (it falls to 0 over the break's bars), a mid break takes 0.3, a fit and the dark set
  it to 0. The rage of the temper stays separate. Under `cast_free` the section never leaves FOUNDATION
  (core:1030-1031), so `tens` is 0 there: its checks run with `cast0 = 0`.
  - **It is a source in `WX[]`:** hats.env -0.10, chord.env -0.10, bleep.env -0.08, kick.env -0.05, chord.tone
    +0.10, bleep.tone +0.10, chord.bite +0.10, tick.index +0.15, echo.chord +0.08, echo.bleep +0.08. The harness: at
    `tens` 1 these move the hi band by 0.1 dB and the echo by 2.3 to 2.6 dB, so they are seen in the middle and the
    space, not the top.
  - **So it also reaches the patterns:** +0.3 x `tens` in the hats' 16ths (beside 0.6 x wall, core:1321), and the
    hats' and the stab's ratchet odds x (1 + `tens`) at core:1384, clamped at 1. Never the kick's or the roll's
    ratchets (a
    ratcheted kick strikes at 0.7 and feeds the rage, core:1400), and a ratchet at 0 stays none.
  - **It chooses the PEAK's line, not a coin.** `ar_sec` rolls a PEAK of two or three phrases today (three or four
    at DENSITY over 0.66, core:931-934). A PEAK entered with `tens` 0.9 or more (a long development) takes the
    longer of the two, under 0.9 the shorter. So a PEAK is 32 or 48 bars (48 or 64 dense) as `sc_bars` has it
    today, `sec` passes unedited, and DROPS at 0 (THE WALL vibe) cannot hold a PEAK open: with no break the line
    still ends it.
- **Breaks are planned from the section's age,** with the arranger on. PEAK: its last 4 bars (8 in a PEAK of 48 or
  more with DROPS over 0.5) are the break and RELEASE follows with no wall (core:1200-1201 expects this); a PEAK of
  48 or more may have one 4-bar break ending on its line at age 32, by DROPS. DEVELOPMENT: at most one 4-bar break
  ending on a 16-bar line, by today's odds, never inside the 8 bars before the pre-peak break. Under `cast_free`
  the phrase plan at core:1144-1145 stays as it is (`knob:drops`).
- **Entrances and exits are shapes,** on the arranger's own aims only (`ar_want`, `pend`, `ar_local`). A CALL, the
  tender bars, a key and `tm_keep` force a voice in at core:1862-1864 and 1059-1060: no shape there, or a CALL's
  first notes and a poked voice would be thinned. Exits mirror and are half as long.
  - **Echo-first** (chord with its stab, bleep, tick): every send is after the voice's fader (core:2909-2910, then
    2921-2923), so "heard in the echo before it is heard dry" cannot be literal without a new multiply a voice a
    sample. Keep the `cast_g` ramp and add +0.5 to that voice's echo send, falling linearly to 0 over the ramp: the
    send's gain is 4v^2 (core:1810), so the echo leads the dry by up to 12 dB early. This offset is edge-scaled
    (a send at 0 stays none) and outside the +-0.25 cap.
  - **Thinning-in** (hats, tick): the hats have no filter to open (noise through two high-passes,
    core:2731-2734). They come as a lid on their odds (one step in four, then two, then all) with AIR from +0.30
    down to 0 and ENV from -0.20 up to 0. The tick thins in a fixed order of its six steps (core:132), not by dice.
  - **Opening** (pad): as today, its filter follows it (below).
- **Patterns with memory.**
  - **Hats:** sixteen stored thresholds and a condition a step (always, 1:2, 2:2, fill, not-previous), and the four
    unz thresholds (`z_th`, today redrawn every bar, core:1329-1330). A bar's mask is the steps whose threshold is
    under the odds, and the odds are read live every bar as today (DENSITY knob and state, settle, wall, heat,
    `fresh`, `tens`; core:1312-1321), HITS at the step (core:1651-1656). So `knob:density` and `knob:hits.hats`
    still land at the next bar, and steps come and go in a fixed order. The thresholds are made per section, held at
    least 8 bars, one redrawn on an 8-bar line. Under `cast_free` they are remade per 32-bar phrase. Builds, walls,
    dust and erosion still write the mask on top.
  - **The kick's dropped beat and half-time** (core:1264-1269): decided on the 8-bar line from the state as it is
    then, not per bar.
- **The top gets its own lives.**
  - **The clap and the unz leave the hats' fader.** They multiply `vgain[TM_V_HATS]` per sample (core:2762, 2866),
    which is the hats' cast. They take a gain of their own, `top_g`, slewed at control rate as core:1895 and
    flushed: its aim is 0 in FOUNDATION, 0.6 in DEVELOPMENT, 1 in PEAK, 0.4 in RELEASE, 1 while the wall is over
    0.25, and 1 under `cast_free` (`knob:clap`, `knob:unz`); times 0 while the hats are muted (the unz follows the
    hats' mute, CLAUDE.md) and times the CALL's halving as `vgain[HATS]` carried it (core:1881-1882).
  - **THE WALL has hats** through the override path (core:1862-1864, with a faster step, 0.004 a tick): no cast bit,
    no CAST event, no rest, for the wall's bars. A wall after a fit lands in FOUNDATION (budget 0) and `cast` and
    `sec` do not see it. A PEAK prefers the hats to the tick whenever the hats have rested (`ar_free`, core:906).
  - **The pad stays under every section.** Its cast bit keeps meaning "forward": budgets, events, rest, the bones
    mask (core:844) and both checks stand unedited. Under it, its level has a floor: the cast factor at core:1873
    is `0.35 + 0.65 x cast_g^2` for the pad, and its filter follows the unfloored value (`p_sw` from a second
    follower with the pad's ATTACK and RELEASE, core:1893, 1931), so out of the cast it is a dark bed and in it
    opens. With the pad's FILTER on HIGH or NOTCH a lower corner passes more (core:2619-2620): there the corner does
    not follow and the floor is 0.2. The arranger's aims rise: DEVELOPMENT 0.3 to 0.7, RELEASE 0.22 to 1.0 (F7: the
    pad was at -21 and -26 dB when it was "in"). Under `cast_free` nothing changes. The floor is 0 from `tm_bones`
    (SKELETON: a hand asked for kick and sub) until the next section. Under the arranger's own FOUNDATION the dark
    bed is meant, and CLAUDE.md's "kick and sub alone" is edited with it.
- **Identity.**
  - **The motif** varies only while the bleep is heard (core:1354-1356).
  - **The stab keeps two or three loops** (a mask and a ring each) and one comes back at a wall (F10). The ring is
    5 or 7 notes read by `e->step % len`, as `bass_at` does (core:686), so it walks against the 16. One cell changes
    per 8-bar line (octave or fifth, odds, accent swap) and each cell leans back to its home. A ratchet keeps the
    note it was armed with (`rat_fire` passes the bar's step today, core:1390, 1406). The unbounded mask flip in
    `stab_new(e, 0)` (core:596-603) goes, or the kept loops walk away.
  - **The root is followed inside the corridor,** in the callers only. The motif's cells shift by 0, -1, +2, -2
    over A, G, C, E at core:1685 and 1687 (cells stay 1..11): the corridor has no F, E flat or B flat (core:115),
    so a shift in semitones would put E flat against the chord's E over C. The stab's two A's become the root (45,
    43, 48, 40); its other notes stay (core:583). Never inside `bleep_note` or `swell_play`: the CALLs' phrases go
    through them with their own notes (core:1612-1617). `kept` is extended: with the sub's root moved, a CALL
    phrase's zero crossings are equal.
- **The itch stays, smaller** (it was Evan's ask). It starts at 0.88 of the arc, not 0.72, and `TM_ITCH_HOLD` goes
  from a quarter of the arc to a sixteenth (core:173). The start alone cannot reach the aim: the core attacker's
  harness measured 25.1% of bars over 0.05 with the start at 0.88 (34.6% as written today) and 12.4% with the hold
  at 0.04; a sixteenth is about 14% by interpolation, unmeasured. The quarter is in CLAUDE.md under Evan's asks of
  2026-12-10: this is the one place the plan moves a dated ask of his, it is provisional, and the other branch
  (keep the quarter, aim under 28%) is one constant. Also: erosion picks from the stored pattern's set steps, is
  capped at half of them and gives steps back; `unz_bits` stops masking with `hat_erode` (core:548), so the
  off-beats keep the unz; the itch's kick is late only, at 0.35 x (itch - 0.45), never dropped (core:1581-1583
  drops half and delays half). Checks edited on purpose, all by their times (a ten-minute arc now itches from 8:48, is
  whole at 10:00 and gives
  up at 10:37): `arc` (checks:247-273: half way is 9:24, not 8:30; its touch at 11:00 and the ITCH phase at 10:40
  fall after the give-up, so the touch moves to 10:30 and what follows it moves with it), `itch` (checks:286-301:
  its window of 21:00 to 30:00 becomes 22:00 to 26:30 and its count of honks is re-measured), `gives`
  (checks:436-457: held to 12:30, the recession at 13:30 and 15:00, the second itch at 23:00 and the touch at
  12:40 all move), and CLAUDE.md's "after a quarter".
- **Gestures in the core.**
  - **`tm_mutate(e, voice)`** (now): one step changes in that voice's stored pattern: the hats' thresholds, the
    stab's ring (chord), the motif (bleep). Any other voice, or -1, means the front voice in a PEAK and the hats
    elsewhere (`fg` is -1 outside a PEAK, core:968-982). Never the kick, never the tick's steps. It always emits
    `TM_EV_MUT` (a = voice, b = step or cell), a new type after `TM_EV_SEC`: `TM_EV_MUTATE` is the plate's
    (checks:353, 440, 915-916, 923; app:998). It is one-way and bounded (the ring leans home, the hats are remade per
    section), not undone.
  - **`tm_drop(e, on)`**, sent as a level every block and capped at 16 bars in the core. Only `bar_mask` is 0
    (core:1262): the sub, the roll and the unz go on, and it is no break for `tens` or `brk`. The return has
    weight by how long it was held, by the rule the temper already has (core:1585-1589): under 2 bars the kick is
    simply there again (`TM_EV_WALL` with b = 1), from 2 the wall rises with the bars, from 4 a crash and THE
    WALL. The core counts the held bars itself so this holds at TEMPER 0; with a temper the bars are also hunger and
    are held against you, as any silence is.
  - **`hit_n[TM_NV]`**, counters beside `hat_n` and `clap_n`: the app sees only kicks, hats and claps today, and its
    event queue is 32 long with no full test (app:239, 333).
- **For the screen:** `tens`, each voice's entrance phase, the hats' thresholds and conditions, the ring.
- **Checks in 2b.** `hats` (`cast0 = 0`, `temper0 = 0`, `wx_free = 1`): the stored thresholds are equal across
  every bar line inside 8 bars but for the one redrawn. `top` (`cast0 = 0`, `temper0 = 0.5`, `wx_free = 1`): bars
  with no top percussion. `weather` gains a mutate and a drop in its script. The renderer takes `mutate=SEC[:VOICE]`
  and `drop=SEC:BARS`. CLAUDE.md's arranger rule is edited with the code: the pad's floor, PEAK's line by `tens`,
  the top's gain by section, the itch's hold.
- **No new per-sample DSP** beyond the guards and the one gain swapped for another on the unz and the clap.
  Everything above is control rate or per bar.

### Stage 3: THE ROOM (the app)

- **Home is a picture you play.** PG_FIELD becomes THE ROOM: the main canvas is one living scene and a knob turn
  does not leave it (the foot already shows the knob for 1.8 s). Its knobs are the four macros: DEPTH, HEAT, SPIN,
  GRAVITY, shown signed. The scene is the engine's state and nothing else.
- **The room at 240 x 144** (canvas coordinates; the screen's y is this + 36). Columns are the white keys' order,
  so the left key pokes the left body; low voices sit low.

  | Voice (key) | Centre x, y | Radius: in / front / out (outline) | Arrives as |
  | --- | --- | --- | --- |
  | KICK (F) | 24, 92 | 12 / - / 12 outline while dropped | always in; the swell is its hit |
  | SUB (G) | 56, 84 | 10 / - / 10 outline | always in |
  | PAD (A) | 88, 44 | 9 / 13 / 6 | fills from the bottom (its filter); never an outline: its floor |
  | CHORD (B) | 120, 66 | 9 / 13 / 6 | two echo rings at +5 and +10 px, then the disc |
  | BLEEP (C) | 152, 44 | 9 / 13 / 6 | echo rings, then the disc |
  | HATS (D) | 184, 32 | 8 / 11 / 5 | dotted: one pixel in four, then two, then all |
  | TICK (E) | 216, 56 | 7 / 10 / 5 | dotted |

  - **y 0..13, the label row:** each voice's name in FONT_T at y 1, centred on its column (32 px; MUTED is 27).
  - **y 14..109, the room.** Its light is `tens` (grey 6 + 34 x `tens` of 255) and HEAT tints the fill (red x (0.6 +
    0.8 H), blue x (1.4 - 0.8 H)); the bodies keep `accent()`, which already means the phase (app:605-612).
  - **The far wall** is DEPTH: an outline at x = 20 + 60 D, y = 16 + 22 D, w = 200 - 120 D, h = 92 - 44 D, with four
    lines to the room's corners; haze is a dimmer ink step on PAD and HATS, not a pass.
  - **The weather:** three 2 px shafts behind the bodies at x = 16 + 208 x (`wx[k]` + 1) / 2, y 14..109: W17 solid,
    W29 dashed 4/4, W43 dotted 2/6; `C_DIM`, and `C_LINE` while held. SPIN is twelve 3 x 1 motes moving up to 3 px a
    frame, still while held.
  - **The floor line** is GRAVITY: y = 110 + g x (1 - x / 120), g = (GRAVITY - 0.5) x 8 (4 px either way), so it
    runs 106..114 and clears the kick's foot (104) and the steps' tops (116).
  - **y 116..129, the hats' sixteen steps:** x = 8 + 14 s, w 12, h = 3 + 9 x (1 - threshold), baseline y 128, the
    play cursor 12 x 1 at y 129. A mutated step is white for 300 ms.
  - **The stab's ring:** 5 or 7 cells of 3 x 3 px (5 x 5 while it plays) on a circle of radius 20 round the CHORD;
    its side cells are 12 px clear of PAD and BLEEP at front size.
  - **y 131..143, the knob strip:** `draw_strip` as it is (app:2608, 2619).
  - **Marks.** A hit (`hit_n`) jumps the body 4 px and it falls back over 90 ms (HATS at front size tops out at
    y 17). Held: a 2 x 3 white mark at (cx + r + 1, cy - r), as the tabs have (app:2041-2042). Muted: a cross in
    `K_WHY` and its label reads MUTED. Front: the larger radius, in a PEAK only; elsewhere size is presence (radius
    by `cast_g`). The temper is a lamp in the room that covers as the rage rises; the itch puts the tick's body off
    its column (`off_grid`, app:1706).
  - **Every index read from the engine is copied once and bounded** (`fg` is -1 outside a PEAK; A8's pattern).
- **Two states, by `ui.idle`.** Played (a hand within 6 s): labels and strip, a 32/1024 swell, no shear, no flip,
  the floor line goes pink on the clap. Left alone: no text (but the one dim line over VIBES, MIX and ARP, below), the
  140/1024 swell, shear, flip (KICK loses 3 px at
  the left and TICK 1 px at the right for the peak frame). Text is drawn after `thump`. No fourth full-canvas pass:
  light, tint and haze are colours chosen once a frame.
- **The eclipse and the field take the room over only for the thing itself,** and only while left alone: the
  eclipse for the fit (`eng.hush || eng.ten > 0`, 9 to 21 bars), the field for `eng.dark`. Today's test (rage over
  0.45, app:2764) holds for about half of a three-fit cycle at TEMPER 0.5, by the app attacker's arithmetic. The
  loom and the venn keep their own pages. The mandala is then drawn nowhere by default (it was the idle picture and
  is on AGENTS, which is deep): on purpose.
- **Idle goes home.** Six seconds without a hand on any page shows THE ROOM, except on VIBES while a crossing runs.
  Keys and knobs still act by the page under it (app:1519, 1674-1682), so over VIBES, MIX and ARP the label row
  holds one dim line instead of nothing: "VIBES: KEYS LOAD", "MIX: KEYS MUTE", "ARP: KEYS ARE NOTES". There is no
  room-only key mode.
- **Keys.** White keys stay `k % 7`, a voice each in both octaves (app:1672, 1682); the world has no key. A white
  key alone is the poke and it already exists: `send_agent(TM_A_CHORD, v)` speaks now, also when stopped ("KEYS
  SPEAK"), and holds the voice 16 bars (core:2246-2247). Not `want_keep`: that is 64 bars a voice with no way back
  (core:1057-1058), and four pokes would leave the arranger nothing. The room adds the picture and MUTED.
  - **Black keys:** the first five stay the agents on every page (tests/basic.txt:108-116 uses the fifth). The
    second octave's were duplicates (`k % TM_NAGENT`, app:1657; no test presses them) and become the gestures, on
    every page but ARP:

    | Key (`PLAT_BLACK_KEYS` index) | Gesture | How |
    | --- | --- | --- |
    | b5 (F#, key 13) | MUTATE | tap; the voice last poked within 8 s, else the core chooses |
    | b6 (G#, key 15) | ANCHOR | hold 0.7 s; the host: "THIS ONE" |
    | b7 (A#, key 17) | FREEZE | tap toggles `tm_wx_hold` |
    | b9 (D#, key 22) | DROP | held; it was a second DROP 4 BARS |
    | b8, b10 | as today | CALL BELL and PLANT SEED |

  - **No CALL has a key** (`tm_call` is not called from `app.c`), so nothing is kept for them.
  - **A gesture is not a touch.** Every button and black key calls `touch()` today (app:1565-1569, 1660), which
    re-rolls the machine and blips (core:2199-2224): ANCHOR would be answered by new decisions. ANCHOR, FREEZE,
    DROP and the HOME hold send `want_touch = 2` (`tm_hand`: the itch drains, nothing is re-rolled). MUTATE keeps
    the full touch.
  - **Held gestures are levels.** `want_drop` is the key's state read every frame before the ARP branch (ARP
    swallows key-ups, app:1653), forced to 0 on ARP and when stopped. A held gesture key keeps `hand_ms` fresh.
  - **Two contexts.** ANCHOR, MUTATE, FREEZE and DROP are volatile wants (`want_anchor`, `want_mut`,
    `want_freeze`, `want_drop`; `want_hold` is taken, app:319) that `app_render` applies. The UI never calls them.
  - **ANCHOR in the app:** refused with a red line while `eng.x_on || eng.swap`. At the press the app keeps a copy
    of `set.par`; when `TM_EV_ANCHOR` comes with b = 1 that copy becomes `vibe_back` (and `vibe_has_back`), so BACK
    on VIBES undoes it and a refused anchor leaves BACK alone. What flowed back gets `mine[p] = 2` and
    `vibe_touched`, or RITUAL's next place rewrites it (app:456-461).
- **Every knob shows its weather** where a knob has a bar: `draw_knobs`, `draw_mix` and the foot (strip pages have
  none). One mark is `tm_live`; MOTION's own mark (app:1833-1834) wins where a hand of it is on the knob.
- **Fewer pages.** Surface (13): THE ROOM, VIBES, SPACE, PATTERN, LOW, BASS, ARP, FLOOR, SCRUNCH, VOICE, SOUND, MIX,
  WORLD. The deep end (9), shut by default: AGENTS, DRIFT, MOTION, SPACE 2, ECHO SENDS, CAVE SENDS, HITS, RATCHET,
  MOD. Page ids and `TM_P` numbers do not move.
  - **HOME acts on release** when held under a second, as FX and SEQ do (app:1600-1623); held a second it opens or
    shuts the deep end and the host says which. `tap` holds 40 ms in the host, so every `tap HOME` still passes.
  - **Shut means unreachable:** `go_stack`, the header's dots and EDIT skip deep pages (EDIT: VOICE > SOUND);
    shutting goes home and resets `stack_last`. The buttons with nothing left do the gestures: SEL = MUTATE, ENV =
    ANCHOR (hold; a tap says HOLD), LFO = FREEZE. REC is WORLD. A5(b) is fixed here: SOUND lights EDIT.
  - **The flag is `ui.under`** (`ui.deep` and `expect deep` already mean the held views, app:553, 3088), with a mark
    in the header while open, kept with SAVE in `rsv[0]` (app:215; every migration zeroes it, so old records boot
    shut).
  - **MOTION cannot aim at the macros.** Its exclusions are in three places (app:1402, 1438, 1537; A1 was one of
    them forgotten): one function for all three.
  - **The tables:** `needs()` no longer says AMOUNT 0 for SPIN (app:832); `PAR_DOES` for DEPTH, HEAT and SPIN is
    rewritten (app:114-117).
- **The host** greets the weather only rarely: a mutation, an anchor, the deep end. While the room is up its small
  lines (`ban_small`: greetings, pleasantries) are one FONT_T line in the label row, since the band (rows 36..103)
  would hide the entrance the room draws. Sections, walls, fits and a CALL's name keep the band; nobody answers his
  words.
- **The screen reader:** on the room `speak()` lists the voices in, held and muted. Every `words.tsv` edit makes a
  new `web/words/<id>.json` that must be kept.
- **Budgeted work, or `make test` cannot pass.**
  - `tests/basic.txt` is rewritten where it leans on what moves: the seed on FIELD's K4 (31-34, and after the
    reboot), the deep pages by their buttons (43-56, 75-82, 242, 363-388, 484: one `press HOME`, `wait 1100`,
    `release HOME` at the top keeps them, plus a block for the shut state), the idle scenes (340-353: `scene` means
    room, field, eclipse), and a new word for `ui.under` in `app_expect`.
  - `tools/trace.py:36-38` (page 0's knobs; 21 names for 22 pages). `words.tsv`: THE ROOM, GRAVITY, the gestures,
    the deep end's lines.
- **Cost, computed and not measured.** The room adds no bus time: a redraw sends all three canvases whatever is on
  them (about 20 ms at the clock `lcd.c` states), and the kick's fall already asks for that every 30 ms. CPU on the
  device is unmeasured.

### Stage 4: measure, review, fix

The six-seed measure against stage 1's, read only on the figures the baseline found stable.

| Measure (medians over six seeds, boot table, 2400 s) | Baseline shape | Aim |
| --- | --- | --- |
| Bars with the itch over 0.05 | 37..41% | under 15% |
| Kicks dropped by the itch; bars with over half the hat steps eroded | 206 bars all eroded (seed 1) | 0; 0 |
| Bars with no top percussion (hats, unz, tick, clap) | about half | under 30% |
| Bars where the tick is cast and its pattern is off | 56..156 a run | 0 |
| Stored hat thresholds equal across a bar line inside 8 bars | no stored pattern | always, but for the one redrawn |
| Hi band, PEAK against FOUNDATION (median dB) | PEAK not above | PEAK at least 6 dB over |
| Hi band, PEAK against DEVELOPMENT (median dB) | -5.5 and +1.1 (seeds 1, 2) | PEAK at least 3 dB over |
| Whole rms | -7.4 dBFS | within 1 dB (no louder) |
| DEPTH 1 with HEAT 1 against the defaults | not there | within 1.5 dB rms, 1 dB lo band |
| Distinct states at 2xDIST, per 80 windows | 27..29 of 61 | more, and none added by the itch alone |
| Range of `tm_live` over the run, each `WX[]` row | 0 | walk rows: over half the row's reach; `tens` rows: the same in a run with a PEAK |
| Abrupt bars not beside a fit, CALL, break, wall or a hand's drop | 0 | 0 |
| Clipped samples, NaN | 0 | 0 |
| Determinism, blocks of 64, 256, random over 30 minutes and of 1 over two; weather, arranger, temper on | holds | holds |
| `make test`, `make fw` (RAM, no double), `make long` | pass | pass |

- **The top's 30%:** FOUNDATION is the only section whose `top_g` is 0, and it was 23% and 16% of the two baseline
  seeds; RELEASE now has the unz and the clap at 0.4.
- **PEAK over FOUNDATION** is reached by the unz and the clap alone (the harness: the unz is 5.3 dB of the hi band
  with every voice in), which is why the row against DEVELOPMENT is there.
- **The hat row measures the stored thresholds, not `hat_mask`:** conditions 1:2 and 2:2 differ across a bar line
  by definition, and builds, walls, heat, dust and erosion write the mask.

**Left out on purpose:** the chain graph as a trigger source (it collides with the arranger), a crank and a tempo
that bends (Underpass has it; One clock), a crate and cartridges (Wiggle's), the 66/99 tempo rooms, any code from the
Gemini chat or from the GPL Dinghy zip, new per-sample DSP, a pre-fader send tap.

**Unheard.** All of this is measured, none of it heard. Evan's ears decide.

## Amendments after the attack

Three read-only attacks (the rules and checks, stage 2 against the core, stage 3 against the app). Every claim
checked against the code held where it was looked up; none was dropped as false. Where two attackers pulled apart,
one was chosen and the other is under "Rejected". The core attacker's figures are from scratch harnesses on a
steady state (`scratchpad/s2/`); the app attacker's are arithmetic from the source.

**Changed**

- **Stage 2 is two halves.** "Bit-identical where the fixes do not touch it" could not be tested: the stored
  hats, the itch, the top's gain and `tens` are not weather. 2a (the layer) must equal stage 1's hashes with
  `wx_free`; 2b re-voices and is re-baselined. `wx_free` gates offsets only, not the macros.
- **Every section-keyed rule has a `cast_free` branch.** `cast_free` freezes the section at FOUNDATION, so clap,
  unz, breaks, the tick and the hats keep today's behaviour there, and the new checks run with `cast0 = 0`.
- **A check hashes the shipped machine** (`weather`: arranger, temper and weather on, three block sizes, gestures in
  the script). None did.
- **The edge rule.** An offset is scaled by the knob's distance from its nearer end and capped at +-0.25 in sum: 0
  and 1 are switches in a dozen places. Two named exceptions (FXDUCK by DEPTH, SCRUNCH by HEAT).
- **The master filter leaves the weather.** No walk, no `tens`; only GRAVITY's heavy half, low-pass side, through
  `fmod`. The high-pass half clicks on each crossing of the middle.
- **The mover table is written out** (21 walk rows, 10 `tens` rows, the ratchets scaled), with chord METAL, bleep
  NOISE, pad ENV, sub TONE and ENV and the stepped knobs added to the forbidden list.
- **Elastic is the public `tm_set` on a changed value only;** `swap_land` gets an internal put; the macros' share
  does not duck; MOTION's consequence is stated.
- **SPIN and FREEZE are two things.** SPIN scales reach and step with fixed periods; FREEZE is `tm_wx_hold`.
- **`tm_anchor` folds the walks only,** rounded to the app's hundredths, with no step at the one (the other shares
  drift to their new size near an end), refused in a crossing or a cut, read back through `x_gen`, undone by BACK,
  kept through RITUAL by `mine[]`.
- **The macros are the player's** (vibes, RITUAL and the renderer keep them); four vibe rows are dropped. GRAVITY's
  five places and the TMAC branch are named. HEAT's DRIVE is the master's and needs a live read at core:1912.
- **`tens`:** the pre-peak break lifts it instead of spending it; it chooses the PEAK's line inside `sc_bars`; it
  reaches the hats' 16ths; it scales the hats' and the stab's ratchets only.
- **Entrances:** echo-first is a send offset over the ramp (sends are post-fader); the hats thin in with AIR and
  ENV (they have no filter); no shape on a forced entry.
- **The hats store thresholds, not a mask,** so DENSITY, TEND and HITS still land.
- **The clap and the unz get `top_g`** with aims by section, the hats' mute and the CALL's halving.
- **The pad keeps its cast bit and gets a floor** (none after SKELETON); THE WALL's hats use the override path; a
  PEAK takes the hats only when they have rested. `cast` and `sec` pass unedited.
- **The itch:** the hold is cut to a sixteenth so the 15% aim can be met; `arc`, `itch` and `gives` are re-timed.
- **Root-following is diatonic and in the callers;** the CALLs' phrases are out of its reach and `kept` checks it.
- **`tm_mutate` takes a voice and has its own event;** `tm_drop` is a level with a cap; `hit_n[]` is added.
- **Stage 1:** `corners` gets a KIND loop (it already drew SOUND); the defaults header is in hundredths and
  checks:776 follows; F5 keeps its draw and its `cast_free` branch; the renderer keeps what the device keeps; the
  `call` check is new.
- **The room has pixels,** two states (played, left alone), and takes no fourth canvas pass. The floor's tilt is
  4 px, not 5, and the steps sit 2 px lower: at 5 the line met the steps' tops.
- **Keys:** the first five black keys stay agents; gestures take the duplicates; white keys stay `k % 7` and the
  poke is today's call; gestures are not touches; held ones are levels; all four go through wants in `app_render`.
- **The eclipse** takes over for the fit only, not for rage over 0.45.
- **The deep end:** HOME on release; WORLD is surface; shut means skipped everywhere; `ui.under`; A5(b).
- **The weather mark** is scoped to the drawers that have a bar. The host's small lines move to the label row. The
  screen reader, `tests/basic.txt`, `trace.py` and `words.tsv` are budgeted.
- **Stage 4:** the hat row measures thresholds; the `WX[]` row is relative to each reach (0.05 was over some
  reaches); PEAK against DEVELOPMENT and the DEPTH-with-HEAT row are added; the top's 30% is argued from the
  sections' shares.

**Rejected, and why**

- **"The pad leaves the cast, the rest and the budget loops"** (core). The bit stays: then the bones mask, the
  budgets, `cast`, `sec` and four lines of CLAUDE.md stand. Its floor (0.35) and its higher aims are taken.
- **"Aim under 28% and keep the quarter"** (rules). The other branch was taken: the unattended half hour is the
  brief. It is named as the one constant to turn back.
- **"A hand's drop does not count hunger and returns quietly"** (core). The return's weight is the gesture; the
  plan's "quietly" is deleted instead.
- **"A PEAK of up to 64 bars, 80 when dense"** (core). The PEAK stays inside `sc_bars`, so `sec` and the 32..48 in
  CLAUDE.md stand; `tens` picks the line.
- **"The hats' odds are sampled on the 8-bar line and after a set"** (core). They are read every bar: less state,
  and a knob lands at the next bar.
- **"`tens` and GRAVITY reach the master filter"** (core). GRAVITY only: `tens` opens things, and at the default
  there is nothing to open.
- **"Anchor waits until the crossing is over"** (rules). It is refused and says so: a gesture that lands half a
  minute later is not the moment that was meant.
- **"MUTATE falls to the newest voice cast in"** (core) and **"hats, then stab"** (rules). The app names the voice;
  the core's fallback is the front voice, then the hats.
- **"An edge of 0.15"** (core). 0.25, the cap's own width: then `live` cannot leave 0..1 by itself.
- **"Re-aim the four vibe rows"** (rules). Dropped: nobody can hear what to re-aim them at.
- **"The world on b8"** (app). No key: b8 keeps the bell.
- **"Pad up" under DEPTH** (the plan's own). Dropped: the floor already lifts the pad, and the stacked space was
  +4.3 dB in the harness.

## After stage 1's review

Two reviewers read stage 1 with sanitizers and harnesses of their own (`scratchpad/harness-Stage1/`). Five defects,
all true, all fixed at the root; what stage 2 must know:

- **`par_apply` wrote past `vlfo[]`** for every ninth knob after the voices' block (pre-existing): chord BITE landed on
  the kick's live ENV, tick RATIO on its LEVEL. The test has its upper end now. Stage 2's `tm_anchor` folds chord.bite
  with `par_apply` on the one: before this it would have bent that kick. `make san` is new; run it over the new checks.
- **The guards are counted** (the middle's and the pad's: `bad_n`, host only) and every check wants 0: with the guard
  in, `corner:chord` could no longer see the filter blow up. The renderer's report has `guards N`.
- **The renderer staged nothing for the knobs a vibe keeps,** so they landed at 0. It stages them where they stand, and
  a render with a `vibe=` fails if a kept knob moved. Stage 2 adds the four macros to `VIBE_KEEPS`: nothing else to do.
- **The lead-in before a PEAK has its own counter** (`lead`), beside the phrase's planned break; a break that would cross
  into a PEAK ends on its line; a plan for a PEAK's first eight bars goes before its build. 2b's "breaks are planned
  from the section's age" replaces all three, and `sec` now asserts what it must keep: a WALL on every PEAK's one
  after a DEVELOPMENT, and no bar of a break in a PEAK's first eight.
- **A key's voice is at its aim at once** (`key_in`), stopped or running. 2b's entrance shapes stay off this path, as
  the plan already says of a key.
- **Re-baselined:** `out/s1-hashes.txt` and `out/unattended-s1-*`; what they were is in `out/s1-before-review/`. None
  of the five hash checks moved: none of them reaches a lead-in that changed (`cast` hashes its first 300 s). `sec` is
  what holds the lead-in. The renders of seeds 1, 3 and 5 moved, each from the first PEAK whose lead-in changed, and
  are other pieces from there on; seeds 2, 4 and 6 are the same to the event.
- **Six seeds are too few for the section contrast.** The six-seed median of "hi band, PEAK less DEVELOPMENT" went from
  2.86 to -1.38 dB (windows) and 6.44 to 3.12 (by the bar) with these fixes, and that is scatter: over 30 seeds (1..30,
  2400 s each, the old core and the new on each) the medians are -0.20 and -0.04 dB (windows), 3.16 and 3.44 (by the
  bar); of the 22 seeds whose events changed 12 went up and 10 down (windows), single seeds by as much as 15 dB either
  way, because the piece is another one after the first lead-in that changed. PEAK less FOUNDATION: 6.87 and 6.36 dB
  (windows), 7.03 and 7.03 (by the bar), 8 up and 14 down. Judge 2b's contrast on the same seeds before and after, and
  on more than six.

## After stage 2's review

Two reviewers read stage 2 with harnesses of their own (`scratchpad/rv3/`, `scratchpad/harness-Stage2/hunt/`). Ten findings,
eight distinct; all true, all fixed at the root. Measured with the fixes in (`scratchpad/fix/`):

- **GRAVITY's guard was a detent off.** `FILTER <= 0.51` let GRAVITY act at 51, which is the high-pass side: each turn
  crossed the middle (the turned twin's own one-sample step rose by 0.57 to 0.89 of full scale over the other's, three
  seeds). The guard is `<= 0.5`, the test `mf_hp` uses: 0.0001 now.
- **The master low-pass came in from 0.** From the default FILTER (open, its states zeroed) GRAVITY's heavy half or a hand
  at 49 started the filter at 0 state: a rise of 0.20 to 0.22 in the turned twin's own one-sample step. While open the
  audio loop now writes its input to `mf_s2` (`mf_s1` stays 0: the steady state at a corner that passes everything), and a
  high-pass still starts from 0. Rise now 0.0004 to 0.006. `knob:gravity` turns it both ways at 50 and 51, and FILTER
  50 to 49, three seeds, four times, and fails on the old core.
- **The motif's `else if` bound to the heard test:** on a call bar with the bleep unheard the chord answered too. The
  answer is on the answer bar only again. Call bars whose chord falls on the motif's first step, 2400 s: 14, 3, 5 before
  (seeds 1..3), 5, 2, 2 after; those left are the chord's own step (`2 + 4k`) meeting the motif's by chance. No check holds
  this one, nor `tm_keep`'s: both were measured with scratch harnesses only.
- **`tm_keep` did not end a running entrance** (hats thinned on, the echo push on the send). `ctrl_tick` ends the shape
  while `keep[]` holds the voice.
- **An entrance's share was unslewed:** a re-aim, THE WALL or a CALL cut it to 0 in one tick (263 live-value steps over
  0.02 a block in six seeds' 20 minutes, 10 with the fader up). `wx_en` slews as the other shares do, and a re-aim of a
  voice still coming in keeps its entrance. Six seeds, defaults and the gestures' schedule, 20 minutes: 0 such steps.
  `weather` counts them now (blocks of 256 in which a knob stood and its live value moved over 0.02): 62 on the old core, 0.
- **The anchor could fold a knob onto an end** (0.02 with a share of -0.016 went to 0, a gate the weather no longer
  moves): a knob inside 0..1 folds to 0.01..0.99. **And it was not refused when a cut landed on its one:** it is decided
  before `swap_land` now. `anchor` checks both, and fails on the old core.
- **`wx_tick` had 672 bytes of frame in the audio interrupt.** The rows are a list per slot (`wx_r0`, `wx_rn`, in the
  table's order: the same sums); the largest frame in the core is 176 bytes again (host, `-fstack-usage`). The engine
  grew 144 bytes, past which gcc turned `tm_init`'s zeroing loop into `memset` (no libc; `make check`'s `nm -u` caught it):
  it stores through `*(volatile uint8_t *)&p[i]`, the one volatile form `make fw` allows outside the BSP.
- **Hashes:** `cast` moved (the motif's answer, the kept entrance), `weather` moved; `determinism`, `temper`, `bleed`,
  `swap` stand (`out/s2-hashes.txt`).
- **Re-measured:** `make unattended` again, six seeds at 2400 s (`out/unattended-s2-*`; what they were is in
  `out/s2-before-review/`). Every aim of stage 4's table that stage 2 met it still meets: itch 13.7%, no top in 20.6% of
  bars (22.2 before the fixes), PEAK over DEVELOPMENT 5.05 dB in the hi band (4.51), whole rms -7.56 dBFS, DEPTH and HEAT
  at 1 +0.80 dB rms and +0.47 dB lo band, no abrupt bar without a mark but seed 4's two clangs (as before), no clip, no
  guard. Six seeds; the pieces differ after the first changed bar, so these are not a before-and-after of one piece.


## After stage 3's review

Two reviewers read stage 3 with harnesses of their own (`scratchpad/rv4/`, `scratchpad/harness-Stage3/`). Eleven
findings, eight distinct; all true, all fixed at the root. Their harnesses were rebuilt against the fixed core
(`scratchpad/fix3/`; where a harness makes a hand's turn it calls `tm_turned` too):

- **`tm_set` was a hand.** Stage 3 put the kick's floor (`k_hand`), SPACE 2's throw and AGENTS' plate nudge in `tm_set`,
  which MOTION calls every frame: a slow hand on WET or TONE held the throw over 0.5 in 92.5% of blocks, the echo stem
  12..18 dB up and 60..200 times the samples at the ceiling; one on the kick's TONE held the floor for good (72 of 72
  break bars with a kick, against 10 of 64). They are `tm_turned` now, fed from `want_turn[]` by `knob_turned` (all
  three branches: TIME and BEAT are choices) and `fly_run`. With the fix, six seeds, 1200 s, MOTION on WET, TONE, the
  kick's TONE and DELAY: the throw over 0.5 in 0.0% of blocks, `k_hand` 0.0%, break bars with a kick 10/64, 9/60,
  14/80, 11/68, 14/80, 15/84 on every knob (the reviewers' control), ceiling samples 3.2k..29k as the control had.
  `floor` has a MOTION case and `throw` a `tm_set`-alone case (66.8 dB under the turn's, the throw at 0).
- **MOTION's hands ran on with the deep end shut,** where nothing can reach them. Shutting it lets them go and sends
  their knobs back where the hand left them; a hand let go no longer hides the knob's weather mark. Host: `expect hands`.
- **The throw never ended:** `thr`, `thr2` stalled near 2.3e-41 and 4.7e-41 (subnormal) after one detent, +22% host
  CPU. They are set to 0 under 1e-5; 130 s and five minutes after a turn both are exactly 0.
- **The throw stepped in** (`thr = 1` at once: a click on every SPACE 2 detent). It rises from where it stands over some
  6 ms (`thr_up`, `thr_ri`). The worst one-sample step of (turned less untouched) in the first half millisecond, seeds
  1..3: 0.006, 0.003, 0.019 against 0.087, 0.053, 0.225 as a step. The reviewers' 20 ms window still reads 0.13, 0.07,
  0.20, and every one of those worst steps falls after the ramp (6..20 ms), none in it. Taken apart sample by sample
  (`fix3/twin4.c`, four detents a seed): the throw's own term, its gain times the untouched twin's return, has a worst
  step of 0.011..0.117, the untouched return itself 0.012..0.169, and the master's measured 0.020..0.204, 1.1..1.9 times
  the term (the master's drive). It is the doubled return's own high end, not a step (REVERB and DELAY change nothing
  inside 20 ms, so they read 0). `throw` holds the ramp under an eighth of the step's, over the first half millisecond.
- **WET's top was four times** and the throw doubled it again. WET is now `1 + d (1 + 4 d)` over the middle: two and a
  half times at 1, and the vibes at 60 and 65 are within 0.7 dB of the old law on the return. The throw adds at most the
  return as built (x1). Seed 1, WET 1, 180 s: echo -23.3 dB and 7140 samples at the 0.9 ceiling (x4: -19.2 and 45855;
  stage 2: -27.6 and 497); WET 0.75: 482 (x4: 7153; stage 2: 174). Seed 2 has 2 at WET 1. Unheard.
- **TONE's middle was not the machine as it was** (`d_damp` 0.49 against 0.47): its law is two lines through 0.47 at 0.5,
  the ends where stage 3 put them. Every hash moved (`out/s3-hashes.txt`); the echo is in all of them, and the throw's
  ramp and floor and WET's law reach some: which change moved which hash was not taken apart.
- **DROP held past sixteen bars** showed the kick out while it played (`hand_drop` 2): the room, the foot and
  `expect dropped` read `== 1`.
- **A detent back could wrap the knob to 255** when a crossing or an anchor moved it under a live gesture: the back path
  is clamped, and the gesture begins again when the knob is not where its last step left it (`gs_v`). Evan's sessions
  replayed with the fixed app (`tools/trace.py --before-room`): the 103-spin one (`evan-1214`) has one value against its
  detents' sign (pad KIND, a choice) and one out-and-back that did not come home (pad TUNE, a choice of five places: four
  up met its end, four down went to the bottom). Read one by one, those two and kick FALL in `evan-1214b` (met 0) are ends,
  as the rule says; the others in `evan-1214b`, `-e` and `-f` (4, 2 and 11 against their sign) were not read one by one.
  The gesture's new reset only fires when something moved the knob under the hand, which no replay does.
- **Deliberate deviations from "Left out on purpose: new per-sample DSP":** stage 3 added the hats' key oscillators
  (two phase increments and a sine, only while a key's hat rings), SCRUNCH's drive (a `tm_soft` and a blend, only while
  SCRUNCH is on), the throw (a ramp or two decays and a compare, only while it is up) and the loop's high-pass
  coefficient (`d_hpk`, a variable where a constant was: no new work). All from Evan's 2026-12-14 session. CPU on the
  device is unmeasured.
- **The world** (Evan, 2026-12-14: it ate the mix): siren, clang, wind and doom default 30, 35, 30, 25 (were 60, 50, 50,
  50), the world ducks to 0.05 under the kick (was 0.3), the doom has no floor of its own outside a break (0.025, was
  0.07) and the siren feeds the echo 0.6 (was 1.5).
- **Re-measured** (`make unattended UTAG=s3 UBASE=s2`, six seeds at 2400 s, `out/unattended-s3-*`): every aim of stage 4's
  table still met. Whole rms -7.69 dBFS against stage 2's -7.56 (quieter by 0.13: `TM_ROOM` stands), itch 13.7%, no top
  in 19.9% of bars, PEAK over DEVELOPMENT 4.49 dB in the hi band (5.05), DEPTH and HEAT at 1 +0.65 dB rms and +0.31 lo
  band, no abrupt bar without a mark, no clip, no guard, the shortest FOUNDATION after a fit 16 bars. Distinct states at
  twice DIST fell to 31.2 per 80 windows (34.2; the baseline was 27..29). `make vibes` (seed 1, 300 s) against the
  stage-3-start core: within 0.25 dB a vibe on the whole mix, -6.60 dBFS against -6.58. The pieces differ after the
  first changed bar, so these are not a before-and-after of one piece. Unheard.
