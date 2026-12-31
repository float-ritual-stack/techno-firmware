/* SPDX-License-Identifier: MPL-2.0 */
/* The volume of a place (O_TRIM), what comes in by itself held down (jobs.h: comes_in), and a hand's change over a catch (catch.h, hands.h: led_in, led_mine),
 * without ears.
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

    /* ---- what comes in by itself: held down where it is louder than what it replaces, and never up */
    { int take, n = 0, held = 0, floor = 0, more = 0, dial = 0, k, most = 0; double full = 0.0, less = 0.0;
      for (take = 0; take < TN_SCENES * TN_TAKES; take += 5) {
          start(&a, ma, take); tn_do(&a, O_EVENT, 1, 0); tn_do(&a, O_DIAL, P_ROAM, TN_HERE | TN_ELSEWHERE);
          for (l = 0; l < KL_N; l++) more += a.d[l].down != 0;   /* (a take as it opens has none) */
          for (i = 0; i < 16; i++) {
              int from[KL_N], on[KL_N]; for (l = 0; l < KL_N; l++) { from[l] = tn_heard(&a, l)->cut; on[l] = a.d[l].down; }
              tn_do(&a, O_NOW, 0, 0); bars(&a, 1);
              for (l = 0; l < KL_N; l++) {
                  const tn_sound *s = tn_heard(&a, l);
                  if (s->cut == from[l]) { more += a.d[l].down != on[l]; continue; }
                  n++; held += a.d[l].down > 0; most = a.d[l].down > most ? a.d[l].down : most;
                  floor += (!l || K_CUT[s->cut].voice == KV_RUMBLE) && a.d[l].down;
                  dial += a.d[l].has && tn_dial(&a, P_LEVEL + l) != s->level;
              }
          }
      }
      printf("%d came in, %d of them held down, %.1f dB at most\n", n, held, 0.5 * most);
      OK(n > 60 && held > n / 5 && held < 2 * n / 3, "some are, and not all: %d of %d", held, n);
      OK(most > 8 && most <= 24, "by 12 dB at most: %d", most); OK(!floor, "the kick and DROWNED never: %d", floor); OK(!more, "only as one comes in: %d", more); OK(!dial, "LEVEL says what the preset has");
      /* one of them: it is quieter by that much; a catch and KEEP have it as it was heard; a hand's own preset, and the take, are as written; a step back has it as it was */
      for (k = 0, l = 0; k < 90 && !l; k++) {
          if (k % 15 == 0) start(&a, ma, k / 15 * 4 + 8), tn_do(&a, O_EVENT, 1, 0), tn_do(&a, O_DIAL, P_ROAM, TN_HERE | TN_ELSEWHERE);
          tn_do(&a, O_NOW, 0, 0); bars(&a, 1); for (i = 1; i < KL_N; i++) if (a.d[i].down >= 8 && tn_plays(&a, i)) l = i;
      }
      OK(l, "there is one to look at"); tn_do(&a, O_DIAL, P_ROAM, 0);
      { static tn_take t; const int down = a.d[l].down, level = tn_dial(&a, P_LEVEL + l), cut = tn_heard(&a, l)->cut; int j, other;
        tn_caught(&a, &t); OK(t.s[l].level < level - 6, "KEEP has it as it was heard: %d of %d, %d halves", t.s[l].level, level, down);
        for (j = 0; j < 2; j++) { b = a; memcpy(mb, ma, sizeof mb); /* (its echo and rooms are a's) */ if (j) b.d[l].down = 0; tn_do(&b, O_ALONE, l, 1); bars(&b, 1); sq = 0; bars(&b, 2); *(j ? &full : &less) = 10.0 * log10(sq + 1e-20); memcpy(ma, mb, sizeof ma); }
        printf("sound %d (%s) held down by %.1f: %.1f dB\n", l, K_CUT[cut].name, 0.5 * down, less - full);
        OK(less < full - 0.25 * down && less > full - 0.6 * down - 1.0, "%.1f dB", less - full);
        b = a; tn_do(&b, O_PICK, l, 0); other = k_cut_first(l); other += other == cut; tn_do(&b, O_CUT, other, 0);
        OK(!b.d[l].down && tn_heard(&b, l)->cut == other, "a hand's own preset is as it is written");
        tn_do(&b, O_UNDO, 0, 0); OK(tn_heard(&b, l)->cut == cut ? b.d[l].down == down : !b.d[l].has, "a step back: %d, %d", b.d[l].down, b.d[l].has);
        b = a; tn_do(&b, O_CALM, 0, 0); OK(!b.d[l].down, "nor has the preset any");
        /* (a catch also writes down how far in front the sound was, up to 4 dB: so against the same catch of the same sound not held down) */
        { int got[2] = { 0, 0 }, led = 0;
          for (j = 0; j < 2; j++) { b = a; memcpy(mb, ma, sizeof mb); if (j) b.d[l].down = 0; bars(&b, 5);
              if (tn_heard(&b, l)->cut == cut && tn_plays(&b, l)) { loop = hd_catch(&b, 2); bars(&b, 2); led += loop >= 0 && b.hands.led >> l & 1; got[j] = tn_heard(&b, l)->level; }
              memcpy(ma, mb, sizeof ma); }
          if (got[0] && got[1]) { const double less = 40.0 * log10((double)got[1] / got[0]);
              OK(led == 2 && less > 0.5 * down - 0.7 && less < 0.5 * down + 0.7, "a catch has it as it was heard: %d, and %d not held down: %.1f dB for %.1f", got[0], got[1], less, 0.5 * down); }
          else OK(0, "it went before it could be caught"); } } }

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
