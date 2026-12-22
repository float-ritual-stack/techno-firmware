/* SPDX-License-Identifier: MPL-2.0 */
/* studies/sludge/sludge.h - SLUDGE: a low grind that oozes up out of the floor and takes its time to go, after
 * T. Raumschmiere's Zartbitter and Bittersuess. The darkness is made inside it: a sine-based source with two soft
 * partials (no saw anywhere), a dirt path that is high-passed off the fundamental, driven through an asymmetric
 * saturation whose bias sags with what it has made lately, rotted by a damped comb tuned to the note, and only
 * then filtered dark and high-passed steeply off the fundamental again; beside it a clean sine sub on the same phase
 * that owns the bottom, centred, and ducked by the kick. Nobody has heard it.
 *
 * Signal flow (a sample):
 *   phase    one 32-bit phase, never reset (continuous through every strike); pitch = DEPTH's note, a slow walk
 *            (12 cents) and a pitch envelope: a scoop up from 45 cents below on each strike
 *   source   sin(f) + h2 sin(2f) + h3 sin(3f), the partials' levels on their own walks and on the BLOOM envelope
 *   env      the amplitude: a gate set to the strike's velocity and falling exponentially, through two one-poles: a
 *            rounded, S-shaped emergence and a long fall; a strike rises from wherever it stands
 *   five more envelopes, each its own shape, all struck together: a rise to the strike's velocity (a one-pole aimed
 *            past it, so it gets there in a set time and turns at once), then a fall at its own rate, smoothed over 30 ms;
 *            OOZE scales all their times together (att, dec: the note's own rise and fall):
 *            DRIVE  the grind: peaks after the note and leaves well before it (rise 1.5 att + 30 ms, fall 0.45 dec)
 *            LIGHT  the dark filter's lift: in latest, out first (rise 2.5 att + 50 ms, fall 0.3 dec)
 *            BLOOM  the partials: in soon, out at mid-tail (rise 1.2 att + 20 ms, fall 0.6 dec)
 *            ROT    the comb's gain: gathers late and lingers (rise 2 att + 80 ms, fall 0.8 dec)
 *            SEND   the space: in slowly and outlasts the note (rise 3 att + 0.3 s, fall 1.6 dec): the tail is wetter
 *   dirt     source x env, two one-pole high-passes at 1.6 f, x drive (GRIND^1.5 x DRIVE) + bias - sag -> p_soft
 *            (lopsided by its bias); a make-up after it holds the dirt within some 1 dB over GRIND (it moves the grit,
 *            not the level)
 *   sag      two 4 Hz one-poles of the saturator's output (what it made over the last quarter second), subtracted from
 *            its bias: a slow memory, not an audio-rate feedback (41 Hz comes back through it at some -40 dB)
 *   rot      after the saturator, a comb: a delay of half the note's period (pool), detuned by a walk, fed back through a
 *            60 Hz high-pass and a 1.1 kHz one-pole (damping inside the feedback), so its peaks sit on 2f, 4f, 6f and its
 *            troughs on f, 3f, 5f. The feedback is under 0.9 and every filter in the loop has a gain of at most 1: it
 *            rings and cannot howl, whatever GRIND does. CORRODE's quarters each roughly double its ring; the comb's
 *            power gain on a flat input (1 / (1 - fb^2)) is taken back, so it moves the colour and not the level
 *   dark     DC blocker; a zero-delay state-variable low-pass at OPEN's corner, 2.4 .. 13.6 times the note (99 .. 560 Hz
 *            on E1), lifted an octave by LIGHT (Q 0.75, rising to 1.6 over OPEN's top half), a one-pole at twice it; then the bottom left to the sub: a 4th-order
 *            Butterworth high-pass at 1.8 f and a notch on f (Q 1.5), all zero-delay sections tuned every tick, so the f
 *            the saturation makes again (3f - 2f, in phase with the sub) stays some 50 dB under the sub
 *   space    the dirt above a 150 Hz one-pole, through two Schroeder all-passes (4.3 and 7.1 ms, gain 0.55, their
 *            lengths walking) into the side only: L = mid + side, R = mid - side. The centre is the dirt itself, exactly
 *            (it cancels to nothing in the side's sum), and the side is diffused, flat in magnitude (no comb), at SEND's
 *            level, ducked by the kick
 *   sub      sin(f) x env rounded by an 8 ms one-pole, mono, WEIGHT's level, ducked by the kick
 *   kick     sludge_kick (from a sketch) or, until it is called, the study's own 122 BPM clock (the lab's kick): the sub
 *            down by up to 15 dB, the dirt by 4 dB and the side by 8 dB more, in some 4 ms (two one-poles: no click
 *            in the highs) and back over some 110 ms
 * Plain C, single precision, no libm, no libc, no malloc; every coefficient from s->sr (it runs at 44.1 and 88.2 kHz),
 * everything slow ticked every 16 samples and timed in seconds, so any block size gives the same audio. */
