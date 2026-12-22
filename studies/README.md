# Studies: the sound lab

A study is one voice, made and measured alone before it goes into a sketch. The brief is Evan's of 2026-12-14
(`sketches/README.md`, rule 11): dark and recessive by default, the darkness made inside the sound, never a low-pass
over a bright synth. The lab measures; nobody here can hear anything, and passing numbers are not a verdict.

Published at `site/sketch/studies/` (https://bbs.floatbbs.net/tm/sketch/studies/). `studies/sine/` is the calibration
study: it proves the whole path and its numbers have known answers.

## A study

`studies/NAME/NAME.h` is self-contained (it may include `parts/*.h`), so a sketch can include it unchanged. Every
name carries the study's prefix (`sine_`, `SINE_`), so two studies can share one sketch.

| Name | What |
| --- | --- |
| `NAME_t` | the whole state, one struct |
| `NAME_init(s, seed, mem)` | sets every field (the lab fills the struct with junk first); `mem` is zeroed by the caller; 44.1 kHz |
| `NAME_init_sr(s, seed, mem, sr)` | the same at any rate; only with `NAME_HAS_2X 1` (then the lab renders at 88.2 kHz for aliasing) |
| `NAME_set(s, p, v)` | param `p` (0 .. `NAME_NP`-1, at most six) to `v` in 0..1; the study smooths it |
| `NAME_trigger(s, vel)` | strike it; only with `NAME_HAS_TRIGGER 1` |
| `NAME_dry(s, on)` | on: the excitation before its space or saturation; only with `NAME_HAS_DRY 1` |
| `NAME_render(s, lr, n)` | ADDS `n` stereo frames, interleaved |
| `NAME_NP`, `NAME_PNAME[]`, `NAME_PDEF[]`, `NAME_PDOES[]` | how many params, their names (lower case), defaults, and what each does in a few words |
| `NAME_MEM(sr)` | floats of big memory it needs at rate `sr` (the pool on the device) |
| `NAME_TITLE`, `NAME_WHAT`, `NAME_HOW` | the page's heading and its two lines: what it is, how it is made |
| `NAME_TOP_HZ` | above this the design makes nothing on purpose: the lab's empty band for aliasing |
| `NAME_OPS`, `NAME_OPS_HOW` | multiply-adds a sample, counted by hand, and the count's breakdown |
| `NAME_HAS_TRIGGER`, `NAME_HAS_DRY`, `NAME_HAS_2X` | 0 or 1 (left undefined: 0) |

The rules are a sketch core's: plain C, single-precision floats, no `double`, libm, libc or malloc; anything slow counted
in samples (a control tick every N samples, not every call), so any block size gives the same audio; zero with
volatile stores, never a plain loop; big buffers from `mem`. The rate is the study's own (`s->sr`): `parts/` helpers
that read `P_SR` (`p_hz`, `p_fall`, `p_op_coef`, `p_zdf_g`) are 44.1 kHz only, so a study that wants the 2x aliasing
render (`NAME_HAS_2X`) computes those from `s->sr` itself. Without it, aliasing is read from the empty band alone.

## study.txt

```
context pattern 122 x...x...x..ox...   # alone | pattern BPM STEPS | kick BPM [STEPS] [DB]   (x full, o 0.6, w 0.3, . rest; 16ths)
sustained 60                           # the sustained example at the defaults, in context
sweep 30                               # each param 0 -> 1 over 30 s, the rest at their defaults (or: sweep 30 drive tone)
dry 20                                 # dry against processed, level-matched
set 20 warm drive=0.6 tone=0.25        # a member of the level-matched set (the defaults are always one of them)
oversample 20                          # 20 s for the aliasing estimate, at the defaults and every param at 1 (and at 88.2 kHz with NAME_HAS_2X)
stability 600                          # the long render, at the defaults and with every param at 1
```

`kick` puts LOW BLOW's dry kick (`parts/p_kick.h`) under the study at -18 dB on every beat; it is in the WAVs and never
in the numbers. `alone` with a trigger strikes once at the start.

## Commands

```
make study S=NAME             build the lab for NAME, render everything study.txt asks into out/studies/NAME/ (ST_STAB=SECS: a shorter stability render)
make study-check S=NAME       the instrument's selftest; the study compiled as for the device (warnings as errors, nm -u empty, largest
                              frame under 1024 B); determinism at blocks 1, 64, 256, random and from a junk-filled struct; no NaN and peak
                              under full scale at every param's ends, all at 0, all at 1, and at 88.2 kHz; the check again under ASan/UBSan
make preview-studies          every study whose sources changed rendered again, then site/sketch/studies/ and its link on site/sketch/
```

`studies/lab.c` is the renderer and the instrument (built per study with `-DSTUDY=name -DSTUDYU=NAME`), `studies/obj.c`
the device-style compile, `studies/studies.mk` the targets, `studies/publish.sh` the page. A `make preview-sketch` rewrites
`site/sketch/index.html` and drops the studies link; the next `make preview-studies` puts it back.

## What is measured, and how

All of it on the study's own output (the stem), from `out/studies/NAME/report.txt` and `measure.tsv`:

- **Level:** sample peak, rms ((L²+R²)/2), crest, DC per channel; **loudness** by ITU-R BS.1770-4 (K-weighted, 400 ms
  blocks at 75% overlap, gated at -70 LUFS and -10 LU).
- **Level matching:** every file of a comparison (dry/processed, the set) scaled to one integrated loudness: -18 LUFS,
  or lower until the set's highest peak sits at -1 dBFS. Each file's gain is printed. Sweeps are not matched. This is
  BS.1770 (K-weighted 400 ms blocks, gated) in place of plain rms in 400 ms windows: its high-pass takes some 5 dB off a
  41 Hz tone and under 2 dB off 82 Hz, so in a matched set the member with more sub plays hotter in plain rms. Both
  are in `measure.tsv` (`lufs`, `rms_db`).
- **Spectrum:** 4096-point Hann frames, hop 2048, of the power (|L|²+|R|²)/2, so a side-only sound counts. Ten octave
  bands (31 Hz..16 kHz) against the whole; the share of the power above 2, 4 and 8 kHz; the spectral centroid per frame
  (frames under -70 dBFS skipped): median, 5 and 95%, and by tenth of the file; the side against the mid.
- **Modulation:** the centroid (in octaves) and the level (dB), frame by frame at 21.5 a second: depth is half the
  5..95% spread (the centroid's in semitones), rate the strongest component in 0.02..10 Hz, share the power within two
  bins of it (near 1: a periodic wobble; low: a walk). A pattern shows its own rate here.
- **Stereo:** correlation per octave band, Re(Σ L·R̄) / √(Σ|L|² Σ|R|²): 1 mono, 0 unrelated, -1 opposed.
- **Attack and decay:** one strike alone at the defaults, and dry: the peaks of |L|,|R| in 1 ms frames; attack from the
  first frame over 10% of the peak to the first over 90%; decay from the peak to the last frame over -40 dB. Resolution
  is half a period of the lowest partial (6 ms at 82 Hz).
- **Aliasing:** at the defaults and with every param at 1: the power above `NAME_TOP_HZ` against the whole (the band the
  design leaves empty). With `NAME_HAS_2X`, the same render at 88.2 kHz, decimated by a 255-tap Blackman sinc at 20 kHz:
  FOLDED is the 1x render's power in the bins (10.8 Hz, averaged over the file) where it stands 3 dB or more over the
  2x render's, against its whole. A harmonic both renders have cancels; a component folded into a bin the clean render
  leaves empty does not. Octave bands are compared as well (a band 100 dB under the whole reads "-"). Spectral, so
  noise-excited studies compare too; a design that changes with the rate shows here as well, so read with care.
  Positive control (a throwaway hard clip, no filter): a 2.6 kHz tone read FOLDED -14 dB, a 163 Hz one -45 dB; the
  sine study reads under -130 dB.
- **Stability:** 600 s at the defaults and with every param at 1, struck for the first 80% and then left: peak, rms of
  the first excited minute after the first against the last (growth), the last 10 s (does it come to rest), DC,
  non-finite and subnormal outputs, subnormal floats in the pool at each minute's end (the struct is not scanned: its
  integers read as subnormals), and ns a sample in the first and last minute (a denormal stall shows as a rise).
- **Cost:** host ns a stereo sample inside the study's render calls only (the best of 5 x 20 s at block 256, in its
  context) and its share of real time on this host; multiply-adds a sample counted by hand (`NAME_OPS`), not measured.
  The FM-1 is a different CPU: its cost is unmeasured.
- **The instrument itself:** `lab selftest` (run by `study-check`) reads signals with known answers: a sine's rms,
  crest, loudness, centroid and correlation, an inverted channel, white noise's band shares, a 1 Hz level wobble's
  depth, rate and share, a linear rise and an exponential fall, the decimator's pass and stop bands.
