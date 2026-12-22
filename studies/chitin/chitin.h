/* SPDX-License-Identifier: MPL-2.0 */
/* studies/chitin/chitin.h - CHITIN: something with joints, alive in the walls. Several legs, each its own clock, tap
 * out irregular clusters of clicks; every click is a dry inharmonic FM tick at its edge (a wooden 1.3 .. 2.2 kHz, with
 * a 0.08 ms rise) and a rounded knock (signed, its length and area set by SHELL) with a scrape of noise in it, into a
 * wet interior and a dry shell: two narrow resonances a leg that slide on their own. A slow walk pulls the legs' clocks
 * into a gait and lets them scatter again. Now and then something stridulates (a jittered train of half-millisecond
 * grains through a resonant body, ring modulated off its own pitch), and under it all a low inharmonic FM song on E2
 * swells over seconds and sinks over more, sagging the legs' bodies by up to 0.3 octave as it sings. The legs are
 * driven lopsided (the peaks really bend: some 9% residual at the defaults) into a dark filter, then sent into a small
 * damped cavity (four all-passes and a four-line feedback delay network, every line wandering, with unequal stereo
 * taps). Nobody has heard it.
 *
 * Params (each 0..1, smoothed inside):
 *   shell     soft tissue (long rounded thuds, low wide bodies) .. brittle exoskeleton (instant ticks, narrow rings)
 *   crawl     slow articulation (a step a second or so, single clicks) .. skittering (fast steps, long clusters); the
 *             clicks a second are compensated, so it moves the texture more than the level (within some 3 dB)
 *   swarm     one organism (four legs, one body, centred) .. a collective (eight, each its own body and place)
 *   threat    indifferent (the legs scatter, the song low) .. hostile (mostly in step, stridulating, the song up)
 *   approach  the brief's DISTANCE, turned so that 1 is the near end: far in the walls (wet, dark, some 4 dB quieter)
 *             .. close against the ear (dry, every edge). A slow walk of its own moves it a little: emerging, receding
 *
 * The study API (studies/README.md). Plain C, single precision, no libm, no libc, no malloc. The control tick is a
 * fixed time (32 samples at 44.1 kHz, 64 at 88.2), so both rates draw the same decisions. Three decision streams
 * (xorshift, p_rng): the tick's, each leg's own (inside a cluster), the stridulation's, so no decision made at a tick
 * waits on one made at a sample; the audio noise is an LCG a leg, scaled by sqrt(sr / 44100). Every one-pole's step is
 * from ch_expm / ch_co, never p_exp2 (whose error near 0 held every fall under some 1300 steps). Only the interior is
 * driven (lopsided, into a DC blocker); the shell, the edge and the stridulation stay clean. The cavity's lines are in
 * mem (the pool), sized in seconds. The output's safety (ch_safe) is exactly linear under 0.7 (-3 dBFS) and is not
 * the level. */
#ifndef STUDY_CHITIN_H                   /* not CHITIN_H: parts/p_chitin.h has that guard, and one header silently lost */
#define STUDY_CHITIN_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#ifndef CHITIN_PROBE                      /* the review's probes (scratch programs define it); nothing on the device */
#define CHITIN_PROBE(i, v)
#endif

#define CHITIN_TITLE "CHITIN"
#define CHITIN_WHAT "Something with joints, alive in the walls: legs not quite in step, dry wooden clicks on a wet " \
                    "resonant interior, a stridulation now and then and a low song that sags them as it sings."
#define CHITIN_HOW "Leg clocks pulled into a gait by a walking coupling; clusters of signed rounded knocks with a scrape " \
                   "of noise into two narrow sliding SVF resonances a leg (a driven interior, a clean shell), a rounded " \
                   "FM tick at the edge; a ring-modulated grain train; a low FM song at 2.41 that sags the bodies; " \
                   "four all-passes into a damped, wandering 4-line FDN with unequal taps; a one-pole low-pass by approach."
#define CHITIN_NP 5
#define CHITIN_HAS_TRIGGER 1
#define CHITIN_HAS_DRY 1
#define CHITIN_HAS_2X 1
#define CHITIN_TOP_HZ 12000.0f
#define CHITIN_OPS 890                   /* the worst case: every leg present, every tick ringing (crawl 1) */
#define CHITIN_OPS_HOW "the worst case: 8 legs x 82 (knock and both scrapes 24 with their noise, two SVFs 24, gains and pan " \
                       "9, the edge tick 25 while it rings) = 656; stridulation 45; song 25; drive and DC 32; all-passes " \
                       "16; FDN 52 (four reads interpolated, Hadamard, damping); side and tone 14; out 8; the control " \
                       "tick some 1300 every 32 samples, 40 a sample. At the defaults some 570: 6 legs present (a leg " \
                       "swarm took away is skipped once silent) and the tick ringing less"

/* the pool: four all-passes and four FDN lines, their lengths at 44.1 kHz (seconds x sr at any rate), plus room for
 * the modulated reads */
#define CHITIN_MEM(sr) ((long)((sr) * (4440.0f / 44100.0f + 8.0f * 0.0025f)) + 64)

