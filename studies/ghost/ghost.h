/* SPDX-License-Identifier: MPL-2.0 */
/* studies/ghost/ghost.h - GHOST: a damp cavity that the kick strikes and the kick chokes. Almost all of it is the room:
 * four delay lines tuned low (A2 and a minor third, a fifth and a minor seventh above it as built), coupled only
 * weakly so the chord is the room's modes (the root and the third loud, the fifth some 8 dB and the seventh 12..15 dB
 * under the root, their balance walked by DRIFT), damped inside the loop by a shelf so the highs die first, fed only through
 * two all-passes so no strike is heard dry. Each strike chokes the room's output (18 dB at the default GRIP, 30 at 1,
 * slewed in over some 6 ms, held 70 ms, let go to 1/e in 0.16 s) and darkens it for a moment; the room rings on behind
 * the choke (T60 some 2.8 s as built) and swells back up between kicks. Slow walks (the slowest some minutes) pull the
 * lines, the damping, which notes a strike feeds and how much the lines blur. Weakly coupled, it is nearer four tuned
 * combs than a diffuse room. Framing: a kick-timed dark resonance ducked by the kick is the techno "rumble" idiom moved
 * up an octave, with a mallet for the kick; GRIP at 0 is still a thump that decays. Nobody has heard it.
 *
 * Measured (scratch harnesses, not the lab): the modes land within 6 cents of the chord at every CAVITY tried, the root the
 * loudest; at the defaults the beat-folded level is lowest 10 ms after a strike and highest at 340 ms (17 dB between);
 * the root's T60 stays within 3% across DAMP while the 500 Hz..1 kHz band's falls threefold; the least-damped corner
 * (CAVITY, DECAY, EXCITE and DRIFT at 1, DAMP and GRIP at 0) struck on 16ths peaks at -7 to -8 dBFS over 120 s, three seeds.
 *
 * Signal flow (one line a stage):
 *   excite   a Hann bump of 5 ms (a felt mallet: rounded, nothing much over ~400 Hz) on each strike; a few noise grains after it at
 *            the top of EXCITE; a breath of noise at the bottom; the noise two-pole low-passed at 300 Hz; all of it high-passed at 25 Hz
 *   diffuse  two Schroeder all-passes (3.2 and 8.6 ms, g 0.6): the onset smeared before the room hears it
 *   room     four delay lines (fractional, linear read), each: a first-order shelf (a one-pole split at 4x the line's note: under it
 *            the T60 is DECAY's, over it DAMP times shorter, after Jot and PASP), its gain folded in and made up at the note; the line shortened by the
 *            shelf's phase delay so the note is where CAVITY says; a weak orthogonal coupling (cos I + sin K, K a skew 4x4
 *            with K^2 = -I); a cubic safety limit that is linear in practice (no material stage: MATERIAL is not attempted here)
 *   out      the mid is the four lines weighted as the taps (the longest the most); the side two unequal line differences high-passed twice at 240 Hz; all of it high-passed
 *            under the room's lowest note (28..80 Hz); choked by the kick. No dry path and no low-pass after the room.
 *
 * The study API is studies/README.md's. Plain C, single precision, no libm, libc or malloc; a control tick every 16
 * samples at 44.1 kHz (32 at 88.2: the same in seconds), noise stepped at 44.1 kHz whatever the rate, so the 2x render
 * is the same design. Big buffers from mem. */
#ifndef GHOST_H
#define GHOST_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#define GHOST_TITLE "GHOST"
#define GHOST_WHAT "A damp cavity rung by the kick and choked by it: the strike is swallowed, the room's low chord swells " \
                   "back up behind it between beats."
#define GHOST_HOW "A felt-mallet bump (or breath, or noise grains) through two all-passes into four weakly coupled delay lines " \
                  "tuned to a low minor-seventh chord (the root and third in front) and shelved dark inside the loop; each strike chokes and darkens the " \
                  "output for a moment while the room rings on; slow walks drift it."
