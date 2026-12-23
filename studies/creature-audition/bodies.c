/* Other bodies for the same performance: reads CHITIN's clicks (perf.c), plays each with FETCH's creature or a
 * Felucca engine (MIT, Leo Kuroshita / Huegelton Instruments), then puts every one behind CHITIN's own wall
 * (its low-pass, smear, high-pass and the recoil from the kick). bodies WHICH events.txt NSAMPLES LEN16 out.f32 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "p_chitin.h"
#include "techno-firmware-fetch-core.h"
#define NVOICE 8
#define NPART 4
#include "fe_tables.h"
#include "felucca_engine.h"
enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_COUNT };
typedef struct track { int16_t p[P_COUNT]; voice_t v[NVOICE]; } track_t;
static track_t trk[NPART];
#include "dsp.c"
#include "eng_noise.c"
#include "eng_phase.c"

typedef struct { uint32_t t; int limb, j; float hz, amp; int fig, acc, end; float gl, gr; int step; } ev;
static ev E[8192]; static int NE; static uint32_t N, L16;
static float *A, *B;                         /* left, right */
static double fe_ns; static double fe_smp; static int live_max; static short *live;

static float st(float hz) { return 69.0f + 12.0f * log2f(hz / 440.0f); }
static float fold_to(float hz, float lo, float hi) { while (hz >= hi) hz *= 0.5f; while (hz < lo) hz *= 2.0f; return hz; }
static uint32_t rs = 12345; static float rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (float)(rs >> 8) / 16777216.0f; }
static uint32_t nextkick(uint32_t t) { return (t / (4 * L16) + 1) * 4 * L16; }

/* one Felucca voice from sample t0 for len samples. e[]: the engine's eight parameters; each block fn sets its semitone,
 * amplitude 0..1 and may move e[] */
typedef void (*shape)(void *u, float s, float *semi, float *amp, int16_t *e);
static void fe_voice(const engine_t *en, uint32_t t0, uint32_t len, const int16_t *e, shape fn, void *u, float g, float gl, float gr, uint32_t seed)
{
    static int which; track_t *t = &trk[which++ & 3]; voice_t *v = &t->v[0]; int32_t out[CTL], prev = 0; uint32_t b, i; int k;
    memset(t, 0, sizeof *t);
    for (k = 0; k < 8; k++) t->p[P_E0 + k] = e[k];
    v->fine = (int32_t)(seed & 15u); v->active = v->gate = 1; v->stage = 1;
    for (b = 0; b * CTL < len; b++) {
        vmod_t m; float semi = 60, amp = 0; int16_t ee[8]; clock_t c0; int32_t p16; uint32_t base;
        for (k = 0; k < 8; k++) ee[k] = t->p[P_E0 + k];
        fn(u, (float)(b * CTL) / FS, &semi, &amp, ee);
        for (k = 0; k < 8; k++) t->p[P_E0 + k] = ee[k];
        p16 = clamp((int32_t)(semi * 16.0f), 0, 2047);
        if (!b) { v->note = (uint8_t)(p16 / 16); en->note_on(t, v); if (en == &ENG_NOISE) v->s[2] = (int32_t)(seed * 2654435769u | 1u); }
        base = pitch_inc((uint32_t)p16);
        base = (uint32_t)((double)base * pow(2, (semi * 16.0 - p16) / 192.0));   /* the glide between its 1/16ths */
        memset(&m, 0, sizeof m); m.pitch16 = p16; m.inc = base; m.amp0 = prev; m.amp1 = clamp((int32_t)(amp * 32767), 0, 32767);
        m.envq15 = m.amp1; m.shape = 64 << 8; prev = m.amp1;
        memset(out, 0, sizeof out); c0 = clock(); en->render(t, v, out, CTL, &m); fe_ns += (double)(clock() - c0); fe_smp += CTL;
        for (i = 0; i < CTL && t0 + b * CTL + i < N; i++) {
            float y = g * (float)out[i] / 32768.0f; uint32_t s = t0 + b * CTL + i;
            A[s] += gl * y; B[s] += gr * y; if (++live[s] > live_max) live_max = live[s];
        }
    }
}

/* ---- NOISE, DUST: a leg is a pinch of impulses through a narrow ring */
typedef struct { float semi, amp, tau; } leg;
static void leg_fn(void *u, float s, float *semi, float *amp, int16_t *e) {
    leg *l = u; *semi = l->semi - 5.0f * (1 - expf(-s / 0.012f)); *amp = l->amp * expf(-s / l->tau);
    e[5] = (int16_t)(127 - 60 * fminf(1, s / 0.05f)); }             /* dense at the strike, then it crumbles */
