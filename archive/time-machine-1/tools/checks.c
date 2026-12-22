/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the engine's checks, on the desktop: what can be said about the sound without ears.
 *   checks NAME      one of: determinism arc itch never calls touch agents corners long speed, or knob:NAME
 *   checks list      the names, one a line (make check runs them side by side)
 * Each prints what it measured and ends with "ok" or "FAILED: why" (exit 1). Simulated time runs as fast as the
 * machine renders: half an hour of arc takes a few seconds. */
#include "tm_core.h"
#include "tm_defaults.h"
#include "../vibes.h"
/* the temper changes every long run: the checks of other things run without it, and "temper" checks it */
static float temper0 = 0.0f;
static int cast0 = 1;                    /* and without the arranger: every voice is in */
static int wx0 = 1;                      /* and without the weather: no walk, no tension, no entrance moves a knob */
/* a guard (the pad's, the middle's: a filter blew up and was emptied) leaves no trace in the output: every check counts
 * them, and wants 0 */
static uint32_t guards;
#define tm_init(e, sr, seed) (guards += (e)->bad_n, tm_init(e, sr, seed), tm_set(e, TM_P_TEMPER, temper0), \
                              (e)->cast_free = (uint8_t)cast0, (e)->wx_free = (uint8_t)wx0)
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
    double lo_db, hi_db;                 /* the master under 100 Hz and over 2 kHz (24 dB an octave, as tools/unattended.py cuts them) */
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

/* a 2nd-order Butterworth, low-pass or high-pass at hz: two in a row are the bands tools/unattended.py measures */
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } biquad;
static void bq_set(biquad *q, double hz, int high)
{
    double w = 2.0 * 3.14159265358979 * hz / SR, c = cos(w), al = sin(w) / 1.41421356, a0 = 1.0 + al;
    memset(q, 0, sizeof *q);
    q->b0 = (high ? 1.0 + c : 1.0 - c) / 2.0 / a0;
    q->b1 = (high ? -(1.0 + c) : 1.0 - c) / a0;
    q->b2 = q->b0;
    q->a1 = -2.0 * c / a0;
    q->a2 = (1.0 - al) / a0;
}
static double bq_run(biquad *q, double x)
{
    double y = q->b0 * x + q->b1 * q->x1 + q->b2 * q->x2 - q->a1 * q->y1 - q->a2 * q->y2;
    q->x2 = q->x1; q->x1 = x; q->y2 = q->y1; q->y1 = y;
    return y;
}

static void run(run_t *r)
{
    static float l[256], rr[256], tap[TM_NTAP][256];
    uint32_t total = (uint32_t)r->secs * SR, done = 0, at[MAXACT];
    double sum = 0, sq[TM_NTAP] = { 0 }, hf = 0, side = 0, alive = 0, st_sum[4] = { 0 }, st_sq[4] = { 0 }, move = 0, vel = 0;
    double env_sq = 0, env2_sq = 0, lo_sq = 0, hi_sq = 0;
    biquad lo[2], hi[2];
    float hp_l = 0, prev[4] = { 0 }, zprev[TM_NTAP] = { 0 };
    double zc[TM_NTAP] = { 0 };
    int ai = 0, i, c, env_n = 0;
    tm_event ev;

    for (i = 0; i < r->nact; i++)
        at[i] = (uint32_t)(r->act[i].t * SR);
    for (i = 0; i < 2; i++) { bq_set(&lo[i], 100.0, 0); bq_set(&hi[i], 2000.0, 1); }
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
            else if (x->kind == 1) { tm_set(&e, x->a, x->v); tm_turned(&e, x->a); }    /* a hand's turn */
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
            {
                double mono = 0.5 * ((double)l[i] + rr[i]), a = bq_run(&lo[1], bq_run(&lo[0], mono)), b = bq_run(&hi[1], bq_run(&hi[0], mono));
                lo_sq += a * a;
                hi_sq += b * b;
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
    r->lo_db = db(lo_sq / total);
    r->hi_db = db(hi_sq / total);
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
    /* a ten-minute arc: the itch from 8:48 (0.88 of it), whole at 10:00, and at 10:37 it would give up */
    run_init(&A, 3, 840);
    A.par[TM_P_ARC] = 0.0f;
    add(&A, 630.0, 0, 0, 0, 0);
    run(&A);
    printf("  itch at 1:00 %.2f, 8:30 %.2f, 9:24 %.2f, 10:20 %.2f, 10:29 %.2f; after the touch at 10:30: +3 s %.2f, +6 s %.2f, +12 s %.2f\n",
           A.itch_at[60], A.itch_at[510], A.itch_at[564], A.itch_at[620], A.itch_at[629], A.itch_at[633],
           A.itch_at[636], A.itch_at[642]);
    printf("  tick off the grid (16ths) at 10:29 %.2f, 30 s after the touch %.2f; touches %d\n", A.off_at[629],
           A.off_at[660], A.nev[TM_EV_TOUCH]);
    must(A.phase_at[60] == TM_PH_FIDGET, "not FIDGET at 1:00");
    must(A.phase_at[300] == TM_PH_SETTLE || A.phase_at[300] == TM_PH_CALL, "not SETTLE at 5:00");
    must(A.itch_at[510] < 0.02f, "itch before its time");
    must(A.itch_at[564] > 0.3f && A.itch_at[564] < 0.7f, "itch not half way at 9:24");
    must(A.itch_at[620] > 0.95f, "itch not whole at 10:20");
    must(A.phase_at[625] == TM_PH_ITCH || A.phase_at[625] == TM_PH_CALL, "not ITCH at 10:25");
    must(A.itch_at[636] < 0.15f, "itch still there 6 s after a touch");
    must(A.itch_at[642] < 0.02f, "itch still there 12 s after a touch");
    must(A.phase_at[645] == TM_PH_FIDGET || A.phase_at[645] == TM_PH_CALL, "not FIDGET after the touch");
    for (s = 530; s < 629; s++)
        if (A.off_at[s] > 0.02f)
            break;
    must(s < 629, "the tick never left the grid during the itch");
    must(A.off_at[660] == 0.0f, "the tick is still off the grid 30 s after the touch");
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
        A.win[1].from = 1320; A.win[1].to = 1590;    /* the itch: 22:00 to 26:30 (at 26:34 it gives up) */
        run(&A);
        for (i = 0; i < A.n_ev; i++)
            if (A.ev[i].type == TM_EV_BLEEP && A.ev[i].b)
                honks++;
        for (i = 1320; i < 1590; i++)
            if (A.off_at[i] > off)
                off = A.off_at[i];
        printf("  seed %u: settled %.1f dB, itch %.1f dB, peak %.3f; honks %d, tick off by up to %.2f of a 16th, itch at 25:30 %.2f\n",
               seed, win_db(&A, 0), win_db(&A, 1), A.peak, honks, off, A.itch_at[1530]);
        must(win_db(&A, 1) < win_db(&A, 0) + 1.5, "the itch is louder than the settled minutes");
        must(A.peak < 0.9001 && A.bad == 0, "peak or non-finite samples");
        must(honks > 20, "no honking bleep in the itch");
        must(off > 0.3f, "the tick stayed near the grid");
        must(A.itch_at[1530] > 0.97f, "itch not whole at 25:30");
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

/* MATTER (the chord voice's eight kinds): each but VOID is heard in the middle stem and unlike every other (its bands
 * and how its level moves); each of its four (SOUND), and TUNE, ENV, TONE and LEVEL, moves every kind between its ends;
 * VOID is silence whatever strikes it, and a CALL's swell still sounds over it. The machine's chord is struck on top of
 * its own at 2, 12, 22 and 32 s (an agent), so a kind is heard on every run */
#define MT_SECS 40
#define MT_FR (SR / 20)                  /* 50 ms frames */
typedef struct { double db, band[4], mod, zc; float fr[MT_SECS * 20]; int n; } mfeat;     /* the middle stem: level, bands, movement, crossings a second */
/* the engine's names (TM_MK_*), as tm_par_name gives the knobs'; the screen says BEATING, RESONANT, MUTANT (MT_KIND_NAME in app.c) */
static const char *const MK_NAME[TM_MK_N] = { "GHOST", "INTERFERENCE", "RESONATOR", "MUTANT FM", "STRING", "FORMANT", "EROSION", "VOID" };
static float mk_at(int z) { return (float)((2 * z + 1) * 50 / TM_MK_N) * 0.01f; }   /* a place's middle, as the app writes it */

static void matter_feat(int z, int knob, float v, int secs, mfeat *f)
{
    static float l[256], rr[256], tp[256];
    uint32_t done = 0, total = (uint32_t)secs * SR, fn = 0, zc = 0;
    float prev = 0.0f;
    double sq = 0, bs[4] = { 0, 0, 0, 0 }, fsq = 0, m1 = 0, m2 = 0;
    biquad b[6];
    int i, k, nm = 0, ai = 0;
    const double AT[4] = { 2.0, 2.0 + secs / 4.0, 2.0 + secs / 2.0, 2.0 + 3.0 * secs / 4.0 };
    memset(f, 0, sizeof *f);
    bq_set(&b[0], 200.0, 0); bq_set(&b[1], 200.0, 1); bq_set(&b[2], 800.0, 0);
    bq_set(&b[3], 800.0, 1); bq_set(&b[4], 2500.0, 0); bq_set(&b[5], 2500.0, 1);
    memset(space, 0, sizeof space);
    tm_init(&e, SR, 1);
    tm_space(&e, space, TM_SPACE_FLOATS);
    tm_set(&e, TM_PV(TM_V_CHORD, TM_VP_KIND), mk_at(z));
    if (knob >= 0)
        tm_set(&e, knob, v);
    e.tap[TM_TAP_MID] = tp;
    while (done < total) {
        if (ai < 4 && done >= (uint32_t)(AT[ai] * SR)) { tm_agent(&e, TM_A_CHORD, TM_V_CHORD); ai++; }
        tm_render(&e, l, rr, 256);
        { tm_event ev; while (tm_poll(&e, &ev)) ; }
        for (i = 0; i < 256; i++) {
            double x = tp[i], lo, mi, hm, hi;
            lo = bq_run(&b[0], x);
            mi = bq_run(&b[2], bq_run(&b[1], x));
            hm = bq_run(&b[4], bq_run(&b[3], x));
            hi = bq_run(&b[5], x);
            if (done + (uint32_t)i < 2u * SR)
                continue;
            sq += x * x;
            zc += (tp[i] > 0.0f) != (prev > 0.0f);
            prev = tp[i];
            bs[0] += lo * lo; bs[1] += mi * mi; bs[2] += hm * hm; bs[3] += hi * hi;
            fsq += x * x;
            if (++fn == MT_FR) {
                float d = (float)db(fsq / MT_FR);
                if (f->n < MT_SECS * 20) f->fr[f->n++] = d;
                if (d > -80.0f) { m1 += d; m2 += (double)d * d; nm++; }
                fsq = 0; fn = 0;
            }
        }
        done += 256;
    }
    f->db = db(sq / ((secs - 2) * (double)SR));
    f->zc = zc / (double)(secs - 2);
    for (k = 0; k < 4; k++)
        f->band[k] = db(bs[k] / ((secs - 2) * (double)SR)) - f->db;
    f->mod = nm > 1 ? sqrt(fmax(0.0, m2 / nm - (m1 / nm) * (m1 / nm))) : 0.0;
}

/* how far apart two runs sound: the frames' levels where either is heard, mean absolute dB */
static double frame_dist(const mfeat *a, const mfeat *b)
{
    double s = 0;
    int i, n = 0, m = a->n < b->n ? a->n : b->n;
    for (i = 0; i < m; i++)
        if (a->fr[i] > -70.0f || b->fr[i] > -70.0f) {
            s += fabs((double)fmaxf(a->fr[i], -70.0f) - fmaxf(b->fr[i], -70.0f));
            n++;
        }
    return n ? s / n : 0.0;
}

static double kind_dist(const mfeat *a, const mfeat *b)
{
    double s = 0;
    int k;
    for (k = 0; k < 4; k++)
        s += (a->band[k] - b->band[k]) * (a->band[k] - b->band[k]);
    s += 0.25 * (a->db - b->db) * (a->db - b->db) + 0.25 * (a->mod - b->mod) * (a->mod - b->mod);
    return sqrt(s);
}

static int call_kind = -1;               /* call_run: the chord's KIND for the run (-1: as built) */
static void call_run(int call, int castfree, double *all4, double *bar1, int *sec);

static void t_matter(void)
{
    static mfeat F[TM_MK_N], X0, X1;
    static const int VK[4] = { TM_VP_TUNE, TM_VP_ENV, TM_VP_TONE, TM_VP_LEVEL };
    static const char *const VKN[4] = { "TUNE", "ENV", "TONE", "LEVEL" };
    int z, y, k, still = 0, off = 0;
    double worst = 1e9, all = 0;
    for (k = 0; k <= 100; k++) {         /* the app's places (x * 8 / 100 of a knob in hundredths) are the engine's */
        int want = k * TM_MK_N / 100;
        tm_init(&e, SR, 1);
        tm_set(&e, TM_PV(TM_V_CHORD, TM_VP_KIND), (float)k * 0.01f);
        off += tm_kind(&e, TM_V_CHORD) != (want > TM_MK_N - 1 ? TM_MK_N - 1 : want);
    }
    printf("  KIND: %d of 101 knob places read another kind in the engine than on the screen\n", off);
    must(!off, "the engine and the app disagree on MATTER's kind");
    for (z = 0; z < TM_MK_N; z++) {
        matter_feat(z, -1, 0, MT_SECS, &F[z]);
        all += z < TM_MK_VOID ? F[z].db : 0.0;
        printf("  %-12s the middle %6.1f dB; bands under 200 Hz %+5.1f, to 800 %+5.1f, to 2.5k %+5.1f, over %+5.1f; its level moves %.1f dB\n",
               MK_NAME[z], F[z].db, F[z].band[0], F[z].band[1], F[z].band[2], F[z].band[3], F[z].mod);
    }
    printf("  the kinds but VOID: the middle at %.1f dB on average\n", all / (TM_MK_N - 1));
    must(F[TM_MK_VOID].db < -110.0, "VOID is not silent");
    for (z = 0; z < TM_MK_VOID; z++) {
        must(F[z].db > -45.0, "a kind is not heard in the middle");
        for (y = z + 1; y < TM_MK_VOID; y++) {
            double d = kind_dist(&F[z], &F[y]), fd = frame_dist(&F[z], &F[y]);
            if (d < worst) worst = d;
            if (d < 3.0 && fd < 3.0)
                printf("  %s and %s are close: %.1f apart in bands and level, %.1f dB apart frame by frame\n", MK_NAME[z], MK_NAME[y], d, fd);
            must(d >= 3.0 || fd >= 3.0, "two kinds sound alike");
        }
    }
    printf("  the nearest two kinds are %.1f apart (bands, level and its movement, in dB)\n", worst);
    for (z = 0; z < TM_MK_VOID; z++) {   /* every knob of the voice moves every kind */
        char line[512];
        int n = 0;
        n += snprintf(line + n, sizeof line - (size_t)n, "  %-12s", MK_NAME[z]);
        for (k = 0; k < 8; k++) {
            int p = k < 4 ? TM_DP(TM_V_CHORD, k) : TM_PV(TM_V_CHORD, VK[k - 4]);
            double fd, bd = 0;
            int i;
            double zr;
            matter_feat(z, p, 0.0f, 20, &X0);
            matter_feat(z, p, 1.0f, 20, &X1);
            fd = frame_dist(&X0, &X1);
            zr = fabs(X1.zc - X0.zc) / fmax(1.0, fmin(X0.zc, X1.zc));
            for (i = 0; i < 4; i++) bd = fmax(bd, fabs(X0.band[i] - X1.band[i]));
            n += snprintf(line + n, sizeof line - (size_t)n, " %s %.1f/%.1f/%.0f%%", k < 4 ? tm_par_name(p) + 6 : VKN[k - 4], fd, bd, 100.0 * zr);
            if (fd < 0.5 && bd < 1.0 && zr < 0.05) {
                printf("  %s: %s at 0 and at 1 sound alike (%.2f dB frame by frame, %.2f in a band, crossings %.0f%% apart)\n", MK_NAME[z], k < 4 ? tm_par_name(p) : VKN[k - 4], fd, bd, 100.0 * zr);
                still++;
            }
        }
        printf("%s\n", line);
    }
    printf("  (each knob between its two ends: dB apart frame by frame / the most a band moved / how far the zero crossings moved)\n");
    must(!still, "a knob does not move a kind");
    {   /* VOID: keys and the stab strike nothing; a CALL's swell still sounds */
        double a4, a1;
        int sec;
        uint32_t h;
        tm_init(&e, SR, 1);
        tm_set(&e, TM_PV(TM_V_CHORD, TM_VP_KIND), mk_at(TM_MK_VOID));
        h = e.hit_n[TM_V_CHORD];
        tm_play(&e, TM_V_CHORD, 3);
        tm_agent(&e, TM_A_CHORD, TM_V_CHORD);
        tm_agent(&e, TM_A_SEED, TM_V_CHORD);
        {
            tm_event ev;
            int said = 0;
            while (tm_poll(&e, &ev))
                said |= ev.type == TM_EV_KEY && ev.a == TM_V_CHORD && ev.b == 0;
            printf("  VOID, a key and two pokes: struck %u, held for %d bars, the key said nothing to strike: %s\n",
                   e.hit_n[TM_V_CHORD] - h, e.keep[TM_V_CHORD], said ? "yes" : "no");
            must(e.hit_n[TM_V_CHORD] == h, "VOID counted a strike");
            must(e.keep[TM_V_CHORD] == 0, "a hand on VOID held a silent voice in (it takes a place in the cast)");
            must(said, "a key on VOID did not say it struck nothing");
        }
        memset(space, 0, sizeof space);  /* the pool: every line MATTER and the space have, at the device's rate */
        tm_space(&e, space, TM_SPACE_FLOATS);
        must(e.dl.buf && e.gd.buf && e.cb[0].buf && e.cb[1].buf && e.ga[0].buf && e.ga[1].buf,
             "TM_SPACE_FLOATS is short of what tm_space needs: no delay, no cavern, no STRING, no GHOST");
        call_kind = TM_MK_VOID;
        call_run(TM_CALL_STEREO, 1, &a4, &a1, &sec);
        call_run(TM_CALL_UNCLE, 1, &a1, &a1, &sec);
        call_kind = -1;
        printf("  VOID under STEREO BAPTISM: its stem over four bars %.1f dB; under UNCLE HANDSOME %.1f dB\n", a4, a1);
        must(a4 > -60.0 && a1 > -60.0, "a CALL's swell is silent over VOID");
    }
}

/* a voice's corners: every KIND with its own four (SOUND) all at 0 and all at 1, TONE all the way up, the voice loud and
 * busy. Nothing may leave the level it is meant to sit at (the chord as TONE with BITE at 0 was NaN for good). The
 * guards (the pad's, the middle's) keep a blow-up out of the output, so "no non-finite sample" proves nothing by itself:
 * they are counted (main), and may not fire */
static void t_corner(int v)
{
    static const char *const VN[TM_NV] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick" };
    int z, k, i;
    double lo = 1e9, hi = -1e9;
    for (z = 0; z < tm_kinds(v); z++)
        for (k = 0; k < 2; k++) {
            run_init(&A, (uint32_t)(20 + v), 120);
            A.par[TM_P_ARC] = 0.0f;
            A.par[TM_P_DENSITY] = 0.8f;
            A.par[TM_P_STAB] = 0.8f;
            A.par[TM_P_ARP] = 0.3f;
            A.par[TM_PV(v, TM_VP_KIND)] = (float)((2 * z + 1) * 50 / tm_kinds(v)) * 0.01f;
            A.par[TM_PV(v, TM_VP_TONE)] = 1.0f;
            A.par[TM_PV(v, TM_VP_LEVEL)] = 1.0f;
            for (i = 0; i < 4; i++)
                A.par[TM_DP(v, i)] = (float)k;
            add(&A, 1.0, 3, TM_A_SEED, TM_V_TICK, 0);
            add(&A, 60.0, 0, 0, 0, 0);
            run(&A);
            if (A.rms_db < lo) lo = A.rms_db;
            if (A.rms_db > hi) hi = A.rms_db;
            if (A.bad || A.peak >= 0.9001 || e.bad_n)
                printf("  %s kind %d, its four at %d: %u non-finite samples, peak %.3f, a guard fired %u times\n", VN[v], z, k, A.bad, A.peak, e.bad_n);
            must(A.bad == 0, "non-finite samples at a voice's corner");
            must(A.peak < 0.9001, "peak over the ceiling at a voice's corner");
        }
    printf("  %s: %d kinds, its own four at 0 and at 1, TONE at 1, 2 minutes each: rms %.1f to %.1f dB\n", VN[v], tm_kinds(v), lo, hi);
    must(lo > -30.0 && hi < -1.5, "level outside -30..-1.5 dB at a voice's corner");
    if (v == TM_V_HATS) {                /* stopped is stopped: OPEN, ENV and LEVEL all the way up, then the clock stops */
        static float l[64], r[64], hl[64], hr[64];
        double s0 = 0, s1 = 0;
        int b;
        memset(space, 0, sizeof space);
        tm_init(&e, SR, 1);
        tm_space(&e, space, TM_SPACE_FLOATS);
        tm_set(&e, TM_DP(TM_V_HATS, 2), 1.0f);
        tm_set(&e, TM_PV(TM_V_HATS, TM_VP_ENV), 1.0f);
        tm_set(&e, TM_PV(TM_V_HATS, TM_VP_LEVEL), 1.0f);
        tm_keep(&e, TM_V_HATS, 64);
        e.htap[0] = hl; e.htap[1] = hr;
        for (b = 0; b < (int)(20 * SR / 64); b++) {
            tm_render(&e, l, r, 64);
            if (b >= (int)(10 * SR / 64))
                for (i = 0; i < 64; i++) s0 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
        }
        tm_run(&e, 0);
        for (b = 0; b < (int)(2.1 * SR / 64); b++) {
            tm_render(&e, l, r, 64);
            if (b >= (int)(2 * SR / 64))
                for (i = 0; i < 64; i++) s1 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
        }
        e.htap[0] = e.htap[1] = 0;
        s0 = 10 * log10(s0 / (10.0 * SR) + 1e-30);
        s1 = 10 * log10(s1 / (b - (int)(2 * SR / 64)) / 64.0 + 1e-30);
        printf("  hats OPEN ENV LEVEL at 1: %.1f dB playing, %.1f dB two seconds after the clock stopped\n", s0, s1);
        must(s1 < -60.0, "the hats ring on after the clock stopped");
    }
}

/* nobody comes: the itch holds for a sixteenth of the arc, gives up by itself, and comes again. No hand is counted */
static void t_gives(void)
{
    int i, ph = 0, moves = 0;
    run_init(&A, 3, 1400);
    A.par[TM_P_ARC] = 0.0f;              /* ten minutes: whole at 10:00, held to 10:37, whole again at 19:22 */
    run(&A);
    for (i = 0; i < A.n_ev; i++) {
        if (A.ev[i].type == TM_EV_PHASE && A.ev[i].a == TM_PH_SETTLE && A.ev[i].b) ph++;
        if (A.ev[i].t > 650u * SR && (A.ev[i].type == TM_EV_SEED || A.ev[i].type == TM_EV_ECHO || A.ev[i].type == TM_EV_MUTATE))
            moves++;
    }
    printf("  untouched, a ten-minute arc: itch at 10:30 %.2f, 11:40 %.2f, 12:40 %.2f, 19:50 %.2f; gave up %d times, "
           "touches %d, moves on the plate after %d\n", A.itch_at[630], A.itch_at[700], A.itch_at[760], A.itch_at[1190], ph,
           A.nev[TM_EV_TOUCH], moves);
    must(A.itch_at[630] > 0.95f, "the itch did not hold for a sixteenth of the arc");
    must(A.itch_at[700] < 0.3f && A.itch_at[760] < 0.02f, "the itch did not recede by itself");
    must(A.phase_at[760] != TM_PH_ITCH, "still in the itch after it gave up");
    must(A.itch_at[1190] > 0.9f, "the itch did not come again");
    must(ph >= 1 && A.nev[TM_EV_TOUCH] == 0, "giving up was counted as a hand");
    must(moves > 5, "the plate stopped moving");
    run_init(&A, 3, 700);                /* a hand ten seconds after it gave up: relief at once, not in its own time */
    A.par[TM_P_ARC] = 0.0f;
    add(&A, 648.0, 0, 0, 0, 0);
    run(&A);
    printf("  a touch at 10:48, ten seconds after it gave up: itch at 10:47 %.2f, 10:54 %.2f\n", A.itch_at[647], A.itch_at[654]);
    must(A.itch_at[647] > 0.5f && A.itch_at[654] < 0.15f, "a touch while the itch gives up brings no relief");
}

/* Evan's presets keep their sound whatever the voices' knobs say: WHY STILL HERE's kick, the phrase of CRYING IN
 * ALGORITHMS, and the tick (level only) */
/* wxend: 0 no weather (as the other checks run); +1 or -1: the weather on and its three walks held at that end.
 * kept_root: 0, or the note the sub is made to stand on from the moment the CALL is called, two bars before it speaks (33
 * A, 31 G, 36 C, 28 E): the stab and the motif follow the root, a CALL's phrase must not. The motif's last note before the
 * memory is then another one, and the bleep (one oscillator that feeds back into itself, into a resonant filter) begins
 * the phrase from the phase and the filter that note left: the stem's zero crossings differ by that alone (60 in a 50 ms
 * frame, every sample of seven seconds; with the bleep's own state made the same just before, not one sample: measured).
 * So kept_bl: 1 keeps the bleep's own state at each block from the call until the memory speaks, 2 puts that kept state
 * back in the same blocks. kept_stab is the stab's notes as they were at the end */
static int kept_root, kept_stab, kept_bl;
static struct { tm_bleep bl; float fb, finc, glide, nz; uint32_t trem, trem_inc; } kept_snap[2048];
static uint32_t kept_in[64], kept_out[8];        /* the bleep's notes while the CALL speaks (note and oscillator step), and the first after it */
static int kept_nin, kept_nout;
static double kept_run(int call, int tap, int voice, float v, int wxend, float **buf, uint32_t *n)
{
    static float l[256], rr[256], tp[256];
    uint32_t done = 0, from = 0, total = 60u * SR;
    double peak = 0;
    tm_event ev;
    int k, called = 0, over = 0, snap = 0;
    memset(space, 0, sizeof space);
    tm_init(&e, SR, 4);
    tm_space(&e, space, TM_SPACE_FLOATS);
    if (wxend) {
        e.wx_free = 0;
        tm_wx_hold(&e, 1);
        for (k = 0; k < 3; k++)
            e.wx[k] = e.wx_at[k] = e.wx_to[k] = (float)wxend;
    }
    for (k = 0; k < 3; k++)
        tm_set(&e, TM_PV(voice, k), v);
    for (k = 0; k < 4; k++)              /* and its own four (SOUND) */
        tm_set(&e, TM_DP(voice, k), v);
    tm_set(&e, TM_PV(TM_V_HATS, TM_VP_LEVEL), 0.0f);
    tm_set(&e, TM_PV(TM_V_TICK, TM_VP_LEVEL), tap < 0 ? 0.5f : 0.0f);
    e.tap[tap < 0 ? 0 : tap] = tp;
    *buf = realloc(*buf, sizeof(float) * 7u * SR);
    *n = 0;
    while (done < total) {
        if (!called && done >= 20u * SR) { if (call >= 0) tm_call(&e, call); called = 1; }
        if (kept_root && called) {       /* the sub moves, and holds there whatever its own dice say */
            e.s_note = kept_root;
            e.s_hz_to = 55.0f * powf(2.0f, (float)(kept_root - 33) / 12.0f);
        }
        if (kept_bl && called && !from && snap < 2048) {
            if (kept_bl == 1) {
                kept_snap[snap].bl = e.bl; kept_snap[snap].fb = e.bl_fb; kept_snap[snap].finc = e.bl_finc; kept_snap[snap].glide = e.bl_glide;
                kept_snap[snap].nz = e.bl_nz; kept_snap[snap].trem = e.bl_trem; kept_snap[snap].trem_inc = e.bl_trem_inc;
            } else {
                e.bl = kept_snap[snap].bl; e.bl_fb = kept_snap[snap].fb; e.bl_finc = kept_snap[snap].finc; e.bl_glide = kept_snap[snap].glide;
                e.bl_nz = kept_snap[snap].nz; e.bl_trem = kept_snap[snap].trem; e.bl_trem_inc = kept_snap[snap].trem_inc;
            }
            snap++;
        }
        tm_render(&e, l, rr, 256);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_CALL && ev.b) { from = ev.t; kept_nin = kept_nout = 0; over = 0; }
            if (ev.type == TM_EV_CALL && !ev.b) over = 1;
            if (ev.type == TM_EV_BLEEP && from && !over && kept_nin < 64) kept_in[kept_nin++] = ev.a;
            if (ev.type == TM_EV_BLEEP && from && over && kept_nout < 8) kept_out[kept_nout++] = ev.a;
        }
        for (k = 0; k < 256; k++) {
            uint32_t t = done + (uint32_t)k;
            if (call < 0 ? t >= 30u * SR : from && t >= from)
                if (*n < 7u * SR) (*buf)[(*n)++] = tap < 0 ? l[k] : tp[k];
            if (fabsf(tp[k]) > peak) peak = fabsf(tp[k]);
        }
        done += 256;
    }
    for (kept_stab = 0, k = 0; k < 16; k++) kept_stab += e.st_note[k];
    return peak;
}

