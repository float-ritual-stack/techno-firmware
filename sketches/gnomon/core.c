/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "TEMPO", "RUMBLE", "MURK", "LINK" };
const float SK_DEF[] = { 0.2f, 0.5f, 0.5f, 0.5f };

/* the stones: how hard each is struck, 0 none */
static const float KICK[GN_SLOTS] = {
    [0] = 1.0f, [4] = 1.0f, [8] = 1.0f, [12] = 1.0f, [16] = 1.0f, [20] = 1.0f, [24] = 1.0f, [28] = 1.0f,
};
static const float MURK[GN_SLOTS] = {
    [3] = 0.8f, [6] = 0.5f, [9] = 0.9f, [14] = 0.6f, [19] = 0.8f, [22] = 0.5f, [25] = 0.9f, [30] = 0.4f,
};

#define SLOT 134217728u                  /* a 32nd of a turn */
#define SWING 14763950u                  /* 0.11 of a place: how late the odd ones stand */
#define F1 43.6535f

/* 2^x for the small x of a glide's step. Not p_exp2: just under 0 that is 0.00075 low, which a glide applied every sample
 * multiplies up (the kick fell to 2 Hz in 100 ms instead of resting at 45) */
static float step2(float x) { return 1.0f + x * (0.6931472f + x * 0.2402265f); }

static float mix(float a, float b, float t) { return a + (b - a) * t; }

/* the room: noise that darkens and dies over 1.1 s, always the same, whatever the seed. This noise was picked out of 2000
 * for having no hole where the kick lives (43 to 60 Hz) and no peak over it (70 to 130 Hz) */
static void room_make(float *ir)
{
    uint32_t i, z = 1966u;
    float y = 0.0f, e = 0.0f, g;
    for (i = 0; i < GN_TAPS; i++) {
        float x = (float)i / (float)GN_TAPS, l = 1.0f - x, k = 1.0f - mix(0.2f, 0.03f, x);
        k *= k; k *= k; k *= k; k *= k; k *= k;   /* 32 samples' worth of its one-pole */
        y += (p_noise(&z) - y) * (1.0f - k);
        ir[i] = y * l * l * l * p_sqrt(p_sqrt(l));
        e += ir[i] * ir[i];
    }
    g = 0.75f / p_sqrt(e);
    for (i = 0; i < GN_TAPS; i++)
        ir[i] *= g;
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    uint32_t i;
    sk_zero(c, sizeof *c);
    c->ir = mem;
    c->hist = mem + GN_TAPS;
    room_make(c->ir);
    for (i = 0; i < 2u * GN_TAPS; i++)
        *(volatile float *)&c->hist[i] = 0.0f;
    c->k_nz = seed;
    c->k_n = 1u << 30;
    c->duck = c->duck_to = 1.0f;
    c->duck_i = 0.76f / (0.2f * P_SR);
    p_svf_set(&c->dk1, 400.0f, 0.541f);  /* before the room's slow rate: 24 dB an octave */
    p_svf_set(&c->dk2, 400.0f, 1.307f);
    p_svf_set(&c->rk0, 34.0f, 0.71f);
    p_svf_set(&c->rk1, 130.0f, 1.08f);
    p_svf_set(&c->rk2, 105.0f, 1.10f);
    p_svf_set(&c->top_k, 560.0f, 1.07f);
    p_svf_set(&c->low_k, 105.0f, 1.08f);
    for (i = 0; i < GN_VOICES; i++)
        c->v[i].hz = c->v[i].hz_to = 2.0f * F1;
    for (k = 0; k < SK_NK; k++)
        sk_set(c, k, SK_DEF[k]);
    c->send = c->send_t;
    c->rum = c->rum_t;
    c->link = c->link_t;
    c->wide = c->wide_t;
    c->lev = c->lev_t;
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k < 0 || k >= SK_NK)
        return;
    c->knob[k] = v;
    if (k == GN_TEMPO) {                 /* 70 .. 140: 84 at 0.20, 98 at 0.40 */
        float bpm = 70.0f + 70.0f * v, x = 130.0f / bpm;
        c->beat_s = 60.0f / bpm;
        c->inc = p_inc(P_TURN / (8.0f * c->beat_s * P_SR));
        c->slow = p_clamp(x * p_sqrt(p_sqrt(x)), 0.88f, 2.0f);
        p_lfo_period(&c->sway, 52.0f * c->beat_s, P_SR / (float)GN_CTRL);
        c->link_d = p_fall(0.5f * c->beat_s);
    } else if (k == GN_RUMBLE) {         /* never none: a floor that is only felt, to one that swallows the bar */
        c->send_t = 0.9f * 3.2f * mix(0.3f, 1.45f, v);
        c->rum_t = 0.28f * p_exp2(2.4f * (v - 0.5f));
    } else if (k == GN_MURK) {           /* buried and shut, to near and half open */
        c->wide_t = p_exp2(2.0f * (v - 0.5f));
        c->lev_t = p_exp2(2.4f * (v - 0.5f));
    } else {
        c->link_t = v;
    }
}