#define GHOST_NP 6
#define GHOST_HAS_TRIGGER 1
#define GHOST_HAS_DRY 1
#define GHOST_HAS_2X 1
#define GHOST_TOP_HZ 8000.0f
#define GHOST_OPS 155
#define GHOST_OPS_HOW "mallet 6 (while it sounds), noise, grains, two-pole and 25 Hz high-pass 10, two all-passes and input 9, " \
                      "four lines x 13 (interpolate 2, shelf 5, length step 1, limit 4, input 1), coupling 16, out (mid 4, side " \
                      "and its two high-passes 10, the choke's two one-poles 4, output high-passes 4, mixes 4) 26; the control " \
                      "tick (4 lines x three 2^x, a square root and the shelf's make-up and phase delay; seven walks, the choke, " \
                      "the coupling's norm, the output's corner) some 550 every 16 samples: 35. Not counted: some 47 divisions " \
                      "a tick (about 11 a line), 3 a sample"

#ifndef GHOST_NZ
#define GHOST_NZ 300.0f                  /* Hz: the noise's two-pole low-pass (breath and grains) */
#endif
#ifndef GHOST_TH
#define GHOST_TH 0.22f                   /* the coupling's angle (radians): how much the four lines trade */
#endif
#ifndef GHOST_FCK
#define GHOST_FCK 4.0f                   /* the shelf's corner over the line's note */
#endif
#ifndef GHOST_DUCK
#define GHOST_DUCK 4.98f                 /* octaves of amplitude the choke takes at GRIP 1: 30 dB */
#endif
#ifndef GHOST_DARK
#define GHOST_DARK 1.0f                  /* octaves the choke takes off the shelf's ratio at GRIP 1 */
#endif
#ifndef GHOST_DKT
#define GHOST_DKT 0.02f                  /* seconds: the darkening's rise */
#endif
#ifndef GHOST_HOLD
#define GHOST_HOLD 0.07f                 /* seconds the choke holds before it lets go: the strike's own bloom stays under it */
#endif
#ifndef GHOST_REL
#define GHOST_REL 0.16f                  /* seconds: the choke lets go to 1/e */
#endif

/* the pool: four lines and two all-passes, sized for CAVITY at 0 with the drift's excursion (1225 x 1.02 samples at 44.1):
 * the two longer lines 2048, the two shorter 1024 (0.667 x 1250 = 834) */
#define GHOST_K(sr) ((sr) > 60000.0f ? 2 : 1)
#define GHOST_LL(sr) (2048 * GHOST_K(sr))
#define GHOST_LS(sr) (1024 * GHOST_K(sr))
#define GHOST_A0N(sr) (256 * GHOST_K(sr))
#define GHOST_A1N(sr) (512 * GHOST_K(sr))
#define GHOST_MEM(sr) (2 * GHOST_LL(sr) + 2 * GHOST_LS(sr) + GHOST_A0N(sr) + GHOST_A1N(sr))

static const char *const GHOST_PNAME[GHOST_NP] = { "cavity", "decay", "damp", "excite", "grip", "drift" };
static const float GHOST_PDEF[GHOST_NP] = { 0.66f, 0.66f, 0.45f, 0.45f, 0.60f, 0.35f };
static const char *const GHOST_PDOES[GHOST_NP] = {
    "the room's lowest note: 36 Hz (a cellar) .. 196 Hz (a throat); A2 110 Hz as built",
    "the T60 at the notes: 0.4 s .. 8 s (measured 0.43 .. 7.3 s at the root; with DAMP over 0.85 the longest come out shorter, 4.3 s at 1)",
    "the T60 over the shelf (4x each note) against at the notes: 0.7 (stone) .. 1/45 (wet felt); the root keeps its T60",
    "what strikes it: only its own breath (0) .. a felt mallet (0.5) .. the mallet and grains",
    "how hard the kick chokes the room's output: none (a thump that decays) .. 30 dB and darker (a swell back between beats)",
    "slow walks (1 s .. 2 minutes) on the voicing, the blur, the damping (an octave) and the tuning (2%): none .. all",
};

