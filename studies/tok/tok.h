/* SPDX-License-Identifier: MPL-2.0 */
/* studies/tok/tok.h - TOK: one immaculate wooden click against the murk, the herald before the bugs arrive. A strike
 * gives each of three damped modes, tuned to a piece of wood's inharmonic ratios, its own amplitude, given out over one
 * contact of 0.12 ms (a raised cosine, a hard mallet's, its spectrum at each mode divided out so it rounds the onset and
 * the skirt above the top and moves no mode); a short burst of contact noise (under a millisecond), darkened, goes out
 * beside them: the grain of a hard surface meeting another, the part that says wood and not a sine ping. At one velocity every strike is the same, the grain included (its noise starts from the same place):
 * immaculate is the point, and the repetition makes no apology. The higher a mode, the sooner it dies
 * (frequency-dependent damping, as wood does it), so the click is all knock and no ring. Dry: no echo, no space, no
 * saturation. It is the one precise, brighter thing in a dark sketch, so its brightness is a decision: the top lives in
 * the first few milliseconds only, and KNOCK, WOOD and PITCH are where there is more of it.
 * BED is a murky drone under it, for the contrast alone: 0 at the defaults, so every number at the defaults is the
 * click's own (the lab has no drone context). Nobody has heard it.
 *
 * Why a gain a mode and not one pulse into all three (the review of 2026-12-14): a shared pulse strikes each mode with
 * the pulse's own spectrum at that mode's frequency, and a pulse of finite length has nulls. As KNOCK, the velocity,
 * WOOD's ratios or PITCH moved, the nulls swept across the upper modes (the third mode jumped 20 dB and back twice
 * between KNOCK 0.1 and 0.5), and WOOD's higher ratios walked its upper modes down the pulse's roll-off, so the "slat"
 * had less top than the "block". Now a mode's strike is WOOD's weight for it times a hardness law with no nulls, read at
 * fixed places (the bar's ratios) and with its corner a multiple of the lowest mode, so KNOCK, WOOD and the velocity
 * each move the upper modes one way and PITCH moves none of them against the lowest (until the fade from 8 kHz). WOOD
 * and KNOCK add top, and with it energy: the lowest mode stays where it is, so the whole gets louder as they turn up.
 *
 * Modes in rotation form (x' = rc x - rs y + in, y' = rs x + rc y): the output is the y of each, which starts at 0, so
 * the onset is the modes' own. The coefficients are worked out at a control tick from the study's own rate
 * (tok_init_sr), so the 1x and 2x renders are the same design: the burst's noise is drawn on a 44.1 kHz grid at either
 * rate and read between its points, so the lab's 2x render hears the same grain (drawn a sample at a time at 88.2 kHz it
 * was another noise, and the aliasing estimate read the difference as folding).
 * Plain C, single precision, no libm, no libc, no malloc; slow things counted in samples (a tick every 16). */
#ifndef TOK_H
#define TOK_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#define TOK_TITLE "TOK"
#define TOK_WHAT "One immaculate wooden click against the murk: the herald before the bugs arrive. Dry, short, no ring."
#define TOK_HOW "Three damped modes at wood's inharmonic ratios, each struck with its own amplitude (WOOD's weight times a " \
                "hardness law with no nulls) over a 0.12 ms contact, and a sub-millisecond burst of contact noise, darkened, " \
                "beside them; the higher modes die sooner. A 90 Hz high-pass, mono. BED (0 by default) is a murky drone."
#define TOK_NP 5
#define TOK_NM 3                          /* modes */
#define TOK_MEM(sr) 0
#define TOK_HAS_TRIGGER 1
#define TOK_HAS_DRY 1
#define TOK_HAS_2X 1
#define TOK_TOP_HZ 16000.0f              /* modes fade out before 12 kHz; the contact pulse's first null is at 16.7 kHz, the burst
                                           * two poles at 3.5 kHz and a zero at 22.05 */
#define TOK_OPS 20
#define TOK_OPS_HOW "settled knobs: three modes 5 each (rotation 4, out 1; r folded into the coefficients) and 2 compares " \
                    "each (p_tidy), one high-pass on the mono sum 2, out 2, tick 1: some 40 flops and 6 compares; for 0.12 ms " \
                    "after a strike the contact 13 (a sine, 3 into the modes), for some 3 ms its burst 7 (noise read between " \
                    "points, envelope, two one-poles, out); while BED is up some 28 (two sines, a noise through two one-poles " \
                    "and a high-pass); while a knob moves the coefficients every 16 samples (9 sines, 2 exp2, 3 square roots " \
                    "by 8 Newton steps: 24 divisions, and 6 more), some 40 a sample more"

