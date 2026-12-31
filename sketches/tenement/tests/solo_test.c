/* SPDX-License-Identifier: MPL-2.0 */
/* One sound alone is as loud as it was, whatever a hand does to the others (core.c: in_front, mixer), without ears: each of the six alone, and then a
 * hand on another's LEVEL, or on the pick; and when the rest comes back it is still the one in front. And a low that is made of the kick (RUMBLE) is as
 * loud with any envelope on the kick (parts/k_play.h: under).
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/solo_test.c sketches/tenement/core.c -lm -o build/solo_test && build/solo_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
static sk_core c;
static float mem[SK_MEM_FLOATS], out[64];
static int bad;
#define OK(x, ...) do { if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void bars(int n) { const uint32_t to = c.b.step + 16u * (uint32_t)n; while (c.b.step < to) sk_render(&c, out, 32); }
static void open_(int mode, int l) { memset(mem, 0, sizeof mem); sk_init(&c, 5, mem); tn_do(&c, O_TAKE, 0, 0); bars(2); tn_do(&c, O_EVENT, mode, 0); tn_do(&c, O_DIAL, P_ROAM, 0); tn_do(&c, O_PICK, l, 0); tn_do(&c, O_ALONE, l, 1); bars(3); }
static float heard(int n) { const uint32_t to = c.b.step + 16u * (uint32_t)n; double e = 0.0; uint32_t k = 0; int i; while (c.b.step < to) { sk_render(&c, out, 32); for (i = 0; i < 64; i++) e += (double)(out[i] * out[i]); k += 64; } return (float)(10.0 * log10(e / k + 1e-12)); }
int main(void)
{
    int l, o, k;
    for (k = 0; k < 2; k++) for (l = 0; l < KL_N; l++) for (o = 0; o < KL_N; o++) {
        float was;
        if (o == l || (k ? o != (l + 1) % KL_N : o != 0 && o != (l + 3) % KL_N)) continue;
        open_(k ? EV_GEN : EV_NOO, l); was = c.mix[l];
        tn_do(&c, O_DIAL, P_LEVEL + o, 90); bars(1); tn_do(&c, O_DIAL, P_LEVEL + o, 55); bars(2);
        OK(fabsf(c.mix[l] - was) < 0.1f, "%s: sound %d alone, a hand on %d's level: %.1f dB", k ? "GENERATIVE" : "NOODLE", l, o, c.mix[l] - was);
        OK(c.alone == l + 1 && c.hand.s[o].level == 55, "still alone, and the other is set");
        tn_do(&c, O_ALONE, l, 2); bars(1);
        OK(k || c.lead == l + 1, "the rest is back, and %d is in front (%d)", l, c.lead - 1);
        /* a solo that goes from one to the next: each is in front */
        open_(EV_NOO, o); was = c.mix[o]; tn_do(&c, O_PICK, l, 0); bars(2);
        OK(c.alone == l + 1 && c.mix[l] > c.mix[o] + 5.0f, "the solo goes from %d to %d: %.1f, %.1f dB", o, l, c.mix[l], c.mix[o]);
        open_(EV_NOO, o); tn_do(&c, O_ALONE, l, 1); bars(2);
        OK(c.alone == l + 1 && c.mix[l] > c.mix[o] + 5.0f, "or by its button, from %d to %d", o, l);
    }
    for (k = 0; k < 7; k++) {            /* LOW TIDE's own low, and each of the kick's envelopes */
        static float was;
        float is;
        open_(EV_NOO, KL_LOW); tn_do(&c, O_PICK, 0, 0); tn_do(&c, O_ENV, k, 0); tn_do(&c, O_ALONE, KL_LOW, 1); bars(2); is = heard(4);
        if (!k) was = is;
        OK(fabsf(is - was) < 1.5f, "the low alone, envelope %d on the kick: %.1f dB, was %.1f", k, is, was);
    }
    printf(bad ? "%d wrong\n" : "solo: as loud as it was\n", bad);
    return bad != 0;
}
