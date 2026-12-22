/* SPDX-License-Identifier: MPL-2.0 */
/* studies/lab.c - the sound lab: renders and measures one study (studies/NAME/NAME.h, studies/NAME/study.txt).
 * Built once per study (studies/studies.mk) with -DSTUDY=name -DSTUDYU=NAME -DSTUDY_H='"name/name.h"'; the study's
 * functions are reached by pasting its prefix, so the header is the one a sketch includes unchanged.
 *
 *   lab render OUTDIR [stab=SECS] [cost=0]  every file study.txt asks for, into OUTDIR: WAVs, measure.tsv, report.txt and
 *                                            section.html (the study's part of site/sketch/studies/index.html)
 *   lab check [quick=1]                     determinism (blocks of 1, 64, 256 and random; junk-filled and zeroed state),
 *                                            no NaN or infinity, peak under full scale, at 44.1 and 88.2 kHz: exit 1 on a failure
 *   lab selftest                            the instrument on signals whose answers are known: exit 1 when it misreads one
 *
 * The analysis is the host's (double, libm, malloc): the study itself stays plain single-precision C. Nobody here can
 * hear anything; these are measurements, and passing them says nothing about whether it sounds good. */
#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
#define F(x) CAT(STUDY, x)                /* F(_init) is sine_init */
#define M(x) CAT(STUDYU, x)               /* M(_NP) is SINE_NP */
#define STR_(x) #x
#define STR(x) STR_(x)
#include STUDY_H
#include "p_kick.h"

typedef F(_t) st_t;
#define NP M(_NP)
#define PNAME M(_PNAME)
#define PDEF M(_PDEF)
#define HAS_TRIG M(_HAS_TRIGGER)
#define HAS_DRY M(_HAS_DRY)
#define HAS_2X M(_HAS_2X)                 /* the study runs at any rate (NAME_init_sr): the 2x aliasing render */
#define NAME STR(STUDY)

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_SQRT2
#define M_SQRT2 1.41421356237309504880
#endif
#define SR1 44100.0
#define NFFT 4096
#define HOP 2048
#define NB 10                             /* octave bands, 31.25 Hz .. 16 kHz */

/* ------------------------------------------------------------------------------------------------ events and runs */

enum { EV_TRIG, EV_SET, EV_DRY, EV_KICK, EV_CUT };
typedef struct { int64_t t; int type, p, seq; float v; } ev_t;
typedef struct { ev_t *e; int n, cap; } evl;

static void ev_add(evl *l, int64_t t, int type, int p, float v)
{
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 256;
        l->e = realloc(l->e, (size_t)l->cap * sizeof *l->e);
        if (!l->e) { fprintf(stderr, "lab: out of memory\n"); exit(2); }
    }
    l->e[l->n].t = t; l->e[l->n].type = type; l->e[l->n].p = p; l->e[l->n].v = v; l->e[l->n].seq = l->n;
    l->n++;
}
static int ev_cmp(const void *a, const void *b)
{
    const ev_t *x = a, *y = b;
    if (x->t != y->t) return x->t < y->t ? -1 : 1;
    return x->seq - y->seq;
}
static void ev_sort(evl *l) { if (l->n) qsort(l->e, (size_t)l->n, sizeof *l->e, ev_cmp); }
static void ev_free(evl *l) { free(l->e); l->e = NULL; l->n = l->cap = 0; }

/* the minimal context a study declares (study.txt's context line) */
typedef struct {
    int kind;                             /* 0 alone, 1 pattern, 2 over a dry kick */
    double bpm;
    char steps[65];
    int nsteps;
    double kick_db;
} ctx_t;
static ctx_t CTX = { 0, 122.0, "", 0, -18.0 };

/* the context's events into l, from 0 to `until` samples at rate sr: the study's strikes (pattern, or one at the start
 * when alone) and, with kick, the kick on every beat (into the mix only) */
static void ctx_events(evl *l, double sr, int64_t until, int with_kick)
{
    double step = 60.0 / CTX.bpm / 4.0;
    int64_t i;
    (void)with_kick;
#if HAS_TRIG
    if (CTX.nsteps == 0 || CTX.kind == 0)
        ev_add(l, 0, EV_TRIG, 0, 1.0f);
    else
        for (i = 0; ; i++) {
            int64_t t = llround((double)i * step * sr);
            char c = CTX.steps[i % CTX.nsteps];
            if (t >= until) break;
            if (c == 'x' || c == 'X') ev_add(l, t, EV_TRIG, 0, 1.0f);
            else if (c == 'o') ev_add(l, t, EV_TRIG, 0, 0.6f);
            else if (c == 'w') ev_add(l, t, EV_TRIG, 0, 0.3f);
        }
#endif
    if (CTX.kind == 2 && with_kick)
        for (i = 0; ; i += 4) {
            int64_t t = llround((double)i * step * sr);
            if (t >= until) break;
            ev_add(l, t, EV_KICK, 0, 1.0f);
        }
}

typedef struct {
    double sr;
    int64_t n;
    int block;                            /* frames a render call; 0: random 1..256 */
    uint32_t seed;
    float p0[NP];                         /* the params from the start */
    int dry0, junk, kick;                 /* kick: the context's kick into mix */
    const evl *ev;
    float *stem, *mix;                    /* n*2 each; mix may be NULL */
    double ns;                            /* time in the study's render calls */
    int minutes;
    double min_ns[64];
    long min_sub[64];                     /* subnormal floats in the pool at each minute's end */
    uint64_t hash;
} run_t;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static long count_sub(const float *m, long n)
{
    long i, c = 0;
    for (i = 0; i < n; i++)
        if (fpclassify(m[i]) == FP_SUBNORMAL) c++;
    return c;
}

/* one render: the study from its seed, events applied on their sample, blocks cut there, so any block size gives the
 * same audio when the study counts in samples */
static void run(run_t *r)
{
    st_t *s = malloc(sizeof(st_t));
    long memn = (long)(M(_MEM)(r->sr));
    float *mem = calloc((size_t)(memn > 0 ? memn : 1), sizeof(float));
    p_kick kk;
    int64_t t = 0, minute = llround(60.0 * r->sr);
    int ei = 0, i, m = 0;
    uint32_t bz = 0x9e3779b9u;
    uint64_t h = 1469598103934665603ull, t0;
    double mns = 0;
    if (!s || !mem) { fprintf(stderr, "lab: out of memory\n"); exit(2); }
    memset(s, r->junk ? 0xA5 : 0, sizeof(st_t));        /* junk: a field init forgets shows as a different hash */
    memset(&kk, 0, sizeof kk);
#if HAS_2X
    F(_init_sr)(s, r->seed, mem, (float)r->sr);
#else
    if (r->sr != SR1) { fprintf(stderr, "lab: %s runs at 44.1 kHz only (no %s_HAS_2X)\n", NAME, STR(STUDYU)); exit(2); }
    F(_init)(s, r->seed, mem);
#endif
    for (i = 0; i < NP; i++)
        if (r->p0[i] != PDEF[i]) F(_set)(s, i, r->p0[i]);
#if HAS_DRY
    F(_dry)(s, r->dry0);
#endif
    r->ns = 0;
    r->minutes = 0;
    memset(r->stem, 0, (size_t)r->n * 2 * sizeof(float));
    while (t < r->n) {
        int64_t end = r->n, nm = (int64_t)(m + 1) * minute;
        while (ei < (r->ev ? r->ev->n : 0) && r->ev->e[ei].t <= t) {
            const ev_t *e = &r->ev->e[ei++];
            switch (e->type) {
            case EV_TRIG:
#if HAS_TRIG
                F(_trigger)(s, e->v);
#endif
                break;
            case EV_SET: F(_set)(s, e->p, e->v); break;
            case EV_DRY:
#if HAS_DRY
                F(_dry)(s, (int)e->v);
#endif
                break;
            case EV_KICK: if (r->kick) p_kick_lowblow(&kk, e->v); break;
            default: break;
            }
        }
        if (ei < (r->ev ? r->ev->n : 0) && r->ev->e[ei].t < end) end = r->ev->e[ei].t;
        if (nm < end) end = nm;
        while (t < end) {
            int64_t b = r->block > 0 ? r->block : (int64_t)((bz = bz * 1664525u + 1013904223u) >> 24) + 1;
            if (b > end - t) b = end - t;
            t0 = now_ns();
            F(_render)(s, r->stem + 2 * t, (uint32_t)b);
            mns += (double)(now_ns() - t0);
            t += b;
        }
        if (t == nm && m < 64) {
            r->min_ns[m] = mns / (double)minute;
            r->min_sub[m] = count_sub(mem, memn);
            r->ns += mns;
            mns = 0;
            m++;
            r->minutes = m;
        }
    }
    r->ns += mns;
    {
        int64_t k;
        const uint8_t *b = (const uint8_t *)r->stem;
        for (k = 0; k < r->n * 2 * (int64_t)sizeof(float); k++) { h ^= b[k]; h *= 1099511628211ull; }
        r->hash = h;
    }
    if (r->mix) {
        int64_t k;
        float kg = (float)pow(10.0, CTX.kick_db / 20.0);
        ei = 0;
        memset(&kk, 0, sizeof kk);
        for (k = 0; k < r->n; k++) {
            float y = 0.0f;
            while (r->kick && ei < (r->ev ? r->ev->n : 0) && r->ev->e[ei].t <= k) {
                if (r->ev->e[ei].type == EV_KICK) p_kick_lowblow(&kk, r->ev->e[ei].v);
                ei++;
            }
            if (r->kick) y = kg * p_kick_run(&kk);
            r->mix[2 * k] = r->stem[2 * k] + y;
            r->mix[2 * k + 1] = r->stem[2 * k + 1] + y;
        }
    }
    free(mem);
    free(s);
}