static const char *const CHITIN_PNAME[CHITIN_NP] = { "shell", "crawl", "swarm", "threat", "approach" };
static const float CHITIN_PDEF[CHITIN_NP] = { 0.40f, 0.35f, 0.30f, 0.25f, 0.35f };
static const char *const CHITIN_PDOES[CHITIN_NP] = {
    "soft tissue (rounded thuds, wide low bodies) .. brittle exoskeleton (instant ticks, narrow rings)",
    "slow articulation, single clicks .. skittering, long fast clusters (the level kept)",
    "one organism (4 legs, one body, centred) .. a collective (8 legs, own bodies, spread)",
    "indifferent (scattered, the song low) .. hostile (mostly in step, stridulating, the song up)",
    "DISTANCE turned: far in the walls (wet, dark, quieter) .. close against the ear (dry)",
};

#define CH_NL 8                          /* legs */
#define CH_NAP 4                         /* the cavity's all-passes in series before its lines */
#define CH_SGRAIN 0.0005f                /* a stridulation grain's fall (s) */
#define CH_SGAIN 2.5f                    /* and its level into the body, over the 1/Q the band-passes take */
#define CH_DRV0 6.0f                     /* the drive at shell 0, and what shell 1 adds */
#define CH_DRV1 10.0f
#define CH_LVL0 0.42f                    /* the output at the far end of approach, and what the near end adds */
#define CH_LVL1 0.38f
#define CH_OUT 1.37f                     /* the output's gain (the old clip's 0.98 x 1.4, now taken out of it) */
#define CH_TURN_RAD 683565275.6f         /* a radian as a 32-bit phase */

/* the zero-delay state-variable filter's band-pass at the study's own rate (p_filter.h reads P_SR) */
typedef struct { float a1, a2, a3, k; } ch_rk;
typedef struct { float s1, s2; } ch_rs;
static inline void ch_rset(ch_rk *c, float hz, float q, float sr)
{
    float x = 3.14159265f * hz / sr, x2, g;
    if (x > 1.35f) x = 1.35f;
    if (x < 0.0001f) x = 0.0001f;
    x2 = x * x;
    g = x * (15.0f - x2) / (15.0f - 6.0f * x2);
    c->k = 1.0f / (q > 0.3f ? q : 0.3f);
    c->a1 = 1.0f / (1.0f + g * (g + c->k));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
}
/* the band-pass at unity peak: the input scaled by k, not the output, so a Q turned while it rings changes what goes
 * in and how fast it dies, never what is already stored (k x bp jumped eightfold on a turn from Q 34 to 4) */
static inline float ch_bp(ch_rs *f, const ch_rk *c, float x)
{
    float v3 = c->k * x - f->s2, v1 = c->a1 * f->s1 + c->a2 * v3, v2 = f->s2 + c->a2 * f->s1 + c->a3 * v3;
    f->s1 = p_tidy(2.0f * v1 - f->s1);
    f->s2 = p_tidy(2.0f * v2 - f->s2);
    return v1;
}

static inline float ch_fabs(float x) { return x < 0.0f ? -x : x; }

/* the output's safety: exactly x under 0.7, then a soft knee to 1 (its slope 1 at the knee, so no corner) */
static inline float ch_safe(float x)
{
    float a = ch_fabs(x);
    if (a <= 0.7f)
        return x;
    a = 0.7f + 0.3f * p_soft((a - 0.7f) * 3.3333333f);
    return x < 0.0f ? -a : a;
}

/* a smooth random walk, -1..1: a new target now and then, followed through two one-poles (no corners, no cycle) */
typedef struct { float v, m, t; int32_t n; } ch_walk;
static inline void ch_walk_tick(ch_walk *w, p_rng *r, float c, int32_t lo, int32_t span)
{
    if (--w->n <= 0) {
        w->t = 2.0f * p_rndf(r) - 1.0f;
        w->n = lo + (int32_t)(p_rndf(r) * (float)span);
    }
    w->m += c * (w->t - w->m);
    w->v += c * (w->m - w->v);
}

/* e^(-u), u >= 0, without p_exp2: its polynomial gives 1.9985 at the top of its range, so p_exp2(-e) is 0.99925 for any
 * small e and no fall built on it was ever longer than some 1300 steps (a "7 s" sink at the tick ran in 0.85 s). Halved
 * until small, a Taylor series there, squared back: relative error under 2e-5 for u up to 20 (6e-6 under 8) */
static inline float ch_expm(float u)
{
    float y;
    int n = 0;
    if (!(u > 0.0f))
        return 1.0f;
    if (u > 20.0f)
        u = 20.0f;
    while (u > 0.0625f) {
        u *= 0.5f;
        n++;
    }
    y = 1.0f - u * (1.0f - u * (0.5f - u * (0.16666667f - u * 0.041666667f)));
    while (n-- > 0)
        y *= y;
    return y;
}
/* e^(-1 / (secs x rate)): a fall to 1/e in secs, applied every sample (or every tick, with the tick's rate) */
static inline float ch_fall(float secs, float rate) { return ch_expm(1.0f / (secs * rate + 1e-6f)); }
/* 1 - ch_fall, the one-pole's step, computed directly so a long one keeps its digits (1 - 0.9999968 in float is coarse) */
static inline float ch_co(float secs, float rate)
{
    float u = 1.0f / (secs * rate + 1e-6f);
    if (u > 0.0625f)
        return 1.0f - ch_expm(u);
    return u * (1.0f - u * (0.5f - u * (0.16666667f - u * 0.041666667f)));
}

