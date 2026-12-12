# Underpass 04 · Same Room

[Switch on](https://float-box.tail2a183e.ts.net:7331/underpass/?room=1) · [The 192-bar walk](https://float-box.tail2a183e.ts.net:7331/underpass/journey.mp3) · [Seven scores in 80 seconds](https://float-box.tail2a183e.ts.net:7331/underpass/tour.mp3) · [White ink](https://float-box.tail2a183e.ts.net:7331/underpass/marks.mp3) (private preview)

![Orbit, waves and matrix in the FM-1 host simulator](guide/same-room.png)

Turn PRESETS one notch left from startup, or tap HOME three times. This is a fourth side, not a rewrite of the first three. Its seven scores all play the same kit through the same returns. Changing scores doesn't restart the clock, clear the delay, reset your trims or erase your notes. HOME leaves the side. The older sides have their own clocks and still use a short seam between engines.

## First experiment

1. Pick SPOKES. In the browser use the buttons below the panel, or use black keys 5–11 on the FM-1 to jump directly to any score. PRESETS also walks them. A manual selection takes over the itinerary (HAND). The kick adopts the new rule on the next sixteenth; the other voices hand over across a bar.
2. Tap white keys 4, 10 and 15. Press EDIT. Turn the third knob two clicks right, then the fourth two clicks right. Step 15 is now a triplet on alternate bars. Your white notes reserve those reed slots even when the condition or probability skips. OCT moves the cursor without changing the note.
3. Jump to RAIN, then RELAY. Hold FX for a beat or two. The kick drops and the send rises, but the tape keeps moving. Turn ALGORITHM to change the picture only. In the matrix the white dots are pitched vertically and split for rolls.
4. SAVE keeps settings, groove, locks and notes in RAM. REC recalls them into the current clock, not a recording or a rewind. Press ARP to rejoin the journey. SEQ holds its progression and the control signals while the rhythms and odds continue.

## The unattended take

126 BPM. Each row is a destination. Level, light and space move on smooth curves over 4–8 bars. The send also rises over the last four bars of a phrase and falls over two. The lead-in to each automatic score blends candidates from the old and new patterns over three bars. The order and key plan are composed; individual answers are not.

| Time | Bar | What to listen for |
| --- | ---: | --- |
| 0:00 | 1 | ARCH. Quarter pulse, bass in the gaps. A few dark chord strokes. |
| 0:30 | 17 | SPOKES. Bass, wood and reed turn in 7, 11 and 13 against 16. |
| 1:31 | 49 | RAIN. Shorter, higher notes step through the bar in threes. |
| 2:17 | 73 | FREIGHT. A denser low line slides between strikes. |
| 3:03 | 97 | HOLLOW. Kick fades away, strings move from C to F. |
| 3:33 | 113 | RELAY. Kick returns. A bass note can wake the wood two steps later; the wood can wake the reed after three more. |
| 4:34 | 145 | DAWN. The harmony comes home. Wider sustained intervals. |
| 5:35 | 177 | ARCH returns with less under it. The next lap swaps SPOKES and RELAY. |

## The rig

SELECT scrolls eight pages. The [browser guide](listening.html) describes every knob. First four black keys mute kick, bass, wood and reed. Strings are a separate bed: use BOWS on FIELD. The last three controls on LOCKS independently freeze key changes, register/pitch motion and CV. The first chooses AUTO or HAND. The score never writes into the user's mix values.

- **Clock:** 5,250 samples per sixteenth. One set of oscillators, a 7,875-cell half-rate stereo dotted-eighth delay, and four diffusion lines. Kick and bass at 44.1 kHz; upper voices and room at 22.05 kHz. No samples from reference tracks.
- **Notes:** each lane combines composed masks or distributed hits with rotation and probability. RINGS overrides length, hit count and offset per lane, independent of the current score. A separate 16-cell performance layer stores pitch, odds, repeat count and condition. The last reed answer in a phrase can borrow a scale offset from the eight-bit shift register; the player's notes never do.
- **Movement:** two signed patch cords. Try BITS → HEAT at 85 and LINK → SEND at 90 over three bars. LINK modulates a sine's amplitude with the other wire. A sees B one tick late, so routing both ways is bounded. Sample-and-hold measures beats, sine measures bars, 50 depth is neutral. Decisions and surface noise use separate random streams.
- **Lineage:** the [floatty preset rig](https://github.com/float-ritual-stack/floatty/blob/e92c485/apps/render-reference/src/specs/preset-rig.ts) separates clock, rhythm recipes and sends. Evan's `Ambisonic Sequencer.html` suggested delayed, probabilistic edges. RELAY uses a bounded stereo adaptation with one pending answer per slot and two generations, not an ambisonic decoder. [DE9 Loop Toy](https://github.com/ep0ch-artifacts/de9-loop-toy/tree/7ef0546) suggested keeping hand-placed notes visually separate from generated colour. [Earlier sketches and listening context](../SATURDAY.md).

## Reproduction

Run `make setup` at the repository root on a fresh machine, then from `underpass/`:

```sh
make test fw preview
make room-bench FM1_LIVE=/path/to/fm1-live
build/listen journey 1920 >/dev/null   # ten laps, about 61 minutes
```

`room_score.h` makes decisions; `room_sound.h` renders; `room_ui.h` and `room_art.h` handle performance and display. `listen.c` also tests mask counts, drum and delay phase, mutes, trigger conditions, triplets, lock independence and extreme settings. The browser strip sends ordinary panel events to the same WASM build. `room-bench` exercises the compiled package, not the physical FM-1. No hardware flash or subjective listening test yet.