#ifndef SLUDGE_H
#define SLUDGE_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#define SLUDGE_TITLE "SLUDGE"
#define SLUDGE_WHAT "A low grind that oozes up out of the floor and takes its time to go: dirt that sags and rots, " \
                    "a clean sub under it, centred and ducked by the kick, on the same unbroken phase."
#define SLUDGE_HOW "A sine and two soft partials on one unbroken phase; the dirt high-passed off the fundamental, driven " \
                   "into a lopsided saturation whose bias sags, rotted by a damped comb tuned to the note, then a dark " \
                   "low-pass and a steep high-pass; six envelopes, each with its own onset and ending; the side diffused " \
                   "by two all-passes around a centre that stays; a clean sine sub beside it."
#define SLUDGE_NP 6
#define SLUDGE_MEM(sr) ((long)((sr) * 0.0305f) + 32)
#define SLUDGE_HAS_TRIGGER 1
#define SLUDGE_HAS_DRY 1
#define SLUDGE_HAS_2X 1
#define SLUDGE_TOP_HZ 8000.0f
#define SLUDGE_OPS 170
#define SLUDGE_OPS_HOW "phase and three sines 27, the kick's clock 2, envelopes and kick duck 11, sub 3, input " \
                       "high-passes 6, drive/saturation and sag 16, rot (interpolated read, two filters, write, gain) 13, " \
                       "DC 3, SVF low-pass and one-pole 12, two SVF high-passes and the notch 31, space (a one-pole, two " \
                       "all-passes with interpolated reads, the side's gain) 23, out 8; the tick every 16 samples some 210 " \
                       "(14 a sample). Divisions are not in the count: one a sample (p_soft) and some 14 a tick (about 1 a " \
                       "sample), perhaps 15..30 cycles a sample more on an FPU with a slow divide"

static const char *const SLUDGE_PNAME[SLUDGE_NP] = { "grind", "corrode", "depth", "ooze", "open", "weight" };
static const float SLUDGE_PDEF[SLUDGE_NP] = { 0.45f, 0.50f, 0.2941f, 0.55f, 0.45f, 0.60f };
static const char *const SLUDGE_PDOES[SLUDGE_NP] = {
    "the drive into the lopsided saturation, clean .. ground down",
    "the damped comb on the note's even harmonics, dry .. a long rotting ring",
    "the note, B0 31 Hz .. E2 82 Hz (E1 at the default)",
    "every envelope's time: rise 40 ms .. 1 s, fall 0.5 .. 4.6 s",
    "the dark low-pass's corner, 2.4 .. 13.6 x the note (99 .. 560 Hz on E1; resonant over the top half), an octave up in the body",
    "the clean sub under the dirt, none .. heavy",
};

#define SLUDGE_TICK 16
#define SLUDGE_NW 7                       /* walks: pitch, drive, h2, h3, loop detune, first all-pass, second all-pass */
#define SLUDGE_NE 5                       /* the control envelopes: drive, light, bloom, rot, send */
#define SLUDGE_BPM 122u                   /* the study's own kick clock, until sludge_kick is called */