#define GHOST_TICK1 16                   /* samples a control tick at 44.1 kHz */
#define GHOST_NW 7                       /* the walks */

typedef struct {
    float sr, kr, tick_s;                /* rate, rate over 44.1 kHz, seconds a tick */
    int k, tick_n, tick;                 /* k: 1 or 2; samples a tick; the count */
    float par[GHOST_NP], cur[GHOST_NP];  /* the hand's, and as smoothed */
    float *ln[4], *ap0, *ap1;
    uint32_t lmask[4], a0mask, a1mask, a0d, a1d, w;
    float d[4], dd[4], glo[4], ghi[4], lp[4], lpc[4];   /* lengths (samples), their step a sample, the shelf's gains, states, coefs */
    float tap[4], th_c, th_s;            /* where a strike enters; the coupling's cos and sin */
    float shc, ohc, ehc, in_g, og, og1, og2, kog;   /* the choke's aim a tick, and two one-poles a sample after it */
    float oh[2], eh;                     /* the output's high-pass states; the exciter's */
    float sa, sb, sa2, sb2;              /* the side's high-pass states (two one-poles each) */
    float gs, gc, ka;                    /* knob smoothing a tick (two speeds); the choke's rise a tick */
    /* the exciter */
    int dry, th_on, gr_on, gr_left, nz_c, fresh;   /* fresh: nothing rendered yet, a set lands at once */
    uint32_t th_ph, th_inc, gr_ph, gr_inc, gr_wait, z;
    float th_amp, gr_amp, nz, n1, n2, nc, breath;
    /* the kick's choke and the walks */
    int chold, chold_n;                  /* ticks the choke still holds; ticks it holds */
    float ctgt, choke, dark, kd, cfall, wt[GHOST_NW], wv[GHOST_NW], wv2[GHOST_NW], wa[GHOST_NW];
    uint32_t wc[GHOST_NW], wp[GHOST_NW];
    p_rng rd, rw;                        /* decisions (grains), walks: kept apart */
} ghost_t;

static inline float ghost_c1(float hz, float sr) { return 1.0f - p_exp2(-9.0647f * p_clamp(hz / sr, 0.0f, 0.45f)); }

/* a gentle cubic limit: slope 1 at 0, flat and exactly 4 at |x| = 6. A safety net: the lines peak near 1, where it is linear */
static inline float ghost_lim(float x)
{
    float q = p_clamp(x * 0.25f, -1.5f, 1.5f);
    return 4.0f * (q - 0.14814815f * q * q * q);
}

static inline void ghost_set(ghost_t *s, int p, float v)
{
    if (p < 0 || p >= GHOST_NP)
        return;
    s->par[p] = p_clamp(v, 0.0f, 1.0f);
    if (s->fresh)                        /* before the first sample: no glide from the defaults */
        s->cur[p] = s->par[p];
}

