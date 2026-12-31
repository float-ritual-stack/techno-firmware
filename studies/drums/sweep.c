/* SPDX-License-Identifier: MPL-2.0 */
/* How easily do METAL's dials lose the sound? Each of its presets alone, dry, on 2 and 4 in SWEATBOX's BOILER.
 *     gcc -O2 -std=c99 -D_GNU_SOURCE -DK_DRUMS -Iparts -Isketches/common -Isketches/tenement sketches/tenement/core.c studies/drums/sweep.c -lm -o build/drum-sweep
 *     build/drum-sweep [NAME,..]     every dial by itself, seven places; then all eight at once, anywhere, 60 times
 * Two ways to lose it:  gone: the hit is over 9 dB quieter to an ear (A) than the preset, or 9 louder
 *                       smear: half a beat on, it is less than 12 dB under its hit, so there is no gap and nothing holds a beat
 * and dirt: over half of what is heard of a hit lies at 1.5 to 7 kHz, where the preset's share was under a quarter */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static sk_core c, c0;
static float mem[SK_MEM_FLOATS], mem0[SK_MEM_FLOATS];
typedef struct { double hit, gap, top; } heard;
static double z[8];
static double a_weight(double x)         /* near enough: 20 Hz and 107/738 Hz high-passes, a lid at 12 kHz */
{
    static const double F[4] = { 107.65, 107.65, 737.86, 20.6 };
    int i;
    for (i = 0; i < 4; i++) { const double k = 1.0 - exp(-2.0 * M_PI * F[i] / P_SR); if (i == 1) continue; z[i] += k * (x - z[i]); x -= z[i]; }
    z[4] += (1.0 - exp(-2.0 * M_PI * 12194.0 / P_SR)) * (x - z[4]);
    return 1.26 * z[4];
}
static heard listen(void)
{
    static double e[2], t[2]; double lp = 0, hp1 = 0, hp2 = 0;
    const double beat = 60.0 / 122.0 * P_SR; heard o; float b[128];
    uint32_t was = c.b.lane[KL_METAL].hits; long since = -1; int n = 0, i;
    e[0] = e[1] = t[0] = t[1] = 0; memset(z, 0, sizeof z);
    while (n < 5) {
        sk_render(&c, b, 64);
        if (c.b.lane[KL_METAL].hits != was) { was = c.b.lane[KL_METAL].hits; since = 0; n++; }
        for (i = 0; i < 64; i++) {
            const double x = a_weight(0.5 * (b[2 * i] + b[2 * i + 1]));
            double y; hp1 += 0.192 * (x - hp1); y = x - hp1; hp2 += 0.192 * (y - hp2); y -= hp2; lp += 0.63 * (y - lp);
            if (since < 0 || n < 3) { since += since >= 0; continue; }
            if (since < 0.1 * P_SR) { e[0] += x * x; t[0] += lp * lp; }
            else if (since >= 0.5 * beat && since < 0.5 * beat + 0.1 * P_SR) e[1] += x * x;
            since++;
        }
    }
    o.hit = 10 * log10(e[0] / (0.2 * P_SR) + 1e-12); o.gap = 10 * log10(e[1] / (e[0] + 1e-15) + 1e-9); o.top = t[0] / (e[0] + 1e-15);
    return o;
}
static uint32_t dice = 12345;
static int roll(int n) { dice = dice * 1664525u + 1013904223u; return (int)((dice >> 8) % (uint32_t)n); }
int main(int argc, char **argv)
{
    static const char *NAMES[] = { "MAIN PIPE", "LOCKER", "BIG DUCT", "SPRINKLER", "BUZZ", "CRUSHED", "TABLA", "KNOCK", "LOW TOM", "OLD SKIN", "DULL SNARE", "DIRTY CLAP" };
    int m, i, j, bars;
    float b[128];
    sk_init(&c, 7u, mem);
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, 9, 0); tn_do(&c, O_ALL, 0, 0);
    tn_do(&c, O_PICK, KL_METAL, 0); tn_do(&c, O_ALONE, KL_METAL, 1);
    tn_do(&c, O_DIAL, P_ROOM, 0); tn_do(&c, O_DIAL, P_ECHO, 0);
    tn_do(&c, O_PHRASE, k_phrase_at("BACK OF IT"), 0);
    for (i = 0; i < 4000; i++) sk_render(&c, b, 64);
    c0 = c; memcpy(mem0, mem, sizeof mem);
    if (argc < 2) printf("%-11s %6s %6s %5s | places of 7 where it is lost, a dial each (g gone, s smear, d dirt)\n", "", "hit", "gap", "top");
    for (m = 0; m < (int)(sizeof NAMES / sizeof *NAMES); m++) {
        const int cut = k_cut_at(NAMES[m]);
        heard p, q; int lost = 0, all = 0, g = 0, s = 0, d = 0, any = 0; double lo = 99, hi = -99;
        if (cut < 0 || (argc > 1 && !strstr(argv[1], NAMES[m]))) continue;
        c = c0; memcpy(mem, mem0, sizeof mem); tn_do(&c, O_CUT, cut, 0); p = listen();
        printf("%-11s %6.1f %6.1f %4.0f%% |", NAMES[m], p.hit, p.gap, 100 * p.top);
        for (i = 0; i < K_PROPS; i++) {
            const k_prop *k = tn_prop_of(K_CUT[cut].voice, i); int L, H, G = 0, S = 0, D = 0;
            for (j = 0; j < 7; j++) {
                c = c0; memcpy(mem, mem0, sizeof mem); tn_do(&c, O_CUT, cut, 0);
                tn_ends(&c.hand.s[KL_METAL], i, &L, &H); tn_do(&c, O_FIELD, i, L + (H - L) * j / 6); q = listen();
                { const int ng = fabs(q.hit - p.hit) > 9, ns = q.gap > -12, nd = q.top > 0.5 && p.top < 0.25; G += ng; S += ns; D += nd; lost += ng || ns || nd; all++; }
            }
            printf(" %s", k->label); if (G) printf(" g%d", G); if (S) printf(" s%d", S); if (D) printf(" d%d", D); printf(i < 7 ? "," : "\n");
        }
        for (bars = 0; bars < 60; bars++) {
            c = c0; memcpy(mem, mem0, sizeof mem); tn_do(&c, O_CUT, cut, 0);
            for (i = 0; i < K_PROPS; i++) { int L, H; tn_ends(&c.hand.s[KL_METAL], i, &L, &H); tn_do(&c, O_FIELD, i, L + roll(H - L + 1)); }
            q = listen();
            { const int ng = fabs(q.hit - p.hit) > 9, ns = q.gap > -12, nd = q.top > 0.5 && p.top < 0.25; g += ng; s += ns; d += nd; any += ng || ns || nd; }
            if (q.hit < lo) lo = q.hit;
            if (q.hit > hi) hi = q.hit;
        }
        printf("%35s one dial: lost %d of %d (%d%%). All dials anywhere: lost %d%% (gone %d, smear %d, dirt %d of 60), %+.0f..%+.0f dB\n", "", lost, all, 100 * lost / all, 100 * any / 60, g, s, d, lo - p.hit, hi - p.hit);
    }
    return 0;
}
