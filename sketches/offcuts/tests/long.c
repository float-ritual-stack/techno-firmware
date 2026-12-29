/* SPDX-License-Identifier: MPL-2.0 */
/* OFFCUTS left alone: every edit it makes, and what comes of it.
 *     cc -O2 -Isketches/common -Iparts -Isketches/offcuts sketches/offcuts/core.c sketches/offcuts/tests/long.c -lm -o build/oc_long
 *     build/oc_long MINUTES REEL SEED [edits] [full] [wav FILE]
 * Printed: how loud each lane is against the floor, how many lanes play, how long the floor is ever missing, how much one half
 * minute differs from the next, the loudest and the quietest half minutes, each voice's bands. */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sk_core c;
static float mem[SK_MEM_FLOATS];
static const char *const OP[E_NKIND] = { "-", "OUT", "IN", "TRIM", "LET BACK", "SOUND", "PATTERN", "TIE", "UNTIE", "TURN", "SHORT", "LONG", "HEAD", "SWAP" };
static void le(FILE *f, uint32_t v, int n) { while (n--) { fputc((int)(v & 255), f); v >>= 8; } }
int main(int argc, char **argv)
{
    double mins = argc > 1 ? atof(argv[1]) : 10, lev[KL_N] = { 0 }, on[KL_N] = { 0 }, half = 0, prev = 0, change = 0, lo = 99, hi = -99, sum = 0, per[6] = { 0 };
    int full = 0, only = -1, reel = argc > 2 ? atoi(argv[2]) : 0, seed = argc > 3 ? atoi(argv[3]) : 1, say = 0, i, l, halves = 0, op[E_NKIND] = { 0 };
    uint32_t dry = 0, driest = 0, both = 0;
    uint32_t frames = (uint32_t)(mins * 60 * 44100), t, did = 0, gap = 0, worst = 0, sil = 0;
    double band[5] = { 0 }, was[5] = { 0 }; float z[4] = { 0 }, peak = 0;
    FILE *w = 0;
    oc_state s;
    if (!(mins > 0 && mins < 1440) || reel < 0 || reel >= OC_REELS) { fprintf(stderr, "MINUTES up to 1440, REEL 0 to %d\n", OC_REELS - 1); return 2; }
    for (i = 4; i < argc; i++) {
        if ((!strcmp(argv[i], "only") || !strcmp(argv[i], "wav")) && i + 1 >= argc) { fprintf(stderr, "%s what?\n", argv[i]); return 2; }
        if (!strcmp(argv[i], "edits")) say = 1;
        if (!strcmp(argv[i], "full")) full = 1;                      /* AS BEFORE */
        if (!strcmp(argv[i], "only")) only = atoi(argv[i + 1]);      /* one lane, the editor off */
        if (!strcmp(argv[i], "wav")) if (!(w = fopen(argv[i + 1], "wb"))) { perror(argv[i + 1]); return 2; }
    }
    if (only >= KL_N) { fprintf(stderr, "LANE 0 to %d\n", KL_N - 1); return 2; }
    if (w) { fwrite("RIFF", 1, 4, w); le(w, 36 + frames / 32 * 32 * 4, 4); fwrite("WAVEfmt ", 1, 8, w); le(w, 16, 4); le(w, 1, 2); le(w, 2, 2); le(w, 44100, 4); le(w, 176400, 4); le(w, 4, 2); le(w, 16, 2); fwrite("data", 1, 4, w); le(w, frames / 32 * 32 * 4, 4); }
    memset(&c, 0x5a, sizeof c);
    sk_init(&c, (uint32_t)seed, mem);
    oc_reel(&s, reel, full);
    if (reel) { oc_load(&c, &s); }
    if (only >= 0) { oc_editor(&c, 0); for (l = 0; l < KL_N; l++) oc_set(&c, OC_ID(l, L_LEVEL), l == only ? 100 : 0); oc_in(&c, only, 1); }
    for (t = 0; t + 32 <= frames; t += 32) {
        float lr[64];
        sk_render(&c, lr, 32);
        for (i = 0; i < 32; i++) {
            float x = 0.5f * (lr[2 * i] + lr[2 * i + 1]);
            static const float G[4] = { 0.0143f, 0.0555f, 0.205f, 0.53f };   /* 100 400 1600 6000-ish */
            if (!isfinite(x)) { puts("NOT FINITE"); return 1; }
            peak = fmaxf(peak, fmaxf(fabsf(lr[2 * i]), fabsf(lr[2 * i + 1])));
            sum += x * x; half += x * x;
            { float a = x; int b; float y[4]; for (b = 0; b < 4; b++) { z[b] += G[b] * (x - z[b]); y[b] = z[b]; } a = y[0]; band[0] += a * a; for (b = 1; b < 4; b++) { a = y[b] - y[b - 1]; band[b] += a * a; } a = x - y[3]; band[4] += a * a; }
        }
        if (w) for (i = 0; i < 64; i++) le(w, (uint32_t)(int)(lr[i] * 32767.0f), 2);
        for (l = 0; l < KL_N; l++) { lev[l] += c.lane[l].lev; on[l] += c.lane[l].here > 0.5f; }
        gap = c.lane[0].lev > 0.25f ? 0 : gap + 32; if (gap > worst) worst = gap;
        { int n = 0; for (l = 1; l < KL_N; l++) n += c.lane[l].here > 0.5f; per[n] += 1; sil += !n; }
        dry = c.st.in >> KL_LOW & 1u ? 0 : dry + 32; if (dry > driest) driest = dry;
        both += (c.st.in >> KL_DUST & c.st.in >> KL_AIR & 1u) || (c.st.in >> KL_VOICE & c.st.in >> KL_METAL & 1u);
        if (c.did_n != did) {
            did = c.did_n; op[c.did.op]++;
            if (say) { printf("%5.1f min bar %4u  %-8s %-6s ", t / 44100.0 / 60, (c.g16 - 1) >> 4, OP[c.did.op], OC_LANE_NAME[c.did.lane]);
                printf("%-12s %-14s in:", K_CUT[oc_cut_of(&c, c.did.lane)].name, K_PHRASE[oc_phrase_of(&c, c.did.lane)].name);
                for (l = 0; l < KL_N; l++) putchar(c.st.in >> l & 1 ? "FLDVMA"[l] : '.');
                printf(" want %.2f anchor %u heard", c.tide, c.anchor); for (l = 1; l < KL_N; l++) printf(" %.2f", c.lane[l].heard); puts(""); }
        }
        if ((t / 32 + 1) % (30 * 44100 / 32) == 0) {
            double d = 0, db = 10 * log10(half / (30 * 44100) + 1e-12);
            for (i = 0; i < 5; i++) { double b = 10 * log10(band[i] / (30 * 44100) + 1e-9); if (halves) d += fabs(b - was[i]); was[i] = b; band[i] = 0; }
            if (say) printf("      %4.1f min  %.1f dB  bands %.0f %.0f %.0f %.0f %.0f\n", t / 44100.0 / 60, db, was[0], was[1], was[2], was[3], was[4]);
            change += d / 5; lo = fmin(lo, db); hi = fmax(hi, db); prev = db; half = 0; halves++;
        }
    }
    (void)prev;
    if (w) { int bad = ferror(w); if (fclose(w) || bad) { fputs("the wav is not whole\n", stderr); return 1; } }
    printf("%-13s rms %.1f peak %.2f | halves %.1f..%.1f dB, change %.1f dB a band | longest without the floor %.2f s | edits %u:", OC_REEL[reel], 10 * log10(sum / frames), peak, lo, hi, change / (halves > 1 ? halves - 1 : 1), worst / 44100.0, did);
    for (i = 1; i < E_NKIND; i++) if (op[i]) printf(" %s %d", OP[i], op[i]);
    printf("\n   lanes in, of 5:"); for (i = 0; i < 6; i++) printf(" %d: %.0f%%", i, 100 * per[i] * 32 / frames);
    printf("   each:"); for (l = 1; l < KL_N; l++) printf(" %s %.0f%%", OC_LANE_NAME[l], 100 * on[l] * 32 / frames); printf("\n   longest without the LOW %.0f s   two in one place %.1f%%\n", driest / 44100.0, 100.0 * both * 32 / frames);
    return 0;
}