static void legs(float g, float amount) {
    int i; for (i = 0; i < NE; i++) { ev *e = &E[i]; leg l; float hz = fold_to(e->hz, 320, 1400);
        int16_t p[8] = { NZ_DUST, 34, 47, (int16_t)(e->fig ? 112 : 88), 127, 127, 0, (int16_t)(e->fig ? 0 : 38) };
        l.semi = st(hz); l.amp = e->amp * (e->fig ? 1.0f : 0.5f * amount); l.tau = e->acc ? 0.034f : e->fig ? 0.020f : 0.009f;
        fe_voice(&ENG_NOISE, e->t, (uint32_t)(l.tau * 6 * FS), p, leg_fn, &l, g, e->gl, e->gr, (uint32_t)i + 3u); } }

/* ---- NOISE, DUST: a nest. Three held crackles on E, A#, F whose density and nearness the clicks stir up */
static float *stir;
typedef struct { float semi, amp; int k; } nest;
static void nest_fn(void *u, float s, float *semi, float *amp, int16_t *e) {
    nest *l = u; uint32_t t = (uint32_t)(s * FS); float x = stir[(t < N ? t : N - 1)];
    *semi = l->semi + 3.0f * x; e[5] = (int16_t)(46 + 66 * x); *amp = l->amp * (0.22f + 0.78f * x); }
static void nestling(float g) {
    static const float P[3] = { 76, 82, 65 }, GL[3] = { 0.9f, 0.45f, 0.7f }, GR[3] = { 0.45f, 0.9f, 0.7f }; int k; uint32_t i;
    for (k = 0; k < 3; k++) { nest l = { P[k], 0.8f, k }; float x = 0; int n = 0;
        int16_t p[8] = { NZ_DUST, 44, 47, 108, 127, 60, 58, 0 };
        for (i = 0; i < N; i++) { while (n < NE && E[n].t <= i) { if (E[n].limb == k) x += (E[n].fig ? 0.75f : 0.35f) * E[n].amp * (1 - x); n++; } x *= 0.99984f; stir[i] = x; }
        fe_voice(&ENG_NOISE, 0, N, p, nest_fn, &l, g, GL[k], GR[k], 77u + (uint32_t)k); } }

/* ---- PHASE, RING + FOLD: the balloon-dog strangler. One throat; it slides from place to place, stuck then slipping */
typedef struct { float from, to, amp, len, stick, a0; } twist;
static void twist_fn(void *u, float s, float *semi, float *amp, int16_t *e) {
    twist *l = u; float x = fminf(1, s / l->len), g = x < l->stick ? 0.12f * x / l->stick : 0.12f + 0.88f * (1 - powf(1 - (x - l->stick) / (1 - l->stick), 3));
    float a = fminf(1, s / 0.006f) * (x < 0.75f ? 1 : fmaxf(0, 1 - (x - 0.75f) / 0.25f));
    *semi = l->from + (l->to - l->from) * g + 0.9f * sinf(6.2832f * 5.2f * s) * x;
    *amp = l->amp * a * (0.55f + 0.45f * expf(-s / 0.07f));
    e[2] = (int16_t)(24 + 46 * (1 - fabsf(2 * x - 1)));             /* the squeeze: the bend opens and shuts */
    e[4] = (int16_t)(118 - 70 * g);                                 /* the ring's beat slows as it arrives */
    e[7] = (int16_t)(20 + 60 * l->amp * (1 - x)); }                 /* the fold lets go */
static void strangler(float g, int endsonly) {
    float last = st(165); int i, j; for (i = 0; i < NE; i++) { ev *e = &E[i]; twist l; uint32_t to; int16_t p[8] = { 5, 7, 50, 0, 90, 1, 26, 50 };
        if (!e->fig || e->j != 0 || (endsonly ? !e->end && !(e->acc && (e->step & 7) >= 6) : !e->acc && !e->end && e->amp < 0.6f)) continue;
        to = nextkick(e->t);
        for (j = i + 1; j < NE; j++) if (E[j].fig && E[j].j == 0 && E[j].t > e->t + 1500 && (E[j].acc || E[j].end || E[j].amp >= 0.6f)) { if (E[j].t < to) to = E[j].t; break; }
        if (to - e->t < 2600) to = e->t + 2600;
        l.from = last; l.to = st(fold_to(e->hz, 115, 250)); if (fabsf(l.to - l.from) < 1) l.from = l.to + (rnd() < 0.5f ? 6 : -5);
        l.amp = 0.35f + 0.65f * e->amp; l.len = (float)(to - e->t) / FS; l.stick = 0.25f + 0.3f * rnd(); last = l.to;
        fe_voice(&ENG_PHASE, e->t, to - e->t, p, twist_fn, &l, g, 0.5f * (0.707f + e->gl), 0.5f * (0.707f + e->gr), (uint32_t)i); } }