typedef struct {
    uint32_t ph, off;                    /* the leg's clock; its place in the gait (a half turn apart, a wave along) */
    uint32_t roff;                       /* its own place when it is a body of its own (whole turns: kept in integers) */
    float det;                           /* its own speed against the body's */
    float spread, pan0;                  /* where its resonances sit against the body's (octaves), where it stands */
    int32_t ncl, cd;                     /* clicks left in the cluster; samples to the next */
    float a, b, vel;                     /* the exciter: two falling exponentials, their difference a rounded burst */
    float xl, xnl, xnl2;                 /* the exciter's low-pass; the scrape's own (two poles: it is noise) */
    uint32_t eph, mph;                   /* the edge tick: an FM pair */
    float ea, eu, flex, pol;             /* the edge tick's level and its rise (ea - eu); the joint's flex (octaves, jumps a click, eases back);
                                          * which way the knock goes */
    ch_rk k1, k2;
    ch_rs r1, r2;
    ch_walk w1, w2, wr;                  /* the interior's and the shell's slides, the leg's own hurry */
    int idle;                            /* gone (swarm took it) and silent: skipped until a tick finds it present */
    float w, gl, gr;                     /* how present (swarm), its pan gains */
    uint32_t z;                          /* its noise */
    p_rng lr;                            /* its own decisions inside a cluster (the tick's stream never waits on a sample) */
} ch_leg;

typedef struct {
    float sr, rt, tick_s;                /* the rate; ticks a second; samples a tick (as float) */
    int32_t tick_n, tick;
    float par[CHITIN_NP], pv[CHITIN_NP], cpar;
    p_rng r, sr_;                        /* the tick's decisions; the stridulation's own */
    uint32_t z;
    float nsc;                           /* noise scaled by sqrt(sr / 44100): the same in-band density at 2x */
    ch_leg leg[CH_NL];
    uint32_t ref;                        /* the body's clock */
    float K, em, d, act, acc, sg;        /* coupling; emergence; approach as heard; the legs' recent activity; the song bend */
    ch_walk wK, wD, wst, wS1, wS2, wm1, wm2;
    /* exciter constants, per tick */
    float ka, kb, kn, dens, cx, g1, g2, gd, ge, spc, ed, eb;
    uint32_t einc, minc;
    float eidx;
    /* stridulation */
    int32_t son, sleft, slen, spcd, swait;
    float sper, sa, sdec, svel, slvl, sring, sgn;
    ch_rk sk1, sk2;
    ch_rs ss1, ss2;
    uint32_t rph;
    float rinc;
    /* the song */
    int32_t sing, scd;
    float senv, slv, sup, sdn;
    uint32_t pc, pm;
    float cinc, minc_s, sidx;
    /* drive, the cavity, the tone */
    float drv, drvi, dbias, doff, dcr, dcx[2], dcy[2];
    float *ap[CH_NAP], apg;
    int32_t apl[CH_NAP], api[CH_NAP];
    float *fd[4], fg[4], fs[4], fcd;
    int32_t fl[4], fsz[4], fi[4], pad;
    float mdep, wet, dryg, lvl, tc, tl, tr, tc2, tl2, tl3;
    int dry;
} chitin_t;

static inline float ch_rf(chitin_t *s) { return p_rndf(&s->r); }

/* a delay line's read, linear between samples (pos samples back, 1 .. size-2) */
static inline float ch_tap(const float *b, int32_t size, int32_t w, float pos)
{
    int32_t ip, i0, i1;
    float f;
    pos = p_clamp(pos, 1.0f, (float)(size - 3));
    ip = (int32_t)pos;
    f = pos - (float)ip;
    i0 = w - ip;
    if (i0 < 0) i0 += size;
    i1 = i0 - 1;
    if (i1 < 0) i1 += size;
    return b[i0] + f * (b[i1] - b[i0]);
}

