/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the engine's checks, on the desktop: what can be said about the sound without ears.
 *   checks NAME      one of: determinism arc itch never calls touch agents corners long speed, or knob:NAME
 *   checks list      the names, one a line (make check runs them side by side)
 * Each prints what it measured and ends with "ok" or "FAILED: why" (exit 1). Simulated time runs as fast as the
 * machine renders: half an hour of arc takes a few seconds. */
#include "tm_core.h"
/* the temper changes every long run: the checks of other things run without it, and "temper" checks it */
static float temper0 = 0.0f;
static int cast0 = 1;                    /* and without the arranger: every voice is in */
#define tm_init(e, sr, seed) (tm_init(e, sr, seed), tm_set(e, TM_P_TEMPER, temper0), (e)->cast_free = (uint8_t)cast0)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 44100
#define BAR 88200
#define MAXACT 64
#define MAXEV 60000

#define PAR_NAME(i) tm_par_name((int)(i))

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
    double zc[TM_NTAP];                  /* zero crossings a second in each stem: higher or brighter, more */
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
    int i;
    memset(r, 0, sizeof *r);
    r->seed = seed;
    r->secs = secs;
    r->block = 256;
    tm_init(&e, SR, 1);                  /* the engine's own defaults */
    for (i = 0; i < TM_NPARAM; i++)
        r->par[i] = e.par[i];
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
    float hp_l = 0, prev[4] = { 0 }, zprev[TM_NTAP] = { 0 };
    double zc[TM_NTAP] = { 0 };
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
            for (c = 0; c < TM_NTAP; c++) {
                sq[c] += (double)tap[c][i] * tap[c][i];
                if ((tap[c][i] > 0) != (zprev[c] > 0) && tap[c][i] != 0) zc[c]++;
                if (tap[c][i] != 0) zprev[c] = tap[c][i];
            }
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
    for (c = 0; c < TM_NTAP; c++) {
        r->stem_db[c] = db(sq[c] / total);
        r->zc[c] = zc[c] / r->secs;
    }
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
    run_init(&B, 6, 60);                         /* the bell rings in the top stem: without the unz, which fills it */
    B.par[TM_P_UNZ] = 0.0f;
    run(&B);
    run_init(&C, 6, 60);
    C.par[TM_P_UNZ] = 0.0f;
    add(&C, 30.0, 3, TM_A_BELL, -1, 0);
    run(&C);
    bells = C.stem_db[TM_TAP_TOP] > B.stem_db[TM_TAP_TOP] + 0.1;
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
            if (i >= TM_P_SCRUNCH) {     /* the knobs added since have a draw of their own, so the others' corners stay */
                A.par[i] = k == 0 ? 0.0f : k == 1 || (k * 7 + i) % 3 == 0 ? 1.0f : (float)((k * 37 + i * 11) % 100) / 100.0f;
                continue;
            }
            rng = rng * 1664525u + 1013904223u;
            A.par[i] = k == 0 ? 0.0f : k == 1 ? 1.0f : (float)(rng >> 8) / 16777216.0f;
            if (k >= 8) A.par[i] = A.par[i] < 0.5f ? 0.0f : 1.0f;
            /* a level turned down is quiet on purpose: here the levels stay in their upper two thirds */
            if (i == TM_P_WET || (i >= TM_P_VOICE && i < TM_P_X && (i - TM_P_VOICE) % TM_VP_N == TM_VP_LEVEL)) A.par[i] = 0.35f + 0.65f * A.par[i];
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
    must(lo > -30.0 && hi < -1.5, "level outside -30..-1.5 dB at some knob setting");   /* all low: the filter shut and nothing sent to the space */   /* DRIVE at full is a brick, on purpose */
}

/* nobody comes: the itch holds for a quarter of the arc, gives up by itself, and comes again. No hand is counted */
static void t_gives(void)
{
    int i, ph = 0, moves = 0;
    run_init(&A, 3, 1400);
    A.par[TM_P_ARC] = 0.0f;              /* ten minutes: whole at 10:00, held to 12:30, back from 18:30 */
    run(&A);
    for (i = 0; i < A.n_ev; i++) {
        if (A.ev[i].type == TM_EV_PHASE && A.ev[i].a == TM_PH_SETTLE && A.ev[i].b) ph++;
        if (A.ev[i].t > 760u * SR && (A.ev[i].type == TM_EV_SEED || A.ev[i].type == TM_EV_ECHO || A.ev[i].type == TM_EV_MUTATE))
            moves++;
    }
    printf("  untouched, a ten-minute arc: itch at 12:20 %.2f, 13:30 %.2f, 15:00 %.2f, 23:00 %.2f; gave up %d times, "
           "touches %d, moves on the plate after %d\n", A.itch_at[740], A.itch_at[810], A.itch_at[900], A.itch_at[1380], ph,
           A.nev[TM_EV_TOUCH], moves);
    must(A.itch_at[740] > 0.95f, "the itch did not hold for a quarter of the arc");
    must(A.itch_at[810] < 0.3f && A.itch_at[900] < 0.02f, "the itch did not recede by itself");
    must(A.phase_at[900] != TM_PH_ITCH, "still in the itch after it gave up");
    must(A.itch_at[1380] > 0.9f, "the itch did not come again");
    must(ph >= 1 && A.nev[TM_EV_TOUCH] == 0, "giving up was counted as a hand");
    must(moves > 5, "the plate stopped moving");
    run_init(&A, 3, 800);                /* a hand ten seconds after it gave up: relief at once, not in its own time */
    A.par[TM_P_ARC] = 0.0f;
    add(&A, 760.0, 0, 0, 0, 0);
    run(&A);
    printf("  a touch at 12:40, ten seconds after it gave up: itch at 12:39 %.2f, 12:46 %.2f\n", A.itch_at[759], A.itch_at[766]);
    must(A.itch_at[759] > 0.5f && A.itch_at[766] < 0.15f, "a touch while the itch gives up brings no relief");
}

