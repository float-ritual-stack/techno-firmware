/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_drum.h - DRUM: a skin with wires under it. Only where K_DRUMS is, TENEMENT's phone pages: the FM-1 has no room for it.
 * lf1m on the clips, the same day: the clap "a bit meh", "the rest are pretty good". So the clap waits (K_CLAP, k_cuts.h).
 *
 * lf1m, 2026-12-31, of METAL: "brain keeps thinking like snare / congo / toms / percs --- what helps hold the beat", and "just too easy to get a
 * sound that ends up ... not being a sound". So each dial goes only as far as it is still a drum:
 *   the skin never leaves    WIRES takes some of it away and never all of it; no other dial takes any
 *   it is always over        its longest is gone within a beat, and it has no way to ring on: what holds a beat is also the gap after it
 *   it is as loud as it was  what a dial adds is taken off the whole (kv_drum_even)
 * A sine that falls to its note, a second one as a round skin has it (1.59 times as high), a slap; noise in a band, struck one to four times over
 * (hands); all of it pushed a little and shut in. No libm, no loop that turns into memset */
#ifndef K_DRUM_H
#define K_DRUM_H
#include "k_voice.h"

enum { KN_TUNE, KN_FALL, KN_LENGTH, KN_SKIN, KN_WIRES, KN_TONE, KN_DIRT, KN_HANDS };
typedef struct {
    uint32_t p1, p2, nz, wait;
    float hz, a, at, e, ed, f, fd, s, sd, w, wd, w1, wb, wl, slap, drive, even, c, y, rest, last, l, r;
    p_svf_k k;
    p_svf n;
    uint8_t hands;
} kv_drum;

static inline float kv_drum_wires(const float *v) { return 0.01f * v[KN_WIRES] > 0.18f * (v[KN_HANDS] - 1.0f) ? 0.01f * v[KN_WIRES] : 0.18f * (v[KN_HANDS] - 1.0f); }   /* (hands without noise are one hand) */
static inline float kv_drum_even(float wires, float dirt, float hz)
{
    return 1.0f / ((1.0f + 1.6f * wires) * (1.0f + 0.7f * dirt) * p_sqrt(p_clamp(hz * (1.0f / 170.0f), 0.4f, 1.6f)));
}

static void kv_drum_strike(void *st, const float *v, const k_env *e, const k_hit *h)
{
    kv_drum *d = (kv_drum *)st;
    float hz = p_clamp(h->hz * k_semis(v[KN_TUNE]), 55.0f, 520.0f), wires = kv_drum_wires(v), skin = 0.01f * v[KN_SKIN], dirt = 0.01f * v[KN_DIRT];
    float tone = p_clamp(v[KN_TONE] * e->open, 300.0f, 4200.0f), len = v[KN_LENGTH] * (0.92f + 0.16f * k_hash(h->n, 3u, 41u));
    d->rest += d->last;                  /* what still sounds goes in a millisecond, not at once: and from here only, not from y too */
    d->y = d->last = 0.0f;
    d->p1 = d->p2 = 0;
    d->hz = hz;
    d->a = h->vel;
    d->at = 0.0f;
    d->e = 1.0f - 0.5f * wires - 0.08f * (v[KN_HANDS] - 1.0f);
    d->ed = k_fall60(len);
    d->f = 0.01f * v[KN_FALL] * (0.6f + 0.4f * p_clamp(h->vel, 0.0f, 1.2f));
    d->fd = k_fall60(40.0f + 0.35f * len);
    d->s = 1.4f * skin * d->e;
    d->sd = k_fall60(30.0f + 0.55f * len);
    d->slap = 1.3f * skin * (0.5f + 0.5f * h->vel);
    p_svf_set(&d->k, tone, v[KN_HANDS] > 1.5f ? 0.55f : 0.8f);   /* (hands: wider, and what comes after them is the room they are in) */
    d->wl = 4.2f * wires * p_sqrt(1500.0f / tone);
    d->hands = (uint8_t)p_clamp(v[KN_HANDS], 1.0f, 4.0f);
    d->w = 1.0f;
    d->w1 = k_fall60(45.0f + (v[KN_HANDS] > 1.5f ? 1.95f : 0.65f) * len);
    d->wb = k_fall60(26.0f);
    d->wd = d->hands > 1u ? d->wb : d->w1;
    d->wait = (uint32_t)(P_SR * (0.0095f + 0.003f * k_hash(h->n, 7u, 41u)));
    d->drive = 1.0f + 3.0f * dirt;
    d->even = kv_drum_even(wires, dirt, hz);
    d->c = p_op_coef(p_clamp(3.0f * hz > 2.2f * tone ? 3.0f * hz : 2.2f * tone, 700.0f, 9000.0f));
    p_pan(0.25f * (2.0f * k_hash(h->col, 43u, 3u) - 1.0f), &d->l, &d->r);   /* near the middle, where a beat is held */
}

static int kv_drum_run(void *st, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_drum *d = (kv_drum *)st;
    uint32_t i, two;
    float y, up = 1.0f - p_fall(0.0004f), gone = p_fall(0.0008f), slap = p_fall(0.0035f), hz;
    (void)v;
    (void)e;
    if (d->e < 1e-4f && d->w < 1e-4f && k_abs(d->rest) < 1e-5f)
        return 0;
    hz = K_BENT(e, d->hz);
    two = p_hz(1.594f * hz);
    for (i = 0; i < n; i++) {
        const float nz = p_noise(&d->nz);
        if (d->hands > 1u && !d->wait--) {   /* the next hand */
            d->hands--;
            d->w = d->hands > 1u ? 1.0f : 0.8f;
            d->wd = d->hands > 1u ? d->wb : d->w1;
            d->wait = (uint32_t)(0.0112f * P_SR);
        }
        d->p1 += p_hz(hz * (1.0f + d->f));
        d->p2 += two;
        d->at += up * (1.0f - d->at);
        y = d->e * p_sin(d->p1) + d->s * p_sin(d->p2) + d->slap * nz + d->wl * d->w * p_svf_run(&d->n, &d->k, nz).bp;
        y = p_driven(d->drive, y * d->a * d->at) * d->even;
        d->y += d->c * (y - d->y);
        d->last = d->y;
        y = d->y + d->rest;
        d->rest *= gone;
        d->e *= d->ed; d->s *= d->sd; d->f *= d->fd; d->w *= d->wd; d->slap *= slap;
        l[i] += y * d->l;
        r[i] += y * d->r;
    }
    if (d->e < 1e-4f && d->w < 1e-4f && d->hands < 2u) {
        d->e = d->w = d->s = d->y = d->last = 0.0f;
        d->rest = k_abs(d->rest) < 1e-5f ? 0.0f : d->rest;
    }
    return 1;
}
#endif
