/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the engine's checks, on the desktop: what can be said about the sound without ears.
 *   checks NAME      one of: determinism arc itch never calls touch agents corners long speed, or knob:NAME
 *   checks list      the names, one a line (make check runs them side by side)
 * Each prints what it measured and ends with "ok" or "FAILED: why" (exit 1). Simulated time runs as fast as the
 * machine renders: half an hour of arc takes a few seconds. */
#include "tm_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 44100
#define BAR 88200
#define MAXACT 64
#define MAXEV 60000

static const char *PAR_NAME[TM_NPARAM] = { "depth", "heat", "spin", "tend", "walk", "mutate", "symmetry", "decay",
                                           "rate1", "rate2", "rate3", "amount", "density", "arc", "swing", "drops",
                                           "reverb", "delay", "return", "filter" };

typedef struct { double t; int kind, a, b; float v; } action;     /* kind: 0 touch, 1 set, 2 call, 3 agent */
typedef struct { double from, to, sq; uint32_t n; } window;        /* the output's rms between two times (s) */

typedef struct {
    /* in */
    uint32_t seed;
    int secs, block;
    float par[TM_NPARAM];
    action act[MAXACT];
    int nact;
    window win[4];
    int nwin;
    /* out */
    uint32_t hash, bad;
    double peak, rms_db, stem_db[TM_NTAP], state_mean[4], hf_db, side_db, alive, state_var[4], state_move, vel, env_dist_ref;
    int nev[TM_NEVTYPE];
    tm_event ev[MAXEV];
    int n_ev;
    float itch_at[4000], off_at[4000];   /* one a second */
    uint8_t phase_at[4000];
    float *env, *env2;                   /* 50 ms rms of the output, and of middle + top: for a distance */
    int n_env;
} run_t;

static float space[TM_SPACE_FLOATS];
static tm_engine e;

static void run_init(run_t *r, uint32_t seed, int secs)
{
    static const float PAR0[TM_NPARAM] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
                                           0.5f, 0.5f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f };
    memset(r, 0, sizeof *r);
    r->seed = seed;
    r->secs = secs;
    r->block = 256;
    memcpy(r->par, PAR0, sizeof PAR0);
}

static void add(run_t *r, double t, int kind, int a, int b, float v)
{
    action *x = &r->act[r->nact++];
    x->t = t; x->kind = kind; x->a = a; x->b = b; x->v = v;
}

static double db(double p) { return 10.0 * log10(p + 1e-12); }

