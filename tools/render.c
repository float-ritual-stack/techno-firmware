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
 *   dry=1              no memory for the space: no delay, cavern or rumble
 *   quiet=1            no csv files
 * Blocks are cut at the time of every touch, knob, call and key, so the same script gives the same audio in any block
 * size. Writes OUT.wav (16-bit stereo), OUT.events.csv, OUT.state.csv (one row a second) and OUT.bars.csv, and prints
 * what can be measured without ears. */
#include "tm_core.h"
#include "../vibes.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 44100
#define MAXBLOCK 256
#define BAR 88200                        /* samples per bar at 120 BPM */
#define MAXBARS 8192
#define MAXKICKS 32768
#define MAXACT 256

static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void w16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static const char *EV_NAME[TM_NEVTYPE] = { "?", "kick", "sub", "seed", "echo", "mutate", "fade", "drop", "touch",
                                           "phase", "call", "chord", "bleep", "tick", "agent", "wall", "cast", "fit", "sec" };
#define PAR_NAME(i) tm_par_name((int)(i))
static const char *PHASE_NAME[TM_NPHASE] = { "FIDGET", "SETTLE", "CALL", "ITCH" };
static const char *CALL_NAME[TM_NCALL] = { "UNCLE HANDSOME", "WHY STILL HERE", "CRYING IN ALGORITHMS", "BBS REFUGE",
                                           "STEREO BAPTISM" };

typedef struct { uint32_t t; int kind, a, b; float v; } action;   /* kind: 0 touch, 1 set, 2 call, 3 agent */
static action act[MAXACT];
static int nact;

