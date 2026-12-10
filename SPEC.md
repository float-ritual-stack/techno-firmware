# TIME MACHINE // FM-1

*A generative hypnotic-techno firmware for the M-VAVE FM-1.*

> An endless focus soundscape that occasionally asks to be tuned.
> Like if Plastikman and Endel collaborated on an ADHD firmware.

## The ritual it replaces

Getting ready for the club: DFAM on the dresser, one hand on a knob, one eye on the clock.
Fiddle a bit. Let the patch run. Groove to it. Smoke. Tweak — things change, things evolve.
Like giving it dedicated attention for an hour without ever actually sitting down to it.

Not a performance instrument. Not background music. **A semi-interactive companion**
that invites the knob-flick, rewards the deep menu dive, and *starts to whine*
when you let the LFOs LFO for too long and step away.

## Core principle: the Salience Curve

The machine manages its own interestingness across a ~25–30 minute arc
(a self-baiting pomodoro):

1. **FIDGET (0–3 min)** — hands arrive. Every touch re-seeds the evolution.
2. **SETTLE (3–10 min)** — top-end thins, delay washes lengthen. It becomes furniture.
   Good working music. You leave it alone.
3. **CALL (every ~5–8 min)** — one salient event: a chord swell, a squelch phrase,
   a sub-drop. Enough to make you look up, then it recedes.
4. **THE ITCH (18–25 min)** — irritation accumulators creep in:
   - drone detunes a few cents per minute until *almost wrong*
   - one tick drifts progressively off-grid
   - a bleep's filter slowly closes until it honks
   The arc craves resolution. The machine won't give it. **You** come fix it.
5. Any knob touch drains the itch and re-seeds. The loop closes itself,
   driven by aesthetics instead of a timer.

## Voice architecture (three beds)

### BOTTOM — drone + sub
- Two detuned oscillators (per-VCO drift, RAND-style, few cents each)
- One modal corridor: narrow curated note set, never a riff
- Heartbeat kick, sparse 4/4 with dropped beats and long-form (32+ bar) phrasing
- Sidechain: sub ducks to the kick

### MIDDLE — dub chords
- Minor-9 voicings arriving like weather, every 8–16 bars
- Soaked in feedback delay (3/16 ping-pong), slow release
- Rare, patient, warm

### TOP — the attention instrument
- Resonant FM squelch blips, noise-grit hats, metallic tick
- Each element sparse by default, each with its own salience dial
- The CALL events and the ITCH live here.
  Bottom and middle stay permanently pleasant; top end is where the machine
  gets interesting — and then politely unbearable.

## Generation model

- A small state vector (energy · density · tension · memory · itch) drifts on
  slow LFOs with **uncorrelated periods** (e.g. 4:37 / 11:03 / 17:29), so the
  30-minute texture never repeats and never arrives anywhere twice.
- Notes seed, echo, and mutate neighbor cells; a maintenance sweep decays old
  material (culture medium's plate, in music).
- Every parameter mapped to narrow curated ranges: **any knob position is inside
  the taste envelope.** The whole patch space is the good patch space.

## Controls (page-per-button, RAND pattern)

| Button (tap) | Page | K1–K4 |
|---|---|---|
| HOME | FIELD | depth · heat · spin · seed |
| SEL (tap again) | AGENTS | walker speed · mutation · symmetry · decay |
| LFO | DRIFT | 3× slow-LFO rate + amount |
| SEQ | PATTERN | density · arc length · swing · drop-outs |
| FX | SPACE | reverb · delay · dub return · master filter |

- SELECT knob: macro-tend when idle; push = page cycle
- Keys as nudges: black keys = agents (plant seed / scatter dust / call chord /
  call bell / drop kick 4 bars); white keys = target a voice
  (hold black + tap white = apply agent to voice)
- Held buttons = deep pages: hold FX = state-vector graph; hold SEQ = the plate
- Screen default: five small state meters, arc position, battery
- Knob that has nothing to act on says why in red under it (steal from RAND)

## Whining, precisely

The ITCH has a voice budget: it never gets *loud*, only *wrong*.
Detune, off-grid, honk, and one repeating element that refuses to resolve.
Touch anything → relief + novelty: itch drains, new seed, arc resets.

## Build plan

- Fork **fm1-base** (Charles Vestal) — same path RAND took; felucca-bsp for hardware
- `dsp/` pure C, host-renderable on desktop (RAND's `render_demo.c` trick) —
  develop the generative engine with headphones, zero hardware risk
- Voice budget on JieLi AC791N: ~4–6 FM voices + drum bus; oversampling with
  automatic ECO drop under load (RAND pattern)
- Optional: DX7 SysEx import for the pad voice (FM-1 speaks it natively)
- First milestone: **kick + sub + one evolving pad that never repeats for 30
  minutes.** If that's hypnotic, everything else is detail.
- Submit to the Firmware Hub when it runs on real hardware

## Lore

From *Keepers of the Time Machine* (2019):

> Their role in the time-space continuum is to travel to the future,
> and bring back ideas of how to mold nature in a way where nature
> and structure meet in a balanced way.

The soundtrack of the machine: deep, dubby, lush, underwater-sounding,
enveloping — a massage for the mind and body. Semi-generative, built so that
almost any patch sounds good, to encourage people to play with and tweak.

The Keepers built this. It runs on a battery now.
