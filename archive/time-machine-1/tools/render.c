/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - offline renderer, on the desktop.
 *   render OUT.wav [seconds=1800] [seed=1] [block=256] [option ...]
 * Options, any number, in any order:
 *   NAME=V             a knob, 0..1, from the start: depth heat spin tend walk mutate symmetry decay rate1 rate2 rate3
 *                      amount density arc swing drops reverb delay return filter
 *   touch=SEC          a hand at SEC seconds (the itch drains, new decisions)
 *   set=SEC:NAME:V     a knob turned at SEC (no touch with it: add touch=SEC)
 *   call=SEC:N         the CALL N (0 UNCLE HANDSOME, 1 WHY STILL HERE, 2 CRYING IN ALGORITHMS, 3 BBS REFUGE,
 *                      4 STEREO BAPTISM) at the bar after SEC
 *   agent=SEC:A:V      a key: agent A (0 seed, 1 dust, 2 chord, 3 bell, 4 drop) on voice V (0 kick, 1 sub, 2 pad,
 *                      3 chord, 4 bleep, 5 hats, 6 tick; -1 the agent's own)
 *   wx=0               no weather: no walk, no tension and no entrance moves a knob (the macros still do)
 *   anchor=SEC         THIS ONE (tm_anchor): on the next one the knobs take their walks' share for their own
 *   hold=SEC:ON        FREEZE (tm_wx_hold): the walks stand where they are (ON 1) or walk on (0)
 *   mutate=SEC[:VOICE] MUTATE (tm_mutate): one step of that voice's kept pattern changes (5 the hats, 3 the stab's ring,
 *                      4 the motif; none or -1: the voice in front in a PEAK, the hats elsewhere)
 *   drop=SEC:BARS      DROP (tm_drop): a hand holds the kick out for BARS bars of the tempo as it is at SEC, then lets go
 *   dry=1              no memory for the space: no delay, cavern or rumble
 *   quiet=1            no csv files
 * Blocks are cut at the time of every touch, knob, call and key, so the same script gives the same audio in any block
 * size. Writes OUT.wav (16-bit stereo), OUT.events.csv, OUT.state.csv (one row a second) and OUT.bars.csv, and prints
 * what can be measured without ears.
 * A bar is the engine's own (16 of its steps): the tempo, the itch's drag and a vibe's tempo all move the line. bars.csv
 * has a row a bar that is over: t (where it began, s), the kick's steps, the sub's note, the living cells, and as it
 * began: sec (0 FOUNDATION .. 3 RELEASE), cast (a bit a voice), itch, tk_on (the tick's pattern runs), erode (steps of
 * the bar's hat pattern the itch has taken), vg_hats and vg_tick (what the voice is played at), ten (tender bars left), call (-1: none), brk,
 * bpm (the knob's), len (how long it was, s: the itch drags it). And what sounded in it: hats (the unz too), claps, ticks; k_lost and k_held (kicks the itch took,
 * and held back a 16th). The hats' kept pattern: h_set (steps the bar's pattern has before builds, walls and the itch), h_diff
 * (stored thresholds and conditions, the unz's four with them, that are not the bar before's: 0 inside eight bars), h_new
 * (what the last 8-bar line drew again: a step, 16..19 an unz threshold, 20 all of them). And tens (the tension, 0..1), top
 * (the clap's and the unz's fader), drop (a hand holds the kick out), clang (clangs struck in it: the world's one-shot
 * has no event, and a bar it rings in jumps on no mark). PATIENCE's groove (0 without it): pocket_ms (how far the pocket moves
 * the off-beat, + late), g_kick, g_swell, g_off and g_roll (its walks times PATIENCE: the kick's length, the sub's swell back
 * after the kick, the off-beat's length, the roll's; + longer). tools/unattended.py reads it. */
#include "tm_core.h"
#include "../vibes.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 44100
#define MAXBLOCK 256
#define MAXBARS 8192                     /* the engine's own bars: the tempo, the itch's drag and a stop all move the line */
#define MAXKICKS 32768
#define MAXACT 256

static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void w16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static const char *EV_NAME[TM_NEVTYPE] = { "?", "kick", "sub", "seed", "echo", "mutate", "fade", "drop", "touch",
                                           "phase", "call", "chord", "bleep", "tick", "agent", "wall", "cast", "fit", "sec", "mut", "anchor", "key" };
