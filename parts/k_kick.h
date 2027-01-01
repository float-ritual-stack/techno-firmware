/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_kick.h - the kit's KICK (k_low.h) opened up: the same falling sine, grain and drive, and more ways to bend it.
 * With every new value at 0 (and DARK at its top) it is that kick sample for sample: tests/same.c of sketches/thump checks it.
 *
 *   the fall    TOP to REST over DROP. BEND is the curve: under 0 it snaps down and then trails, over 0 it hangs and then sags.
 *               Every curve has the same area under it, so the tail has turned as many times whatever the bend
 *   what falls  a sine. SQUARE rounds it into a square, FOLD bends its tops back in, GROWL lets it shake its own pitch (all the
 *               harmonics, the even ones too), SKIN is a drum head's second note, 1.59 times the first, gone in a tenth of a second
 *   the front   the grain of noise: how much, how bright, how long. GLUE sends it through the drive and the lid with the rest
 *   the dirt    DRIVE, then DARK, a lid over it; SHUT lets the lid fall with the pitch. NOISE hangs on the body and is driven with it
 *   the fade    HOLD, LENGTH, and SHAPE, the fade's own bend
 *   DRIFT       each hit a little different, never the same way twice running
 *   a touch     kx_touch: a soft hit keeps its lows and loses its knock, click and dirt; a hard one gains them, and a little length
 *
 * No libm, no libc, no double. Values are in their own units, floats; REST, DRIVE and the body's may move while it sounds. */
#ifndef K_KICK_H
#define K_KICK_H
#include "k_voice.h"

#define KX_OPEN 12000.0f                 /* DARK from here up: no lid at all */
#define KX_NOBODY 1u                     /* what is left out: to hear the click by itself, or the body */
#define KX_NOCLICK 2u

typedef struct {
    float top, rest, drop, bend;         /* Hz, Hz, ms, -1..1 */
    float click, click_at, click_ms, glue;   /* %, Hz, ms to 1/e (the kit's: 3), 0..1 */
    float square, fold, growl, skin;     /* 0..1 each */
    float drive, dark, shut, noise;      /* 1..8, Hz, 0..1, 0..1 */
    float hold, length, shape, drift;    /* ms, ms to -60 dB, -1..1, 0..1 */
} kx_vals;

typedef struct {                         /* a fall to 0, bent */
    float a, m, b, mb, c, mc, x, dx, bend;
} kx_fall;

typedef struct {
    kx_fall f, e;
    uint32_t ph, ph2, n, nz, hits;
    float tune, a, ia, c, cm, last, rest, out, hold, sk, env, dn, dm;
    p_svf_k bk, dk;
    p_svf bs, ds;
    uint8_t on;
} kx_kick;

static inline void kx_fall_set(kx_fall *f, float from, float m, float samples, float bend)   /* m: the plain fall's factor; samples: to 1/e */
{
    f->a = f->b = f->c = from;
    f->m = m;
    f->bend = p_clamp(bend, -1.0f, 1.0f);
    f->x = f->dx = 0.0f;
    samples = samples < 3.0f ? 3.0f : samples;
    if (f->bend > 0.0f) {                /* three falls in a row, each a third as long */
        f->dx = 3.0f / samples;
        f->mb = 1.0f - f->dx * (1.0f - 0.5f * f->dx);
        f->mc = 0.0f;
    } else {                             /* seven tenths three times as fast, three tenths two and a half times as slow */
        f->mb = 1.0f - 3.0f / samples * (1.0f - 1.5f / samples);
        f->mc = 1.0f - 1.0f / (2.5556f * samples);
    }
}
static inline float kx_fall_run(kx_fall *f)
{
    float w = f->bend;
    f->a *= f->m;
    if (w == 0.0f)
        return f->a;
    f->b *= f->mb;
    if (w > 0.0f) {
        f->x += f->dx;
        return f->a + w * (f->b * (1.0f + f->x + 0.5f * f->x * f->x) - f->a);
    }
    f->c *= f->mc;
    return f->a - w * (0.7f * f->b + 0.3f * f->c - f->a);
}

/* the same kick hit softer or harder: force -1 (a ghost) .. 0 (as it is, to the bit) .. 1 (an accent). Returns how loud to strike it.
 * Strike and run it with what this gives. Loudness alone is the least of it: a ghost note with its lows gone is a hole */
static inline float kx_touch(kx_vals *o, const kx_vals *v, float force)
{
    float s = force < 0.0f ? -force : 0.0f, h = force > 0.0f ? force : 0.0f;
    *o = *v;
    if (force == 0.0f)
        return 1.0f;
    o->top = v->rest + (v->top - v->rest) * (1.0f - 0.45f * s + 0.35f * h);
    o->click = v->click * (1.0f - 0.65f * s + 0.5f * h) + 12.0f * h;
    o->click_at = p_clamp(v->click_at * (1.0f - 0.45f * s + 0.3f * h), 200.0f, 10000.0f);
    o->drive = p_clamp(1.0f + (v->drive - 1.0f) * (1.0f - 0.5f * s + 0.35f * h) + 0.7f * h, 1.0f, 10.0f);
    o->noise = v->noise * (1.0f - 0.5f * s);
    o->hold = v->hold + 6.0f * h;
    o->length = v->length * (1.0f - 0.15f * s + 0.1f * h);
    return 1.0f - 0.25f * s + 0.1f * h;
}

static inline float kx_out(float d) { return d > 1.0f ? 1.0f / k_mix(1.0f, p_soft(d), d < 2.0f ? d - 1.0f : 1.0f) : 1.0f; }
static inline float kx_rand(const kx_kick *k, uint32_t who, float amount) { return amount * (2.0f * k_hash(k->hits, who, 11u) - 1.0f); }

