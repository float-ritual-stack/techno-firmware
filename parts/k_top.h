/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_top.h - the kit's small and hard voices: GRAIN, PING, DRIP, METAL, BUZZ */
#ifndef K_TOP_H
#define K_TOP_H
#include "k_voice.h"

/* --------------------------------------------------------------------- GRAIN ---
 * noise through one filter, gone in milliseconds, and a short tone under it. Every tick, hat, click, rim and brush of the toys */
enum { KG_TONE, KG_NARROW, KG_AIRY, KG_LENGTH, KG_SOFT, KG_BODY, KG_AT, KG_WIDE };
typedef struct {
    uint32_t nz, ph;
    float e, d, at, l, r, lev, x;
    p_svf_k k;
    p_svf f;
} kv_grain;

static void kv_grain_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_grain *g = (kv_grain *)s;
    float q = 0.1f * v[KG_NARROW];
    p_svf_set(&g->k, k_open(e, v[KG_TONE]), q);
    g->e = h->vel;
    g->d = k_fall60(v[KG_LENGTH]);
    g->at = 0.0f;
    g->ph = 0;
    g->lev = p_sqrt(q) * p_sqrt(3000.0f / (v[KG_TONE] + 300.0f));   /* a narrow band is as loud as a wide one */
    k_pan(k_side(h, v[KG_WIDE], 11u), &g->l, &g->r);
}

static int kv_grain_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_grain *g = (kv_grain *)s;
    uint32_t i, inc = p_hz(v[KG_AT]);
    float hi = 0.01f * v[KG_AIRY], bo = 0.01f * v[KG_BODY], up = 1.0f - p_fall(0.0001f * v[KG_SOFT]), y;
    (void)e;
    if (g->e < 1e-5f)
        return 0;
    for (i = 0; i < n; i++) {
        p_svf_out o = p_svf_run(&g->f, &g->k, p_noise(&g->nz));
        g->at += up * (1.0f - g->at);
        g->ph += inc;
        y = (g->lev * k_mix(o.bp, 0.5f * o.hp, hi) + bo * p_sin(g->ph)) * g->e * g->at;
        g->e *= g->d;
        l[i] += y * g->l;
        r[i] += y * g->r;
    }
    if (g->e < 1e-5f)
        g->e = 0.0f;
    return 1;
}

/* ---------------------------------------------------------------------- PING ---
 * a sine that is struck: metal through its phase, a bend, a skin. SINE WALL's pips, PLATTER's ping, NOCTURNAL's insects,
 * tabla and melody. */
enum { KP_TUNE, KP_LENGTH, KP_METAL, KP_RATIO, KP_BEND, KP_SKIN, KP_SOFT, KP_WIDE };
typedef struct {
    uint32_t p1, p2, nz;
    float hz, e, d, at, b, l, r, sk, a;
} kv_ping_v;
typedef struct { kv_ping_v v[2]; uint32_t i; } kv_ping;

static void kv_ping_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_ping *p = (kv_ping *)s;
    kv_ping_v *q = &p->v[++p->i & 1u];
    float hz = h->hz * k_semis(v[KP_TUNE]);
    (void)e;
    while (hz > 7000.0f)
        hz *= 0.5f;
    q->hz = hz;
    q->p1 = q->p2 = 0;
    q->a = h->vel;
    q->e = 1.0f;
    q->d = k_fall60(v[KP_LENGTH]);
    q->at = 0.0f;
    q->b = 0.01f * v[KP_BEND];
    q->sk = 0.012f * v[KP_SKIN] * h->vel;
    k_pan(k_side(h, v[KP_WIDE], 17u), &q->l, &q->r);
}

static int kv_ping_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_ping *p = (kv_ping *)s;
    uint32_t i, j;
    float up = 1.0f / (0.0001f * P_SR * v[KP_SOFT] + 24.0f), m = 0.012f * v[KP_METAL] * (P_TURN / 6.2831853f) * p_clamp(e->open, 0.2f, 3.0f), y;
    if (p->v[0].e < 1e-5f && p->v[1].e < 1e-5f && p->v[0].sk < 1e-5f && p->v[1].sk < 1e-5f)
        return 0;
    for (j = 0; j < 2u; j++) {
        kv_ping_v *q = &p->v[j];
        uint32_t two;
        if (q->e < 1e-5f && q->sk < 1e-5f)   /* (the hand on a short one outlasts its note) */
            continue;
        two = p_hz(K_BENT_IF(e, j == (p->i & 1u), q->hz) * 0.01f * v[KP_RATIO]);
        for (i = 0; i < n; i++) {
            q->p1 += p_hz(K_BENT_IF(e, j == (p->i & 1u), q->hz) * (1.0f + q->b));
            q->p2 += two;
            q->b *= 0.99932f;            /* 33 ms */
            if (q->at < 1.0f)
                q->at += up;
            else
                q->e *= q->d;
            y = p_sin(q->p1 + p_pm(m * q->e * p_sin(q->p2))) * q->a * q->e * (q->at < 1.0f ? q->at : 1.0f) + q->sk * p_noise(&q->nz);
            q->sk *= 0.9982f;
            l[i] += y * q->l;
            r[i] += y * q->r;
        }
        q->sk = p_tidy(q->sk);
        if (q->e < 1e-5f)
            q->e = 0.0f;
    }
    return 1;
}

