/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE sketches - the renderer and the check, on the desktop (make sketch-render, make sketch-check S=NAME).
 * Built against one sketch's core (sketches/NAME/core.c, sketches/common/sk.h).
 *
 *   sketch_render render OUT.wav SECS [option ...]   SECS of the core to a 16-bit stereo WAV, and the report on stdout
 *   sketch_render check [option ...]                 determinism, NaN, peak, the audibility table: exit 1 on a failure
 *   sketch_render about                              the sketch's title, knobs and SK_ABOUT
 * Options:
 *   seed=N           the core's seed (1)
 *   block=N          frames a call to sk_render, 1..4096 (256, the device's); 0: random sizes 1..256
 *   kN=V             knob N (1..SK_NK) at V (0..1) from the start; NAME=V the same by its name (lower case)
 *   kN=SEC:V         knob N turned to V at SEC seconds (the block is cut there, so any block size gives the same audio)
 *   aud=SECS         how long each audibility render is (16; 0: no table in a render's report)
 *   quick=1          check: the determinism run only (for the sanitizers)
 *
 * What it measures, without ears (nobody here can hear it):
 *   level    peak and rms in dBFS, the crest, the side against the mid (a mono sketch: none)
 *   bands    rms of the mid in ten octave bands, 31 Hz .. 16 kHz (RBJ band-passes an octave wide)
 *   onsets   a peak follower (falling to 1/e in 25 ms) on the mid, and on the mid over 2 kHz, read in 1 ms frames: an onset
 *            where a frame is 6 dB over the lowest of the 15 ms before and over -45 dBFS, 50 ms apart at least in each;
 *            the two lists merged within 20 ms. One before 15 ms is not seen
 *   windows  the same, 30 s at a time: what changes over the render
 *   AUDIBILITY  each knob alone at 0, 0.25, 0.5, 0.75 and 1, the others at their defaults, AUD seconds from the start
 *            each, the same seed. Between neighbouring positions: the rms, the bands (only those within 40 dB of the
 *            loudest band of either render: empty bands moving between two silences are not a move), the envelope (10 ms
 *            frames over -60 dBFS, mean |dB| apart), the onsets' count and their timing (the onsets matched within
 *            60 ms; of those that moved by 1 ms or more, if they are a tenth at least, the mean |shift|). A step MOVED when any of: rms >= 1 dB, a band >= 1.5 dB, the envelope >= 1.5 dB,
 *            the onsets' count by max(2, 5%), their timing >= 3 ms, the side (L-R) >= 1.5 dB when it is within 40 dB
 *            of the whole (a WIDTH knob moves nothing else). Roughly the smallest level and timing changes a
 *            listener notices: a floor, not taste. check fails on any step that did not move. It also renders every
 *            knob with the others all at 0 and all at 1 and warns (does not fail) on a step that did not move there.
 *            A sketch with values under its knobs (SK_DEEP) takes each by name in its unit (kick.start=300, or
 *            kick.start=SEC:300), and check also puts each at its two ends and fails on one that does not move. One that
 *            takes minutes to unfold says where these renders begin: SK_AUD_START(core), in its core.h;
 *            one whose voices are far apart in level, whose value each is and that only that voice is heard: SK_AUD_ALONE(core, p)
 *   check    the same knob script (every knob jumping, some 3.7 s apart, for 60 s) rendered at blocks of 1, 64, 256
 *            and random: the same hash, or FAILED. No NaN or infinity and the peak under full scale (+-1.0) in every
 *            render the check makes. */
#define _POSIX_C_SOURCE 200809L
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SK_STEPS
#define SK_STEPS 16
#endif
#define SR SK_SR
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define MAXEV 4096
#define NB 10                            /* octave bands */
#define AUD_RMS 1.0
#define AUD_BAND 1.5
#define AUD_BAND_GATE 40.0
#define AUD_ENV 1.5
#define AUD_SHIFT 3.0

static float core_mem[SK_MEM_FLOATS > 0 ? SK_MEM_FLOATS : 1];
static sk_core core;

typedef struct { uint64_t t; int k; float v; } knob_ev;
typedef struct {
    uint32_t seed;
    int block;                           /* 0: random */
    float k0[4];
    knob_ev ev[MAXEV];
    int nev;
    int aud;                             /* an audibility render: from SK_AUD_START, where the sketch has one */
} script;

#ifdef SK_DEEP
#define NVAL (SK_NK + SK_DEEP)           /* in a script, value p of SK_PAR is SK_NK + p */
static void put(int k, float v)
{
    if (k < SK_NK)
        sk_set(&core, k, v);
    else
        sk_deep(&core, k - SK_NK, (int)v);
}
#else
#define NVAL SK_NK
#define put(k, v) sk_set(&core, k, v)
#endif

static void script_init(script *s)
{
    int k;
    memset(s, 0, sizeof *s);
    s->seed = 1;
    s->block = 256;
    for (k = 0; k < SK_NK; k++)
        s->k0[k] = SK_DEF[k];
}

static int ev_cmp(const void *a, const void *b)
{
    const knob_ev *x = a, *y = b;
    return x->t < y->t ? -1 : x->t > y->t ? 1 : 0;
}

/* render frames into lr (2 * frames floats) by the script; its events must be sorted */
static void run(const script *s, float *lr, uint64_t frames)
{
    uint64_t t = 0;
    uint32_t rz = 12345u;
    int k, e = 0;
    memset(core_mem, 0, sizeof core_mem);
    memset(&core, 0x5A, sizeof core);    /* a core that leans on a zeroed struct is caught: sk_init must set it all */
    sk_init(&core, s->seed, SK_MEM_FLOATS > 0 ? core_mem : NULL);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, s->k0[k]);
#ifdef SK_AUD_START
    if (s->aud)
        SK_AUD_START(&core);
#endif
#ifdef SK_AUD_ALONE
    if (s->aud > 1)
        SK_AUD_ALONE(&core, s->aud - 1);
#endif
    while (t < frames) {
        uint64_t n;
        while (e < s->nev && s->ev[e].t <= t) {
            put(s->ev[e].k, s->ev[e].v);
            e++;
        }
        if (s->block > 0)
            n = (uint64_t)s->block;
        else {
            rz = rz * 1664525u + 1013904223u;
            n = 1 + (rz >> 24);
        }
        if (n > frames - t)
            n = frames - t;
        if (e < s->nev && s->ev[e].t - t < n)
            n = s->ev[e].t - t;
        sk_render(&core, lr + 2 * t, (uint32_t)n);
        t += n;
    }
}