static void run(run_t *r)
{
    static float l[256], rr[256], tap[TM_NTAP][256];
    uint32_t total = (uint32_t)r->secs * SR, done = 0, at[MAXACT];
    double sum = 0, sq[TM_NTAP] = { 0 }, hf = 0, side = 0, alive = 0, st_sum[4] = { 0 }, st_sq[4] = { 0 }, move = 0, vel = 0;
    double env_sq = 0, env2_sq = 0;
    float hp_l = 0, prev[4] = { 0 };
    int ai = 0, i, c, env_n = 0;
    tm_event ev;

    for (i = 0; i < r->nact; i++)
        at[i] = (uint32_t)(r->act[i].t * SR);
    r->hash = 2166136261u;
    r->n_ev = 0;
    r->env = realloc(r->env, sizeof(float) * (size_t)(r->secs * 20 + 1));
    r->env2 = realloc(r->env2, sizeof(float) * (size_t)(r->secs * 20 + 1));
    r->n_env = 0;
    memset(space, 0, sizeof space);
    tm_init(&e, SR, r->seed);
    for (i = 0; i < TM_NPARAM; i++)
        tm_set(&e, i, r->par[i]);
    tm_space(&e, space, TM_SPACE_FLOATS);
    for (c = 0; c < TM_NTAP; c++) e.tap[c] = tap[c];

    while (done < total) {
        int n = total - done < (uint32_t)r->block ? (int)(total - done) : r->block;
        while (ai < r->nact && at[ai] <= done) {
            action *x = &r->act[ai++];
            if (x->kind == 0) tm_touch(&e);
            else if (x->kind == 1) tm_set(&e, x->a, x->v);
            else if (x->kind == 2) tm_call(&e, x->a);
            else tm_agent(&e, x->a, x->b);
        }
        if (ai < r->nact && at[ai] - done < (uint32_t)n)
            n = (int)(at[ai] - done);
        tm_render(&e, l, rr, n);
        while (tm_poll(&e, &ev)) {
            if (ev.type < TM_NEVTYPE) r->nev[ev.type]++;
            if (ev.type == TM_EV_KICK) vel += ev.a;
            if (ev.type != TM_EV_KICK && ev.type != TM_EV_FADE && r->n_ev < MAXEV) r->ev[r->n_ev++] = ev;
        }
        for (i = 0; i < n; i++) {
            uint32_t t = done + (uint32_t)i;
            double sec = (double)t / SR;
            float x[2], d;
            x[0] = l[i]; x[1] = rr[i];
            for (c = 0; c < 2; c++) {
                float v = x[c];
                int16_t s;
                if (!isfinite(v)) { r->bad++; v = 0; }
                if (fabsf(v) > r->peak) r->peak = fabsf(v);
                sum += (double)v * v;
                s = (int16_t)lrintf((v > 1 ? 1 : v < -1 ? -1 : v) * 32767.0f);
                r->hash = (r->hash ^ (uint16_t)s) * 16777619u;
            }
            for (c = 0; c < r->nwin; c++)
                if (sec >= r->win[c].from && sec < r->win[c].to) {
                    r->win[c].sq += (double)l[i] * l[i] + (double)rr[i] * rr[i];
                    r->win[c].n += 2;
                }
            for (c = 0; c < TM_NTAP; c++)
                sq[c] += (double)tap[c][i] * tap[c][i];
            hp_l += 0.35f * (l[i] - hp_l);       /* what is left above about 3 kHz */
            d = l[i] - hp_l;
            hf += (double)d * d;
            d = l[i] - rr[i];
            side += (double)d * d;
            env_sq += (double)l[i] * l[i] + (double)rr[i] * rr[i];
            d = tap[TM_TAP_MID][i] + tap[TM_TAP_TOP][i];
            env2_sq += (double)d * d;
            if (++env_n == SR / 20) {
                r->env2[r->n_env] = (float)sqrt(env2_sq / env_n);
                r->env[r->n_env++] = (float)sqrt(env_sq / (2.0 * env_n));
                env_sq = env2_sq = 0; env_n = 0;
            }
            if (t % SR == 0) {
                uint32_t m = tm_cells_alive(&e), s = t / SR;
                for (; m; m >>= 1) alive += m & 1;
                for (c = 0; c < 4; c++) {
                    st_sum[c] += e.state[c];
                    st_sq[c] += (double)e.state[c] * e.state[c];
                    if (s) move += fabs(e.state[c] - prev[c]);
                    prev[c] = e.state[c];
                }
                if (s < 4000) {
                    r->itch_at[s] = e.state[TM_ITCH];
                    r->off_at[s] = tm_tick_off(&e);
                    r->phase_at[s] = (uint8_t)e.phase;
                }
            }
        }
        done += (uint32_t)n;
    }
    r->rms_db = db(sum / (2.0 * total));
    for (c = 0; c < TM_NTAP; c++)
        r->stem_db[c] = db(sq[c] / total);
    r->hf_db = db(hf / total);
    r->side_db = db(side / total);
    r->alive = alive / r->secs;
    for (c = 0; c < 4; c++)
        r->state_mean[c] = st_sum[c] / r->secs;
    for (c = 0; c < 4; c++)
        r->state_var[c] = st_sq[c] / r->secs - (st_sum[c] / r->secs) * (st_sum[c] / r->secs);
    r->state_move = move / r->secs;
    r->vel = r->nev[TM_EV_KICK] ? vel / r->nev[TM_EV_KICK] : 0;
}