/* ---------------------------------------------------------------------- DRIP ---
 * SWEATBOX's drip: a few partials, and a filter that falls shut over them. BRIGHT: how many partials there are to shut */
enum { KD_TUNE, KD_TONE, KD_RESO, KD_LENGTH, KD_FALL, KD_BRIGHT, KD_SOFT, KD_WIDE };
typedef struct {
    uint32_t ph, inc;
    float e, d, at, w, l, r, to, hz;
    p_svf_k k;
    p_svf f;
} kv_drip;

static void kv_drip_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_drip *d = (kv_drip *)s;
    (void)e;
    d->inc = p_hz(h->hz * k_semis(v[KD_TUNE]));
    d->e = h->vel;
    d->d = k_fall60(v[KD_LENGTH] * 3.0f);
    d->at = 0.0f;
    d->w = 1.0f;
    k_pan(k_side(h, v[KD_WIDE], 23u), &d->l, &d->r);
}

static int kv_drip_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_drip *d = (kv_drip *)s;
    uint32_t i;
    float b = 0.01f * v[KD_BRIGHT], up = 1.0f - p_fall(0.0001f * v[KD_SOFT] + 0.0004f), y;
    if (d->e < 1e-5f && k_abs(d->f.s1) + k_abs(d->f.s2) < 1e-5f)   /* (its filter may ring on after it) */
        return 0;
    p_svf_set(&d->k, k_open(e, v[KD_TONE] * (0.25f + 1.2f * d->w)), 0.1f * v[KD_RESO]);
    d->w *= 1.0f - 0.7f / (0.03f * v[KD_FALL] * (0.001f * P_SR) + 1.0f);
    for (i = 0; i < n; i++) {
        d->ph += k_bent_inc(e, d->inc);
        d->at += up * (1.0f - d->at);
        y = p_sin(d->ph) + b * (0.4f * p_sin(2u * d->ph) + 0.25f * p_sin(3u * d->ph) + 0.18f * p_sin(5u * d->ph));
        y = p_svf_run(&d->f, &d->k, y * d->e * d->at).lp;
        d->e *= d->d;
        l[i] += y * d->l;
        r[i] += y * d->r;
    }
    if (d->e < 1e-5f)
        d->e = 0.0f;
    return 1;
}

/* --------------------------------------------------------------------- METAL ---
 * SWEATBOX's wall: five decaying sines, struck. What it is hit WITH sets how many of the high ones wake; the floor SHAKES what
 * still rings. THING picks one of sixteen (ducts, pipes, sheets), and the phrase's note moves along them */
enum { KT_THING, KT_WITH, KT_RING, KT_TUNE, KT_RATTLE, KT_SHAKE, KT_HAND, KT_WIDE };
#define KT_THINGS 16
#define KT_MODES 5
typedef struct {
    float x[KT_MODES], y[KT_MODES], c[KT_MODES], s[KT_MODES];
    float l, r, sh, loose;
    uint8_t on, live;                    /* how many of its modes still sound: the high ones are gone first */
} kv_metal_v;
typedef struct {
    kv_metal_v v[3];
    uint32_t i, nz;
    float thud, tl, tr, tc, ty, ry, env;
    float held;                          /* how much of the rattle is held back, 0..0.8: a toy's to say, 0 in the kit */
    float hush, dull;                    /* and how much of the blow, 0..1, and of how far it opens, 0..1: the same */
} kv_metal;

