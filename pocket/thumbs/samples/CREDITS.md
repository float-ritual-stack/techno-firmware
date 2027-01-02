# THUMBS' sampled kits: where they come from

Every sound here was cut from one collection, [MckAudio/MckSamplePacks](https://github.com/MckAudio/MckSamplePacks) (commit `5db40e8`), released by
its author under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/): copying, changing and sharing the files themselves is allowed, and no credit is
required. We give it anyway: *drum machine recordings by MckAudio (HenriCSHC), CC0*.

- `808`, `909` and the 606 sounds are their own recordings of a Roland **TR-8**, Roland's digital remake. They are not the 1980s machines.
- The `RD6` sounds come from the same collection. Its readme doesn't describe that folder; the name is that of Behringer's RD-6, a 606 remake.
- `DIRT` and most of `ALL HATS` are the same recordings slowed, driven, darkened or held at a low rate by us. `make.py` has what was done to each,
  and `kits.json` says which recording each file is `from`.
- CC0 covers the recordings. Roland, TR-808, TR-909 and TR-606 are Roland's names: say "808" as a description, never as if Roland had a part in it.

## Looked at and left out

| Pack | Why |
| --- | --- |
| TR-909 set by Jason Baker / Rob Roy (npm `@fluid-music/tr-909`) | Free to copy, but "DO NOT change samples" and not for profit. We trim and darken |
| TR-808 set by Michael Fischer, 1994 | "ABSOLUTELY FREE", with no word on sharing changed copies. Others have put CC0 on it since, not he |
| `oramics/sampled`: TR-909 Detroit and SP | No license given |
| `oramics/sampled`: CR-78, LM-2, MRK-2, TR-505 | Called public domain by the collector, with nothing from the people who made them |
| The RX5 and DR5 folders and the 707 and 727 sounds of MckSamplePacks | CC0 from the recorder, but those machines play back their makers' own recordings |

The 909's hats and cymbals were short recordings in the first 909 too. The ones here are the TR-8's, under the recorder's CC0; of everything in this folder, they are
the nearest to that last row.

## The files

Mono WAV, 16 bits, 44.1 kHz, a 44-byte header, the hit on the first sample, the end faded to nothing, peaks at -1.5 dBFS. `kits.json`: `slot` is where a sound starts out
(`spare` ones have no place), `kind` what it is wherever it sits, `db` is the gain that seats it in the mix under the kick, `root` its pitch in Hz, and sounds with the same `choke` cut each other off.
`python3 -I make.py PACKS_DIR` makes it all again; `--demo OUT.wav` plays one beat through the four kits. Measured, not heard, by Claude.