static const char *const TOK_PNAME[TOK_NP] = { "pitch", "wood", "damp", "knock", "bed" };
static const float TOK_PDEF[TOK_NP] = { 0.35f, 0.55f, 0.35f, 0.55f, 0.0f };
static const char *const TOK_PDOES[TOK_NP] = {
    "the lowest mode, 200 Hz .. 1.6 kHz",
    "hollow block .. hard bar .. thin dry slat (ratios spread, the upper modes louder)",
    "the lowest mode to -40 dB, 15 .. 70 ms (the upper ones sooner)",
    "the mallet: soft (upper modes faint, no grain) .. hard (upper modes up, contact grain); the lowest mode stays",
    "a murky drone under it (E1, a walking fifth, a rumble under 70 Hz), for contrast only: peaks -30 (1/4) .. -18 dBFS",
};

#define TOK_TICK 16
#define TOK_PULSE 0.00012f               /* the contact: a raised cosine of 0.12 ms, a hard mallet's; its first null at 16.7 kHz */

/* three woods (ratios of the modes to the lowest, and the upper modes' weights), morphed by WOOD: 0 the first, 0.5 the
 * second, 1 the third. A hollow block's modes crowd close and low; a free bar's are 1 : 2.756 : 5.404 (Euler-Bernoulli,
 * PASP's bars); a thin dry slat spreads them further and keeps more of the top. The weights are what is heard: each
 * mode's energy against the lowest's is its weight squared times the hardness law's, whatever its ratio (the strike makes
 * up for the shorter ring of a higher mode, and the hardness law is read at the bar's ratios, not the wood's). */
static const float TOK_RAT[3][TOK_NM] = { { 1.0f, 1.52f, 2.31f }, { 1.0f, 2.756f, 5.404f }, { 1.0f, 3.93f, 8.20f } };
static const float TOK_WGT[3][TOK_NM] = { { 1.0f, 0.40f, 0.16f }, { 1.0f, 0.60f, 0.36f }, { 1.0f, 0.85f, 0.70f } };

typedef struct {
    float sr, par[TOK_NP], cur[TOK_NP];   /* the knobs as set, and as smoothed at the tick */
    float mx[TOK_NM], my[TOK_NM];         /* the modes' state */
    float mrc[TOK_NM], mrs[TOK_NM];       /* r cos, r sin: the rotation and its damping in one */
    float mg[TOK_NM];                     /* the fade near the top */
    float mw[TOK_NM];                     /* a strike's gain a mode before the hardness law: WOOD's weight, the ring's make-up */
    float imp[TOK_NM];                    /* a strike's amplitude a mode, given out over the contact pulse */
    uint32_t pph, pinc;                   /* the contact pulse: its phase over half a turn, its step */
    float pht, pleft;                     /* its height (unit area at either rate), and what of its area is still to give */
    int pon, dry;
    float cenv, cdec, cout;               /* the contact burst: its envelope, its fall a sample, its gain out */
    float cpz, clp, cl1, cl2;             /* its last raw noise draw (a zero at 22.05 kHz at either rate), its two one-poles */
    float cn0, cn1, cfr, cacc;            /* the burst's noise: drawn at 44.1 kHz whatever the rate and read between its
                                           * samples, so the 2x render is the same grain (the lab's aliasing reads it) */
    float nsc;                            /* sqrt(sr / 44.1 kHz): the bed's white noise at the same density per Hz at either rate */
    uint32_t cz, cz0;                     /* the burst's noise, and where every strike's begins: each strike's grain is the same */
    uint32_t bph, bph2, binc, binc2;      /* the bed's two sines */
    float bg, bwalk, bw1, bto, bwk;       /* its level (smoothed), the fifth's walk (two poles), its aim, the walk's coefficient */
    float rwalk, rw1, rto;                /* the rumble's level walk, the same way */
    float blp, bl1, bl2, bhx, bhy, bha;   /* the rumble's two one-poles, and a high-pass at 25 Hz after them (no DC) */
    uint32_t btk, rtk, bz;                /* ticks to the walks' next aims; the rumble's noise */
    p_rng rng;
    float hx, hy, ha;                     /* a one-pole high-pass at 90 Hz on the click (mono): the modes' sine-phase start
                                           * leaves a little DC and a skirt under it; the low end is the bed's */
    uint32_t tick;
} tok_t;

static inline float tok_lerp3(const float t[3][TOK_NM], int k, float w)
{
    return w < 0.5f ? t[0][k] + (t[1][k] - t[0][k]) * 2.0f * w : t[1][k] + (t[2][k] - t[1][k]) * (2.0f * w - 1.0f);
}

