# TIME MACHINE // FM-1 — Handoff Prompt

Copy the block below into Claude Code / Codex / Astra.

---

## The project

I'm building a custom firmware for the **M-VAVE FM-1** pocket synth: a generative
hypnotic-techno instrument called **TIME MACHINE**. The full design spec is at:

    /home/evan/projects/techno-firmware/SPEC.md

**Read that spec first — it is the source of truth** for the concept (the "Salience
Curve," the three voice beds, the whine-when-neglected behavior, the control
surface, the lore). This prompt only covers *how* to build it.

## One-paragraph concept

An endless semi-interactive soundscape in the spirit of Plastikman × Endel: a
drone/sub bed, dub chords, and a sparse top end, driven by slow uncorrelated LFOs
so a 30-minute texture never repeats. The machine manages its own interestingness
across a ~25–30 min arc (fidget → settle → occasional salient events → creeping
"itch" that politely irritates until the user comes back and turns a knob, which
re-seeds the evolution). Designed for ADHD focus-work rhythm — a self-baiting
pomodoro.

## Build platform (verified working on this machine)

- Fork **fm1-base** (https://github.com/charlesvestal/fm1-base), the same path
  the RAND firmware takes (https://github.com/swtdr34mz-afk/RAND — study its
  `dsp/` + `fm1.toml` + page-per-button UI as the closest cousin).
- Reference builds already verified on this box (Ubuntu 24.04, gcc 13,
  Python 3.14 + Pillow in a venv):
  - `git clone --recursive https://github.com/charlesvestal/fm1-base`
  - `python3 -m venv .venv && .venv/bin/pip install Pillow`
  - `.venv/bin/python tools/build.py template --host` → builds host simulator
  - `template/build/host/template_host template/tests/basic.txt template/build/host`
    runs the scripted test suite (key presses, screenshots, expectations)
- **Develop on the host first.** The DSP engine should be plain C in `dsp/`
  with no hardware dependency (see RAND's `tools/render_demo.c` — render audio
  to files for listening, no device needed). Cross-compile to the real `.fwsc`
  only when the engine is good: `tools/get_toolchain.sh` fetches JieLi's Linux
  toolchain (runs natively on this box; no Docker needed).

## Suggested milestones

1. **M0 — proof of sound.** In `dsp/`, a pure-C engine: kick + sub + one evolving
   pad, driven by the state vector (energy · density · tension · memory · itch)
   on uncorrelated slow LFOs. Render 30 minutes to WAV via a host tool. Success
   criterion: it never repeats and it's hypnotic.
2. **M1 — the Salience Curve.** Implement the arc state machine (FIDGET / SETTLE /
   CALL / ITCH) with the itch accumulators (drone detune drift, off-grid tick,
   closing filter) and knob-touch = drain-itch-and-reseed. Scripted host tests
   that fast-forward simulated time.
3. **M2 — three beds.** Split into BOTTOM / MIDDLE / TOP voices with the curated
   modal corridors; dub delay + cavern reverb + master filter (SPACE page).
4. **M3 — control surface.** Page-per-button UI per the spec's table (FIELD /
   AGENTS / DRIFT / PATTERN / SPACE), keys-as-agents (black = action, white =
   target voice), five-meter state readout on screen, RAND-style "knob with
   nothing to do says why" polish.
5. **M4 — firmware.** fm1.toml for the app, cross-compile `.fwsc`, flash to real
   FM-1 from Chrome (https://thefirmwarehub.com/ has the install/rescue
   background), iterate on hardware.

## Constraints & taste

- Every mapped knob range must be curated so **any position sounds good** — the
  whole patch space is the good patch space.
- The itch never gets *loud*, only *wrong*.
- Voice budget on the JieLi AC791N is modest: ~4–6 FM voices + drum bus;
  consider RAND's auto "ECO" oversampling drop under load.
- Optional later: DX7 SysEx import for the pad voice (FM-1 speaks DX7 SysEx).
- License: MPL-2.0 base is easiest (fm1-base is MPL-2.0; GPL-3.0 if we build
  on Felucca directly instead).

## Where things live

- Spec (concept, UI, voice architecture, lore): `/home/evan/projects/techno-firmware/SPEC.md`
- fm1-base docs worth reading: `DESIGN.md`, `docs/` (esp. host simulator,
  SECOND-CORE.md), `template/` as the app skeleton
- Ecosystem background: https://github.com/cicloid/awesome-fm-1 and
  https://thefirmwarehub.com/ (submit there when it runs on real hardware)

Start with M0. Ask me before deviating from the spec's concept.
evan@flols
ls