static inline void kx_strike(kx_kick *k, const kx_vals *v, float vel)
{
    float drop = v->drop, len = v->length, top = v->top, click = v->click;
    k->hits++;
    k->tune = 1.0f;
    if (v->drift > 0.0f) {               /* up to 80 cents, half the drop, a third of the length, most of the click, 2 dB */
        k->tune = k_semis(kx_rand(k, 1u, 0.8f * v->drift));
        top *= k_semis(kx_rand(k, 2u, 8.0f * v->drift));
        drop *= 1.0f + kx_rand(k, 3u, 0.5f * v->drift);
        len *= 1.0f + kx_rand(k, 4u, 0.35f * v->drift);
        click *= 1.0f + kx_rand(k, 5u, 0.8f * v->drift);
        vel *= k_gain(kx_rand(k, 6u, 2.0f * v->drift));
    }
    k->rest = k->last;                   /* what is cut off fades instead, in 2 ms */
    k->ph = k->ph2 = 0;
    k->n = 0;
    k->on = 1;
    kx_fall_set(&k->f, top - v->rest, p_fall(0.001f * drop), 0.001f * P_SR * drop, v->bend);
    k->hold = 0.001f * P_SR * v->hold;
    kx_fall_set(&k->e, 1.0f, k_fall60(len), 0.001f / 6.9078f * P_SR * len, v->shape);
    k->a = vel;
    k->ia = vel > 0.01f ? 1.0f / vel : 0.0f;
    k->c = 0.012f * click * vel;
    k->cm = v->click_ms == 3.0f ? 0.9925f : p_fall(0.001f * v->click_ms);   /* (the kit's number, to the bit) */
    k->dn = 1.0f;
    k->dm = p_fall(0.0005f * drop + 0.002f);
    k->sk = k->env = 1.0f;
    k->out = kx_out(v->drive);
    p_svf_set(&k->bk, v->click_at, 0.8f);
    k->ds.s1 = k->ds.s2 = 0.0f;
}

/* adds n <= K_TICK samples to out. 0: it was silent, and added none */
static inline int kx_run(kx_kick *k, const kx_vals *v, float *out, uint32_t n, uint32_t without)
{
    float sq = v->square, fo = v->fold, gr = v->growl, sk = v->skin, no = v->noise, gl = v->glue;
    float qd = 1.0f + 5.0f * sq, qo = 1.0f, fc = 0.25f + 0.22f * fo, fw = fo < 0.25f ? 4.0f * fo : 1.0f, hz, y, env, nz, cl, fall;
    float sm = p_fall(0.040f), lid = v->dark;
    int plain = sq <= 0.0f && fo <= 0.0f && gr <= 0.0f && sk <= 0.0f, lidded;
    uint32_t i;
    if (!k->on)
        return 0;
    if (sq > 0.0f)
        qo = kx_out(qd);
    if (v->shut > 0.0f) {                /* the lid falls with the pitch, to just over the note: by ratios, near enough, as the ear has it */
        float w = 1.0f - v->shut;
        lid = k_mix(k_mix(1.25f * v->rest, lid, k->dn * k->dn * k->dn), lid, w * w * w * w);
    }
    lidded = v->dark < KX_OPEN || v->shut > 0.0f;
    if (lidded)
        p_svf_set(&k->dk, lid, 0.75f);
    env = k->env;
    for (i = 0; i < n; i++) {
        k->n++;
        fall = kx_fall_run(&k->f);
        hz = v->rest * k->tune + fall;
        k->ph += p_hz(hz);
        if (plain)
            y = p_sin(k->ph);
        else {
            y = p_sin(gr > 0.0f ? k->ph + p_pm(1230000000.0f * gr * env * p_sin(k->ph)) : k->ph);
            if (sq > 0.0f)
                y = qo * p_driven(qd, y);
            if (sk > 0.0f) {
                k->ph2 += p_hz(1.593f * hz);
                k->sk *= sm;
                y += 1.3f * sk * k->sk * (p_sin(k->ph2) - 0.5f * y);
            }
        }
        y = y * env * (k->n < 60u ? (float)k->n * (1.0f / 60.0f) : 1.0f);
        if (fo > 0.0f)
            y += fw * (0.35f * y + 0.65f * p_sin(p_pm(4294967296.0f * fc * y)) - y);
        nz = p_noise(&k->nz);
        if (no > 0.0f)
            y += 0.5f * no * no * nz * env;
        if (without & KX_NOBODY)
            y = 0.0f;
        cl = p_svf_run(&k->bs, &k->bk, nz).bp * k->c;
        if (without & KX_NOCLICK)
            cl = 0.0f;
        k->c *= k->cm;
        k->dn *= k->dm;
        if (gl > 0.0f)
            y += gl * (1.0f + 1.5f * gl) * k->ia * cl;   /* (pushed in harder: the drive holds it down) */
        y = k->a * k->out * p_driven(v->drive, y);
        if (lidded)
            y = p_svf_run(&k->ds, &k->dk, y).lp;
        y += gl > 0.0f ? (1.0f - gl) * cl : cl;
        if ((float)k->n > k->hold)
            env = kx_fall_run(&k->e);
        y += k->rest;
        k->rest *= 0.95f;
        k->last = y;
        out[i] += y;
    }
    k->env = env;
    k->rest = p_tidy(k->rest);
    k->c = p_tidy(k->c);
    k->sk = p_tidy(k->sk);
    k->dn = p_tidy(k->dn);
    if (env < 1e-5f) {
        k->on = 0;
        k->last = 0.0f;
    }
    return 1;
}
#endif
