/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_air.h - the kit's long voices: HUM, WALL, STRINGS. A hit holds them open for as long as the phrase says */
#ifndef K_AIR_H
#define K_AIR_H
#include "k_voice.h"

/* ----------------------------------------------------------------------- HUM ---
 * SINE WALL's hum and NOCTURNAL's long notes: a sine, its fifth, its octave a hair off, a second one that beats against it */
enum { KH_TUNE, KH_FIFTH, KH_OCTAVE, KH_BEAT, KH_DRIVE, KH_SWELL, KH_FADE, KH_LENGTH };
typedef struct {
    uint32_t p[4];
    float f, to, e, a, left;
} kv_hum;

static void kv_hum_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_hum *u = (kv_hum *)s;
    (void)e;
    u->to = h->hz * k_semis(v[KH_TUNE]);
    if (u->e < 1e-4f || u->f <= 0.0f || K_GLIDES(h))
        u->f = u->to;
    u->a = h->vel;
    u->left = h->len * 0.01f * v[KH_LENGTH];
}

static int kv_hum_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_hum *u = (kv_hum *)s;
    uint32_t i, a, b, c, d;
    float up = 1.0f - p_fall(0.0005f * v[KH_SWELL]), dn = 1.0f - p_fall(0.0005f * v[KH_FADE]), dr = 0.1f * v[KH_DRIVE] * p_clamp(e->open, 0.5f, 3.0f), y, w, to;
    float f5 = 0.01f * v[KH_FIFTH], f8 = 0.01f * v[KH_OCTAVE], bt = 0.1f * v[KH_BEAT], g = 1.0f / (1.45f + 0.6f * f5 + 0.6f * f8);
    if (u->left <= 0.0f && u->e < 1e-5f)
        return 0;
    u->f += (u->to - u->f) * 0.01f;
    w = K_BENT(e, u->f);
    a = p_hz(w);
    b = p_hz(1.4983f * w);
    c = p_hz(2.003f * w);
    d = p_hz(w + bt);
    for (i = 0; i < n; i++) {
        to = u->left > 0.0f ? u->a : 0.0f;
        u->left -= 1.0f;
        u->e += (to - u->e) * (to > u->e ? up : dn);
        u->p[0] += a;
        u->p[1] += b;
        u->p[2] += c;
        u->p[3] += d;
        w = f5 * p_sin(u->p[1]) + f8 * p_sin(u->p[2]);
        y = p_sin(u->p[0]);
        to = 0.45f * p_sin(u->p[3]);
        l[i] += u->e * p_driven(dr, g * (y + to + w));
        r[i] += u->e * p_driven(dr, g * (y - to + w));
    }
    return 1;
}

/* ---------------------------------------------------------------------- WALL ---
 * SINE WALL's white bars, and the hiss, steam and dust of the others: noise behind a filter, let through in slabs. SPECKS: how
 * much of it is single cracks. One falls on the strike, so that they lean on the beat; the others fall where they like, few and
 * mostly small, as PLATTER's dust does (lf1m, 2026-12-23, of 24 a second and all of them flat out: "something about the specks
 * sound isnt sitting right in the mix"). All of them at once are far quieter than the hiss they stand in for, so KW_LIFT keeps the
 * two about as loud as each other all the way along SPECKS, and KW_GAP keeps slabs with a gap between them (LENGTH under 100) from
 * being smeared into one long hiss by a long SOFT. (lf1m, the same day, of WHITE WALL: "feels like its disconnected from the other
 * things going on"; "shortnering the length has helped alot"; "specks getting lowred makes it sit funny again") */
enum { KW_TONE, KW_RESO, KW_THIN, KW_LENGTH, KW_SOFT, KW_SPECKS, KW_GRIT, KW_WIDE };
#define KW_CRACK 4.0f                    /* how loud the loudest is, before the filter */
#define KW_OFTEN 9.0f                    /* of 65536 samples, how many: six a second */
#define KW_LIFT 0.87f                    /* how much louder it gets by SPECKS 100: 1 / (1 - this) */
#define KW_GAP 0.035f                     /* SOFT at most: this much of the hit, over the share of it that is gap */
typedef struct {
    uint32_t nz;
    float left, e, a, l, r, soft, crack; /* soft: the most SOFT may be, in seconds. crack: the one that falls on the strike, still to come */
    p_svf_k k, h;
    p_svf f, g;
    uint8_t dry;                         /* the hiss swelled after the filter, not before it (no SPECKS) */
} kv_wall;

static void kv_wall_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_wall *w = (kv_wall *)s;
    (void)e;
    w->a = h->vel;
    w->left = h->len * 0.01f * v[KW_LENGTH];
    w->soft = v[KW_LENGTH] < 100.0f ? KW_GAP * h->len / (P_SR * (1.0f - 0.01f * v[KW_LENGTH])) : 1e6f;
    w->crack = h->vel * (0.35f + 0.35f * k_hash(h->n, h->col, 47u));
    p_pan(k_side(h, v[KW_WIDE], 47u), &w->l, &w->r);
}