/* the coefficients from the smoothed knobs, the walks and the choke: a control tick */
static inline void ghost_coefs(ghost_t *s, int first)
{
    static const float ratio[4] = { 1.0f, 0.84090f, 0.66742f, 0.56123f };   /* 1, a minor third, a fifth, a minor seventh down */
    static const float tap0[4] = { 1.0f, -0.72f, 0.48f, -0.33f };   /* the longer a line, the less its note peaks: fed more */
    float f0 = 36.0f * p_exp2(s->cur[0] * 2.4447f), P = s->sr / f0;
    float t60 = 0.4f * p_exp2(s->cur[1] * 4.32f), gr = s->cur[4] * s->choke, drift = s->cur[5];
    /* DAMP: the T60 over the shelf against under it (Jot; PASP's "first-order shelf"): 0.7 .. 1/45; the choke darkens it */
    float alpha = p_exp2(-0.5f - 5.0f * s->cur[2] - GHOST_DARK * s->cur[4] * s->dark + 1.0f * drift * s->wv2[4]);
    float og, th;
    int i;
    for (i = 0; i < 4; i++) {
        float dt = P * ratio[i] * (1.0f + drift * (0.012f * s->wv2[i] + 0.008f * s->wv2[5])), c, glo, ghi, rd;
        glo = p_exp2(-9.9658f * dt / (t60 * s->sr));
        ghi = p_exp2(-9.9658f * dt / (t60 * alpha * s->sr));
        c = ghost_c1(GHOST_FCK * s->sr / dt, s->sr);
        {   /* the shelf takes a little at the note itself (its corner is near): the pass is made up there, so the note
             * keeps DECAY's T60 whatever DAMP does; |H/g_lo|^2 at x = note/corner, r = g_hi/g_lo, analog form. Held
             * under 0.9995 at DC, so the longest decays with the heaviest damping come out short of DECAY's T60 */
            const float x2 = 1.0f / (GHOST_FCK * GHOST_FCK);
            float r = ghi / glo, a = 1.0f + r * x2, nn = (a * a + x2 * (1.0f - r) * (1.0f - r)) / ((1.0f + x2) * (1.0f + x2));
            float up = p_clamp(1.0f / p_sqrt(nn), 1.0f, 0.9995f / glo);
            glo *= up;
            ghi *= up;
        }
        s->glo[i] = glo;
        s->ghi[i] = ghi;
        s->lpc[i] = c;
        /* the shelf g_lo lp + g_hi (x - lp) delays the lows by (1 - g_hi/g_lo)(1 - c)/c samples: the line is shortened by it,
         * so the room is tuned where CAVITY says and the same in seconds at either rate */
        rd = dt - p_clamp((1.0f - ghi / glo) * (1.0f - c) / c, 0.0f, 0.5f * dt);
        rd = p_clamp(rd, 2.0f, (float)(s->lmask[i] - 4));
        if (first) {
            s->d[i] = rd;
            s->dd[i] = 0.0f;
        } else
            s->dd[i] = (rd - s->d[i]) / (float)s->tick_n;
        /* which notes a strike feeds walks with the drift */
        s->tap[i] = tap0[i] * (1.0f + 0.5f * drift * s->wv2[(i + 2) & 3]);
    }
    th = GHOST_TH * (1.0f + 0.8f * drift * s->wv2[6]);   /* the blur, over minutes */
    s->th_c = 1.0f - 0.5f * th * th;                       /* cos and sin to 2nd order, kept orthogonal by the norm */
    s->th_s = th;
    {
        float nrm = 1.0f / p_sqrt(s->th_c * s->th_c + s->th_s * s->th_s);
        s->th_c *= nrm;
        s->th_s *= nrm;
    }
    /* the energy a strike leaves is T60 times the input squared: the input falls a little faster than T60's square root, so a
     * long room struck fast keeps its headroom (the least-damped corner on 16ths) */
    s->in_g = p_clamp(p_exp2(-0.68f * (4.32f * s->cur[1] - 2.585f)), 0.2f, 3.0f);
    {   /* the breath: the room's own air, loudest when nothing strikes it, gone from 0.4 */
        float e1 = p_clamp(1.0f - s->cur[3] * 2.5f, 0.0f, 1.0f);
        s->breath = 0.45f * e1;
    }
    s->ohc = ghost_c1(p_clamp(0.7f * f0, 28.0f, 80.0f), s->sr);
    og = p_exp2(-GHOST_DUCK * gr);   /* the choke */
    s->og = og;
    if (first)
        s->og1 = s->og2 = og;
}