/* ------------------------------------------------------------------ measures --- */
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } bq;
static void bq_bp(bq *f, double fc, double q)   /* RBJ band-pass, 0 dB at the peak */
{
    double w = 2.0 * M_PI * fc / SR, al = sin(w) / (2.0 * q), a0 = 1.0 + al;
    memset(f, 0, sizeof *f);
    f->b0 = al / a0;
    f->b2 = -al / a0;
    f->a1 = -2.0 * cos(w) / a0;
    f->a2 = (1.0 - al) / a0;
}
static void bq_hp(bq *f, double fc)
{
    double w = 2.0 * M_PI * fc / SR, al = sin(w) / (2.0 * 0.7071), c = cos(w), a0 = 1.0 + al;
    memset(f, 0, sizeof *f);
    f->b0 = (1.0 + c) / 2.0 / a0;
    f->b1 = -(1.0 + c) / a0;
    f->b2 = f->b0;
    f->a1 = -2.0 * c / a0;
    f->a2 = (1.0 - al) / a0;
}
static double bq_run(bq *f, double x)
{
    double y = f->b0 * x + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1;
    f->x1 = x;
    f->y2 = f->y1;
    f->y1 = y;
    return y;
}
static double db(double p) { return p > 1e-12 ? 10.0 * log10(p) : -120.0; }   /* a power in dB */

#define ENV_N 441                        /* 10 ms frames */
#define ON_N 44                          /* 1 ms frames */
#define ON_REL 0.99909                   /* the onsets' peak followers fall to 1/e in 25 ms */
#define WIN_S 30

typedef struct {
    uint64_t frames;
    double peak, rms, side, side_abs, band[NB];
    long bad;                            /* NaN or infinity */
    double *env;                         /* 10 ms frames, dB */
    long nenv;
    long *on;                            /* onsets, in frames */
    long non, non_hi;
    int nwin;
    double win_rms[64], win_lo[64], win_hi[64];
    long win_on[64];
} meas;

static const double BAND_HZ[NB] = { 31.25, 62.5, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };

static long onsets_of(const double *fr, long n, long *out)
{
    long i, c = 0, last = -1000;
    for (i = 15; i < n; i++) {
        double lo = fr[i - 1];
        int b;
        for (b = 2; b <= 15; b++)        /* the lowest of the 15 ms before */
            lo = fr[i - b] < lo ? fr[i - b] : lo;
        if (fr[i] > -45.0 && fr[i] - lo >= 6.0 && i - last >= 50) {
            out[c++] = i * ON_N;
            last = i;
        }
    }
    return c;
}

static int lcmp(const void *a, const void *b) { long x = *(const long *)a, y = *(const long *)b; return x < y ? -1 : x > y; }

static void measure(const float *lr, uint64_t frames, meas *m)
{
    bq bands[NB], hp, wl, wh;
    double pb[NB] = {0}, ps = 0, pm = 0, pmid = 0, e10 = 0, wp = 0, wlo = 0, whi = 0;
    double *fa, *fh, ea = 0, eh = 0, ef = 0, efh = 0;
    long nfr = (long)(frames / ON_N), *oa, *oh, na, nh, i, j;
    uint64_t t;
    int b, w;
    memset(m, 0, sizeof *m);
    m->frames = frames;
    for (b = 0; b < NB; b++)
        bq_bp(&bands[b], BAND_HZ[b], 1.414);
    bq_hp(&hp, 2000.0);
    bq_bp(&wl, 62.5, 0.7);               /* the windows' low (some 31..125 Hz) and high (over 2 kHz) */
    bq_hp(&wh, 2000.0);
    m->nenv = (long)(frames / ENV_N);
    m->env = calloc((size_t)m->nenv + 1, sizeof(double));
    fa = calloc((size_t)nfr + 1, sizeof(double));
    fh = calloc((size_t)nfr + 1, sizeof(double));
    for (t = 0; t < frames; t++) {
        double l = lr[2 * t], r = lr[2 * t + 1], mid, side, h;
        if (!isfinite(l) || !isfinite(r)) {
            m->bad++;
            l = r = 0.0;
        }
        if (fabs(l) > m->peak) m->peak = fabs(l);
        if (fabs(r) > m->peak) m->peak = fabs(r);
        mid = 0.5 * (l + r);
        side = 0.5 * (l - r);
        pm += 0.5 * (l * l + r * r);
        pmid += mid * mid;
        ps += side * side;
        for (b = 0; b < NB; b++) {
            double y = bq_run(&bands[b], mid);
            pb[b] += y * y;
        }
        h = bq_run(&hp, mid);
        e10 += mid * mid;
        ef = fabs(mid) > ef * ON_REL ? fabs(mid) : ef * ON_REL;   /* peak followers: the onsets' envelopes */
        efh = fabs(h) > efh * ON_REL ? fabs(h) : efh * ON_REL;
        if (ef > ea) ea = ef;
        if (efh > eh) eh = efh;
        wp += mid * mid;
        { double y = bq_run(&wl, mid); wlo += y * y; }
        { double y = bq_run(&wh, mid); whi += y * y; }
        if ((t + 1) % ENV_N == 0) {
            m->env[(t + 1) / ENV_N - 1] = db(e10 / ENV_N);
            e10 = 0;
        }
        if ((t + 1) % ON_N == 0) {
            fa[(t + 1) / ON_N - 1] = db(ea * ea);
            fh[(t + 1) / ON_N - 1] = db(eh * eh);
            ea = eh = 0;
        }
        if ((t + 1) % (WIN_S * SR) == 0 && m->nwin < 64) {
            m->win_rms[m->nwin] = db(wp / (WIN_S * SR));
            m->win_lo[m->nwin] = db(wlo / (WIN_S * SR));
            m->win_hi[m->nwin] = db(whi / (WIN_S * SR));
            m->nwin++;
            wp = wlo = whi = 0;
        }
    }
    m->rms = db(pm / (double)frames);
    m->side = db(ps / (double)frames) - db(pmid / (double)frames);
    m->side_abs = db(ps / (double)frames);
    for (b = 0; b < NB; b++)
        m->band[b] = db(pb[b] / (double)frames);
    oa = malloc(sizeof(long) * ((size_t)nfr + 1));
    oh = malloc(sizeof(long) * ((size_t)nfr + 1));
    na = onsets_of(fa, nfr, oa);
    nh = onsets_of(fh, nfr, oh);
    m->non_hi = nh;
    m->on = malloc(sizeof(long) * ((size_t)(na + nh) + 1));
    for (i = 0; i < na; i++)             /* merged: a high onset within 20 ms of a full one is the same one */
        m->on[m->non++] = oa[i];
    for (i = 0; i < nh; i++) {
        int dup = 0;
        for (j = 0; j < na && !dup; j++)
            dup = labs(oa[j] - oh[i]) < SR / 50;
        if (!dup)
            m->on[m->non++] = oh[i];
    }
    qsort(m->on, (size_t)m->non, sizeof(long), lcmp);
    for (i = 0; i < m->non; i++) {
        w = (int)(m->on[i] / (WIN_S * SR));
        if (w < 64)
            m->win_on[w]++;
    }
    free(fa);
    free(fh);
    free(oa);
    free(oh);
}

