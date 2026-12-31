# Real drums for METAL's place

lf1m, 2026-12-31: METAL isn't where hats go (dust does that better); what they keep hearing there is "snare / congo /
toms / percs", something that holds the beat and can "add some energy back". They also asked if it is the presets, or
too easy to land on "a sound that ends up ... not being a sound".

lf1m, the same day, on the clips: the clap (5) and the thrown dials (6) "are a bit meh, the rest are pretty good". So
KNOCK, LOW TOM, OLD SKIN and DULL SNARE are on TENEMENT's and HANDS' phone pages, behind the pipes in METAL's presets
(`K_DRUMS`, with `TN_ROOMY` in `core.h`). The FM-1 has none: too little RAM left. DIRTY CLAP waits behind `K_CLAP`.
In clip 6 the part they named, 10 to 15 s, is the pipe with its dials thrown; the snare comes in at 15.7 s.

Measured, not heard by Claude. The five drums, their names and their dials are Claude's choices.

- `parts/k_drum.h`: the voice. Its cuts (KNOCK, LOW TOM, OLD SKIN, DULL SNARE; DIRTY CLAP with `-DK_CLAP`) are at the end of
  `parts/k_cuts.h`, three one-bar patterns at the end of `parts/k_phrase.h`.
- `sweep.c`: every dial at seven places, then all of them thrown 60 times. A hit is lost when it is more than 9 dB
  quieter or louder than written, when half a beat later it has fallen less than 12 dB, or when over half of it has
  become high hiss that wasn't there as written.
- `clips.sh OUTDIR`: the before and after clips. `look.py`: spectrum and decay of each drum. `fit.py`: the numbers in
  `jobs.h`, how each one sits beside the other sounds.

| All eight dials thrown | hit lost |
| --- | --- |
| the pipes and LOCKER | 90 to 95% |
| BUZZ | 76% |
| CRUSHED | 60% |
| the five drums | 0 to 5% |

As written, dry, half a beat after its hit: MAIN PIPE is 5.5 dB down, SPRINKLER 5.8, BIG DUCT 3.2, LOCKER 12.7. A ringing
pipe leaves no gap for a beat. Three of METAL's seven patterns (KNOCK 14, SIX, THIRTEEN) also slide against the bar on
purpose.

Build:

    F="-O3 -march=native -std=c99 -D_GNU_SOURCE -Iparts -Isketches/common -Isketches/tenement -DTN_ROOMY -DK_CLAP"
    gcc $F sketches/tenement/core.c studies/drums/sweep.c -lm -o build/drum-sweep
    gcc $F sketches/tenement/core.c studies/drums/clip.c -lm -o build/drum-clip
