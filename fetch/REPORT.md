# FETCH listening report

**FETCH 01 / a252a99d** — 20 December 2026. The player, device screen and render reports carry this ID. The device toolchain's separate crash/build identifier is **D2E94276**. Package: `build/fetch.fwsc`, 616,816 bytes; private development identity `FM-1_729100`.

[Play locally](http://127.0.0.1:8791/play/) · [First-minute instructions and controls](README.md) · [Player screenshot](build/player.png) · [Kick editor](build/kick-editor.png)

**Listen**

| Take | Length | Peak | RMS | File |
| --- | --- | --- | --- | --- |
| Kick/sub only | 3:00 | −7.48 dBFS | −15.75 dBFS | [MP3](build/play/audio/bones.mp3), [WAV](build/listen/bones.wav) |
| Unattended | 10:00 | −6.45 dBFS | −15.65 dBFS | [MP3](build/play/audio/unattended.mp3), [WAV](build/listen/unattended.wav) |
| Three taps, A then B | 0:45 | A −7.41 / B −7.40 dBFS | −15.73 dBFS each | [MP3](build/play/audio/comparison.mp3), [WAV](build/listen/comparison.wav) |
| Solo/edit/mute rehearsal | 1:06 | −6.96 dBFS | −16.64 dBFS | [MP3](build/play/audio/hands.mp3), [WAV](build/listen/hands.wav) |
| Four macro sweeps | 0:56 | −6.75 dBFS | −15.54 dBFS | [MP3](build/play/audio/controls.mp3), [WAV](build/listen/controls.wav) |

No clipped or non-finite samples occurred in these WAVs. The three-minute take has exactly zero wood/creature stem energy and identical left/right samples. At startup, the kick's strongest 10 ms energy window is **10–20 ms**; the sub's is **210–220 ms**. The first sub trigger is about 81 ms behind the kick. Its next kick remains on the original clock.

In the unattended take, follow these events, timed from the engine's sample log:

- **0:15.74**: the machine proposes its own three marks; the first fade makes the later two easier to hear.
- **0:25.84**: first creature entrance. The two nearby marks retain their 369 ms separation.
- **0:29.78**: the late input syllable returns pinched into rubber.
- **0:33.44**: the creature stops adding notes; its short tail is allowed to decay.
- **0:45.52**: the sub borrows that same gesture. The 369 ms pair remains in the event spacing.
- **1:40.33**: the arrangement withdraws to the floor, leaving a long quiet stretch.
- **2:21.64**: the remembered gesture returns with a damaged edge. It later softens before the next retreat.

These are logged entrances and transitions, not listening judgments. [Full event log](build/listen/unattended.wav.events.csv).

**The moved-tap comparison**

A is 0:00–0:22. There is one second of silence; B begins at 0:23. Both start with the same state and seed. The inputs are at **1.800, 2.200, 3.100 seconds** in A and **1.800, 2.200, 3.200** in B. They cross the transport bar at 1.967 seconds. Only the third input moves, by 100 ms.

The first answer begins at **13.791 seconds** in A and **13.941** in B's own timeline (**36.941** in the combined file). The phrase rotates into its changed gap, so that syllable moves 150 ms in absolute time: 50 ms from the changed rotation and 100 ms from its preserved lateness. The original 400 ms pair stays intact. The second answer pinches that input syllable at **17.726** in A and **40.876** in the combined B. The kick stems remain bit-identical in the controlled regression; their event times and RMS agree in the recorded comparison.

**Hands and controls**

The solo/edit rehearsal solos the kick from 0:05 to 0:24, across the first answer and subsequent arrangement changes. Pitch and click change while all **38 scheduled kicks** in that interval survive. Solo is then released. The creature is muted from 0:25 to 0:55, spanning a new capture and its known replies: **zero creature triggers, eighteen wooden triggers**. The creature stem is exactly silent throughout this rehearsal because its earlier replies occurred under kick solo. This take is intentionally a test of absence.

Engine checks cover a longer kick solo across 110 bars, retained manual edits, a kept groove surviving another capture, and the rubber syllable remaining bit-identical after global FRICTION changes. Mutes win over edit audition, including the creature's room tail. DRIFT zero holds the stage; an upward nudge from 50 to 55 during a long bare-floor stage cues a new destination within four bars.

All forty controls were rendered at **0, 45, 50, 55 and 100**. All remained finite; the largest peak was **−6.40 dBFS**. Separate matched one-minute renders compared the four macros in a normal mix with the creature available for editing. Every adjacent middle setting changes the waveform. WEIGHT's end-to-end RMS span is **2.71 dB**; POCKET and FRICTION change timing/material with under 0.1 dB of overall RMS variation. DRIFT's unattended speed is bar-quantized: nearby settings can share early bars before their schedules diverge. Its upward gesture additionally cues the next phrase. [Measurement data](build/listen/main-knobs.json).

The sub-envelope continuity check measured a maximum sample step of **0.0054**, down from 0.157 before continuous retriggering and a short duck attack were added. Tiny muted envelopes now reach exact zero instead of remaining subnormal. This is measured DSP behavior; the middle turns have not been judged by ear.

**Build and verification**

`make -C fetch test fw preview listen` passed. The core ran under AddressSanitizer and UndefinedBehaviorSanitizer. Block sizes 1 and 257 produce identical audio. The FM-1 host script verified transport, capture, all three kick pages, solo, mute and BONES. The actual wasm/AudioWorklet passed at both 44.1 and 48 kHz, including a dry key response within a 35 ms observation window, master silence and pause.

The final player was exercised in headless Chromium: quick keyboard taps were captured while a knob had focus, KEEP and BONES shortcuts remained usable after turning a knob, the three edit pages were visited, the gesture log was downloaded and replayed through the native host, all three listening files decoded to the expected durations, no page errors occurred, and the 390 px mobile layout had no horizontal overflow. The minimum preview key hold delays only key release, so a quick click cannot disappear between panel scans.

The device build passed its register-access, single-precision/no-soft-double, RAM and linker checks. Image **108,140 bytes**; main RAM **29,848 / 98,304 bytes**; pool **246,536 / 344,064 bytes**; RAM code **3,408 / 32,768 bytes**. The core has no libm, allocation or I/O dependency; its compiler-generated memory copies use the platform runtime. [Complete build/check/render log](build/final-package.log).

TIME MACHINE, Wiggle and Underpass's existing wasm emulator checks also passed. Their source and the pinned base remain untouched; the user's pre-existing untracked files remain in place. CHITIN was not present in the checkout or the local experiment filenames searched, so this is a new rubber synthesis voice.

**Not verified**

The recordings are **unheard by the builder**. No physical FM-1 was attached, so actual device CPU load, DAC/speaker behavior, touch latency, and whether the kick/sub hold attention for three minutes remain listening/hardware checks. The JieLi toolchain was available and the firmware package was built; no `fm1-live` executable was installed for an additional compiled-package CPU simulation. Four groove memories and patches are RAM-only. The development identity and localhost screen-reader vocabulary are not release metadata. Nothing was flashed or published.

Reproduce the sample-timed reels with `make -C fetch listen`; [renders.json](build/listen/renders.json) records every event. Run `python3 fetch/measure_knobs.py` for the matched macro measurements. The player bundle is [fetch-play.zip](build/fetch-play.zip). Source and credits are in [README.md](README.md).