static inline float tok_f1(float pitch) { return 200.0f * p_exp2(3.0f * pitch); }

/* the modes' coefficients from the smoothed knobs (a tick, never a sample) */
static inline void tok_coefs(tok_t *s)
{
    float f1 = tok_f1(s->cur[0]), w = s->cur[1];
    float t40 = 0.015f * p_exp2(2.2224f * s->cur[2]);   /* 15 .. 70 ms */
    float tau1 = t40 * (1.0f / 4.6052f), top = 0.45f * s->sr;
    int k;
    if (top > 14000.0f)
        top = 14000.0f;
    for (k = 0; k < TOK_NM; k++) {
        float rat = tok_lerp3(TOK_RAT, k, w), f = f1 * rat, tau, n, c, sn, fade, r, q;
        uint32_t ph;
        /* wood: the higher a mode, the shorter it rings */
        q = rat * 0.45f + 0.55f;           /* 1 at the lowest; about rat^0.7 over it */
        tau = tau1 / q;
        n = tau * s->sr;
        if (n < 2.0f)
            n = 2.0f;
        r = 1.0f - 1.0f / n;
        ph = p_inc(p_clamp(f, 20.0f, top) * (P_TURN / s->sr));
        sn = p_sin(ph);
        c = p_sin(ph + 1073741824u);
        n = 1.5f - 0.5f * (c * c + sn * sn);   /* one Newton step of 1/|(c, s)|: the polynomial is within 1e-6 of 1 */
        s->mrc[k] = r * c * n;
        s->mrs[k] = r * sn * n;
        /* a mode near the top fades out (from 8 kHz, gone at 12): nothing above it is the design's */
        fade = f < 8000.0f ? 1.0f : (f > 12000.0f ? 0.0f : (12000.0f - f) * (1.0f / 4000.0f));
        s->mg[k] = fade;
        /* the strike's gain: WOOD's weight, and the shorter ring made up (energy ~ a^2 tau), so the weight is what is heard;
         * and the contact pulse's own spectrum at the mode divided out (a raised cosine of length T: sinc(fT) / (1 - (fT)^2),
         * -6 dB at 8 kHz, held to x4 at most: past that a mode is fading anyway), so the pulse rounds the onset and its
         * skirt above the top, and moves no mode */
        {
            float x = p_clamp(f * TOK_PULSE, 0.0f, 1.9f), pf, d = 1.0f - x * x;
            if (x < 1e-4f)
                pf = 1.0f;
            else if (d < 1e-3f && d > -1e-3f)
                pf = 0.5f;
            else
                pf = p_sin((uint32_t)(x * 2147483648.0f)) / (3.1415927f * x * d);
            pf = pf > 0.25f ? 1.0f / pf : 4.0f;
            s->mw[k] = tok_lerp3(TOK_WGT, k, w) * p_sqrt(q) * pf;
        }
    }
}

static inline void tok_set(tok_t *s, int p, float v)
{
    if (p < 0 || p >= TOK_NP)
        return;
    s->par[p] = p_clamp(v, 0.0f, 1.0f);
}

static inline void tok_init_sr(tok_t *s, uint32_t seed, float *mem, float sr)
{
    int k;
    (void)mem;
    s->sr = sr;
    for (k = 0; k < TOK_NP; k++)
        s->par[k] = s->cur[k] = TOK_PDEF[k];
    for (k = 0; k < TOK_NM; k++)
        s->mx[k] = s->my[k] = s->mrc[k] = s->mrs[k] = s->mg[k] = s->mw[k] = s->imp[k] = 0.0f;
    s->pph = 0;
    s->pleft = 0.0f;
    s->pinc = p_inc(2147483648.0f / (TOK_PULSE * sr));
    s->pht = 2.0f / (TOK_PULSE * sr);   /* a raised cosine's mean is a half */
    s->pon = s->dry = 0;
    s->cenv = s->cout = 0.0f;
    s->cdec = 0.5f;
    s->clp = 1.0f - p_exp2(-1.442695f * 6.2831853f * 3500.0f / sr);   /* the burst's corner: 3.5 kHz, two poles */
    s->cpz = s->cl1 = s->cl2 = 0.0f;
    s->nsc = p_sqrt(sr * (1.0f / 44100.0f));
    s->cn0 = s->cn1 = s->cacc = 0.0f;
    s->cfr = 44100.0f / sr;
    s->cz = s->cz0 = seed * 2654435761u + 0x70C1u;
    s->bph = s->bph2 = 0;
    s->binc = p_inc(41.2034f * (P_TURN / sr));          /* E1 */
    s->binc2 = p_inc(61.7354f * (P_TURN / sr));         /* B1, a fifth over it, walking in and out */
    s->bg = 0.0f;
    s->bwalk = s->bw1 = s->bto = 0.0f;
    s->rwalk = s->rw1 = s->rto = 0.0f;
    s->bwk = (float)TOK_TICK / (sr * 1.5f);             /* each of the walks' two poles: 1.5 s, so some 3 s to arrive */
    s->blp = 1.0f - p_exp2(-1.442695f * 6.2831853f * 70.0f / sr);     /* the rumble: noise under two poles at 70 Hz */
    s->bl1 = s->bl2 = s->bhx = s->bhy = 0.0f;
    s->bha = 1.0f - 6.2831853f * 25.0f / sr;
    s->btk = s->rtk = 0;
    s->bz = seed ^ 0xB0661E5u;
    p_rng_seed(&s->rng, seed ^ 0x70C70C7u);
    s->hx = s->hy = 0.0f;
    s->ha = 1.0f - 6.2831853f * 90.0f / sr;
    s->tick = 0;
    tok_coefs(s);
}