static double win_db(const run_t *r, int i) { return db(r->win[i].sq / (r->win[i].n + 1e-9)); }

/* how unlike two runs are, 0..1: the difference of their 50 ms levels over their sum */
static double dist_of(const float *x, const float *y, int n)
{
    double d = 0, s = 0;
    int i;
    for (i = 0; i < n; i++) {
        d += fabs(x[i] - y[i]);
        s += x[i] + y[i];
    }
    return d / (s + 1e-12);
}
static double env_dist(const run_t *a, const run_t *b) { return dist_of(a->env, b->env, a->n_env < b->n_env ? a->n_env : b->n_env); }
static double env2_dist(const run_t *a, const run_t *b) { return dist_of(a->env2, b->env2, a->n_env < b->n_env ? a->n_env : b->n_env); }

static int fails;
static void must(int ok, const char *what)
{
    if (!ok) {
        printf("  FAILED: %s\n", what);
        fails++;
    }
}

/* ------------------------------------------------------------------ the checks --- */
static run_t A, B, C;

static void scripted(run_t *r, uint32_t seed, int block)
{
    run_init(r, seed, 300);
    r->block = block;
    r->par[TM_P_ARC] = 0.0f;
    add(r, 40.3, 0, 0, 0, 0);
    add(r, 61.7, 1, TM_P_HEAT, 0, 0.9f);
    add(r, 61.7, 0, 0, 0, 0);
    add(r, 90.01, 3, TM_A_BELL, -1, 0);
    add(r, 120.5, 2, TM_CALL_CRYING, 0, 0);
    add(r, 200.123, 3, TM_A_DROP, TM_V_KICK, 0);
    add(r, 250.0, 0, 0, 0, 0);
    run(r);
}

static void t_determinism(void)
{
    scripted(&A, 7, 256);
    scripted(&B, 7, 256);
    printf("  seed 7, touches, a knob, keys and a CALL: %08x, again %08x", A.hash, B.hash);
    must(A.hash == B.hash, "the same script twice gives different audio");
    scripted(&B, 7, 61);
    printf(", block 61 %08x", B.hash);
    must(A.hash == B.hash, "block size 61 gives different audio");
    scripted(&B, 7, 7);
    printf(", block 7 %08x", B.hash);
    must(A.hash == B.hash, "block size 7 gives different audio");
    scripted(&B, 8, 256);
    printf(", seed 8 %08x\n", B.hash);
    must(A.hash != B.hash, "another seed gives the same audio");
    must(A.bad == 0, "non-finite samples");
}

/* a 10-minute arc: FIDGET, SETTLE, THE ITCH from 7:12, whole at 10:00; a touch at 11:00 drains it in seconds */
static void t_arc(void)
{
    int s;
    run_init(&A, 3, 840);
    A.par[TM_P_ARC] = 0.0f;
    add(&A, 660.0, 0, 0, 0, 0);
    run(&A);
    printf("  itch at 1:00 %.2f, 7:00 %.2f, 8:30 %.2f, 10:30 %.2f, 10:59 %.2f; after the touch at 11:00: +3 s %.2f, +6 s %.2f, +12 s %.2f\n",
           A.itch_at[60], A.itch_at[420], A.itch_at[510], A.itch_at[630], A.itch_at[659], A.itch_at[663],
           A.itch_at[666], A.itch_at[672]);
    printf("  tick off the grid (16ths) at 10:59 %.2f, 30 s after the touch %.2f; touches %d\n", A.off_at[659],
           A.off_at[690], A.nev[TM_EV_TOUCH]);
    must(A.phase_at[60] == TM_PH_FIDGET, "not FIDGET at 1:00");
    must(A.phase_at[300] == TM_PH_SETTLE || A.phase_at[300] == TM_PH_CALL, "not SETTLE at 5:00");
    must(A.itch_at[420] < 0.02f, "itch before its time");
    must(A.itch_at[510] > 0.3f && A.itch_at[510] < 0.7f, "itch not half way at 8:30");
    must(A.itch_at[630] > 0.95f, "itch not whole at 10:30");
    must(A.phase_at[640] == TM_PH_ITCH || A.phase_at[640] == TM_PH_CALL, "not ITCH at 10:40");
    must(A.itch_at[666] < 0.15f, "itch still there 6 s after a touch");
    must(A.itch_at[672] < 0.02f, "itch still there 12 s after a touch");
    must(A.phase_at[675] == TM_PH_FIDGET || A.phase_at[675] == TM_PH_CALL, "not FIDGET after the touch");
    for (s = 440; s < 659; s++)
        if (A.off_at[s] > 0.02f)
            break;
    must(s < 659, "the tick never left the grid during the itch");
    must(A.off_at[690] == 0.0f, "the tick is still off the grid 30 s after the touch");
    must(A.nev[TM_EV_TOUCH] == 1, "touch event missing");
}