static void t_kept(void)
{
    static float *x, *y;
    uint32_t n, m, i;
    double d, worst;
    int stab_a;
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 0.0f, 0, &x, &n);
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 1.0f, 0, &y, &m);
    for (worst = 0, i = 0; i < n && i < m; i++) if ((d = fabs(x[i] - y[i])) > worst) worst = d;
    printf("  WHY STILL HERE's kick, the kick's knobs and its own four at 0 and at 1: %u samples, largest difference %.2g\n", n, worst);
    must(n == 7u * SR && m == n && worst == 0.0, "the kick's knobs reach WHY STILL HERE");
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.0f, 0, &x, &n);
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 1.0f, 0, &y, &m);
    /* the oscillator's phase is where the last ordinary bleep left it: compare levels, 50 ms at a time */
    for (worst = 0, i = 4u * SR; i + 2205u <= n && i + 2205u <= m; i += 2205u) {
        double a = 0, b = 0;
        uint32_t j;
        for (j = 0; j < 2205u; j++) { a += (double)x[i + j] * x[i + j]; b += (double)y[i + j] * y[i + j]; }
        if ((d = fabs(sqrt(a) - sqrt(b)) / (sqrt(a) + sqrt(b) + 1e-3)) > worst) worst = d;
    }
    printf("  CRYING IN ALGORITHMS, the bleep's knobs and its own four at 0 and at 1, from its third bar: 50 ms levels differ by at most %.3f\n", worst);
    /* the phase alone gives 0.01 to 0.14, by the seed; a knob that reached the phrase would give far more */
    must(n == 7u * SR && m == n && worst < 0.25, "the bleep's knobs reach CRYING IN ALGORITHMS");
    /* and the weather: its walks held at one end and at the other, the knobs in the middle where its reach is whole */
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 0.5f, -1, &x, &n);
    kept_run(TM_CALL_WHY, TM_TAP_KICK, TM_V_KICK, 0.5f, 1, &y, &m);
    for (worst = 0, i = 0; i < n && i < m; i++) if ((d = fabs(x[i] - y[i])) > worst) worst = d;
    printf("  WHY STILL HERE's kick, the weather's walks held at -1 and at +1: largest difference %.2g (the kick's TONE reads %.3f)\n", worst, tm_live(&e, TM_PV(TM_V_KICK, TM_VP_TONE)));
    must(n == 7u * SR && m == n && worst == 0.0, "the weather reaches WHY STILL HERE's kick");
    must(tm_live(&e, TM_PV(TM_V_KICK, TM_VP_TONE)) > 0.52f, "the walks were not held at their end: the check shows nothing");
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, -1, &x, &n);
    kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, 1, &y, &m);
    for (worst = 0, i = 4u * SR; i + 2205u <= n && i + 2205u <= m; i += 2205u) {
        double a = 0, b = 0;
        uint32_t j;
        for (j = 0; j < 2205u; j++) { a += (double)x[i + j] * x[i + j]; b += (double)y[i + j] * y[i + j]; }
        if ((d = fabs(sqrt(a) - sqrt(b)) / (sqrt(a) + sqrt(b) + 1e-3)) > worst) worst = d;
    }
    printf("  CRYING IN ALGORITHMS, the walks held at -1 and at +1 (the bleep's TONE reads %.3f): 50 ms levels differ by at most %.3f\n",
           tm_live(&e, TM_PV(TM_V_BLEEP, TM_VP_TONE)), worst);
    must(n == 7u * SR && m == n && worst < 0.25, "the weather reaches CRYING IN ALGORITHMS");
    /* and the root: the sub on A and on C from two bars before the memory, under the same phrase. The phrase's notes are
     * its own, so with the bleep's own state as the phrase begins made the same (see kept_run) nothing in the top stem may
     * move at all while it speaks: the same samples, and so the same zero crossings (the plan's test). Without that the
     * notes are still the same ones and only the samples differ. That the root did move is shown by the stab, whose notes
     * are the sub's, and by the motif, whose first notes after the memory are other ones */
    {
        static uint32_t in_a[64], out_a[8];
        int nin_a, nout_a, same = 1, moved = 0, j, zx = 0, zy = 0, bare_same = 1, bare_n;
        double bare = 0;
        kept_root = 33;
        kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, 0, &x, &n);
        memcpy(in_a, kept_in, sizeof in_a); nin_a = kept_nin;
        kept_root = 36;
        kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, 0, &y, &m);
        bare_n = kept_nin;
        for (j = 0; j < nin_a && j < kept_nin; j++) bare_same &= in_a[j] == kept_in[j];
        for (i = 0; i < n && i < m; i++) if ((d = fabs((double)x[i] - y[i])) > bare) bare = d;
        printf("  CRYING IN ALGORITHMS, the sub on A and on C from the call on: %d and %d notes while it spoke, %s; the top stem differs by %.2g at the most\n"
               "    (the bleep begins the phrase from what the motif's last note left: another note with the sub on C)\n",
               nin_a, bare_n, bare_same && nin_a == bare_n ? "the same" : "NOT the same", bare);
        must(nin_a >= 8 && nin_a == bare_n && bare_same, "the root reaches CRYING IN ALGORITHMS: its notes moved with the sub");
        kept_root = 33; kept_bl = 1;
        kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, 0, &x, &n);
        stab_a = kept_stab; nin_a = kept_nin; nout_a = kept_nout;
        memcpy(in_a, kept_in, sizeof in_a); memcpy(out_a, kept_out, sizeof out_a);
        kept_root = 36; kept_bl = 2;
        kept_run(TM_CALL_CRYING, TM_TAP_TOP, TM_V_BLEEP, 0.5f, 0, &y, &m);
        kept_root = 0; kept_bl = 0;
        for (j = 0; j < nin_a && j < kept_nin; j++) same &= in_a[j] == kept_in[j];
        for (j = 0; j < nout_a && j < kept_nout; j++) moved |= out_a[j] != kept_out[j];
        for (worst = 0, i = 1; i < n && i < m; i++) {
            if ((d = fabs((double)x[i] - y[i])) > worst) worst = d;
            zx += (x[i - 1] < 0.0f) != (x[i] < 0.0f);
            zy += (y[i - 1] < 0.0f) != (y[i] < 0.0f);
        }
        printf("  the same with the bleep's own state as the phrase begins made the same: %d and %d notes, %s; the top stem's largest difference %.2g,\n"
               "    its zero crossings %d and %d; the first notes after it %s (%u and %u); the stab's notes sum to %d and %d\n",
               nin_a, kept_nin, same && nin_a == kept_nin ? "the same" : "NOT the same", worst, zx, zy, moved ? "moved with the sub" : "did not move",
               nout_a ? out_a[0] : 0u, kept_nout ? kept_out[0] : 0u, stab_a, kept_stab);
        must(n == 7u * SR && m == n && nin_a >= 8 && nin_a == kept_nin && same && worst == 0.0 && zx == zy && zx > 1000,
             "the root reaches CRYING IN ALGORITHMS: its phrase moved with the sub");
        must(moved, "the motif did not follow the root: the check shows nothing");
    }
    must(stab_a != kept_stab, "the stab did not follow the root: the check shows nothing");
}

/* a CALL sounds whatever the arranger has cast: its own stem over its four bars, called in a DEVELOPMENT (the chord
 * and the bleep are out there), against the same CALL with every voice in. Everything else in that stem is turned off */
static void call_run(int call, int castfree, double *all4, double *bar1, int *sec)
{
    static float l[256], rr[256], tp[256];
    int tap = call == TM_CALL_WHY ? TM_TAP_KICK : call == TM_CALL_CRYING || call == TM_CALL_BBS ? TM_TAP_TOP : TM_TAP_MID;
    uint32_t done = 0, from = 0, total = 60u * SR, n4 = 0, n1 = 0, bar;
    double s4 = 0, s1 = 0;
    tm_event ev;
    int k, called = 0, was = cast0;
    cast0 = castfree;
    memset(space, 0, sizeof space);
    tm_init(&e, SR, 4);
    cast0 = was;
    tm_space(&e, space, TM_SPACE_FLOATS);
    if (call_kind >= 0)
        tm_set(&e, TM_PV(TM_V_CHORD, TM_VP_KIND), mk_at(call_kind));
    tm_set(&e, TM_P_ARC, 0.0f);
    tm_set(&e, TM_P_STAB, 0.0f);
    tm_set(&e, TM_P_UNZ, 0.0f);
    tm_set(&e, TM_P_CLAP, 0.0f);
    tm_set(&e, TM_P_SIREN, 0.0f); tm_set(&e, TM_P_CLANG, 0.0f); tm_set(&e, TM_P_WIND, 0.0f); tm_set(&e, TM_P_DOOM, 0.0f);
    for (k = TM_V_CHORD; k < TM_NV; k++)         /* the CALLs' own voices do not follow these */
        tm_set(&e, TM_PV(k, TM_VP_LEVEL), 0.0f);
    e.tap[tap] = tp;
    bar = (uint32_t)(16.0f * e.step_len);
    *sec = -1;
    while (done < total) {
        if (!called && done >= 38u * SR) { tm_call(&e, call); called = 1; }
        tm_render(&e, l, rr, 256);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_CALL && ev.b) { from = ev.t; *sec = e.sec; }
        }
        for (k = 0; k < 256; k++) {
            uint32_t t = done + (uint32_t)k;
            if (from && t >= from && t < from + 4u * bar) { s4 += (double)tp[k] * tp[k]; n4++; }
            if (from && t >= from && t < from + bar) { s1 += (double)tp[k] * tp[k]; n1++; }
        }
        done += 256;
    }
    *all4 = db(s4 / (n4 + 1e-9));
    *bar1 = db(s1 / (n1 + 1e-9));
}