static void run_defaults(run_t *r, double sr, double secs, const evl *ev)
{
    int i;
    memset(r, 0, sizeof *r);
    r->sr = sr;
    r->n = llround(secs * sr);
    r->block = 256;
    r->seed = 1;
    for (i = 0; i < NP; i++) r->p0[i] = PDEF[i];
    r->ev = ev;
    r->stem = malloc((size_t)r->n * 2 * sizeof(float));
    if (!r->stem) { fprintf(stderr, "lab: out of memory\n"); exit(2); }
}

/* ---------------------------------------------------------------------------------------------------------- WAV */

static void w32(FILE *f, uint32_t v) { uint8_t b[4] = { v, v >> 8, v >> 16, v >> 24 }; fwrite(b, 1, 4, f); }
static void w16(FILE *f, uint16_t v) { uint8_t b[2] = { v & 255, v >> 8 }; fwrite(b, 1, 2, f); }
static int write_wav(const char *path, const float *lr, int64_t frames, double gain)
{
    FILE *f = fopen(path, "wb");
    int64_t i;
    if (!f) { fprintf(stderr, "lab: cannot write %s\n", path); exit(2); }
    fwrite("RIFF", 1, 4, f); w32(f, (uint32_t)(36 + frames * 4)); fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16); w16(f, 1); w16(f, 2); w32(f, 44100); w32(f, 44100 * 4); w16(f, 4); w16(f, 16);
    fwrite("data", 1, 4, f); w32(f, (uint32_t)(frames * 4));
    for (i = 0; i < frames * 2; i++) {
        double x = lr[i] * gain;
        long v = isfinite(x) ? lrint(x * 32767.0) : 0;
        int16_t s = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        fwrite(&s, 2, 1, f);
    }
    return fclose(f);
}

/* ---------------------------------------------------------------------------------------------------- analysis */