/* the control tick: knobs smoothed, walks stepped, the legs' clocks and their decisions, every coefficient */
static inline void chitin_ctrl(chitin_t *s)
{
    int j;
    float shell, crawl, swarm, threat, appr, rate, refinc, cw, nact, tsec = s->rt;
    for (j = 0; j < CHITIN_NP; j++)
        s->pv[j] += s->cpar * (s->par[j] - s->pv[j]);
    shell = s->pv[0], crawl = s->pv[1], swarm = s->pv[2], threat = s->pv[3], appr = s->pv[4];
    cw = ch_co(1.2f, tsec);     /* the walks' smoothing: about a second each stage */
    ch_walk_tick(&s->wK, &s->r, cw, (int32_t)(6.0f * tsec), (int32_t)(30.0f * tsec));
    ch_walk_tick(&s->wD, &s->r, ch_co(4.0f, tsec), (int32_t)(12.0f * tsec), (int32_t)(40.0f * tsec));
    ch_walk_tick(&s->wst, &s->r, cw, (int32_t)(3.0f * tsec), (int32_t)(9.0f * tsec));
    ch_walk_tick(&s->wS1, &s->r, cw, (int32_t)(5.0f * tsec), (int32_t)(15.0f * tsec));
    ch_walk_tick(&s->wS2, &s->r, cw, (int32_t)(4.0f * tsec), (int32_t)(11.0f * tsec));
    ch_walk_tick(&s->wm1, &s->r, cw, (int32_t)(2.0f * tsec), (int32_t)(7.0f * tsec));
    ch_walk_tick(&s->wm2, &s->r, cw, (int32_t)(3.0f * tsec), (int32_t)(8.0f * tsec));
    s->em += ch_co(1.5f, tsec) * (1.0f - s->em);   /* it wakes over some seconds (cubed below): a strike at 0
                                                                * stands alone */

    /* approach as heard: the knob and a slow walk of its own (emerging, receding), less of it near the ends */
    {
        float e = appr < 1.0f - appr ? appr : 1.0f - appr;
        e = p_clamp(4.0f * e, 0.0f, 1.0f);
        s->d = p_clamp(appr + 0.22f * e * s->wD.v, 0.0f, 1.0f);
    }

    /* the coupling: a walk that pulls the clocks into their gait and lets go; hostility holds them */
    s->K = p_clamp(0.02f + 0.40f * threat + (0.45f - 0.20f * threat) * s->wK.v, 0.0f, 1.0f);
    rate = 0.30f * p_exp2(5.2f * crawl);                         /* the body's steps a second: 0.3 .. 11 */
    refinc = rate * (P_TURN / tsec);
    s->ref += p_inc(refinc);
    nact = 4.0f + 4.0f * swarm;

    /* the exciter, from SHELL: soft tissue a rounded thud, brittle an instant tick */
    {
        float soft = (1.0f - shell) * (1.0f - shell);
        float td = 0.00025f + 0.009f * soft, ta = 0.00002f + 0.0022f * soft;
        s->ka = ch_fall(td, s->sr);                                /* the knock's fall */
        s->kb = ch_fall(ta, s->sr);                                /* its rise (the faster fall subtracted) */
        s->kn = 16.0f * p_sqrt(0.00268f / (td - ta));              /* a longer knock has more area: less of it */
        /* many knocks, each lighter: by the clicks a second all the legs make on average (legs x steps x the odds of a
         * step clicking x clicks a cluster), so CRAWL and SWARM move the texture and not the level (power within 3 dB) */
        s->dens = p_sqrt(1.7f / (nact * rate * (0.40f + 0.25f * crawl + 0.15f * s->K + 0.2f * threat) * (1.0f + 3.0f * crawl)
                                 + 0.8f));
        s->cx = ch_co(1.0f / (6.2831853f * 420.0f * p_exp2(3.6f * shell)), s->sr);   /* 420 Hz .. 5 kHz */
        s->g1 = 1.0f - 0.45f * shell;   /* a sharp knock puts more into the body: less of it */
        s->g2 = 0.35f + 0.5f * shell * shell;           /* the shell's ring: a treat, not the default */
        s->gd = 0.05f * shell;                                    /* the bare burst */
        s->ge = 0.03f + 0.22f * shell * shell;                     /* the edge tick */
        s->ed = ch_fall(0.0004f + 0.0025f * soft, s->sr);
        s->eb = ch_fall(0.00008f, s->sr);                          /* its rise, 0.08 ms: no step, so no splash */
        /* wood, not glass: 1.3 .. 2.2 kHz, sqrt 2 over it, index at most 1.4, so its third sideband (11.5 kHz at shell 1)
         * is the last above -40 dB of it and the band over TOP_HZ stays empty */
        s->einc = p_inc((1300.0f + 900.0f * shell) * (P_TURN / s->sr));
        s->minc = p_inc((1300.0f + 900.0f * shell) * 1.4142f * (P_TURN / s->sr));
        s->eidx = (0.3f + 1.1f * shell * shell) * CH_TURN_RAD;
        s->spc = s->sr * (0.004f + 0.030f * (1.0f - crawl) * (1.0f - crawl));   /* the cluster's spacing */
    }

    /* the song's bend on the legs' bodies, the legs' activity darkening the cavity */
    s->sg = s->senv * (0.06f + 0.24f * threat);   /* octaves down the interior sags while it sings (not its level's) */
    s->act += ch_co(0.25f, tsec) * (s->acc / s->tick_s - s->act);
    s->acc = 0.0f;

    for (j = 0; j < CH_NL; j++) {
        ch_leg *L = &s->leg[j];
        uint32_t target = s->ref + L->off + (uint32_t)(swarm * 65536.0f) * (L->roff >> 16), old = L->ph;   /* p_inc stops at
                                                                                * half a turn */
        float inc = refinc * (1.0f + L->det * (0.04f + 0.30f * swarm * (1.0f - 0.6f * threat)) + 0.05f * L->wr.v), f1, f2, q1, q2, pan, wt;
        float pull = s->K * 0.55f * refinc * p_sin(target - L->ph);
        ch_walk_tick(&L->w1, &s->r, cw, (int32_t)(2.0f * tsec), (int32_t)(10.0f * tsec));
        ch_walk_tick(&L->w2, &s->r, cw, (int32_t)(1.5f * tsec), (int32_t)(8.0f * tsec));
        ch_walk_tick(&L->wr, &s->r, cw, (int32_t)(4.0f * tsec), (int32_t)(12.0f * tsec));
        L->ph += p_inc(inc + pull);
        wt = p_clamp(nact - (float)j, 0.0f, 1.0f);
        L->w += ch_co(0.3f, tsec) * (wt - L->w);
        /* a leg swarm has taken away costs nothing once it is silent: no click can start while w < 0.05 (here or in a
         * trigger), so the flag holds until the next tick; its state is emptied so it comes back from rest */
        L->idle = L->ncl == 0 && L->w < 0.001f
                  && ch_fabs(L->a) + ch_fabs(L->b) + L->ea + ch_fabs(L->xl) + ch_fabs(L->xnl) + ch_fabs(L->xnl2) + ch_fabs(L->r1.s1)
                     + ch_fabs(L->r1.s2) + ch_fabs(L->r2.s1) + ch_fabs(L->r2.s2) < 1e-7f;
        if (L->idle)
            L->a = L->b = L->ea = L->eu = L->xl = L->xnl = L->xnl2 = L->r1.s1 = L->r1.s2 = L->r2.s1 = L->r2.s2 = 0.0f;
        if (L->ph < old && L->w > 0.05f
            && ch_rf(s) < s->em * s->em * s->em * (0.40f + 0.25f * crawl + 0.15f * s->K + 0.2f * threat)) {   /* a step: a cluster of clicks */
            L->ncl = 1 + (int32_t)(ch_rf(s) * (1.0f + 6.0f * crawl));
            L->cd = 1 + (int32_t)(ch_rf(s) * s->tick_s);
            L->vel = 1.0f;
        }
        L->flex *= ch_fall(0.08f, tsec);
        /* the interior (wet, low) and the shell (dry, 1.5 .. 4 kHz), sliding on their own, bent by the song */
        f1 = (130.0f * p_exp2(1.7f * shell)) * p_exp2(L->spread * (0.15f + 0.85f * swarm) + 0.30f * L->w1.v + L->flex
                                                      - s->sg);
        f2 = (1500.0f * p_exp2(1.4f * shell)) * p_exp2(0.5f * L->spread * swarm + 0.35f * L->w2.v + 1.5f * L->flex);
        q1 = 4.0f + 22.0f * shell + 8.0f * threat;
        q2 = 8.0f + 40.0f * shell;
        ch_rset(&L->k1, f1, q1, s->sr);
        ch_rset(&L->k2, f2, q2, s->sr);
        /* where it stands: one organism near the centre, a collective spread */
        pan = L->pan0 * (0.15f + 0.75f * swarm);
        {
            uint32_t th = p_inc((pan + 1.0f) * 0.125f * P_TURN);    /* 0 .. a quarter turn */
            L->gl = p_sin(th + 1073741824u);
            L->gr = p_sin(th);
        }
    }

    /* the stridulation: a file and scraper now and then, its body ringing, ring-modulated off itself */
    {
        float f1 = 360.0f * p_exp2(0.4f * s->wst.v + 0.5f * shell), f2 = f1 * 2.93f;
        ch_rset(&s->sk1, f1, 14.0f + 20.0f * shell, s->sr);
        ch_rset(&s->sk2, f2, 10.0f + 14.0f * shell, s->sr);
        s->rinc = f1 * 0.707f * (P_TURN / s->sr);
        s->sring = 0.25f + 0.6f * threat;
        s->slvl = 0.08f + 0.14f * threat;
        s->sgn = CH_SGAIN * (14.0f + 20.0f * shell);   /* the band-passes take their input times 1/Q: give it back */
        s->sper = s->sr / (16.0f + 55.0f * crawl);
        if (!s->son && --s->swait <= 0) {
            s->son = 1;
            s->slen = s->sleft = (int32_t)(s->sr * (0.10f + 0.55f * p_rndf(&s->sr_)));
            s->spcd = 1;
            s->svel = s->em * s->em * (0.5f + 0.5f * p_rndf(&s->sr_));
        }
    }

    /* the song: rare phrases of a low inharmonic FM, a slow emergence and a long sinking */
    if (--s->scd <= 0) {
        if (s->sing) {
            s->sing = 0;
            s->scd = (int32_t)(tsec * (4.0f + 18.0f * ch_rf(s)) * (0.4f + 1.1f * (1.0f - threat)));   /* hostile: it sings
                                                                                                    * again sooner */
        } else {
            s->sing = 1;
            s->scd = (int32_t)(tsec * (5.0f + 12.0f * ch_rf(s)));
        }
    }
    s->senv += (s->sing ? s->sup : s->sdn) * ((float)s->sing - s->senv);
    s->senv = p_tidy(s->senv);
    s->slv = 0.004f + 0.021f * threat * threat;   /* low at the defaults (-12 dB of the whole), up 16 dB at hostile */
    /* E2, an octave over LOW BLOW's sub (49 Hz sat in its band), at 2.41: every sideband above the carrier (the lowest,
     * 1.41 x 82 = 116 Hz; at 1.37 the first lower one was 18 Hz, a fifth of the song's power and nothing a meter saw) */
    s->cinc = 82.4f * p_exp2(0.07f * s->wS1.v) * (P_TURN / s->sr);
    s->minc_s = s->cinc * (2.41f + 0.05f * s->wS2.v);
    /* at 2.41 each sideband is 200 Hz on: an index of 3 put the hostile song's power at 500 Hz .. 1 kHz; 2 at most */
    s->sidx = p_clamp(0.3f + 1.6f * threat * s->senv + 0.3f * s->wS2.v, 0.0f, 2.0f) * CH_TURN_RAD;

    /* the drive (lopsided, harder for a brittle shell), the cavity, the tone: all from approach as heard */
    {
        float dd = s->d, far = 1.0f - dd, t60, damp;
        int i;
        s->drv = CH_DRV0 + CH_DRV1 * shell;
        s->drvi = 1.0f / (0.35f * s->drv);
        s->dbias = 0.25f;
        s->doff = p_soft(s->dbias);
        t60 = 0.30f + 1.30f * far;
        for (i = 0; i < 4; i++)
            s->fg[i] = ch_expm(6.9077553f * (float)s->fl[i] / (s->sr * t60));   /* -60 dB in t60 */
        damp = 650.0f * p_exp2(2.0f * dd) * (1.0f - 0.35f * p_clamp(8.0f * s->act, 0.0f, 1.0f));
        s->fcd = ch_co(1.0f / (6.2831853f * damp), s->sr);
        s->wet = 0.30f + 0.70f * far;
        s->dryg = 0.15f + 0.55f * dd * dd;
        s->lvl = CH_LVL0 + CH_LVL1 * dd;   /* far is quieter, not only wetter */
        s->tc = ch_co(1.0f / (6.2831853f * 1300.0f * p_exp2(2.4f * dd)), s->sr);   /* 1.3 .. 6.9 kHz */
        s->mdep = s->sr * 0.0006f;   /* every line wanders 0.1 .. 1.1 ms longer (two walks, each two lines opposed) */
    }
}

