# Real drums for METAL's place (a draft, behind `K_DRUMS`)

lf1m, 2026-12-31: METAL isn't where hats go (dust does that better); what they keep hearing there is "snare / congo /
toms / percs", something that holds the beat and can "add some energy back". They also asked if it is the presets, or
too easy to land on "a sound that ends up ... not being a sound".

Nothing here is in any page or firmware: without `-DK_DRUMS` the cores compile to the same bytes as before.
Measured, not heard by Claude. The five drums, their names and their dials are Claude's choices.

- `parts/k_drum.h`: the voice. Its cuts (KNOCK, LOW TOM, OLD SKIN, DULL SNARE, DIRTY CLAP) are at the end of
  `parts/k_cuts.h`, three one-bar patterns at the end of `parts/k_phrase.h`.
- `sweep.c`: every dial at seven places, then all of them thrown 60 times. A hit is lost when it is more than 9 dB
  quieter than written, or when half a beat later it has fallen less than 12 dB.
- `clips.sh OUTDIR`: the before and after clips. `look.py`: spectrum and decay of each drum.

| All eight dials thrown | hit lost |
| --- | --- |
| the pipes and LOCKER | 90 to 95% |
| BUZZ | 76% |
| CRUSHED | 60% |
| the five drums | 0 to 3% |

As written, dry, half a beat after its hit: MAIN PIPE is 5.5 dB down, SPRINKLER 5.8, BIG DUCT 3.2, LOCKER 12.7. A ringing
pipe leaves no gap for a beat. Three of METAL's seven patterns (KNOCK 14, SIX, THIRTEEN) also slide against the bar on
purpose.

Before it ships: a device build and its RAM (the voice's state fits in the union it shares, so none is expected), the
engine tests with the flag on, METAL's picture for a drum, and which presets get one.

Build:

    F="-O3 -march=native -std=c99 -D_GNU_SOURCE -Iparts -Isketches/common -Isketches/tenement -DK_DRUMS"
    gcc $F sketches/tenement/core.c studies/drums/sweep.c -lm -o build/drum-sweep
    gcc $F -DTN_ROOMY sketches/tenement/core.c studies/drums/clip.c -lm -o build/drum-clip