static inline void ghost_init_sr(ghost_t *s, uint32_t seed, float *mem, float sr)
{
    /* seconds between a walk's steps: four lines, the damping, the whole, the blur */
    static const float per[GHOST_NW] = { 1.3f, 2.1f, 3.4f, 5.5f, 11.0f, 37.0f, 120.0f };
    int i;
    s->sr = sr;
    s->k = GHOST_K(sr);
    s->kr = sr / 44100.0f;
    s->tick_n = GHOST_TICK1 * s->k;
    s->tick_s = (float)s->tick_n / sr;
    s->tick = 0;
    for (i = 0; i < GHOST_NP; i++)
        s->par[i] = s->cur[i] = GHOST_PDEF[i];
    s->lmask[0] = s->lmask[1] = (uint32_t)GHOST_LL(sr) - 1u;
    s->lmask[2] = s->lmask[3] = (uint32_t)GHOST_LS(sr) - 1u;
    s->a0mask = (uint32_t)GHOST_A0N(sr) - 1u;
    s->a1mask = (uint32_t)GHOST_A1N(sr) - 1u;
    s->ln[0] = mem;
    s->ln[1] = mem + GHOST_LL(sr);
    s->ln[2] = mem + 2 * GHOST_LL(sr);
    s->ln[3] = s->ln[2] + GHOST_LS(sr);
    s->ap0 = s->ln[3] + GHOST_LS(sr);
    s->ap1 = s->ap0 + GHOST_A0N(sr);
    s->a0d = (uint32_t)(142 * s->k);
    s->a1d = (uint32_t)(379 * s->k);
    s->w = 0;
    for (i = 0; i < 4; i++)
        s->d[i] = s->dd[i] = s->glo[i] = s->ghi[i] = s->lp[i] = s->lpc[i] = s->tap[i] = 0.0f;
    s->th_c = 1.0f;
    s->th_s = 0.0f;
    s->ohc = ghost_c1(80.0f, sr);
    s->oh[0] = s->oh[1] = s->eh = 0.0f;
    s->ehc = ghost_c1(25.0f, sr);
    s->shc = ghost_c1(240.0f, sr);
    s->nc = ghost_c1(GHOST_NZ, sr);
    s->sa = s->sb = s->sa2 = s->sb2 = 0.0f;
    s->gs = 1.0f - p_exp2(-1.442695f * s->tick_s / 0.06f);
    s->gc = 1.0f - p_exp2(-1.442695f * s->tick_s / 0.25f);
    s->ka = 1.0f - p_exp2(-1.442695f * s->tick_s / 0.001f);   /* the choke's aim comes up within a few ticks */
    s->kd = 1.0f - p_exp2(-1.442695f * s->tick_s / GHOST_DKT);   /* the darkening comes in slower: its steps a tick are small */
    s->kog = 1.0f - p_exp2(-1.442695f / (0.0015f * sr));        /* and the gain follows it through two 1.5 ms one-poles a sample:
                                                                * some 6 ms in, with no corner at the tick's rate */
    s->dry = s->th_on = s->gr_on = s->gr_left = s->nz_c = 0;
    s->fresh = 1;
    s->th_ph = s->gr_ph = s->gr_inc = s->gr_wait = 0;
    s->th_inc = p_inc(P_TURN / (0.005f * sr));
    s->z = seed * 2654435761u + 12345u;
    s->th_amp = s->gr_amp = s->nz = s->n1 = s->n2 = 0.0f;
    s->ctgt = s->choke = s->dark = 0.0f;
    s->chold = 0;
    s->chold_n = (int)(GHOST_HOLD / s->tick_s);
    s->cfall = p_exp2(-1.442695f * s->tick_s / GHOST_REL);
    p_rng_seed(&s->rd, seed ^ 0x6A09E667u);
    p_rng_seed(&s->rw, seed ^ 0xBB67AE85u);
    for (i = 0; i < GHOST_NW; i++) {
        s->wt[i] = s->wv[i] = s->wv2[i] = 0.0f;
        s->wp[i] = (uint32_t)(per[i] / s->tick_s);
        s->wc[i] = s->wp[i] / (uint32_t)(i + 2);         /* staggered: no two step together at first */
        s->wa[i] = 2.0f / (float)s->wp[i];
    }
    s->in_g = s->breath = s->og = s->og1 = s->og2 = 0.0f;
    ghost_coefs(s, 1);
}

static inline void ghost_init(ghost_t *s, uint32_t seed, float *mem) { ghost_init_sr(s, seed, mem, 44100.0f); }