static void t_call(void)
{
    static const char *const CN[TM_NCALL] = { "UNCLE HANDSOME", "WHY STILL HERE", "CRYING IN ALGORITHMS", "BBS REFUGE", "STEREO BAPTISM" };
    int c, sec, sec0;
    for (c = 0; c < TM_NCALL; c++) {
        double a4, a1, f4, f1;
        call_run(c, 0, &a4, &a1, &sec);
        call_run(c, 1, &f4, &f1, &sec0);
        printf("  %-21s its stem over its four bars, called in %s: %.1f dB, with every voice in %.1f dB; its first bar %.1f and %.1f dB\n",
               CN[c], sec >= 0 ? tm_sec_name(sec) : "?", a4, f4, a1, f1);
        must(sec == TM_SEC_DEVEL, "the CALL did not fall in a DEVELOPMENT");
        must(f4 > -60.0, "the CALL is silent with every voice in");
        must(fabs(a4 - f4) < 1.0, "a CALL's level follows the cast");
        must(fabs(a1 - f1) < 1.0 || (f1 < -60.0 && a1 < -60.0), "a CALL's first bar follows the cast");
    }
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

/* the hats' kept pattern: the stored thresholds and conditions (the unz's four with them) are the same across every bar
 * line inside eight bars; on an 8-bar line either one of them was drawn again or all of them, and all of them only after
 * the section changed. The kick's eight bars hold likewise. A hand's mutation moves one step and says which. And the itch,
 * a ten-minute arc left alone: no bar loses more than half its steps, and the unz keeps every off-beat */
static void t_hats(void)
{
    static float l[64], rr[64];
    int s, i, inside = 0, lines = 0, one = 0, none = 0, many = 0, remade = 0, orphan = 0, kmoved = 0, bars = 0, same = 0, muts = 0, mut_ok = 0;
    int over = 0, itchy = 0, eroded = 0, unz_lost = 0, lost = 0;
    tm_event ev;
    printf("hats\n");
    for (s = 0; s < 3; s++) {            /* two seeds of the arranger, and the itch */
        uint32_t total = (s < 2 ? 40u : 12u) * 60u * SR, done, mut_at = 0;
        uint8_t th[16], co[16], kh = 0, kd = 0, kb = 0;
        float zt[4];
        uint16_t pm[4] = { 0, 0, 0, 0 };
        int last = -1, secs = 0, have = 0;
        memset(space, 0, sizeof space);
        cast0 = 0;
        tm_init(&e, SR, s == 0 ? 1u : s == 1 ? 7u : 3u);
        cast0 = 1;
        if (s == 2) tm_set(&e, TM_P_ARC, 0.0f);
        tm_space(&e, space, TM_SPACE_FLOATS);
        for (done = 0; done < total; done += 64u) {
            int bar, d = 0;
            if (s == 0 && !mut_at && done >= 1205u * SR) {      /* a hand, in the middle of a bar */
                uint8_t b4[16];
                memcpy(b4, e.h_th, 16);
                tm_mutate(&e, TM_V_HATS);
                mut_at = done;
                for (i = 0; i < 16; i++) d += b4[i] != e.h_th[i] || co[i] != e.h_cond[i];
                muts = d;
                memcpy(th, e.h_th, 16); memcpy(co, e.h_cond, 16);
                d = 0;
            }
            tm_render(&e, l, rr, 64);
            while (tm_poll(&e, &ev)) {
                if (ev.type == TM_EV_SEC) secs++;
                if (ev.type == TM_EV_MUT && ev.a == TM_V_HATS && ev.b < 16u) mut_ok++;
            }
            bar = (int)((e.step - 1u) / 16u);
            if (bar == last) continue;
            last = bar;
            if (have) {
                for (i = 0; i < 16; i++) d += th[i] != e.h_th[i] || co[i] != e.h_cond[i];
                for (i = 0; i < 4; i++) d += zt[i] != e.z_th[i];
                if (bar & 7) {
                    inside += d != 0;
                    kmoved += kh != e.k_half || kd != e.k_drop || kb != e.k_beat;
                } else {
                    lines++;
                    if (e.h_new == 20) { remade++; orphan += s < 2 && secs == 0; secs = 0; }
                    else if (d == 1) one++;
                    else if (d == 0) none++;         /* the draw gave what was there */
                    else many++;
                }
                if (s < 2 && have > 4 && e.brk_to < 0.5f && !e.quiet) { bars++; same += pm[bar & 3] == e.h_set; }
            }
            if (s == 2) {                /* the itch: what it took of this bar, and whether the unz kept its off-beats */
                int set = 0, gone = 0;
                for (i = 0; i < 16; i++) { set += e.h_set >> i & 1; gone += (e.hat_erode & e.h_set) >> i & 1; }
                if (e.itch > 0.5f) { itchy++; eroded += gone > 0; }
                over += gone * 2 > set;
                if (e.itch > 0.5f && !e.quiet && e.mute[TM_V_HATS] == 0 && e.par[TM_P_UNZ] > 0.6f && !e.swap
                    && (unsigned)(e.unz_mask & 0x4444u) != 0x4444u && e.step % 16u != 1u) unz_lost++;
                lost = (int)e.k_itch[0];
            }
            memcpy(th, e.h_th, 16); memcpy(co, e.h_cond, 16); memcpy(zt, e.z_th, sizeof zt);
            kh = e.k_half; kd = e.k_drop; kb = e.k_beat;
            pm[bar & 3] = e.h_set;
            have++;
        }
    }
    printf("  seeds 1 and 7, 40 minutes, and a ten-minute arc left alone for 12: bars whose pattern moved inside eight %d, whose kick's plan moved %d;\n"
           "  8-bar lines %d: one threshold drawn again %d (the same value %d), all of them %d (with no section change behind it %d), more than one %d\n",
           inside, kmoved, lines, one, none, remade, orphan, many);
    printf("  bars whose steps are those of four bars before (outside breaks) %d of %d; a hand's mutation moved %d step, said so %d\n", same, bars, muts, mut_ok);
    printf("  the itch over a half: %d bars, hats taken in %d of them, more than half of a bar's steps %d times, the unz lost an off-beat %d times, kicks dropped %d\n",
           itchy, eroded, over, unz_lost, lost);
    must(inside == 0, "the hats' stored pattern moved inside eight bars");
    must(kmoved == 0, "the kick's plan moved inside its eight bars");
    must(many == 0, "more than one threshold was drawn again on an 8-bar line");
    must(remade >= 10 && orphan == 0, "the pattern was made again with no section change behind it (or never)");
    must(one >= lines / 2, "the 8-bar lines draw nothing again");
    must(same * 2 > bars, "a bar's hats are rarely those of four bars before: no pattern");
    must(muts == 1 && mut_ok == 1, "a hand's mutation did not move one step of the hats, or did not say which");
    must(itchy > 30 && eroded > itchy / 4, "the itch takes no hats");
    must(over == 0, "the itch took more than half of a bar's hats");
    must(unz_lost == 0, "the itch took the unz's off-beat");
    must(lost == 0, "the itch dropped a kick");
}

/* the top has its own lives: with the arranger and a temper, how many bars have no top percussion at all (hats, unz,
 * clap, tick: counted as the screen counts them, when they sound), by section; the clap and the unz sound where the hats
 * are not cast (their own fader); THE WALL has hats whoever is cast, but inside a fit's tender bars, where hats no hand
 * holds are out, wall or no wall (the dark can come back there). And the unz's figure is read from the tension only
 * on a bar's line and only while that fader stands at one of the sections' four levels: never under a moving fader
 * (z_fill; all of the figure, for a PEAK, a wall or a hand, may come at once) */
static void t_top(void)
{
    static float l[64], rr[64];
    static const char *const SN[TM_NSEC] = { "FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE" };
    int s, i, bars = 0, bare = 0, sb[TM_NSEC] = { 0 }, sbare[TM_NSEC] = { 0 }, own = 0, walls = 0, wall_hats = 0, over = 0, under = 0, fills = 0;
    int wall_seen = 0, wall_fit = 0;
    tm_event ev;
    printf("top\n");
    for (s = 0; s < 3; s++) {
        uint32_t total = 40u * 60u * SR, done, top0 = 0, hats0 = 0, wall_n = 0;
        int last = -1, sec = 0, uncast = 0, wall_bars = 0, kicked = 0, wall_tender = 0;
        memset(space, 0, sizeof space);
        cast0 = 0;
        temper0 = 0.5f;
        tm_init(&e, SR, (uint32_t)(s + 1));
        cast0 = 1;
        temper0 = 0.0f;
        tm_space(&e, space, TM_SPACE_FLOATS);
        for (done = 0; done < total; done += 64u) {
            int bar;
            float zf = e.z_fill, ts = e.top_s;
            uint32_t st = e.step;
            tm_render(&e, l, rr, 64);
            if (e.z_fill != zf && e.z_fill < 1.0f) {     /* read from the tension in this block: a bar began in it, and the fader stood */
                fills++;
                if (e.top_s != ts || (e.top_s != 0.0f && e.top_s != 0.6f && e.top_s != 0.4f) || e.step == st || ((e.step - 1u) & 15u) != 0) under++;
            }
            while (tm_poll(&e, &ev))
                if (ev.type == TM_EV_WALL && ev.b == 0 && e.mute[TM_V_HATS] == 0 && !e.quiet) {
                    walls++;
                    wall_bars = 2;       /* this bar and the next: do hats sound? */
                    wall_n = e.hit_n[TM_V_HATS];
                    wall_tender = e.hush || e.ten > 0;      /* it came inside a fit's tender bars */
                }
            if (e.top_g > 1.0f + 1e-6f || e.top_g < 0.0f) over++;
            bar = (int)((e.step - 1u) / 16u);
            if (bar == last) continue;
            if (last >= 4) {             /* the bar that has just ended */
                uint32_t top = e.hat_n + e.clap_n + e.hit_n[TM_V_TICK];
                bars++; sb[sec]++;
                if (top == top0) { bare++; sbare[sec]++; }
                if (uncast && kicked && e.hat_n + e.clap_n > hats0) own++;
                if (wall_bars > 0 && --wall_bars == 0) {
                    wall_seen++;
                    if (e.hit_n[TM_V_HATS] > wall_n) wall_hats++;
                    else if (wall_tender) wall_fit++;
                }
            }
            last = bar;
            top0 = e.hat_n + e.clap_n + e.hit_n[TM_V_TICK];
            hats0 = e.hat_n + e.clap_n;
            sec = e.sec;
            uncast = !(e.cast >> TM_V_HATS & 1u) && e.cast_g[TM_V_HATS] < 0.02f && e.wall <= 0.25f && e.sec != TM_SEC_FOUND;
            kicked = e.bar_mask != 0;
        }
    }
    printf("  seeds 1 to 3, 40 minutes each, TEMPER at 0.5: %d bars, with no top percussion %d (%.1f%%)\n", bars, bare, 100.0 * bare / (bars + 1e-9));
    for (i = 0; i < TM_NSEC; i++)
        printf("    %-11s %5d bars, none in %5d (%.1f%%)\n", SN[i], sb[i], sbare[i], 100.0 * sbare[i] / (sb[i] + 1e-9));
    printf("  bars with the hats out of the cast (not FOUNDATION) where the unz or the clap sounded all the same: %d\n", own);
    printf("  walls %d, watched over their two bars %d: with hats %d, without and inside a fit's tender bars %d, without elsewhere %d\n",
           walls, wall_seen, wall_hats, wall_fit, wall_seen - wall_hats - wall_fit);
    must(bare * 100 < bars * 30, "three bars in ten or more have no top percussion");
    must(sbare[TM_SEC_PEAK] * 100 < sb[TM_SEC_PEAK] * 20, "a PEAK's bars are often without top percussion");
    must(own > 50, "the unz and the clap still wait for the hats' cast");
    must(walls >= 6 && wall_seen >= walls - 3 && wall_hats * 10 >= walls * 9 && wall_hats + wall_fit == wall_seen, "THE WALL came without hats outside a fit's tender bars");
    printf("  the unz's figure was read from the tension %d times; off a bar's line or under a moving fader %d\n", fills, under);
    must(over == 0, "the top's fader left 0..1");
    must(fills > 100 && under == 0, "the unz's figure changed off a bar's line or under a moving fader");
}

/* a hand's drop (tm_drop, a level): while it is held no kick of any sort lands and the sub, the roll and the unz go on;
 * it is no break. The return has the weight of the bars it was gone, counted by the core itself (so at TEMPER 0 too):
 * under two the kick is simply there again, from two the wall rises with the bars, from four a crash and THE WALL. Sixteen
 * bars at the most: then it is back by itself, and the hand must let go before it can take it again */
/* the floor is the hand's (Evan, 2026-12-14): with a hand on the kick, or every voice muted but the kick, the
 * kick plays through the arranger's breaks, a fit's tender bars and the dark; with no hand they are kickless */
static void t_floor(void)
{
    static float l[64], rr[64];
    int how;
    printf("floor\n");
    for (how = 0; how < 4; how++) {
        uint32_t k0 = 0, bars = 0, gaps = 0, turn = 0, wob = 0;
        int flag = 0, guard = 0;
        cast0 = 0; temper0 = 1.0f;
        tm_init(&e, SR, 3);
        cast0 = 1; temper0 = 0.0f;
        if (how == 2)
            tm_mute(&e, ((1u << TM_NV) - 1u) & ~(1u << TM_V_KICK));
        while (e.step < 16u * 1200u && guard++ < 4000000) {
            uint32_t was = e.step;
            if (how == 1 && e.step / 128u != turn) {     /* a hand on the kick every eight bars, a hundredth each way */
                turn = e.step / 128u;
                tm_set(&e, TM_PV(TM_V_KICK, TM_VP_TONE), turn & 1u ? 0.51f : 0.5f);
                tm_turned(&e, TM_PV(TM_V_KICK, TM_VP_TONE));
            }
            if (how == 3 && e.step / 4u != turn) {       /* MOTION on the kick: a knob sent anew every frame, and no hand */
                turn = e.step / 4u;
                wob = (wob + 1u) % 50u;
                tm_set(&e, TM_PV(TM_V_KICK, TM_VP_TONE), 0.38f + 0.01f * (float)(wob < 25u ? wob : 50u - wob));
            }
            tm_render(&e, l, rr, 64);
            if (e.step != was && e.step % 16u == 1u) {   /* a bar began: the one before is counted */
                uint32_t k = e.hit_n[TM_V_KICK] - k0;
                if (flag) {
                    bars++;
                    gaps += k == 0u;
                }
                k0 = e.hit_n[TM_V_KICK];
                flag = e.step / 16u >= 8u && e.call != TM_CALL_WHY && e.mute[TM_V_KICK] == 0
                       && (e.brk_n > 0 || e.ten > 0 || e.hush || e.dark != 0);
            }
        }
        printf("  %-30s %4u bars of break, fit or dark, %4u of them without a kick\n",
               how == 0 ? "no hand:" : how == 1 ? "a hand on the kick:" : how == 2 ? "every voice muted but the kick:"
               : "MOTION on the kick's TONE:", bars, gaps);
        if (how == 0)
            must(bars >= 8u && gaps * 2u > bars, "with no hand the breaks are not kickless (the check means nothing)");
        else if (how == 3)
            must(bars >= 8u && gaps * 2u > bars && e.k_hand == 0, "MOTION held the floor as a hand does (tm_set is no hand)");
        else
            must(bars >= 8u && gaps == 0u, "a break, a fit or the dark took the kick from under a hand");
    }
}

/* SPACE 2 is heard as it is turned (Evan, 2026-12-14): a hundredth on TONE throws the echo; the same machine with no turn
 * is the reference. The difference over the next second must be a sound of its own, not a shade. And only a hand throws it
 * (tm_turned): the same hundredth sent by tm_set alone, as MOTION and a crossing send theirs, is no throw. The throw rises,
 * it does not step (the worst one-sample step of the difference in its first half millisecond, against the same throw made a
 * step as it was), and it falls to exactly nothing */
static void t_throw(void)
{
    static float ref[2][SR], l[64], rr[64];
    int turn, j;
    double d[4] = { 0, 0, 0, 0 }, a = 0, jump[4] = { 0, 0, 0, 0 }, pd = 0;
    float thr_set = 0.0f;
    printf("throw\n");
    for (turn = 0; turn < 4; turn++) {
        uint32_t n = 0;
        pd = 0;
        memset(space, 0, sizeof space);
        tm_init(&e, SR, 4);
        if (turn == 3) e.thr_ri = 1.0f;                  /* the throw as it was: a step */
        tm_space(&e, space, TM_SPACE_FLOATS);
        while (e.step < 16u * 24u) tm_render(&e, l, rr, 64);
        if (turn) tm_set(&e, TM_P_ETONE, e.par[TM_P_ETONE] + 0.01f);
        if (turn & 1) tm_turned(&e, TM_P_ETONE);
        if (turn == 2) thr_set = e.thr2 + (float)e.thr_up;
        while (n + 64u <= SR) {
            tm_render(&e, l, rr, 64);
            for (j = 0; j < 64; j++, n++) {
                if (!turn) { ref[0][n] = l[j]; ref[1][n] = rr[j]; }
                else {
                    double x = l[j] - ref[0][n], y = rr[j] - ref[1][n];
                    d[turn] += x * x + y * y;
                    if (turn == 1) a += (double)ref[0][n] * ref[0][n] + (double)ref[1][n] * ref[1][n];
                    if (n < SR / 2000u && fabs(x - pd) > jump[turn]) jump[turn] = fabs(x - pd);
                    pd = x;
                }
            }
        }
        if (turn == 1) {                                 /* five minutes on: the throw is over, to the last bit */
            uint32_t end = e.step + 16u * 150u;
            while (e.step < end) tm_render(&e, l, rr, 64);
            printf("  five minutes after the turn the throw stands at %g and %g\n", (double)e.thr, (double)e.thr2);
            must(e.thr == 0.0f && e.thr2 == 0.0f && !e.thr_up, "the throw never ends (it sinks into subnormals)");
        }
    }
    printf("  a hundredth on SPACE 2's TONE: the next second differs from the untouched machine by %.1f dB under it\n",
           10.0 * log10(a / (d[1] + 1e-20)));
    printf("  the same hundredth by tm_set alone (MOTION): %.1f dB under it, the throw at %g\n", 10.0 * log10(a / (d[2] + 1e-20)), (double)thr_set);
    printf("  the throw's worst one-sample step against the untouched machine in its first half millisecond: %.4f (as a step: %.4f)\n", jump[1], jump[3]);
    must(d[1] * 30.0 > a, "a turn on SPACE 2 is not heard (the throw is under -15 dB)");
    must(thr_set == 0.0f && d[2] * 100.0 < d[1], "tm_set threw the echo: MOTION would hold the throw up while it runs");
    must(jump[1] * 8.0 < jump[3], "the throw steps in (a click on every SPACE 2 detent)");
}

static void t_drop(void)
{
    static float l[64], rr[64];
    static const int HOLD[4] = { 1, 3, 6, 40 };
    int t, h, bad = 0;
    tm_event ev;
    printf("drop\n");
    for (t = 0; t < 2; t++)
        for (h = 0; h < 4; h++) {
            uint32_t step0, kicks = 0, sub0, hat0, wall_at = 0, held_steps = 0, again = 0;
            int phase = 0, wb = -1, cap_b = -1, crashed = 0, brk = 0, rose = 0, guard = 0;
            float wall_then = 0.0f, wall_held = 0.0f;
            memset(space, 0, sizeof space);
            temper0 = t ? 0.5f : 0.0f;
            tm_init(&e, SR, 5);
            temper0 = 0.0f;
            tm_space(&e, space, TM_SPACE_FLOATS);
            tm_set(&e, TM_P_DROPS, 0.0f);            /* no break of the machine's own in the way */
            while (e.step < 16u * 12u + 5u) tm_render(&e, l, rr, 64);
            while (tm_poll(&e, &ev)) { }
            step0 = e.step; sub0 = e.hit_n[TM_V_SUB]; hat0 = e.hat_n;
            tm_drop(&e, 1);
            while (phase < 3 && guard++ < 400000) {
                uint32_t was = e.step;
                if (phase < 2) tm_drop(&e, 1);       /* a level, every block */
                tm_render(&e, l, rr, 64);
                if (phase == 0 && e.step != was) {   /* the first step under the hand: what struck before it does not count */
                    while (tm_poll(&e, &ev)) { }
                    phase = 1;
                }
                if (e.brk_to > 0.5f || e.rise_to > 0.5f) brk = 1;
                if (phase == 1 && e.hand_drop == 1 && e.wall > wall_held) wall_held = e.wall;
                while (tm_poll(&e, &ev)) {
                    if (ev.type == TM_EV_KICK && phase == 1 && e.hand_drop == 1) kicks++;
                    if (ev.type == TM_EV_KICK && phase == 2 && wb < 0) again++;      /* the cap: let go, taken again, held */
                    if (ev.type == TM_EV_WALL && ev.a == 7 && wb < 0) {
                        wb = (int)ev.b;
                        wall_at = e.step;
                        wall_then = e.wall;
                        crashed = e.cr_amp > 0.05f;
                        held_steps = e.step - step0;
                        rose = e.wall > 0.2f;
                    }
                }
                if (phase == 1 && HOLD[h] <= 16 && e.step >= step0 + 16u * (uint32_t)HOLD[h] + 3u) {
                    tm_drop(&e, 0);                  /* the hand lets go */
                    phase = 2;
                }
                if (phase == 1 && HOLD[h] > 16 && wb >= 0 && e.step >= wall_at + 32u) {
                    /* held past the cap: the kick came back by itself two bars ago. Let go, take it again */
                    tm_drop(&e, 0);
                    tm_render(&e, l, rr, 64);
                    while (tm_poll(&e, &ev)) { }
                    cap_b = wb;
                    wb = -2;
                    step0 = e.step;
                    tm_drop(&e, 1);
                    phase = 2;
                }
                if (phase == 2 && HOLD[h] <= 16 && wb >= 0 && e.step >= wall_at + 4u) phase = 3;
                if (phase == 2 && HOLD[h] > 16 && e.step >= step0 + 40u) phase = 3;
            }
            if (HOLD[h] <= 16) {
                int want = HOLD[h] >= 4 ? 0 : HOLD[h] >= 2 ? 2 : 1;
                printf("  TEMPER %.1f, held %2d bars: kicks under the hand %u, the sub struck %u times and the top %u; back after %u steps with reason 7, b %d, the wall at %.2f%s\n",
                       t ? 0.5 : 0.0, HOLD[h], kicks, e.hit_n[TM_V_SUB] - sub0, e.hat_n - hat0, held_steps, wb, wall_then, crashed ? ", a crash" : "");
                if (kicks || wb != want || brk) bad++;
                if (e.hit_n[TM_V_SUB] == sub0 || e.hat_n == hat0) bad++;
                if (HOLD[h] < 2 && !t && (rose || crashed)) bad++;
                if (HOLD[h] == 3 && wall_then < 0.74f) bad++;
                if (HOLD[h] >= 4 && (wall_then < 0.99f || !crashed)) bad++;
                if (!t && wall_held > 0.01f) bad++;      /* nothing swells while it is held */
            } else {
                printf("  TEMPER %.1f, held past the cap: kicks under the hand %u; back by itself after %u steps (b %d, the wall at %.2f%s); let go and taken again: kicks in the next 40 steps %u\n",
                       t ? 0.5 : 0.0, kicks, held_steps, cap_b, wall_then, crashed ? ", a crash" : "", again);
                if (kicks || cap_b != 0 || held_steps < 256u || held_steps > 256u + 20u || wall_then < 0.99f || !crashed || again) bad++;
            }
        }
    must(bad == 0, "a hand's drop: a kick under the hand, a voice that stopped with it, a break, or a return without its weight");
}

/* the arranger's sections: all four come, each on a 16-bar line, never more voices than the section's budget, a voice that
 * left rests before it returns, and the bleep's motif is repeated far more often than it changes. Every PEAK that follows a
 * DEVELOPMENT lands with THE WALL after a break (no temper here, so no fit comes between), and no bar of a PEAK's first
 * eight is a break's. Seeds 3 and 4 are there for that: one PEAK in ten had no lead-in, and some began inside a break */
static void t_sec(void)
{
    static float l[64], rr[64];
    static const int BUDGET[TM_NSEC] = { 0, 2, 3, 1 };
    static const uint32_t SEED[4] = { 5, 3, 4, 3 }, MINS[4] = { 60, 40, 40, 40 };
    static const float TEMPER[4] = { 0.0f, 0.0f, 0.0f, 0.5f };    /* the last with a temper: there a PEAK began inside a 16-bar break */
    int i, s, seen = 0, off_line = 0, over = 0, early = 0, nsec = 0, same = 0, calls = 0, peaks = 0, walled = 0, young = 0;
    tm_event ev;
    printf("sec\n");
    for (s = 0; s < 4; s++) {
        uint32_t total = MINS[s] * 60u * SR, done, left_at[TM_NV], peak_t = 0, wall_t = 0;
        int last_bar = -1, sec_at = 0, was = TM_SEC_FOUND, due = 0, young_bar = -1;
        uint8_t pst[6], pno[6], pn = 0;
        memset(space, 0, sizeof space);
        memset(left_at, 0, sizeof left_at);
        cast0 = 0;
        temper0 = TEMPER[s];
        tm_init(&e, SR, SEED[s]);
        cast0 = 1;
        temper0 = 0.0f;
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
                    if (ev.a == TM_SEC_PEAK && was == TM_SEC_DEVEL && TEMPER[s] == 0.0f) {   /* with a temper a fit may come between */
                        peaks++;
                        peak_t = ev.t;
                        due = 1;
                    }
                    was = ev.a;
                }
                if (ev.type == TM_EV_WALL && ev.a == 0 && ev.b == 0)
                    wall_t = ev.t;
                if (ev.type == TM_EV_CAST && ev.a < TM_NV) {
                    int n = 0;
                    for (i = TM_V_PAD; i < TM_NV; i++) n += e.cast >> i & 1;
                    if (ev.b && bar - sec_at > 0 && n > BUDGET[e.sec]) over++;
                    if (ev.b && left_at[ev.a] && bar - (int)left_at[ev.a] < 16) early++;
                    if (!ev.b) left_at[ev.a] = (uint32_t)bar;
                }
            }
            if (due) {                   /* the section and its wall are sent from the same bar line: the same sample */
                walled += wall_t == peak_t;
                due = 0;
            }
            if (e.sec == TM_SEC_PEAK && e.sec_age < 8 && e.brk_to > 0.5f && e.dark == 0 && e.ten == 0 && !e.hush && bar != young_bar) {
                young++;
                young_bar = bar;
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
    }
    printf("  seeds 5, 3, 4 (60, 40, 40 minutes) and 3 with TEMPER at 0.5 (40): %d sections (%x seen), %d off a 16-bar line, %d entries over the budget, %d back before resting; the motif the same as the call before %d of %d times\n",
           nsec, seen, off_line, over, early, same, calls);
    printf("  PEAKs after a DEVELOPMENT (no temper): %d, with THE WALL on their one %d; bars of a break in a PEAK's first eight (all four): %d\n", peaks, walled, young);
    must(seen == 0xf, "a section never came");
    must(off_line == 0, "a section changed off a 16-bar line");
    must(over == 0, "a section let in more voices than its budget");
    must(early == 0, "a voice came back before it had rested");
    must(calls > 50 && same * 10 >= calls * 6, "the motif changes more often than it repeats");
    must(peaks >= 12 && walled == peaks, "a PEAK came after a DEVELOPMENT with no break before it or no WALL on its one");
    must(young == 0, "a break ran in a PEAK's first eight bars");
}