typedef struct { float a, b, tgt, c; int32_t left, per; } sludge_walk;

typedef struct {
    float sr, par[SLUDGE_NP], to[SLUDGE_NP];
    p_rng rng;
    sludge_walk w[SLUDGE_NW];
    float *la, *ma, *mb;                  /* the loop's delay, the two all-passes' delays (pool) */
    int32_t na, nma, nmb, ia, iaa, iab;
    uint32_t ph, inc, ck, ck_per;
    int dry, tick, clock;
    float gate, e1, env, envc, vel, scoop, ooze_at, grind_at, g15, mk;
    float eg[SLUDGE_NE], ey[SLUDGE_NE], ez[SLUDGE_NE], eup[SLUDGE_NE], efall[SLUDGE_NE], ekz;
    int erise[SLUDGE_NE];
    float fall, ka, kc, kscoop, kpar;
    float h2, h3, hp_c, gd, bias, off, fb, sag_k, sag_c;
    float hp1, hp2, sag1, sag2, dc_x, dc_y, dc_r, lp_l, hp_l, lc_l, hc_l, la_d;
    float s1, s2, a1, a2, a3, op, opc;
    float ha1, ha2, ha3, hk1, hb1, hb2, hb3, hk2, na1, na2, na3, nk, t1, t2, t3, t4, t5, t6;
    float sp_c, sp_x, ap_g, da, db, side_g;
    float kg, kfall, kd0, kd, kdc, fbn;
    float wsub, wdirt;
} sludge_t;

/* 2^x for x in -60..60, to some 2e-7: the whole part by halving or doubling, the rest (within half of one) by e^t's
 * series to t^6; continuous where the whole part changes (p_exp2 jumps some 1.3 cents there) */
static inline float sludge_exp2(float x)
{
    float t, y;
    int n;
    x = x > -60.0f ? (x < 60.0f ? x : 60.0f) : -60.0f;
    n = (int)(x + (x >= 0.0f ? 0.5f : -0.5f));
    t = (x - (float)n) * 0.69314718f;
    y = 1.0f + t * (1.0f + t * (0.5f + t * (0.16666667f + t * (0.041666668f + t * (0.0083333338f + t * 0.0013888889f)))));
    while (n > 0) { y *= 2.0f; n--; }
    while (n < 0) { y *= 0.5f; n++; }
    return y;
}

/* 1 - e^(-x): a Pade (3,3) of e^(-x) up to 1 (measured: under 4e-6 absolute there, under 1e-7 relative at the
 * tiny steps of slow one-poles, where 1 - p_exp2 is wholly wrong), beyond it from sludge_exp2 */
static inline float sludge_1me(float x)
{
    float x2;
    if (!(x > 0.0f))
        return 0.0f;
    if (x > 1.0f)
        return 1.0f - sludge_exp2(-1.442695f * x);
    x2 = x * x;
    return x * (1.0f + x2 * (1.0f / 60.0f)) / (1.0f + 0.5f * x + x2 * (0.1f + x * (1.0f / 120.0f)));
}
/* a one-pole's step for a time constant in seconds, at this rate */
static inline float sludge_k(float secs, float sr)
{
    float n = secs * sr;
    return n > 1.0f ? sludge_1me(1.0f / n) : 1.0f;
}
/* a one-pole's step for a corner in Hz at this rate */
static inline float sludge_kh(float hz, float sr) { return sludge_1me(6.2831853f * p_clamp(hz / sr, 0.0f, 0.45f)); }

/* a value from outside into 0..1; a NaN to 0 (p_clamp lets one through) */
static inline float sludge_unit(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }

/* a smooth random walk: a target drawn every per x (0.6..1.4) samples, through two one-poles (no corner, no wobble) */
static inline void sludge_walk_init(sludge_walk *w, p_rng *r, float secs, float sr)
{
    w->per = (int32_t)(secs * sr);
    w->tgt = w->a = w->b = 2.0f * p_rndf(r) - 1.0f;
    w->left = (int32_t)((float)w->per * (0.6f + 0.8f * p_rndf(r)));
    w->c = sludge_kh(1.0f / secs, sr / (float)SLUDGE_TICK);
}
static inline float sludge_walk_tick(sludge_walk *w, p_rng *r)
{
    w->left -= SLUDGE_TICK;
    if (w->left <= 0) {
        w->tgt = 2.0f * p_rndf(r) - 1.0f;
        w->left += (int32_t)((float)w->per * (0.6f + 0.8f * p_rndf(r)));
    }
    w->a = p_tidy(w->a + w->c * (w->tgt - w->a));
    w->b = p_tidy(w->b + w->c * (w->a - w->b));
    return w->b;
}

/* tan(pi f / sr), held under 0.43 of the rate (the zero-delay filter's g), at this rate */
static inline float sludge_g(float hz, float sr)
{
    float x = 3.14159265f * hz / sr, x2;
    x = p_clamp(x, 0.0f, 1.35f);
    x2 = x * x;
    return x * (15.0f - x2) / (15.0f - 6.0f * x2);
}

/* a delay's read, d samples back (1 .. n-2), linear between two */
static inline float sludge_read(const float *buf, int32_t n, int32_t w, float d)
{
    int32_t i = (int32_t)d;
    float f = d - (float)i;
    int32_t j = w - i, k;
    if (j < 0) j += n;
    k = j - 1;
    if (k < 0) k += n;
    return buf[j] + f * (buf[k] - buf[j]);
}

/* a Schroeder all-pass, d samples long (read before the write) */
static inline float sludge_ap(float *buf, int32_t n, int32_t *w, float d, float g, float x)
{
    float vd = sludge_read(buf, n, *w, d - 1.0f), v = p_tidy(x + g * vd);
    *w = *w + 1 >= n ? 0 : *w + 1;
    buf[*w] = v;
    return vd - g * v;
}

static inline void sludge_set(sludge_t *s, int p, float v)
{
    if (p < 0 || p >= SLUDGE_NP)
        return;
    s->to[p] = sludge_unit(v);
}

/* the envelopes' times, from OOZE (only when it moved) */
static inline void sludge_times(sludge_t *s, float ooze)
{
    static const float up[SLUDGE_NE] = { 1.5f, 2.5f, 1.2f, 2.0f, 3.0f }, up0[SLUDGE_NE] = { 0.03f, 0.05f, 0.02f, 0.08f, 0.3f };
    static const float dn[SLUDGE_NE] = { 0.45f, 0.30f, 0.60f, 0.80f, 1.6f };
    float att = 0.040f * sludge_exp2(4.6f * ooze), dec = 0.50f * sludge_exp2(3.2f * ooze), csr = s->sr / (float)SLUDGE_TICK;
    int i;
    /* a two-pole rise reads 10->90% in some 3.4 time constants */
    s->ka = sludge_k(att * (1.0f / 3.4f), s->sr);
    s->fall = 1.0f - sludge_k(dec, s->sr);
    s->kscoop = sludge_k(1.5f * att + 0.02f, csr);
    for (i = 0; i < SLUDGE_NE; i++) {
        s->eup[i] = sludge_k((up[i] * att + up0[i]) * 0.49f, csr);   /* to 1.15 x the peak: there in 2.04 time constants */
        s->efall[i] = 1.0f - sludge_k(dn[i] * dec, csr);
    }
    s->ooze_at = ooze;
}