static void meas_free(meas *m)
{
    free(m->env);
    free(m->on);
}

/* ------------------------------------------------------------- audibility --- */
typedef struct {
    double d_rms, d_band, d_env, shift, d_side;
    int band, d_on;
    int moved;
} step_d;

static step_d compare(const meas *a, const meas *b)
{
    step_d s;
    double top = -200, sum = 0, ssum = 0;
    long i, j, n = 0, ns = 0, nm = 0;
    int k;
    memset(&s, 0, sizeof s);
    s.band = -1;
    s.d_rms = b->rms - a->rms;
    for (k = 0; k < NB; k++) {
        if (a->band[k] > top) top = a->band[k];
        if (b->band[k] > top) top = b->band[k];
    }
    for (k = 0; k < NB; k++) {
        double d = fabs(b->band[k] - a->band[k]);
        if ((a->band[k] > top - AUD_BAND_GATE || b->band[k] > top - AUD_BAND_GATE) && d > s.d_band) {
            s.d_band = d;
            s.band = k;
        }
    }
    for (i = 0; i < a->nenv && i < b->nenv; i++) {
        double x = a->env[i] < -80 ? -80 : a->env[i], y = b->env[i] < -80 ? -80 : b->env[i];
        if (x > -60 || y > -60) {
            sum += fabs(x - y);
            n++;
        }
    }
    s.d_env = n ? sum / (double)n : 0.0;
    if (a->side_abs > a->rms - AUD_BAND_GATE || b->side_abs > b->rms - AUD_BAND_GATE)   /* the side, when there is one */
        s.d_side = b->side_abs - a->side_abs;
    s.d_on = (int)(b->non - a->non);
    for (i = 0; i < a->non; i++) {       /* each onset of a to the nearest of b, within 60 ms */
        long bd = SR;
        for (j = 0; j < b->non; j++)
            if (labs(b->on[j] - a->on[i]) < bd)
                bd = labs(b->on[j] - a->on[i]);
        if (bd <= SR * 6 / 100) {
            nm++;
            if (bd >= SR / 1000) {       /* the onsets that moved by a millisecond or more */
                ssum += (double)bd;
                ns++;
            }
        }
    }
    s.shift = ns && ns * 10 >= nm ? 1000.0 * ssum / (double)ns / SR : 0.0;   /* a tenth of them at least */
    {
        long mx = a->non > b->non ? a->non : b->non, lim = mx / 20 > 2 ? mx / 20 : 2;
        s.moved = fabs(s.d_rms) >= AUD_RMS || s.d_band >= AUD_BAND || s.d_env >= AUD_ENV || labs((long)s.d_on) >= lim ||
                  s.shift >= AUD_SHIFT || fabs(s.d_side) >= AUD_BAND;
    }
    return s;
}

static const char *const CTX_NAME[3] = { "the others at their defaults", "the others all at 0", "the others all at 1" };
static double g_peak;
static long g_bad;

