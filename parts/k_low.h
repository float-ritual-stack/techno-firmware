/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_low.h - the kit's low voices: KICK, BASS, RUBBER, MURK, RUMBLE. What each was drawn from is said over it; none is a
 * sample for sample copy of a toy's: its numbers are the toy's, its code is one voice where the toys had several */
#ifndef K_LOW_H
#define K_LOW_H
#include "k_voice.h"

/* ---------------------------------------------------------------------- KICK ---
 * a sine that falls, a grain of noise on its front, a drive. The kicks of SINE WALL, SWEATBOX, PLATTER, GNOMON, WOE and
 * NOCTURNAL are this one with other numbers */
enum { KK_TOP, KK_REST, KK_DROP, KK_HOLD, KK_LENGTH, KK_CLICK, KK_TONE, KK_DRIVE };   /* REST and DRIVE in tenths */
typedef struct {
    uint32_t ph, n, nz;
    float f, m, e, d, a, c, last, rest, out, hold;
    p_svf_k bk;
    p_svf bs;
    uint8_t on;
} kv_kick;

static void kv_kick_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_kick *k = (kv_kick *)s;
    float d = 0.1f * v[KK_DRIVE];
    (void)e;
    k->rest = k->last;                   /* what is cut off fades instead, in 2 ms */
    k->ph = 0;
    k->n = 0;
    k->on = 1;
    k->f = v[KK_TOP] - 0.1f * v[KK_REST];
    k->m = p_fall(0.001f * v[KK_DROP]);
    k->hold = 0.001f * P_SR * v[KK_HOLD];
    k->e = 1.0f;
    k->d = k_fall60(v[KK_LENGTH]);
    k->a = h->vel;
    k->c = 0.012f * v[KK_CLICK] * h->vel;
    k->out = d > 1.0f ? 1.0f / k_mix(1.0f, p_soft(d), d < 2.0f ? d - 1.0f : 1.0f) : 1.0f;
    p_svf_set(&k->bk, v[KK_TONE], 0.8f);
}

static int kv_kick_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_kick *k = (kv_kick *)s;
    uint32_t i;
    float d = 0.1f * v[KK_DRIVE], y;
    (void)e;
    if (!k->on)
        return 0;
    for (i = 0; i < n; i++) {
        k->n++;
        k->f *= k->m;
        k->ph += p_hz(0.1f * v[KK_REST] + k->f);
        y = p_sin(k->ph) * k->e * (k->n < 60u ? (float)k->n * (1.0f / 60.0f) : 1.0f);
        if ((float)k->n > k->hold)
            k->e *= k->d;
        y = k->a * k->out * k_driven(d, y) + p_svf_run(&k->bs, &k->bk, p_noise(&k->nz)).bp * k->c;
        k->c *= 0.9925f;                 /* 3 ms */
        y += k->rest;
        k->rest *= 0.95f;
        k->last = y;
        l[i] += y;
        r[i] += y;
    }
    k->rest = p_tidy(k->rest);
    k->c = p_tidy(k->c);
    if (k->e < 1e-5f) {
        k->on = 0;
        k->last = 0.0f;
    }
    return 1;
}

/* ---------------------------------------------------------------------- BASS ---
 * SWEATBOX's: a sine with a triangle's corners, pushed, then shut in. BREATHE is the bar's slow lean on its filter */
enum { KB_TUNE, KB_LENGTH, KB_TONE, KB_DRIVE, KB_CORNER, KB_SLIDE, KB_SOFT, KB_BREATHE };
typedef struct {
    uint32_t ph;
    float f, to, e, a, y1, y2, left, c;
    uint8_t on;
} kv_bass;

static void kv_bass_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_bass *b = (kv_bass *)s;
    (void)e;
    b->to = h->hz * k_semis(v[KB_TUNE]);
    if (!b->on || b->f <= 0.0f || K_GLIDES(h))
        b->f = b->to;
    b->a = h->vel;
    b->left = h->len * 0.01f * v[KB_LENGTH];
    b->on = 1;
}