/* everything slow, every SLUDGE_TICK samples */
static inline void sludge_ctrl(sludge_t *s)
{
    float grind, corrode, depth, ooze, open, weight, wp, wd, wh2, wh3, wl, wa, wb, hz, fc, g, q, ed, el, eb, er, es, gm;
    int i;
    for (i = 0; i < SLUDGE_NP; i++)
        s->par[i] = p_tidy(s->par[i] + s->kpar * (s->to[i] - s->par[i]));
    grind = s->par[0], corrode = s->par[1], depth = s->par[2], ooze = s->par[3], open = s->par[4], weight = s->par[5];
    wp = sludge_walk_tick(&s->w[0], &s->rng);
    wd = sludge_walk_tick(&s->w[1], &s->rng);
    wh2 = sludge_walk_tick(&s->w[2], &s->rng);
    wh3 = sludge_walk_tick(&s->w[3], &s->rng);
    wl = sludge_walk_tick(&s->w[4], &s->rng);
    wa = sludge_walk_tick(&s->w[5], &s->rng);
    wb = sludge_walk_tick(&s->w[6], &s->rng);
    if (ooze != s->ooze_at)
        sludge_times(s, ooze);

    /* the five control envelopes: each gate falls at its own rate, each rises through its own one-pole */
    for (i = 0; i < SLUDGE_NE; i++) {
        if (s->erise[i]) {
            s->ey[i] += s->eup[i] * (1.15f * s->eg[i] - s->ey[i]);
            if (s->ey[i] >= s->eg[i])
                s->ey[i] = s->eg[i], s->erise[i] = 0;
        } else {
            s->ey[i] = p_tidy(s->ey[i] * s->efall[i]);
        }
        s->ez[i] = p_tidy(s->ez[i] + s->ekz * (s->ey[i] - s->ez[i]));
    }
    ed = s->ez[0], el = s->ez[1], eb = s->ez[2], er = s->ez[3], es = s->ez[4];
    s->scoop = p_tidy(s->scoop * (1.0f - s->kscoop));

    /* the kick: a gate falling over some 110 ms; the duck follows it in 3 ms (per sample, below) */
    s->kg = p_tidy(s->kg * s->kfall);

    /* the pitch: DEPTH's note, the walk and the scoop */
    hz = 440.0f * sludge_exp2((23.0f + 17.0f * depth - 69.0f) * (1.0f / 12.0f) + (12.0f * wp + s->scoop) * (1.0f / 1200.0f));
    s->inc = p_inc(hz * (P_TURN / s->sr));

    /* the partials bloom with their own envelope, and walk */
    s->h2 = 0.40f * (0.7f + 0.3f * wh2) * (0.3f + 0.7f * eb);
    s->h3 = 0.22f * (0.6f + 0.4f * wh3) * (0.2f + 0.8f * eb);
    s->hp_c = sludge_kh(1.6f * hz, s->sr);

    /* the drive arrives late and leaves early; the bias is what makes it lopsided */
    if (grind != s->grind_at)            /* grind^1.5: even over the knob (its square root only when it moved) */
    {
        float r = p_sqrt(grind);
        s->g15 = grind * r, s->grind_at = grind;
        s->mk = 1.0f / (0.36f + 0.64f * r);  /* the dirt's make-up: within some 1 dB of one level over the knob */
    }
    s->gd = 1.5f + 22.0f * s->g15 * (0.3f + 0.7f * ed) * (1.0f + 0.2f * wd);
    s->bias = 0.10f + 0.40f * grind;
    s->off = p_soft(s->bias);
    s->sag_k = 0.5f * grind;

    /* the rot: a gain under 0.96 (the loop contracts), CORRODE's quarters each some doubling of the ring */
    gm = 0.90f * (1.0f - sludge_exp2(-3.0f * corrode)) * (1.0f / 0.875f);
    s->fb = gm * (0.25f + 0.75f * er);
    g = s->fb * s->fb;                    /* the comb's power gain on a flat input, 1 / (1 - fb^2), taken back: */
    q = 1.0f - g * (0.5f + 0.125f * g);   /* sqrt(1 - fb^2) by its series and one Newton step (within 1.5%) */
    s->fbn = 0.5f * (q + (1.0f - g) / q);
    s->la_d = p_clamp(0.5f * s->sr / hz * (1.0f + 0.012f * corrode * wl), 2.0f, (float)(s->na - 3));

    /* the dark: OPEN's corner, lifted an octave by LIGHT; its Q rises over OPEN's top half */
    fc = 2.4f * hz * sludge_exp2(2.5f * open + 1.0f * el);
    q = 0.75f + (open > 0.5f ? 1.7f * (open - 0.5f) : 0.0f);
    g = sludge_g(fc, s->sr);
    s->a1 = 1.0f / (1.0f + g * (g + 1.0f / q));
    s->a2 = g * s->a1;
    s->a3 = g * s->a2;
    s->opc = sludge_kh(2.0f * fc, s->sr);

    /* the bottom out again: 4th-order Butterworth at 1.8 f (Q 0.5412 and 1.3066) */
    g = sludge_g(1.8f * hz, s->sr);
    s->hk1 = 1.8477591f;
    s->ha1 = 1.0f / (1.0f + g * (g + s->hk1));
    s->ha2 = g * s->ha1;
    s->ha3 = g * s->ha2;
    s->hk2 = 0.76536686f;
    s->hb1 = 1.0f / (1.0f + g * (g + s->hk2));
    s->hb2 = g * s->hb1;
    s->hb3 = g * s->hb2;
    /* and a notch on f itself (Q 1.5): the saturation makes f again from 3f - 2f, in phase with the sub */
    g = sludge_g(hz, s->sr);
    s->nk = 0.6666667f;
    s->na1 = 1.0f / (1.0f + g * (g + s->nk));
    s->na2 = g * s->na1;
    s->na3 = g * s->na2;

    /* the space: two all-passes whose lengths walk, into the side at SEND's level */
    s->da = 0.0043f * (1.0f + 0.08f * wa) * s->sr;
    s->db = 0.0071f * (1.0f + 0.08f * wb) * s->sr;
    s->side_g = 0.5f * (0.25f + 0.75f * es);
    s->wsub = 0.55f * weight;
    s->wdirt = 0.54f;
}