static int kv_wall_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_wall *w = (kv_wall *)s;
    uint32_t i;
    float up, sp = 0.01f * v[KW_SPECKS], lift = 1.0f / (1.0f - KW_LIFT * sp * sp), gr = 1.0f + 0.1f * v[KW_GRIT], y, x, to;
    float lev = p_sqrt(1500.0f / (v[KW_TONE] + 200.0f));
    if (w->left <= 0.0f && w->e < 1e-5f)
        return 0;
    x = 0.0005f * v[KW_SOFT] + 0.0004f;
    up = 1.0f - p_fall(x < w->soft ? x : w->soft);
    p_svf_set(&w->k, k_open(e, v[KW_TONE]), 0.1f * v[KW_RESO]);
    p_svf_set(&w->h, v[KW_THIN], 0.7f);
    if (w->dry && sp > 0.0f) {           /* SPECKS came up in mid-sound: what the filters still hold has not been turned down yet */
        w->f.s1 *= w->e, w->f.s2 *= w->e;
        w->g.s1 *= w->e, w->g.s2 *= w->e;
    }
    w->dry = sp <= 0.0f;
    for (i = 0; i < n; i++) {
        to = w->left > 0.0f ? w->a : 0.0f;
        w->left -= 1.0f;
        w->e += (to - w->e) * up;
        x = p_noise(&w->nz);
        y = (1.0f - sp) * x;
        if (sp > 0.0f) {                 /* the hiss swells, a crack does not */
            y = y * w->e + KW_CRACK * sp * w->crack;
            if (to > 0.0f && (float)(w->nz >> 8 & 0xFFFFu) < KW_OFTEN * sp)
                y += KW_CRACK * sp * to * x * (0.15f + 0.85f * x * x);
        }
        w->crack = 0.0f;                 /* on its strike or not at all */
        y = p_svf_run(&w->g, &w->h, p_svf_run(&w->f, &w->k, y).lp).hp * lev;
        y = p_soft(gr * y) * (sp > 0.0f ? lift : w->e);
        l[i] += y * w->l;
        r[i] += y * w->r;
    }
    return 1;
}

/* ------------------------------------------------------------------- STRINGS ---
 * UNDERPASS's bowed strings, NOCTURNAL's reach and SWEATBOX's drone: up to four notes, two saws each a hair apart, shut in */
enum { KS_TUNE, KS_CHORD, KS_TONE, KS_APART, KS_SWELL, KS_FADE, KS_LEAN, KS_LENGTH };
#define KS_CHORDS 7
static const char *const KS_NAME[KS_CHORDS] = { "ONE", "FIFTH", "OCTAVE", "MINOR", "SUS", "WIDE", "LOW 7" };
static const int8_t KS_NOTE[KS_CHORDS][4] = { { 0, -99, -99, -99 }, { 0, 7, -99, -99 }, { 0, 12, -99, -99 }, { 0, 7, 15, -99 }, { 0, 5, 7, 12 }, { 0, 7, 12, 19 }, { 0, 7, 10, 15 } };
typedef struct {
    uint32_t p[4][2];
    float f, to, e, a, left;
    p_svf_k k;
    p_svf fl, fr;
} kv_strings;

static void kv_strings_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_strings *t = (kv_strings *)s;
    uint32_t i;
    (void)e;
    t->to = h->hz * k_semis(v[KS_TUNE]);
    if (K_GLIDES(h)) t->f = t->to;
    if (t->e < 1e-4f || t->f <= 0.0f) {
        t->f = t->to;
        if (!t->p[1][0])
            for (i = 0; i < 4u; i++) {   /* never all in step */
                t->p[i][0] = i * 0x35A71000u;
                t->p[i][1] = i * 0x5B3D2000u + 0x40000000u;
            }
    }
    t->a = h->vel;
    t->left = h->len * 0.01f * v[KS_LENGTH];
}

static int kv_strings_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_strings *t = (kv_strings *)s;
    const int8_t *c = KS_NOTE[(uint32_t)(v[KS_CHORD] - 1.0f) % KS_CHORDS];
    uint32_t i, j, in[4][2], m = 0;
    float up = 1.0f - p_fall(0.0005f * v[KS_SWELL] + 0.0005f), dn = 1.0f - p_fall(0.0005f * v[KS_FADE] + 0.0005f), ap = p_exp2(v[KS_APART] * (1.0f / 2400.0f)), a, b, to;
    if (t->left <= 0.0f && t->e < 1e-5f)
        return 0;
    t->f += (t->to - t->f) * 0.006f;
    for (j = 0; j < 4u && c[j] > -99; j++, m++) {
        a = K_BENT(e, t->f) * k_semis((float)c[j]);
        in[j][0] = p_hz(a * ap);
        in[j][1] = p_hz(a / ap);
    }
    p_svf_set(&t->k, k_open(e, v[KS_TONE] * p_exp2(0.02f * v[KS_LEAN] * e->bright)), 0.8f);
    for (i = 0; i < n; i++) {
        a = b = 0.0f;
        for (j = 0; j < m; j++) {
            t->p[j][0] += in[j][0];
            t->p[j][1] += in[j][1];
            a += k_saw(t->p[j][0]);
            b += k_saw(t->p[j][1]);
        }
        to = t->left > 0.0f ? t->a : 0.0f;
        t->left -= 1.0f;
        t->e += (to - t->e) * (to > t->e ? up : dn);
        l[i] += p_svf_run(&t->fl, &t->k, 0.3f * (a + 0.4f * b)).lp * t->e;
        r[i] += p_svf_run(&t->fr, &t->k, 0.3f * (b + 0.4f * a)).lp * t->e;
    }
    return 1;
}
#endif