#define PAR_NAME(i) tm_par_name((int)(i))
static const char *PHASE_NAME[TM_NPHASE] = { "FIDGET", "SETTLE", "CALL", "ITCH" };
static const char *CALL_NAME[TM_NCALL] = { "UNCLE HANDSOME", "WHY STILL HERE", "CRYING IN ALGORITHMS", "BBS REFUGE",
                                           "STEREO BAPTISM" };

typedef struct { uint32_t t; int kind, a, b; float v; } action;   /* kind: 0 touch, 1 set, 2 call, 3 agent */
static action act[MAXACT];
static int nact;

static uint64_t bar_desc[MAXBARS];       /* kick steps | sub note << 16 | cells alive << 24 */
/* a bar as the engine counts it: where it began, and what stood at its first sample */
typedef struct { uint32_t t, c[6], cells; int sub, sec, cast, tk_on, erode, ten, call, brk, h_set, h_diff, h_new, drop; float itch, vg_hats, vg_tick, bpm, tens, top, gv[5]; } bar_row;
static bar_row bars[MAXBARS];

static int bits(uint32_t m) { int n = 0; for (; m; m &= m - 1u) n++; return n; }
static uint32_t kick_t[MAXKICKS];
static float space[TM_SPACE_FLOATS];

static int par_index(const char *s, size_t n)
{
    int i;
    for (i = 0; i < TM_NPARAM; i++)
        if (strlen(PAR_NAME(i)) == n && !strncmp(PAR_NAME(i), s, n))
            return i;
    return -1;
}

static int dup_windows(int nbars, int w, int *first_a, int *first_b)
{
    int a, b, n = 0;
    for (a = 0; a + w <= nbars; a++)
        for (b = a + w; b + w <= nbars; b++)     /* windows that do not overlap */
            if (!memcmp(&bar_desc[a], &bar_desc[b], sizeof(uint64_t) * (size_t)w)) {
                if (!n) { *first_a = a; *first_b = b; }
                n++;
            }
    return n;
}

static int by_time(const void *a, const void *b)
{
    const action *x = a, *y = b;
    return x->t < y->t ? -1 : x->t > y->t;
}

static const char *mmss(uint32_t t, char *b)
{
    snprintf(b, 16, "%u:%02u", t / SR / 60u, t / SR % 60u);
    return b;
}