/* Evan's presets keep their sound whatever the voices' knobs say: WHY STILL HERE's kick, the phrase of CRYING IN
 * ALGORITHMS, and the tick (level only) */
static double kept_run(int call, int tap, int voice, float v, float **buf, uint32_t *n)
{
    static float l[256], rr[256], tp[256];
    uint32_t done = 0, from = 0, total = 60u * SR;
    double peak = 0;
    tm_event ev;
    int k, called = 0;
    memset(space, 0, sizeof space);
    tm_init(&e, SR, 4);
    tm_space(&e, space, TM_SPACE_FLOATS);
    for (k = 0; k < 3; k++)
        tm_set(&e, TM_PV(voice, k), v);
    tm_set(&e, TM_PV(TM_V_HATS, TM_VP_LEVEL), 0.0f);
    tm_set(&e, TM_PV(TM_V_TICK, TM_VP_LEVEL), tap < 0 ? 0.5f : 0.0f);
    e.tap[tap < 0 ? 0 : tap] = tp;
    *buf = realloc(*buf, sizeof(float) * 7u * SR);
    *n = 0;
    while (done < total) {
        if (!called && done >= 20u * SR) { if (call >= 0) tm_call(&e, call); called = 1; }
        tm_render(&e, l, rr, 256);
        while (tm_poll(&e, &ev))
            if (ev.type == TM_EV_CALL && ev.b) from = ev.t;
        for (k = 0; k < 256; k++) {
            uint32_t t = done + (uint32_t)k;
            if (call < 0 ? t >= 30u * SR : from && t >= from)
                if (*n < 7u * SR) (*buf)[(*n)++] = tap < 0 ? l[k] : tp[k];
            if (fabsf(tp[k]) > peak) peak = fabsf(tp[k]);
        }
        done += 256;
    }
    return peak;
}

static void t_kept(void)
{
    static float *x, *y;
    uint32_t n, m, i;
    double d, worst;
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 0.0f, &x, &n);
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 1.0f, &y, &m);
    for (worst = 0, i = 0; i < n && i < m; i++) if ((d = fabs(x[i] - y[i])) > worst) worst = d;
    printf("  WHY STILL HERE's kick, the kick's knobs at 0 and at 1: %u samples, largest difference %.2g\n", n, worst);
    must(n == 7u * SR && m == n && worst == 0.0, "the kick's knobs reach WHY STILL HERE");
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.0f, &x, &n);
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 1.0f, &y, &m);
    /* the oscillator's phase is where the last ordinary bleep left it: compare levels, 50 ms at a time */
    for (worst = 0, i = 4u * SR; i + 2205u <= n && i + 2205u <= m; i += 2205u) {
        double a = 0, b = 0;
        uint32_t j;
        for (j = 0; j < 2205u; j++) { a += (double)x[i + j] * x[i + j]; b += (double)y[i + j] * y[i + j]; }
        if ((d = fabs(sqrt(a) - sqrt(b)) / (sqrt(a) + sqrt(b) + 1e-3)) > worst) worst = d;
    }
    printf("  CRYING IN ALGORITHMS, the bleep's knobs at 0 and at 1, from its third bar: 50 ms levels differ by at most %.3f\n", worst);
    /* the phase alone gives 0.01 to 0.14, by the seed; a knob that reached the phrase would give far more */
    must(n == 7u * SR && m == n && worst < 0.25, "the bleep's knobs reach CRYING IN ALGORITHMS");
}

/* a set that bleeds in (tm_bleed): the same in any block size, the tempo moves only on a one and a little at a time, a
 * choice changes on a one, every knob arrives, a hand's knob stays the hand's, and STOP lands the rest at once */