/* a key on a voice the arranger has out (the white keys, and a turned knob, which makes its voice speak): the note is
 * heard, stopped and running. The entrance took a bar and the struck note was over before the fader was up; stopped, the
 * arrangement waits where it is, and there was no sound at all */
static void t_key(void)
{
    static float l[64], rr[64], tap[TM_NTAP][64];
    static const char *const VN[TM_NV] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick" };
    int mode, v, i, c;
    tm_event ev;
    for (mode = 0; mode < 2; mode++)     /* 0: stopped, the key three seconds later; 1: running */
        for (v = TM_V_PAD; v < TM_NV; v++) {
            uint32_t done = 0, key = 0, win = v == TM_V_PAD ? 4u * SR : SR, n = 0;
            int armed = 0, keyed = 0, st = v == TM_V_PAD ? TM_TAP_PAD : v == TM_V_CHORD ? TM_TAP_MID : TM_TAP_TOP;
            double sq = 0, lvl;
            float g0 = 0, cg = 0;
            memset(space, 0, sizeof space);
            cast0 = 0;
            tm_init(&e, SR, 1);
            cast0 = 1;
            tm_set(&e, TM_P_ARC, 1.0f);
            tm_space(&e, space, TM_SPACE_FLOATS);
            for (c = 0; c < TM_NTAP; c++) e.tap[c] = tap[c];
            while (done < 600u * SR && n < win) {
                /* the pad out of the cast is a dark bed now, not silence: for it "out" is its filter's fader down */
                if (!armed && done > 30u * SR && !(e.cast >> v & 1u) && e.cast_g[v] == 0.0f
                    && (v == TM_V_PAD ? e.p_fol : e.vgain[v]) < 1e-6f
                    && (!mode || (e.call < 0 && e.brk_to == 0.0f))) {
                    armed = 1;
                    if (!mode) tm_run(&e, 0);
                    key = mode ? done : done + 3u * SR - (3u * SR) % 64u;
                }
                if (armed && !keyed && done >= key) {
                    tm_agent(&e, TM_A_CHORD, v);
                    keyed = 1;
                    g0 = e.vgain[v];
                    cg = e.cast_g[v];
                }
                tm_render(&e, l, rr, 64);
                while (tm_poll(&e, &ev)) ;
                if (keyed)
                    for (i = 0; i < 64; i++, n++) sq += (double)tap[st][i] * tap[st][i];
                done += 64u;
            }
            lvl = db(sq / (n + 1e-9));
            printf("  %s, %-5s cast out, its key: fader at the key %.2f (the arranger's %.2f), its stem over the next %u s %.1f dB\n",
                   mode ? "running" : "stopped", VN[v], g0, cg, win / SR, lvl);
            must(keyed, "the voice was never cast out");
            must(cg >= 0.6f, "the key did not bring the voice to the arranger's aim");
            if (v != TM_V_PAD)           /* the pad comes with its ATTACK */
                must(g0 >= 0.3f, "the voice's fader was down when the key's note was struck");
            if (!mode)                   /* running, the stem has other voices in it: the fader is the measure there */
                must(lvl > -60.0, "a key on a cast-out voice made no sound while stopped");
        }
}

/* a key on any page but ARP (tm_play): the voice plays the corridor's place, counted from the sub's root. Every root and
 * every place is in the corridor and climbs; each voice, stopped and running, strikes that note's pitch class and is heard;
 * a muted voice says so and is not struck; and the same in any block size */
static double pc_cents(double hz)        /* a frequency's place in its octave over A, in cents (0..1200) */
{
    double c = fmod(1200.0 * log2(hz / 440.0), 1200.0);
    return c < 0 ? c + 1200.0 : c;
}

static void t_play(void)
{
    static float l[256], rr[256], tap[TM_NTAP][256];
    static const char *const VN[TM_NV] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick" };
    static const int CORR_PC[6] = { 0, 2, 3, 5, 7, 10 }, ROOT[4] = { 33, 31, 36, 28 };
    int r, d, v, mode, k, i, c, off_pc = 0, not_up = 0, root_off = 0;
    uint32_t hash[2] = { 0, 0 };
    tm_event ev;
    printf("play\n");
    for (r = 0; r < 4; r++) {            /* every root, every place */
        int last = -1;
        tm_init(&e, SR, 1);
        e.s_note = ROOT[r];
        for (d = 0; d < 16; d++) {
            int n = tm_key_note(&e, d), pc = ((n - 57) % 12 + 12) % 12, ok = 0;
            for (i = 0; i < 6; i++) ok |= pc == CORR_PC[i];
            off_pc += !ok;
            not_up += n <= last;
            if (d == 0) root_off += (n - ROOT[r]) % 12 != 0;
            last = n;
        }
    }
    printf("  four roots, sixteen places: off the corridor %d, not climbing %d, place 0 not the root %d\n", off_pc, not_up, root_off);
    must(!off_pc && !not_up && !root_off, "a key's place is not the corridor's, counted from the root");
    for (mode = 0; mode < 2; mode++)     /* 0: stopped; 1: running, the arranger on */
        for (v = 0; v < TM_NV; v++) {
            int st = v == TM_V_KICK ? TM_TAP_KICK : v == TM_V_SUB ? TM_TAP_SUB : v == TM_V_PAD ? TM_TAP_PAD : v == TM_V_CHORD ? TM_TAP_MID : TM_TAP_TOP;
            uint32_t done = 0, n = 0, h0 = e.hit_n[v];
            int keys = 0, said = 0, wrong = 0, hit0;
            double sq = 0, worst = 0;
            memset(space, 0, sizeof space);
            cast0 = !mode;
            tm_init(&e, SR, 2);
            cast0 = 1;
            tm_set(&e, TM_P_UNZ, 0.0f);
            tm_space(&e, space, TM_SPACE_FLOATS);
            for (c = 0; c < TM_NTAP; c++) e.tap[c] = tap[c];
            if (!mode) tm_run(&e, 0);
            hit0 = (int)e.hit_n[v];
            (void)h0;
            while (done < 26u * SR) {
                if (done >= 20u * SR && keys < 4 && (done - 20u * SR) % (SR / 2u) < 256u) {
                    int want = tm_key_note(&e, 3 * keys + 1);
                    double hz = 0, cents;
                    tm_play(&e, v, 3 * keys + 1);
                    keys++;
                    while (tm_poll(&e, &ev))
                        if (ev.type == TM_EV_KEY && ev.a == v && ev.b == want) said++;
                    switch (v) {
                    case TM_V_KICK: hz = e.k_f1; break;
                    case TM_V_SUB: hz = e.s_key_hz; break;
                    case TM_V_PAD:
                        for (i = 0; i < TM_NVOICE; i++)
                            if (e.v[i].cell >= 0 && (tm_cell_note(e.v[i].cell) - want) % 12 == 0) hz = e.v[i].hz;
                        break;
                    case TM_V_CHORD: hz = e.c_inc[0] / e.hz2inc; break;
                    case TM_V_BLEEP: hz = e.bl.inc / e.hz2inc; break;
                    case TM_V_HATS: hz = e.h_kinc / e.hz2inc; break;
                    default: hz = e.tk_base / e.hz2inc; break;
                    }
                    cents = hz > 0 ? fabs(pc_cents(hz) - pc_cents(440.0 * pow(2.0, (want - 69) / 12.0))) : 1200.0;
                    if (cents > 600.0) cents = 1200.0 - cents;
                    if (v == TM_V_CHORD) {   /* the chord: its lowest note is one of the corridor's (it is the machine's voicing moved) */
                        double pc = pc_cents(hz), best = 1200;
                        for (i = 0; i < 6; i++) { double x = fabs(pc - 100.0 * CORR_PC[i]); if (x > 600) x = 1200 - x; if (x < best) best = x; }
                        cents = best;
                    }
                    if (cents > worst) worst = cents;
                    wrong += cents > 12.0;
                }
                tm_render(&e, l, rr, 256);
                while (tm_poll(&e, &ev)) ;
                for (i = 0; i < 256; i++) {
                    must(l[i] == l[i] && rr[i] == rr[i], "a non-finite sample");
                    if (done >= 20u * SR) { sq += (double)tap[st][i] * tap[st][i]; n++; }
                }
                done += 256u;
            }
            printf("  %s, %-5s four keys: said %d, struck off their note %d (the worst %.1f cents), heard %u, its stem after %.1f dB\n",
                   mode ? "running" : "stopped", VN[v], said, wrong, worst, e.hit_n[v] - (uint32_t)hit0, db(sq / (n + 1e-9)));
            must(said == 4, "a key did not say what it played");
            must(!wrong, "a key struck a note that is not its own");
            must(db(sq / (n + 1e-9)) > -60.0, "keys made no sound");
        }
    {   /* a muted voice: said, not struck */
        uint32_t h;
        int said0 = 0;
        tm_init(&e, SR, 2);
        tm_mute(&e, 1u << TM_V_BLEEP);
        h = e.hit_n[TM_V_BLEEP];
        tm_play(&e, TM_V_BLEEP, 0);
        while (tm_poll(&e, &ev)) if (ev.type == TM_EV_KEY && ev.a == TM_V_BLEEP && ev.b == 0) said0++;
        printf("  the bleep muted, a key: said muted %d, struck %u\n", said0, e.hit_n[TM_V_BLEEP] - h);
        must(said0 == 1 && e.hit_n[TM_V_BLEEP] == h, "a key played a muted voice");
    }
    for (k = 0; k < 2; k++) {            /* the same in blocks of 256 and of 64: the keys fall on the same samples */
        uint32_t done = 0, h = 2166136261u;
        int block = k ? 64 : 256, kk = 0;
        cast0 = 0;
        tm_init(&e, SR, 5);
        cast0 = 1;
        while (done < 40u * SR - (40u * SR) % 256u) {     /* a whole number of either block */
            if (done % 11264u == 0u && done >= 10u * SR && kk < 64) {
                tm_play(&e, kk % TM_NV, (kk * 5) % 16);
                kk++;
            }
            tm_render(&e, l, rr, block);
            while (tm_poll(&e, &ev)) ;
            for (i = 0; i < block; i++) {
                uint32_t a, b;
                memcpy(&a, &l[i], 4);
                memcpy(&b, &rr[i], 4);
                h = (h ^ a) * 16777619u;
                h = (h ^ b) * 16777619u;
            }
            done += (uint32_t)block;
        }
        hash[k] = h;
    }
    printf("  keys on every voice, blocks of 256 and 64: %08x %08x\n", hash[0], hash[1]);
    must(hash[0] == hash[1], "keys sound different in another block size");
}

/* a staged set (a vibe): nothing of it is heard before the one, no kick in the fill, the echo empty when it lands,
 * and the same in any block size */