static void fft(double *re, double *im, int n)
{
    int i, j, k, len;
    for (i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (len = 2; len <= n; len <<= 1) {
        double a = -2.0 * M_PI / len, wr = cos(a), wi = sin(a);
        for (i = 0; i < n; i += len) {
            double cr = 1, ci = 0;
            for (k = 0; k < len / 2; k++) {
                double ur = re[i + k], ui = im[i + k];
                double vr = re[i + k + len / 2] * cr - im[i + k + len / 2] * ci;
                double vi = re[i + k + len / 2] * ci + im[i + k + len / 2] * cr;
                double nr;
                re[i + k] = ur + vr; im[i + k] = ui + vi;
                re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi;
                nr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = nr;
            }
        }
    }
}

static double db(double p) { return p > 1e-30 ? 10.0 * log10(p) : -300.0; }   /* of a power */

typedef struct {
    double secs, peak_db, rms_db, crest_db, lufs, dcl, dcr, side_db;
    double band[NB], band_abs[NB];         /* dB of the L+R power: against the whole; absolute */
    double above[4];                       /* percent of the power above 2, 4, 8 kHz and above the study's TOP_HZ */
    double above_top_db;                   /* dB of the power above TOP_HZ against the whole */
    double c_med, c_p5, c_p95, c_tenth[10], l_tenth[10];
    double c_depth, c_rate, c_share, l_depth, l_rate, l_share;
    double corr[NB], corr3[3];             /* stereo correlation by octave band, and under 125 Hz / 125 Hz..2 kHz / over */
    double att_ms, dec_ms;                 /* -1: not measured */
    long subnormal_out, nonfinite;
    int frames;
} meas_t;

static int dcmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double pct(const double *v, int n, double q)
{
    double *c, r;
    int i;
    if (n <= 0) return NAN;
    c = malloc((size_t)n * sizeof *c);
    for (i = 0; i < n; i++) c[i] = v[i];
    qsort(c, (size_t)n, sizeof *c, dcmp);
    r = c[(int)fmin(n - 1, fmax(0, floor(q * (n - 1) + 0.5)))];
    free(c);
    return r;
}

/* the modulation of a series sampled at fr Hz: depth (half the 5..95% spread), the strongest rate in 0.02..10 Hz and
 * the share of the modulation's power within a bin of it (near 1: a periodic wobble; near 0: a walk or noise) */
static void modulation(const double *v, int n, double fr, double *depth, double *rate, double *share)
{
    int N = 1, i, k, best = -1;
    double mean = 0, *re, *im, tot = 0, bp = 0;
    *depth = n > 4 ? (pct(v, n, 0.95) - pct(v, n, 0.05)) / 2.0 : NAN;
    *rate = *share = NAN;
    if (n < 64) return;
    while (N < n) N <<= 1;
    N <<= 1;
    re = calloc((size_t)N, sizeof *re); im = calloc((size_t)N, sizeof *im);
    for (i = 0; i < n; i++) mean += v[i];
    mean /= n;
    for (i = 0; i < n; i++) re[i] = (v[i] - mean) * (0.5 - 0.5 * cos(2 * M_PI * i / (n - 1)));
    fft(re, im, N);
    for (k = 1; k < N / 2; k++) {
        double f = (double)k * fr / N, p = re[k] * re[k] + im[k] * im[k];
        if (f < 0.02 || f > 10.0) continue;
        tot += p;
        if (best < 0 || p > bp) { bp = p; best = k; }
    }
    if (best > 0 && tot > 1e-30) {
        double s = 0;
        for (k = best - 2; k <= best + 2; k++) {
            double f = (double)k * fr / N;
            if (k > 0 && k < N / 2 && f >= 0.02 && f <= 10.0) s += re[k] * re[k] + im[k] * im[k];
        }
        *rate = (double)best * fr / N;
        *share = s / tot;
    }
    free(re); free(im);
}

/* ITU-R BS.1770-4 integrated loudness: K-weighting (the shelf and the RLB high-pass, made for this rate by the
 * standard's analog prototype, as pyloudnorm does), 400 ms blocks with 75% overlap, gated at -70 LUFS and -10 LU */
static double lufs(const float *lr, int64_t n, double sr)
{
    double K, Vh, Vb, a0, b[3], a[3], b2[3] = { 1, -2, 1 }, a2[3], Q, fc;
    double *pw;
    int64_t blk = llround(0.4 * sr), hop = llround(0.1 * sr), nb, i, k;
    double z[2][4] = { { 0 } }, z2[2][4] = { { 0 } }, gate, sum;
    int c, cnt;
    float *y;
    fc = 1681.974450955533; Q = 0.7071752369554196;
    K = tan(M_PI * fc / sr); Vh = pow(10.0, 3.999843853973347 / 20.0); Vb = pow(Vh, 0.4996667741545416);
    a0 = 1.0 + K / Q + K * K;
    b[0] = (Vh + Vb * K / Q + K * K) / a0; b[1] = 2.0 * (K * K - Vh) / a0; b[2] = (Vh - Vb * K / Q + K * K) / a0;
    a[1] = 2.0 * (K * K - 1.0) / a0; a[2] = (1.0 - K / Q + K * K) / a0;
    fc = 38.13547087602444; Q = 0.5003270373238773; K = tan(M_PI * fc / sr);
    a2[1] = 2.0 * (K * K - 1.0) / (1.0 + K / Q + K * K); a2[2] = (1.0 - K / Q + K * K) / (1.0 + K / Q + K * K);
    if (n < blk) return -300.0;
    y = malloc((size_t)n * 2 * sizeof *y);
    for (c = 0; c < 2; c++)
        for (i = 0; i < n; i++) {
            double x = lr[2 * i + c], u, w;
            u = b[0] * x + b[1] * z[c][0] + b[2] * z[c][1] - a[1] * z[c][2] - a[2] * z[c][3];
            z[c][1] = z[c][0]; z[c][0] = x; z[c][3] = z[c][2]; z[c][2] = u;
            w = b2[0] * u + b2[1] * z2[c][0] + b2[2] * z2[c][1] - a2[1] * z2[c][2] - a2[2] * z2[c][3];
            z2[c][1] = z2[c][0]; z2[c][0] = u; z2[c][3] = z2[c][2]; z2[c][2] = w;
            y[2 * i + c] = (float)w;
        }
    nb = (n - blk) / hop + 1;
    pw = malloc((size_t)nb * sizeof *pw);
    for (k = 0; k < nb; k++) {
        double s = 0;
        for (i = k * hop; i < k * hop + blk; i++) s += (double)y[2 * i] * y[2 * i] + (double)y[2 * i + 1] * y[2 * i + 1];
        pw[k] = s / blk;
    }
    for (sum = 0, cnt = 0, k = 0; k < nb; k++) if (-0.691 + db(pw[k]) > -70.0) { sum += pw[k]; cnt++; }
    if (!cnt) { free(y); free(pw); return -300.0; }
    gate = -0.691 + db(sum / cnt) - 10.0;
    for (sum = 0, cnt = 0, k = 0; k < nb; k++) if (-0.691 + db(pw[k]) > -70.0 && -0.691 + db(pw[k]) > gate) { sum += pw[k]; cnt++; }
    free(y); free(pw);
    return cnt ? -0.691 + db(sum / cnt) : -300.0;
}

static double *SPEC;                      /* when set, analyze() leaves the mean power spectrum here (NFFT/2 bins) */
static void analyze(const float *lr, int64_t n, meas_t *m)
{
    double win[NFFT], *lre = malloc(NFFT * sizeof(double)), *lim = malloc(NFFT * sizeof(double));
    double *rre = malloc(NFFT * sizeof(double)), *rim = malloc(NFFT * sizeof(double));
    double bp[NB] = { 0 }, bl[NB] = { 0 }, br[NB] = { 0 }, bx[NB] = { 0 }, b3l[3] = { 0 }, b3r[3] = { 0 }, b3x[3] = { 0 };
    double tot = 0, midp = 0, ab[4] = { 0 }, side = 0, sum2 = 0, peak = 0, dl = 0, dr = 0;
    double *cs, *ls, *lsa;
    int nf = n >= NFFT ? (int)((n - NFFT) / HOP + 1) : 0, f, k, i, nc = 0;
    double topf = (double)M(_TOP_HZ);
    int64_t j;
    memset(m, 0, sizeof *m);
    m->secs = (double)n / SR1;
    for (j = 0; j < n * 2; j++) {
        double x = lr[j];
        if (!isfinite(x)) { m->nonfinite++; continue; }
        if (fpclassify(lr[j]) == FP_SUBNORMAL) m->subnormal_out++;
        if (fabs(x) > peak) peak = fabs(x);
    }
    for (j = 0; j < n; j++) {
        double l = lr[2 * j], r = lr[2 * j + 1], mid = 0.5 * (l + r);
        if (!isfinite(l) || !isfinite(r)) continue;
        sum2 += 0.5 * (l * l + r * r);
        dl += l; dr += r;
        (void)mid;
    }
    m->peak_db = 20.0 * log10(fmax(peak, 1e-15));
    m->rms_db = db(sum2 / fmax(1, (double)n));
    m->crest_db = m->peak_db - m->rms_db;
    m->dcl = dl / fmax(1, (double)n);
    m->dcr = dr / fmax(1, (double)n);
    m->lufs = lufs(lr, n, SR1);
    for (i = 0; i < NFFT; i++) win[i] = 0.5 - 0.5 * cos(2 * M_PI * i / NFFT);
    cs = malloc((size_t)(nf + 1) * sizeof *cs);
    ls = malloc((size_t)(nf + 1) * sizeof *ls);
    lsa = malloc((size_t)(nf + 1) * sizeof *lsa);
    if (SPEC) memset(SPEC, 0, NFFT / 2 * sizeof *SPEC);
    for (f = 0; f < nf; f++) {
        double num = 0, den = 0, fs = 0;
        int64_t o = (int64_t)f * HOP;
        for (i = 0; i < NFFT; i++) {
            double l = lr[2 * (o + i)], r = lr[2 * (o + i) + 1];
            if (!isfinite(l)) l = 0;
            if (!isfinite(r)) r = 0;
            fs += 0.5 * (l * l + r * r);
            lre[i] = l * win[i]; lim[i] = 0; rre[i] = r * win[i]; rim[i] = 0;
        }
        fft(lre, lim, NFFT);
        fft(rre, rim, NFFT);
        for (k = 1; k < NFFT / 2; k++) {
            double hz = (double)k * SR1 / NFFT;
                        double sr_ = 0.5 * (lre[k] - rre[k]), si = 0.5 * (lim[k] - rim[k]), mr = 0.5 * (lre[k] + rre[k]), mi = 0.5 * (lim[k] + rim[k]);
            double pl = lre[k] * lre[k] + lim[k] * lim[k], pr = rre[k] * rre[k] + rim[k] * rim[k];
            double x = lre[k] * rre[k] + lim[k] * rim[k], p = 0.5 * (pl + pr);
            int b = (int)floor(log2(hz / 31.25) + 0.5), b3 = hz < 125 ? 0 : hz < 2000 ? 1 : 2;
            tot += p; side += sr_ * sr_ + si * si; midp += mr * mr + mi * mi;
            if (SPEC) SPEC[k] += p / nf;
            num += hz * p; den += p;
            if (hz >= 2000) ab[0] += p;
            if (hz >= 4000) ab[1] += p;
            if (hz >= 8000) ab[2] += p;
            if (hz >= topf) ab[3] += p;
            if (hz >= 31.25 / M_SQRT2 && b >= 0 && b < NB) { bp[b] += p; bl[b] += pl; br[b] += pr; bx[b] += x; }
            if (hz >= 20) { b3l[b3] += pl; b3r[b3] += pr; b3x[b3] += x; }
        }
        lsa[f] = db(fs / NFFT);
        if (lsa[f] > -70.0 && den > 0) {           /* the centroid where there is something to hear */
            cs[nc] = log2(num / den);
            ls[nc] = lsa[f];
            nc++;
        }
    }
    m->frames = nc;
    for (i = 0; i < NB; i++) {
        double e = bl[i] * br[i];
        m->band[i] = db(bp[i]) - db(tot);
        m->band_abs[i] = db(bp[i] / fmax(1, nf));
        m->corr[i] = e > 1e-24 && bp[i] > tot * 1e-6 ? bx[i] / sqrt(e) : NAN;
    }
    for (i = 0; i < 3; i++) {
        double e = b3l[i] * b3r[i];
        m->corr3[i] = e > 1e-24 && (b3l[i] + b3r[i]) > 2e-6 * tot ? b3x[i] / sqrt(e) : NAN;
    }
    for (i = 0; i < 4; i++) m->above[i] = tot > 0 ? 100.0 * ab[i] / tot : NAN;
    m->above_top_db = db(ab[3]) - db(tot);
    m->side_db = db(side) - db(midp);   /* the side against the mid: -inf mono, +inf all side */
    m->c_med = nc ? exp2(pct(cs, nc, 0.5)) : NAN;
    m->c_p5 = nc ? exp2(pct(cs, nc, 0.05)) : NAN;
    m->c_p95 = nc ? exp2(pct(cs, nc, 0.95)) : NAN;
    for (i = 0; i < 10; i++) {                       /* tenths of the file: the level (a power mean) */
        int a = (int)((int64_t)nf * i / 10), b = (int)((int64_t)nf * (i + 1) / 10);
        double sl = 0;
        for (f = a; f < b; f++) sl += pow(10.0, lsa[f] / 10.0);
        m->l_tenth[i] = b > a ? db(sl / (b - a)) : NAN;
    }
    {   /* the centroid by tenth, from the frames that had sound in them */
        int ci = 0;
        for (i = 0; i < 10; i++) {
            int a = (int)((int64_t)nf * i / 10), b = (int)((int64_t)nf * (i + 1) / 10), cnt = 0;
            double sc = 0;
            for (f = a; f < b; f++)
                if (lsa[f] > -70.0) { if (ci < nc) sc += cs[ci]; ci++; cnt++; }
            m->c_tenth[i] = cnt ? exp2(sc / cnt) : NAN;
        }
    }
    {   /* modulation over time: centroid in octaves (depth in semitones), level in dB, at the frame rate */
        double fr = SR1 / HOP, d;
        modulation(cs, nc, fr, &d, &m->c_rate, &m->c_share);
        m->c_depth = d * 12.0;
        modulation(lsa, nf, fr, &m->l_depth, &m->l_rate, &m->l_share);
    }
    m->att_ms = m->dec_ms = -1;
    free(cs); free(ls); free(lsa); free(lre); free(lim); free(rre); free(rim);
}

/* attack and decay of one strike: the peaks of |L| and |R| in 1 ms frames from t0. Attack: the first frame over 10% of the peak
 * to the first over 90%. Decay: the peak to the last frame over 1% of it (-40 dB), so it is the time after which it
 * never comes back. A frame's peak lags the true envelope by up to half a period of the lowest partial: a 41 Hz
 * note's attack reads up to 12 ms long */
static void env_times(const float *lr, int64_t n, double sr, int64_t t0, double *att, double *dec)
{
    int64_t fl = llround(0.001 * sr), nfr = (n - t0) / fl, f, i, fp = 0, f10 = -1, f90 = -1, flast = -1;
    double pk = 0, *fm = malloc((size_t)(nfr + 1) * sizeof *fm);
    for (f = 0; f < nfr; f++) {
        double mx = 0;
        for (i = t0 + f * fl; i < t0 + (f + 1) * fl; i++) {
            double x = fmax(fabs(lr[2 * i]), fabs(lr[2 * i + 1]));
            if (x > mx) mx = x;
        }
        fm[f] = mx;
        if (mx > pk) { pk = mx; fp = f; }
    }
    *att = *dec = -1;
    if (pk > 1e-6) {
        for (f = 0; f < nfr; f++) {
            if (f10 < 0 && fm[f] >= 0.1 * pk) f10 = f;
            if (f90 < 0 && fm[f] >= 0.9 * pk) f90 = f;
            if (fm[f] >= 0.01 * pk) flast = f;
        }
        *att = (double)(f90 - f10);
        *dec = flast >= nfr - 1 ? -2 : (double)(flast - fp);   /* -2: still over -40 dB when the render ended */
    }
    free(fm);
}

/* 2x to 1x: a 255-tap windowed sinc (Blackman), corner 20 kHz, so the 2x render can be compared in the same bands */
static float *decimate2(const float *lr2, int64_t n2, int64_t *n1)
{
    enum { T = 255 };
    double h[T], s = 0;
    int64_t i, k;
    float *o;
    *n1 = n2 / 2;
    o = calloc((size_t)*n1 * 2, sizeof *o);
    for (k = 0; k < T; k++) {
        double x = k - (T - 1) / 2.0, fc = 20000.0 / 88200.0;
        double w = 0.42 - 0.5 * cos(2 * M_PI * k / (T - 1)) + 0.08 * cos(4 * M_PI * k / (T - 1));
        h[k] = (x == 0 ? 2 * fc : sin(2 * M_PI * fc * x) / (M_PI * x)) * w;
        s += h[k];
    }
    for (k = 0; k < T; k++) h[k] /= s;
    for (i = 0; i < *n1; i++) {
        double a = 0, b = 0;
        for (k = 0; k < T; k++) {
            int64_t j = 2 * i - k + (T - 1) / 2;
            if (j < 0 || j >= n2) continue;
            a += h[k] * lr2[2 * j];
            b += h[k] * lr2[2 * j + 1];
        }
        o[2 * i] = (float)a;
        o[2 * i + 1] = (float)b;
    }
    return o;
}

/* --------------------------------------------------------------------------------------------- the study's script */

typedef struct { char name[32]; double secs; float p[NP]; } member_t;
typedef struct {
    double sustained, sweep, dry, oversample, stability;
    int sweep_p[NP], nset;
    member_t set[16];
} script_t;

static int pindex(const char *s)
{
    int i;
    for (i = 0; i < NP; i++) if (!strcmp(PNAME[i], s)) return i;
    return -1;
}

static void script_read(const char *path, script_t *sc)
{
    FILE *f = fopen(path, "r");
    char line[512];
    int i, ln = 0;
    memset(sc, 0, sizeof *sc);
    if (!f) { fprintf(stderr, "lab: no %s\n", path); exit(2); }
    while (fgets(line, sizeof line, f)) {
        char *tok[40], *c = strchr(line, '#'), *p;
        int nt = 0;
        ln++;
        if (c) *c = 0;
        for (p = strtok(line, " \t\r\n"); p && nt < 40; p = strtok(NULL, " \t\r\n")) tok[nt++] = p;
        if (!nt) continue;
        if (!strcmp(tok[0], "context") && nt >= 2) {
            CTX.kind = !strcmp(tok[1], "pattern") ? 1 : !strcmp(tok[1], "kick") ? 2 : 0;
            if (CTX.kind && nt >= 3) CTX.bpm = atof(tok[2]);
            if (CTX.kind && nt >= 4) { strncpy(CTX.steps, tok[3], 64); CTX.nsteps = (int)strlen(CTX.steps); }
            if (CTX.kind == 2 && nt >= 5) CTX.kick_db = atof(tok[4]);
        } else if (!strcmp(tok[0], "sustained") && nt >= 2) sc->sustained = atof(tok[1]);
        else if (!strcmp(tok[0], "sweep") && nt >= 2) {
            sc->sweep = atof(tok[1]);
            for (i = 0; i < NP; i++) sc->sweep_p[i] = nt == 2;
            for (i = 2; i < nt; i++) {
                int k = pindex(tok[i]);
                if (k < 0) { fprintf(stderr, "%s:%d: no param %s\n", path, ln, tok[i]); exit(2); }
                sc->sweep_p[k] = 1;
            }
        } else if (!strcmp(tok[0], "dry") && nt >= 2) sc->dry = atof(tok[1]);
        else if (!strcmp(tok[0], "oversample") && nt >= 2) sc->oversample = atof(tok[1]);
        else if (!strcmp(tok[0], "stability") && nt >= 2) sc->stability = atof(tok[1]);
        else if (!strcmp(tok[0], "set") && nt >= 3 && sc->nset < 15) {
            member_t *m = &sc->set[sc->nset++];
            m->secs = atof(tok[1]);
            strncpy(m->name, tok[2], 31);
            for (i = 0; i < NP; i++) m->p[i] = PDEF[i];
            for (i = 3; i < nt; i++) {
                char *eq = strchr(tok[i], '=');
                int k;
                if (!eq) { fprintf(stderr, "%s:%d: %s is not param=value\n", path, ln, tok[i]); exit(2); }
                *eq = 0;
                k = pindex(tok[i]);
                if (k < 0) { fprintf(stderr, "%s:%d: no param %s\n", path, ln, tok[i]); exit(2); }
                m->p[k] = (float)atof(eq + 1);
            }
        } else { fprintf(stderr, "%s:%d: what is '%s'?\n", path, ln, tok[0]); exit(2); }
    }
    fclose(f);
}

/* ------------------------------------------------------------------------------------------------------ render */

typedef struct { char file[64], kind[16], caption[160]; meas_t m; double gain_db; int has_m; } outf_t;
static outf_t OUT[64];
static int NOUT;
static const char *ODIR;

static outf_t *out_add(const char *file, const char *kind, const char *caption)
{
    outf_t *o = &OUT[NOUT++];
    memset(o, 0, sizeof *o);
    snprintf(o->file, sizeof o->file, "%s", file);
    snprintf(o->kind, sizeof o->kind, "%s", kind);
    snprintf(o->caption, sizeof o->caption, "%s", caption);
    return o;
}
static void path_of(char *p, size_t n, const char *f) { snprintf(p, n, "%s/%s", ODIR, f); }

static const char *ctx_words(void)
{
    static char w[200];
    if (CTX.kind == 0) snprintf(w, sizeof w, "alone%s", HAS_TRIG ? ", struck once at the start" : "");
    else if (CTX.kind == 1) snprintf(w, sizeof w, "alone, struck on the pattern %s at %.0f BPM (16ths; x full, o 0.6, w 0.3)", CTX.steps, CTX.bpm);
    else snprintf(w, sizeof w, "over a dry kick (parts/p_kick.h, LOW BLOW's) at %.0f dB on every beat, %.0f BPM%s%s",
                  CTX.kick_db, CTX.bpm, CTX.nsteps ? ", the study struck on " : "", CTX.nsteps ? CTX.steps : "");
    return w;
}

/* a render in context: stem measured, the mix (the stem and the context's kick) written */
static void render_ctx(const char *file, const char *kind, const char *caption, double secs, const float *p0, int dry,
                       const evl *extra, outf_t **res, float **stem_out, int64_t *n_out)
{
    evl ev = { 0 };
    run_t r;
    char path[512];
    outf_t *o = out_add(file, kind, caption);
    int i;
    run_defaults(&r, SR1, secs, &ev);
    ctx_events(&ev, SR1, r.n, 1);
    if (extra) for (i = 0; i < extra->n; i++) ev_add(&ev, extra->e[i].t, extra->e[i].type, extra->e[i].p, extra->e[i].v);
    ev_sort(&ev);
    if (p0) for (i = 0; i < NP; i++) r.p0[i] = p0[i];
    r.dry0 = dry;
    r.kick = CTX.kind == 2;
    r.mix = malloc((size_t)r.n * 2 * sizeof(float));
    run(&r);
    analyze(r.stem, r.n, &o->m);
    o->has_m = 1;
    path_of(path, sizeof path, file);
    if (!stem_out) write_wav(path, r.mix, r.n, 1.0);
    if (res) *res = o;
    if (stem_out) { *stem_out = r.stem; *n_out = r.n; free(r.mix); }
    else { free(r.stem); free(r.mix); }
    ev_free(&ev);
}

/* a level-matched set: each member's stem at the same integrated loudness, the target lowered until the loudest peak
 * of the set sits at -1 dBFS (and never above -18 LUFS). The gains are printed: louder is not better */
static void level_match(float **stems, int64_t *ns, outf_t **o, int k)
{
    double target = -18.0;
    int i;
    char path[512];
    for (i = 0; i < k; i++) {
        double room = o[i]->m.lufs - o[i]->m.peak_db - 1.0;   /* the loudness at which its peak is -1 dBFS */
        if (o[i]->m.lufs > -200 && room < target) target = room;
    }
    for (i = 0; i < k; i++) {
        double g = o[i]->m.lufs > -200 ? target - o[i]->m.lufs : 0.0;
        o[i]->gain_db = g;
        path_of(path, sizeof path, o[i]->file);
        write_wav(path, stems[i], ns[i], pow(10.0, g / 20.0));
        free(stems[i]);
    }
}

typedef struct {
    double ns_sample, rt_pct;
    double att, dec, att_dry, dec_dry;
    int alias_ok, alias_2x;
    double alias_band[2][3], alias_excess[2], alias_bins[2], alias_top1[2], alias_top2[2];   /* [0] the defaults, [1] every param at 1 */
    int nstab;
    struct { char what[64]; double secs, peak_db, rms_first, rms_last, growth, tail_db, dcl, dcr, ns_first, ns_last; long sub_max, sub_out, nonfinite; } stab[2];
} summary_t;
static summary_t SUM;

static void cost(void)
{
    evl ev = { 0 };
    run_t r;
    int k;
    double best = 1e30;
    run_defaults(&r, SR1, 20.0, &ev);
    ctx_events(&ev, SR1, r.n, 0);
    ev_sort(&ev);
    for (k = 0; k < 5; k++) {
        run(&r);
        if (r.ns < best) best = r.ns;
    }
    SUM.ns_sample = best / (double)r.n;
    SUM.rt_pct = 100.0 * SUM.ns_sample / (1e9 / SR1);
    free(r.stem);
    ev_free(&ev);
}

static void stability(double secs, int which)
{
    evl ev = { 0 };
    run_t r;
    int i, mins;
    double stop = 0.8 * secs;
    meas_t m;
    double first = 0, last = 0;
    int64_t a, b, j;
    run_defaults(&r, SR1, secs, &ev);
    ctx_events(&ev, SR1, llround(stop * SR1), 0);            /* the excitation stops at 80%: does it come to rest? */
    ev_sort(&ev);
    if (which == 1) for (i = 0; i < NP; i++) r.p0[i] = 1.0f;
    run(&r);
    analyze(r.stem, r.n, &m);
    snprintf(SUM.stab[which].what, 64, "%s", which ? "every param at 1" : "the defaults");
    SUM.stab[which].secs = secs;
    SUM.stab[which].peak_db = m.peak_db;
    SUM.stab[which].dcl = m.dcl;
    SUM.stab[which].dcr = m.dcr;
    SUM.stab[which].nonfinite = m.nonfinite;
    SUM.stab[which].sub_out = m.subnormal_out;
    /* rms in the first excited minute after the first, against the last excited minute; the tail after the stop */
    mins = (int)(stop / 60.0);
    a = llround(SR1 * (mins >= 2 ? 60.0 : 0.0));
    b = llround(SR1 * fmin(stop, a / SR1 + 60.0));
    for (j = a; j < b; j++) first += 0.5 * ((double)r.stem[2 * j] * r.stem[2 * j] + (double)r.stem[2 * j + 1] * r.stem[2 * j + 1]);
    first /= fmax(1, (double)(b - a));
    b = llround(stop * SR1);
    a = b - llround(SR1 * fmin(60.0, stop / 2));
    for (j = a; j < b; j++) last += 0.5 * ((double)r.stem[2 * j] * r.stem[2 * j] + (double)r.stem[2 * j + 1] * r.stem[2 * j + 1]);
    last /= fmax(1, (double)(b - a));
    SUM.stab[which].rms_first = db(first);
    SUM.stab[which].rms_last = db(last);
    SUM.stab[which].growth = db(last) - db(first);
    {
        double t = 0;
        a = r.n - llround(SR1 * fmin(10.0, 0.1 * secs));
        for (j = a; j < r.n; j++) t += 0.5 * ((double)r.stem[2 * j] * r.stem[2 * j] + (double)r.stem[2 * j + 1] * r.stem[2 * j + 1]);
        SUM.stab[which].tail_db = db(t / fmax(1, (double)(r.n - a)));
    }
    SUM.stab[which].sub_max = 0;
    for (i = 0; i < r.minutes; i++) if (r.min_sub[i] > SUM.stab[which].sub_max) SUM.stab[which].sub_max = r.min_sub[i];
    SUM.stab[which].ns_first = r.minutes ? r.min_ns[0] : r.ns / r.n;
    SUM.stab[which].ns_last = r.minutes ? r.min_ns[r.minutes - 1] : r.ns / r.n;
    SUM.nstab = which + 1;
    free(r.stem);
    ev_free(&ev);
}

/* aliasing, at the defaults (w 0) and with every param at 1 (w 1, the worst case most studies have): the power above
 * TOP_HZ at 1x; with HAS_2X the same render at 88.2 kHz, decimated, its octave bands against the 1x ones */
static void alias_one(double secs, int w)
{
    static double sp1[NFFT / 2], sp2[NFFT / 2];
    evl e1 = { 0 };
    run_t r1;
    meas_t m1;
    int i;
    run_defaults(&r1, SR1, secs, &e1);
    ctx_events(&e1, SR1, r1.n, 0);
    ev_sort(&e1);
    if (w) for (i = 0; i < NP; i++) r1.p0[i] = 1.0f;
    run(&r1);
    SPEC = sp1;
    analyze(r1.stem, r1.n, &m1);
    SPEC = NULL;
    SUM.alias_top1[w] = m1.above_top_db;
    SUM.alias_bins[w] = NAN;
    SUM.alias_top2[w] = NAN;
    SUM.alias_excess[w] = NAN;
    for (i = 0; i < 3; i++) SUM.alias_band[w][i] = NAN;
#if HAS_2X
    {
        evl e2 = { 0 };
        run_t r2;
        meas_t m2;
        int64_t n1;
        float *d;
        double p1 = 0, p2 = 0;
        int any = 0;
        run_defaults(&r2, 2 * SR1, secs, &e2);
        ctx_events(&e2, 2 * SR1, r2.n, 0);
        ev_sort(&e2);
        if (w) for (i = 0; i < NP; i++) r2.p0[i] = 1.0f;
        run(&r2);
        d = decimate2(r2.stem, r2.n, &n1);
        SPEC = sp2;
        analyze(d, n1, &m2);
        SPEC = NULL;
        {   /* bin by bin: the power at 1x where it is 3 dB or more over the 2x render's (a harmonic both have cancels; a
             * component folded into a bin the 2x render leaves empty does not), against the whole */
            double ex = 0, tt = 0;
            int k;
            for (k = 1; k < NFFT / 2; k++) {
                tt += sp1[k];
                if (sp1[k] > 2.0 * sp2[k]) ex += sp1[k] - sp2[k];
            }
            SUM.alias_bins[w] = tt > 0 ? db(ex) - db(tt) : NAN;
        }
        /* 4k, 8k, 16k; a band 100 dB under the whole is float's floor, not a reading, in the sum too */
        for (i = 6; i < NB; i++) {
            int live = m1.band[i] > -100.0 || m2.band[i] > -100.0;
            if (i >= 7) SUM.alias_band[w][i - 7] = live ? m1.band_abs[i] - m2.band_abs[i] : NAN;
            if (live) { p1 += pow(10.0, m1.band_abs[i] / 10.0); p2 += pow(10.0, m2.band_abs[i] / 10.0); any = 1; }
        }
        SUM.alias_excess[w] = any ? db(p1) - db(p2) : NAN;
        SUM.alias_top2[w] = m2.above_top_db;
        SUM.alias_2x = 1;
        free(d); free(r2.stem);
        ev_free(&e2);
    }
#endif
    SUM.alias_ok = 1;
    free(r1.stem);
    ev_free(&e1);
}
static void alias(double secs) { alias_one(secs, 0); alias_one(secs, 1); }

static void env_shot(void)
{
#if HAS_TRIG
    evl ev = { 0 };
    run_t r;
    run_defaults(&r, SR1, 12.0, &ev);
    ev_add(&ev, llround(0.1 * SR1), EV_TRIG, 0, 1.0f);
    run(&r);
    env_times(r.stem, r.n, SR1, llround(0.1 * SR1), &SUM.att, &SUM.dec);
    SUM.att_dry = SUM.dec_dry = -1;
#if HAS_DRY
    r.dry0 = 1;                          /* the excitation alone: the envelope before anything reshapes it */
    run(&r);
    env_times(r.stem, r.n, SR1, llround(0.1 * SR1), &SUM.att_dry, &SUM.dec_dry);
#endif
    free(r.stem);
    ev_free(&ev);
#else
    SUM.att = SUM.dec = SUM.att_dry = SUM.dec_dry = -1;
#endif
}

static const char *bandname[NB] = { "31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k" };

static void fmt(char *b, size_t n, double v, const char *f)
{
    if (!isfinite(v)) snprintf(b, n, "-");
    else snprintf(b, n, f, v);
}

static void write_tsv(void)
{
    char path[512];
    FILE *f;
    int i, k;
    path_of(path, sizeof path, "measure.tsv");
    f = fopen(path, "w");
    fprintf(f, "file\tkind\tsecs\tgain_db\tpeak_db\trms_db\tcrest_db\tlufs\tdc_l\tdc_r\tside_db");
    for (k = 0; k < NB; k++) fprintf(f, "\tb%s", bandname[k]);
    fprintf(f, "\tpct_2k\tpct_4k\tpct_8k\tabove_top_db\tcent_med\tcent_p5\tcent_p95\tcent_tenths\tlevel_tenths"
               "\tcent_depth_st\tcent_rate_hz\tcent_share\tlev_depth_db\tlev_rate_hz\tlev_share");
    for (k = 0; k < NB; k++) fprintf(f, "\tcorr%s", bandname[k]);
    fprintf(f, "\tcorr_lo\tcorr_mid\tcorr_hi\tsubnormal_out\tnonfinite\n");
    for (i = 0; i < NOUT; i++) {
        const meas_t *m = &OUT[i].m;
        if (!OUT[i].has_m) continue;
        fprintf(f, "%s\t%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2e\t%.2e\t%.2f", OUT[i].file, OUT[i].kind, m->secs,
                OUT[i].gain_db, m->peak_db, m->rms_db, m->crest_db, m->lufs, m->dcl, m->dcr, m->side_db);
        for (k = 0; k < NB; k++) fprintf(f, "\t%.1f", m->band[k]);
        fprintf(f, "\t%.3f\t%.3f\t%.3f\t%.1f\t%.0f\t%.0f\t%.0f\t", m->above[0], m->above[1], m->above[2], m->above_top_db,
                m->c_med, m->c_p5, m->c_p95);
        for (k = 0; k < 10; k++) fprintf(f, "%s%.0f", k ? "," : "", m->c_tenth[k]);
        fprintf(f, "\t");
        for (k = 0; k < 10; k++) fprintf(f, "%s%.1f", k ? "," : "", m->l_tenth[k]);
        fprintf(f, "\t%.2f\t%.3f\t%.2f\t%.2f\t%.3f\t%.2f", m->c_depth, m->c_rate, m->c_share, m->l_depth, m->l_rate, m->l_share);
        for (k = 0; k < NB; k++) fprintf(f, "\t%.2f", m->corr[k]);
        fprintf(f, "\t%.2f\t%.2f\t%.2f\t%ld\t%ld\n", m->corr3[0], m->corr3[1], m->corr3[2], m->subnormal_out, m->nonfinite);
    }
    fclose(f);
}

static void html_esc(FILE *f, const char *s)
{
    for (; *s; s++)
        if (*s == '<') fputs("&lt;", f);
        else if (*s == '>') fputs("&gt;", f);
        else if (*s == '&') fputs("&amp;", f);
        else fputc(*s, f);
}

static void ms_words(char *b, size_t n, double v, double cap)
{
    if (v == -2) snprintf(b, n, "over %.0f s", cap);
    else if (v < 0) snprintf(b, n, "n/a");
    else snprintf(b, n, "%.0f ms", v);
}

static void write_report(double stab)
{
    char path[512], a[32], d[32], x[64];
    FILE *f, *h;
    int i, k;
    path_of(path, sizeof path, "report.txt");
    f = fopen(path, "w");
    path_of(path, sizeof path, "section.html");
    h = fopen(path, "w");
    ms_words(a, sizeof a, SUM.att, 12);
    ms_words(d, sizeof d, SUM.dec, 12);

    fprintf(f, "STUDY %s - measured by studies/lab.c. Nobody here has heard it; passing numbers are not a verdict.\n", M(_TITLE));
    fprintf(f, "what: %s\nhow:  %s\ncontext: %s\nparams (defaults):", M(_WHAT), M(_HOW), ctx_words());
    for (i = 0; i < NP; i++) fprintf(f, " %s=%.2f", PNAME[i], PDEF[i]);
    fprintf(f, "\n\none strike, alone, at the defaults (1 ms frames of the peak of |L|,|R|): attack 10->90%% %s, decay peak->-40 dB %s\n", a, d);
    if (SUM.att_dry >= 0 || SUM.dec_dry != -1) {
        char a2[32], d2[32];
        ms_words(a2, sizeof a2, SUM.att_dry, 12);
        ms_words(d2, sizeof d2, SUM.dec_dry, 12);
        fprintf(f, "the same strike dry (the excitation before its processing): attack %s, decay %s\n", a2, d2);
    }
    fprintf(f, "cost on this host: %.1f ns a stereo sample at 44.1 kHz (time inside the study's render calls, the best of 5 x 20 s"
               " at block 256, in its context), %.2f%% of real time\n", SUM.ns_sample, SUM.rt_pct);
    fprintf(f, "multiply-adds a sample, counted by hand (not measured): %d (%s). The FM-1's cost is unmeasured.\n", M(_OPS), M(_OPS_HOW));
    for (i = 0; SUM.alias_ok && i < 2; i++) {
        char ab[3][16], ex[16], bx[16];
        for (k = 0; k < 3; k++) fmt(ab[k], sizeof ab[k], SUM.alias_band[i][k], "%+.1f");
        fmt(ex, sizeof ex, SUM.alias_excess[i], "%+.1f");
        if (SUM.alias_bins[i] < -150.0) snprintf(bx, sizeof bx, "under -150"); else fmt(bx, sizeof bx, SUM.alias_bins[i], "%.1f");
        fprintf(f, "aliasing, %s: power above %.0f Hz (the band the design leaves empty) %.1f dB of the whole", i ? "every param at 1" : "the defaults",
                (double)M(_TOP_HZ), SUM.alias_top1[i]);
        if (SUM.alias_2x)
            fprintf(f, "; against the same at 88.2 kHz (decimated by a 255-tap Blackman sinc at 20 kHz): FOLDED %s dB of the whole"
                       " (1x power in bins 3 dB+ over 2x); bands 1x over 2x 4k %s, 8k %s, 16k %s, 2k..16k %s dB (- under -100 dB of the whole:"
                       " float's floor)", bx, ab[0], ab[1], ab[2], ex);
        else
            fprintf(f, " (no 2x render: the study runs at 44.1 kHz only)");
        fprintf(f, "\n");
    }
    for (i = 0; i < SUM.nstab; i++)
        fprintf(f, "stability, %s, %.0f s (struck for the first 80%%, then left): peak %.1f dBFS, rms %.1f -> %.1f dB (growth %+.2f dB),"
                   " last 10 s %.1f dB, DC %.1e / %.1e, nonfinite %ld, subnormal outputs %ld, subnormals in the pool at most %ld,"
                   " ns a sample first minute %.1f, last %.1f\n",
                SUM.stab[i].what, SUM.stab[i].secs, SUM.stab[i].peak_db, SUM.stab[i].rms_first, SUM.stab[i].rms_last, SUM.stab[i].growth,
                SUM.stab[i].tail_db, SUM.stab[i].dcl, SUM.stab[i].dcr, SUM.stab[i].nonfinite, SUM.stab[i].sub_out, SUM.stab[i].sub_max,
                SUM.stab[i].ns_first, SUM.stab[i].ns_last);
    fprintf(f, "\nper file (the study's own output, the stem: a context's kick is in the WAV, not in these numbers)\n");
    fprintf(f, "%-22s %6s %6s %6s %6s %6s | %5s %5s %5s | %6s %6s %6s | %5s %5s %4s | %5s %5s %4s | %5s %5s %5s\n",
            "file", "gain", "peak", "rms", "crest", "LUFS", ">2k%", ">4k%", ">8k%", "cent", "c5%", "c95%",
            "cdep", "crate", "csh", "ldep", "lrate", "lsh", "c<125", "c-2k", "c>2k");
    for (i = 0; i < NOUT; i++) {
        const meas_t *m = &OUT[i].m;
        char c[3][16];
        if (!OUT[i].has_m) continue;
        for (k = 0; k < 3; k++) fmt(c[k], 16, m->corr3[k], "%.2f");
        fprintf(f, "%-22s %+6.1f %6.1f %6.1f %6.1f %6.1f | %5.2f %5.2f %5.2f | %6.0f %6.0f %6.0f | %5.2f %5.2f %4.2f | %5.2f %5.2f %4.2f | %5s %5s %5s\n",
                OUT[i].file, OUT[i].gain_db, m->peak_db, m->rms_db, m->crest_db, m->lufs, m->above[0], m->above[1], m->above[2],
                m->c_med, m->c_p5, m->c_p95, m->c_depth, m->c_rate, m->c_share, m->l_depth, m->l_rate, m->l_share, c[0], c[1], c[2]);
    }
    fprintf(f, "\noctave bands, dB of the whole (L and R power)\n%-22s", "file");
    for (k = 0; k < NB; k++) fprintf(f, " %6s", bandname[k]);
    fprintf(f, "\n");
    for (i = 0; i < NOUT; i++) {
        if (!OUT[i].has_m) continue;
        fprintf(f, "%-22s", OUT[i].file);
        for (k = 0; k < NB; k++) fprintf(f, " %6.1f", OUT[i].m.band[k]);
        fprintf(f, "\n");
    }
    fprintf(f, "\ncentroid (Hz) by tenth of the file / level (dB) by tenth\n");
    for (i = 0; i < NOUT; i++) {
        if (!OUT[i].has_m) continue;
        fprintf(f, "%-22s", OUT[i].file);
        for (k = 0; k < 10; k++) { fmt(x, sizeof x, OUT[i].m.c_tenth[k], "%.0f"); fprintf(f, " %5s", x); }
        fprintf(f, "  /");
        for (k = 0; k < 10; k++) { fmt(x, sizeof x, OUT[i].m.l_tenth[k], "%.0f"); fprintf(f, " %4s", x); }
        fprintf(f, "\n");
    }
    fprintf(f, "\nstereo correlation by octave band (- where the band is empty)\n%-22s", "file");
    for (k = 0; k < NB; k++) fprintf(f, " %5s", bandname[k]);
    fprintf(f, "\n");
    for (i = 0; i < NOUT; i++) {
        if (!OUT[i].has_m) continue;
        fprintf(f, "%-22s", OUT[i].file);
        for (k = 0; k < NB; k++) { fmt(x, sizeof x, OUT[i].m.corr[k], "%.2f"); fprintf(f, " %5s", x); }
        fprintf(f, "\n");
    }
    fprintf(f, "\nHOW IT IS MEASURED\n"
"level: sample peak, rms of (L^2+R^2)/2, crest = peak - rms. LUFS: ITU-R BS.1770-4 integrated loudness (K-weighted,\n"
"  400 ms blocks with 75%% overlap, gated at -70 LUFS and -10 LU). Level-matched files (gain column) are scaled to one\n"
"  loudness: -18 LUFS, or lower until the set's highest peak sits at -1 dBFS.\n"
"spectrum: 4096-point Hann frames, hop 2048, of the power (|L|^2+|R|^2)/2 (so side-only sound counts). Octave bands 31 Hz..16 kHz, shares above 2/4/8 kHz in\n"
"  %% of the power, the centroid per frame (frames under -70 dBFS skipped), its median and 5/95%% points.\n"
"modulation: the centroid (in octaves) and the level (dB) frame by frame (21.5 a second): depth is half the 5..95%%\n"
"  spread (centroid in semitones), rate the strongest component 0.02..10 Hz, share the power within two bins of it of\n"
"  all in 0.02..10 Hz (near 1: a periodic wobble; low: a walk; a pattern shows its own rate here).\n"
"correlation: per band, Re(sum L conj R) / sqrt(sum |L|^2 sum |R|^2) over the frames: 1 mono, 0 unrelated, -1 opposed.\n"
"attack/decay: one strike alone at the defaults; peaks of |L|,|R| in 1 ms frames; attack the first frame over 10%% of the\n"
"  peak to the first over 90%%; decay the peak to the last frame over -40 dB. Resolution: half a period of the lowest partial.\n"
"aliasing: the defaults and every param at 1; the power above the study's TOP_HZ; with a 2x study the same render at\n"
"  88.2 kHz, decimated: FOLDED is the 1x render's power in the bins (10.8 Hz wide, averaged over the file) where it is\n"
"  3 dB or more over the 2x render's, against its whole: what folded into places the clean render leaves empty (or a\n"
"  design that changes with the rate: read with care). Bands are compared too. Spectral, so noise studies compare.\n"
"cost: host time inside the study's render only; the FM-1 is a different CPU and its cost is unmeasured.\n");
    fclose(f);

    /* the page's section */
    fprintf(h, "<section id='%s'><h2>%s</h2>\n<p>", NAME, M(_TITLE));
    html_esc(h, M(_WHAT));
    fprintf(h, "<br><small>");
    html_esc(h, M(_HOW));
    fprintf(h, "</small></p>\n<p><small>context: ");
    html_esc(h, ctx_words());
    fprintf(h, ". params:");
    for (i = 0; i < NP; i++) fprintf(h, " <b>%s</b> %.2f (%s)%s", PNAME[i], PDEF[i], M(_PDOES)[i], i < NP - 1 ? "," : "");
    fprintf(h, "</small></p>\n");
    fprintf(h, "<table class=sum><tr><td>attack 10-90%%</td><td>%s</td><td>decay to -40 dB</td><td>%s</td></tr>\n", a, d);
    fprintf(h, "<tr><td>host cost</td><td>%.1f ns/sample (%.2f%% RT)</td><td>multiply-adds</td><td>%d by hand</td></tr>\n",
            SUM.ns_sample, SUM.rt_pct, M(_OPS));
    for (i = 0; SUM.alias_ok && i < 2; i++) {
        char bx[16];
        if (SUM.alias_bins[i] < -150.0) snprintf(bx, sizeof bx, "under -150"); else fmt(bx, sizeof bx, SUM.alias_bins[i], "%.1f");
        if (SUM.alias_2x)
            fprintf(h, "<tr><td>aliasing, %s</td><td>folded %s dB of the whole (1x against 2x)</td>", i ? "params at 1" : "defaults", bx);
        else
            fprintf(h, "<tr><td>aliasing, %s</td><td>44.1 kHz only: no 2x render</td>", i ? "params at 1" : "defaults");
        fprintf(h, "<td>power above %.0f Hz</td><td>%.0f dB of the whole</td></tr>\n", (double)M(_TOP_HZ), SUM.alias_top1[i]);
    }
    for (i = 0; i < SUM.nstab; i++)
        fprintf(h, "<tr><td>%.0f s, %s</td><td>peak %.1f dB, growth %+.2f dB, tail %.0f dB</td><td>NaN / subnormal</td><td>%ld / %ld</td></tr>\n",
                SUM.stab[i].secs, SUM.stab[i].what, SUM.stab[i].peak_db, SUM.stab[i].growth, SUM.stab[i].tail_db,
                SUM.stab[i].nonfinite, SUM.stab[i].sub_max + SUM.stab[i].sub_out);
    fprintf(h, "</table>\n");
    {
        const char *last = "";
        for (i = 0; i < NOUT; i++) {
            if (strcmp(OUT[i].kind, last)) {
                const char *t = !strcmp(OUT[i].kind, "sustained") ? "Sustained"
                              : !strcmp(OUT[i].kind, "sweep") ? "Sweeps, each param 0 to 1, the rest at their defaults"
                              : !strcmp(OUT[i].kind, "dry") ? "Dry vs processed, level-matched"
                              : "Level-matched set";
                fprintf(h, "<h3>%s</h3>\n", t);
                last = OUT[i].kind;
            }
            fprintf(h, "<div class=pl><span>");
            html_esc(h, OUT[i].caption);
            if (OUT[i].gain_db != 0) fprintf(h, " <small>(gain %+.1f dB)</small>", OUT[i].gain_db);
            fprintf(h, "</span><audio controls preload=none src='%s/%.*s.mp3'></audio></div>\n", NAME, (int)strlen(OUT[i].file) - 4, OUT[i].file);
            if (!strcmp(OUT[i].kind, "sustained")) fprintf(h, "<img loading=lazy src='%s/sustained.png' alt='spectrogram'>\n", NAME);
        }
    }
    fprintf(h, "<table class=m><tr><th>file</th><th>LUFS</th><th>crest</th><th>centroid</th><th>&gt;2k %%</th><th>&gt;4k %%</th>"
               "<th>&gt;8k %%</th><th>level mod</th><th>centroid mod</th><th>corr lo/mid/hi</th></tr>\n");
    for (i = 0; i < NOUT; i++) {
        const meas_t *m = &OUT[i].m;
        char c[3][16], r1[16], r2[16];
        for (k = 0; k < 3; k++) fmt(c[k], 16, m->corr3[k], "%.2f");
        fmt(r1, 16, m->l_rate, "%.2f");
        fmt(r2, 16, m->c_rate, "%.2f");
        fprintf(h, "<tr><td>%s</td><td>%.1f</td><td>%.1f</td><td>%.0f Hz</td><td>%.2f</td><td>%.2f</td><td>%.2f</td>"
                   "<td>%.1f dB @%s Hz</td><td>%.1f st @%s Hz</td><td>%s / %s / %s</td></tr>\n",
                OUT[i].file, m->lufs, m->crest_db, m->c_med, m->above[0], m->above[1], m->above[2], m->l_depth, r1,
                m->c_depth, r2, c[0], c[1], c[2]);
    }
    fprintf(h, "</table>\n<p><small><a href='%s/report.txt'>the whole report</a> (bands, centroid over time, correlation by band, the method)."
               " LUFS and the rest are the study's own output; the files with a kick have it mixed in. Nobody here has heard these.</small></p></section>\n", NAME);
    fclose(h);
    (void)stab;
}

static int cmd_render(const char *dir, double stab_over, int do_cost)
{
    script_t sc;
    char path[512];
    int i;
    ODIR = dir;
    snprintf(path, sizeof path, "studies/%s/study.txt", NAME);
    script_read(path, &sc);
    if (stab_over >= 0) sc.stability = stab_over;
    if (sc.sustained > 0) render_ctx("sustained.wav", "sustained", "60 s at the defaults, in context", sc.sustained, NULL, 0, NULL, NULL, NULL, NULL);
    if (sc.sweep > 0)
        for (i = 0; i < NP; i++) {
            evl ex = { 0 };
            char file[64], cap[160];
            int64_t k, n = llround(sc.sweep * SR1), st = llround(0.01 * SR1);
            if (!sc.sweep_p[i]) continue;
            for (k = 0; k * st < n; k++) ev_add(&ex, k * st, EV_SET, i, (float)((double)(k * st) / (double)n));
            snprintf(file, sizeof file, "sweep-%s.wav", PNAME[i]);
            snprintf(cap, sizeof cap, "%s 0 -> 1 over %.0f s (%s)", PNAME[i], sc.sweep, M(_PDOES)[i]);
            render_ctx(file, "sweep", cap, sc.sweep, NULL, 0, &ex, NULL, NULL, NULL);
            ev_free(&ex);
        }
#if HAS_DRY
    if (sc.dry > 0) {
        float *st[2];
        int64_t ns[2];
        outf_t *o[2];
        render_ctx("dry.wav", "dry", "dry: the excitation before its processing", sc.dry, NULL, 1, NULL, &o[0], &st[0], &ns[0]);
        render_ctx("processed.wav", "dry", "processed: the study as built", sc.dry, NULL, 0, NULL, &o[1], &st[1], &ns[1]);
        level_match(st, ns, o, 2);
    }
#endif
    if (sc.nset > 0) {
        float *st[17];
        int64_t ns[17];
        outf_t *o[17];
        char file[64], cap[200];
        int k, nn = 0;
        render_ctx("set-default.wav", "set", "as built (the defaults)", sc.set[0].secs, NULL, 0, NULL, &o[nn], &st[nn], &ns[nn]);
        nn++;
        for (i = 0; i < sc.nset; i++) {
            int l = 0;
            l += snprintf(cap + l, sizeof cap - l, "%s:", sc.set[i].name);
            for (k = 0; k < NP; k++) if (sc.set[i].p[k] != PDEF[k]) l += snprintf(cap + l, sizeof cap - (size_t)l, " %s=%.2f", PNAME[k], sc.set[i].p[k]);
            snprintf(file, sizeof file, "set-%s.wav", sc.set[i].name);
            render_ctx(file, "set", cap, sc.set[i].secs, sc.set[i].p, 0, NULL, &o[nn], &st[nn], &ns[nn]);
            nn++;
        }
        level_match(st, ns, o, nn);
    }
    env_shot();
    if (sc.oversample > 0) alias(sc.oversample);
    if (do_cost) cost();
    if (sc.stability > 0) { stability(sc.stability, 0); stability(sc.stability, 1); }
    write_tsv();
    write_report(sc.stability);
    snprintf(path, sizeof path, "%s/report.txt", dir);
    {
        FILE *f = fopen(path, "r");
        char b[1024];
        while (f && fgets(b, sizeof b, f)) { if (!strncmp(b, "per file", 8)) break; fputs(b, stdout); }
        if (f) fclose(f);
    }
    printf("wrote %s/ (%d files, report.txt, measure.tsv, section.html)\n", dir, NOUT);
    return 0;
}

/* ------------------------------------------------------------------------------------------------------- check */

static int cmd_check(int quick)
{
    double secs = quick ? 10.0 : 60.0;
    int blocks[4] = { 1, 64, 256, 0 }, i, k, fail = 0;
    uint64_t h0 = 0;
    evl ev = { 0 };
    run_t r;
    uint32_t z = 12345;
    char path[512];
    script_t sc;
    snprintf(path, sizeof path, "studies/%s/study.txt", NAME);
    script_read(path, &sc);
    /* the script: the context's strikes, every param jumping every 0.37 s, the dry stage flipping every 5.3 s */
    run_defaults(&r, SR1, secs, &ev);
    ctx_events(&ev, SR1, r.n, 0);
    for (k = 0; (double)k * 0.37 < secs; k++) {
        z = z * 1664525u + 1013904223u;
        ev_add(&ev, llround(k * 0.37 * SR1) + (z >> 28), EV_SET, k % NP, (float)((z >> 8) & 1023) / 1023.0f);
    }
#if HAS_DRY
    for (k = 1; (double)k * 5.3 < secs; k++) ev_add(&ev, llround(k * 5.3 * SR1), EV_DRY, 0, (float)(k & 1));
#endif
    ev_sort(&ev);
    for (i = 0; i < 5; i++) {
        meas_t m;
        r.block = i < 4 ? blocks[i] : 256;
        r.junk = i == 4;
        run(&r);
        analyze(r.stem, r.n, &m);
        if (i == 0) h0 = r.hash;
        printf("determinism %-16s hash %016llx peak %6.1f dBFS nonfinite %ld %s\n",
               i == 4 ? "junk-filled init" : i == 3 ? "random blocks" : (snprintf(path, sizeof path, "block %d", blocks[i]), path),
               (unsigned long long)r.hash, m.peak_db, m.nonfinite, r.hash == h0 ? "ok" : i == 4 ? "DIFFERENT from block 256 zeroed: an unset field? FAILED" : "DIFFERENT: FAILED");
        if (r.hash != h0) fail = 1;
        if (m.nonfinite || m.peak_db >= 0.0) { printf("  nonfinite or peak at full scale: FAILED\n"); fail = 1; }
    }
    free(r.stem);
    ev_free(&ev);
    /* the ends: everything at 0, at 1, and each param alone at 0 and 1, the rest at the defaults; and the 2x rate */
    for (i = -2; i < 2 * NP + HAS_2X; i++) {
        meas_t m;
        double sr = i == 2 * NP ? 2 * SR1 : SR1;
        char what[64];
        evl e2 = { 0 };
        run_defaults(&r, sr, quick ? 5.0 : 20.0, &e2);
        ctx_events(&e2, sr, r.n, 0);
        ev_sort(&e2);
        if (i == -2) { for (k = 0; k < NP; k++) r.p0[k] = 0.0f; snprintf(what, sizeof what, "every param at 0"); }
        else if (i == -1) { for (k = 0; k < NP; k++) r.p0[k] = 1.0f; snprintf(what, sizeof what, "every param at 1"); }
        else if (i < 2 * NP) { r.p0[i / 2] = (float)(i & 1); snprintf(what, sizeof what, "%s at %d", PNAME[i / 2], i & 1); }
        else snprintf(what, sizeof what, "the defaults at 88.2 kHz");
        run(&r);
        analyze(r.stem, r.n, &m);
        if (m.nonfinite || m.peak_db >= 0.0) fail = 1;
        printf("%-30s peak %6.1f dBFS rms %6.1f nonfinite %ld %s\n", what, m.peak_db, m.rms_db, m.nonfinite,
               m.nonfinite || m.peak_db >= 0.0 ? "FAILED" : "ok");
        free(r.stem);
        ev_free(&e2);
    }
    printf("%s\n", fail ? "study-check FAILED" : "every check passed (measurements only: nobody has heard it)");
    return fail;
}

/* ---------------------------------------------------------------------------------------------------- selftest */

static int near(const char *what, double got, double want, double tol)
{
    int ok = fabs(got - want) <= tol;
    printf("  %-48s %10.3f  want %10.3f +- %-7.3f %s\n", what, got, want, tol, ok ? "ok" : "MISREAD");
    return ok ? 0 : 1;
}

static int cmd_selftest(void)
{
    int64_t n = llround(20.0 * SR1), i;
    float *x = malloc((size_t)n * 2 * sizeof *x);
    meas_t m;
    double att, dec;
    int bad = 0;
    printf("the instrument on signals with known answers\n");
    for (i = 0; i < n; i++) { float v = (float)(0.5 * sin(2 * M_PI * 1000.0 * i / SR1)); x[2 * i] = v; x[2 * i + 1] = v; }
    analyze(x, n, &m);
    bad += near("1 kHz sine at -6 dBFS: rms dB", m.rms_db, -9.03, 0.05);
    bad += near("  crest dB", m.crest_db, 3.01, 0.05);
    bad += near("  LUFS (BS.1770: about -6.0 for both channels)", m.lufs, -6.0, 0.25);
    bad += near("  centroid Hz", m.c_med, 1000.0, 2.0);
    bad += near("  correlation 125..2k", m.corr3[1], 1.0, 0.001);
    bad += near("  share above 2 kHz %", m.above[0], 0.0, 0.01);
    for (i = 0; i < n; i++) { float v = (float)(0.3 * sin(2 * M_PI * 82.41 * i / SR1)); x[2 * i] = v; x[2 * i + 1] = -v; }
    analyze(x, n, &m);
    bad += near("82.4 Hz sine, R inverted: centroid Hz", m.c_med, 82.41, 1.0);
    bad += near("  correlation under 125 Hz", m.corr3[0], -1.0, 0.001);
    {   /* white noise: half its power above 11 kHz, so 100 (1 - 2000/22050) percent above 2 kHz; uncorrelated */
        uint32_t z1 = 1, z2 = 77;
        for (i = 0; i < n; i++) { x[2 * i] = 0.3f * p_noise(&z1); x[2 * i + 1] = 0.3f * p_noise(&z2); }
        analyze(x, n, &m);
        bad += near("white noise, L and R apart: share above 2 kHz %", m.above[0], 100.0 * (1.0 - 2000.0 / 22050.0), 0.5);
        bad += near("  share above 8 kHz %", m.above[2], 100.0 * (1.0 - 8000.0 / 22050.0), 0.5);
        bad += near("  correlation over 2 kHz", m.corr3[2], 0.0, 0.02);
    }
    {   /* a 1 Hz sine on the level of a 1 kHz tone: level modulation at 1 Hz, periodic */
        for (i = 0; i < n; i++) {
            double g = pow(10.0, (6.0 * sin(2 * M_PI * 1.0 * i / SR1) - 12.0) / 20.0);
            float v = (float)(g * sin(2 * M_PI * 1000.0 * i / SR1));
            x[2 * i] = v; x[2 * i + 1] = v;
        }
        analyze(x, n, &m);
        bad += near("1 kHz tone, level +-6 dB at 1 Hz: depth dB", m.l_depth, 6.0 * 0.95, 0.6);
        bad += near("  rate Hz", m.l_rate, 1.0, 0.05);
        bad += near("  share (periodic: near 1)", m.l_share, 0.95, 0.1);
    }
    {   /* a strike: linear rise over 40 ms, then e^(-t/0.1): 10->90% of a linear rise is 0.8 of it; -40 dB at 4.605 tau */
        int64_t t0 = llround(0.1 * SR1), ra = llround(0.04 * SR1);
        for (i = 0; i < n; i++) {
            double e = i < t0 ? 0 : i < t0 + ra ? (double)(i - t0) / ra : exp(-(double)(i - t0 - ra) / (0.1 * SR1));
            float v = (float)(0.5 * e * sin(2 * M_PI * 440.0 * i / SR1));
            x[2 * i] = v; x[2 * i + 1] = v;
        }
        env_times(x, n, SR1, t0, &att, &dec);
        bad += near("440 Hz, 40 ms linear rise: attack ms", att, 32.0, 2.0);
        bad += near("  then tau 100 ms: decay to -40 dB ms", dec, 460.5, 3.0);
    }
    {   /* decimation: a 1 kHz tone at 88.2 kHz comes down at its level; a 30 kHz tone (aliasing at 1x) is gone */
        int64_t n2 = llround(4.0 * 2 * SR1), n1;
        float *y = malloc((size_t)n2 * 2 * sizeof *y), *d;
        for (i = 0; i < n2; i++) { float v = (float)(0.5 * sin(2 * M_PI * 1000.0 * i / (2 * SR1))); y[2 * i] = y[2 * i + 1] = v; }
        d = decimate2(y, n2, &n1);
        analyze(d + 2 * 1000, n1 - 2000, &m);
        bad += near("2x decimation: 1 kHz at -6 dBFS, rms dB", m.rms_db, -9.03, 0.05);
        free(d);
        for (i = 0; i < n2; i++) { float v = (float)(0.5 * sin(2 * M_PI * 30000.0 * i / (2 * SR1))); y[2 * i] = y[2 * i + 1] = v; }
        d = decimate2(y, n2, &n1);
        analyze(d + 2 * 1000, n1 - 2000, &m);
        bad += near("  30 kHz at -6 dBFS removed: rms under -80 dB (0 = ok)", m.rms_db < -80 ? 0 : m.rms_db, 0, 0);
        free(d); free(y);
    }
    free(x);
    printf("%s\n", bad ? "selftest FAILED: the instrument misreads" : "the instrument reads every known answer");
    return bad ? 1 : 0;
}

int main(int argc, char **argv)
{
    double stab = -1;
    int quick = 0, do_cost = 1, i;
    for (i = 2; i < argc; i++) {
        if (!strncmp(argv[i], "stab=", 5)) stab = atof(argv[i] + 5);
        else if (!strncmp(argv[i], "quick=", 6)) quick = atoi(argv[i] + 6);
        else if (!strncmp(argv[i], "cost=", 5)) do_cost = atoi(argv[i] + 5);
    }
    if (argc >= 3 && !strcmp(argv[1], "render")) return cmd_render(argv[2], stab, do_cost);
    if (argc >= 2 && !strcmp(argv[1], "check")) return cmd_check(quick);
    if (argc >= 2 && !strcmp(argv[1], "selftest")) return cmd_selftest();
    fprintf(stderr, "usage: lab render OUTDIR [stab=SECS] [cost=0] | lab check [quick=1] | lab selftest\n");
    return 2;
}