/* the itch never gets loud, only wrong: its last minutes are no louder than the settled ones, and things are off */
static void t_itch(void)
{
    uint32_t seed;
    for (seed = 1; seed <= 3; seed++) {
        int i, honks = 0;
        float off = 0;
        run_init(&A, seed, 1800);
        A.nwin = 2;
        A.win[0].from = 480; A.win[0].to = 1080;     /* settled: 8:00 to 18:00 */
        A.win[1].from = 1260; A.win[1].to = 1800;    /* the itch: 21:00 to 30:00 */
        run(&A);
        for (i = 0; i < A.n_ev; i++)
            if (A.ev[i].type == TM_EV_BLEEP && A.ev[i].b)
                honks++;
        for (i = 1260; i < 1800; i++)
            if (A.off_at[i] > off)
                off = A.off_at[i];
        printf("  seed %u: settled %.1f dB, itch %.1f dB, peak %.3f; honks %d, tick off by up to %.2f of a 16th, itch at 25:00 %.2f\n",
               seed, win_db(&A, 0), win_db(&A, 1), A.peak, honks, off, A.itch_at[1500]);
        must(win_db(&A, 1) < win_db(&A, 0) + 1.5, "the itch is louder than the settled minutes");
        must(A.peak < 0.9001 && A.bad == 0, "peak or non-finite samples");
        must(honks > 20, "no honking bleep in the itch");
        must(off > 0.3f, "the tick stayed near the grid");
        must(A.itch_at[1500] > 0.97f, "itch not whole at 25:00");
    }
}

/* the arc's knob at its top: never. Forty minutes and no itch */
static void t_never(void)
{
    int i, itched = 0;
    run_init(&A, 2, 2400);
    A.par[TM_P_ARC] = 1.0f;
    run(&A);
    for (i = 0; i < 2400; i++)
        if (A.itch_at[i] > 0.0f || A.phase_at[i] == TM_PH_ITCH)
            itched++;
    printf("  arc never, 40 minutes: seconds with any itch %d, calls %d\n", itched, A.nev[TM_EV_CALL] / 2);
    must(itched == 0, "itch with the arc at never");
    must(A.nev[TM_EV_CALL] >= 8, "fewer than 4 calls in 40 minutes");
}

/* a CALL every five to eight minutes, each memory heard before any comes twice */
static void t_calls(void)
{
    int i, n = 0, seen = 0, round_ok = 1;
    double last = 0, gmin = 1e9, gmax = 0;
    run_init(&A, 5, 3600);
    A.par[TM_P_ARC] = 1.0f;
    run(&A);
    for (i = 0; i < A.n_ev; i++)
        if (A.ev[i].type == TM_EV_CALL && A.ev[i].b) {
            double t = A.ev[i].t / (double)SR, g = t - last;
            if (n) { if (g < gmin) gmin = g; if (g > gmax) gmax = g; }
            last = t;
            if (seen >> A.ev[i].a & 1) round_ok = 0;
            seen |= 1 << A.ev[i].a;
            if (seen == (1 << TM_NCALL) - 1) seen = 0;
            n++;
        }
    printf("  an hour: %d calls, %.1f to %.1f minutes apart\n", n, gmin / 60, gmax / 60);
    must(n >= 7 && n <= 12, "calls per hour outside 7..12");
    must(gmin > 290 && gmax < 600, "a gap outside five to ten minutes");
    must(round_ok, "a memory came twice before all five were heard");
}