static inline void tok_init(tok_t *s, uint32_t seed, float *mem) { tok_init_sr(s, seed, mem, 44100.0f); }

/* strike. Each mode gets an amplitude of vel times its strike gain times the hardness law H(f) = 1 / (1 + (f / fc)^2),
 * read at the bar's ratios of the lowest mode and divided by its value there, so the lowest mode is struck by vel alone
 * whatever KNOCK or the velocity. The mallet's corner fc rises with KNOCK (1.45 .. 33 times the lowest mode: 600 Hz ..
 * 13.6 kHz at the default pitch; a multiple of it, so PITCH moves the whole and not its balance) and falls with a softer
 * strike (to 0.3 of itself at vel 0), so a ghost is darker as well as quieter; no nulls, so both move the upper modes one
 * way. KNOCK also sets the contact burst: from nothing at 0 to its loudest and shortest at 1. The modes keep ringing
 * under a new strike: amplitudes add, the burst's envelope is lifted, never lowered. */
static inline void tok_trigger(tok_t *s, float vel)
{
    float v = p_clamp(vel, 0.0f, 1.0f), kn = s->par[3], f1 = tok_f1(s->par[0]);
    float fc = 1.45f * f1 * p_exp2(4.5f * kn) * (0.3f + 0.7f * v), h0, tc, a, z0, z1;
    int k;
    if (v <= 0.0f)
        return;
    h0 = f1 / fc;
    h0 = 1.0f + h0 * h0;
    for (k = 0; k < TOK_NM; k++) {
        float x = f1 * TOK_RAT[1][k] / fc;
        s->imp[k] = s->imp[k] * s->pleft + v * s->mw[k] * h0 / (1.0f + x * x);   /* a strike inside the last's 0.12 ms */
    }                                     /* takes over what of the last was still to give, and gives it with its own */
    s->pleft = 1.0f;
    s->pph = 0;
    s->pon = 1;
    /* the contact: 0.6 ms at a soft knock .. 0.15 ms at a hard one (its envelope's 1/e), as loud as KNOCK and the strike */
    tc = 0.0006f * p_exp2(-2.0f * kn);
    s->cdec = 1.0f - 1.0f / (tc * s->sr + 1.0f);
    a = v * kn;
    s->cenv = s->cenv > a ? s->cenv : a;
    s->cz = s->cz0;                       /* immaculate: one grain, every strike (only the velocity changes a strike) */
    z0 = p_noise(&s->cz);
    z1 = p_noise(&s->cz);
    s->cn0 = 0.5f * z0;                   /* the draws averaged in pairs, as in the render */
    s->cn1 = 0.5f * (z1 + z0);
    s->cpz = z1;
    s->cacc = 0.0f;
    s->cout = 5.0f;                       /* out beside them, darkened: the grain itself, in the first millisecond only */
}

