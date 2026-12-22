/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_kick.h - the first engine's kick (kick_trigger and its lines in the audio loop): a sine that falls from f0 to
 * f1, a fast pitch fall (the knock), an amplitude fall (the body), two milliseconds of noise on the front (the click),
 * driven into the soft clip. p_kick_lowblow is LOW BLOW's kick: vibes.h's row (kick TUNE 20, ENV 10, TONE 40, its kind
 * and SOUND four as built) put through kick_trigger's formulas with the tension at 0: 196 Hz falling to 38 Hz, just under
 * a 41 Hz sub on E1. The body's length there also followed the arc's energy (69..103 ms); this takes 80 ms.
 * Rewritten out of tm_engine; not compared sample for sample with the archive. */
#ifndef P_KICK_H
#define P_KICK_H
#include "p_math.h"
#include "p_rng.h"

typedef struct {
    uint32_t ph, nz;
    float amp, ad, pe, pd, att, f0, f1, drive, click, cd;
} p_kick;

/* strike it. vel 0..1; top and bottom in Hz; knock_s: the pitch's fall to 1/e; body_s: the amplitude's; drive: 1 clean
 * .. 4 hard; click: 0 none .. 1 as built */
static inline void p_kick_strike(p_kick *k, float vel, float top, float bottom, float knock_s, float body_s,
                                 float drive, float click)
{
    k->ph = 0;
    k->amp = vel;
    k->pe = 1.0f;
    k->att = 0.0f;
    k->f0 = top;
    k->f1 = bottom;
    k->pd = p_fall(knock_s);
    k->ad = p_fall(body_s);
    k->drive = drive;
    k->click = vel * click;
    k->cd = 0.985f;                      /* the click's fall: some 1.5 ms */
}

static inline void p_kick_lowblow(p_kick *k, float vel)
{
    p_kick_strike(k, vel, 196.4f, 38.18f, 0.013f, 0.080f, 2.06f, 1.0f);
}

/* one sample, about -1 .. 1 (the soft clip's range) */
static inline float p_kick_run(p_kick *k)
{
    float y;
    k->pe *= k->pd;
    k->amp *= k->ad;
    if (k->amp < 1e-6f)                  /* no denormals through a long tail */
        k->amp = k->pe = 0.0f;
    if (k->att < 1.0f)
        k->att += 1.0f / 48.0f;          /* a one-millisecond rise: no click from the sine's start */
    k->ph += p_hz(k->f1 + (k->f0 - k->f1) * k->pe);
    y = k->drive * k->amp * k->att * p_sin(k->ph);
    if (k->click > 1e-3f) {
        y += 0.9f * k->click * p_noise(&k->nz);
        k->click *= k->cd;
    }
    return p_soft(y);
}

#endif
