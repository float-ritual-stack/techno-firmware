/* SPDX-License-Identifier: MPL-2.0 */
/* One sound as its preset made it, in one press (hands.h: hd_reset), and the step back from it.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/reset_test.c sketches/tenement/core.c -lm -o build/reset_test && build/reset_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
static sk_core c;
static float mem[SK_MEM_FLOATS], out[64];
static int bad;
static hd_one one;
static hd_set loops;
#define OK(x, ...) do { if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void bars(int n) { const uint32_t to = c.b.step + 16u * (uint32_t)n; while (c.b.step < to) sk_render(&c, out, 32); }
static int same(const tn_sound *a, const tn_sound *b)
{
    int f;
    for (f = 0; f < F_N; f++) if (f != F_TO && tn_field(a, f) != tn_field(b, f)) return 0;
    return a->cut == b->cut && a->lfo.to == b->lfo.to && a->phrase == b->phrase && a->add == b->add && a->off == b->off && !memcmp(&a->line, &b->line, sizeof a->line);
}
static void begin(int take) { memset(mem, 0, sizeof mem); sk_init(&c, 5, mem); tn_do(&c, O_TAKE, take, 0); bars(2); tn_do(&c, O_DIAL, P_ROAM, 0); tn_do(&c, O_EVENT, EV_NOO, 0); }
static void bend(int l)                 /* all that a hand can do to it, one of each */
{
    tn_do(&c, O_PICK, l, 0);
    tn_do(&c, O_CUT, 3, 0); tn_do(&c, O_FIELD, F_V0 + 1, 3); tn_do(&c, O_ENV, 7, 0); tn_do(&c, O_LFO, 2, 0); tn_do(&c, O_PHRASE, 4, 0);
    tn_do(&c, O_THROW, SG_PHRASE, 0); tn_do(&c, O_THROW, 0, 0); tn_do(&c, O_STEP, 3, 0); tn_do(&c, O_DIAL, P_LEVEL + l, 20); tn_do(&c, O_FIELD, F_HABIT, 2);
}
static int moved(const tn_sound *s, int n) { tn_sound t; int i; for (i = 0; i < 4 * n; i++) { sk_render(&c, out, 32); bars(1); tn_now(&c, c.picked, &t); if (!same(&t, s)) return 1; } return 0; }
int main(void)
{
    static tn_take came;
    static const int TAKE[] = { 0, 13, 22, 34 };
    tn_sound was, now;
    int l, t, solo;
    for (t = 0; t < 4; t++) for (l = 0; l < KL_N; l++) for (solo = 0; solo < 2; solo++) {
        tn_take rest;
        begin(TAKE[t]); tn_load(&c, &came, TAKE[t], 0);
        OK(!c.d[l].has, "nothing came from elsewhere");
        if (solo) { tn_do(&c, O_ALONE, l, 1); bars(1); }
        bend(l); bars(1); tn_now(&c, l, &was); rest = c.hand;
        OK(!same(&was, &came.s[l]), "bent");
        hd_one_is(&c, l, &one);
        OK(hd_reset(&c, l) == 0, "take %d sound %d: it is back, and no loop had it", TAKE[t], l);
        tn_now(&c, l, &now); OK(same(&now, &came.s[l]), "take %d sound %d solo %d: as the preset made it", TAKE[t], l, solo);
        bars(1); tn_now(&c, l, &now); OK(same(&now, &came.s[l]), "and stays so");
        OK(hd_reset(&c, l) == -1, "it is that already");
        for (int k = 0; k < KL_N; k++) if (k != l) OK(!memcmp(&rest.s[k], &c.hand.s[k], sizeof rest.s[k]), "sound %d is not touched", k);
        hd_one_was(&c, &one); tn_now(&c, l, &now); OK(same(&now, &was), "take %d sound %d solo %d: and one step back", TAKE[t], l, solo);
    }
    /* what a hand does after it has its own step back, and that is to here */
    begin(0); tn_load(&c, &came, 0, 0); bend(KL_LOW); hd_reset(&c, KL_LOW); tn_do(&c, O_ENV, 2, 0); tn_do(&c, O_UNDO, 0, 0);
    tn_now(&c, KL_LOW, &now); OK(same(&now, &came.s[KL_LOW]), "an envelope after it, and UNDO: as the preset made it");
    /* off: it is there to be heard */
    begin(0); tn_do(&c, O_PICK, KL_LOW, 0); tn_do(&c, O_MUTE, KL_LOW, 0); OK(c.mute >> KL_LOW & 1, "off"); hd_reset(&c, KL_LOW); OK(!(c.mute >> KL_LOW & 1), "it was off, and is on");
    /* loops: as lf1m's evening was, presets and a dial recorded, which come round again */
    for (solo = 0; solo < 3; solo++) {   /* 1: in a solo; 2: with REC still lit */
        begin(0); tn_load(&c, &came, 0, 0); tn_do(&c, O_PICK, KL_LOW, 0);
        hd_set_to(&c, HS_REC, 1); bars(1);
        tn_do(&c, O_CUT, 4, 0); bars(1); tn_do(&c, O_ENV, 7, 0); tn_do(&c, O_FIELD, F_LATE > 0 ? KU_TONE : 0, 30); bars(1); tn_do(&c, O_CUT, 9, 0); bars(1);
        tn_do(&c, O_PICK, 0, 0); tn_do(&c, O_ENV, 3, 0); tn_do(&c, O_PICK, KL_LOW, 0); bars(1);
        if (solo != 2) hd_set_to(&c, HS_REC, 0);
        OK(hd_loops_on(&c, KL_LOW) == 1, "loop 1 has it");
        if (solo == 1) { tn_do(&c, O_ALONE, KL_LOW, 1); bars(1); }
        OK(moved(&came.s[KL_LOW], 1), "and it isn't what the preset made");
        tn_now(&c, KL_LOW, &was); loops = *hd_kept(&c); hd_one_is(&c, KL_LOW, &one);
        OK(hd_reset(&c, KL_LOW) == 1, "loop 1 lets go of it");
        OK(!moved(&came.s[KL_LOW], 3), "%d: three times round, and it is as the preset made it", solo);
        OK(!hd_loops_on(&c, KL_LOW) && hd_loops_on(&c, 0) == 1, "the kick's part of the loop stays");
        if (solo == 1) { tn_do(&c, O_ALONE, 0, 0); OK(!moved(&came.s[KL_LOW], 2), "out of the solo too"); tn_do(&c, O_ALONE, KL_LOW, 1); }
        *hd_kept(&c) = loops; hd_back(&c, 0); hd_one_was(&c, &one);
        OK(hd_loops_on(&c, KL_LOW) == 1, "a step back: the loop has it again");
        if (solo == 1) { tn_now(&c, KL_LOW, &now); OK(same(&now, &was), "in the solo it stands as it did"); tn_do(&c, O_ALONE, 0, 0); }
        OK(moved(&came.s[KL_LOW], 2), "and moves it");
    }
    printf(bad ? "%d wrong\n" : "reset: one press, and one step back\n", bad);
    return bad != 0;
}