static void t_bleed(void)
{
    static float l[256], rr[256];
    uint32_t hash[2] = { 0, 0 }, armed = (uint32_t)(30.3 * SR), hand = 38u * SR, landed = 0;
    int k, off_one = 0, big = 0, beat_off = 0;
    printf("bleed\n");
    for (k = 0; k < 2; k++) {
        uint32_t done = 0, total = 70u * SR, h = 2166136261u;
        int block = k ? 64 : 256, i, staged = 0, handed = 0;
        memset(space, 0, sizeof space);
        tm_init(&e, SR, 3);
        tm_space(&e, space, TM_SPACE_FLOATS);
        tm_set(&e, TM_P_TEMPO, 0.0f);
        while (done < total) {
            int n = total - done < (uint32_t)block ? (int)(total - done) : block;
            uint32_t s0 = e.step;
            float t0 = e.par[TM_P_TEMPO], b0 = e.par[TM_P_BEAT];
            if (!staged && done >= armed) {
                for (i = 0; i < TM_NPARAM; i++) tm_stage(&e, i, e.par[i]);
                tm_stage(&e, TM_P_TEMPO, 1.0f);
                tm_stage(&e, TM_P_BEAT, 0.9f);
                tm_stage(&e, TM_P_REVERB, 0.9f);
                tm_stage(&e, TM_P_UNZ, 1.0f);
                tm_bleed(&e, 16);
                staged = 1;
            } else if (!staged && armed - done < (uint32_t)n)
                n = (int)(armed - done);
            if (staged && !handed && done < hand && hand - done < (uint32_t)n)
                n = (int)(hand - done);
            if (staged && !handed && done >= hand) {
                tm_set(&e, TM_P_REVERB, 0.2f);
                handed = 1;
            }
            if (!k) n = 1;                   /* a sample at a time: every change is seen at its step */
            tm_render(&e, l, rr, n);
            if (!k && staged) {
                if (e.par[TM_P_TEMPO] != t0) {
                    if (e.step == s0 || (e.step - 1u) % 16u) off_one++;
                    if (fabsf(e.par[TM_P_TEMPO] - t0) > 0.1001f) big++;
                }
                if (e.par[TM_P_BEAT] != b0 && (e.step == s0 || (e.step - 1u) % 16u)) beat_off++;
                if (!landed && !e.x_on) landed = done;
            }
            for (i = 0; i < n; i++)
                h = (h ^ (uint16_t)(int16_t)lrintf(l[i] * 30000.0f)) * 16777619u;
            done += (uint32_t)n;
        }
        hash[k] = h;
        if (!k) {
            must(!e.x_on && e.par[TM_P_TEMPO] == 1.0f && e.par[TM_P_BEAT] == 0.9f && e.par[TM_P_UNZ] == 1.0f, "a knob of the set did not arrive");
            must(e.par[TM_P_REVERB] == 0.2f, "the crossing took a knob back from a hand");
        }
    }
    printf("  armed at 30.30 s, all of it there at %.2f s; tempo moved off a one %d times, by more than a tenth %d; BEAT off a one %d; blocks of 1 and 64: %08x %08x\n",
           (double)landed / SR, off_one, big, beat_off, hash[0], hash[1]);
    must(landed > armed + 20u * SR, "sixteen bars were over in less than twenty seconds");
    must(off_one == 0 && big == 0, "the tempo moved off a one, or in a jump");
    must(beat_off == 0, "a choice changed off a one");
    must(hash[0] == hash[1], "the crossing differs with the block size");
    for (k = 0; k < TM_NPARAM; k++) tm_stage(&e, k, e.par[k]);
    tm_stage(&e, TM_P_TEMPO, 0.2f);
    tm_bleed(&e, 8);
    tm_render(&e, l, rr, 256);
    tm_run(&e, 0);
    must(!e.x_on && e.par[TM_P_TEMPO] == 0.2f, "a crossing did not land at STOP");
    tm_stage(&e, TM_P_TEMPO, 0.6f);          /* stopped: at once */
    tm_bleed(&e, 8);
    must(!e.x_on && e.par[TM_P_TEMPO] == 0.6f, "stopped, a set did not land at once");
}

/* the temper: it builds, the kick gets children, it loses it (a bar of nothing), tender bars without a kick follow, it
 * comes back with THE WALL, and the next fit comes sooner. With the knob at 0 none of it */
static void t_temper(void)
{
    static float l[256], rr[256];
    uint32_t done = 0, total = 16u * 60u * SR, fit[4] = { 0, 0, 0, 0 }, back = 0, kicks_tender = 0, eco_bars = 0, lastbar = 0;
    int nfit = 0, tender_bars = 0;
    double hush_peak = 0;
    tm_event ev;
    printf("temper\n");
    memset(space, 0, sizeof space);
    temper0 = 1.0f;
    tm_init(&e, SR, 3);
    temper0 = 0.0f;
    tm_space(&e, space, TM_SPACE_FLOATS);
    tm_set(&e, TM_P_DROPS, 0.0f);
    while (done < total && nfit < 3) {
        int i, hush = e.hush;
        tm_render(&e, l, rr, 256);
        if (e.step / 16u != lastbar) { lastbar = e.step / 16u; if (e.eco) eco_bars++; }
        if (hush && e.hush && e.step % 16u > 8u)
            for (i = 0; i < 256; i++) if (fabs(l[i]) > hush_peak) hush_peak = fabs(l[i]);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_FIT && nfit < 4) { fit[nfit++] = ev.t; if (nfit == 1) tender_bars = ev.b; }
            if (ev.type == TM_EV_WALL && ev.a == 6 && !back) back = ev.t;
            if (ev.type == TM_EV_KICK && nfit == 1 && !back) kicks_tender++;
        }
        done += 256u;
    }
    printf("  fits at %.1f, %.1f, %.1f min; the first: %d tender bars, back at %.1f min; kicks in them %u; peak in the bar of nothing's second half %.3f; bars with children %u\n",
           fit[0] / (60.0 * SR), fit[1] / (60.0 * SR), fit[2] / (60.0 * SR), tender_bars, back / (60.0 * SR), kicks_tender, hush_peak, eco_bars);
    must(nfit == 3, "it did not lose its temper three times in sixteen minutes at full TEMPER");
    must(back > fit[0] && kicks_tender == 0, "a kick in the tender bars, or it never came back");
    must(hush_peak < 0.02, "the bar of nothing was not nothing");
    must(fit[2] - fit[1] < fit[0], "the third fit did not come sooner than the first");
    must(eco_bars > 20, "the kick had no children");
    {                                        /* and with it on, the same in any block size */
        uint32_t h[2];
        int k, i;
        for (k = 0; k < 2; k++) {
            int block = k ? 64 : 256;
            memset(space, 0, sizeof space);
            temper0 = 1.0f;
            tm_init(&e, SR, 3);
            temper0 = 0.0f;
            tm_space(&e, space, TM_SPACE_FLOATS);
            h[k] = 2166136261u;
            for (done = 0; done < 300u * SR; done += (uint32_t)block) {
                if (300u * SR - done < (uint32_t)block) block = (int)(300u * SR - done);
                tm_render(&e, l, rr, block);
                for (i = 0; i < block; i++) h[k] = (h[k] ^ (uint16_t)(int16_t)lrintf(l[i] * 30000.0f)) * 16777619u;
            }
        }
        printf("  five minutes with it on, blocks of 256 and 64: %08x %08x\n", h[0], h[1]);
        must(h[0] == h[1], "the temper differs with the block size");
    }
}