/* a touch is answered: a note on the plate within a bar and a bleep on the next step */
static void t_touch(void)
{
    int i, note = 0, bleep = 0;
    run_init(&A, 4, 200);
    add(&A, 100.0, 0, 0, 0, 0);
    run(&A);
    for (i = 0; i < A.n_ev; i++) {
        double t = A.ev[i].t / (double)SR;
        if (t >= 100.0 && t < 102.1 && (A.ev[i].type == TM_EV_SEED || A.ev[i].type == TM_EV_ECHO || A.ev[i].type == TM_EV_MUTATE))
            note++;
        if (t >= 100.0 && t < 100.2 && A.ev[i].type == TM_EV_BLEEP)
            bleep++;
    }
    run_init(&B, 4, 200);
    run(&B);
    printf("  touch at 1:40: plate moves within a bar %d, bleeps within a step %d; unlike the untouched run by %.3f\n",
           note, bleep, env_dist(&A, &B));
    must(note >= 1, "no note within a bar of a touch");
    must(bleep == 1, "no bleep answers a touch");
    must(A.hash != B.hash, "a touch changed nothing");
}

/* every agent on every voice: nothing breaks, and each does what it says */
static void t_agents(void)
{
    int a, v, i, kicks = 0, bells;
    for (a = 0; a < TM_NAGENT; a++)
        for (v = -1; v < TM_NV; v++) {
            run_init(&A, 6, 60);
            add(&A, 30.0, 3, a, v, 0);
            run(&A);
            must(A.bad == 0 && A.peak < 0.9001, "an agent broke the output");
            must(A.nev[TM_EV_AGENT] == 1, "agent event missing");
        }
    run_init(&A, 6, 60);                         /* drop the kick: four bars without one */
    add(&A, 30.0, 3, TM_A_DROP, TM_V_KICK, 0);
    run(&A);
    run_init(&B, 6, 60);
    run(&B);
    kicks = B.nev[TM_EV_KICK] - A.nev[TM_EV_KICK];
    run_init(&C, 6, 60);                         /* the bell rings in the top stem */
    add(&C, 30.0, 3, TM_A_BELL, -1, 0);
    run(&C);
    bells = C.stem_db[TM_TAP_TOP] > B.stem_db[TM_TAP_TOP] + 0.5;
    for (i = 0, v = 0; i < C.n_ev; i++)
        v += C.ev[i].type == TM_EV_AGENT;
    printf("  drop kick: %d kicks fewer; bell: top stem %.1f dB against %.1f dB\n", kicks, C.stem_db[TM_TAP_TOP], B.stem_db[TM_TAP_TOP]);
    must(kicks >= 8 && kicks <= 18, "drop kick did not take about four bars of kicks");
    must(bells, "the bell is not in the top stem");
}

/* every knob position must sound good: at least nothing leaves the level it is meant to sit at */
static void t_corners(void)
{
    uint32_t rng = 12345;
    int k, i;
    double lo = 1e9, hi = -1e9;
    for (k = 0; k < 14; k++) {
        run_init(&A, (uint32_t)(k + 1), 240);
        for (i = 0; i < TM_NPARAM; i++) {
            rng = rng * 1664525u + 1013904223u;
            A.par[i] = k == 0 ? 0.0f : k == 1 ? 1.0f : (float)(rng >> 8) / 16777216.0f;
            if (k >= 8) A.par[i] = A.par[i] < 0.5f ? 0.0f : 1.0f;
        }
        A.par[TM_P_ARC] = 0.0f;
        add(&A, 120.0, 0, 0, 0, 0);
        run(&A);
        if (A.rms_db < lo) lo = A.rms_db;
        if (A.rms_db > hi) hi = A.rms_db;
        must(A.bad == 0, "non-finite samples at a knob corner");
        must(A.peak < 0.9001, "peak over the ceiling at a knob corner");
    }
    printf("  14 knob settings (all low, all high, random, random corners), 4 minutes each: rms %.1f to %.1f dB\n", lo, hi);
    must(lo > -22.0 && hi < -7.0, "level outside -22..-7 dB at some knob setting");
}

