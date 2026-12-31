/* SPDX-License-Identifier: MPL-2.0 */
/* Who may move a sound (who.h), and SOLO in NOODLE: it holds what was heard, and only a hand moves it. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * TN_CTL];
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static tn_sound was; static float big[4]; static int watching, moved;
static int heard_now(int f) { tn_sound s; hd_heard(&c, KL_LOW, &s); return tn_field(&s, f); }
static void bars(float n)
{
    const uint32_t to = c.b.step + (uint32_t)(16.0f * n);
    while (c.b.step < to) {
        int i;
        sk_render(&c, out, TN_CTL);
        if (watching) {
            tn_sound s;
            hd_heard(&c, KL_LOW, &s);
            for (i = 0; i < F_N; i++) moved += tn_field(&s, i) != tn_field(&was, i);
            for (i = 0; i < 4; i++) moved += fabsf(c.dial[i] - big[i]) > 0.6f;
        }
    }
}
static void watch(void) { int i; hd_heard(&c, KL_LOW, &was); for (i = 0; i < 4; i++) big[i] = c.dial[i]; watching = 1; moved = 0; }
static int still(float n) { watch(); bars(n); watching = 0; return !moved; }
static void a_loop(int to, int lane, int f, float a, float b)
{
    int i;
    hd_pick(&c, to); bars(1.1f);
    hd_bars(&c, 1);
    hd_set_to(&c, HS_REC, 1);
    hd_touch(&c, 1, lane, f);
    for (i = 0; i < 34; i++) { hd_move(&c, 1, i % 16 < 8 ? a : b); bars(0.0625f); }
    hd_lift_off(&c, 1);
    hd_set_to(&c, HS_REC, 0);
}
static void preset(int part, int n) { hd_set_to(&c, HS_REC, 1); tn_do(&c, part, n, 0); hd_set_to(&c, HS_REC, 0); }
static void turn(int f, float v) { hd_touch(&c, 2, KL_LOW, f); hd_move(&c, 2, v); bars(0.125f); hd_lift_off(&c, 2); bars(0.125f); }
/* two loops that take turns: one moves LOW's FADE and FOG, and has two envelopes; the other LOW's tone, and another envelope */
static void scene(void)
{
    memset(mem, 0, sizeof mem);
    memset(&c, 0, sizeof c);
    sk_init(&c, 1u, mem);
    tn_do(&c, O_EVENT, EV_NOO, 0);
    tn_do(&c, O_TAKE, 0, 1); bars(1.25f);
    tn_do(&c, O_PICK, KL_LOW, 0);
    a_loop(0, KL_LOW, F_FADE, 100.0f, 900.0f);
    a_loop(0, HD_BIG, 3, 20.0f, 90.0f);
    preset(O_ENV, 2); bars(0.5f); preset(O_ENV, 5);
    a_loop(1, KL_LOW, 0, (float)tn_prop(&c.hand.s[KL_LOW], 0)->lo, (float)tn_prop(&c.hand.s[KL_LOW], 0)->hi);
    preset(O_ENV, 3);
    hd_set_to(&c, HS_CHAIN, 1); hd_set_to(&c, HS_ROUNDS, 1);
    bars(2.3f);
}
static void solo(int on) { tn_do(&c, O_ALONE, KL_LOW, on ? 1 : 2); if (on) bars(0.5f); }

static void table(void)
{
    uint32_t so;
    int n = 0;
    for (so = 0; so < 1u << WHO_N; so++) {   /* what the checks said when they were all over the place, for all that can be so at once */
        const int solo_ = so >> WHO_SOLO & 1, hand = so >> WHO_HAND & 1, rec = so >> WHO_REC & 1, er = so >> WHO_ERASE & 1, pin = so >> WHO_PIN & 1, wait = so >> WHO_WAIT & 1, again = so >> WHO_AGAIN & 1, stay = so >> WHO_STAY & 1, led = so >> WHO_CATCH & 1;
        n += tn_who_says(so, WM_TURN) != !(solo_ || hand || rec || pin || wait);
        n += tn_who_says(so, WM_ONCE) != !(solo_ || wait);
        n += tn_who_says(so, WM_LOOP) != !(solo_ || wait);
        n += tn_who_says(so, WM_SMALL) != !(solo_ || rec || er || led);
        n += tn_who_says(so, WM_PLACE) != !(solo_ || ((stay || led) && !again));
        n += tn_who_says(so, WM_SWAY) != !(solo_ || stay || again || led);
    }
    check(!n, "the table says what the checks it replaces said, and a solo over all of them");
}