int main(int argc, char **argv)
{
    int castfree = 0, wxfree = 0, win = 0;
    double wq[TM_NTAP] = { 0 };
    uint32_t wn = 0;
    static int bleed;
    static float wx_lo[TM_NPARAM], wx_hi[TM_NPARAM];     /* what the weather added to a knob (tm_live less the knob), least and most */
    static float ws_lo[TM_NPARAM], ws_hi[TM_NPARAM], wt_lo[TM_NPARAM], wt_hi[TM_NPARAM];    /* of that, the walk's own share and the tension's */
    static uint8_t h_was[36];            /* the hats' stored thresholds and conditions and the unz's four, at the bar line before */
    uint32_t drop_end = 0;               /* a hand's drop (drop=): the sample it lets go at */
    int drop_on = 0, peaks = 0;
    static float par_built[TM_NPARAM];   /* the knobs as tm_init leaves them: what a vibe starts from */
    static float kept[TM_NPARAM];        /* where a hand (set=) left each knob: the ones a vibe keeps must still be there at the end */
    int vibes = 0;
    static tm_engine e;
    static float l[MAXBLOCK], r[MAXBLOCK], tap[TM_NTAP][MAXBLOCK];
    static const char *STEM[TM_NTAP] = { "kick", "sub+rumble", "pad", "middle", "top", "cavern", "delay", "rumble" };
    const char *out = argc > 1 ? argv[1] : "out.wav";
    int secs = argc > 2 ? atoi(argv[2]) : 1800;
    uint32_t seed = argc > 3 ? (uint32_t)strtoul(argv[3], 0, 10) : 1u;
    int block = argc > 4 ? atoi(argv[4]) : 256;
    uint32_t total = (uint32_t)secs * SR, done = 0, hash = 2166136261u;
    char path[1024], tb[16];
    FILE *fw, *fe = 0, *fs = 0, *fb = 0;
    double peak = 0, sum = 0, dc_l = 0, dc_r = 0, min_sum = 0, rms_lo = 1e9, rms_hi = -1e9;
    double near = 0, far = 0, pk[TM_NTAP] = { 0 }, sq[TM_NTAP] = { 0 };
    uint32_t n_near = 0, n_far = 0, bad = 0, clipped = 0, min_n = 0;
    double sec_p = 0, sec_l = 0, slow_p = 0, slow_l = 0, itch_min = 0, off_max = 0;
    int nk = 0, k_lo = 0, nbars = 0, sub_note = 33, nev[TM_NEVTYPE] = { 0 }, i, w, dry = 0, quiet = 0, ai = 0, c;
    int cur = -1;                        /* the bar that sounds: (step - 1) / 16 */
    clock_t c0;
    tm_event ev;

    if (block < 1 || block > MAXBLOCK || secs < 1) {
        fprintf(stderr, "usage: render OUT.wav [seconds] [seed] [block 1..%d] [option ...]\n", MAXBLOCK);
        return 2;
    }
    tm_init(&e, SR, seed);
    for (i = 5; i < argc; i++) {
        const char *eq = strchr(argv[i], '='), *v = eq ? eq + 1 : "";
        size_t n = eq ? (size_t)(eq - argv[i]) : 0;
        action *a = &act[nact];
        int p;
        if (!eq || nact >= MAXACT) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
        if (n == 3 && !strncmp(argv[i], "dry", 3)) dry = atoi(v);
        else if (n == 5 && !strncmp(argv[i], "quiet", 5)) quiet = atoi(v);
        else if (n == 5 && !strncmp(argv[i], "touch", 5)) { a->t = (uint32_t)(atof(v) * SR); a->kind = 0; nact++; }
        else if (n == 4 && !strncmp(argv[i], "call", 4)) {
            double s; int id;
            if (sscanf(v, "%lf:%d", &s, &id) != 2) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 2; a->a = id; nact++;
        } else if (n == 5 && !strncmp(argv[i], "agent", 5)) {
            double s; int ag, vo;
            if (sscanf(v, "%lf:%d:%d", &s, &ag, &vo) != 3) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 3; a->a = ag; a->b = vo; nact++;
        } else if (n == 4 && !strncmp(argv[i], "cast", 4)) castfree = !atoi(v);     /* cast=0  no arranger: every voice in, as before */
        else if (n == 2 && !strncmp(argv[i], "wx", 2)) wxfree = !atoi(v);
        else if (n == 6 && !strncmp(argv[i], "anchor", 6)) { a->t = (uint32_t)(atof(v) * SR); a->kind = 5; nact++; }
        else if (n == 4 && !strncmp(argv[i], "hold", 4)) {
            double s; int on;
            if (sscanf(v, "%lf:%d", &s, &on) != 2) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 6; a->a = on; nact++;
        }
        else if (n == 6 && !strncmp(argv[i], "mutate", 6)) {
            double s; int vo = -1;
            if (sscanf(v, "%lf:%d", &s, &vo) < 1 || vo < -1 || vo >= TM_NV) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 7; a->a = vo; nact++;
        } else if (n == 4 && !strncmp(argv[i], "drop", 4)) {
            double s; int nb;
            if (sscanf(v, "%lf:%d", &s, &nb) != 2 || nb < 1 || nb > 64) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 8; a->a = nb; nact++;
        }
        else if (n == 3 && !strncmp(argv[i], "win", 3)) win = atoi(v);     /* win=SECS  each stem's level, a line a window */
        else if (n == 5 && !strncmp(argv[i], "bleed", 5)) bleed = atoi(v);     /* bleed=BARS  vibes cross in over so many bars (0: cut on the one) */
        else if (n == 4 && !strncmp(argv[i], "vibe", 4)) {      /* vibe=SEC:N  the app's vibe N (0: as built) comes in */
            double s; int id;
            if (sscanf(v, "%lf:%d", &s, &id) != 2 || id < 0 || id >= NVIBE) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(s * SR); a->kind = 4; a->a = id; nact++;
        } else if (n == 3 && !strncmp(argv[i], "set", 3)) {
            const char *c1 = strchr(v, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : 0;
            if (!c2 || (p = par_index(c1 + 1, (size_t)(c2 - c1 - 1))) < 0) { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
            a->t = (uint32_t)(atof(v) * SR); a->kind = 1; a->a = p; a->v = (float)atof(c2 + 1); nact++;
        } else if ((p = par_index(argv[i], n)) >= 0)
            tm_set(&e, p, (float)atof(v));
        else { fprintf(stderr, "bad option %s\n", argv[i]); return 2; }
    }
    qsort(act, (size_t)nact, sizeof act[0], by_time);
    if (!dry)
        tm_space(&e, space, TM_SPACE_FLOATS);
    e.cast_free = (uint8_t)castfree;
    e.wx_free = (uint8_t)wxfree;

    fw = fopen(out, "wb");
    if (!fw) { perror(out); return 1; }
    if (!quiet) {
        snprintf(path, sizeof path, "%s.events.csv", out); fe = fopen(path, "w");
        snprintf(path, sizeof path, "%s.state.csv", out); fs = fopen(path, "w");
        snprintf(path, sizeof path, "%s.bars.csv", out); fb = fopen(path, "w");
        if (!fe || !fs || !fb) { perror(out); return 1; }
        fprintf(fe, "seconds,bar,event,a,b\n");
        fprintf(fs, "second,energy,density,tension,memory,itch,settle,phase,tick_off,cells,w17,w29,w43,tens\n");
        fprintf(fb, "bar,t,kick_steps,sub_note,cells,sec,cast,itch,tk_on,erode,hats,claps,ticks,k_lost,k_held,vg_hats,vg_tick,ten,call,brk,bpm,len,"
                    "h_set,h_diff,h_new,tens,top,drop,clang,pocket_ms,g_kick,g_swell,g_off,g_roll\n");
    }
    fwrite("RIFF", 1, 4, fw); w32(fw, 36u + total * 4u); fwrite("WAVEfmt ", 1, 8, fw);
    w32(fw, 16); w16(fw, 1); w16(fw, 2); w32(fw, SR); w32(fw, SR * 4); w16(fw, 4); w16(fw, 16);
    fwrite("data", 1, 4, fw); w32(fw, total * 4u);

    for (c = 0; c < TM_NTAP; c++) e.tap[c] = tap[c];
    for (c = 0; c < TM_NPARAM; c++) par_built[c] = e.par[c];
    printf("seed %u, %d s, block %d%s\n", seed, secs, block, dry ? ", dry" : "");
    c0 = clock();

    while (done < total) {
        int n = total - done < (uint32_t)block ? (int)(total - done) : block;
        int16_t pcm[2 * MAXBLOCK];
        if (drop_on && drop_end <= done) {               /* the hand lets the kick go */
            tm_drop(&e, 0);
            drop_on = 0;
        }
        while (ai < nact && act[ai].t <= done) {         /* what a hand does, at its sample */
            action *a = &act[ai++];
            if (a->kind == 0) tm_touch(&e);
            else if (a->kind == 1) { tm_set(&e, a->a, a->v); tm_turned(&e, a->a); kept[a->a] = e.par[a->a]; }   /* a hand's turn */
            else if (a->kind == 2) tm_call(&e, a->a);
            else if (a->kind == 4) {
                int q;
                /* as the device loads it (vibe_go): every knob is staged, and those a vibe keeps (the temper, the SOUND
                 * knobs, the scrunch) are staged where they stand. Left unstaged they landed on the engine's stage[],
                 * which nothing had written: all of them at 0 from the first vibe on */
                for (q = 0; q < TM_NPARAM; q++) {
                    if (!vibes) kept[q] = e.par[q];
                    tm_stage(&e, q, VIBE_KEEPS(q) ? e.par[q] : par_built[q]);
                }
                vibes++;
                for (q = 0; VIBE[a->a][q][0] != 255u; q++) tm_stage(&e, VIBE[a->a][q][0], 0.01f * (float)VIBE[a->a][q][1]);
                tm_bleed(&e, bleed);
                printf("  %6s  vibe: %s%s\n", mmss(done, tb), VIBE_NAME[VIBE_SLOT(a->a)], bleed ? " (bleeding in)" : "");
            }
            else if (a->kind == 5) tm_anchor(&e);
            else if (a->kind == 6) tm_wx_hold(&e, a->a);
            else if (a->kind == 7) tm_mutate(&e, a->a);
            else if (a->kind == 8) {
                tm_drop(&e, 1);
                drop_on = 1;
                drop_end = done + (uint32_t)((float)(16 * a->a) * e.step_len);
            }
            else tm_agent(&e, a->a, a->b);
        }
        if (ai < nact && act[ai].t - done < (uint32_t)n)
            n = (int)(act[ai].t - done);
        if (drop_on && drop_end - done < (uint32_t)n)
            n = (int)(drop_end - done);
        tm_render(&e, l, r, n);
        for (c = 0; c < TM_NPARAM; c++) {                /* the weather on each knob: the least and the most it added */
            float off = tm_live(&e, c) - e.par[c];
            if (off < wx_lo[c]) wx_lo[c] = off;
            if (off > wx_hi[c]) wx_hi[c] = off;
            if (e.wx_ix[c]) {
                float sw = e.wx_sw[e.wx_ix[c] - 1], st = e.wx_st[e.wx_ix[c] - 1];
                if (sw < ws_lo[c]) ws_lo[c] = sw;
                if (sw > ws_hi[c]) ws_hi[c] = sw;
                if (st < wt_lo[c]) wt_lo[c] = st;
                if (st > wt_hi[c]) wt_hi[c] = st;
            }
        }
        if (e.step && (int)((e.step - 1u) / 16u) != cur) {       /* a bar began in this block (a block is far shorter than a bar) */
            cur = (int)((e.step - 1u) / 16u);
            if (cur < MAXBARS) {
                bar_row *b = &bars[cur];
                b->t = e.bar_t;
                for (c = 0; c < 6; c++) b->c[c] = e.bar_c[c];
                b->sec = e.sec; b->cast = e.cast; b->itch = e.itch; b->tk_on = e.tk_on; b->erode = bits(e.hat_erode & e.h_set);
                b->vg_hats = e.vgain[TM_V_HATS]; b->vg_tick = e.vgain[TM_V_TICK]; b->ten = e.ten + (e.hush ? 1 : 0); b->call = e.call;
                b->brk = e.brk_to > 0.5f; b->bpm = 60.0f * SR / (4.0f * e.step_len);
                {   /* the hats' kept pattern: how much of it is not the bar before's */
                    uint8_t now[36];
                    int q;
                    for (q = 0; q < 16; q++) { now[q] = e.h_th[q]; now[16 + q] = e.h_cond[q]; }
                    for (q = 0; q < 4; q++) now[32 + q] = (uint8_t)(e.z_th[q] * 255.0f);
                    b->h_diff = 0;
                    for (q = 0; q < 36; q++) b->h_diff += cur > 0 && now[q] != h_was[q];
                    memcpy(h_was, now, sizeof h_was);
                }
                b->h_set = bits(e.h_set); b->h_new = e.h_new; b->tens = e.tens; b->top = e.top_g; b->drop = e.hand_drop == 1;
                b->gv[0] = 600.0f * e.gv_swn * e.step_len / SR;    /* PATIENCE's pocket: how far it moves the off-beat, ms */
                for (c = 1; c < 5; c++) b->gv[c] = e.par[TM_P_PATIENCE] > 0.0f ? e.par[TM_P_PATIENCE] * e.gv_w[c] : 0.0f;
                if (cur > 0) { bars[cur - 1].sub = sub_note; bars[cur - 1].cells = tm_cells_alive(&e); }
                nbars = cur;             /* bars that are over */
            }
        }
        while (tm_poll(&e, &ev)) {
            int bar = cur < 0 ? 0 : cur > 0 && cur < MAXBARS && ev.t < bars[cur].t ? cur - 1 : cur;
            if (fe) fprintf(fe, "%.3f,%d,%s,%d,%d\n", ev.t / (double)SR, bar, EV_NAME[ev.type < TM_NEVTYPE ? ev.type : 0], ev.a, ev.b);
            if (ev.type < TM_NEVTYPE) nev[ev.type]++;
            if (ev.type == TM_EV_KICK) {
                if (nk < MAXKICKS) kick_t[nk++] = ev.t;
                if (bar < MAXBARS) bar_desc[bar] |= 1ull << ev.b;
            }
            if (ev.type == TM_EV_SUB) sub_note = ev.a;
            if (ev.type == TM_EV_PHASE) printf("  %6s  %s%s\n", mmss(ev.t, tb), PHASE_NAME[ev.a % TM_NPHASE], ev.b == 2 ? "  (nobody came: it settles again)" : ev.b ? "  (nobody came: dark for eight bars)" : "");
            if (ev.type == TM_EV_CAST) { static const char *const V[TM_NV + 1] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick", "DOWN TO THE BONES" };
                printf("  %6s      %s%s\n", mmss(ev.t, tb), V[ev.a <= TM_NV ? ev.a : 0], ev.a == TM_NV ? "" : ev.b ? " comes in" : " steps out"); }
            if (ev.type == TM_EV_SEC) printf("  %6s  -- %s, %d bars\n", mmss(ev.t, tb), tm_sec_name(ev.a), ev.b);
            if (ev.type == TM_EV_FIT) printf("  %6s  IT LOST IT (fit %d): a bar of nothing, then %d tender bars\n", mmss(ev.t, tb), ev.a, ev.b);
            if (ev.type == TM_EV_DROP && ev.b == 1) printf("  %6s    a hand holds the kick out\n", mmss(ev.t, tb));
            else if (ev.type == TM_EV_DROP) printf("  %6s    break, %d bars%s\n", mmss(ev.t, tb), ev.a, ev.b == 2 ? " (the dark)" : "");
            if (ev.type == TM_EV_WALL) {
                static const char *const WHY[8] = { "after the break", "woken by hands", "relief from the itch", "back from the dark", "after the CALL", "a vibe landed", "it came back", "the hand let go" };
                /* a hand's drop comes back by how long it was held (reason 7): under two bars the kick is simply there, from two a wall
                   that rose with the bars, from four THE WALL */
                printf("  %6s    %s  (%s)\n", mmss(ev.t, tb), ev.a == 6 && ev.b ? "back, quietly" : ev.a == 7 && ev.b == 1 ? "the kick is back" :
                       ev.a == 7 && ev.b == 2 ? "a wall that rose" : "THE WALL", ev.a < 8 ? WHY[ev.a] : "?");
            }
            if (ev.type == TM_EV_CALL && ev.b) printf("  %6s  call: %s\n", mmss(ev.t, tb), CALL_NAME[ev.a % TM_NCALL]);
            if (ev.type == TM_EV_TOUCH) printf("  %6s  touch\n", mmss(ev.t, tb));
            if (ev.type == TM_EV_ANCHOR) {
                printf("  %6s  anchor: %s", mmss(ev.t, tb), ev.b ? "" : "refused (a set is coming in)\n");
                if (ev.b) {              /* the knobs it moved are where the hand now has them: a vibe keeps those */
                    printf("%d knobs took their weather\n", ev.a);
                    for (c = 0; c < TM_NPARAM; c++) kept[c] = e.par[c];
                }
            }
        }
        for (i = 0; i < n; i++) {
            uint32_t t = done + (uint32_t)i;
            float x[2];
            x[0] = l[i]; x[1] = r[i];
            for (c = 0; c < 2; c++) {
                float v = x[c];
                if (!isfinite(v)) { bad++; v = 0; }
                if (fabsf(v) > peak) peak = fabsf(v);
                if (fabsf(v) >= 1.0f) { clipped++; v = v < 0 ? -1.0f : 1.0f; }
                sum += (double)v * v;
                min_sum += (double)v * v;
                pcm[2 * i + c] = (int16_t)lrintf(v * 32767.0f);
                hash = (hash ^ (uint16_t)pcm[2 * i + c]) * 16777619u;
            }
            dc_l += l[i]; dc_r += r[i];
            for (c = 0; c < TM_NTAP; c++) {
                sq[c] += (double)tap[c][i] * tap[c][i];
                wq[c] += (double)tap[c][i] * tap[c][i];
                if (fabsf(tap[c][i]) > pk[c]) pk[c] = fabsf(tap[c][i]);
            }
            if (win && ++wn == (uint32_t)win * SR) {
                printf("  win %6s ", mmss(t, tb));
                for (c = 0; c < 5; c++) { printf(" %s %6.1f", STEM[c], 10.0 * log10(wq[c] / wn + 1e-12)); wq[c] = 0; }
                printf("   cast %02x fg %d\n", e.cast, e.fg);
                wn = 0;
            }
            /* the sub right after a kick against the sub well after it */
            while (k_lo < nk && t - kick_t[k_lo] > (uint32_t)(0.46 * SR)) k_lo++;
            if (k_lo < nk && t >= kick_t[k_lo] && (k_lo + 1 >= nk || t < kick_t[k_lo + 1])) {
                uint32_t d = t - kick_t[k_lo];
                if (d >= (uint32_t)(0.005 * SR) && d < (uint32_t)(0.045 * SR)) { near += (double)tap[1][i] * tap[1][i]; n_near++; }
                if (d >= (uint32_t)(0.38 * SR) && d < (uint32_t)(0.46 * SR)) { far += (double)tap[1][i] * tap[1][i]; n_far++; }
            }
            if (++min_n == 60u * SR || t + 1 == total) {
                double db = 10.0 * log10(min_sum / (2.0 * min_n) + 1e-12);
                printf("  minute %3u  rms %6.1f dB  itch %.2f  tick off %.2f\n", t / (60u * SR) + 1, db, itch_min, off_max);
                if (min_n == 60u * SR) {
                    if (db < rms_lo) rms_lo = db;
                    if (db > rms_hi) rms_hi = db;
                }
                min_sum = 0; min_n = 0; itch_min = 0; off_max = 0;
            }
            sec_p += tap[2][i]; sec_l += l[i];
            if ((t + 1) % SR == 0) {       /* the largest one-second mean: what a 30-minute DC figure hides */
                if (fabs(sec_p / SR) > slow_p) slow_p = fabs(sec_p / SR);
                if (fabs(sec_l / SR) > slow_l) slow_l = fabs(sec_l / SR);
                sec_p = sec_l = 0;
            }
            if (t % SR == 0) {
                float off = tm_tick_off(&e);
                if (e.state[TM_ITCH] > itch_min) itch_min = e.state[TM_ITCH];
                if (off > off_max) off_max = off;
                if (fs) fprintf(fs, "%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%s,%.3f,%u,%.3f,%.3f,%.3f,%.3f\n", t / SR, e.state[0], e.state[1],
                                e.state[2], e.state[3], e.state[4], e.settle, PHASE_NAME[e.phase % TM_NPHASE], off,
                                tm_cells_alive(&e), e.wx[0], e.wx[1], e.wx[2], e.tens);
            }
        }
        fwrite(pcm, 4, (size_t)n, fw);
        done += (uint32_t)n;
    }
    fclose(fw);
    if (nbars > MAXBARS) nbars = MAXBARS;
    for (i = 0; i < nbars; i++) {        /* the bars that are over: what sounded in each is the next one's count less its own */
        const bar_row *b = &bars[i], *z = &bars[i + 1 < MAXBARS ? i + 1 : i];
        bar_desc[i] |= (uint64_t)b->sub << 16 | (uint64_t)b->cells << 24;
        if (fb) fprintf(fb, "%d,%.4f,%u,%d,%u,%d,%d,%.3f,%d,%d,%u,%u,%u,%u,%u,%.3f,%.3f,%d,%d,%d,%.2f,%.4f,%d,%d,%d,%.3f,%.3f,%d,%u,%.2f,%.3f,%.3f,%.3f,%.3f\n", i, b->t / (double)SR,
                        (unsigned)(bar_desc[i] & 0xFFFF), b->sub, b->cells, b->sec, b->cast, b->itch, b->tk_on, b->erode,
                        z->c[0] - b->c[0], z->c[1] - b->c[1], z->c[2] - b->c[2], z->c[3] - b->c[3], z->c[4] - b->c[4],
                        b->vg_hats, b->vg_tick, b->ten, b->call, b->brk, b->bpm, (z->t - b->t) / (double)SR,
                        b->h_set, b->h_diff, b->h_new, b->tens, b->top, b->drop, z->c[5] - b->c[5], b->gv[0], b->gv[1], b->gv[2], b->gv[3], b->gv[4]);
        peaks += b->sec == TM_SEC_PEAK;
    }
    if (fe) { fclose(fe); fclose(fs); fclose(fb); }

    /* guards: times the pad or the middle was not finite and its guard emptied the filters. They keep it out of the
     * output, so "non-finite 0" alone would hide a filter that blew up */
    printf("peak %.3f  rms %.1f dB  clipped %u  non-finite %u  guards %u  dc %.5f / %.5f\n", peak,
           10.0 * log10(sum / (2.0 * total) + 1e-12), clipped, bad, e.bad_n, dc_l / total, dc_r / total);
    if (e.bad_n)
        printf("A FILTER BLEW UP %u times (the pad's or the middle's) and its guard emptied it: a bug\n", e.bad_n);
    printf("stems (peak, rms dB):");
    for (c = 0; c < TM_NTAP; c++) printf("  %s %.2f %.1f", STEM[c], pk[c], 10.0 * log10(sq[c] / total + 1e-12));
    printf("\nlargest one-second mean: pad %.4f  left %.4f\n", slow_p, slow_l);
    if (rms_lo < 1e8)
        printf("rms per minute: %.1f to %.1f dB\n", rms_lo, rms_hi);
    if (n_near && n_far)
        printf("sub ducking: %.1f dB under the kick (5-45 ms after it, against 380-460 ms)\n",
               10.0 * log10((near / n_near) / (far / n_far)));
    {   /* the weather: what each row added to its knob, least and most, against the row's reach (at SPIN in the middle).
           A walk's row by the walks' own share of that knob, a tension row by the tension's: the knob's whole movement
           (tm_live less the knob) has the entrances and the macros in it too */
        int src, q, rows = 0, moved = 0, trows = 0, tmoved = 0;
        float reach;
        double least = 1e9, tleast = 1e9;
        printf("weather (knob: least and most the weather added to it; the row, its reach, the row's own least and most, and how much of the reach that is):\n");
        for (i = 0; tm_wx_row(i, &src, &q, &reach); i++) {
            int walk = src <= TM_WX_W43, tens = src == TM_WX_TENS;
            double lo = walk ? ws_lo[q] : wt_lo[q], hi = walk ? ws_hi[q] : wt_hi[q], ratio = (hi - lo) / fabs(reach);
            if (!walk && !tens) continue;
            if (walk) { rows++; moved += ratio > 0.5; if (ratio < least) least = ratio; }
            else { trows++; tmoved += ratio > 0.5; if (ratio < tleast) tleast = ratio; }
            printf("  %-12s %+.3f %+.3f   %-4s %+.2f   %+.3f %+.3f   %.2f of it\n", tm_par_name(q), wx_lo[q], wx_hi[q],
                   src == TM_WX_W17 ? "W17" : src == TM_WX_W29 ? "W29" : src == TM_WX_W43 ? "W43" : "tens", reach, lo, hi, ratio);
        }
        printf("weather: %d of %d walk rows moved their knob over more than half the row's reach; the least %.2f of its reach\n", moved, rows, rows ? least : 0.0);
        printf("weather: %d of %d tens rows moved their knob over more than half the row's reach; the least %.2f of its reach (%d bars of PEAK)\n",
               tmoved, trows, trows ? tleast : 0.0, peaks);
    }
    printf("events:");
    for (i = 1; i < TM_NEVTYPE; i++) printf(" %s %d", EV_NAME[i], nev[i]);
    printf("\nrepeats (bars described by kick steps, sub note, living cells; %d bars):\n", nbars);
    for (w = 1; w <= 32; w *= 2) {
        int a = 0, b = 0, n = dup_windows(nbars, w, &a, &b);
        printf("  %2d-bar windows that occur twice: %d", w, n);
        if (n) printf("  (first: bars %d and %d)", a, b);
        printf("\n");
    }
    fprintf(stderr, "speed: %.0f times real time on this machine\n", secs / ((double)(clock() - c0) / CLOCKS_PER_SEC + 1e-9));
    printf("pcm hash %08x\n", hash);
    if (vibes) {                         /* the renderer's own check: a vibe moved no knob that the device keeps */
        int moved = 0, nkept = 0;
        for (i = 0; i < TM_NPARAM; i++)
            if (VIBE_KEEPS(i)) {
                nkept++;
                if (e.par[i] != kept[i]) {
                    moved++;
                    printf("  %s was %.2f and is %.2f\n", tm_par_name(i), kept[i], e.par[i]);
                }
            }
        printf("%d vibes; of the %d knobs a vibe keeps (the temper, SOUND, the scrunch) %d moved\n", vibes, nkept, moved);
        if (moved) {
            fprintf(stderr, "render: a vibe moved a knob the device keeps\n");
            return 1;
        }
    }
    return 0;
}