/* a strike: the mallet now, grains after it, and the room choked from the next ticks */
static inline void ghost_trigger(ghost_t *s, float vel)
{
    float e = s->par[3], gamt = p_clamp(2.0f * e - 1.0f, 0.0f, 1.0f);
    vel = p_clamp(vel, 0.0f, 1.0f);
    s->th_amp = vel * p_clamp(2.0f * e, 0.0f, 1.0f) * (1.0f - 0.45f * gamt);
    s->th_ph = 0;
    s->th_on = s->th_amp > 0.0f;
    if (vel > s->ctgt)
        s->ctgt = vel;
    s->chold = s->chold_n;
    s->gr_left = gamt > 0.0f ? 2 + (int)(p_rnd(&s->rd) & 3u) : 0;
    s->gr_wait = (uint32_t)((0.003f + 0.08f * p_rndf(&s->rd)) * s->sr);
    s->gr_amp = vel * gamt;
}

static inline void ghost_dry(ghost_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void ghost_tick(ghost_t *s)
{
    int i;
    for (i = 0; i < GHOST_NP; i++)
        s->cur[i] += (i == 0 ? s->gc : s->gs) * (s->par[i] - s->cur[i]);
    for (i = 0; i < GHOST_NW; i++) {     /* smooth walks: a new target now and then, near the last; two one-poles after */
        if (s->wc[i] == 0) {
            s->wc[i] = s->wp[i];
            s->wt[i] = p_clamp(0.6f * s->wt[i] + 2.4f * (p_rndf(&s->rw) - 0.5f), -1.0f, 1.0f);
        }
        s->wc[i]--;
        s->wv[i] += s->wa[i] * (s->wt[i] - s->wv[i]);
        s->wv2[i] += s->wa[i] * (s->wv[i] - s->wv2[i]);
    }
    /* the choke: its aim holds, then falls; the choke follows it up over some 6 ms, so no step */
    if (s->chold > 0)
        s->chold--;
    else
        s->ctgt = p_tidy(s->ctgt * s->cfall);
    s->choke = p_tidy(s->choke + s->ka * (s->ctgt - s->choke));
    s->dark = p_tidy(s->dark + s->kd * (s->ctgt - s->dark));
    ghost_coefs(s, 0);
}

static inline void ghost_render(ghost_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    int j;
    for (i = 0; i < n; i++) {
        float ex = 0.0f, u, v, y, r[4], m[4], mid, sl, sr2, c = s->th_c, sn = s->th_s * 0.57735027f;
        if (s->tick == 0) {
            if (s->fresh)
                ghost_coefs(s, 1);
            s->fresh = 0;
            ghost_tick(s);
        }
        s->tick = s->tick + 1 >= s->tick_n ? 0 : s->tick + 1;
        /* the mallet: one Hann bump, 5 ms */
        if (s->th_on) {
            ex = s->th_amp * (0.5f - 0.5f * p_sin(s->th_ph + 1073741824u));
            if (s->th_ph > 0xFFFFFFFFu - s->th_inc)
                s->th_on = 0;
            else
                s->th_ph += s->th_inc;
        }
        /* the grains: short Hann bursts of noise, at uneven gaps after a strike */
        if (!s->gr_on && s->gr_left > 0) {
            if (s->gr_wait == 0) {
                s->gr_on = 1;
                s->gr_ph = 0;
                s->gr_inc = p_inc(P_TURN / ((0.002f + 0.007f * p_rndf(&s->rd)) * s->sr));
                s->gr_left--;
                s->gr_wait = (uint32_t)((0.01f + 0.15f * p_rndf(&s->rd)) * s->sr);
            } else
                s->gr_wait--;
        }
        if (++s->nz_c >= s->k) {         /* noise stepped at 44.1 kHz whatever the rate */
            s->nz_c = 0;
            s->nz = p_noise(&s->z);
        }
        v = s->breath;
        if (s->gr_on) {
            v += 2.8f * s->gr_amp * (0.5f - 0.5f * p_sin(s->gr_ph + 1073741824u));
            if (s->gr_ph > 0xFFFFFFFFu - s->gr_inc)
                s->gr_on = 0;
            else
                s->gr_ph += s->gr_inc;
        }
        s->n1 = p_tidy(s->n1 + s->nc * (v * s->nz - s->n1));
        s->n2 = p_tidy(s->n2 + s->nc * (s->n1 - s->n2));
        ex += s->n2;
        s->eh = p_tidy(s->eh + s->ehc * (ex - s->eh));   /* the bump's DC out before the room: the loop has no blocker */
        ex -= s->eh;
        if (s->dry) {
            lr[2 * i] += 0.5f * ex;
            lr[2 * i + 1] += 0.5f * ex;
            continue;
        }
        /* diffusion: two Schroeder all-passes */
        {
            float z0 = s->ap0[(s->w - s->a0d) & s->a0mask], q0 = p_tidy(ex + 0.6f * z0);
            float z1, q1;
            s->ap0[s->w & s->a0mask] = q0;
            u = z0 - 0.6f * q0;
            z1 = s->ap1[(s->w - s->a1d) & s->a1mask];
            q1 = p_tidy(u + 0.6f * z1);
            s->ap1[s->w & s->a1mask] = q1;
            u = (z1 - 0.6f * q1) * s->in_g;
        }
        /* the room: a shelf in each line, its gain folded in */
        for (j = 0; j < 4; j++) {
            float dj = s->d[j], f, b0, b1, x;
            uint32_t di = (uint32_t)dj, mk = s->lmask[j];
            f = dj - (float)di;
            b0 = s->ln[j][(s->w - di) & mk];
            b1 = s->ln[j][(s->w - di - 1u) & mk];
            x = b0 + f * (b1 - b0);
            s->lp[j] = p_tidy(s->lp[j] + s->lpc[j] * (x - s->lp[j]));
            r[j] = s->glo[j] * s->lp[j] + s->ghi[j] * (x - s->lp[j]);
            s->d[j] = dj + s->dd[j];
        }
        /* the coupling: cos I + sin K, K = [0 -1 -1 -1; 1 0 -1 1; 1 1 0 -1; 1 -1 1 0] / sqrt 3: orthogonal for any angle */
        m[0] = c * r[0] + sn * (-r[1] - r[2] - r[3]);
        m[1] = c * r[1] + sn * (r[0] - r[2] + r[3]);
        m[2] = c * r[2] + sn * (r[0] + r[1] - r[3]);
        m[3] = c * r[3] + sn * (r[0] - r[1] + r[2]);
        for (j = 0; j < 4; j++)
            s->ln[j][s->w & s->lmask[j]] = p_tidy(ghost_lim(m[j] + s->tap[j] * u));
        s->w++;
        /* out: a centred mid; the side from unequal differences, high-passed so the low end stays in the middle */
        mid = 0.40f * r[0] + 0.29f * r[1] + 0.19f * r[2] + 0.13f * r[3];   /* weighted as the taps: the root not under the seventh */
        s->sa = p_tidy(s->sa + s->shc * ((r[0] - r[2]) - s->sa));
        s->sb = p_tidy(s->sb + s->shc * ((r[3] - r[1]) - s->sb));
        sl = (r[0] - r[2]) - s->sa;
        sr2 = (r[3] - r[1]) - s->sb;
        s->sa2 = p_tidy(s->sa2 + s->shc * (sl - s->sa2));
        s->sb2 = p_tidy(s->sb2 + s->shc * (sr2 - s->sb2));
        sl -= s->sa2;
        sr2 -= s->sb2;
        s->og1 += s->kog * (s->og - s->og1);
        s->og2 += s->kog * (s->og1 - s->og2);
        y = s->og2;
        sl = mid + 0.55f * sl;
        sr2 = mid + 0.42f * sr2;
        s->oh[0] = p_tidy(s->oh[0] + s->ohc * (sl - s->oh[0]));
        s->oh[1] = p_tidy(s->oh[1] + s->ohc * (sr2 - s->oh[1]));
        lr[2 * i] += y * (sl - s->oh[0]);
        lr[2 * i + 1] += y * (sr2 - s->oh[1]);
    }
}

#endif