static int kv_bass_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_bass *b = (kv_bass *)s;
    uint32_t i;
    float up, gl, d = 0.1f * v[KB_DRIVE], co = 0.01f * v[KB_CORNER], c, on, y;
    if (!b->on)
        return 0;
    up = 1.0f - p_fall(0.001f * v[KB_SOFT]);
    gl = 1.0f - p_fall(0.00025f * v[KB_SLIDE] + 0.0001f);
    c = p_op_coef(k_open(e, v[KB_TONE] * p_exp2(0.02f * v[KB_BREATHE] * e->bright)));
    if (b->c <= 0.0f)
        b->c = c;
    b->c += 0.1f * (c - b->c);
    for (i = 0; i < n; i++) {
        on = b->left > 0.0f ? 1.0f : 0.0f;
        b->left -= 1.0f;
        b->e += (on - b->e) * (on > 0.0f ? up : 0.0016f);
        b->f += (b->to - b->f) * gl;
        b->ph += p_hz(K_BENT(e, b->f));
        y = p_soft(d * (p_sin(b->ph) + co * k_tri(b->ph)) * b->e);
        b->y1 += b->c * (y - b->y1);
        b->y2 += b->c * (b->y1 - b->y2);
        y = b->y2 * b->a;
        l[i] += y;
        r[i] += y;
    }
    if (b->left < 0.0f && b->e < 1e-5f && k_abs(b->y2) < 1e-5f) {
        b->on = 0;
        b->e = b->y1 = b->y2 = 0.0f;
    }
    return 1;
}

/* -------------------------------------------------------------------- RUBBER ---
 * WOE's latex: a saw through a filter that rings, shut by a fast envelope, sliding from the note before */
enum { KR_TUNE, KR_CUT, KR_SQUELCH, KR_OPENS, KR_LENGTH, KR_SLIDE, KR_ACCENT, KR_BODY };
typedef struct {
    uint32_t ph;
    float hz, to, k, fc, fk, fend, q, e, d, a, at, last, rest;
    p_svf_k c;
    p_svf f;
    uint8_t on;
} kv_rubber;

static void kv_rubber_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_rubber *b = (kv_rubber *)s;
    float acc = h->accent ? 0.01f * v[KR_ACCENT] : 0.0f, len = h->len * 0.01f * v[KR_LENGTH];
    b->to = h->hz * k_semis(v[KR_TUNE]);
    if (!h->slide || b->hz <= 0.0f || K_GLIDES(h))
        b->hz = b->to;
    b->k = 1.0f - p_fall(0.00033f * v[KR_SLIDE] + 0.00003f);
    b->fc = p_clamp(k_open(e, v[KR_CUT]) * (0.01f * v[KR_OPENS] + 1.9f * acc), 60.0f, 12000.0f);
    b->fend = p_clamp(0.45f * k_open(e, v[KR_CUT]), 80.0f, 12000.0f);
    b->fk = p_fall(1.4f * len * (1.0f / (2.4f * P_SR)));
    b->q = k_gain(0.1f * v[KR_SQUELCH] + 6.0f * acc);
    b->rest = b->last;
    b->ph = 0x80000000u;
    b->f.s1 = b->f.s2 = 0.0f;
    b->e = 1.0f;
    b->at = 0.0f;
    b->d = p_fall((h->slide ? 1.6f : 1.0f) * len * (1.0f / (4.6f * P_SR)));
    b->a = h->vel * (1.0f + 0.45f * acc);
    b->on = 1;
}

static int kv_rubber_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_rubber *b = (kv_rubber *)s;
    uint32_t i, inc;
    float y, body = 0.01f * v[KR_BODY];
    (void)e;
    if (!b->on)
        return 0;
    p_svf_set(&b->c, b->fc, b->q);
    for (i = 0; i < n; i++) {
        b->hz += (b->to - b->hz) * b->k;
        b->fc = b->fend + (b->fc - b->fend) * b->fk;
        inc = p_hz(K_BENT(e, b->hz));
        b->ph += inc;
        b->at += b->at < 1.0f ? 1.0f / 130.0f : 0.0f;
        y = k_saw_soft(b->ph, inc);
        y = p_svf_run(&b->f, &b->c, y).lp + body * p_sin(b->ph);
        y = y * b->e * b->at * b->a + b->rest;
        b->rest *= 0.96f;
        b->e *= b->d;
        b->last = y;
        l[i] += y;
        r[i] += y;
    }
    b->rest = p_tidy(b->rest);
    if (b->e < 1e-5f) {
        b->on = 0;
        b->last = 0.0f;
    }
    return 1;
}

/* ---------------------------------------------------------------------- MURK ---
 * GNOMON's and PLATTER's: a saw and a triangle a hair apart, that lean in rather than start, under a lid that opens */
enum { KM_TUNE, KM_LEAN, KM_LENGTH, KM_CUT, KM_OPENS, KM_RESO, KM_DRIVE, KM_APART };
typedef struct {
    uint32_t p1, p2;
    float hz, to, k, e, at, ak, d, a, w;
    p_svf_k c;
    p_svf f;
} kv_murk_v;
typedef struct { kv_murk_v v[2]; uint32_t i; } kv_murk;