/* the arranger: never more voices in than DENSITY allows, it gets down to the bones, every voice has its turn, and the
 * same in any block size */
static void t_cast(void)
{
    static float l[256], rr[256];
    uint32_t h[2] = { 0, 0 }, total = 30u * 60u * SR, done;
    int k, i, most = 0, bones = 0, seen = 0, moves = 0;
    tm_event ev;
    printf("cast\n");
    for (k = 0; k < 2; k++) {
        int block = k ? 64 : 256;
        uint32_t len = k ? 300u * SR : total;
        memset(space, 0, sizeof space);
        cast0 = 0;
        tm_init(&e, SR, 3);
        cast0 = 1;
        tm_space(&e, space, TM_SPACE_FLOATS);
        h[k] = 2166136261u;
        for (done = 0; done < len; done += (uint32_t)block) {
            if (len - done < (uint32_t)block) block = (int)(len - done);
            if (done < 300u * SR && 300u * SR - done < (uint32_t)block) block = (int)(300u * SR - done);
            tm_render(&e, l, rr, block);
            if (done < 300u * SR)
                for (i = 0; i < block; i++) h[k] = (h[k] ^ (uint16_t)(int16_t)lrintf(l[i] * 30000.0f)) * 16777619u;
            while (tm_poll(&e, &ev))
                if (!k && ev.type == TM_EV_CAST) {
                    int n = 0;
                    moves++;
                    for (i = 0; i < TM_NV; i++) n += e.cast >> i & 1;
                    if (n > most) most = n;
                    if (!e.cast) bones++;
                    seen |= e.cast;
                }
        }
    }
    printf("  thirty minutes: %d moves, at most %d voices over the bones, down to the bones %d times, voices that had a turn %02x; blocks of 256 and 64: %08x %08x\n",
           moves, most, bones, seen, h[0], h[1]);
    must(most <= 3, "more than three voices over the bones at the default DENSITY");
    must(bones >= 2, "it never got down to the bones");
    must((seen & 0x7c) == 0x7c, "a voice never had its turn");
    must(h[0] == h[1], "the arranger differs with the block size");
}

/* the arranger's sections: all four come, each on a 16-bar line, never more voices than the section's budget, a voice that
 * left rests before it returns, and the bleep's motif is repeated far more often than it changes */
static void t_sec(void)
{
    static float l[64], rr[64];
    static const int BUDGET[TM_NSEC] = { 0, 2, 3, 1 };
    uint32_t total = 60u * 60u * SR, done, left_at[TM_NV];
    int i, seen = 0, off_line = 0, over = 0, early = 0, nsec = 0, same = 0, calls = 0, last_bar = -1, sec_at = 0;
    uint8_t pst[6], pno[6], pn = 0;
    tm_event ev;
    printf("sec\n");
    memset(space, 0, sizeof space);
    memset(left_at, 0, sizeof left_at);
    cast0 = 0;
    tm_init(&e, SR, 5);
    cast0 = 1;
    tm_space(&e, space, TM_SPACE_FLOATS);
    for (done = 0; done < total; done += 64u) {
        int bar;
        tm_render(&e, l, rr, 64);
        bar = (int)(e.step / 16u);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_SEC) {
                nsec++;
                seen |= 1 << ev.a;
                if (((e.step - 1u) & 15u) != 0u) off_line++;
                sec_at = bar;
            }
            if (ev.type == TM_EV_CAST && ev.a < TM_NV) {
                int n = 0;
                for (i = TM_V_PAD; i < TM_NV; i++) n += e.cast >> i & 1;
                if (ev.b && bar - sec_at > 0 && n > BUDGET[e.sec]) over++;
                if (ev.b && left_at[ev.a] && bar - (int)left_at[ev.a] < 16) early++;
                if (!ev.b) left_at[ev.a] = (uint32_t)bar;
            }
        }
        if (bar != last_bar && e.mo_bar == 1) {
            int k, eq = pn == e.mo_n;
            for (k = 0; eq && k < e.mo_n; k++) eq = pst[k] == e.mo_step[k] && pno[k] == e.mo_note[k];
            calls++;
            same += eq;
            pn = e.mo_n;
            for (k = 0; k < 6; k++) { pst[k] = e.mo_step[k]; pno[k] = e.mo_note[k]; }
        }
        if (e.mo_bar == 1) last_bar = bar;
    }
    printf("  an hour: %d sections (%x seen), %d off a 16-bar line, %d entries over the budget, %d back before resting; the motif the same as the call before %d of %d times\n",
           nsec, seen, off_line, over, early, same, calls);
    must(seen == 0xf, "a section never came");
    must(off_line == 0, "a section changed off a 16-bar line");
    must(over == 0, "a section let in more voices than its budget");
    must(early == 0, "a voice came back before it had rested");
    must(calls > 50 && same * 10 >= calls * 6, "the motif changes more often than it repeats");
}