static inline void chitin_set(chitin_t *s, int p, float v)
{
    if (p < 0 || p >= CHITIN_NP)
        return;
    s->par[p] = p_clamp(v, 0.0f, 1.0f);
}

static inline void chitin_init_sr(chitin_t *s, uint32_t seed, float *mem, float sr)
{
    static const int32_t len[CH_NAP + 4] = { 89, 149, 263, 397, 613, 787, 971, 1171 };
    volatile uint8_t *p = (volatile uint8_t *)s;
    uint32_t i;
    int j;
    float *m = mem;
    for (i = 0; i < (uint32_t)sizeof(chitin_t); i++)   /* every field from zero, by volatile stores (no memset) */
        p[i] = 0;
    s->sr = sr;
    s->tick_n = (int32_t)(32.0f * sr / 44100.0f + 0.5f);
    s->tick_s = (float)s->tick_n;
    s->rt = sr / s->tick_s;
    s->cpar = ch_co(0.02f, s->rt);
    s->nsc = p_sqrt(sr / 44100.0f);
    p_rng_seed(&s->r, seed * 2654435761u + 0x51ED27u);
    s->z = seed * 747796405u + 2891336453u;
    p_rng_seed(&s->sr_, seed * 1597334677u + 0x2545F491u);
    for (j = 0; j < CHITIN_NP; j++)
        s->par[j] = s->pv[j] = CHITIN_PDEF[j];
    for (j = 0; j < CH_NL; j++) {
        ch_leg *L = &s->leg[j];
        L->off = (uint32_t)(j & 1) * 2147483648u + (uint32_t)j * 178956971u;   /* alternate sides, a wave along */
        L->roff = p_rnd(&s->r);
        L->det = 2.0f * ch_rf(s) - 1.0f;
        L->spread = 1.4f * ch_rf(s) - 0.7f;
        L->pan0 = (j & 1 ? 1.0f : -1.0f) * (0.2f + 0.8f * ch_rf(s));
        L->ph = (uint32_t)(ch_rf(s) * 4294967040.0f);
        L->z = seed * 2891336453u + (uint32_t)j * 1103515245u + 12345u;
        p_rng_seed(&L->lr, p_rnd(&s->r) | 1u);
        L->w1.n = L->w2.n = L->wr.n = 1;
        L->w = p_clamp(4.0f + 4.0f * CHITIN_PDEF[2] - (float)j, 0.0f, 1.0f);
    }
    s->wK.n = s->wD.n = s->wst.n = s->wS1.n = s->wS2.n = s->wm1.n = s->wm2.n = 1;
    s->swait = (int32_t)(s->rt * (4.0f + 6.0f * ch_rf(s)));
    s->scd = (int32_t)(s->rt * (4.0f + 10.0f * ch_rf(s)));
    s->sup = ch_co(2.5f, s->rt);
    s->sdn = ch_co(7.0f, s->rt);
    s->sdec = ch_fall(CH_SGRAIN, sr);
    s->dcr = 1.0f - 6.2831853f * 20.0f / sr;
    s->apg = 0.62f;
    s->pad = (int32_t)(sr * 0.0025f) + 2;   /* room for the modulated reads: 2.5 ms */
    s->tc2 = ch_co(1.0f / (6.2831853f * 320.0f), sr);   /* the wet side's high-pass (two poles): the body stays centred */
    for (j = 0; j < CH_NAP + 4; j++) {
        int32_t l = (int32_t)((float)len[j] * sr / 44100.0f + 0.5f), size = l + s->pad;
        if (j < CH_NAP) {
            s->ap[j] = m, s->apl[j] = l;
        } else {
            s->fd[j - CH_NAP] = m, s->fl[j - CH_NAP] = l, s->fsz[j - CH_NAP] = size;
        }
        m += size;
    }
    chitin_ctrl(s);
    s->d = p_clamp(s->pv[4], 0.0f, 1.0f);
}