int main(void)
{
    int v, a, main_was, i;
    printf("who:\n");
    table();
    scene();
    check(!still(4.0f), "without a solo the loops move the low sound and take turns");
    solo(1); main_was = c.hands.s.main;
    check(still(9.0f) && c.hands.s.main == main_was, "alone in NOODLE nothing moves it for nine bars, and no other loop has a turn");
    tn_do(&c, O_LIVE, 1, 0);
    check(!still(4.0f), "LIVE: it all goes on under the solo");
    tn_do(&c, O_LIVE, 0, 0); bars(0.5f);
    check(still(4.0f), "and holds again");
    solo(0); check(!still(4.0f), "the solo is over: the loops go on");
    { int f, b[F_N], n = 0; tn_sound s;  /* it holds, it does not strip: what was heard at that moment is what stands */
      scene(); hd_heard(&c, KL_LOW, &s); for (f = 0; f < F_N; f++) b[f] = tn_field(&s, f);
      tn_do(&c, O_ALONE, KL_LOW, 1); hd_heard(&c, KL_LOW, &s); for (f = 0; f < F_N; f++) n += b[f] != tn_field(&s, f);
      check(!n, "a solo begins with what was heard, to the number"); }
    /* further down: what FOG does to a FADE by way of MELT, and all that reaches the sound. (Its own LFO put away) */
    scene(); solo(1); tn_do(&c, O_FIELD, F_DEPTH, 0); bars(1.0f);
    { float at[F_N], far = 0.0f; int f, most = 0; for (f = 0; f < F_N; f++) at[f] = tn_field_live(&c, f);
      for (i = 0; i < 60; i++) { bars(0.1f); for (f = 0; f < F_N; f++) { const float d = fabsf(tn_field_live(&c, f) - at[f]) / (1.0f + fabsf(at[f])); if (d > far) far = d, most = f; } }
      printf("     (field %d %.3f)\n", most, far); check(far < 0.02f, "and what reaches the sound stands too"); }
    /* a hand */
    scene(); solo(1);
    turn(F_FADE, 333.0f); v = heard_now(F_FADE);
    check(abs(v - 333) < 2 && still(5.0f), "a dial turned in a solo is where the hand put it, and stays there");
    tn_do(&c, O_FIELD, F_ATTACK, 77);
    check(heard_now(F_ATTACK) == 77 && still(3.0f), "and one that is set at once");
    solo(0); bars(3.0f);
    for (i = a = 0; i < 40; i++) { bars(0.2f); a += heard_now(F_ATTACK) != 77; }
    check(!a, "after the solo the loops' envelopes leave what was tuned alone, round after round");
    check(c.hand.s[KL_LOW].env.fade == v, "and the loops ride on the dial that was tuned");
    /* an unturned field of the same part still goes with the loops */
    for (i = a = 0, v = heard_now(F_HOLD); i < 40; i++) { bars(0.2f); a += heard_now(F_HOLD) != v; }
    check(a > 0, "what was not tuned goes on as recorded");
    /* a step back, as the page takes it */
    scene(); solo(1);
    { static hd_set k0, k1; int f0 = heard_now(F_FADE), a0 = heard_now(F_ATTACK), m;
      k0 = *hd_kept(&c); turn(F_FADE, 333.0f); k1 = *hd_kept(&c); tn_do(&c, O_FIELD, F_ATTACK, 77); turn(F_FADE, 500.0f);
      c.hands.s = k1; hd_back(&c, 1); bars(0.5f);
      check(abs(heard_now(F_FADE) - 333) < 2 && heard_now(F_ATTACK) == a0, "one step back: the turn before is still there, and the rest did not move");
      c.hands.s = k0; hd_back(&c, 1); bars(1.0f); m = heard_now(F_FADE);
      check(abs(m - f0) <= 1 && still(3.0f), "two steps back: as it was when the solo began, and it holds"); }
    /* another sound in hand */
    scene(); solo(1); tn_do(&c, O_PICK, KL_VOICE, 0); bars(0.5f); check(c.alone == KL_VOICE + 1 && still(4.0f), "another sound in hand: the solo goes along, and all still stands");
    /* a loop asked for by hand comes in, and stands */
    a = c.hands.s.main; hd_pick(&c, !a); bars(2.2f); check(c.hands.s.main == !a && still(4.0f), "a loop picked by hand in a solo comes in once, and stands");
    /* REC */
    scene(); solo(1); hd_pick(&c, c.hands.s.main); main_was = c.hands.s.main; v = heard_now(F_HOLD); a = heard_now(0);
    hd_set_to(&c, HS_REC, 1); check(still(4.0f), "REC in a solo: nothing moves until the hand does");
    hd_touch(&c, 3, KL_LOW, F_ATTACK); for (i = 0; i < 24; i++) { hd_move(&c, 3, (float)(20 + 20 * i)); bars(0.0625f); }
    check(abs(heard_now(F_ATTACK) - 480) < 25, "the dial goes with the hand"); hd_lift_off(&c, 3); bars(0.1f);
    check(heard_now(F_HOLD) == v && heard_now(0) == a && still(4.0f) && c.hands.s.main == main_was, "and nothing else does, and what was recorded does not play back under the hand");
    check(hd_layer_of(&c, KL_LOW, F_ATTACK) >= 0, "it is in the open loop");
    tn_do(&c, O_ENV, 1, 0); { tn_sound s; hd_heard(&c, KL_LOW, &s); check(tn_env_is(&s) == 1 && still(3.0f), "a preset pressed with REC lit is heard at once and stays"); }
    hd_set_to(&c, HS_REC, 0); solo(0); check(!still(3.0f), "after the solo what was recorded goes round");
    /* a solo while REC is lit already, and let go in the middle of a touch */
    scene(); hd_set_to(&c, HS_REC, 1); solo(1); check(still(3.0f), "a solo while REC is lit holds too"); hd_set_to(&c, HS_REC, 0);
    hd_touch(&c, 4, KL_LOW, F_FADE); hd_move(&c, 4, 444.0f); bars(0.2f); solo(0); bars(0.1f); hd_move(&c, 4, 450.0f); hd_lift_off(&c, 4);
    check(c.hand.s[KL_LOW].env.fade >= 444, "the solo ends under the finger: the turn is not lost");
    { static hd_set k; int f, far = 0; float x, y;   /* it comes back over a beat, not in a jump */
      scene(); solo(1); bars(1.4f); x = c.dial[3]; solo(0); (void)k;
      for (f = 0; f < 200; f++) { sk_render(&c, out, TN_CTL); y = c.dial[3]; far += fabsf(y - x) > 6.0f; x = y; }
      check(!far, "the loops come back without a jump"); }
    /* the kick a DROWNED lives by, and its own LFO */
    scene(); solo(1); { float e = 0.0f, lo = 1e9f, hi = -1e9f; int k; c.hand.s[KL_LOW].lfo.depth = 80; for (k = 0; k < 3000; k++) { for (sk_render(&c, out, TN_CTL), i = 0; i < 256; i++) e += out[i] * out[i]; lo = fminf(lo, c.lfo[KL_LOW]); hi = fmaxf(hi, c.lfo[KL_LOW]); }
      check(e > 0.01f, "the sound still plays"); check(hi - lo > 0.2f, "and its own LFO goes on"); }
    /* a preset in use taken out of the loop */
    scene(); solo(1); for (i = 0; i < HD_SIGNS; i++) hd_sign_off(&c, i); bars(1.0f); check(still(3.0f), "a preset in use taken out of its loop: nothing breaks");
    memset(&c.hands.s, 0, sizeof c.hands.s); hd_back(&c, 1); bars(1.0f); check(still(3.0f), "and all of the loops");
    /* a catch: what is tuned in a solo goes into it, as anywhere (a hand is over a catch) */
    scene(); bars(5.0f); i = hd_catch(&c, 4); bars(9.0f); check(i >= 0 && TN_LED(&c), "a catch has the kit"); solo(1);
    check(still(5.0f), "alone in NOODLE a caught sound holds still"); tn_do(&c, O_FIELD, F_ATTACK, 91); check(heard_now(F_ATTACK) == 91 && still(5.0f), "a dial turned on it stays");
    for (i = a = v = 0; i < HD_SIGNS; i++) { const hd_sign *q = &c.hands.s.sign[i]; if (q->on && hd_caught(&c, q->on - 1) && q->lane == KL_LOW && q->part == SG_ENV) v++, a += q->v[0] != 91; }
    check(v > 0 && !a, "and is in the catch, wherever in its round that sound comes (what moves it there rides on that)");
    /* another place */
    scene(); solo(1); turn(F_FADE, 333.0f); tn_do(&c, O_TAKE, 9, 1); bars(1.0f); check(!c.hands.kept[KL_LOW] && still(3.0f), "another preset of the kit: what was tuned in the last one is not taken along");
    /* why a dial is where it is: FOG melts, and a FADE is longer by it. What the hand set, and each thing on top */
    { static sk_core spare; float w[WHY_N]; int k;
      scene(); hd_set_to(&c, HS_WAIT, 1); solo(1); tn_do(&c, O_ENV, 1, 0); tn_do(&c, O_FIELD, F_FADE, 400); for (k = 0; k < 3; k++) tn_do(&c, O_DIAL, k, 50); tn_do(&c, O_DIAL, 3, 100); bars(1.0f);
      tn_why(&c, &spare, F_FADE, w); if (bad) printf("%g %g %g %g %g %g %g %g\n", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
      check(w[WHY_SET] == 400.0f && fabsf(w[WHY_LOOPS] - 400.0f) < 1.0f && fabsf(w[WHY_BIG + 2] - 400.0f) < 1.0f, "a FADE set to 400 with FOG in the middle is 400");
      check(w[WHY_BIG + 3] > 600.0f && fabsf(w[WHY_BIG + 3] - w[WHY_PLAYS]) < 1.0f, "all of FOG, and it is longer, and that is what plays"); printf("a FADE of 400 and all of FOG: %.0f\n", w[WHY_PLAYS]); }
    printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad != 0;
}