/* ---- PHASE, a held growl in its resonant waves, fluttered 22 times a second: a purr. The bend is the mouth */
typedef struct { float semi, amp, len, m0, m1; } purr;
static void purr_fn(void *u, float s, float *semi, float *amp, int16_t *e) {
    purr *l = u; float x = fminf(1, s / l->len), r = 25.0f - 6.0f * x, ph = r * s - floorf(r * s), fl = expf(-4.5f * ph) * fminf(1, ph / 0.08f);
    *semi = l->semi + 1.5f * sinf(3.1416f * x) + 1.2f * fl;         /* breathes in, then out; each flutter tugs it */
    *amp = l->amp * fminf(1, s / 0.030f) * fminf(1, (1 - x) / 0.2f) * (0.08f + 1.2f * fl);
    e[2] = (int16_t)(l->m0 + (l->m1 - l->m0) * x + 14 * fl); }
static void purring(float g) {
    uint32_t bt = 4 * L16, t; int i, n = 0; for (t = 0; t + bt <= N; t += bt, n++) { purr l; float a = 0; uint32_t s = 0; int16_t p[8] = { 6, 8, 60, 0, 60, 1, 0, 42 };
        for (i = 0; i < NE; i++) if (E[i].fig && E[i].t >= t && E[i].t < t + bt) { if (!s) s = E[i].t; if (E[i].amp > a) a = E[i].amp; }
        if (!s) continue;                                           /* it purrs only on the beats CHITIN speaks on */
        l.semi = n % 8 == 7 ? 46 : n % 4 == 3 ? 41 : 40; l.amp = 0.4f + 0.6f * a; l.len = (float)(t + bt - s) / FS;
        l.m0 = 34 + 50 * rnd(); l.m1 = 30 + 50 * rnd();
        fe_voice(&ENG_PHASE, s, t + bt - s, p, purr_fn, &l, g, 0.75f, 0.66f, 9u); } }

int main(int ac, char **av)
{
    FILE *f = fopen(av[2], "r"), *o; ev e; static float mem[CHITIN_MEM_FLOATS]; static chitin w; uint32_t i; char *W = av[1];
    float recoil = 0, rcd = p_fall(0.040f);
    (void)ac; N = (uint32_t)atoi(av[3]); L16 = (uint32_t)atoi(av[4]);
    while (fscanf(f, "%u %d %d %f %f %d %d %d %f %f %d", &e.t, &e.limb, &e.j, &e.hz, &e.amp, &e.fig, &e.acc, &e.end, &e.gl, &e.gr, &e.step) == 11) E[NE++] = e;
    A = calloc(N, 4); B = calloc(N, 4); stir = calloc(N, 4); live = calloc(N, 2);
    if (!strcmp(W, "fetch")) { for (i = 0; i < (uint32_t)NE; i++) fetch_body(A, B, N, E[i].t, fold_to(E[i].hz, 200, 400), E[i].amp * (E[i].fig ? 1 : 0.6f), E[i].acc, E[i].gl, E[i].gr); }
    else if (!strcmp(W, "legs")) legs(1, 1);
    else if (!strcmp(W, "nest")) nestling(1);
    else if (!strcmp(W, "strangler")) strangler(1, 0);
    else if (!strcmp(W, "purr")) purring(1);
    else if (!strcmp(W, "beast")) { legs(1.0f, 1); strangler(0.55f, 1); }
    else return 2;
    chitin_init(&w, 7, mem); chitin_set(&w, CHITIN_PRESENCE, 0.85f); chitin_set(&w, CHITIN_LEASH, 0.7f); chitin_control(&w, 1);
    o = fopen(av[5], "wb");
    for (i = 0; i < N; i++) {                                       /* the wall: chitin_render's last stage, line for line, no leveller */
        float dl = p_op_lp(&w.lp[1], w.lpk, p_op_lp(&w.lp[0], w.lpk, A[i])), dr = p_op_lp(&w.lp[3], w.lpk, p_op_lp(&w.lp[2], w.lpk, B[i]));
        float m = 0.5f * (dl + dr), wl = chitin_ap(&w, 1, chitin_ap(&w, 0, m + 0.3f * dl)), wr = chitin_ap(&w, 3, chitin_ap(&w, 2, m + 0.3f * dr)), y[2];
        float ws = 0.5f * (wl + wr), wd = 0.5f * w.width * (wl - wr); wl = ws + wd; wr = ws - wd;
        dl = dl * (1 - 0.6f * w.wet) + w.wet * wl; dr = dr * (1 - 0.6f * w.wet) + w.wet * wr;
        dl = p_op_hp(&w.hp1[0], w.hp1k, p_svf_run(&w.hp[0], &w.hpk, dl).hp); dr = p_op_hp(&w.hp1[1], w.hp1k, p_svf_run(&w.hp[1], &w.hpk, dr).hp);
        if (i % (4 * L16) == 0) recoil = 1;
        m = 1 - 0.7f * 0.85f * recoil; recoil *= rcd; y[0] = m * dl; y[1] = m * dr; fwrite(y, 4, 2, o);
    }
    fclose(o);
    if (fe_smp > 0) printf("%-10s voices at once %d, %.1f ns a voice-sample on this machine, %.2f voices on average\n", W, live_max, 1e9 * fe_ns / CLOCKS_PER_SEC / fe_smp, fe_smp / N);
    return 0;
}