/* the table for one context; returns the steps that did not move */
static int audibility(uint32_t seed, double secs, int ctx, int print)
{
    static const float POS[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
    uint64_t frames = (uint64_t)(secs * SR);
    float *lr = malloc(sizeof(float) * 2 * frames);
    script s;
    meas m[5];
    int k, p, dead = 0;
    if (print)
        printf("\n%-8s %4s  %6s %6s %6s %6s %6s | %-9s %6s %10s %6s %6s %6s %7s  %s\n", "knob", "pos", "rms", "low", "mid", "high",
               "onsets", "step", "d rms", "d band", "d side", "d env", "d ons", "shift", "");
    for (k = 0; k < SK_NK; k++) {
        for (p = 0; p < 5; p++) {
            int j;
            script_init(&s);
            s.seed = seed;
            s.aud = 1 + k;               /* (value k is knob k) */
            for (j = 0; j < SK_NK; j++)
                s.k0[j] = ctx == 0 ? SK_DEF[j] : ctx == 1 ? 0.0f : 1.0f;
            s.k0[k] = POS[p];
#ifdef SK_DEEP
            if (SK_PAR[k].need) {        /* (what would hide it out of the way, as for the values under the knobs) */
                s.ev[s.nev].k = SK_NK + SK_PAR[k].need - 1;
                s.ev[s.nev++].v = SK_PAR[k].need_use;
            }
#endif
            run(&s, lr, frames);
            measure(lr, frames, &m[p]);
            if (m[p].peak > g_peak) g_peak = m[p].peak;
            g_bad += m[p].bad;
        }
        for (p = 0; p < 5; p++) {
            double lo = 10 * log10(pow(10, m[p].band[0] / 10) + pow(10, m[p].band[1] / 10) + pow(10, m[p].band[2] / 10) + 1e-12),
                   mi = 10 * log10(pow(10, m[p].band[3] / 10) + pow(10, m[p].band[4] / 10) + pow(10, m[p].band[5] / 10) + 1e-12),
                   hi = 10 * log10(pow(10, m[p].band[6] / 10) + pow(10, m[p].band[7] / 10) + pow(10, m[p].band[8] / 10) +
                                   pow(10, m[p].band[9] / 10) + 1e-12);
            if (print)
                printf("%-8s %4.2f  %6.1f %6.1f %6.1f %6.1f %6ld |", p ? "" : SK_KNOB[k], POS[p], m[p].rms, lo, mi, hi, m[p].non);
            if (p == 0) {
                if (print)
                    printf("\n");
                continue;
            }
            {
                step_d d = compare(&m[p - 1], &m[p]);
                char bt[24];
                if (d.band >= 0)
                    snprintf(bt, sizeof bt, "%.1f@%g", d.band >= 0 ? d.d_band : 0.0, BAND_HZ[d.band] >= 1000 ? BAND_HZ[d.band] / 1000 : BAND_HZ[d.band]);
                else
                    snprintf(bt, sizeof bt, "-");
                if (d.band >= 0 && BAND_HZ[d.band] >= 1000)
                    strcat(bt, "k");
                if (print)
                    printf(" %.2f-%.2f %+6.1f %10s %+6.1f %6.1f %+6d %7.1f  %s\n", POS[p - 1], POS[p], d.d_rms, bt, d.d_side, d.d_env, d.d_on, d.shift,
                           d.moved ? "moved" : ctx ? "STILL (warning)" : "DEAD");
                if (!d.moved) {
                    dead++;
                    if (!print)
                        printf("  %s: %s %.2f-%.2f does not move (%s)\n", ctx ? "warning" : "DEAD", SK_KNOB[k], POS[p - 1], POS[p],
                               CTX_NAME[ctx]);
                }
            }
        }
        for (p = 0; p < 5; p++)
            meas_free(&m[p]);
    }
    free(lr);
    return dead;
}

#ifdef SK_DEEP
/* every value under the knobs at its two ends, the rest at their defaults (and what would silence it out of the way) */
static int deep_audibility(uint32_t seed, double secs)
{
    uint64_t frames = (uint64_t)(secs * SR);
    float *lr = malloc(sizeof(float) * 2 * frames);
    int p, e, dead = 0;
    for (p = SK_NK; p < SK_DEEP; p++) {
        const sk_par *q = &SK_PAR[p];
        meas m[2];
        step_d d;
        for (e = 0; e < 2; e++) {
            script s;
            script_init(&s);
            s.seed = seed;
            s.aud = 1 + p;
            {                            /* and what silences that one, as far back as it goes */
                const sk_par *by = q;
                int deep;
                for (deep = 0; by->need && deep < 4; deep++) {
                    s.ev[s.nev].k = SK_NK + by->need - 1;
                    s.ev[s.nev++].v = by->need_use;
                    by = &SK_PAR[by->need - 1];
                }
            }
            s.ev[s.nev].k = SK_NK + p;
            s.ev[s.nev++].v = e ? q->hi : q->lo;
            run(&s, lr, frames);
            measure(lr, frames, &m[e]);
            if (m[e].peak > g_peak) g_peak = m[e].peak;
            g_bad += m[e].bad;
        }
        d = compare(&m[0], &m[1]);
        if (!d.moved) {
            printf("  DEAD: %s from %d to %d does not move (rms %.1f, band %.1f, envelope %.1f dB)\n", q->name, q->lo, q->hi, d.d_rms,
                   d.d_band, d.d_env);
            dead++;
        }
        meas_free(&m[0]);
        meas_free(&m[1]);
    }
    free(lr);
    return dead;
}
#endif

static void aud_header(double secs, int ctx)
{
    printf("\nAUDIBILITY, %s: each knob alone at 0, 0.25, 0.5, 0.75 and 1, %g s from the start each. rms, low (31..125 Hz),\n"
           "mid (250 Hz..1 kHz) and high (2..16 kHz) in dB; a step between two positions MOVED when the rms moved >= %.1f dB,\n"
           "a band >= %.1f dB (bands within %.0f dB of the loudest), the envelope >= %.1f dB, the onsets' count by max(2, 5%%)\n"
           "or their timing (shift, ms) >= %.0f ms, or the side (L-R, when it is within %.0f dB of the whole) >= %.1f dB.\n"
           "d band: the band that moved most (its dB @ its centre)\n",
           CTX_NAME[ctx], secs, AUD_RMS, AUD_BAND, AUD_BAND_GATE, AUD_ENV, AUD_SHIFT, AUD_BAND_GATE, AUD_BAND);
}

/* ------------------------------------------------------------------ the rest --- */
static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void w16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }
static int write_wav(const char *path, const float *lr, uint64_t frames)
{
    FILE *f = fopen(path, "wb");
    uint64_t i;
    if (!f)
        return -1;
    fwrite("RIFF", 1, 4, f);
    w32(f, (uint32_t)(36 + frames * 4));
    fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16);
    w16(f, 1);
    w16(f, 2);
    w32(f, SR);
    w32(f, SR * 4);
    w16(f, 4);
    w16(f, 16);
    fwrite("data", 1, 4, f);
    w32(f, (uint32_t)(frames * 4));
    for (i = 0; i < frames * 2; i++) {
        float x = lr[i];
        int v = isfinite(x) ? (int)lrintf(x * 32767.0f) : 0;
        int16_t s = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        fwrite(&s, 2, 1, f);
    }
    return fclose(f);
}

