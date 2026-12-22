/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the knobs as built, in one place and in the device's hundredths (what a knob shows, what is saved).
 * The core takes (float)x * 0.01f, as app.c sends a knob, so the engine alone (the renderer, the checks) starts exactly
 * where the device does after a factory reset. There were two tables, and they had drifted (the unz, the echo's time,
 * the modulators' TARGET, SHAPE and KIND). The order is tm_core.h's TM_P_*; a new knob gets its line here, at the end. */
#ifndef TM_DEFAULTS_H
#define TM_DEFAULTS_H
#include "tm_core.h"

static const uint8_t TM_PAR0[TM_P_VOICE] = {
    50, 50, 50, 50,                      /* depth, heat, spin, tend */
    50, 50, 50, 50,                      /* walk, mutate, symmetry, decay */
    50, 50, 50, 50,                      /* rates, amount */
    50, 50, 30, 50,                      /* density, arc (25 minutes), swing, drops */
    50, 50, 50, 50,                      /* reverb, delay, return, filter (the middle: open) */
    70, 50, 50, 86,                      /* roll, pluck, rumble, unz */
    40, 50, 60, 50,                      /* tempo (132), drive, stab, clap */
    30, 35, 30, 25,                      /* siren, clang, wind, doom (2026-12-14: lower, they muddied the mix) */
    50, 50, 50, 50,                      /* hits: as the machine decides */
    0, 15, 10, 0,                        /* ratchets: a few on the hats and the stab */
};
/* a voice: tune, env, tone, level; its modulator's rate, no depth, on TONE, a sine; the first kind */
static const uint8_t TM_VP0[TM_VP_N] = { 50, 50, 50, 50, 50, 0, 35, 16, 12 };
#define TM_TICK_TARGET0 50               /* the tick's modulator can only reach its level */
#define TM_CHORD_KIND0 6                 /* MATTER: GHOST, the dub ghost (the middle of the first of its eight places) */
/* sends: the chord, the bleep and the tick already go into the echo, and all but kick and sub into the cavern */
static const uint8_t TM_X0[TM_NPARAM - TM_P_X] = {
    0, 0, 0, 50, 50, 0, 50,
    0, 0, 50, 50, 50, 50, 50,
    87, 50, 0, 50,                       /* echo time 3/16, tone, duck, wet */
    0, 50, 50, 80,                       /* arp off; 8ths, five notes, four in five */
    0, 0,                                /* four on the floor; the bass as the machine rolls it */
    50,                                  /* a temper: the first fit after some seven minutes */
    50, 50, 50, 50,                      /* kick: click, snap, drop, fall as the kinds have them */
    50, 0, 50, 50,                       /* sub: glide, no drive, body, it gets out of the kick's way */
    50, 50, 50, 0,                       /* pad: a second and a bit in, two and a bit out, its drift, low-pass */
    40, 60, 35, 45,                      /* MATTER: its four, a little under or over the middle, good for every kind (GHOST: some
                                            harmonics, repeats that last, a little smear, half dark) */
    50, 50, 50, 0,                       /* bleep: res, grit, sweep, no noise */
    0, 50, 50, 50,                       /* hats: no grit, width, open, air */
    50, 50, 50, 50,                      /* tick: ratio, index, pan, chirp */
    0, 0, 50, 50,                        /* no scrunch, no juice; the squelch shuts in a tenth; the middle and the sub */
    50,                                  /* gravity: no tilt (DEPTH, HEAT and SPIN are at their middles too) */
    0,                                   /* patience: none (LOW BLOW sets it) */
};

/* knob p as built, 0..100 */
static inline uint8_t tm_par0(int p)
{
    if (p < TM_P_VOICE)
        return TM_PAR0[p];
    if (p == TM_PV(TM_V_TICK, TM_VP_TARGET))
        return TM_TICK_TARGET0;
    if (p == TM_PV(TM_V_CHORD, TM_VP_KIND))
        return TM_CHORD_KIND0;
    return p < TM_P_X ? TM_VP0[(p - TM_P_VOICE) % TM_VP_N] : TM_X0[p - TM_P_X];
}

#endif
