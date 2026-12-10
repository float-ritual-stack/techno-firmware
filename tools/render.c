/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - offline renderer and M0 checks, on the desktop.
 *   render OUT.wav [seconds=1800] [seed=1] [block=256] [depth=0] [heat=0] [spin=1]
 *   (depth and heat lean memory and tension, -0.5..0.5; spin is the drift's speed, 0.25..4: the app's knobs)
 * Writes OUT.wav (16-bit stereo), OUT.events.csv, OUT.state.csv (one row a second) and OUT.bars.csv,
 * and prints what can be measured without ears: level, clipping, DC, the sub's ducking, repeats. */
#include "tm_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define MAXBLOCK 256
#define BAR 88200                        /* samples per bar at 120 BPM */
#define MAXBARS 4096
#define MAXKICKS 16384

static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void w16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static const char *EV_NAME[] = { "?", "kick", "sub", "seed", "echo", "mutate", "fade", "drop" };

static uint64_t bar_desc[MAXBARS];       /* kick steps | sub note << 16 | cells alive << 24 */
static uint32_t kick_t[MAXKICKS];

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

int main(int argc, char **argv)
{
    static tm_engine e;
    static float l[MAXBLOCK], r[MAXBLOCK], tk[MAXBLOCK], ts[MAXBLOCK], tp[MAXBLOCK];
    const char *out = argc > 1 ? argv[1] : "out.wav";
    int secs = argc > 2 ? atoi(argv[2]) : 1800;
    uint32_t seed = argc > 3 ? (uint32_t)strtoul(argv[3], 0, 10) : 1u;
    int block = argc > 4 ? atoi(argv[4]) : 256;
    uint32_t total = (uint32_t)secs * SR, done = 0, hash = 2166136261u;
    char path[1024];
    FILE *fw, *fe, *fs, *fb;
    double peak = 0, sum = 0, dc_l = 0, dc_r = 0, min_sum = 0, rms_lo = 1e9, rms_hi = -1e9;
    double near = 0, far = 0, pk_k = 0, pk_s = 0, pk_p = 0, sq_k = 0, sq_s = 0, sq_p = 0;
    uint32_t n_near = 0, n_far = 0, bad = 0, clipped = 0, min_n = 0;
    double sec_p = 0, sec_l = 0, slow_p = 0, slow_l = 0;
    int nk = 0, k_lo = 0, nbars = 0, sub_note = 33, nev[8] = { 0 }, i, w;
    tm_event ev;

    if (block < 1 || block > MAXBLOCK || secs < 1) {
        fprintf(stderr, "usage: render OUT.wav [seconds] [seed] [block 1..%d]\n", MAXBLOCK);
        return 2;
    }
    fw = fopen(out, "wb");
    snprintf(path, sizeof path, "%s.events.csv", out); fe = fopen(path, "w");
    snprintf(path, sizeof path, "%s.state.csv", out); fs = fopen(path, "w");
    snprintf(path, sizeof path, "%s.bars.csv", out); fb = fopen(path, "w");
    if (!fw || !fe || !fs || !fb) { perror(out); return 1; }
    fwrite("RIFF", 1, 4, fw); w32(fw, 36u + total * 4u); fwrite("WAVEfmt ", 1, 8, fw);
    w32(fw, 16); w16(fw, 1); w16(fw, 2); w32(fw, SR); w32(fw, SR * 4); w16(fw, 4); w16(fw, 16);
    fwrite("data", 1, 4, fw); w32(fw, total * 4u);
    fprintf(fe, "seconds,bar,event,a,b\n");
    fprintf(fs, "second,energy,density,tension,memory,itch,cells\n");
    fprintf(fb, "bar,kick_steps,sub_note,cells\n");

    tm_init(&e, SR, seed);
    if (argc > 5) tm_lean(&e, TM_MEMORY, (float)atof(argv[5]));
    if (argc > 6) tm_lean(&e, TM_TENSION, (float)atof(argv[6]));
    if (argc > 7) tm_spin(&e, (float)atof(argv[7]));
    e.tap_kick = tk; e.tap_sub = ts; e.tap_pad = tp;
    printf("seed %u, %d s, block %d\n", seed, secs, block);

    while (done < total) {
        int n = total - done < (uint32_t)block ? (int)(total - done) : block;
        int16_t pcm[2 * MAXBLOCK];
        tm_render(&e, l, r, n);
        while (tm_poll(&e, &ev)) {
            int bar = (int)(ev.t / BAR);
            fprintf(fe, "%.3f,%d,%s,%d,%d\n", ev.t / (double)SR, bar, EV_NAME[ev.type & 7], ev.a, ev.b);
            nev[ev.type & 7]++;
            if (ev.type == TM_EV_KICK) {
                if (nk < MAXKICKS) kick_t[nk++] = ev.t;
                if (bar < MAXBARS) bar_desc[bar] |= 1ull << ev.b;
            }
            if (ev.type == TM_EV_SUB) sub_note = ev.a;
        }
        for (i = 0; i < n; i++) {
            uint32_t t = done + (uint32_t)i;
            float x[2];
            int c;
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
            sq_k += (double)tk[i] * tk[i]; sq_s += (double)ts[i] * ts[i]; sq_p += (double)tp[i] * tp[i];
            if (fabsf(tk[i]) > pk_k) pk_k = fabsf(tk[i]);
            if (fabsf(ts[i]) > pk_s) pk_s = fabsf(ts[i]);
            if (fabsf(tp[i]) > pk_p) pk_p = fabsf(tp[i]);
            /* the sub right after a kick against the sub well after it */
            while (k_lo < nk && t - kick_t[k_lo] > (uint32_t)(0.46 * SR)) k_lo++;
            if (k_lo < nk && t >= kick_t[k_lo] && (k_lo + 1 >= nk || t < kick_t[k_lo + 1])) {
                uint32_t d = t - kick_t[k_lo];
                if (d >= (uint32_t)(0.005 * SR) && d < (uint32_t)(0.045 * SR)) { near += (double)ts[i] * ts[i]; n_near++; }
                if (d >= (uint32_t)(0.38 * SR) && d < (uint32_t)(0.46 * SR)) { far += (double)ts[i] * ts[i]; n_far++; }
            }
            if (++min_n == 60u * SR || t + 1 == total) {
                double db = 10.0 * log10(min_sum / (2.0 * min_n) + 1e-12);
                printf("  minute %2u  rms %6.1f dB\n", t / (60u * SR) + 1, db);
                if (min_n == 60u * SR) {
                    if (db < rms_lo) rms_lo = db;
                    if (db > rms_hi) rms_hi = db;
                }
                min_sum = 0; min_n = 0;
            }
            sec_p += tp[i]; sec_l += l[i];
            if ((t + 1) % SR == 0) {       /* the largest one-second mean: what a 30-minute DC figure hides */
                if (fabs(sec_p / SR) > slow_p) slow_p = fabs(sec_p / SR);
                if (fabs(sec_l / SR) > slow_l) slow_l = fabs(sec_l / SR);
                sec_p = sec_l = 0;
            }
            if (t % SR == 0)
                fprintf(fs, "%u,%.3f,%.3f,%.3f,%.3f,%.3f,%u\n", t / SR, e.state[0], e.state[1], e.state[2],
                        e.state[3], e.state[4], tm_cells_alive(&e));
            if ((t + 1) % BAR == 0 && nbars < MAXBARS) {
                bar_desc[nbars] |= (uint64_t)sub_note << 16 | (uint64_t)tm_cells_alive(&e) << 24;
                fprintf(fb, "%d,%u,%d,%u\n", nbars, (unsigned)(bar_desc[nbars] & 0xFFFF), sub_note, tm_cells_alive(&e));
                nbars++;
            }
        }
        fwrite(pcm, 4, (size_t)n, fw);
        done += (uint32_t)n;
    }
    fclose(fw); fclose(fe); fclose(fs); fclose(fb);

    printf("peak %.3f  rms %.1f dB  clipped %u  non-finite %u  dc %.5f / %.5f\n", peak,
           10.0 * log10(sum / (2.0 * total) + 1e-12), clipped, bad, dc_l / total, dc_r / total);
    printf("stems (peak, rms dB): kick %.2f %.1f  sub %.2f %.1f  pad %.2f %.1f\n", pk_k,
           10.0 * log10(sq_k / total + 1e-12), pk_s, 10.0 * log10(sq_s / total + 1e-12), pk_p,
           10.0 * log10(sq_p / total + 1e-12));
    printf("largest one-second mean: pad %.4f  left %.4f\n", slow_p, slow_l);
    if (rms_lo < 1e8)
        printf("rms per minute: %.1f to %.1f dB\n", rms_lo, rms_hi);
    if (n_near && n_far)
        printf("sub ducking: %.1f dB under the kick (5-45 ms after it, against 380-460 ms)\n",
               10.0 * log10((near / n_near) / (far / n_far)));
    printf("events:");
    for (i = 1; i < 8; i++) printf(" %s %d", EV_NAME[i], nev[i]);
    printf("\nrepeats (bars described by kick steps, sub note, living cells; %d bars):\n", nbars);
    for (w = 1; w <= 32; w *= 2) {
        int a = 0, b = 0, n = dup_windows(nbars, w, &a, &b);
        printf("  %2d-bar windows that occur twice: %d", w, n);
        if (n) printf("  (first: bars %d and %d)", a, b);
        printf("\n");
    }
    printf("pcm hash %08x\n", hash);
    return 0;
}