static uint64_t hash_of(const float *lr, uint64_t n)   /* FNV-1a over the samples' bits */
{
    uint64_t h = 1469598103934665603ull, i;
    for (i = 0; i < n * 2; i++) {
        uint32_t b;
        memcpy(&b, &lr[i], 4);
        h = (h ^ b) * 1099511628211ull;
    }
    return h;
}

static int knob_of(const char *name, int len)
{
    int k;
    if (len == 2 && name[0] == 'k' && name[1] >= '1' && name[1] < '1' + SK_NK)
        return name[1] - '1';
    for (k = 0; k < SK_NK; k++) {
        const char *n = SK_KNOB[k];
        int i;
        for (i = 0; i < len && n[i] && (name[i] == n[i] || name[i] == n[i] + 32); i++)
            ;
        if (i == len && !n[i])
            return k;
    }
#ifdef SK_DEEP
    for (k = SK_NK; k < SK_DEEP; k++)
        if ((int)strlen(SK_PAR[k].name) == len && !strncmp(SK_PAR[k].name, name, (size_t)len))
            return SK_NK + k;
#endif
    return -1;
}

static int parse(script *s, int argc, char **argv, double *aud, int *quick)
{
    int i;
    for (i = 0; i < argc; i++) {
        const char *a = argv[i], *eq = strchr(a, '=');
        int k;
        if (!eq) {
            fprintf(stderr, "sketch_render: %s: NAME=VALUE\n", a);
            return -1;
        }
        if (!strncmp(a, "seed=", 5))
            s->seed = (uint32_t)strtoul(eq + 1, NULL, 10);
        else if (!strncmp(a, "block=", 6))
            s->block = atoi(eq + 1);
        else if (!strncmp(a, "aud=", 4))
            *aud = atof(eq + 1);
        else if (!strncmp(a, "quick=", 6))
            *quick = atoi(eq + 1);
        else if ((k = knob_of(a, (int)(eq - a))) >= 0) {
            const char *c = strchr(eq + 1, ':');
            if (!c && k < SK_NK)
                s->k0[k] = (float)atof(eq + 1);
            else if (s->nev < MAXEV) {
                s->ev[s->nev].t = c ? (uint64_t)(atof(eq + 1) * SR + 0.5) : 0;
                s->ev[s->nev].k = k;
                s->ev[s->nev].v = (float)atof(c ? c + 1 : eq + 1);
                s->nev++;
            }
        } else {
            fprintf(stderr, "sketch_render: %s: no such option or knob (k1..k%d, or a knob's name)\n", a, SK_NK);
            return -1;
        }
    }
    if (s->block < 0 || s->block > 4096) {
        fprintf(stderr, "sketch_render: block=%d: 0 (random) or 1..4096\n", s->block);
        return -1;
    }
    qsort(s->ev, (size_t)s->nev, sizeof(knob_ev), ev_cmp);
    return 0;
}