/* a staged set (a vibe): nothing of it is heard before the one, no kick in the fill, the echo empty when it lands,
 * and the same in any block size */
static void t_swap(void)
{
    static float l[256], rr[256], dl[256];
    uint32_t hash[2] = { 0, 0 }, wall_at = 0, armed = (uint32_t)(30.3 * SR);
    int k, kicks_in_fill = 0, early = 0;
    double echo_after = 0;
    printf("swap\n");
    for (k = 0; k < 2; k++) {
        uint32_t done = 0, total = 40u * SR, h = 2166136261u;
        int block = k ? 64 : 256, i, staged = 0;
        tm_event ev;
        memset(space, 0, sizeof space);
        tm_init(&e, SR, 3);
        tm_space(&e, space, TM_SPACE_FLOATS);
        tm_set(&e, TM_P_DELAY, 0.8f);
        e.tap[TM_TAP_DELAY] = dl;
        while (done < total) {
            int n = total - done < (uint32_t)block ? (int)(total - done) : block;
            if (!staged && done >= armed) {
                for (i = 0; i < TM_NPARAM; i++) tm_stage(&e, i, e.par[i]);
                tm_stage(&e, TM_P_TEMPO, 1.0f);
                tm_stage(&e, TM_P_TIME, 0.0f);
                tm_swap(&e);
                staged = 1;
            } else if (!staged && armed - done < (uint32_t)n)
                n = (int)(armed - done);
            tm_render(&e, l, rr, n);
            if (staged && !wall_at && e.swap && e.par[TM_P_TEMPO] != 0.4f) early = 1;
            while (tm_poll(&e, &ev)) {
                if (!k && ev.type == TM_EV_WALL && ev.a == 5 && !wall_at) wall_at = ev.t;
                if (!k && ev.type == TM_EV_KICK && staged && !wall_at && ev.t > armed) kicks_in_fill++;
            }
            for (i = 0; i < n; i++) {
                uint32_t t = done + (uint32_t)i;
                h = (h ^ (uint16_t)(int16_t)lrintf(l[i] * 30000.0f)) * 16777619u;
                if (!k && wall_at && t >= wall_at && t < wall_at + SR / 50u && fabs(dl[i]) > echo_after) echo_after = fabs(dl[i]);
            }
            done += (uint32_t)n;
        }
        hash[k] = h;
        if (!k) must(e.par[TM_P_TEMPO] == 1.0f && e.par[TM_P_TIME] == 0.0f && !e.swap, "the staged knobs did not land");
    }
    printf("  armed at 30.30 s, landed at %.2f s; kicks in the fill %d; the echo's peak in the 20 ms after %.2g; blocks of 256 and 64: %08x %08x\n",
           (double)wall_at / SR, kicks_in_fill, echo_after, hash[0], hash[1]);
    must(wall_at > armed && wall_at - armed < 2u * SR + SR / 5u, "the set did not land within a bar");
    must(kicks_in_fill == 0 && !early, "something of the set, or a kick, was heard before the one");
    must(echo_after < 1e-4, "the echo was not empty when the set landed");
    must(hash[0] == hash[1], "the swap differs with the block size");
    for (k = 0; k < TM_NPARAM; k++) tm_stage(&e, k, e.par[k]);       /* stopped in the fill: it lands at once */
    tm_stage(&e, TM_P_TEMPO, 0.2f);
    tm_swap(&e);
    tm_run(&e, 0);
    must(!e.swap && e.par[TM_P_TEMPO] == 0.2f, "a set staged before STOP did not land");
}

/* each voice's modulator: with depth it moves the sound, and its rate, target and shape each change what it does */
static void t_mod(void)
{
    int v, k;
    for (v = 0; v < TM_NV; v++) {
        uint32_t h[5];
        for (k = 0; k < 5; k++) {
            run_init(&A, 2, 90);
            A.par[TM_P_DENSITY] = 0.9f;
            A.par[TM_PV(v, TM_VP_DEPTH)] = k ? 1.0f : 0.0f;
            A.par[TM_PV(v, TM_VP_TARGET)] = v == TM_V_TICK ? 0.5f : 0.36f;
            if (k == 2) A.par[TM_PV(v, TM_VP_RATE)] = 0.9f;
            if (k == 3) A.par[TM_PV(v, TM_VP_TARGET)] = 0.64f;      /* the master filter */
            if (k == 4) A.par[TM_PV(v, TM_VP_SHAPE)] = 0.9f;
            add(&A, 1.0, 3, TM_A_SEED, TM_V_TICK, 0);   /* the tick is in */
            run(&A);
            h[k] = A.hash;
            must(A.bad == 0 && A.peak < 0.9001, "a modulator breaks the level");
        }
        printf("  %s: off %08x, on %08x, faster %08x, another target %08x, steps %08x\n", tm_par_name(TM_PV(v, 0)), h[0],
               h[1], h[2], h[3], h[4]);
        must(h[1] != h[0] && h[2] != h[1] && h[4] != h[1], "a modulator's depth, rate or shape does nothing");
        must(h[3] != h[1], "a modulator's target does nothing");
    }
}