static inline void chitin_init(chitin_t *s, uint32_t seed, float *mem) { chitin_init_sr(s, seed, mem, 44100.0f); }

/* a startle: every leg present runs a cluster at once, a little apart, and the file scrapes once */
static inline void chitin_trigger(chitin_t *s, float vel)
{
    int j;
    vel = p_clamp(vel, 0.0f, 1.0f);
    for (j = 0; j < CH_NL; j++) {
        ch_leg *L = &s->leg[j];
        if (L->w < 0.05f)
            continue;
        L->ncl = 2 + (int32_t)(p_rndf(&L->lr) * 4.0f);
        L->cd = 1 + (int32_t)(p_rndf(&L->lr) * 0.035f * s->sr);
        L->vel = vel;
    }
    s->son = 1;
    s->slen = s->sleft = (int32_t)(s->sr * 0.12f);
    s->spcd = 1;
    s->svel = 0.6f * vel;
}

static inline void chitin_dry(chitin_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void chitin_render(chitin_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    int j;
    for (i = 0; i < n; i++) {
        float l = 0.0f, r = 0.0f, el = 0.0f, er = 0.0f, nz, sy, so, acc = 0.0f;
        if (s->tick == 0)
            chitin_ctrl(s);
        s->tick = s->tick + 1 >= s->tick_n ? 0 : s->tick + 1;
        for (j = 0; j < CH_NL; j++) {
            ch_leg *L = &s->leg[j];
            float e, x, xn, y, ye;
            if (L->idle)
                continue;
            if (L->ncl > 0 && --L->cd <= 0) {   /* a click: the burst and the edge struck, the joint flexes */
                float v = (0.35f + 0.65f * p_rndf(&L->lr)) * L->vel * s->dens;
                L->pol = p_rndf(&L->lr) < 0.5f ? -1.0f : 1.0f;
                L->a = 0.4f * L->a + L->pol * v;   /* a knock struck again damps the one still sounding */
                L->b = 0.4f * L->b + L->pol * v;
                {   /* the tick struck again: its envelope (ea - eu) rises from where it is, its phases run on */
                    float env = L->ea - L->eu;
                    L->ea = 0.5f * L->ea + v;
                    L->eu = L->ea - env;
                }
                L->flex = p_clamp(L->flex + 0.10f * (p_rndf(&L->lr) - 0.5f), -0.3f, 0.3f);
                L->ncl--;
                L->cd = (int32_t)(s->spc * (0.35f + 1.3f * p_rndf(&L->lr))) + 1;
            }
            L->a = p_tidy(L->a * s->ka);
            L->b = p_tidy(L->b * s->kb);
            e = L->a - L->b;
            acc += e < 0.0f ? -e : e;
            xn = 14.0f * e * p_noise(&L->z) * s->nsc;
            x = s->kn * e + xn;            /* a knock (signed: a joint knocks either way), with a scrape in it */
            L->xl = p_tidy(L->xl + s->cx * (x - L->xl));
            L->xnl = p_tidy(L->xnl + s->cx * (xn - L->xnl));
            L->xnl2 = p_tidy(L->xnl2 + s->cx * (L->xnl - L->xnl2));
            y = s->g1 * ch_bp(&L->r1, &L->k1, L->xl);                    /* the wet interior: it is driven */
            ye = s->g2 * ch_bp(&L->r2, &L->k2, L->xl) + s->gd * L->xnl2; /* the shell and its edge stay clean */
            if (L->ea * s->ge > 1e-4f) {     /* the dry edge: an inharmonic FM tick of a millisecond or two (to -80 dB) */
                float et = s->ge * (L->ea - L->eu) * p_sin(L->eph + p_pm(s->eidx * p_sin(L->mph)));
                CHITIN_PROBE(12, et * L->w);
                ye += et;
                L->eph += s->einc;
                L->mph += s->minc;
                L->ea = p_tidy(L->ea * s->ed);
                L->eu = p_tidy(L->eu * s->eb);
            } else {
                L->ea = L->eu = 0.0f;        /* closed: emptied, so a leg swarm takes away can fall idle */
            }
            y *= L->w;
            ye *= L->w;
            CHITIN_PROBE(0, y);
            CHITIN_PROBE(1, ye);
            l += y * L->gl;
            r += y * L->gr;
            el += ye * L->gl;
            er += ye * L->gr;
        }
        s->acc += acc;
        nz = p_noise(&s->z) * s->nsc;
        /* the stridulation: grains of a jittered train, swelling and then gone (it gathers, then stops) */
        if (s->son) {
            if (--s->spcd <= 0) {
                float prog = 1.0f - (float)s->sleft / (float)(s->slen + 1);
                s->sa += s->svel * (0.15f + 0.85f * prog * prog);
                s->spcd = (int32_t)(s->sper * (0.75f + 0.5f * p_rndf(&s->sr_))) + 1;
            }
            if (--s->sleft <= 0) {
                s->son = 0;
                s->swait = (int32_t)(s->rt * (1.5f + 9.0f * p_rndf(&s->sr_)) * (1.5f - s->pv[3]) / (0.5f + s->pv[2]));
            }
        }
        s->sa = p_tidy(s->sa * s->sdec);
        {
            float x = s->sa * s->sgn * nz, b = ch_bp(&s->ss1, &s->sk1, x) + 0.5f * ch_bp(&s->ss2, &s->sk2, x);
            sy = s->slvl * b * ((1.0f - s->sring) + s->sring * p_sin(s->rph));
            s->rph += p_inc(s->rinc);
        }
        CHITIN_PROBE(3, sy);
        el += 0.8f * sy;
        er += 0.55f * sy;
        /* the song: clean, centred (at hostile the largest thing in it) */
        so = 0.0f;
        if (s->senv > 1e-5f) {
            so = s->senv * s->slv * p_sin(s->pc + p_pm(s->sidx * p_sin(s->pm)));
            s->pc += p_inc(s->cinc);
            s->pm += p_inc(s->minc_s);
        }
        CHITIN_PROBE(4, so);
        if (s->dry) {
            l = 0.5f * (l + el) + so;
            r = 0.5f * (r + er) + so;
        } else {
            float in, w0, v, wl, wr, o[4], h[4];
            int k;
            /* lopsided drive into the dark: even harmonics, then the DC out */
            for (k = 0; k < 2; k++) {
                float xi = k ? r : l, dv = (p_soft(s->drv * 0.35f * xi + s->dbias) - s->doff) * s->drvi, hv;
                if (!k) {
                    CHITIN_PROBE(7, xi);
                    CHITIN_PROBE(8, dv);
                }
                hv = dv - s->dcx[k] + s->dcr * s->dcy[k];
                s->dcx[k] = dv;
                s->dcy[k] = p_tidy(hv);
                if (k) r = hv + er; else l = hv + el;
            }
            /* into the cavity: four all-passes, then four damped lines mixed by a Hadamard */
            in = 0.5f * (l + r) + 0.1f * so;
            CHITIN_PROBE(9, in);
            for (k = 0; k < CH_NAP; k++) {
                float *b = s->ap[k];
                int32_t sz = s->apl[k] + s->pad, rd = s->api[k] - s->apl[k];
                if (rd < 0) rd += sz;
                v = b[rd];
                w0 = p_tidy(in + s->apg * v);
                in = v - s->apg * w0;
                b[s->api[k]] = w0;
                s->api[k] = s->api[k] + 1 >= sz ? 0 : s->api[k] + 1;
            }
            o[0] = ch_tap(s->fd[0], s->fsz[0], s->fi[0], (float)s->fl[0] + s->mdep * (1.0f - 0.8f * s->wm2.v));
            o[1] = ch_tap(s->fd[1], s->fsz[1], s->fi[1], (float)s->fl[1] + s->mdep * (1.0f + 0.8f * s->wm1.v));
            o[2] = ch_tap(s->fd[2], s->fsz[2], s->fi[2], (float)s->fl[2] + s->mdep * (1.0f - 0.8f * s->wm1.v));
            o[3] = ch_tap(s->fd[3], s->fsz[3], s->fi[3], (float)s->fl[3] + s->mdep * (1.0f + 0.8f * s->wm2.v));
            h[0] = 0.5f * (o[0] + o[1] + o[2] + o[3]);
            h[1] = 0.5f * (o[0] - o[1] + o[2] - o[3]);
            h[2] = 0.5f * (o[0] + o[1] - o[2] - o[3]);
            h[3] = 0.5f * (o[0] - o[1] - o[2] + o[3]);
            for (k = 0; k < 4; k++) {
                s->fs[k] = p_tidy(s->fs[k] + s->fcd * (h[k] * s->fg[k] - s->fs[k]));
                s->fd[k][s->fi[k]] = p_tidy(s->fs[k] + (k == 0 ? in : k == 1 ? -0.8f * in : k == 2 ? 0.9f * in : -0.7f * in));
                s->fi[k] = s->fi[k] + 1 >= s->fsz[k] ? 0 : s->fi[k] + 1;
            }
            wl = 0.55f * (o[0] + 0.7f * o[2]);   /* unequal paths around the centre */
            wr = 0.55f * (o[1] - 0.6f * o[3]);
            {
                float mid = 0.5f * (wl + wr), sd = 0.5f * (wl - wr);
                s->tl2 = p_tidy(s->tl2 + s->tc2 * (sd - s->tl2));   /* the wet's side: its lows taken out (mono low end), */
                sd -= s->tl2;
                s->tl3 = p_tidy(s->tl3 + s->tc2 * (sd - s->tl3));   /* twice: one pole left 250 Hz at -4 dB */
                sd -= s->tl3;
                wl = mid + sd;
                wr = mid - sd;
            }
            l = s->dryg * l + s->wet * wl;
            r = s->dryg * r + s->wet * wr;
            s->tl = p_tidy(s->tl + s->tc * (l - s->tl));
            s->tr = p_tidy(s->tr + s->tc * (r - s->tr));
            l = s->lvl * s->tl + so;
            r = s->lvl * s->tr + so;
        }
        CHITIN_PROBE(10, l);
        lr[2 * i] += ch_safe(CH_OUT * l);   /* a safety, not the level: nothing is touched under 0.7 (-3 dBFS) */
        lr[2 * i + 1] += ch_safe(CH_OUT * r);
    }
}

#endif