static const struct { const char *name; float hz, s; uint8_t kind; } KT_THE[KT_THINGS] = {
    { "BIG DUCT", 58.0f, 0.20f, 0 }, { "OIL TANK", 73.4f, 0.30f, 0 }, { "AC UNIT", 87.0f, 0.13f, 2 }, { "ROLLER DOOR", 69.0f, 0.24f, 2 },
    { "AIR DUCT", 98.0f, 0.17f, 0 }, { "MAIN PIPE", 110.0f, 0.62f, 1 }, { "STEAM PIPE", 130.8f, 0.56f, 1 }, { "BOILER PIPE", 146.8f, 0.50f, 1 },
    { "GAS PIPE", 164.8f, 0.55f, 1 }, { "SPRINKLER", 196.0f, 0.46f, 1 }, { "RADIATOR", 220.0f, 0.36f, 1 }, { "HANDRAIL", 261.6f, 0.40f, 1 },
    { "FIRE DOOR", 122.0f, 0.26f, 2 }, { "LOCKER", 172.0f, 0.15f, 2 }, { "FUSE BOX", 233.0f, 0.12f, 2 }, { "LAMP CAGE", 311.0f, 0.20f, 2 },
};
static const float KT_RATIO[3][KT_MODES] = { { 1.0f, 1.47f, 2.09f, 2.56f, 3.39f }, { 1.0f, 1.0041f, 2.756f, 5.404f, 8.933f }, { 1.0f, 1.19f, 1.71f, 2.43f, 3.83f } };
static const float KT_WEIGHT[3][KT_MODES] = { { 1.0f, 0.7f, 0.6f, 0.45f, 0.4f }, { 0.75f, 0.55f, 0.8f, 0.5f, 0.35f }, { 0.8f, 0.7f, 0.8f, 0.65f, 0.55f } };

/* the blow is noise under a low-pass that opens with WITH: where that stands. Its top is that much, times what the noise is */
static inline float kv_metal_over(float hand) { return hand > 100.0f ? 1.0f + 0.07f * (hand - 100.0f) : 1.0f; }   /* over the kit's range it grows faster */
static inline float kv_metal_thud(float with) { return p_op_coef(p_clamp(2.4f * with, 80.0f, 5000.0f)); }

static void kv_metal_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    static const float LOOSE[3] = { 0.55f, 0.08f, 1.0f };
    kv_metal *t = (kv_metal *)s;
    kv_metal_v *q = &t->v[++t->i % 3u];
    float a[KT_MODES], sum = 0.0f, with = k_open(e, v[KT_WITH]), f0, w = 0.0f;
    int k, m, kind;
    k = ((int)v[KT_THING] - 1) & (KT_THINGS - 1);
    kind = KT_THE[k].kind;
    f0 = KT_THE[k].hz * k_semis(v[KT_TUNE]) * p_clamp(h->hz * (1.0f / 43.65f), 0.4f, 4.0f);
    for (m = 0; m < KT_MODES; m++) {
        float f = f0 * KT_RATIO[kind][m], sn, g, tm = KT_THE[k].s * 0.01f * v[KT_RING] / p_sqrt(KT_RATIO[kind][m]);
        f = f > 6000.0f ? 6000.0f : f;
        g = p_fall(tm);
        sn = p_sin(p_hz(f));
        q->s[m] = g * sn;
        q->c[m] = g * p_sqrt(1.0f - sn * sn);
        a[m] = KT_WEIGHT[kind][m] * p_exp2(-f / with) * (0.55f + 0.9f * k_hash(h->n, (uint32_t)m, 5u)) * (m & 1 ? -1.0f : 1.0f);
        sum += a[m] * a[m];
    }
    sum = h->vel * 0.5f / p_sqrt(sum + 1e-9f);   /* as loud, whatever it is hit with */
    for (m = 0; m < KT_MODES; m++) {
        q->x[m] = 0.2f * q->x[m] + sum * a[m];
        q->y[m] *= 0.2f;
        w += a[m];
    }
    (void)w;
    q->on = 1;
    q->live = KT_MODES;
    q->sh = 1.0f;
    q->loose = LOOSE[kind];
    k_pan(k_side(h, v[KT_WIDE], 31u), &q->l, &q->r);
    t->thud += h->vel * 0.008f * v[KT_HAND] * kv_metal_over(v[KT_HAND]) * (1.0f - t->hush);   /* the hand itself */
    t->tl = q->l;
    t->tr = q->r;
    t->tc = kv_metal_thud(with) * (1.0f - t->dull);
}

