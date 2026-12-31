/* SPDX-License-Identifier: MPL-2.0 */
/* Low is still there after a hand has been on it (core.c: weight), without ears: DROWNED alone, thinned by each of the things that can, against itself
 * as it is written; and as it is written it is exactly that.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/low_test.c sketches/tenement/core.c -lm -o build/low_test && build/low_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
static sk_core c;
static float mem[SK_MEM_FLOATS], out[64];
static int bad;
static double sq, top;
#define OK(x, ...) do { if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void bars(int n) { const uint32_t to = c.b.step + 16u * (uint32_t)n; int i; while (c.b.step < to) { sk_render(&c, out, 32); for (i = 0; i < 64; i++) { sq += out[i] * out[i]; if (fabs(out[i]) > top) top = fabs(out[i]); } } }
static int cut_of(const char *name) { int i; for (i = 0; i < K_CUTS; i++) if (!strcmp(K_CUT[i].name, name)) return i; return -1; }
static double low(int cut, int env, int f, int v)       /* f, v: a dial and where to; f -1: none */
{
    memset(mem, 0, sizeof mem);
    sk_init(&c, 5, mem); tn_do(&c, O_TAKE, 0, 0); bars(2);
    tn_do(&c, O_EVENT, EV_NOO, 0); tn_do(&c, O_DIAL, P_ROAM, 0);
    tn_do(&c, O_PICK, KL_LOW, 0); tn_do(&c, O_CUT, cut, 0);
    if (env) tn_do(&c, O_ENV, env, 0);
    if (f >= 0) tn_do(&c, O_FIELD, f, v);
    tn_do(&c, O_ALONE, KL_LOW, 1); bars(6); sq = top = 0; bars(4);
    return 10.0 * log10(sq + 1e-20);
}
int main(void)
{
    static const int FROM[] = { 100, 50, 30, 10, 0 }, LENGTH[] = { 54, 20, 10 };
    const int cut = cut_of("DROWNED"), ro = cut_of("RUN-OUT");
    const double as = low(cut, 0, -1, 0), was = c.weight_is; double d; unsigned i; int e;
    OK(was == 0.0 && c.weight_of == 0u, "as it is written nothing is given: %f", was);
    low(ro, 0, -1, 0); OK(c.weight_of == 0u, "RUN-OUT too, though its FROM is 0");
    for (i = 0; i < 5; i++) { d = low(cut, 0, KU_FROM, FROM[i]) - as; printf("FROM %d: %+.1f dB\n", FROM[i], d); OK(d > -9.0 && d < 1.0, "FROM %d: %.1f", FROM[i], d); OK(top < 1.0, "over the top"); }
    for (i = 0; i < 3; i++) { d = low(cut, 0, KU_LENGTH, LENGTH[i]) - as; printf("LENGTH %d: %+.1f dB\n", LENGTH[i], d); OK(d > -9.0 && d < 1.5, "LENGTH %d: %.1f", LENGTH[i], d); }
    for (e = 1; e < 8; e++) { d = low(cut, e, -1, 0) - as; printf("envelope %d: %+.1f dB\n", e, d); OK(d > -12.0 && d < 1.5, "envelope %d: %.1f", e, d); OK(top < 1.0, "over the top"); }
    /* two at once: FROM at nothing under the envelopes that lf1m went through, and the ones that shut soonest */
    { static const int E[] = { 1, 2, 7 }; for (i = 0; i < 3; i++) { d = low(cut, E[i], KU_FROM, 0) - as; printf("envelope %d, FROM 0: %+.1f dB\n", E[i], d); OK(d > -14.0 && d < 1.0, "envelope %d, FROM 0: %.1f", E[i], d); OK(top < 1.0, "over the top"); } }
    /* GRAVEL's noise is driven: what FROM takes from it is little, and so is what it gets */
    for (e = 0; e < TN_BENDS && strcmp(TN_BEND[e].name, "GRAVEL"); e++) { }
    { const double own = low(200 + e, 0, -1, 0); d = low(200 + e, 0, KU_FROM, 0) - own; printf("GRAVEL, FROM 0: %+.1f dB\n", d); OK(d > -4.0 && d < 1.0, "GRAVEL, FROM 0: %.1f", d); }
    printf(bad ? "%d wrong\n" : "Low: still there\n", bad);
    return bad != 0;
}
