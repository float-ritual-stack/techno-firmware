/* SPDX-License-Identifier: MPL-2.0 */
/* The volume of a place (O_TRIM), and a hand's change over a catch (catch.h, hands.h: led_in, led_mine), without ears.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/spot_test.c sketches/tenement/core.c -lm -o build/spot_test && build/spot_test */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static sk_core a, b;
static hd_set kept;
static float ma[SK_MEM_FLOATS], mb[SK_MEM_FLOATS], out[64], outb[64];
static int bad, checks;
static double sq;
#define OK(x, ...) do { checks++; if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void step(sk_core *c) { const uint32_t s = c->b.step; int i; while (c->b.step == s) { sk_render(c, out, 32); for (i = 0; i < 64; i++) sq += out[i] * out[i]; } }
static void bars(sk_core *c, int n) { int i; for (i = 0; i < 16 * n; i++) step(c); }
static void start(sk_core *c, float *m, int take) { memset(m, 0, sizeof ma); sk_init(c, 5, m); tn_do(c, O_TAKE, take, 0); do step(c); while (c->b.step < 17); tn_do(c, O_DIAL, P_ROAM, 0); }
static void to(sk_core *c, int loop, int at) { do step(c); while ((int)c->hands.play[loop].at / 2 != at); }   /* a 16th of the loop's */
static double alone(int l, int trim, int take) { start(&a, ma, take); tn_do(&a, O_ALONE, l, 1); if (trim) tn_do(&a, O_TRIM, l, trim); bars(&a, 2); sq = 0; bars(&a, 4); return 10.0 * log10(sq + 1e-20); }
static int same(int n) { int i, k; for (i = 0; i < n; i++) { sk_render(&a, out, 32); sk_render(&b, outb, 32); for (k = 0; k < 64; k++) if (out[k] != outb[k]) return 0; } return 1; }
int main(void)
{
    int l, i, loop;
    /* ---- the volume of a place */
    for (l = 0; l < KL_N; l++) {
        const int take = l == KL_LOW ? 0 : 4 * l;
        const double at0 = alone(l, 0, take), down = alone(l, -6, take), up = alone(l, 3, take);
        if (at0 < -40.0) { printf("place %d: nothing there in take %d\n", l, take); continue; }
        printf("place %d: %+.1f dB at -6, %+.1f at 3\n", l, down - at0, up - at0);
        OK(down < at0 - 2.5 && up > at0 + 0.5, "place %d: %.1f %.1f", l, down - at0, up - at0);   /* (the glue after it makes both less) */
    }
    start(&a, ma, 0); start(&b, mb, 0);
    tn_do(&a, O_TRIM, 2, -5); tn_do(&a, O_TRIM, 2, 0);
    OK(same(6000), "there and back to its middle at once: another sound");
    tn_do(&a, O_TRIM, 2, -99); OK(a.trim[2] == TN_TRIM_LO, "its floor: %d", a.trim[2]); tn_do(&a, O_TRIM, 2, 99); OK(a.trim[2] == TN_TRIM_HI, "its top: %d", a.trim[2]);
    tn_do(&a, O_TRIM, 4, -7);
    { const int was = tn_dial(&a, P_LEVEL + 4), mix = (int)(100.0f * a.mix[4]);
      for (i = 0; i < 12; i++) { tn_do(&a, O_DIAL, P_ROAM, 15); tn_do(&a, O_NOW, 0, 0); bars(&a, 1); }
      OK(a.trim[4] == -7 && a.trim[2] == TN_TRIM_HI, "it stays with the place: %d %d", a.trim[4], a.trim[2]);
      tn_do(&a, O_TAKE, 9, 0); bars(&a, 4); OK(a.trim[4] == -7, "in another scene too");
      start(&a, ma, 0); bars(&a, 2); start(&b, mb, 0); bars(&b, 2); tn_do(&a, O_TRIM, 4, -7);
      OK(tn_dial(&a, P_LEVEL + 4) == tn_dial(&b, P_LEVEL + 4) && a.lead == b.lead, "LEVEL and who is in front are left alone"); (void)was; (void)mix; }
    /* a catch doesn't have it: it stays on top */
    start(&a, ma, 0); start(&b, mb, 0); tn_do(&a, O_TRIM, 3, -9); bars(&a, 5); bars(&b, 5);
    OK(hd_catch(&a, 2) == hd_catch(&b, 2), "caught"); bars(&a, 2); bars(&b, 2);
    OK(!memcmp(&a.hands.s, &b.hands.s, sizeof a.hands.s), "and the catch is the one without it");

    /* ---- a hand over a catch */
    start(&a, ma, 0); for (l = 1; l < KL_N; l++) if (!tn_plays(&a, l)) tn_do(&a, O_MUTE, l, 0);
    bars(&a, 3); while ((a.b.step - 1u) % 16u) step(&a);
    for (i = 0; i < 64; i++) {           /* four bars; sound 3 is out twice, sound 2 over the loop's end, 5 all the time */
        if (i == 0) tn_do(&a, O_OUT, 5, 2), tn_do(&a, O_OUT, 2, 2);
        if (i == 6) tn_do(&a, O_MUTE, 2, 0);
        if (i == 16 || i == 40) tn_do(&a, O_OUT, 3, 2);
        if (i == 24 || i == 50) tn_do(&a, O_MUTE, 3, 0);
        if (i == 60) tn_do(&a, O_OUT, 2, 2);
        step(&a);
    }
    loop = hd_catch(&a, 4); bars(&a, 1);
    OK(loop >= 0 && a.hands.led == 63, "it leads: %d", a.hands.led);
    memcpy(&kept, &a.hands.s, sizeof kept);
    to(&a, loop, 20); OK(!tn_plays(&a, 3), "out here"); tn_do(&a, O_MUTE, 3, 0); step(&a); OK(tn_plays(&a, 3), "a tap has it back");
    to(&a, loop, 45); OK(!tn_plays(&a, 3), "the other time out stays"); to(&a, loop, 20); OK(tn_plays(&a, 3), "and this one is gone, the next time round too");
    to(&a, loop, 62); OK(!tn_plays(&a, 2), "out over the end"); tn_do(&a, O_MUTE, 2, 0); to(&a, loop, 2); OK(tn_plays(&a, 2), "one time out, though it goes over the end"); to(&a, loop, 62); OK(tn_plays(&a, 2), "and gone");
    OK(!tn_plays(&a, 5), "out all the way"); tn_do(&a, O_MUTE, 5, 0); bars(&a, 5); OK(tn_plays(&a, 5), "is in, all the way");
    memcpy(&a.hands.s, &kept, sizeof kept); hd_back(&a, 1); bars(&a, 5);
    to(&a, loop, 20); OK(!tn_plays(&a, 3) && !tn_plays(&a, 5), "a step back has it out again");
    tn_do(&a, O_OUT, 1, 1); step(&a); OK(a.mute == 2, "a tap on one that plays is a mute on top"); tn_do(&a, O_MUTE, 1, 0);
    /* another kind of it, its envelope, its pattern, a dial that stands still and one that the catch moves */
    { tn_sound t, was; int k; tn_now(&a, 4, &was); memcpy(&kept, &a.hands.s, sizeof kept);
      const int before = a.hand.s[4].cut;
      tn_do(&a, O_PICK, 4, 0); for (k = 0; k < 4; k++) { tn_do(&a, O_CUT, 1, 0); tn_now(&a, 4, &t); if (t.cut != was.cut) break; }
      OK(t.cut != was.cut && a.hand.s[4].cut == before && !a.hands.bent[4], "another sound, in the catch and not in the take");
      { const int cut = t.cut; tn_do(&a, O_ENV, 1, 0); tn_do(&a, O_STEP, 3, 0); tn_do(&a, O_FIELD, F_LEVEL, 41); tn_now(&a, 4, &was);
        bars(&a, 9); tn_now(&a, 4, &t);
        OK(t.cut == cut && !memcmp(&t.env, &was.env, sizeof t.env) && t.add == was.add && t.off == was.off && t.level == 41, "it is so two rounds on: %d %d, level %d", t.cut, cut, t.level); }
      memcpy(&a.hands.s, &kept, sizeof kept); hd_back(&a, 1); bars(&a, 1); tn_now(&a, 4, &t); OK(t.cut != was.cut && t.level != 41, "a step back has all of it as it was"); }
    /* a dial on its way in the catch */
    start(&a, ma, 0); bars(&a, 2); while ((a.b.step - 1u) % 16u) step(&a); tn_do(&a, O_PICK, 1, 0);
    { tn_sound t; int f = -1, k, lo, hi, v0; tn_now(&a, 1, &t); for (k = 0; k < K_PROPS && f < 0; k++) { tn_ends(&t, k, &lo, &hi); if (lo == 0 && hi == 100) f = k; }
      if (f < 0) { f = F_LEVEL; }
      tn_ends(&t, f, &lo, &hi);
      for (i = 0; i < 32; i++) { tn_do(&a, O_FIELD, f, lo + (hi - lo) * (30 + i % 16) / 100); step(&a); }
      loop = hd_catch(&a, 2); bars(&a, 2); to(&a, loop, 4); v0 = (int)tn_field_live(&a, f);
      hd_touch(&a, 1, 1, f); hd_move(&a, 1, (float)v0 + 0.3f * (float)(hi - lo)); hd_lift_off(&a, 1);
      OK(!a.hands.rec, "no REC"); step(&a); to(&a, loop, 4); k = (int)tn_field_live(&a, f);
      OK(abs(k - v0 - 3 * (hi - lo) / 10) <= 4 * (hi - lo) / 100, "dial %d, its way goes with the hand: %d, was %d", f, k, v0);
      to(&a, loop, 12); OK((int)tn_field_live(&a, f) > k, "and it still goes that way: %d", (int)tn_field_live(&a, f)); }
    printf("%d checks, %d failed\n", checks, bad);
    return bad != 0;
}