static int kv_metal_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_metal *t = (kv_metal *)s;
    uint32_t i, j;
    int m;
    float shake = 0.0004f * v[KT_SHAKE], rat = 0.025f * v[KT_RATTLE] * (1.0f - t->held), dim = 0.18f, g = t->env > 0.5f ? 0.5f / t->env : 1.0f, y, nz, less, ra[K_TICK];
    if (!t->v[0].on && !t->v[1].on && !t->v[2].on && t->thud < 1e-5f)
        return 0;
    y = rat * t->v[t->i % 3u].loose;
    if (y > 5.0f) {                      /* looser than the dial goes in the kit: it gets louder more slowly, and duller, not only louder */
        less = 1.0f / (1.0f + 0.08f * (y - 5.0f));
        rat *= less;
        dim = 0.9f / (y * less);
    }
    for (i = 0; i < n; i++)
        *(volatile float *)&ra[i] = 0.0f;    /* (a plain loop becomes memset) */
    for (j = 0; j < 3u; j++) {
        kv_metal_v *q = &t->v[j];
        float en = 0.0f;
        int live = q->live;
        if (!q->on)
            continue;
        q->sh *= 0.99985f;
        for (i = 0; i < n; i++) {
            float d = e->floor ? shake * q->sh * e->floor[i] : 0.0f;
            y = 0.0f;
            for (m = 0; m < live; m++) {
                float a = q->c[m] * q->x[m] - q->s[m] * q->y[m] + d, b = q->s[m] * q->x[m] + q->c[m] * q->y[m];
                q->x[m] = a;
                q->y[m] = b;
                y += b;
            }
            y *= g;
            ra[i] += k_abs(y) * q->loose;
            l[i] += y * q->l;
            r[i] += y * q->r;
            y = k_abs(y);
            t->env += (y - t->env) * (y > t->env ? 0.01f : 0.00012f);
        }
        for (; live > 1 && q->x[live - 1] * q->x[live - 1] + q->y[live - 1] * q->y[live - 1] < 1e-8f; live--)
            q->x[live - 1] = q->y[live - 1] = 0.0f;
        q->live = (uint8_t)live;
        for (m = 0; m < live; m++)
            en += q->x[m] * q->x[m] + q->y[m] * q->y[m];
        if (en < 1e-8f) {
            q->on = 0;
            for (m = 0; m < KT_MODES; m++)
                q->x[m] = q->y[m] = 0.0f;
        }
    }
    for (i = 0; i < n; i++) {
        nz = p_noise(&t->nz);
        t->ty += t->tc * (nz * t->thud - t->ty);
        t->thud *= 0.9925f;              /* some 3 ms */
        t->ry += dim * (nz * ra[i] * rat - t->ry);
        l[i] += t->ty * t->tl + t->ry;
        r[i] += t->ty * t->tr + t->ry;
    }
    t->thud = p_tidy(t->thud);
    t->ty = p_tidy(t->ty);
    t->ry = p_tidy(t->ry);
    return 1;
}

/* ---------------------------------------------------------------------- BUZZ ---
 * SINE WALL's: a square, ring-modulated by a sine that does not fit it */
enum { KZ_TUNE, KZ_RING, KZ_LENGTH, KZ_HOLD, KZ_THIN, KZ_TONE, KZ_SOFT, KZ_WIDE };
typedef struct {
    uint32_t ph, rp, inc, ri, h;
    float a, left, e, x, l, r, y;
    p_svf_k k;
    p_svf f;
} kv_buzz;

static void kv_buzz_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_buzz *z = (kv_buzz *)s;
    float hz = h->hz * k_semis(v[KZ_TUNE]);
    (void)e;
    z->ph = z->rp = 0;
    z->inc = p_hz(hz);
    z->ri = p_hz(hz * 0.01f * v[KZ_RING]);
    z->a = h->vel;
    z->left = h->len * 0.01f * v[KZ_LENGTH];
    z->h = 0;
    k_pan(k_side(h, v[KZ_WIDE], 41u), &z->l, &z->r);
}

static int kv_buzz_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_buzz *z = (kv_buzz *)s;
    uint32_t i;
    float on, y, c = p_op_coef(k_open(e, v[KZ_TONE])), up = 1.0f - p_fall(0.0001f * v[KZ_SOFT] + 0.0003f);
    if (z->left <= 0.0f && z->e < 1e-5f)
        return 0;
    p_svf_set(&z->k, v[KZ_THIN], 1.12f);
    for (i = 0; i < n; i++) {
        on = z->left > 0.0f ? 1.0f : 0.0f;
        z->left -= 1.0f;
        z->e += (on - z->e) * (on > 0.0f ? up : 0.003f);
        if (!z->h) {
            y = (z->ph < 0x80000000u ? 1.0f : -1.0f) + k_edge(z->ph, k_bent_inc(e, z->inc)) - k_edge(z->ph + 0x80000000u, k_bent_inc(e, z->inc));
            z->x = y * p_sin(z->rp);
            z->h = (uint32_t)v[KZ_HOLD];
        }
        z->h--;
        z->ph += k_bent_inc(e, z->inc);
        z->rp += k_bent_inc(e, z->ri);
        z->y += c * (p_svf_run(&z->f, &z->k, z->x).hp - z->y);
        y = z->y * z->e * z->a;
        l[i] += y * z->l;
        r[i] += y * z->r;
    }
    return 1;
}
#endif