static inline void sludge_init_sr(sludge_t *s, uint32_t seed, float *mem, float sr)
{
    int i;
    s->sr = sr;
    for (i = 0; i < SLUDGE_NP; i++)
        s->par[i] = s->to[i] = SLUDGE_PDEF[i];
    p_rng_seed(&s->rng, seed * 2654435761u + 0x5106e7u);
    sludge_walk_init(&s->w[0], &s->rng, 4.3f, sr);
    sludge_walk_init(&s->w[1], &s->rng, 6.1f, sr);
    sludge_walk_init(&s->w[2], &s->rng, 3.1f, sr);
    sludge_walk_init(&s->w[3], &s->rng, 5.3f, sr);
    sludge_walk_init(&s->w[4], &s->rng, 2.3f, sr);
    sludge_walk_init(&s->w[5], &s->rng, 3.7f, sr);
    sludge_walk_init(&s->w[6], &s->rng, 2.9f, sr);
    s->na = (int32_t)(sr * 0.0175f) + 8;  /* half of B0's period, 57 cents flat, detuned 1.2% more: 16.9 ms */
    s->nma = (int32_t)(sr * 0.0047f) + 8;
    s->nmb = (int32_t)(sr * 0.0077f) + 8;
    s->la = mem;
    s->ma = mem + s->na;
    s->mb = s->ma + s->nma;
    s->ia = s->iaa = s->iab = 0;
    s->ph = 0;
    s->dry = 0;
    s->tick = 0;
    s->clock = 1;
    s->ck_per = (uint32_t)(sr + 0.5f) * 60u;
    s->ck = s->ck_per;                    /* the clock's first kick on the first sample, as the lab's */
    s->gate = s->e1 = s->env = s->envc = s->vel = s->scoop = 0.0f;
    for (i = 0; i < SLUDGE_NE; i++)
        s->eg[i] = s->ey[i] = s->ez[i] = 0.0f, s->erise[i] = 0;
    s->hp1 = s->hp2 = s->sag1 = s->sag2 = s->dc_x = s->dc_y = s->lp_l = s->hp_l = 0.0f;
    s->s1 = s->s2 = s->op = s->t1 = s->t2 = s->t3 = s->t4 = s->t5 = s->t6 = s->sp_x = 0.0f;
    s->kg = s->kd0 = s->kd = 0.0f;
    s->kpar = sludge_k(0.02f, sr / (float)SLUDGE_TICK);
    s->kc = sludge_k(0.008f, sr);
    s->sag_c = sludge_kh(4.0f, sr);
    s->dc_r = 1.0f - 6.2831853f * 20.0f / sr;
    s->lc_l = sludge_kh(1100.0f, sr);
    s->hc_l = sludge_kh(60.0f, sr);
    s->sp_c = sludge_kh(150.0f, sr);
    s->ap_g = 0.55f;
    s->kfall = 1.0f - sludge_k(0.11f, sr / (float)SLUDGE_TICK);
    s->kdc = sludge_k(0.0015f, sr);
    s->ekz = sludge_k(0.03f, sr / (float)SLUDGE_TICK);
    sludge_times(s, s->par[3]);
    s->grind_at = -1.0f;
    sludge_ctrl(s);                       /* sets everything else from the defaults */
}