static void kick(sk_core *c, float vel)
{
    c->k_ph = 0;
    c->k_n = 0;
    c->k_f = 227.5f;
    c->k_m1 = step2(-1.9586f / (0.035f * P_SR));   /* 227.5 to 58.5 Hz */
    c->k_m2 = step2(-0.3785f / (0.165f * P_SR));   /* 58.5 to 45 */
    c->k_amp = 0.95f * vel;
    c->k_e = 1.0f;
    c->k_d = p_fall(0.082f * (c->slow < 1.0f ? c->slow : 0.6f + 0.4f * c->slow));
    c->k_c = 0.2f * vel;
    c->k_cd = p_fall(0.002f);
    c->duck_to = 0.24f;
    c->link_hit = 1.0f;
}

static float kick_run(sk_core *c)
{
    float y, n;
    if (c->k_n >= 1u << 30)
        return 0.0f;
    c->k_n++;
    if (c->k_n < 1544u)
        c->k_f *= c->k_m1;
    else {
        if (c->k_n < 8820u)
            c->k_f *= c->k_m2;
        c->k_e *= c->k_d;
    }
    c->k_ph += p_hz(c->k_f);
    y = p_sin(c->k_ph) * c->k_amp * c->k_e;
    if (c->k_n < 88u)
        y *= (float)c->k_n * (1.0f / 88.0f);
    n = p_op_hp(&c->k_hp, 0.269f, p_noise(&c->k_nz)) * c->k_c;   /* over 2.2 kHz */
    c->k_c *= c->k_cd;
    if (c->k_e < 1e-6f)
        c->k_n = 1u << 30;
    return 1.31f * p_soft(y) + n;
}

static void murk(sk_core *c, uint32_t s, float vel)
{
    gn_voice *v = &c->v[c->vi];
    uint32_t s16 = s & 15u;
    float len = (0.36f + 0.3f * vel) * c->slow * 1.57f, semi = s16 == 14u ? -2.0f : s16 == 9u ? 3.0f : 0.0f, bend = 0.0f;
    c->vi = (c->vi + 1u) % GN_VOICES;
    if ((s & 7u) == 6u)
        bend = s > 16u ? -2.0f : 3.0f;
    v->hz = 2.0f * F1 * p_exp2(semi * (1.0f / 12.0f));
    v->hz_to = v->hz * p_exp2(bend * (1.0f / 12.0f));
    v->hz_k = step2(bend * (1.0f / 12.0f) * (float)GN_CTRL / (0.2f * P_SR));   /* there in 200 ms */
    v->amp = 0.5f * vel + 0.14f;
    v->at = 0.0f;
    v->ak = 1.0f / (0.055f * P_SR);      /* it leans in: no pluck */
    v->dk = p_fall(len * (1.0f / 8.4f));
    v->fall = 1.0f;
    v->vel = vel;
}

/* what moves slowly, and the room's next sample */
static void tick(sk_core *c)
{
    uint32_t i;
    float sway, y = 0.0f;
    const float *h;
    p_lfo_tick(&c->sway);
    sway = 0.5f + 0.5f * p_lfo_sin(&c->sway);
    c->open = mix(sway, 1.6f * c->link_env, c->link);
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float fc = (80.0f + 390.0f * c->open * c->open + 90.0f * v->vel) * c->wide;
        if (v->hz_k > 1.0f ? v->hz < v->hz_to : v->hz > v->hz_to)
            v->hz *= v->hz_k;
        v->fall *= 0.9836f;              /* some 45 ms */
        p_svf_set(&v->k, fc * (0.75f + 0.95f * v->fall), 1.78f);
    }
    p_svf_set(&c->bed_k, (90.0f + 520.0f * c->open * c->open) * c->wide, 1.33f);
    /* the room: newest first, in one run */
    c->w = c->w ? c->w - 1u : GN_TAPS - 1u;
    c->hist[c->w] = c->hist[c->w + GN_TAPS] = c->dry;
    h = c->hist + c->w;
    for (i = 0; i < GN_TAPS; i += 4u)
        y += c->ir[i] * h[i] + c->ir[i + 1u] * h[i + 1u] + c->ir[i + 2u] * h[i + 2u] + c->ir[i + 3u] * h[i + 3u];
    c->room_i = (y - c->room) * (1.0f / (float)GN_CTRL);
}

