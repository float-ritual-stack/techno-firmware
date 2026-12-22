# FETCH

Build **FETCH 01 / a252a99d**. A separate FM-1 instrument: one clock, a dry kick, a delayed sub swell, wooden marks, and a rubber animal that remembers their spacing. Original synthesis; no reference recordings are embedded.

The local player is at **http://127.0.0.1:8791/play/**; the persistent private Tailscale player is [here](https://float-box.tail2a183e.ts.net:7333/play/). Its display, controls and audio run the compiled FM-1 app. It requires a browser with AudioWorklet support and a click on PLAY. Tailscale Serve serves `fetch/build/` directly over HTTPS. Nothing has been flashed by the builder.

**Install on your FM-1**

Open the [private USB installer](https://float-box.tail2a183e.ts.net:7333/install/) in Chrome or Edge on the computer connected to the FM-1, with Tailscale connected. Leave the FM-1 powered on normally and connect it with a USB data cable. Back up any saves using the current firmware's tools before switching. Press Install, read and confirm the dialog, allow MIDI/SysEx access, and leave the cable connected until Done and the FM-1 restarts. Then press its PLAY button. Close other MIDI apps or installer tabs if it cannot find the device.

The page uses the pinned fm1-base installer and the unchanged **FETCH 01 / a252a99d** package. It includes a stock-firmware return section and crash-report reader. Its package validation and confirmation/cancel flow have been checked in Chromium; installation on physical hardware is still unverified. `python3 fetch/installer.py` regenerates the page after checking the package against `build/manifest.json`; it does not access USB or install anything.

**The first minute**

1. Press PLAY and leave the knobs alone for four bars, about eight seconds. The kick's energy peaks at 10–20 ms; the sub's first swell peaks at 210–220 ms. Try BONES if you want to stay here indefinitely.
2. With BONES off, press Z three times: now, 400 ms later, then another 900 ms later. Or use the large TOK button. All white hardware keys work. The first tap starts a 1.967-second capture window, even across a transport bar. There is no grid snapping. Each input sounds immediately at the next input/audio opportunity.
3. Stop tapping. Your wood repeats clean for several bars. At the default drift, the first answer arrives about 12–14 seconds after your first tap. The next answer pinches the last input syllable, then leaves space. Both answers preserve the circular distances between your original marks; the reply's rotation starts in a gap.
4. Tap the answer back, or press KEEP while it interests you. KEEP locks the last audible wood/creature phrase, including the machine's material change. LET GO releases that cut; THROW BACK retires it for eight evolution steps and changes its material offstage. A return first lends its accents to the sub, then becomes filtered percussion/echo. Keep listening through the empty stretch.
5. Select KICK, press EDIT, and press EDIT again for pages 2 and 3. SOLO keeps it audible through all changes. HANDS returns to the four macros without clearing solo. MUTE always owns silence, including the creature's echo. Tap MUTE again to release it.

The default unattended entrance is later than your first gesture: the machine proposes its own three marks after eight bars. It repeatedly returns to kick/sub alone. Its longer material cycle takes several minutes; no transport restart, compulsory breakdown or tempo jump occurs.

| Browser gesture | FM-1 control | Meaning |
| --- | --- | --- |
| PLAY / Space | PLAY | Start/pause the same clock |
| Z, X, C / TOK | Any white key | Dry monitoring and one-bar capture |
| KEEP / K | SAVE | Pin the last audible phrase |
| LET GO / L | REC | Release that phrase, retaining its patch |
| THROW BACK / T | SEQ | Retire and change material offstage |
| BONES / B | FX | Fade to kick/sub; again restores other parts |
| Sound selector | SELECT or ALGO | Choose kick, sub, wood, creature |
| EDIT | EDIT | Cycle the selected voice's pages |
| HANDS | HOME | Return to macros |
| SOLO | ENV | Solo selected voice; press again to release |
| MUTE | LFO | Persistent selected-voice mute |
| — | First four black keys | Toggle individual voice mutes |
| OLDER CUT | ARP or PRESETS | Recall an earlier cut on the running clock |

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| HANDS | WEIGHT | POCKET | FRICTION | DRIFT |
| Kick 1/3 | TUNE | BODY | CLICK | LEVEL |
| Kick 2/3 | DROP | FALL | DRIVE | BEND |
| Kick 3/3 | ATTACK | TICK HZ | DAMP | TICK TAIL |
| Sub 1/2 | TUNE | TAIL | SWELL | LEVEL |
| Sub 2/2 | LEAN | DRIVE | HUM | DUCK |
| Wood 1/2 | TUNE | TAIL | HOLLOW | LEVEL |
| Wood 2/2 | KNOCK | DAMP | ACCENT | EDGE |
| Creature 1/2 | TUNE | TAIL | RUBBER | LEVEL |
| Creature 2/2 | RATIO | FOG | DECAY | PURR |

POCKET moves the bass and answer while retaining the original wooden timing as a reference. FRICTION changes the replying gesture; live wood stays clean. DRIFT zero holds the arrangement's stage while the clock and current loops continue. An upward nudge schedules a change by the next four-bar boundary, including in the middle of its range. Its unattended pace changes on whole bars. The screen shows the destination and remaining bars. The three groove rows show the kick, your stored times and the answer's actual shifted times; the kick editor draws the pitch function used by the oscillator.

Four cuts, at most sixteen taps each, live in RAM. A kept older cut continues while you capture a new one. When all four are kept, taps still monitor, but a new recording needs a cut released. OLDER CUT walks existing memories. Reload/power-off clears the collection and edits. KEEP does not write flash. The room is shared between creature cuts; their dry patches and sends can be locked, while their tails overlap.

**Build and replay**

From the repository root, using the existing pinned toolchains:

```sh
make -C fetch test fw preview listen
python3 -m http.server 8791 --bind 127.0.0.1 --directory fetch/build
```

On a fresh clone, run the root `make setup` first. The pinned base is `c191340ae6b302e0eb8bd5645d76b09b946ba83e`. `stamp.py` puts a content ID on the engine, screen, preview and render report. Rebuilding changed source changes that ID.

| Artifact | Path relative to the repository |
| --- | --- |
| Firmware package | `fetch/build/fetch.fwsc` |
| Native simulator | `fetch/build/host/fetch_host` |
| Standard FM-1 emulator | `fetch/build/emu/index.html` |
| FETCH player | `fetch/build/play/index.html` |
| WAVs and event logs | `fetch/build/listen/` |
| Browser MP3s | `fetch/build/play/audio/` |
| Portable player bundle | `fetch/build/fetch-play.zip` |

`listening.py` contains all listening gestures. `build/listen/renders.json` records exact commands and measurements; each WAV has a sample-timed `.events.csv`. `render.c` accepts `tap=seconds:velocity`, `set=seconds:parameter:value` and `cmd=seconds:command:value`. Parameter/command enums are in `core.h`.

DOWNLOAD GESTURE LOG records the browser panel inputs. Rehearse them through the native app with:

```sh
python3 fetch/replay.py /path/to/fetch-gestures.json --run
```

The host reproduces panel events at millisecond resolution, including its input polling; simultaneous input edges may spread by a few milliseconds. The A/B listening comparison instead uses exact sample-timed engine events.

**Implementation and limits**

`core.c` is the sound engine for desktop, wasm and device. `app.c` publishes volatile parameter wants and bounded commands; only the audio callback owns DSP state. The UI reads a sequenced snapshot. The callback has no heap allocation, screen work or I/O. Delay buffers occupy the platform pool; feedback is filtered and bounded, the low end never enters the echo, and inaudible states are flushed to zero. Human parameters and phrase-local locks remain separate from arrangement levels/material changes.

The bar is 86,754 samples at 44.1 kHz: 122.000138 BPM, under 1 ms from exact 122 over ten minutes. Hardware input latency and CPU load are unmeasured. The firmware package is a development build with a private identity; it has not been flashed. The device screen-reader vocabulary URL is a localhost development placeholder.

See [REPORT.md](REPORT.md) for the listening timestamps and validation. The recordings are **unheard by the builder**; numerical checks do not establish whether the balloon is horrible enough.

MPL-2.0, under the repository's [LICENSE](../LICENSE). Credits: fm1-base and fastmath by Charles Vestal; felucca-bsp by Leo Kuroshita / Hügelton Instruments; the TIME MACHINE render/replay pattern, Wiggle's pressings, and Underpass / Same Room's continuous transitions. The base and those instruments remain unchanged.
