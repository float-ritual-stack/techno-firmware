/* SPDX-License-Identifier: MPL-2.0 */
/* AIR stays behind the rest (lf1m, 2026-12-31: "the air is starting to sound a bit harsh and not sitting well in the mix").
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/air_test.c sketches/tenement/core.c -lm -o build/air_test && build/air_test
 * Each of its presets alone, all at one LEVEL on one pattern: none is much louder than the middle one. Each take's noise alone: what it has at 2 to 7 kHz
 * is well under the whole take over 500. And eight minutes of GENERATIVE from two takes: noise is hardly ever open further than its preset */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static sk_core c;
static float mem[SK_MEM_FLOATS];
static double z[2][2], q[2][5];
static void filter(int k, int high, double hz)
{
    const double w = 2.0 * 3.14159265 * hz / P_SR, al = sin(w) * 0.7071, cs = cos(w), a0 = 1.0 + al, b = high ? 0.5 * (1.0 + cs) : 0.5 * (1.0 - cs);
    q[k][0] = b / a0; q[k][1] = (high ? -2.0 : 2.0) * b / a0; q[k][2] = b / a0; q[k][3] = -2.0 * cs / a0; q[k][4] = (1.0 - al) / a0;
    z[k][0] = z[k][1] = 0.0;
}
static double run(int k, double x)
{
    const double y = q[k][0] * x + z[k][0];
    z[k][0] = q[k][1] * x - q[k][3] * y + z[k][1]; z[k][1] = q[k][2] * x - q[k][4] * y;
    return y;
}
static double level(float s, double lo, double hi)   /* dB, over s seconds, between the two */
{
    const long n = (long)(s * P_SR);
    double e = 0.0, x;
    float b[128];
    long t;
    int i;
    filter(0, 1, lo); filter(1, 0, hi);
    for (t = 0; t < n; t += 64) {
        sk_render(&c, b, 64);
        for (i = 0; i < 64; i++) { x = run(1, run(0, 0.5 * (double)(b[2 * i] + b[2 * i + 1]))); e += x * x; }
    }
    return 10.0 * log10(e / (double)n + 1e-12);
}
static void open_at(int take)
{
    sk_init(&c, 7u, mem);
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, take, 0); tn_do(&c, O_ALL, 0, 0); tn_do(&c, O_PICK, KL_AIR, 0);
}
static int noise(int cut) { return K_CUT[cut].voice == KV_WALL; }
int main(void)
{
    static const int FROM[2] = { 5, 20 }, OTHER[5] = { KV_WALL, KV_STRINGS, KV_HUM, 0, 0 };
    int bad = 0, n = 0, i, j, k, m = 0, id[32];
    double got[32], all, top, x;
    uint8_t list[TN_MANY];
    for (k = 0; k < 3; k++)
        for (i = tn_presets(&c, OTHER[k], list), j = 0; j < i; j++)
            if (list[j] < 100 ? K_CUT[list[j]].lane == KL_AIR : list[j] >= 200 && K_CUT[TN_BEND[list[j] - 200].o.cut].lane == KL_AIR)
                id[m++] = list[j];
    for (i = 0; i < m; i++) {            /* TEST TONE's pattern */
        open_at(5);
        tn_do(&c, O_CUT, id[i], 0); tn_do(&c, O_FIELD, F_LEVEL, 70); tn_do(&c, O_ALONE, KL_AIR, 1);
        level(4.0f, 2000.0, 7000.0);
        got[i] = level(8.0f, 2000.0, 7000.0);
    }
    for (i = 0; i < m; i++) {
        for (j = 0, x = 0.0; j < m; j++) x += got[j] / (double)m;
        n++;
        if (got[i] > x + 12.0) { bad++; printf("FAILED  %s has %.1f dB more at 2 to 7 KHZ than AIR's presets do\n", id[i] < 100 ? K_CUT[id[i]].name : TN_BEND[id[i] - 200].name, got[i] - x); }
    }
    for (i = 0; i < TN_SCENES * TN_TAKES; i++) {
        open_at(i);
        if (!noise(tn_heard(&c, KL_AIR)->cut) || i == 4) continue;   /* (ONE HEARTBEAT's wall is as SINE WALL has it, bite and all: lf1m likes that) */
        level(12.0f, 500.0, 9000.0);
        all = level(8.0f, 500.0, 9000.0);
        open_at(i);
        tn_do(&c, O_ALONE, KL_AIR, 1);
        level(12.0f, 2000.0, 7000.0);
        top = level(8.0f, 2000.0, 7000.0);
        n++;
        if (top > all - 6.0) { bad++; printf("FAILED  %s: its noise has %.1f dB at 2 to 7 KHZ, against the whole of the take\n", tn_take_name(i), top - all); }
    }
    for (i = 0; i < 2; i++) {
        float b[128];
        long t;
        int seen = 0, open = 0;
        sk_init(&c, 77u, mem);
        tn_do(&c, O_EVENT, EV_GEN + M_GEN, 0); tn_do(&c, O_TAKE, FROM[i], 0);
        for (t = 0; t < (long)(480.0f * P_SR / 64.0f); t++) {
            const k_lane *l = &c.b.lane[KL_AIR];
            sk_render(&c, b, 64);
            if (t % 689 || l->cut < 0 || l->next != l->cut || l->level < 0.05f || !noise(l->cut)) continue;
            seen++;
            open += l->v[KW_TONE] > 1.07f * (float)tn_heard(&c, KL_AIR)->v[KW_TONE];
        }
        n++;
        if (open > seen / 10) { bad++; printf("FAILED  GENERATIVE from %s: its noise is open further than its preset for %d of %d looks\n", tn_take_name(FROM[i]), open, seen); }
    }
    printf("%d of %d: AIR out of its place\n", bad, n);
    return bad > 0;
}