/* a voice's own knob: its stem with the knob at 0 and at 1 (the other voices of the same stem silent) */
static void t_vknob(int p)
{
    static const int TAP[TM_NV] = { TM_TAP_KICK, TM_TAP_SUB, TM_TAP_PAD, TM_TAP_MID, TM_TAP_TOP, TM_TAP_TOP, TM_TAP_TOP };
    int v = (p - TM_P_VOICE) / TM_VP_N, w = (p - TM_P_VOICE) % TM_VP_N, k, o;
    double lvl[2] = { 0, 0 }, zc[2] = { 0, 0 }, dist = 0;
    uint32_t seed, h[2] = { 0, 0 };
    for (seed = 1; seed <= 2; seed++)
        for (k = 0; k < 2; k++) {
            run_t *r = k ? &B : &A;
            run_init(r, seed, 300);
            r->par[TM_P_DENSITY] = 0.9f;
            r->par[TM_P_ARC] = 1.0f;
            for (o = TM_P_STAB; o <= TM_P_DOOM; o++)     /* the floor's and the world's voices share these stems */
                r->par[o] = 0.0f;
            r->par[TM_P_ROLL] = 0.0f;
            for (o = TM_V_BLEEP; o <= TM_V_TICK; o++)
                if (v >= TM_V_BLEEP && o != v) r->par[TM_PV(o, TM_VP_LEVEL)] = 0.0f;
            r->par[p] = (float)k;
            run(r);
            lvl[k] += r->stem_db[TAP[v]] / 2;
            zc[k] += r->zc[TAP[v]] / 2;
            h[k] ^= r->hash;
            if (k) dist += env_dist(&A, &B) / 2;
        }
    printf("  %-12s its stem: %.1f dB and %.0f crossings a second at 0, %.1f dB and %.0f at 1; the output's levels differ by %.3f\n",
           PAR_NAME(p), lvl[0], zc[0], lvl[1], zc[1], dist);
    if (w == TM_VP_LEVEL)
        must(v == TM_V_SUB ? lvl[1] > lvl[0] + 8.0      /* the sub's stem keeps the kick's rumble */
                           : lvl[0] < -45.0 && lvl[1] > lvl[0] + 12.0, "level at 0 is not silence, or at 1 not sound");
    else if (w == TM_VP_ENV)
        must(fabs(lvl[1] - lvl[0]) > 1.0 || dist > 0.02, "the envelope's two ends are alike");
    else
        must(zc[1] > (v == TM_V_SUB ? 1.05 : 1.1) * zc[0] || fabs(lvl[1] - lvl[0]) > 2.0, "tune or tone: neither higher nor brighter at 1");
}

/* four hours: the level at the end is the level at the start, nothing non-finite */
static void t_long(void)
{
    run_init(&A, 1, 14400);              /* the arc at 25 minutes: the itch comes, gives up and comes again */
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
            if (p == TM_P_PLUCK) r->par[TM_P_ROLL] = 1.0f;
            if (p == TM_P_CLAP || p == TM_P_SIREN || p == TM_P_WIND) r->par[TM_P_UNZ] = 0.0f;    /* it fills the top stem */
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
            case TM_P_ROLL: case TM_P_PLUCK: m = r->zc[TM_TAP_SUB]; what = "crossings a second in the sub's stem"; break;
            case TM_P_RUMBLE: m = r->stem_db[TM_TAP_RUMBLE]; what = "the rumble's level (dB)"; break;
            case TM_P_UNZ: m = r->stem_db[TM_TAP_TOP]; what = "the top's level (dB)"; break;
            case TM_P_TEMPO: m = r->nev[TM_EV_KICK]; what = "kicks"; break;
            case TM_P_DRIVE: m = r->rms_db; what = "the level (dB)"; break;
            case TM_P_STAB: m = r->stem_db[TM_TAP_MID]; what = "the middle's level (dB)"; break;
            case TM_P_CLAP: case TM_P_SIREN: case TM_P_WIND: m = r->stem_db[TM_TAP_TOP]; what = "the top's level (dB)"; break;
            case TM_P_CLANG: m = r->stem_db[TM_TAP_DELAY]; what = "the delay's level (dB)"; break;
            case TM_P_DOOM: m = r->stem_db[TM_TAP_PAD]; what = "the pad stem's level (dB)"; break;
            case TM_P_HITS_KICK: case TM_P_RAT_KICK: m = r->nev[TM_EV_KICK]; what = "kicks"; break;
            case TM_P_HITS_HATS: case TM_P_RAT_HATS: m = (double)e.hats; what = "hats played"; break;
            case TM_P_HITS_STAB: case TM_P_RAT_STAB: m = r->stem_db[TM_TAP_MID]; what = "the middle's level (dB)"; break;
            case TM_P_HITS_BLEEP: m = r->nev[TM_EV_BLEEP]; what = "bleeps"; break;
            case TM_P_RAT_ROLL: m = r->zc[TM_TAP_SUB]; what = "crossings a second in the sub's stem"; break;
            }
            if (k) hi += m / 2; else lo += m / 2;
            if (k) dist += env_dist(&A, &B) / 2;
            if (k) dist2 += env2_dist(&A, &B) / 2;
        }
    printf("  %-8s %s: %.2f at 0, %.2f at 1; levels differ by %.3f, middle and top by %.3f\n", PAR_NAME(p), what, lo,
           hi, dist, dist2);
    /* a measure in dB must move by 3; a count or a mean by a tenth of itself */
    step = strstr(what, "dB") ? 3.0 : 0.1 * (fabs(lo) > fabs(hi) ? fabs(lo) : fabs(hi)) + 1e-6;
    if (p >= TM_P_TEMPO && p < TM_P_VOICE) {     /* the floor and the world share their stems: any of the three will do */
        must(hi > lo + 0.3 || dist > 0.02 || dist2 > 0.05, "the knob moves nothing that can be measured");
        return;
    }
    if (p == TM_P_DELAY) step = 2.0;
    if (p == TM_P_SWING)
        must(dist2 > 0.05, "swing moves nothing that can be measured");
    else
        must(up ? hi > lo + step : lo > hi + step, "the knob's measure did not move the way its name says");
    if (p == TM_P_DELAY || p == TM_P_RETURN)     /* echoes are rare: what counts is that they are there at all */
        must(hi > -42.0, "the delay is too quiet to hear with the knob up");
    else if (p == TM_P_RUMBLE)
        must(hi > -26.0 && lo < -80.0, "the rumble at 1 is not loud, or at 0 not gone");
    else if (p != TM_P_SYMMETRY && p != TM_P_PLUCK)    /* left against right, or brighter, is not in a level */
        must(dist > 0.02 || dist2 > 0.05, "the knob's two ends sound alike");
}