static const char *ev_name(int k)
{
#ifdef SK_DEEP
    if (k >= SK_NK)
        return SK_PAR[k - SK_NK].name;
#endif
    return SK_KNOB[k];
}

static void report(const script *s, const meas *m, double secs)
{
    int b, k, w;
    printf("TM SKETCH %s - %g s, seed %u, block %d. Nobody here has heard it: this is what was measured.\n", SK_TITLE, secs,
           s->seed, s->block);
    printf("knobs at the start:");
    for (k = 0; k < SK_NK; k++)
        printf(" %s %.2f", SK_KNOB[k], s->k0[k]);
    printf("\n");
    for (k = 0; k < s->nev; k++)
        printf("  at %.2f s: %s to %.2f\n", (double)s->ev[k].t / SR, ev_name(s->ev[k].k), s->ev[k].v);
    printf("level: peak %.1f dBFS, rms %.1f dBFS, crest %.1f dB, side %s%.1f dB against the mid%s\n", db(m->peak * m->peak),
           m->rms, db(m->peak * m->peak) - m->rms, "", m->side < -100 ? -120.0 : m->side, m->side < -100 ? " (mono)" : "");
    if (m->bad)
        printf("NON-FINITE SAMPLES: %ld\n", m->bad);
    printf("bands (dB rms of the mid):");
    for (b = 0; b < NB; b++)
        printf(" %g%s %.1f", BAND_HZ[b] >= 1000 ? BAND_HZ[b] / 1000 : BAND_HZ[b], BAND_HZ[b] >= 1000 ? "k" : "", m->band[b]);
    printf("\nonsets: %ld (%.1f a minute), %ld of them seen over 2 kHz\n", m->non, (double)m->non * 60.0 / secs, m->non_hi);
    if (m->nwin > 1) {
        printf("by %d s: %6s %6s %6s %7s\n", WIN_S, "rms", "low", "high", "onsets");
        for (w = 0; w < m->nwin; w++)
            printf("  %4d s %6.1f %6.1f %6.1f %7ld\n", w * WIN_S, m->win_rms[w], m->win_lo[w], m->win_hi[w], m->win_on[w]);
    }
}

/* the determinism script: every knob jumps, some 3.7 s apart, for secs */
static void det_script(script *s, uint32_t seed, double secs)
{
    uint32_t z = 777u;
    double t;
    int k = 0;
    script_init(s);
    s->seed = seed;
    for (t = 1.3; t < secs && s->nev < MAXEV; t += 3.7 * SK_NK / NVAL) {
        z = z * 1664525u + 1013904223u;
        s->ev[s->nev].t = (uint64_t)(t * SR);
        s->ev[s->nev].k = k;
        s->ev[s->nev].v = (float)(z >> 8) / 16777216.0f;
        s->nev++;
#ifdef SK_DEEP
        if (k >= SK_NK) {
            const sk_par *q = &SK_PAR[k - SK_NK];
            s->ev[s->nev - 1].v = (float)(int)((float)q->lo + (float)(q->hi - q->lo) * s->ev[s->nev - 1].v);
        }
#endif
        k = (k + 1) % NVAL;
    }
}