static float saw(uint32_t ph) { return (float)(int32_t)ph * (1.0f / 2147483648.0f); }

static float murk_run(sk_core *c)
{
    uint32_t i;
    float y = 0.0f, bed;
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float t, x;
        if (v->amp < 1e-6f)
            continue;
        v->ph += p_hz(v->hz);
        v->ph2 += p_hz(v->hz * 1.00405f);
        t = saw(v->ph2);
        t = t < 0.0f ? -2.0f * t - 1.0f : 2.0f * t - 1.0f;
        x = p_svf_run(&v->f, &v->k, saw(v->ph) + t).lp;
        x = 1.13f * p_soft(1.4f * x);
        if (v->at < 1.0f)
            v->at += v->ak;
        else
            v->amp *= v->dk;
        y += x * v->amp * (v->at < 1.0f ? v->at : 1.0f);
    }
    y = p_svf_run(&c->low_f, &c->low_k, p_svf_run(&c->top_f, &c->top_k, y).lp).hp;
    c->bed_ph[0] += p_hz(F1);
    c->bed_ph[1] += p_hz(F1 + 0.25f);
    c->bed_ph[2] += p_hz(65.5f);
    bed = saw(c->bed_ph[0]) + saw(c->bed_ph[1]) + saw(c->bed_ph[2]);
    bed = p_svf_run(&c->bed_f, &c->bed_k, bed).lp;
    return y + 0.12f * bed;
}

/* the blade has just crossed a stone of this ring: which one, or -1 */
static int struck(uint32_t rel, uint32_t inc)
{
    uint32_t s = rel / SLOT, at = s * SLOT + (s & 1u ? SWING : 0u);
    return rel - at < inc ? (int)s : -1;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float k, r, m, y;
        int s;
        if ((s = struck(c->blade - c->a_kick, c->inc)) >= 0 && KICK[s] > 0.0f)
            kick(c, KICK[s]);
        if ((s = struck(c->blade - c->a_murk, c->inc)) >= 0 && MURK[s] > 0.0f)
            murk(c, (uint32_t)s, MURK[s]);
        c->blade += c->inc;
        c->send += (c->send_t - c->send) * 0.001f;
        c->rum += (c->rum_t - c->rum) * 0.001f;
        c->link += (c->link_t - c->link) * 0.001f;
        c->wide += (c->wide_t - c->wide) * 0.001f;
        c->lev += (c->lev_t - c->lev) * 0.001f;
        c->link_hit *= c->link_d;
        c->link_env += (c->link_hit - c->link_env) * 0.0004f;   /* it opens in some 60 ms */
        c->duck_to = c->duck_to < 1.0f ? c->duck_to + c->duck_i : 1.0f;
        c->duck += (c->duck_to - c->duck) * 0.015f;   /* 1.5 ms: no click of its own under the kick's */

        k = kick_run(c);
        c->dry = p_svf_run(&c->d2, &c->dk2, p_svf_run(&c->d1, &c->dk1, k).lp).lp;
        if (c->ct == 0)
            tick(c);
        if (++c->ct >= GN_CTRL)
            c->ct = 0;
        c->room = p_tidy(c->room + c->room_i);
        r = p_svf_run(&c->r0, &c->rk0, c->room * c->send).hp;   /* nothing under the kick's floor to drive */
        r = p_svf_run(&c->r1, &c->rk1, r).lp;
        r = p_svf_run(&c->r2, &c->rk2, p_soft(3.0f * r)).lp;
        m = murk_run(c);

        c->t_kick = 0.95f * k;
        c->t_rum = c->duck * c->rum * r;
        c->t_murk = (1.0f - (1.0f - c->duck) * (1.0f - 0.45f * c->link)) * c->lev * m;   /* linked, it opens under the kick rather than leave */
        y = p_dc_run(&c->dc, c->t_kick + c->t_rum + c->t_murk);
        lr[2u * i] = lr[2u * i + 1u] = 0.72f * p_soft(1.247f * y);
    }
}

int sk_step(const sk_core *c) { return (int)(c->blade / SLOT & 15u); }