static void t_swap(void)
{
    static float l[256], rr[256], dl[256];
    uint32_t hash[2] = { 0, 0 }, wall_at = 0, armed = (uint32_t)(30.3 * SR);
    int k, kicks_in_fill = 0, early = 0;
    double echo_after = 0;
    float tempo0 = 0.0f;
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
        tempo0 = e.par[TM_P_TEMPO];          /* as built (tm_defaults.h), whatever that is */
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
            if (staged && !wall_at && e.swap && e.par[TM_P_TEMPO] != tempo0) early = 1;
            while (tm_poll(&e, &ev)) {
                if (!k && ev.type == TM_EV_WALL && ev.a == 5 && !wall_at) wall_at = ev.t;
                if (!k && ev.type == TM_EV_KICK && staged && !wall_at && ev.t > armed) kicks_in_fill++;
            }
            for (i = 0; i < n; i++) {
                uint32_t t = done + (uint32_t)i;
                h = (h ^ (uint16_t)(int16_t)lrintf(l[i] * 30000.0f)) * 16777619u;
                /* the space runs at half the rate: on an odd sample the one still holds the sample before it */
                if (!k && wall_at && t >= wall_at + 2u && t < wall_at + SR / 50u && fabs(dl[i]) > echo_after) echo_after = fabs(dl[i]);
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

/* ------------------------------------------------------------------ the weather --- */
/* what a hand does in a weather run, at its sample (blocks are cut there, as the renderer cuts them) */
enum { WA_SET, WA_ANCHOR, WA_HOLD, WA_TOUCH, WA_MARK, WA_MUTATE, WA_DROP };
typedef struct { double t; int kind, a; float v; } wx_act;

/* where a knob's three shares should stand, worked out again here from the table (tm_wx_row) and what the engine
 * shows: the walks, the tension, the macros; then the cap and the edge rule. raw: FXDUCK and SCRUNCH, the exceptions */
static void wx_want(const tm_engine *g, int p, double *w, double *t, double *m, int *raw)
{
    double par = g->par[p], edge = 4.0 * (par < 0.5 ? par : 1.0 - par), cap, sum, k = 1.0, h = g->par[TM_P_HEAT];
    double mac[3];
    int i, src, q;
    float r;
    static const int MP[3] = { TM_P_DEPTH, TM_P_HEAT, TM_P_GRAVITY };
    for (i = 0; i < 3; i++) {
        double v = g->par[MP[i]];
        mac[i] = v < 0.48 ? (v - 0.48) / 0.48 : v > 0.52 ? (v - 0.52) / 0.48 : 0.0;
    }
    *w = *t = *m = 0.0;
    *raw = 0;
    for (i = 0; tm_wx_row(i, &src, &q, &r); i++) {
        if (q != p) continue;
        if (src <= TM_WX_W43) *w += g->wx_free ? 0.0 : (double)g->wx[src] * 2.0 * g->par[TM_P_SPIN] * r;
        else if (src == TM_WX_TENS) *t += g->wx_free ? 0.0 : (double)g->tens * r;
        else if (src == TM_WX_DUCK) { *m += (mac[0] > 0.0 ? mac[0] : 0.0) * r; *raw = 1; }
        else if (src == TM_WX_SCR) { *m += (h > 0.75 ? (h - 0.75) * 4.0 : 0.0) * r; *raw = 1; }
        else *m += mac[src - TM_WX_DEPTH] * r;
    }
    if (*raw) return;
    if (edge > 1.0) edge = 1.0;
    cap = (p >= TM_PV(TM_V_KICK, 0) && p < TM_PV(TM_V_SUB, 0)) || (p >= TM_DP(TM_V_KICK, 0) && p < TM_DP(TM_V_SUB, 0)) ? 0.06 : 0.25;
    sum = *w + *t + *m;
    if (sum > cap) k = cap / sum; else if (sum < -cap) k = -cap / sum;
    *w *= k * edge; *t *= k * edge; *m *= k * edge;
}

/* the most a knob's rows could add: every source at its end (the walks at this SPIN), before the cap and the edge */
static double wx_reach(const tm_engine *g, int p, int walks_only)
{
    double sum = 0;
    int i, src, q;
    float r;
    for (i = 0; tm_wx_row(i, &src, &q, &r); i++)
        if (q == p && (src <= TM_WX_W43 || !walks_only))
            sum += fabs(r) * (src <= TM_WX_W43 ? 2.0 * g->par[TM_P_SPIN] : 1.0);
    return sum;
}

typedef struct {
    uint32_t hash, mark;                 /* of the whole run, and at the script's WA_MARK */
    int stray, out, ends, notzero, late, held, anchors, refused, muts, walls;
    int jumps;                           /* a block in which a knob stood and its live value moved by over 0.02 */
    float lo[TM_NPARAM], hi[TM_NPARAM];  /* the weather on each knob, least and most (live less par) */
    float set_before, set_after, set_want;
    float par_end[TM_NPARAM];
} wx_out;

/* the shipped machine with a script, in blocks of `block` samples (0: of any size, 1 to 256). look: also what must
 * hold at every block. zero: a knob whose live value must be exactly its par all the way (a send at 0, a knob at 1) */
static void wx_play(uint32_t seed, int secs, int block, const wx_act *act, int nact, const float *par0, int look, wx_out *o)
{
    static float l[256], rr[256], was_par[TM_NPARAM], was_live[TM_NPARAM];
    uint32_t total = (uint32_t)secs * SR, done = 0, h = 2166136261u, rnd = 12345u, quiet_until = 0;
    int ai = 0, i, p, drop = 0;
    uint32_t set_at = 0, hold_at = 0;
    int set_p = -1;
    float held_at[3] = { 0, 0, 0 };
    tm_event ev;
    memset(o, 0, sizeof *o);
    for (p = 0; p < TM_NPARAM; p++) { o->lo[p] = 1.0f; o->hi[p] = -1.0f; }
    memset(space, 0, sizeof space);
    tm_init(&e, SR, seed);
    tm_space(&e, space, TM_SPACE_FLOATS);
    for (p = 0; par0 && p < TM_NPARAM; p++)
        if (par0[p] >= 0.0f) tm_set(&e, p, par0[p]);
    for (p = 0; p < TM_NPARAM; p++) { was_par[p] = e.par[p]; was_live[p] = tm_live(&e, p); }
    while (done < total) {
        int n = block ? block : 1 + (int)((rnd = rnd * 1664525u + 1013904223u) >> 24);
        if (total - done < (uint32_t)n) n = (int)(total - done);
        while (ai < nact && (uint32_t)(act[ai].t * SR) <= done) {
            const wx_act *a = &act[ai++];
            if (a->kind == WA_SET) {
                int sl = e.wx_ix[a->a];
                if (look && sl && set_p < 0) o->set_before = e.wx_sw[sl - 1] + e.wx_st[sl - 1];
                tm_set(&e, a->a, a->v);
                tm_turned(&e, a->a);
                if (look && tm_live(&e, a->a) != a->v) o->notzero++;     /* the hand is heard exactly, at once */
                if (look && sl && set_p < 0) { set_at = done; set_p = a->a; }     /* the first set is the one that is timed */
            } else if (a->kind == WA_ANCHOR) {
                tm_anchor(&e);
            } else if (a->kind == WA_HOLD) {
                tm_wx_hold(&e, a->a);
                if (a->a) { hold_at = done; for (i = 0; i < 3; i++) held_at[i] = e.wx_at[i]; }
                else if (hold_at) { for (i = 0; i < 3; i++) if (e.wx_at[i] != held_at[i]) o->held++; hold_at = 0; }
            } else if (a->kind == WA_TOUCH) tm_touch(&e);
            else if (a->kind == WA_MARK) o->mark = h;
            else if (a->kind == WA_MUTATE) tm_mutate(&e, a->a);
            else if (a->kind == WA_DROP) drop = a->a;
        }
        if (ai < nact && (uint32_t)(act[ai].t * SR) - done < (uint32_t)n)
            n = (int)((uint32_t)(act[ai].t * SR) - done);
        tm_drop(&e, drop);               /* a level, sent every block as the app sends it */
        tm_render(&e, l, rr, n);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_ANCHOR) { if (ev.b) { o->anchors++; quiet_until = done + 2u * SR; } else o->refused++; }
            if (ev.type == TM_EV_MUT) o->muts++;
            if (ev.type == TM_EV_WALL) o->walls++;
        }
        for (i = 0; i < n; i++) {
            h = (h ^ (uint16_t)(int16_t)lrintf((l[i] > 1 ? 1 : l[i] < -1 ? -1 : l[i]) * 32767.0f)) * 16777619u;
            h = (h ^ (uint16_t)(int16_t)lrintf((rr[i] > 1 ? 1 : rr[i] < -1 ? -1 : rr[i]) * 32767.0f)) * 16777619u;
        }
        done += (uint32_t)n;
        if (!look) continue;
        for (p = 0; p < TM_NPARAM; p++) {
            float par = e.par[p], live = tm_live(&e, p), off = live - par;
            int sl = e.wx_ix[p];
            if (par == was_par[p] && fabs(live - was_live[p]) > 0.02) o->jumps++;     /* every share slews: no step */
            was_par[p] = par;
            was_live[p] = live;
            if (!sl) { if (live != par) o->stray++; continue; }      /* a knob with no row: untouched */
            sl--;
            if (off < o->lo[p]) o->lo[p] = off;
            if (off > o->hi[p]) o->hi[p] = off;
            if (!(e.wx_f[sl] & 2)) {
                double edge = 4.0 * (par < 0.5f ? par : 1.0f - par), cap = e.wx_f[sl] & 4 ? 0.06 : 0.25, reach = wx_reach(&e, p, 0);
                if (edge > 1.0) edge = 1.0;
                if (reach < cap) cap = reach;
                /* after an anchor the two shares that did not fold drift to the new place's size: not held to it meanwhile */
                /* the rows' shares stay inside the reach; the live value may add an entrance's share to that (the echo
                 * first, the hats airy and short: outside the cap by design) */
                if (done > quiet_until && (fabs(e.wx_sw[sl] + e.wx_st[sl] + e.wx_sm[sl]) > cap * edge + 1e-5
                                           || fabs(off) > cap * edge + fabs(e.wx_en[sl]) + 1e-5)) o->out++;
                if ((par == 0.0f || par == 1.0f) && live != par) o->ends++;
            }
        }
        if (set_at && done >= set_at + 6u * SR) {    /* six seconds after the set: its weather is back */
            double w, t, m; int raw, sl = e.wx_ix[set_p] - 1;
            wx_want(&e, set_p, &w, &t, &m, &raw);
            o->set_after = e.wx_sw[sl] + e.wx_st[sl];
            o->set_want = (float)(w + t);
            if (e.wx_el[sl] != 1.0f || fabs(o->set_after - o->set_want) > 0.01) o->late++;
            set_at = 0;
        }
    }
    o->hash = h;
    for (p = 0; p < TM_NPARAM; p++) o->par_end[p] = e.par[p];
}

/* the weather: the machine as it ships (the arranger, a temper, the walks) for half an hour, with hands in it */
static void t_weather(void)
{
    static wx_out A64, A256, Arnd, A1, S0, E1;
    static float par0[TM_NPARAM];
    static const wx_act SCRIPT[] = {
        { 120.0, WA_MARK, 0, 0 },
        { 300.25, WA_SET, TM_PV(TM_V_CHORD, TM_VP_TONE), 0.62f },
        { 500.4, WA_ANCHOR, 0, 0 },
        { 700.0, WA_HOLD, 1, 0 }, { 760.0, WA_HOLD, 0, 0 },
        { 900.1, WA_SET, TM_P_ECHO + TM_V_CHORD, 0.0f },
        { 1000.3, WA_SET, TM_PV(TM_V_BLEEP, TM_VP_TONE), 1.0f },
        { 1100.2, WA_TOUCH, 0, 0 },
        { 1200.5, WA_MUTATE, -1, 0 }, { 1203.5, WA_MUTATE, TM_V_CHORD, 0 }, { 1206.5, WA_MUTATE, TM_V_BLEEP, 0 },
        { 1300.0, WA_DROP, 1, 0 }, { 1309.0, WA_DROP, 0, 0 },
    };
    const int NS = (int)(sizeof SCRIPT / sizeof SCRIPT[0]);
    int p, moved = 0, rows = 0, src, q, i;
    float r;
    cast0 = 0; temper0 = 0.5f; wx0 = 0;
    wx_play(5, 1800, 256, SCRIPT, NS, 0, 1, &A256);
    wx_play(5, 1800, 64, SCRIPT, NS, 0, 0, &A64);
    wx_play(5, 1800, 0, SCRIPT, NS, 0, 0, &Arnd);
    wx_play(5, 120, 1, SCRIPT, 1, 0, 0, &A1);
    printf("  30 minutes, a set, an anchor, a hold, a mutate and a drop; blocks of 256, 64 and any size: %08x %08x %08x; its first two minutes, and in blocks of 1: %08x %08x\n",
           A256.hash, A64.hash, Arnd.hash, A256.mark, A1.hash);
    must(A256.hash == A64.hash && A256.hash == Arnd.hash, "the weather differs with the block size");
    must(A256.mark == A1.hash && A64.mark == A1.hash && Arnd.mark == A1.hash, "the weather's first two minutes differ in blocks of 1");
    for (i = 0; tm_wx_row(i, &src, &q, &r); i++) {
        double half = 0.5 * fabs(r);     /* at SPIN in the middle a row's reach is r either way */
        if (src > TM_WX_W43) continue;
        rows++;
        if (A256.hi[q] - A256.lo[q] > half) moved++;
    }
    {   /* every row's knob has a slot: a row past the table's end would be left out without a word */
        int lost = 0, nrow = 0;
        tm_init(&e, SR, 5);
        for (i = 0; tm_wx_row(i, &src, &q, &r); i++, nrow++)
            if (!e.wx_ix[q]) lost++;
        printf("  the table: %d rows on %d knobs, %d slots; rows whose knob has no slot: %d\n", nrow, e.wx_n, TM_WX_NSLOT, lost);
        must(lost == 0 && e.wx_n <= TM_WX_NSLOT, "a row of the weather's table has no slot (TM_WX_NSLOT is too small)");
    }
    printf("  walk rows whose knob moved over more than half the row's reach: %d of %d; a knob with no row moved %d times; outside its reach %d; off an end %d\n",
           moved, rows, A256.stray, A256.out, A256.ends);
    must(A256.stray == 0, "a knob with no row was moved");
    must(A256.out == 0, "a knob's weather left its reach");
    must(A256.ends == 0, "a knob at 0 or at 1 was moved off it");
    printf("  blocks of 256 in which a knob stood and its live value moved by over 0.02: %d\n", A256.jumps);
    must(A256.jumps == 0, "a knob's live value stepped while it stood (a share that is not slewed: an entrance cut short)");
    must(moved >= rows * 3 / 4, "the walks hardly move their knobs");
    printf("  the chord's TONE set at 5:00: its weather %+.3f before, 0 at once (%d not), %+.3f six seconds on (it should be %+.3f)\n",
           A256.set_before, A256.notzero, A256.set_after, A256.set_want);
    must(A256.notzero == 0, "a knob a hand set was not exactly the hand's at once");
    must(A256.late == 0, "a set knob's weather was not back within six seconds");
    must(fabs(A256.set_before) > 0.005, "the set fell where the knob had no weather: the check shows nothing (move it)");
    printf("  anchors landed %d (refused %d); the walks moved under a hold %d times; mutates %d\n", A256.anchors, A256.refused, A256.held, A256.muts);
    must(A256.anchors == 1 && A256.refused == 0, "the anchor did not land once");
    must(A256.held == 0, "a walk moved while it was held");
    must(A256.muts == 3, "a mutate did not answer");
    /* SPIN at 0: no walk moves a knob (the tension still may: it is the arranger's) */
    for (p = 0; p < TM_NPARAM; p++) par0[p] = -1.0f;
    par0[TM_P_SPIN] = 0.0f;
    wx_play(5, 240, 256, 0, 0, par0, 1, &S0);
    for (i = 0, moved = 0; tm_wx_row(i, &src, &q, &r); i++)
        if (src <= TM_WX_W43 && e.wx_sw[e.wx_ix[q] - 1] != 0.0f) moved++;
    printf("  SPIN at 0, four minutes: walk rows with a share left %d; outside %d\n", moved, S0.out);
    must(moved == 0 && S0.out == 0 && S0.stray == 0, "SPIN at 0 still moves a knob");
    /* the ends, with every macro up: a send at 0 stays none and a knob at 1 stays there; the two exceptions move */
    par0[TM_P_SPIN] = 1.0f; par0[TM_P_DEPTH] = 1.0f; par0[TM_P_HEAT] = 1.0f; par0[TM_P_GRAVITY] = 1.0f;
    par0[TM_P_REVERB] = 1.0f; par0[TM_DP(TM_V_HATS, 2)] = 0.0f; par0[TM_P_RUMBLE] = 0.0f;
    wx_play(5, 120, 256, 0, 0, par0, 1, &E1);
    printf("  DEPTH, HEAT, GRAVITY and SPIN at 1, two minutes: off an end %d; FXDUCK reads %.3f and SCRUNCH %.3f (both knobs at 0)\n",
           E1.ends, tm_live(&e, TM_P_FXDUCK), tm_live(&e, TM_P_SCRUNCH));
    must(E1.ends == 0 && E1.stray == 0, "a macro moved a knob off its end");
    must(tm_live(&e, TM_P_ECHO + TM_V_KICK) == 0.0f && e.par[TM_P_ECHO + TM_V_KICK] == 0.0f, "DEPTH opened a send that was at 0");
    must(fabs(tm_live(&e, TM_P_FXDUCK) - 0.30) < 0.01 && e.par[TM_P_FXDUCK] == 0.0f, "DEPTH at 1 does not duck the wash by 0.30");
    must(fabs(tm_live(&e, TM_P_SCRUNCH) - 0.25) < 0.01 && e.par[TM_P_SCRUNCH] == 0.0f, "HEAT at 1 does not bring 0.25 of scrunch");
}

/* THIS ONE: the knobs take their weather and nothing is heard to step */
/* a knob as it is read, less what an entrance adds (that is not the anchor's): the knob and its three shares, held in 0..1.
 * Not tm_live less the entrance: under an entrance the live value can stand at 1, and the remainder then moves as the
 * entrance falls (the tick's echo send, 0.58 with DEPTH's 0.15 and an entrance's 0.31: 0.099 of drift that was nobody's) */