/* the sends, SPACE 2 and the arp: the same seed with the knob at 0 and at 1, and the stem or the count that should move */
/* a voice's own knobs (EDIT's second page): its two ends must sound different, in its own stem or in the whole */
static void t_dknob(int p)
{
    static const int TAP[TM_NV] = { TM_TAP_KICK, TM_TAP_SUB, TM_TAP_PAD, TM_TAP_MID, TM_TAP_TOP, TM_TAP_TOP, TM_TAP_TOP };
    int v = (p - TM_P_DEEP) / 4, k, o;
    double m[2] = {0, 0}, z[2] = {0, 0}, sd[2] = {0, 0}, dist;
    for (k = 0; k < 2; k++) {
        run_t *r = k ? &B : &A;
        run_init(r, 1, v == TM_V_TICK ? 420 : 180);      /* the tick plays with the itch, late in the arc */
        r->par[TM_P_DENSITY] = 0.9f;
        r->par[TM_P_ARC] = 1.0f;
        if (v >= TM_V_BLEEP)             /* the pad and the chord would fill the sides */
            r->par[TM_PV(TM_V_PAD, TM_VP_LEVEL)] = r->par[TM_PV(TM_V_CHORD, TM_VP_LEVEL)] = 0.0f;
        for (o = TM_P_STAB; o <= TM_P_DOOM; o++)     /* the floor's and the world's voices share these stems */
            r->par[o] = 0.0f;
        r->par[TM_P_ROLL] = 0.0f;
        for (o = TM_V_BLEEP; o <= TM_V_TICK; o++)
            if (v >= TM_V_BLEEP && o != v) r->par[TM_PV(o, TM_VP_LEVEL)] = 0.0f;
        if (v == TM_V_BLEEP) { r->par[TM_P_ARP] = 0.3f; r->par[TM_P_ARATE] = 1.0f; }
        if (v == TM_V_HATS) r->par[TM_P_HITS_HATS] = 1.0f;
        if (v == TM_V_PAD && p != TM_DP(TM_V_PAD, 3)) r->par[TM_PV(TM_V_PAD, TM_VP_LEVEL)] = 0.0f;      /* so the swell has somewhere to go */
        if (p == TM_DP(TM_V_TICK, 0)) r->par[TM_DP(TM_V_TICK, 1)] = 1.0f;      /* a ratio is heard only with some index */
        r->par[p] = (float)k;
        add(r, 1.0, 3, TM_A_SEED, TM_V_TICK, 0);
        if (v == TM_V_SUB)               /* the sub moves rarely: scattered, it looks for a new place every bar (GLIDE needs a move) */
            for (o = 0; o < 8; o++) add(r, 15.0 + 20.0 * o, 3, TM_A_DUST, TM_V_SUB, 0);
        if (v == TM_V_PAD && p != TM_DP(TM_V_PAD, 3)) { add(r, 30.0, 1, TM_PV(TM_V_PAD, TM_VP_LEVEL), 0, 1.0f); add(r, 90.0, 1, TM_PV(TM_V_PAD, TM_VP_LEVEL), 0, 0.0f); }
        run(r);
        m[k] = r->stem_db[TAP[v]];
        z[k] = r->zc[TAP[v]];
        sd[k] = r->side_db;
    }
    dist = env_dist(&A, &B);
    printf("  %-12s its stem: %.2f dB at 0, %.2f at 1; crossings %.0f and %.0f; the sides %.2f and %.2f dB; levels differ by %.4f\n",
           PAR_NAME(p), m[0], m[1], z[0], z[1], sd[0], sd[1], dist);
    must(fabs(m[1] - m[0]) > 0.3 || fabs(z[1] - z[0]) > 0.03 * z[0] || fabs(sd[1] - sd[0]) > 0.3 || dist > 0.004, "the knob's two ends sound alike");
}