/* four hours: the level at the end is the level at the start, nothing non-finite */
static void t_long(void)
{
    run_init(&A, 1, 14400);
    A.par[TM_P_ARC] = 1.0f;
    A.nwin = 2;
    A.win[0].from = 0; A.win[0].to = 600;
    A.win[1].from = 13800; A.win[1].to = 14400;
    run(&A);
    printf("  four hours: first ten minutes %.1f dB, last ten %.1f dB, peak %.3f, non-finite %u, kicks %d\n", win_db(&A, 0),
           win_db(&A, 1), A.peak, A.bad, A.nev[TM_EV_KICK]);
    must(A.bad == 0, "non-finite samples");
    must(fabs(win_db(&A, 0) - win_db(&A, 1)) < 3.0, "the level drifted over four hours");
}

static void t_speed(void)
{
    clock_t c0 = clock();
    double s;
    run_init(&A, 1, 600);
    A.par[TM_P_ARC] = 0.0f;                      /* ten minutes with everything in it, the itch too */
    run(&A);
    s = (double)(clock() - c0) / CLOCKS_PER_SEC;
    printf("  ten minutes rendered in %.2f s: %.0f times real time on this machine (with the checks' own measuring)\n", s, 600.0 / s);
}

/* a knob does what its name says: the same seeds at 0 and at 1, and the measure that should move */
static void t_knob(int p)
{
    double lo = 0, hi = 0, dist = 0, dist2 = 0, step;
    const char *what = "";
    int up = 1, secs = 600, k;
    uint32_t seed;
    for (seed = 1; seed <= 2; seed++)
        for (k = 0; k < 2; k++) {
            run_t *r = k ? &B : &A;
            double m = 0;
            run_init(r, seed, secs);
            r->par[p] = (float)k;
            if (p == TM_P_ARC) { r->par[p] = k ? 0.9f : 0.0f; }
            if (p == TM_P_DELAY || p == TM_P_RETURN || p == TM_P_REVERB) r->par[TM_P_DENSITY] = 0.8f;
            run(r);
            switch (p) {
            case TM_P_DEPTH: m = r->alive; what = "notes alive on the plate"; break;
            case TM_P_HEAT: m = r->state_mean[TM_TENSION]; what = "tension's mean"; break;
            case TM_P_SPIN: case TM_P_RATE1: case TM_P_RATE2: case TM_P_RATE3:
                m = r->state_move * 1000.0; what = "how fast the state moves (per second, x1000)"; break;
            case TM_P_TEND: m = r->vel; what = "the kick's mean velocity"; break;
            case TM_P_WALK: m = r->nev[TM_EV_SEED] + r->nev[TM_EV_ECHO] + r->nev[TM_EV_MUTATE]; what = "moves on the plate"; break;
            case TM_P_MUTATE: m = 100.0 * r->nev[TM_EV_MUTATE] / (r->nev[TM_EV_MUTATE] + r->nev[TM_EV_ECHO] + 1e-9);
                what = "mutations among the moves that are not seeds (%)"; break;
            case TM_P_SYMMETRY: m = r->side_db - r->rms_db; what = "left minus right, against the level (dB)"; up = 0; break;
            case TM_P_DECAY: m = r->alive; what = "notes alive on the plate"; break;
            case TM_P_AMOUNT: m = 1000.0 * (r->state_var[0] + r->state_var[1] + r->state_var[2] + r->state_var[3]);
                what = "the state's variance (x1000)"; break;
            case TM_P_DENSITY: m = r->nev[TM_EV_KICK] + r->nev[TM_EV_CHORD] + r->nev[TM_EV_BLEEP] + r->nev[TM_EV_SEED]
                    + r->nev[TM_EV_ECHO] + r->nev[TM_EV_MUTATE] + (double)e.hats;
                what = "things that happen (kicks, hats, chords, bleeps, moves on the plate)"; break;
            case TM_P_ARC: m = r->itch_at[590]; what = "itch at 9:50"; up = 0; break;
            case TM_P_SWING: m = 0; what = "(distance only)"; break;
            case TM_P_DROPS: m = r->nev[TM_EV_DROP]; what = "times the kick stepped out"; break;
            case TM_P_REVERB: m = r->stem_db[TM_TAP_CAVERN]; what = "the cavern's level (dB)"; break;
            case TM_P_DELAY: case TM_P_RETURN: m = r->stem_db[TM_TAP_DELAY]; what = "the delay's level (dB)"; break;
            case TM_P_FILTER: m = r->hf_db; what = "level above 3 kHz (dB)"; break;
            }
            if (k) hi += m / 2; else lo += m / 2;
            if (k) dist += env_dist(&A, &B) / 2;
            if (k) dist2 += env2_dist(&A, &B) / 2;
        }
    printf("  %-8s %s: %.2f at 0, %.2f at 1; levels differ by %.3f, middle and top by %.3f\n", PAR_NAME[p], what, lo,
           hi, dist, dist2);
    /* a measure in dB must move by 3; a count or a mean by a tenth of itself */
    step = strstr(what, "dB") ? 3.0 : 0.1 * (fabs(lo) > fabs(hi) ? fabs(lo) : fabs(hi)) + 1e-6;
    if (p == TM_P_SWING)
        must(dist2 > 0.05, "swing moves nothing that can be measured");
    else
        must(up ? hi > lo + step : lo > hi + step, "the knob's measure did not move the way its name says");
    if (p == TM_P_DELAY || p == TM_P_RETURN)     /* echoes are rare: what counts is that they are there at all */
        must(hi > -42.0, "the delay is too quiet to hear with the knob up");
    else if (p != TM_P_SYMMETRY)                 /* left against right is not in a level */
        must(dist > 0.02 || dist2 > 0.05, "the knob's two ends sound alike");
}