static uint64_t bar_desc[MAXBARS];       /* kick steps | sub note << 16 | cells alive << 24 */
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
    int castfree = 0, win = 0;
    double wq[TM_NTAP] = { 0 };
    uint32_t wn = 0;
    static int bleed;
    static float par_built[TM_NPARAM];   /* the knobs as tm_init leaves them: what a vibe starts from */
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

    fw = fopen(out, "wb");
    if (!fw) { perror(out); return 1; }
    if (!quiet) {
        snprintf(path, sizeof path, "%s.events.csv", out); fe = fopen(path, "w");
        snprintf(path, sizeof path, "%s.state.csv", out); fs = fopen(path, "w");
        snprintf(path, sizeof path, "%s.bars.csv", out); fb = fopen(path, "w");
        if (!fe || !fs || !fb) { perror(out); return 1; }
        fprintf(fe, "seconds,bar,event,a,b\n");
        fprintf(fs, "second,energy,density,tension,memory,itch,settle,phase,tick_off,cells\n");
        fprintf(fb, "bar,kick_steps,sub_note,cells\n");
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
        while (ai < nact && act[ai].t <= done) {         /* what a hand does, at its sample */
            action *a = &act[ai++];
            if (a->kind == 0) tm_touch(&e);
            else if (a->kind == 1) tm_set(&e, a->a, a->v);
            else if (a->kind == 2) tm_call(&e, a->a);
            else if (a->kind == 4) {
                int q;
                for (q = 0; q < TM_NPARAM; q++) tm_stage(&e, q, par_built[q]);
                for (q = 0; VIBE[a->a][q][0] != 255u; q++) tm_stage(&e, VIBE[a->a][q][0], 0.01f * (float)VIBE[a->a][q][1]);
                tm_bleed(&e, bleed);
                printf("  %6s  vibe: %s%s\n", mmss(done, tb), VIBE_NAME[a->a + 2], bleed ? " (bleeding in)" : "");
            }
            else tm_agent(&e, a->a, a->b);
        }
        if (ai < nact && act[ai].t - done < (uint32_t)n)
            n = (int)(act[ai].t - done);
        tm_render(&e, l, r, n);
        while (tm_poll(&e, &ev)) {
            int bar = (int)(ev.t / BAR);
            if (fe) fprintf(fe, "%.3f,%d,%s,%d,%d\n", ev.t / (double)SR, bar, EV_NAME[ev.type < TM_NEVTYPE ? ev.type : 0], ev.a, ev.b);
            if (ev.type < TM_NEVTYPE) nev[ev.type]++;
            if (ev.type == TM_EV_KICK) {
                if (nk < MAXKICKS) kick_t[nk++] = ev.t;
                if (bar < MAXBARS) bar_desc[bar] |= 1ull << ev.b;
            }
            if (ev.type == TM_EV_SUB) sub_note = ev.a;
            if (ev.type == TM_EV_PHASE) printf("  %6s  %s%s\n", mmss(ev.t, tb), PHASE_NAME[ev.a % TM_NPHASE], ev.b ? "  (nobody came: dark for eight bars)" : "");
            if (ev.type == TM_EV_CAST) { static const char *const V[TM_NV + 1] = { "kick", "sub", "pad", "chord", "bleep", "hats", "tick", "DOWN TO THE BONES" };
                printf("  %6s      %s%s\n", mmss(ev.t, tb), V[ev.a <= TM_NV ? ev.a : 0], ev.a == TM_NV ? "" : ev.b ? " comes in" : " steps out"); }
            if (ev.type == TM_EV_SEC) printf("  %6s  -- %s, %d bars\n", mmss(ev.t, tb), tm_sec_name(ev.a), ev.b);
            if (ev.type == TM_EV_FIT) printf("  %6s  IT LOST IT (fit %d): a bar of nothing, then %d tender bars\n", mmss(ev.t, tb), ev.a, ev.b);
            if (ev.type == TM_EV_DROP) printf("  %6s    break, %d bars\n", mmss(ev.t, tb), ev.a);
            if (ev.type == TM_EV_WALL) {
                static const char *const WHY[7] = { "after the break", "woken by hands", "relief from the itch", "back from the dark", "after the CALL", "a vibe landed", "it came back" };
                printf("  %6s    %s  (%s)\n", mmss(ev.t, tb), ev.a == 6 && ev.b ? "back, quietly" : "THE WALL", WHY[ev.a < 7 ? ev.a : 0]);
            }
            if (ev.type == TM_EV_CALL && ev.b) printf("  %6s  call: %s\n", mmss(ev.t, tb), CALL_NAME[ev.a % TM_NCALL]);
            if (ev.type == TM_EV_TOUCH) printf("  %6s  touch\n", mmss(ev.t, tb));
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
                if (fs) fprintf(fs, "%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%s,%.3f,%u\n", t / SR, e.state[0], e.state[1],
                                e.state[2], e.state[3], e.state[4], e.settle, PHASE_NAME[e.phase % TM_NPHASE], off,
                                tm_cells_alive(&e));
            }
            if ((t + 1) % BAR == 0 && nbars < MAXBARS) {
                bar_desc[nbars] |= (uint64_t)sub_note << 16 | (uint64_t)tm_cells_alive(&e) << 24;
                if (fb) fprintf(fb, "%d,%u,%d,%u\n", nbars, (unsigned)(bar_desc[nbars] & 0xFFFF), sub_note, tm_cells_alive(&e));
                nbars++;
            }
        }
        fwrite(pcm, 4, (size_t)n, fw);
        done += (uint32_t)n;
    }
    fclose(fw);
    if (fe) { fclose(fe); fclose(fs); fclose(fb); }

    printf("peak %.3f  rms %.1f dB  clipped %u  non-finite %u  dc %.5f / %.5f\n", peak,
           10.0 * log10(sum / (2.0 * total) + 1e-12), clipped, bad, dc_l / total, dc_r / total);
    printf("stems (peak, rms dB):");
    for (c = 0; c < TM_NTAP; c++) printf("  %s %.2f %.1f", STEM[c], pk[c], 10.0 * log10(sq[c] / total + 1e-12));
    printf("\nlargest one-second mean: pad %.4f  left %.4f\n", slow_p, slow_l);
    if (rms_lo < 1e8)
        printf("rms per minute: %.1f to %.1f dB\n", rms_lo, rms_hi);
    if (n_near && n_far)
        printf("sub ducking: %.1f dB under the kick (5-45 ms after it, against 380-460 ms)\n",
               10.0 * log10((near / n_near) / (far / n_far)));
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
    return 0;
}