static inline void tok_dry(tok_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void tok_render(tok_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    int k;
    for (i = 0; i < n; i++) {
        float ex = 0.0f, l = 0.0f;
        if (s->tick == 0) {               /* the knobs glide (some 3 ms), then the coefficients follow */
            float g = 1.0f - p_exp2(-9.0647f * 50.0f * TOK_TICK / s->sr);
            int moved = 0;
            for (k = 0; k < TOK_NP; k++) {
                float d = s->par[k] - s->cur[k];
                if (d > 1e-5f || d < -1e-5f)
                    s->cur[k] += g * d, moved = 1;
                else if (d != 0.0f)
                    s->cur[k] = s->par[k], moved = 1;
            }
            if (moved)                    /* settled knobs: the coefficients stand */
                tok_coefs(s);
            /* the bed: its level; its fifth and its rumble walking slowly in and out, each a new aim every 3..9 s
             * (never periodic), reached through two poles of 1.5 s, so the walk has no corner when the aim moves */
            s->bg += g * (0.25f * s->cur[4] - s->bg);
            if (s->btk == 0) {
                s->bto = p_rndf(&s->rng);
                s->btk = (uint32_t)(s->sr * (3.0f + 6.0f * p_rndf(&s->rng)) / TOK_TICK);
            } else
                s->btk--;
            if (s->rtk == 0) {
                s->rto = 0.3f + 0.7f * p_rndf(&s->rng);
                s->rtk = (uint32_t)(s->sr * (3.0f + 6.0f * p_rndf(&s->rng)) / TOK_TICK);
            } else
                s->rtk--;
            s->bw1 += s->bwk * (s->bto - s->bw1);
            s->bwalk += s->bwk * (s->bw1 - s->bwalk);
            s->rw1 += s->bwk * (s->rto - s->rw1);
            s->rwalk += s->bwk * (s->rw1 - s->rwalk);
        }
        s->tick = s->tick + 1 >= TOK_TICK ? 0 : s->tick + 1;
        if (s->pon) {                     /* the contact pulse: each mode's amplitude given out over 0.12 ms, raised cosine */
            float h = p_sin(s->pph), e = s->pht * h * h;
            for (k = 0; k < TOK_NM; k++)
                s->mx[k] += s->imp[k] * e;
            ex = s->imp[0] * e;
            s->pleft -= e;
            if (s->pph >= 2147483648u - s->pinc) {
                s->pon = 0;
                s->pleft = 0.0f;
                for (k = 0; k < TOK_NM; k++)
                    s->imp[k] = 0.0f;
            } else
                s->pph += s->pinc;
        }
        if (s->cenv != 0.0f || s->cl2 != 0.0f) {   /* the contact burst: noise under its envelope, a zero at the rate's
                                                    * half and two poles at 3.5 kHz: wood's grain, not a hiss */
            float z = 0.0f, z2;
            if (s->cenv > 1e-6f) {
                z = (s->cn0 + (s->cn1 - s->cn0) * s->cacc) * s->cenv;
                s->cacc += s->cfr;
                if (s->cacc >= 1.0f) {
                    s->cacc -= 1.0f;
                    s->cn0 = s->cn1;
                    z2 = p_noise(&s->cz);
                    s->cn1 = 0.5f * (z2 + s->cpz);   /* the draws averaged in pairs: a zero at 22.05 kHz */
                    s->cpz = z2;
                }
                s->cenv *= s->cdec;
            } else
                s->cenv = 0.0f;           /* then the poles empty, and it rests at exactly 0 */
            s->cl1 = p_tidy(s->cl1 + s->clp * (z - s->cl1));
            s->cl2 = p_tidy(s->cl2 + s->clp * (s->cl1 - s->cl2));
            ex += s->cout * s->cl2;
        }
        for (k = 0; k < TOK_NM; k++) {
            float x = s->mx[k], y = s->my[k];
            s->mx[k] = p_tidy(s->mrc[k] * x - s->mrs[k] * y);
            s->my[k] = p_tidy(s->mrs[k] * x + s->mrc[k] * y);
            l += s->mg[k] * s->my[k];
        }
        if (s->dry)
            l = ex;                       /* the excitation alone: the lowest mode's contact and the burst as it goes out */
        else
            l += s->cout * s->cl2;        /* the burst beside the modes */
        {                                 /* the click's own low end out (before the bed, which is the low end): mono, once */
            float hl = s->ha * (s->hy + l - s->hx);
            s->hx = l;
            l = s->hy = p_tidy(hl);
        }
        if (s->bg > 1e-6f) {              /* the bed: E1, its fifth walking in and out, and a rumble of noise under 70 Hz */
            float b, z = p_noise(&s->bz) * s->nsc;
            s->bl1 += s->blp * (z - s->bl1);
            s->bl2 += s->blp * (s->bl1 - s->bl2);
            s->bhy = p_tidy(s->bha * (s->bhy + s->bl2 - s->bhx));
            s->bhx = s->bl2;
            b = p_sin(s->bph) + 0.35f * s->bwalk * p_sin(s->bph2) + 6.0f * s->rwalk * s->bhy;
            s->bph += s->binc;
            s->bph2 += s->binc2;
            l += s->bg * b;
        }
        lr[2 * i] += 0.30f * l;
        lr[2 * i + 1] += 0.30f * l;
    }
}

#endif