static void kv_murk_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_murk *m = (kv_murk *)s;
    float was = m->v[m->i & 1u].to;
    kv_murk_v *q = &m->v[++m->i & 1u];
    (void)e;
    q->to = h->hz * k_semis(v[KM_TUNE]);
    q->hz = h->slide && was > 0.0f && !K_GLIDES(h) ? was : q->to;
    q->k = 0.00012f;
    q->a = h->vel;
    q->e = 1.0f;
    q->at = 0.0f;
    q->ak = 1.0f / (0.001f * P_SR * v[KM_LEAN] + 40.0f);
    q->d = k_fall60(v[KM_LENGTH]);
    q->w = 1.0f;
}

static int kv_murk_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_murk *m = (kv_murk *)s;
    uint32_t i, j, a, b;
    float dr = 0.1f * v[KM_DRIVE], det = p_exp2(v[KM_APART] * (1.0f / 1200.0f)), out = 1.0f / p_soft(0.8f * dr), y;
    if ((m->v[0].e < 1e-5f || m->v[0].a <= 0.0f) && (m->v[1].e < 1e-5f || m->v[1].a <= 0.0f))
        return 0;
    for (j = 0; j < 2u; j++) {
        kv_murk_v *q = &m->v[j];
        if (q->e < 1e-5f || q->a <= 0.0f)
            continue;
        p_svf_set(&q->c, k_open(e, v[KM_CUT] + v[KM_OPENS] * (0.5f + 0.5f * e->bright) * (0.6f + 0.4f * q->w)), 0.1f * v[KM_RESO]);
        q->w *= 0.984f;
        for (i = 0; i < n; i++) {
            q->hz += (q->to - q->hz) * q->k;
            a = p_hz(K_BENT_IF(e, j == (m->i & 1u), q->hz));
            b = p_hz(K_BENT_IF(e, j == (m->i & 1u), q->hz) * det);
            q->p1 += a;
            q->p2 += b;
            y = p_svf_run(&q->f, &q->c, 0.6f * k_saw(q->p1) + 0.6f * k_tri(q->p2)).lp;
            y = out * p_soft(dr * y);
            if (q->at < 1.0f)
                q->at += q->ak;
            else
                q->e *= q->d;
            y *= q->a * q->e * (q->at < 1.0f ? q->at * q->at * (3.0f - 2.0f * q->at) : 1.0f);
            l[i] += y;
            r[i] += y;
        }
        if (q->e < 1e-5f)
            q->e = 0.0f;
    }
    return 1;
}

/* -------------------------------------------------------------------- RUMBLE ---
 * GNOMON's: the floor drowned in a big low room (env.wet), driven, out of the kick's way; and PLATTER's: noise round one low
 * note. FROM goes from one to the other. It is not struck so much as let in: a hit holds it open */
enum { KU_FROM, KU_TONE, KU_WIDTH, KU_GRIT, KU_BACK, KU_DUCK, KU_FLOOR, KU_LENGTH };
typedef struct {
    uint32_t nz;
    float e, down, a, left, g;
    p_svf_k bk, lk, hk;
    p_svf bs, ls, hs, ts;
} kv_rumble;

static void kv_rumble_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_rumble *u = (kv_rumble *)s;
    (void)e;
    u->a = h->vel;
    u->left = h->len * 0.01f * v[KU_LENGTH];
    u->down = 1.0f;
}

static int kv_rumble_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_rumble *u = (kv_rumble *)s;
    uint32_t i;
    float from = 0.01f * v[KU_FROM], gr = 0.1f * v[KU_GRIT], back = p_fall(0.001f / 2.0f * v[KU_BACK]), duck = 0.01f * v[KU_DUCK], y, w, x, to;
    if (u->left <= 0.0f && u->g < 1e-5f)
        return 0;
    p_svf_set(&u->bk, v[KU_TONE] * 0.55f, 0.1f * 28.0f / (0.1f * v[KU_WIDTH] + 0.5f));
    p_svf_set(&u->lk, k_open(e, v[KU_TONE] * (1.0f + 0.06f * gr)), 0.7f);
    p_svf_set(&u->hk, v[KU_FLOOR], 0.8f);
    for (i = 0; i < n; i++) {
        to = u->left > 0.0f ? u->a : 0.0f;
        u->left -= 1.0f;
        u->g += (to - u->g) * 0.0015f;
        u->down *= back;
        u->e += ((1.0f - duck * u->down) - u->e) * 0.015f;
        x = p_svf_run(&u->bs, &u->bk, p_noise(&u->nz) * 0.7f).bp * u->bk.k;
        w = e->wet ? e->wet[i] : 0.0f;
        y = p_svf_run(&u->hs, &u->hk, k_mix(x, w, from)).hp;
        y = p_svf_run(&u->ts, &u->lk, y).lp;
        y = p_svf_run(&u->ls, &u->lk, p_soft(gr * 1.6f * y)).lp * u->e * u->g;
        l[i] += y;
        r[i] += y;
    }
    return 1;
}
#endif