int main(int argc, char **argv)
{
    static const struct { const char *name; void (*fn)(void); } T[] = {
        { "determinism", t_determinism }, { "arc", t_arc }, { "itch", t_itch }, { "never", t_never },
        { "calls", t_calls }, { "touch", t_touch }, { "agents", t_agents }, { "corners", t_corners },
        { "speed", t_speed }, { "long", t_long },
    };
    const char *name = argc > 1 ? argv[1] : "list";
    unsigned i;
    if (!strcmp(name, "list")) {
        for (i = 0; i < sizeof T / sizeof T[0] - 1; i++)     /* "long" only when asked for */
            printf("%s\n", T[i].name);
        for (i = 0; i < TM_NPARAM; i++)
            printf("knob:%s\n", PAR_NAME[i]);
        return 0;
    }
    printf("%s\n", name);
    if (!strncmp(name, "knob:", 5)) {
        for (i = 0; i < TM_NPARAM; i++)
            if (!strcmp(name + 5, PAR_NAME[i]))
                break;
        if (i == TM_NPARAM) { fprintf(stderr, "no knob %s\n", name + 5); return 2; }
        t_knob((int)i);
    } else {
        for (i = 0; i < sizeof T / sizeof T[0]; i++)
            if (!strcmp(name, T[i].name))
                break;
        if (i == sizeof T / sizeof T[0]) { fprintf(stderr, "no check %s\n", name); return 2; }
        T[i].fn();
    }
    printf(fails ? "  %s: FAILED\n" : "  %s: ok\n", name);
    return fails ? 1 : 0;
}
