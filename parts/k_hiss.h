/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_hiss.h - one small hit of something airy: noise, thin metal, grit or a drop, in a band of its own. A hat, or what sits where a
 * hat would. It is made to be heard through a room (k_tile.h), so it gives its sound once, in the middle; the caller places it.
 * All its values are taken when it is struck: a dial is heard from the next hit on. */
#ifndef K_HISS_H
#define K_HISS_H
#include "k_voice.h"

typedef struct {
    float tone;                          /* HZ, where its band sits */
    float length, soft;                  /* MS: down 60 dB in; the front edge takes */
    float fall;                          /* -1..1: its band falls (a breath out) or rises (a drop of water) while it sounds */
    float narrow, metal, grit, ping;     /* 0..1 */
} kh_vals;

typedef struct {
    uint32_t nz, p[4], inc[4], ph;
    float e, d, at, up, w, wd, tone, fall, metal, thin, grain, tl, lev, ping, q, lp;
    p_svf_k k;
    p_svf f;
} kh_hiss;

static inline void kh_strike(kh_hiss *h, const kh_vals *v, float vel)
{
    static const float R[4] = { 0.2131f, 0.3173f, 0.4337f, 0.5669f };
    float q = 0.55f + 11.0f * v->narrow * v->narrow * v->narrow + 1.5f * v->narrow, rare = p_exp2(-9.0f * v->grit);
    int i;
    h->tone = p_clamp(v->tone, 120.0f, 12000.0f);
    h->fall = v->fall;
    h->e = vel;
    h->d = k_fall60(v->length);
    h->at = 0.0f;
    h->up = 1.0f - p_fall(0.00045f * v->soft + 0.00004f);
    h->w = 1.0f;
    h->wd = k_fall60(2.2f * v->length);
    h->metal = v->metal;
    h->thin = rare;
    h->grain = p_exp2(3.4f * v->grit);
    h->ping = v->ping;
    h->q = q;
    /* a narrow band as loud as a wide one, a slow front made up for; few grains nearly as loud as many (grain) */
    h->lev = p_sqrt(q) * p_sqrt(3000.0f / (h->tone + 300.0f)) * p_sqrt(1.0f + 5.0f * v->soft / (v->length + 5.0f));
    for (i = 0; i < 4; i++)
        h->inc[i] = p_hz(h->tone * R[i]);
}

/* adds n <= K_TICK samples to out; 0 when it has rung out */
static inline int kh_run(kh_hiss *h, float *out, uint32_t n)
{
    uint32_t i, inc, gate = h->thin >= 1.0f ? 0xFFFFFFFFu : (uint32_t)(h->thin * 4294967040.0f);
    float hz, y, x, m = h->metal, pg = 0.8f * h->ping, ng = h->lev * (1.0f - 0.85f * h->ping);
    if (h->e < 1e-5f)
        return 0;
    hz = h->tone * p_exp2(h->fall * 2.0f * (h->w - 0.6f));
    p_svf_set(&h->k, p_clamp(hz, 80.0f, 14000.0f), h->q);
    h->tl = p_op_coef(p_clamp(2.2f * hz, 200.0f, 17000.0f));
    inc = p_hz(0.5f * hz);
    for (i = 0; i < n; i++) {
        uint32_t *p = h->p;
        x = p_noise(&h->nz);
        x = h->nz * 2654435761u > gate ? 0.0f : x * h->grain;
        if (m > 0.0f) {                  /* two rings of two squares each: thin and out of tune, and dusty by itself */
            p[0] += h->inc[0]; p[1] += h->inc[1]; p[2] += h->inc[2]; p[3] += h->inc[3];
            y = ((p[0] ^ p[3]) >> 31 ? 0.15f : -0.15f) + ((p[1] ^ p[2]) >> 31 ? 0.15f : -0.15f);
            x += m * (y - x);
        }
        y = p_svf_run(&h->f, &h->k, x).bp;
        h->lp = p_tidy(h->lp + h->tl * (y - h->lp));
        h->ph += inc;
        h->at += h->up * (1.0f - h->at);
        out[i] += (ng * h->lp + pg * p_sin(h->ph)) * h->e * h->at;
        h->e *= h->d;
        h->w *= h->wd;
    }
    if (h->e < 1e-5f)
        h->e = 0.0f;
    return 1;
}
#endif