int main(int argc, char **argv)
{
    script s;
    double aud = 16.0;
    int quick = 0;
    script_init(&s);
    if (argc >= 2 && !strcmp(argv[1], "about")) {
        int k;
        printf("%s\n%s\n", SK_TITLE, SK_ABOUT);
        for (k = 0; k < SK_NK; k++)
            printf("K%d %s %.2f\n", k + 1, SK_KNOB[k], SK_DEF[k]);
        return 0;
    }
    if (argc >= 4 && !strcmp(argv[1], "render")) {
        double secs = atof(argv[3]);
        uint64_t frames = (uint64_t)(secs * SR);
        float *lr;
        meas m;
        int dead;
        if (parse(&s, argc - 4, argv + 4, &aud, &quick) || frames == 0)
            return 2;
        lr = malloc(sizeof(float) * 2 * frames);
        run(&s, lr, frames);
        measure(lr, frames, &m);
        report(&s, &m, secs);
        if (write_wav(argv[2], lr, frames)) {
            fprintf(stderr, "sketch_render: cannot write %s\n", argv[2]);
            return 2;
        }
        if (aud > 0) {
            aud_header(aud, 0);
            dead = audibility(s.seed, aud, 0, 1);
            printf("%s\n", dead ? "some knob does nothing somewhere (DEAD above)" : "every knob moved the sound at every step");
        }
        meas_free(&m);
        free(lr);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "check")) {
        static const int BLK[4] = { 1, 64, 256, 0 };
        double secs;
        uint64_t frames, h[4];
        float *lr;
        int i, fail = 0, dead, warn = 0;
        if (parse(&s, argc - 2, argv + 2, &aud, &quick))
            return 2;
        secs = quick ? 20.0 : 60.0;
        frames = (uint64_t)(secs * SR);
        lr = malloc(sizeof(float) * 2 * frames);
        printf("TM SKETCH %s: the check (nobody here can hear it; this is what can be measured)\n", SK_TITLE);
        for (i = 0; i < 4; i++) {
            meas m;
            det_script(&s, s.seed, secs);
            s.block = BLK[i];
            run(&s, lr, frames);
            h[i] = hash_of(lr, frames);
            measure(lr, frames, &m);
            if (m.peak > g_peak) g_peak = m.peak;
            g_bad += m.bad;
            meas_free(&m);
        }
        if (h[0] == h[1] && h[1] == h[2] && h[2] == h[3])
            printf("  determinism: %g s of every knob jumping, blocks of 1, 64, 256 and random: the same hash %016llx: ok\n", secs,
                   (unsigned long long)h[0]);
        else {
            printf("  determinism: FAILED: %016llx %016llx %016llx %016llx (blocks 1, 64, 256, random)\n", (unsigned long long)h[0],
                   (unsigned long long)h[1], (unsigned long long)h[2], (unsigned long long)h[3]);
            fail = 1;
        }
        if (!quick) {
            dead = audibility(s.seed, aud, 0, 0);
            if (dead) {
                printf("  audibility: FAILED: %d step%s of %d did not move (the table: make sketch-render)\n", dead, dead > 1 ? "s" : "",
                       4 * SK_NK);
                fail = 1;
            } else
                printf("  audibility: every knob alone moved the sound at every quarter of its turn (%d steps, %g s each): ok\n",
                       4 * SK_NK, aud);
#ifdef SK_DEEP
            dead = deep_audibility(s.seed, aud);
            if (dead)
                fail = 1;
            printf("  the %d values under the knobs, each at its two ends: %s\n", SK_DEEP - SK_NK, dead ? "FAILED (DEAD above)" : "every one moved the sound: ok");
#endif
            if (SK_NK > 1) {
                warn = audibility(s.seed, aud, 1, 0) + audibility(s.seed, aud, 2, 0);
                printf("  the knobs with the others all at 0 and all at 1: %s\n", warn ? "some step did not move (warnings above)" : "every step moved");
            }
        }
        if (g_bad) {
            printf("  NaN or infinity: FAILED: %ld samples\n", g_bad);
            fail = 1;
        } else
            printf("  no NaN or infinity in any render: ok\n");
        if (g_peak >= 1.0) {
            printf("  peak: FAILED: %.3f, at or over full scale\n", g_peak);
            fail = 1;
        } else
            printf("  peak in every render %.3f (%.1f dBFS): under full scale: ok\n", g_peak, db(g_peak * g_peak));
        free(lr);
        printf("%s\n", fail ? "sketch check FAILED" : "sketch check: ok");
        return fail;
    }
    fprintf(stderr, "usage: sketch_render render OUT.wav SECS [seed=N] [block=N] [kN=V] [kN=SEC:V] [aud=SECS]\n"
                    "       sketch_render check [seed=N] [aud=SECS] [quick=1]\n"
                    "       sketch_render about\n");
    return 2;
}