/* SCRUNCH's four: the middle stem (where the scrunch is heard) must change between the ends */
static void t_sknob(int p)
{
    double m[2] = {0, 0}, z[2] = {0, 0}, dist;
    int k;
    for (k = 0; k < 2; k++) {
        run_t *r = k ? &B : &A;
        run_init(r, 1, 180);
        r->par[TM_P_DENSITY] = 0.9f;
        r->par[TM_P_ARC] = 1.0f;
        r->par[TM_P_STAB] = 0.8f;
        if (p != TM_P_SCRUNCH) r->par[TM_P_SCRUNCH] = 0.6f;
        if (p == TM_P_SNAP) r->par[TM_P_JUICE] = 0.8f;
        r->par[p] = (float)k;
        add(r, 1.0, 3, TM_A_SEED, TM_V_TICK, 0);
        run(r);
        m[k] = r->stem_db[TM_TAP_MID];
        z[k] = r->zc[TM_TAP_MID];
    }
    dist = env_dist(&A, &B);
    printf("  %-11s the middle: %.2f dB at 0, %.2f at 1; crossings %.0f and %.0f; levels differ by %.4f\n", PAR_NAME(p), m[0], m[1], z[0], z[1], dist);
    must(fabs(m[1] - m[0]) > 0.3 || fabs(z[1] - z[0]) > 0.05 * z[0] || dist > 0.01, "the knob's two ends sound alike");
}

static void t_xknob(int p)
{
    double m[2] = {0, 0}, z[2] = {0, 0}, dist;
    const char *what = "the delay's level (dB)";
    int k;
    for (k = 0; k < 2; k++) {
        run_t *r = k ? &B : &A;
        run_init(r, 1, 180);
        r->par[TM_P_DENSITY] = 0.8f;
        r->par[TM_P_ARC] = 0.0f;
        if (p > TM_P_ARP) r->par[TM_P_ARP] = 0.3f;
        if (p >= TM_P_ARP) r->par[TM_P_UNZ] = 0.0f;       /* the arp is counted by the top stem's crossings: the unz is noise there */
        r->par[p] = (float)k;
        add(r, 1.0, 3, TM_A_SEED, TM_V_TICK, 0);
        run(r);
        m[k] = r->stem_db[TM_TAP_DELAY];
        z[k] = r->zc[TM_TAP_DELAY];
        if ((p >= TM_P_CAVE && p < TM_P_TIME) || p == TM_P_FXDUCK || p == TM_P_WET) { m[k] = r->stem_db[TM_TAP_CAVERN]; what = "the cavern's level (dB)"; }
        if (p >= TM_P_ARP) { m[k] = r->nev[TM_EV_BLEEP]; z[k] = r->zc[TM_TAP_TOP]; what = "bleeps"; }
        if (p == TM_P_BEAT) { m[k] = r->nev[TM_EV_KICK]; z[k] = r->zc[TM_TAP_KICK]; what = "kicks"; }
        if (p == TM_P_BASS) { m[k] = r->stem_db[TM_TAP_SUB]; z[k] = r->zc[TM_TAP_SUB]; what = "the sub stem's level (dB)"; }
    }
    dist = env_dist(&A, &B);
    printf("  %-11s %s: %.2f at 0, %.2f at 1; crossings %.0f and %.0f; levels differ by %.4f\n", PAR_NAME(p), what, m[0], m[1], z[0], z[1], dist);
    if (p == TM_P_TIME || p == TM_P_ETONE || p == TM_P_ARANGE)
        must(fabs(z[1] - z[0]) > 0.004 * z[0] || fabs(m[1] - m[0]) > 0.15 || dist > 0.01, "the knob's two ends sound alike");
    else if (p == TM_P_FXDUCK)
        must(m[0] > m[1] + 0.3, "the duck does not push the space down");
    else if (p == TM_P_TEMPER)
        must(dist > 0.01, "the temper's two ends sound alike");       /* what it does is in the check \"temper\" */
    else if (p >= TM_P_ARP)
        must(m[1] > 1.3 * m[0] + 4, "no more bleeps with the knob up");
    else
        must(m[1] > m[0] + 0.05 || fabs(z[1] - z[0]) > 0.05 * z[0], "the send's stem is no louder with the knob up");    /* bleeps, hats and ticks are short and few */
}

int main(int argc, char **argv)
{
    static const struct { const char *name; void (*fn)(void); } T[] = {
        { "determinism", t_determinism }, { "arc", t_arc }, { "itch", t_itch }, { "never", t_never },
        { "calls", t_calls }, { "touch", t_touch }, { "agents", t_agents }, { "corners", t_corners },
        { "gives", t_gives }, { "kept", t_kept }, { "swap", t_swap }, { "bleed", t_bleed }, { "temper", t_temper }, { "cast", t_cast }, { "sec", t_sec }, { "mod", t_mod }, { "speed", t_speed }, { "long", t_long },
    };
    const char *name = argc > 1 ? argv[1] : "list";
    unsigned i;
    if (!strcmp(name, "list")) {
        for (i = 0; i < sizeof T / sizeof T[0] - 1; i++)     /* "long" only when asked for */
            printf("%s\n", T[i].name);
        for (i = 0; i < TM_NPARAM; i++)          /* a voice's modulator knobs are in "mod" */
            if (i < TM_P_VOICE || i >= TM_P_X || (i - TM_P_VOICE) % TM_VP_N < 4)
                printf("knob:%s\n", PAR_NAME(i));
        return 0;
    }
    printf("%s\n", name);
    if (!strncmp(name, "knob:", 5)) {
        for (i = 0; i < TM_NPARAM; i++)
            if (!strcmp(name + 5, PAR_NAME(i)))
                break;
        if (i == TM_NPARAM) { fprintf(stderr, "no knob %s\n", name + 5); return 2; }
        if (i >= TM_P_SCRUNCH) t_sknob((int)i); else if (i >= TM_P_DEEP) t_dknob((int)i); else if (i >= TM_P_X) t_xknob((int)i); else if (i >= TM_P_VOICE) t_vknob((int)i); else t_knob((int)i);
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