static inline void sludge_init(sludge_t *s, uint32_t seed, float *mem) { sludge_init_sr(s, seed, mem, 44100.0f); }

/* a strike: every gate to the velocity (each envelope rises from where it stands), and the scoop */
static inline void sludge_trigger(sludge_t *s, float vel)
{
    int i;
    s->vel = sludge_unit(vel);
    s->gate = s->vel > s->gate ? s->vel : s->gate;
    for (i = 0; i < SLUDGE_NE; i++)
        if (s->vel > s->ey[i])
            s->eg[i] = s->vel, s->erise[i] = 1;
    s->scoop = -45.0f * s->vel;
}

/* the kick, from a sketch: the study's own clock stops for good */
static inline void sludge_kick(sludge_t *s, float vel)
{
    float v = sludge_unit(vel);
    s->clock = 0;
    s->kg = v > s->kg ? v : s->kg;
}

static inline void sludge_dry(sludge_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void sludge_render(sludge_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x, sub, d, u, h, v1, v2, v3, lo, l, r, src, side, kd;
        if (s->tick == 0)
            sludge_ctrl(s);
        s->tick = s->tick + 1 >= SLUDGE_TICK ? 0 : s->tick + 1;
        if (s->clock) {                   /* the lab's kick, counted: every beat at 122 */
            if (s->ck >= s->ck_per) {
                s->ck -= s->ck_per;
                s->kg = 1.0f;
            }
            s->ck += SLUDGE_BPM;
        }

        /* the envelope: an exponential gate through two one-poles; the kick's duck through two 1.5 ms one-poles */
        s->gate = p_tidy(s->gate * s->fall);
        s->e1 = p_tidy(s->e1 + s->ka * (s->gate - s->e1));
        s->env = p_tidy(s->env + s->ka * (s->e1 - s->env));
        s->envc = p_tidy(s->envc + s->kc * (s->env - s->envc));
        s->kd0 = p_tidy(s->kd0 + s->kdc * (s->kg - s->kd0));
        s->kd = p_tidy(s->kd + s->kdc * (s->kd0 - s->kd));
        kd = s->kd;

        /* one unbroken phase: the source and the sub share it */
        s->ph += s->inc;
        x = p_sin(s->ph);
        src = x + s->h2 * p_sin(s->ph << 1) + s->h3 * p_sin(s->ph * 3u);
        sub = s->envc * x * (1.0f - 0.82f * kd);
        src *= s->env;
        if (s->dry) {
            l = r = 0.35f * src;
        } else {
            /* off the fundamental (the sub's), twice */
            s->hp1 = p_tidy(s->hp1 + s->hp_c * (src - s->hp1));
            h = src - s->hp1;
            s->hp2 = p_tidy(s->hp2 + s->hp_c * (h - s->hp2));
            h = h - s->hp2;
            /* drive, lopsided, its bias sagging with what it made lately, the rotting loop fed in after the drive */
            u = s->gd * h + s->bias - s->sag_k * s->sag2;
            d = p_soft(u) - s->off;
            s->sag1 = p_tidy(s->sag1 + s->sag_c * (d - s->sag1));
            s->sag2 = p_tidy(s->sag2 + s->sag_c * (s->sag1 - s->sag2));
            /* the rot: a comb on half the note's period, high-passed and damped inside its feedback */
            d += s->fb * sludge_read(s->la, s->na, s->ia, s->la_d);
            s->hp_l = p_tidy(s->hp_l + s->hc_l * (d - s->hp_l));
            s->lp_l = p_tidy(s->lp_l + s->lc_l * (d - s->hp_l - s->lp_l));
            s->ia = s->ia + 1 >= s->na ? 0 : s->ia + 1;
            s->la[s->ia] = s->lp_l;
            d *= s->fbn;
            /* DC out */
            h = d - s->dc_x + s->dc_r * s->dc_y;
            s->dc_x = d;
            s->dc_y = p_tidy(h);
            /* the dark: a zero-delay low-pass, a one-pole after it */
            v3 = h - s->s2;
            v1 = s->a1 * s->s1 + s->a2 * v3;
            v2 = s->s2 + s->a2 * s->s1 + s->a3 * v3;
            s->s1 = p_tidy(2.0f * v1 - s->s1);
            s->s2 = p_tidy(2.0f * v2 - s->s2);
            s->op = p_tidy(s->op + s->opc * (v2 - s->op));
            /* the bottom left to the sub: two zero-delay high-pass sections */
            v3 = s->op - s->t2;
            v1 = s->ha1 * s->t1 + s->ha2 * v3;
            v2 = s->t2 + s->ha2 * s->t1 + s->ha3 * v3;
            s->t1 = p_tidy(2.0f * v1 - s->t1);
            s->t2 = p_tidy(2.0f * v2 - s->t2);
            lo = s->op - s->hk1 * v1 - v2;
            v3 = lo - s->t4;
            v1 = s->hb1 * s->t3 + s->hb2 * v3;
            v2 = s->t4 + s->hb2 * s->t3 + s->hb3 * v3;
            s->t3 = p_tidy(2.0f * v1 - s->t3);
            s->t4 = p_tidy(2.0f * v2 - s->t4);
            lo = lo - s->hk2 * v1 - v2;
            v3 = lo - s->t6;
            v1 = s->na1 * s->t5 + s->na2 * v3;
            v2 = s->t6 + s->na2 * s->t5 + s->na3 * v3;
            s->t5 = p_tidy(2.0f * v1 - s->t5);
            s->t6 = p_tidy(2.0f * v2 - s->t6);
            lo = (lo - s->nk * v1) * (1.0f - 0.37f * kd);
            /* the space: the dirt above 150 Hz through two all-passes, into the side only */
            s->sp_x = p_tidy(s->sp_x + s->sp_c * (lo - s->sp_x));
            side = sludge_ap(s->ma, s->nma, &s->iaa, s->da, s->ap_g, lo - s->sp_x);
            side = sludge_ap(s->mb, s->nmb, &s->iab, s->db, s->ap_g, side);
            side *= s->side_g * (1.0f - 0.6f * kd);
            l = s->wdirt * s->mk * (lo + side);
            r = s->wdirt * s->mk * (lo - side);
        }
        lr[2 * i] += 0.5f * (l + s->wsub * sub);
        lr[2 * i + 1] += 0.5f * (r + s->wsub * sub);
    }
}

#endif
