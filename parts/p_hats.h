/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_hats.h - the re-voiced hats of 2026-12-14 (hats_coef, hband, hat_play), without GRIT, WIDTH and the kinds'
 * level tables (HATS_GAIN, HL_*): a source (noise, or the 808's six squares heard as their edges) into one band. TUNE is
 * the band's low corner (2.2..11.5 kHz, 5 kHz in the middle), AIR that corner's resonance (soft, peaked, whistling), TONE
 * a Butterworth low-pass over it and a tilt of the fizz above 1.6 times the corner, the whole held near one loudness. In
 * the archive every quarter turn of those three moved the hats (build/checks hatknobs, on that engine, not on this
 * rewrite); nobody has heard either. Not compared sample for sample with the archive. The level is raw: at vel 1 a
 * strike's band can peak over 1 (make parts-check prints it); scale it. Set the coefficients at a control tick. */
#ifndef P_HATS_H
#define P_HATS_H
#include "p_filter.h"
#include "p_rng.h"

typedef struct { p_svf_k hp, lp; float tc, gl, gh, m; } p_hband_k;   /* the band's coefficients */
typedef struct { p_svf hp, lp; float tl; } p_hband;                  /* a band's state */

static inline void p_hband_set(p_hband_k *c, float tune, float tone, float air)
{
    float m = p_exp2(2.4f * (tune - 0.5f)), fc = 5000.0f * m, q = 1.2f * p_exp2(7.0f * (air - 0.5f)), g, w, f, gh, n;
    g = tone > 0.5f ? fc * p_exp2(2.4f * (tone - 0.5f)) : fc;
    w = g > 13000.0f && g > fc ? (fc > 13000.0f ? fc : 13000.0f) : g;   /* the climb stops at 13 kHz */
    p_svf_set(&c->hp, w, q);
    p_svf_set(&c->lp, fc * (tone < 0.5f ? p_exp2(0.1f + 3.4f * tone) : p_exp2(1.8f + 6.0f * (tone - 0.5f))), 0.70710678f);
    f = 8000.0f * m / P_SR;              /* the fizz's split, 1.6 times the corner */
    c->tc = 1.0f - p_exp2(-9.0647f * (f > 0.45f ? 0.45f : f));
    gh = p_exp2(3.0f * (tone - 0.5f));
    n = 0.3f + 0.7f * gh * gh;           /* a band of noise has some 0.3 of its power under the split */
    c->gl = 1.2f / (p_sqrt(n) * p_sqrt(1.0f + 0.35f * q));   /* and the resonance adds some q/3 of the band's power */
    c->gh = gh * c->gl;
    c->m = m;
}

static inline float p_hband_run(p_hband *b, const p_hband_k *c, float x)
{
    x = p_svf_run(&b->hp, &c->hp, x).hp;
    x = p_svf_run(&b->lp, &c->lp, x).lp;
    b->tl = p_tidy(b->tl + c->tc * (x - b->tl));
    return c->gl * b->tl + c->gh * (x - b->tl);
}

/* a strike: noise, or the metal's six squares (heard as their edges), falling to 1/e in len_s */
typedef struct { uint32_t nz, mph[6], minc[6]; float amp, ad, msq; int metal; } p_hat;

static inline void p_hat_strike(p_hat *h, const p_hband_k *c, float vel, float len_s, int metal)
{
    static const float R808[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
    int i;
    float a = vel;
    if (len_s > 0.06f)                   /* the loud end: a hit over 60 ms is struck softer, by the root of its length */
        a *= p_sqrt(0.06f / len_s);
    h->amp = a * (metal ? 1.0f / p_sqrt(c->m) : 1.0f);   /* the metal's edges come as often as TUNE has its squares */
    h->ad = p_fall(len_s);
    h->metal = metal;
    h->msq = -6.0f;
    for (i = 0; i < 6; i++) {
        h->mph[i] = 0;
        h->minc[i] = p_hz(R808[i] * c->m);
    }
}

static inline float p_hat_src(p_hat *h)  /* the source, before the band */
{
    float s;
    int i;
    if (h->amp < 1e-6f)
        return h->amp = 0.0f;
    s = p_noise(&h->nz);
    if (h->metal) {                      /* the squares' edges (their difference), as bright as the noise, over a little noise */
        float sq = 0.0f;
        for (i = 0; i < 6; i++) {
            h->mph[i] += h->minc[i];
            sq += (h->mph[i] & 2147483648u) ? 1.0f : -1.0f;
        }
        s = 0.25f * s + 0.5f * (sq - h->msq);
        h->msq = sq;
    }
    s *= h->amp;
    h->amp *= h->ad;
    return s;
}

#endif