static float wx_bare(const tm_engine *g, int p)
{
    int sl = g->wx_ix[p];
    float v;
    if (!sl || tm_live(g, p) == g->par[p])
        return g->par[p];
    v = g->par[p] + g->wx_sw[sl - 1] + g->wx_st[sl - 1] + g->wx_sm[sl - 1];
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

static void anchor_run(uint32_t seed, int secs, double at, const float *par0, int w43, double *across, double *after, int *folded, float *chord_echo)
{
    static float l[32], rr[32], was[TM_NPARAM], land[TM_NPARAM];
    uint32_t total = (uint32_t)secs * SR, done = 0, t_land = 0, a_at = (uint32_t)(at * SR);
    int p, asked = 0;
    tm_event ev;
    *across = *after = 0.0;
    *folded = -1;
    memset(space, 0, sizeof space);
    tm_init(&e, SR, seed);
    tm_space(&e, space, TM_SPACE_FLOATS);
    for (p = 0; par0 && p < TM_NPARAM; p++)
        if (par0[p] >= 0.0f) tm_set(&e, p, par0[p]);
    if (w43) {                           /* the slowest walk held at its end */
        tm_wx_hold(&e, 1);
        e.wx[2] = e.wx_at[2] = e.wx_to[2] = 1.0f;
    }
    while (done < total) {
        if (!asked && done >= a_at) { tm_anchor(&e); asked = 1; }
        for (p = 0; p < TM_NPARAM; p++)
            was[p] = wx_bare(&e, p);
        tm_render(&e, l, rr, 32);        /* a control tick at a time */
        done += 32;
        while (tm_poll(&e, &ev))
            if (ev.type == TM_EV_ANCHOR && ev.b) { t_land = done; *folded = ev.a; }
        for (p = 0; p < TM_NPARAM; p++) {
            float v = wx_bare(&e, p);
            if (t_land == done) {
                land[p] = v;
                if (fabs(v - was[p]) > *across) *across = fabs(v - was[p]);
            } else if (t_land && done < t_land + 2u * SR && fabs(v - land[p]) > *after)
                *after = fabs(v - land[p]);
        }
    }
    if (chord_echo) *chord_echo = e.par[TM_P_ECHO + TM_V_CHORD];
}

static void t_anchor(void)
{
    static float par0[TM_NPARAM], before[TM_NPARAM];
    double across, after;
    int folded, p, same = 1, ok;
    float ce;
    tm_event ev;
    cast0 = 0; temper0 = 0.0f; wx0 = 0;
    for (p = 0; p < TM_NPARAM; p++) par0[p] = -1.0f;
    par0[TM_P_SPIN] = 1.0f;              /* the walks at their widest */
    anchor_run(6, 330, 320.3, par0, 0, &across, &after, &folded, 0);
    printf("  SPIN at 1, anchored at 5:20: %d knobs took their weather; the largest move of any knob as it is read: %.4f across the one, %.4f in the two seconds after\n",
           folded, across, after);
    must(folded > 0, "the anchor folded nothing");
    must(across <= 0.01, "a knob stepped as the anchor landed");
    must(after <= 0.08, "a knob moved too far after the anchor");
    must(e.wx[0] == 0.0f && e.wx[1] == 0.0f && e.wx[2] == 0.0f, "the walks did not start again from 0");
    par0[TM_P_SPIN] = -1.0f;
    par0[TM_P_ECHO + TM_V_CHORD] = 0.8f; par0[TM_P_DEPTH] = 1.0f;
    anchor_run(6, 40, 30.3, par0, 1, &across, &after, &folded, &ce);
    printf("  the chord's echo send at 0.80, DEPTH at 1, the slow walk at its end: it folds to %.2f; %.4f across the one, %.4f after\n", ce, across, after);
    must(fabs(ce - 0.88f) < 0.011f, "near an end the fold did not take the walk's share (0.80 to 0.88)");
    must(across <= 0.01 && after <= 0.08, "near an end the anchor stepped");
    /* while a set bleeds in it is refused, and no knob moves for it */
    for (p = 0; p < TM_NPARAM; p++) tm_stage(&e, p, e.par[p]);
    tm_stage(&e, TM_P_REVERB, 0.9f);
    tm_bleed(&e, 8);
    for (p = 0; p < TM_NPARAM; p++) before[p] = e.par[p];
    while (tm_poll(&e, &ev)) { }
    ok = tm_anchor(&e);
    for (p = 0; p < TM_NPARAM; p++) if (e.par[p] != before[p]) same = 0;
    folded = -1;
    while (tm_poll(&e, &ev)) if (ev.type == TM_EV_ANCHOR) folded = ev.b;
    printf("  with a set bleeding in: tm_anchor says %d, its event says %d, the knobs %s\n", ok, folded, same ? "stand" : "MOVED");
    must(e.x_on && ok == 0 && folded == 0 && same, "an anchor was taken while a set bled in");
    /* nor when a cut is staged after it in the same bar: the anchor is decided on the one before the set lands */
    {
        static float l[256], rr[256];
        int n, wall = 0;
        tm_init(&e, SR, 2);
        tm_space(&e, space, TM_SPACE_FLOATS);
        for (n = 0; n < 20 * SR / 256; n++) tm_render(&e, l, rr, 256);
        while (tm_poll(&e, &ev)) { }
        for (p = 0; p < TM_NPARAM; p++) tm_stage(&e, p, e.par[p]);
        tm_stage(&e, TM_P_TEMPO, 0.9f);
        tm_anchor(&e);
        tm_swap(&e);
        folded = -1;
        for (n = 0; n < 3 * SR / 256; n++) {
            tm_render(&e, l, rr, 256);
            while (tm_poll(&e, &ev)) {
                if (ev.type == TM_EV_ANCHOR) folded = ev.b;
                if (ev.type == TM_EV_WALL && ev.a == 5) wall = 1;
            }
        }
        printf("  an anchor, then a cut in the same bar: the cut %s, the anchor's event says %d\n", wall ? "lands" : "DID NOT LAND", folded);
        must(wall && folded == 0 && e.par[TM_P_TEMPO] > 0.89f, "an anchor folded the old walks into a set that landed on its one");
    }
    /* a knob just inside an end is never folded onto it: an end is a gate (the chord's echo send at 0.02, the walk at -1) */
    {
        static float l[256], rr[256];
        int n, s;
        tm_init(&e, SR, 1);
        tm_space(&e, space, TM_SPACE_FLOATS);
        tm_set(&e, TM_P_SPIN, 1.0f);
        tm_set(&e, TM_P_ECHO + TM_V_CHORD, 0.02f);
        tm_set(&e, TM_P_ECHO + TM_V_BLEEP, 0.98f);
        tm_wx_hold(&e, 1);
        for (n = 0; n < 3; n++) e.wx[n] = e.wx_at[n] = e.wx_to[n] = n == 2 ? -1.0f : 0.0f;
        for (n = 0; n < 13 * SR / 256; n++) tm_render(&e, l, rr, 256);
        s = e.wx_ix[TM_P_ECHO + TM_V_CHORD] - 1;
        ce = e.wx_sw[s];
        tm_anchor(&e);
        for (n = 0; n < 3 * SR / 256; n++) tm_render(&e, l, rr, 256);
        printf("  the chord's echo send at 0.02 with a walk's share of %.4f folds to %.2f (the bleep's at 0.98 to %.2f)\n",
               ce, e.par[TM_P_ECHO + TM_V_CHORD], e.par[TM_P_ECHO + TM_V_BLEEP]);
        must(ce < -0.005f, "the walk did not reach the chord's echo send (the case is not made)");
        must(e.par[TM_P_ECHO + TM_V_CHORD] >= 0.0099f && e.par[TM_P_ECHO + TM_V_BLEEP] <= 0.9901f, "an anchor folded a knob onto an end (a gate) it was not at");
    }
}

/* DEPTH and HEAT all the way up are a lean, not a level: within 1.5 dB of the defaults, the low band within 1 */
static void t_macros(void)
{
    int k, sd;
    double worst = 0, worst_lo = 0;
    for (sd = 1; sd <= 2; sd++) {
        for (k = 0; k < 2; k++) {
            run_t *r = k ? &B : &A;
            run_init(r, (uint32_t)sd, 300);
            if (k) { r->par[TM_P_DEPTH] = 1.0f; r->par[TM_P_HEAT] = 1.0f; }
            run(r);
        }
        printf("  seed %d, DEPTH 1 and HEAT 1 against the defaults: rms %+.2f dB (%.2f, %.2f), the low band %+.2f dB, the high band %+.2f dB, the delay %+.1f dB, the cavern %+.1f dB\n",
               sd, B.rms_db - A.rms_db, A.rms_db, B.rms_db, B.lo_db - A.lo_db, B.hi_db - A.hi_db,
               B.stem_db[TM_TAP_DELAY] - A.stem_db[TM_TAP_DELAY], B.stem_db[TM_TAP_CAVERN] - A.stem_db[TM_TAP_CAVERN]);
        if (fabs(B.rms_db - A.rms_db) > worst) worst = fabs(B.rms_db - A.rms_db);
        if (fabs(B.lo_db - A.lo_db) > worst_lo) worst_lo = fabs(B.lo_db - A.lo_db);
        must(B.bad == 0 && B.peak <= 1.0, "the macros at their ends clip or are not finite");
        must(B.stem_db[TM_TAP_DELAY] - A.stem_db[TM_TAP_DELAY] > 1.0, "DEPTH at 1 brings no more echo");
    }
    must(worst <= 1.5, "DEPTH and HEAT at 1 are a level, not a lean (over 1.5 dB)");
    must(worst_lo <= 1.0, "DEPTH and HEAT at 1 move the low band by over 1 dB");
}

/* GRAVITY turned and turned back, at FILTER 50 (the master open: its low-pass comes in) and 51 (a high-pass: GRAVITY
 * leaves it alone), and a hand taking FILTER from 50 to 49: twins of one seed, one turned. In the 128 samples after each
 * turn the turned one's largest one-sample step is no larger than the other's, but for a little (the low-pass smooths a
 * transient; it came in from a state of 0 and stepped by up to 0.89 of full scale, and 51 crossed the middle) */
static tm_engine gA, gB;
static float gsA[TM_SPACE_FLOATS], gsB[TM_SPACE_FLOATS];
static double grav_run(int blocks)
{
    float la[32], ra[32], lb[32], rb[32];
    static float pa, pb;
    double ma = 0.0, mb = 0.0;
    int t, i;
    for (t = 0; t < blocks; t++) {
        tm_render(&gA, la, ra, 32);
        tm_render(&gB, lb, rb, 32);
        for (i = 0; i < 32; i++) {
            if (t < 4) {
                if (fabs(la[i] - pa) > ma) ma = fabs(la[i] - pa);
                if (fabs(lb[i] - pb) > mb) mb = fabs(lb[i] - pb);
            }
            pa = la[i];
            pb = lb[i];
        }
    }
    return mb - ma;
}
static void grav_clicks(void)
{
    static const struct { float f; int p; float v; } TURN[3] = { { 0.50f, TM_P_GRAVITY, 1.0f }, { 0.51f, TM_P_GRAVITY, 1.0f }, { 0.50f, TM_P_FILTER, 0.49f } };
    static const int AT[4] = { 14000, 15123, 17777, 31000 };
    double worst = 0.0;
    int c, sd, k;
    for (c = 0; c < 3; c++)
        for (sd = 1; sd <= 3; sd++)
            for (k = 0; k < 4; k++) {
                double up, back;
                float was;
                tm_init(&gA, SR, (uint32_t)sd);
                tm_init(&gB, SR, (uint32_t)sd);
                tm_space(&gA, gsA, TM_SPACE_FLOATS);
                tm_space(&gB, gsB, TM_SPACE_FLOATS);
                tm_set(&gA, TM_P_FILTER, TURN[c].f);
                tm_set(&gB, TM_P_FILTER, TURN[c].f);
                grav_run(AT[k]);
                was = gB.par[TURN[c].p];
                tm_set(&gB, TURN[c].p, TURN[c].v);
                up = grav_run(6900);
                tm_set(&gB, TURN[c].p, was);
                back = grav_run(128);
                if (up > worst) worst = up;
                if (back > worst) worst = back;
            }
    printf("  turned at FILTER 50 and 51, and FILTER 50 to 49 by hand, three seeds, four times: the turned one's one-sample step over the other's, at the most %.4f\n", worst);
    must(worst < 0.03, "GRAVITY or a hand brings the master filter in with a step (a click)");
}

/* GRAVITY tilts: heavy has more under 100 Hz against over 2 kHz than light */
static void t_gravity(void)
{
    double tilt[3];
    int k;
    for (k = 0; k < 3; k++) {
        run_t *r = &A;
        run_init(r, 1, 240);
        r->par[TM_P_DENSITY] = 0.8f;
        r->par[TM_P_GRAVITY] = 0.5f * (float)k;
        run(r);
        tilt[k] = r->lo_db - r->hi_db;
        printf("  gravity %.1f: rms %.2f dB, the low band %.2f, the high band %.2f, low less high %.2f\n", 0.5 * k, r->rms_db, r->lo_db, r->hi_db, tilt[k]);
        must(r->bad == 0 && r->peak <= 1.0, "gravity clips or is not finite");
    }
    must(tilt[2] - tilt[1] > 1.0 && tilt[1] - tilt[0] > 0.5, "GRAVITY does not tilt the low band against the high");
    grav_clicks();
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

/* ---------------------------------------------------------------- LOW BLOW --- */
/* LOW BLOW (vibes.h) and PATIENCE: the machine as shipped (arranger, temper and weather on), the vibe loaded on the first
 * one as the device loads it, left alone. Measured against what was measured of the record (Hard Wax's previews of Bug vs
 * Hawtin): every band within 5 dB of the reference against 25-80 Hz (the aim is 4), the middle at least 20 dB under the
 * bottom, the low end mono, the top wide, the bottom steady (its level in 10 s windows within 2.5 dB over any 90 s after
 * the first 30; the aim is 2), 122 BPM, and nothing the world keeps out: no peak, no pad, chord or bleep cast, no fit. And the
 * groove moves inside itself: the top wide inside each hit (|r| in 10 ms windows), the walks of PATIENCE's groove going somewhere, the
 * kick a brief impact and the sub swelling back after it. DROPS stays the hand's: turned up, the breaks come */
typedef struct { double b0, b2, a1, a2, x1, x2, y1, y2; } lb_bq;
static void lb_bp(lb_bq *f, double lo, double hi)
{
    double f0 = sqrt(lo * hi), bw = hi / lo, q = sqrt(bw) / (bw - 1.0), w = 6.283185307179586 * f0 / SR, al = sin(w) / (2.0 * q), a0 = 1.0 + al;
    memset(f, 0, sizeof *f);
    f->b0 = al / a0; f->b2 = -al / a0; f->a1 = -2.0 * cos(w) / a0; f->a2 = (1.0 - al) / a0;
}
static double lb_run(lb_bq *f, double x)
{
    double y = f->b0 * x + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
    return y;
}
static int lb_vibe(void)
{
    int k;
    for (k = 0; k < NVIBE; k++)
        if (!strcmp(VIBE_NAME[VIBE_SLOT(k)], "LOW BLOW"))
            return k;
    return -1;
}
typedef struct {
    double rel[6], corr[6], spread, bpm, corr50, gv_lo[5], gv_hi[5], fold[2][48];
    double by[3][2][60];                 /* heard by the walks' sign (- then +): the kick's stem, the sub's (10 ms bins), the top's 220..280 ms (1 ms) */
    int peaks, casts, fits, walls, brks;
} lb_out;
static void lb_play(uint32_t seed, int secs, int vibe, float patience, float drops, lb_out *o)     /* drops >= 0: DROPS turned to it at 15 s */
{
    static const double LB_B[6][2] = { { 25, 80 }, { 80, 180 }, { 180, 400 }, { 400, 1500 }, { 1500, 5000 }, { 5000, 11000 } };
    static float l[256], rr[256], tk[256], ts[256], tt[256];
    double by_n[3][2][60];
    int sg[3] = { -1, -1, -1 };
    static double w10[128];
    lb_bq f[6][2][2];
    double ll[6] = { 0 }, lr2[6] = { 0 }, lr[6] = { 0 }, q[3] = { 0 }, cs = 0.0, fold_n[48] = { 0 };
    uint32_t done = 0, total = (uint32_t)secs * SR, from = 30u * SR, kq[16], lastk = 0, win = SR / 100u;
    int i, j, k, nw = secs / 10, nk = 0, ki = 0, ncs = 0;
    tm_event ev;
    memset(o, 0, sizeof *o);
    memset(w10, 0, sizeof w10);
    for (k = 0; k < 5; k++) { o->gv_lo[k] = 1e9; o->gv_hi[k] = -1e9; }
    for (i = 0; i < 6; i++) for (j = 0; j < 2; j++) for (k = 0; k < 2; k++) lb_bp(&f[i][j][k], LB_B[i][0], LB_B[i][1]);
    memset(space, 0, sizeof space);
    tm_init(&e, SR, seed);
    tm_space(&e, space, TM_SPACE_FLOATS);
    if (vibe >= 0) {                     /* as vibe_go stages it: the table over the knobs as built, the kept ones where they stand */
        for (i = 0; i < TM_NPARAM; i++) tm_stage(&e, i, VIBE_KEEPS(i) ? e.par[i] : 0.01f * (float)tm_par0(i));
        for (i = 0; VIBE[vibe][i][0] != 255u; i++) tm_stage(&e, VIBE[vibe][i][0], 0.01f * (float)VIBE[vibe][i][1]);
        tm_swap(&e);
    } else
        tm_set(&e, TM_P_PATIENCE, patience);
    e.tap[TM_TAP_KICK] = tk;
    e.tap[TM_TAP_SUB] = ts;
    e.tap[TM_TAP_TOP] = tt;
    memset(by_n, 0, sizeof by_n);
    while (done < total) {
        int n = total - done < 256u ? (int)(total - done) : 256;
        if (drops >= 0.0f && done >= 15u * SR && done < 15u * SR + 256u)
            tm_set(&e, TM_P_DROPS, drops);
        tm_render(&e, l, rr, n);
        while (tm_poll(&e, &ev)) {
            if (ev.type == TM_EV_SEC && ev.a == TM_SEC_PEAK) o->peaks++;
            if (ev.type == TM_EV_CAST && ev.b == 1 && (ev.a == TM_V_PAD || ev.a == TM_V_CHORD || ev.a == TM_V_BLEEP)) o->casts++;
            if (ev.type == TM_EV_FIT) o->fits++;
            if (ev.type == TM_EV_WALL) o->walls++;
            if (ev.type == TM_EV_DROP && ev.b == 0 && ev.t >= from) o->brks++;     /* not the intro's four bars */
            if (ev.type == TM_EV_KICK && ev.a >= 89 && nk < 16) kq[nk++] = ev.t;    /* the kicks this block: the beat's fold starts at each */
        }
        sg[0] = e.gv_w[1] > 0.3f ? 1 : e.gv_w[1] < -0.3f ? 0 : -1;     /* this block's: a long kick or a short one, a slow swell or a fast one, */
        sg[1] = e.gv_w[2] > 0.3f ? 1 : e.gv_w[2] < -0.3f ? 0 : -1;
        sg[2] = e.gv_swn > 0.02f ? 1 : e.gv_swn < -0.02f ? 0 : -1;      /* the off-beat pulled or pushed by 1.5 ms and more */
        if (done >= from && e.step) {    /* the groove's walks, as far as they went */
            for (k = 0; k < 5; k++) {
                double g = k ? e.gv_w[k] : e.gv_swn;
                if (g < o->gv_lo[k]) o->gv_lo[k] = g;
                if (g > o->gv_hi[k]) o->gv_hi[k] = g;
            }
        }
        for (i = 0; i < n; i++, done++) {
            if (ki < nk && done >= kq[ki])
                lastk = kq[ki++];
            for (k = 0; k < 6; k++) {
                double a = lb_run(&f[k][0][1], lb_run(&f[k][0][0], l[i])), b = lb_run(&f[k][1][1], lb_run(&f[k][1][0], rr[i]));
                if (done < from) continue;
                ll[k] += a * a; lr2[k] += b * b; lr[k] += a * b;
                if (!k) w10[done / (10u * SR)] += (a * a + b * b) * 0.5;
                if (k == 5) {            /* the top's width inside 10 ms: a hit panned whole to one side is 1 there (|r|) */
                    q[0] += a * a; q[1] += b * b; q[2] += a * b;
                    if (done % win == win - 1u) {
                        if (q[0] > 1e-7 * win && q[1] > 1e-7 * win) { cs += fabs(q[2]) / sqrt(q[0] * q[1]); ncs++; }     /* a hit panned out of phase is as mono */
                        q[0] = q[1] = q[2] = 0.0;
                    }
                }
            }
            if (done >= from && lastk && done - lastk < 48u * SR / 100u) {     /* the kick and the sub (the roll with it) over the beat, 10 ms a bin */
                j = (int)((done - lastk) / (SR / 100u));
                o->fold[0][j] += (double)tk[i] * tk[i];
                o->fold[1][j] += (double)ts[i] * ts[i];
                fold_n[j] += 1.0;
                for (k = 0; k < 2; k++)
                    if (sg[k] >= 0) { o->by[k][sg[k]][j] += (double)(k ? ts[i] * ts[i] : tk[i] * tk[i]); by_n[k][sg[k]][j] += 1.0; }
                k = (int)((done - lastk) / (SR / 1000u)) - 220;
                if (sg[2] >= 0 && k >= 0 && k < 60) { o->by[2][sg[2]][k] += (double)tt[i] * tt[i]; by_n[2][sg[2]][k] += 1.0; }
            }
        }
        nk = ki = 0;
    }
    o->corr50 = ncs ? cs / ncs : 1.0;
    for (k = 0; k < 3; k++) for (i = 0; i < 2; i++) for (j = 0; j < 60; j++)
        o->by[k][i][j] = 10.0 * log10(o->by[k][i][j] / (by_n[k][i][j] + 1e-30) + 1e-30);
    for (j = 0; j < 48; j++)
        for (k = 0; k < 2; k++)
            o->fold[k][j] = 10.0 * log10(o->fold[k][j] / (fold_n[j] + 1e-30) + 1e-30);
    for (k = 0; k < 6; k++) {
        o->rel[k] = 10.0 * log10((ll[k] + lr2[k]) / (ll[0] + lr2[0] + 1e-30) + 1e-30);
        o->corr[k] = lr[k] / sqrt(ll[k] * lr2[k] + 1e-30);
    }
    for (j = 3; j + 9 <= nw; j++) {      /* 10 s windows from 30 s on, nine at a time */
        double mn = 1e9, mx = -1e9;
        for (k = j; k < j + 9; k++) {
            double d = 10.0 * log10(w10[k] + 1e-30);
            if (d < mn) mn = d;
            if (d > mx) mx = d;
        }
        if (mx - mn > o->spread) o->spread = mx - mn;
    }
    o->bpm = SR * 60.0 / (4.0 * e.step_len);
}

static void t_lowblow(void)
{
    static const double REF[6] = { 0.0, -5.8, -15.1, -25.4, -19.8, -14.7 };     /* the record, against its 25-80 Hz */
    static const char *const GV[5] = { "the pocket", "the kick's length", "the sub's swell", "the off-beat's length", "the roll's length" };
    int v = lb_vibe(), i, k, wc = cast0, wx = wx0;
    float wt = temper0;
    uint32_t seed;
    lb_out o;
    must(v >= 0, "no vibe is named LOW BLOW");
    if (v < 0) return;
    for (i = 0; VIBE[v][i][0] != 255u; i++)
        must(!VIBE_KEEPS(VIBE[v][i][0]), "LOW BLOW sets a knob every vibe keeps: the row is dead");
    cast0 = 0; wx0 = 0; temper0 = 0.01f * (float)tm_par0(TM_P_TEMPER);      /* as shipped */
    for (seed = 1; seed <= 2; seed++) {
        double sw = 0.0, sk = -1e9, s0, s_hi = -1e9, p_hi = -1e9;
        int at = 0;
        lb_play(seed, 300, v, 0.0f, -1.0f, &o);
        printf("  seed %u, five minutes, against 25-80 Hz (the record's in brackets):", seed);
        for (k = 1; k < 6; k++) printf(" %+.1f (%+.1f)", o.rel[k], REF[k]);
        printf("\n    L/R correlation by band: %.3f %.3f %.3f %.3f %.3f %.3f, the top in 10 ms %.3f; the bottom's largest spread over 90 s %.2f dB; %.1f BPM\n",
               o.corr[0], o.corr[1], o.corr[2], o.corr[3], o.corr[4], o.corr[5], o.corr50, o.spread, o.bpm);
        printf("    peaks %d, pad, chord or bleep cast in %d times, fits %d, walls %d, breaks %d\n", o.peaks, o.casts, o.fits, o.walls, o.brks);
        printf("    the groove's walks:");
        for (k = 0; k < 5; k++) printf(" %s %+.2f..%+.2f;", GV[k], o.gv_lo[k], o.gv_hi[k]);
        printf("\n    over the beat, 10 ms a bin, dB: kick");
        for (k = 0; k < 48; k += 3) printf(" %.0f", o.fold[0][k]);
        printf("\n                                      sub ");
        for (k = 0; k < 48; k += 3) printf(" %.0f", o.fold[1][k]);
        printf("\n");
        for (k = 1; k < 6; k++)
            must(fabs(o.rel[k] - REF[k]) < 5.0, "a band is more than 5 dB from the record's");
        must(o.rel[3] < -20.0, "the middle is not 20 dB under the bottom");
        must(o.corr[0] > 0.97 && o.corr[1] > 0.97 && o.corr[2] > 0.97, "the low end is not mono");
        must(o.corr[5] < 0.8, "the top is not wide");
        must(o.corr50 < 0.75, "the top is wide only from hit to hit: each hit is mono inside itself");     /* as built 0.59 and 0.65; no side 0.90; a hard pan a hit 0.83 */
        must(o.spread < 2.5, "the bottom moves by 2.5 dB or more in 90 s");
        must(fabs(o.bpm - 122.0) < 0.5, "not 122 BPM");
        must(o.peaks == 0 && o.casts == 0 && o.fits == 0, "something came in to make up for the groove (a peak, the pad, the chord, the bleep, a fit)");
        must(o.walls <= 1 && o.brks == 0, "walls or breaks piled up (the one a vibe lands with is all)");
        for (k = 0; k < 5; k++)
            must(o.gv_hi[k] - o.gv_lo[k] > (k ? 0.6 : 0.05), "a walk of the groove stood still");
        /* impact, then swell: the kick's loudest bin is in its first 30 ms, it is 9 dB down by 150 and under the sub from 200 on;
           the sub (the roll on it) is at its lowest in the kick's first 50 ms and comes back at least 4 dB by 230 ms, before the
           off-beat's low pulse, which is over that again */
        s0 = o.fold[1][0];
        for (k = 0; k < 48; k++) {
            if (o.fold[0][k] > sk) { sk = o.fold[0][k]; at = k; }
            if (k < 5 && o.fold[1][k] < s0) s0 = o.fold[1][k];
            if (k >= 10 && k < 23 && o.fold[1][k] > s_hi) s_hi = o.fold[1][k];      /* before the off-beat's pulse (246 ms) */
        }
        sw = s_hi - s0;
        for (k = 23; k < 34; k++)
            if (o.fold[1][k] > p_hi) p_hi = o.fold[1][k];
        {   /* heard, not only walked: the kick at 100..140 ms long against short, the sub at 50..150 ms after a fast swell
               against a slow one, and where the off-beat's top reaches half its height, pulled against pushed */
            double kd = 0.0, sd = 0.0, on[2] = { 0.0, 0.0 };
            for (k = 10; k < 14; k++) kd += (o.by[0][1][k] - o.by[0][0][k]) / 4.0;
            for (k = 5; k < 15; k++) sd += (o.by[1][0][k] - o.by[1][1][k]) / 10.0;     /* each against its own level late in the beat */
            for (k = 25; k < 45; k++) sd -= (o.by[1][0][k] - o.by[1][1][k]) / 20.0;
            for (i = 0; i < 2; i++) {
                double mx = -1e9;
                for (k = 0; k < 60; k++) if (o.by[2][i][k] > mx) mx = o.by[2][i][k];
                for (k = 0; k < 60 && o.by[2][i][k] < mx - 6.0; k++) ;
                on[i] = 220.0 + k;
            }
            printf("    heard: the kick at 100..140 ms %+.1f dB long against short; the sub at 50..150 ms against its own 250..450 %+.1f dB fast swell against slow;"
                   " the off-beat's top up at %.0f ms pushed, %.0f ms pulled\n", kd, sd, on[0], on[1]);
            must(kd > 1.0, "the kick's length walk is not heard in the kick");
            must(sd > 1.0, "the sub's swell walk is not heard in the sub");
            must(on[1] - on[0] >= 2.0, "the pocket does not move the off-beat");
        }
        printf("    the kick loudest at %d0 ms, %.1f dB down by 150 ms; the sub %.1f dB up from its low after the kick by 230 ms, and the"
               " off-beat's pulse %.1f dB over that\n", at, sk - o.fold[0][15], sw, p_hi - s_hi);
        must(at < 3 && o.fold[0][15] < sk - 9.0, "the kick is not a brief impact");
        for (k = 20; k < 45; k++)
            must(o.fold[0][k] < o.fold[1][k], "the kick is still over the sub after 200 ms");
        must(sw > 4.0, "the sub does not swell back after the kick");
        must(p_hi > s_hi + 1.0, "no low movement on the off-beat between the kicks");
    }
    /* DROPS is the hand's: turned up under LOW BLOW, the breaks come (PATIENCE keeps the peaks out, not the breaks) */
    lb_play(1, 300, v, 0.0f, 1.0f, &o);
    printf("  DROPS turned to 1 at 15 s: breaks %d, walls %d, peaks %d\n", o.brks, o.walls, o.peaks);
    must(o.brks > 0 && o.peaks == 0, "a hand on DROPS is not heard under LOW BLOW, or a peak came");
    cast0 = wc; wx0 = wx; temper0 = wt;
}

/* PATIENCE alone, over the machine as built with the arranger on: at 0 it peaks and casts its middle; at 1 it does not */
static void t_patience(void)
{
    int wc = cast0, wx = wx0;
    lb_out a, b;
    cast0 = 0; wx0 = 0;
    lb_play(1, 420, -1, 0.0f, -1.0f, &a);
    lb_play(1, 420, -1, 1.0f, -1.0f, &b);
    printf("  patience at 0: peaks %d, pad, chord or bleep cast in %d times; at 1: %d and %d; the middle against the bottom %+.1f and %+.1f dB\n",
           a.peaks, a.casts, b.peaks, b.casts, a.rel[3], b.rel[3]);
    must(a.peaks > 0 && a.casts > 0, "at 0 the machine as built did not peak (the check shows nothing)");
    must(b.peaks == 0 && b.casts == 0, "at 1 a peak came, or the pad, the chord or the bleep");
    must(b.rel[3] < a.rel[3] - 2.0, "at 1 the middle is not carved out");
    cast0 = wc; wx0 = wx;
}

/* ---- hatknobs: every hats knob, a quarter turn at a time, heard on the hats and in the mix ----
 * Evan, 2026-12-14: "most things i tried to do to the hats here made no noticable impact on sound". The machine as shipped
 * (arranger, weather, temper on) in his state (SCRUNCH .62, JUICE .54, WHO .83, FOUNDATION, the hats held by a hand), at
 * each KIND: a hand turns one knob at 8 s (and keeps the hats), and 8.5..28.5 s are measured. Each step of a quarter
 * (0 > .25 > .5 > .75 > 1) must move a measure of the hats' own (dry stereo, `htap`) and one of the master past a threshold:
 * 3 dB of level (the hats' LEVEL only: anything else must move more than its level), a third of an octave of a centroid or
 * a band's lower edge, 35% of a decay or of a hit's fall before the next one, 3 dB of side against mid, 20% of hits a
 * bar, 0.15 of flatness or 6 dB of a peak over the spectrum's median; in the master, 3 dB in 4..8 or 8..16 kHz (at the
 * hats' hits, or over the window), the same octave and decay figures over 4 kHz at the hats' hits. One seed: the same
 * engine turns every knob, so a row differs from its neighbour by the knob alone. */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define HK_NFFT 4096
#define HK_NB (HK_NFFT / 2 + 1)
#define HK_OF 1024
#define HK_SETTLE (8u * SR)
#define HK_W0 (HK_SETTLE + SR / 2u)
#define HK_N (20 * SR)

typedef struct {
    double h_rms, h_cent3k, h_edge10, h_sm, h_flat, h_peaky, t20[2], dip[2], hits_bar, h_b[4], h_tot;
    double o_b48, o_b816, o_cent3k, o_edge, o_pk, o_sm4k, m_b48, m_b816, m_t20[2], m_dip[2];
    int sec;
} hk_row;

static double hk_db(double x) { return 10.0 * log10(x + 1e-20); }

static void hk_fft(double *re, double *im, int n)
{
    int i, j, k, m;
    for (i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    static double tw_r[HK_NFFT / 2], tw_i[HK_NFFT / 2];       /* the twiddles, once: n is always HK_NFFT */
    if (tw_r[0] == 0.0)
        for (j = 0; j < HK_NFFT / 2; j++) { tw_r[j] = cos(-2.0 * M_PI * j / HK_NFFT); tw_i[j] = sin(-2.0 * M_PI * j / HK_NFFT); }
    for (m = 2; m <= n; m <<= 1) {
        for (k = 0; k < n; k += m)
            for (j = 0; j < m / 2; j++) {
                double wr = tw_r[j * (HK_NFFT / m)], wi = tw_i[j * (HK_NFFT / m)];
                double xr = re[k + j + m / 2] * wr - im[k + j + m / 2] * wi, xi = re[k + j + m / 2] * wi + im[k + j + m / 2] * wr;
                re[k + j + m / 2] = re[k + j] - xr; im[k + j + m / 2] = im[k + j] - xi;
                re[k + j] += xr; im[k + j] += xi;
            }
    }
}

/* the power spectrum, L and R summed, Hann frames hopped by half, averaged */
static void hk_spectrum(const float *l, const float *r, int n, double *ps)
{
    static double re[HK_NFFT], im[HK_NFFT];
    int f, i, c, frames = 0;
    memset(ps, 0, sizeof(double) * HK_NB);
    for (f = 0; f + HK_NFFT <= n; f += HK_NFFT / 2) {
        for (c = 0; c < 2; c++) {
            const float *x = c ? r : l;
            for (i = 0; i < HK_NFFT; i++) { re[i] = x[f + i] * (0.5 - 0.5 * cos(2.0 * M_PI * i / HK_NFFT)); im[i] = 0; }
            hk_fft(re, im, HK_NFFT);
            for (i = 0; i < HK_NB; i++) ps[i] += re[i] * re[i] + im[i] * im[i];
        }
        frames++;
    }
    for (i = 0; i < HK_NB; i++) ps[i] /= (frames ? frames : 1) * (double)HK_NFFT * 0.375;
}

static double hk_band(const double *ps, double lo, double hi)
{
    double s = 0, hz = (double)SR / HK_NFFT;
    int i;
    for (i = 1; i < HK_NB; i++)
        if (i * hz >= lo && i * hz < hi) s += ps[i];
    return s;
}

static double hk_cent(const double *ps, double lo)
{
    double s = 0, c = 0, hz = (double)SR / HK_NFFT;
    int i;
    for (i = 1; i < HK_NB; i++)
        if (i * hz >= lo) { s += ps[i]; c += ps[i] * i * hz; }
    return c / (s + 1e-30);
}

static double hk_edge(const double *ps, double lo)     /* where a tenth of the power over lo lies under */
{
    double tot = 0, acc = 0, hz = (double)SR / HK_NFFT;
    int i;
    for (i = 1; i < HK_NB; i++) if (i * hz >= lo) tot += ps[i];
    for (i = 1; i < HK_NB; i++) if (i * hz >= lo) { acc += ps[i]; if (acc >= 0.1 * tot) return i * hz; }
    return 0;
}

static int hk_cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }

static double hk_peaky(const double *ps)               /* 2..16 kHz: the loudest bin over the median, dB */
{
    static double so[HK_NB];
    double hz = (double)SR / HK_NFFT, mx = 0;
    int i, cnt = 0;
    for (i = 1; i < HK_NB; i++)
        if (i * hz >= 2000 && i * hz < 16000) { so[cnt++] = ps[i]; if (ps[i] > mx) mx = ps[i]; }
    qsort(so, (size_t)cnt, sizeof(double), hk_cmpd);
    return hk_db(mx) - hk_db(so[cnt / 2]);
}

/* each hit: its fall to 20 dB down (a line through the 1 ms levels from its loudest ms, up to 40 dB down or the next
 * hit; the median), and its dip (the loudest ms against the last 3 ms before the next hit); closed [0] and open [1] */
static void hk_hits(const float *l, const float *r, int n, const uint32_t *on, const uint8_t *op, int non, double *t20, double *dip)
{
    static double T[2][4096], D[2][4096];
    int k, c, nt[2] = { 0, 0 }, nd[2] = { 0, 0 };
    const int ms = SR / 1000;
    for (c = 0; c < 2; c++) t20[c] = dip[c] = 0;
    for (k = 0; k < non; k++) {
        long a = (long)on[k] - (long)HK_W0, b = k + 1 < non ? (long)on[k + 1] - (long)HK_W0 : n, j, q, jp = 0;
        double d[128], pk = -1e9;
        int nf = 0, f, o = op[k] != 0;
        if (a < 0 || a >= n) continue;
        if (b > n) b = n;
        for (j = a, f = 0; j + ms <= b && f < 128; j += ms, f++) {
            double s = 0;
            for (q = j; q < j + ms; q++) s += (double)l[q] * l[q] + (double)r[q] * r[q];
            d[f] = hk_db(s / ms);
            nf = f + 1;
            if (f < 6 && d[f] > pk) { pk = d[f]; jp = f; }
        }
        if (nf < 2 || pk < -110 || nt[o] >= 4096) continue;
        if (nf >= 8) {
            double v = (d[nf - 1] + d[nf - 2] + d[nf - 3]) / 3.0;
            D[o][nd[o]++] = pk - (v < pk - 60 ? pk - 60 : v);
        }
        {
            double sx = 0, sy = 0, sxx = 0, sxy = 0, slope;
            int m = 0;
            for (f = (int)jp; f < nf && f <= jp + 100 && d[f] > pk - 40; f++) { sx += f; sy += d[f]; sxx += (double)f * f; sxy += f * d[f]; m++; }
            if (m >= 3) {
                slope = (m * sxy - sx * sy) / (m * sxx - sx * sx);
                if (slope < -0.05) T[o][nt[o]++] = 20.0 / -slope;
            } else if (m >= 1)
                T[o][nt[o]++] = 1.0;
        }
    }
    for (c = 0; c < 2; c++) {
        if (nt[c]) { qsort(T[c], (size_t)nt[c], sizeof(double), hk_cmpd); t20[c] = T[c][nt[c] / 2]; }
        if (nd[c]) { qsort(D[c], (size_t)nd[c], sizeof(double), hk_cmpd); dip[c] = D[c][nd[c] / 2]; }
    }
}

/* a 1024-sample Hann frame from each onset, averaged: ps L and R summed, pm mid, pside side */
static void hk_onsets(const float *l, const float *r, int n, const uint32_t *on, int non, double *ps, double *pm, double *pside)
{
    static double re[HK_NFFT], im[HK_NFFT], re2[HK_NFFT], im2[HK_NFFT];
    int k, i, cnt = 0;
    memset(ps, 0, sizeof(double) * HK_NB); memset(pm, 0, sizeof(double) * HK_NB); memset(pside, 0, sizeof(double) * HK_NB);
    for (k = 0; k < non; k++) {
        long a = (long)on[k] - (long)HK_W0;
        if (a < 0 || a + HK_OF > n) continue;
        for (i = 0; i < HK_NFFT; i++) {
            double w = i < HK_OF ? 0.5 - 0.5 * cos(2.0 * M_PI * i / HK_OF) : 0;
            re[i] = i < HK_OF ? 0.5 * (l[a + i] + r[a + i]) * w : 0; im[i] = 0;
            re2[i] = i < HK_OF ? 0.5 * (l[a + i] - r[a + i]) * w : 0; im2[i] = 0;
        }
        hk_fft(re, im, HK_NFFT);
        hk_fft(re2, im2, HK_NFFT);
        for (i = 0; i < HK_NB; i++) {
            double m2 = re[i] * re[i] + im[i] * im[i], s2 = re2[i] * re2[i] + im2[i] * im2[i];
            pm[i] += m2; pside[i] += s2; ps[i] += 2 * (m2 + s2);
        }
        cnt++;
    }
    for (i = 0; i < HK_NB && cnt; i++) { ps[i] /= cnt * HK_OF * 0.375; pm[i] /= cnt * HK_OF * 0.375; pside[i] /= cnt * HK_OF * 0.375; }
}

static float *hk_hl, *hk_hr, *hk_ml, *hk_mr, *hk_xl, *hk_xr;
static tm_engine hk_e;                   /* the machine where the hand comes, kept: every row of a state and a kind starts from it */
static float hk_sp[TM_SPACE_FLOATS];
static uint32_t hk_t0;                   /* the sample the hand comes at */

/* the places a hand turns the hats in: Evan's (SCRUNCH .62, JUICE .54, WHO .83, FOUNDATION, the hats held from the start, 8 s
 * in); a DEVELOPMENT and a PEAK as shipped, the hats held from the turn (the unz has the off-beats there); the same two
 * with nobody holding the hats (the arranger's hats, a turn is a tm_set alone); and Evan's with SCRUNCH, JUICE and WHO all
 * at 1 (only printed: the fold's own hash fills 4..8 kHz of the master there, see t_hatknobs) */
enum { HK_EVAN, HK_DEV, HK_PEAK, HK_DEV_FREE, HK_PEAK_FREE, HK_SCR1, HK_NST };
static const struct { const char *name; unsigned seed; int sec, keep, scr; } HK_ST[HK_NST] = {
    { "Evan's FOUNDATION", 1, TM_SEC_FOUND, 1, 1 }, { "a DEVELOPMENT, held", 2, TM_SEC_DEVEL, 2, 0 },
    { "a PEAK, held", 1, TM_SEC_PEAK, 2, 0 }, { "a DEVELOPMENT, nobody holding the hats", 3, TM_SEC_DEVEL, 0, 0 },
    { "a PEAK, nobody holding the hats", 3, TM_SEC_PEAK, 0, 0 }, { "Evan's, SCRUNCH JUICE WHO at 1", 1, TM_SEC_FOUND, 1, 2 },
};

/* the machine as shipped (the real tm_init: arranger, weather and temper as built) in a state, the hats at a KIND, rendered
 * to where the hand comes: 8 s in Evan's; else two bars into the first stretch of the state's section that holds for the
 * whole window (looked ahead on a copy). Kept in hk_e and hk_sp */
static void hk_prep(int st, float kind)
{
    static float l[64], r[64];
    uint32_t t = 0, in = 0, u;
    int k;
    guards += e.bad_n;
    memset(space, 0, sizeof space);
    (tm_init)(&e, SR, HK_ST[st].seed);
    tm_space(&e, space, TM_SPACE_FLOATS);
    if (HK_ST[st].scr) {
        float v = HK_ST[st].scr == 2 ? 1.0f : 0.0f;
        tm_set(&e, TM_P_SCRUNCH, v > 0.0f ? v : 0.62f);
        tm_set(&e, TM_P_SCRUNCH + 1, v > 0.0f ? v : 0.54f);
        tm_set(&e, TM_P_SCRUNCH + 3, v > 0.0f ? v : 0.83f);
    }
    tm_set(&e, TM_PV(TM_V_HATS, TM_VP_KIND), kind);
    if (HK_ST[st].keep == 1)
        tm_keep(&e, TM_V_HATS, 64);
    for (;;) {
        if (HK_ST[st].sec == TM_SEC_FOUND && HK_ST[st].keep == 1 ? t >= HK_SETTLE
            : e.sec == HK_ST[st].sec && t >= HK_SETTLE && ++in > (uint32_t)(2.0f * 16.0f * e.step_len / 64.0f)) {
            int held = 1;
            if (HK_ST[st].sec == TM_SEC_FOUND)
                break;                   /* Evan's: 8 s in, as he was */
            hk_e = e;                    /* does the section hold to the window's end? (looked ahead, then put back) */
            memcpy(hk_sp, space, sizeof space);
            if (HK_ST[st].keep == 2)
                tm_keep(&e, TM_V_HATS, 64);
            for (u = 0; u < HK_W0 - HK_SETTLE + (uint32_t)HK_N && held; u += 64) {
                tm_render(&e, l, r, 64);
                held = e.sec == HK_ST[st].sec;
            }
            e = hk_e;
            memcpy(space, hk_sp, sizeof space);
            if (held)
                break;
            in = 0;
        } else if (e.sec != HK_ST[st].sec)
            in = 0;
        k = HK_ST[st].sec == TM_SEC_FOUND && HK_ST[st].keep == 1 && HK_SETTLE - t < 64u ? (int)(HK_SETTLE - t) : 64;
        tm_render(&e, l, r, k);
        t += (uint32_t)k;
        must(t < 400u * SR, "no stretch of the section to turn the hats in");
        if (t >= 400u * SR)
            break;
    }
    hk_t0 = t;
    hk_e = e;
    memcpy(hk_sp, space, sizeof space);
}

/* one row: from the kept machine, a hand turns knob p to v, and 0.5..20.5 s after it are measured */
static void hk_run(int st, int p, float v, hk_row *o)
{
    static float l[64], r[64], hl[64], hr[64];
    static uint32_t on[8192];
    static uint8_t onk[8192];
    static double ps[HK_NB], mps[HK_NB], ops[HK_NB], opm[HK_NB], ops2[HK_NB], ohs[HK_NB], ohm[HK_NB], ohs2[HK_NB];
    uint32_t t, h0 = 0, w0 = (uint32_t)(SR / 2);
    int i, k, nw = 0, ch, st2;
    double bars = 1, M = 0, S = 0, lg = 0, ar = 0, hz = (double)SR / HK_NFFT;
    int cnt = 0;
    guards += e.bad_n;
    e = hk_e;                            /* its lent memory is space, put back as it was */
    memcpy(space, hk_sp, sizeof space);
    e.bad_n = 0;
    tm_set(&e, p, v);
    if (HK_ST[st].keep)
        tm_keep(&e, TM_V_HATS, 64);
    e.htap[0] = hl; e.htap[1] = hr;
    e.h_on = on; e.h_onk = onk; e.h_on_cap = 8192; e.h_on_n = 0;
    for (t = 0; t < w0 + (uint32_t)HK_N;) {
        k = 64;
        if (t < w0 && w0 - t < (uint32_t)k) k = (int)(w0 - t);
        if (t == w0) { h0 = e.h_on_n; bars = 20.0 / (16.0 * e.step_len / SR); }
        tm_render(&e, l, r, k);
        if (t >= w0)
            for (i = 0; i < k; i++) { hk_hl[nw] = hl[i]; hk_hr[nw] = hr[i]; hk_ml[nw] = l[i]; hk_mr[nw] = r[i]; nw++; }
        t += (uint32_t)k;
    }
    e.htap[0] = e.htap[1] = 0; e.h_on = 0; e.h_onk = 0;
    for (i = 0; i < (int)e.h_on_n; i++)          /* the onsets, as samples of the window */
        on[i] = on[i] - (hk_t0 + w0) + HK_W0;
    for (i = 0; i < nw; i++) {
        double mm = 0.5 * (hk_hl[i] + hk_hr[i]), ss = 0.5 * (hk_hl[i] - hk_hr[i]);
        M += mm * mm; S += ss * ss;
    }
    o->h_rms = hk_db(M / nw);
    o->h_sm = hk_db(S) - hk_db(M);
    hk_spectrum(hk_hl, hk_hr, nw, ps);
    o->h_cent3k = hk_cent(ps, 3000);
    o->h_edge10 = hk_edge(ps, 0);
    for (i = 1; i < HK_NB; i++)
        if (i * hz >= 1000 && i * hz < 18000) { lg += log(ps[i] + 1e-30); ar += ps[i]; cnt++; }
    o->h_flat = exp(lg / cnt) / (ar / cnt + 1e-30);
    o->h_peaky = hk_peaky(ps);
    o->h_b[0] = hk_db(hk_band(ps, 2000, 4000)); o->h_b[1] = hk_db(hk_band(ps, 4000, 8000));
    o->h_b[2] = hk_db(hk_band(ps, 8000, 16000)); o->h_b[3] = hk_db(hk_band(ps, 16000, 20000));
    o->h_tot = hk_db(hk_band(ps, 0, 24000));
    o->hits_bar = (e.h_on_n - h0) / bars;
    o->sec = e.sec;
    hk_hits(hk_hl, hk_hr, nw, on + h0, onk + h0, (int)(e.h_on_n - h0), o->t20, o->dip);
    hk_spectrum(hk_ml, hk_mr, nw, mps);
    o->m_b48 = hk_db(hk_band(mps, 4000, 8000));
    o->m_b816 = hk_db(hk_band(mps, 8000, 16000));
    hk_onsets(hk_ml, hk_mr, nw, on + h0, (int)(e.h_on_n - h0), ops, opm, ops2);
    hk_onsets(hk_hl, hk_hr, nw, on + h0, (int)(e.h_on_n - h0), ohs, ohm, ohs2);
    o->o_b48 = hk_db(hk_band(ops, 4000, 8000));
    o->o_b816 = hk_db(hk_band(ops, 8000, 16000));
    o->o_cent3k = hk_cent(ops, 3000);
    o->o_edge = hk_edge(ops, 1500);
    o->o_pk = hk_peaky(ops);
    o->o_sm4k = hk_db(hk_band(ops2, 4000, 20000)) - hk_db(hk_band(opm, 4000, 20000));
    {   /* the master over 4 kHz (two 2nd-order high-passes): its fall at the hats' hits */
        double c = cos(2 * M_PI * 4000.0 / SR), al = sin(2 * M_PI * 4000.0 / SR) / 1.41421356, a0 = 1 + al;
        double b0 = (1 + c) / 2 / a0, b1 = -(1 + c) / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0;
        for (ch = 0; ch < 2; ch++) {
            const float *src = ch ? hk_mr : hk_ml;
            float *dst = ch ? hk_xr : hk_xl;
            for (i = 0; i < nw; i++) dst[i] = src[i];
            for (st2 = 0; st2 < 2; st2++) {
                double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
                for (i = 0; i < nw; i++) {
                    double x = dst[i], y = b0 * x + b1 * x1 + b0 * x2 - a1 * y1 - a2 * y2;
                    x2 = x1; x1 = x; y2 = y1; y1 = y;
                    dst[i] = (float)y;
                }
            }
        }
        hk_hits(hk_xl, hk_xr, nw, on + h0, onk + h0, (int)(e.h_on_n - h0), o->m_t20, o->m_dip);
    }
}

static double hk_oct(double a, double b) { return fabs(log2((a > 1 ? a : 1) / (b > 1 ? b : 1))); }
static int hk_ratio(double a, double b, double lo) { return a > lo && b > lo && (a > b ? a / b : b / a) >= 1.35; }

/* what moved from a to b: on the hats (lvl apart: level alone) and in the master; written into hs and ms */
static void hk_verdict(const hk_row *a, const hk_row *b, int *lvl, char *hs, char *ms)
{
    int c;
    *lvl = fabs(a->h_rms - b->h_rms) >= 3;
    hs[0] = ms[0] = 0;
    if (hk_oct(a->h_cent3k, b->h_cent3k) >= 1.0 / 3) strcat(hs, " centroid");
    if (hk_oct(a->h_edge10, b->h_edge10) >= 1.0 / 3) strcat(hs, " edge");
    for (c = 0; c < 2; c++) {
        if (hk_ratio(a->t20[c], b->t20[c], 0) || (c && (a->t20[1] > 0) != (b->t20[1] > 0))) strcat(hs, c ? " open-decay" : " decay");
        if (hk_ratio(a->dip[c], b->dip[c], 0.5)) strcat(hs, c ? " open-dip" : " dip");
    }
    if (fabs(a->h_sm - b->h_sm) >= 3) strcat(hs, " side");
    if (a->hits_bar > 0 && b->hits_bar > 0 && (a->hits_bar > b->hits_bar ? a->hits_bar / b->hits_bar : b->hits_bar / a->hits_bar) >= 1.2) {
        strcat(hs, " hits");
        strcat(ms, " hits");
    }
    if (fabs(a->h_flat - b->h_flat) >= 0.15) strcat(hs, " flatness");
    if (fabs(a->h_peaky - b->h_peaky) >= 6) strcat(hs, " peak");
    for (c = 0; c < 4; c++)          /* an octave band of the hats moving against their whole by 3 dB: a colour, not a level */
        if (a->h_rms > -150 && b->h_rms > -150 && fabs((b->h_b[c] - a->h_b[c]) - (b->h_tot - a->h_tot)) >= 3) {
            strcat(hs, " band");
            break;
        }
    if (fabs(a->o_b816 - b->o_b816) >= 3 || fabs(a->o_b48 - b->o_b48) >= 3) strcat(ms, " band@hits");
    if (hk_oct(a->o_cent3k, b->o_cent3k) >= 1.0 / 3) strcat(ms, " centroid@hits");
    if (hk_oct(a->o_edge, b->o_edge) >= 1.0 / 3) strcat(ms, " edge@hits");
    if (fabs(a->o_pk - b->o_pk) >= 6) strcat(ms, " peak@hits");
    if (fabs(a->m_b816 - b->m_b816) >= 3 || fabs(a->m_b48 - b->m_b48) >= 3) strcat(ms, " band");
    if (fabs(a->o_sm4k - b->o_sm4k) >= 3) strcat(ms, " side@hits");
    for (c = 0; c < 2; c++) {
        if (hk_ratio(a->m_t20[c], b->m_t20[c], 0)) strcat(ms, c ? " open-decay>4k" : " decay>4k");
        if (hk_ratio(a->m_dip[c], b->m_dip[c], 0.5)) strcat(ms, c ? " open-dip>4k" : " dip>4k");
    }
}

static char hk_buf[320][640];               /* the unheard rows, printed only if the check fails */
static int hk_nb;

/* one state: each of the eight knobs 0 > .25 > .5 > .75 > 1 at each KIND (GRIT also .35 > .6 and .4 > .65, across its
 * middle), and KIND's three steps; an unheard row is kept for hk_check to print if the check fails (HATKNOBS_ALL prints
 * every row). Returns the rows that were not heard */
static int hk_state(int st, int *steps)
{
    static const char *const KN[4] = { "noise", "metal", "dusty", "click" };
    static const float KD[4] = { 0.12f, 0.37f, 0.62f, 0.87f };        /* KIND's four places */
    static const int VP[8] = { TM_VP_TUNE, TM_VP_ENV, TM_VP_TONE, TM_VP_LEVEL, -1, -2, -3, -4 };
    static const float GV[4] = { 0.35f, 0.6f, 0.4f, 0.65f };
    static hk_row R[5], G[4], K[4];
    char hs[256], ms[256];
    int kd, q, i, lvl, bad = 0, all = getenv("HATKNOBS_ALL") != 0;
    for (kd = 0; kd < 4; kd++) {
        hk_prep(st, KD[kd]);
        for (q = 0; q < 8; q++) {
            int p = VP[q] >= 0 ? TM_PV(TM_V_HATS, VP[q]) : TM_DP(TM_V_HATS, -VP[q] - 1), n = p == TM_DP(TM_V_HATS, 0) ? 6 : 4;
            for (i = 0; i < 5; i++)
                hk_run(st, p, 0.25f * (float)i, &R[i]);
            if (n > 4)
                for (i = 0; i < 4; i++)
                    hk_run(st, p, GV[i], &G[i]);
            for (i = 0; i < n; i++) {
                const hk_row *a = i < 4 ? &R[i] : &G[2 * (i - 4)], *b = i < 4 ? &R[i + 1] : &G[2 * (i - 4) + 1];
                int ok;
                double x = i < 4 ? 0.25 * i : GV[2 * (i - 4)], y = i < 4 ? 0.25 * (i + 1) : GV[2 * (i - 4) + 1];
                hk_verdict(a, b, &lvl, hs, ms);
                ok = (hs[0] || (lvl && VP[q] == TM_VP_LEVEL)) && ms[0];
                (*steps)++;
                if (!ok) bad++;
                if (all)
                    printf("    %s, %s: %-12s %.2f > %.2f  %s  hats%s%s | mix%s\n", HK_ST[st].name, KN[kd], PAR_NAME(p), x, y,
                           ok ? "ok" : "UNHEARD", lvl ? " level" : "", hs[0] ? hs : (lvl ? "" : " -"), ms[0] ? ms : " -");
                else if (!ok && hk_nb < 320)
                    snprintf(hk_buf[hk_nb++], sizeof hk_buf[0], "    %s, %s: %-12s %.2f > %.2f  UNHEARD  hats%s%s | mix%s",
                             HK_ST[st].name, KN[kd], PAR_NAME(p), x, y, lvl ? " level" : "", hs[0] ? hs : (lvl ? "" : " -"),
                             ms[0] ? ms : " -");
                must(a->sec == b->sec, "a row of hatknobs left its section");
            }
        }
    }
    hk_prep(st, KD[0]);
    for (i = 0; i < 4; i++)                  /* KIND: from noise, a hand turns it to each place */
        hk_run(st, TM_PV(TM_V_HATS, TM_VP_KIND), KD[i], &K[i]);
    for (i = 0; i < 3; i++) {
        int ok;
        hk_verdict(&K[i], &K[i + 1], &lvl, hs, ms);
        ok = hs[0] && ms[0];
        (*steps)++;
        if (!ok) bad++;
        if (all)
            printf("    %s: hats.kind    %s > %s  %s  hats%s%s | mix%s\n", HK_ST[st].name, KN[i], KN[i + 1], ok ? "ok" : "UNHEARD",
                   lvl ? " level" : "", hs[0] ? hs : " -", ms[0] ? ms : " -");
        else if (!ok && hk_nb < 320)
            snprintf(hk_buf[hk_nb++], sizeof hk_buf[0], "    %s: hats.kind    %s > %s  UNHEARD  hats%s%s | mix%s", HK_ST[st].name,
                     KN[i], KN[i + 1], lvl ? " level" : "", hs[0] ? hs : " -", ms[0] ? ms : " -");
    }
    return bad;
}

static void hk_check(const int *sts, int nst, int most)
{
    int i, bad = 0, steps = 0;
    size_t cap = (size_t)HK_N + 64;
    hk_hl = malloc(sizeof(float) * cap); hk_hr = malloc(sizeof(float) * cap);
    hk_ml = malloc(sizeof(float) * cap); hk_mr = malloc(sizeof(float) * cap);
    hk_xl = malloc(sizeof(float) * cap); hk_xr = malloc(sizeof(float) * cap);
    hk_nb = 0;
    for (i = 0; i < nst; i++)
        bad += hk_state(sts[i], &steps);
    if (most >= 0 && bad > most)         /* the rows only when it fails (HATKNOBS_ALL prints every row as it comes) */
        for (i = 0; i < hk_nb; i++)
            puts(hk_buf[i]);
    if (most >= 0) {
        if (bad)
            printf("  %d of %d quarter turns moved nothing past its threshold, on the hats or in the mix (%d allowed)\n", bad, steps,
                   most);
        must(bad <= most, "a quarter turn of a hats knob is not heard");
    } else
        printf("  %d of %d quarter turns not heard in the mix (counted, not failed; HATKNOBS_ALL=1 prints them)\n", bad, steps);
    free(hk_hl); free(hk_hr); free(hk_ml); free(hk_mr); free(hk_xl); free(hk_xr);
}

/* hatknobs: Evan's state, every quarter turn heard. :dev and :peak, the unz on the off-beats and the PEAK's top over the
 * hats; :free, the same with nobody holding the hats. Those three were 169, 183, 87 and 143 of 256 unheard in the reviewers'
 * harness before the unz went through the hats' band; what is left (some 19, 16 and 20 here) is mostly WIDTH under the
 * middle (the master's side above 4 kHz is the echo's, the reverb's and the chord's there: the hats' side moves it under
 * 1 dB) and the hats' lower LEVEL, ENV and OPEN, 45 dB under the mix in a PEAK. Allowed up to a quarter more than that, so a
 * re-voicing that masks the hats again fails here */
static void t_hatknobs(void) { static const int S[1] = { HK_EVAN }; hk_check(S, 1, 0); }
static void t_hatknobs_dev(void) { static const int S[1] = { HK_DEV }; hk_check(S, 1, 24); }
static void t_hatknobs_peak(void) { static const int S[1] = { HK_PEAK }; hk_check(S, 1, 20); }
static void t_hatknobs_free(void) { static const int S[2] = { HK_DEV_FREE, HK_PEAK_FREE }; hk_check(S, 2, 25); }
/* :scrunch, SCRUNCH JUICE WHO at 1: the hats are not folded (they never go in, whatever WHO says), but the fold's own hash fills
 * the master's 4..8 kHz (+11.5 dB with the hats at LEVEL 0), and turns that move the hats mostly there are masked. Counted
 * and printed, not failed: it is what a crumpled sub does to a hat */
static void t_hatknobs_scr(void) { static const int S[1] = { HK_SCR1 }; hk_check(S, 1, -1); }

int main(int argc, char **argv)
{
    static const struct { const char *name; void (*fn)(void); } T[] = {
        { "hatknobs", t_hatknobs }, { "hatknobs:dev", t_hatknobs_dev }, { "hatknobs:peak", t_hatknobs_peak },
        { "hatknobs:free", t_hatknobs_free }, { "hatknobs:scrunch", t_hatknobs_scr },   /* every hats knob a quarter at a time, heard */
        { "determinism", t_determinism }, { "arc", t_arc }, { "itch", t_itch }, { "never", t_never },
        { "calls", t_calls }, { "touch", t_touch }, { "agents", t_agents }, { "corners", t_corners },
        { "gives", t_gives }, { "kept", t_kept }, { "swap", t_swap }, { "bleed", t_bleed }, { "temper", t_temper }, { "cast", t_cast }, { "call", t_call }, { "sec", t_sec }, { "hats", t_hats }, { "top", t_top }, { "drop", t_drop }, { "floor", t_floor }, { "throw", t_throw }, { "key", t_key }, { "play", t_play },
        { "weather", t_weather }, { "anchor", t_anchor }, { "lowblow", t_lowblow }, { "macros", t_macros }, { "mod", t_mod }, { "matter", t_matter }, { "speed", t_speed }, { "long", t_long },
    };
    static const char *const CORNER[TM_NV] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick" };
    const char *name = argc > 1 ? argv[1] : "list";
    unsigned i;
    if (!strcmp(name, "list")) {
        for (i = 0; i < sizeof T / sizeof T[0] - 1; i++)     /* "long" only when asked for */
            printf("%s\n", T[i].name);
        for (i = 0; i < TM_NV; i++)              /* a voice's corners, one check a voice */
            printf("corner:%s\n", CORNER[i]);
        for (i = 0; i < TM_NPARAM; i++)          /* a voice's modulator knobs are in "mod" */
            if (i < TM_P_VOICE || i >= TM_P_X || (i - TM_P_VOICE) % TM_VP_N < 4)
                printf("knob:%s\n", PAR_NAME(i));
        return 0;
    }
    printf("%s\n", name);
    if (!strncmp(name, "corner:", 7)) {
        for (i = 0; i < TM_NV; i++)
            if (!strcmp(name + 7, CORNER[i]))
                break;
        if (i == TM_NV) { fprintf(stderr, "no voice %s\n", name + 7); return 2; }
        t_corner((int)i);
    } else if (!strncmp(name, "knob:", 5)) {
        for (i = 0; i < TM_NPARAM; i++)
            if (!strcmp(name + 5, PAR_NAME(i)))
                break;
        if (i == TM_NPARAM) { fprintf(stderr, "no knob %s\n", name + 5); return 2; }
        if (i == TM_P_PATIENCE) t_patience(); else if (i == TM_P_GRAVITY) t_gravity(); else if (i >= TM_P_SCRUNCH) t_sknob((int)i); else if (i >= TM_P_DEEP) t_dknob((int)i); else if (i >= TM_P_X) t_xknob((int)i); else if (i >= TM_P_VOICE) t_vknob((int)i); else t_knob((int)i);
    } else {
        for (i = 0; i < sizeof T / sizeof T[0]; i++)
            if (!strcmp(name, T[i].name))
                break;
        if (i == sizeof T / sizeof T[0]) { fprintf(stderr, "no check %s\n", name); return 2; }
        T[i].fn();
    }
    guards += e.bad_n;
    if (guards)
        printf("  the pad or the middle was not finite %u times, and a guard emptied its filters\n", guards);
    must(guards == 0, "a filter blew up (the guard hid it from the output)");
    printf(fails ? "  %s: FAILED\n" : "  %s: ok\n", name);
    return fails ? 1 : 0;
}
