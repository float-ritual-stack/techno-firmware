/* SPDX-License-Identifier: MPL-2.0 */
/* CHANGE NOW and FROM, without ears: only what FROM has lit comes; what is left over from a light that went out goes first; and where only loops are lit
 * every press is a small loop, far enough to be heard.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/now_test.c sketches/tenement/core.c -lm -o build/now_test && build/now_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static sk_core a;
static float ma[SK_MEM_FLOATS], out[64];
static int bad, checks;
#define OK(x, ...) do { checks++; if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void step(void) { const uint32_t s = a.b.step; while (a.b.step == s) sk_render(&a, out, 32); }
static void bars(int n) { int i; for (i = 0; i < 16 * n; i++) step(); }
static void start(int take, int often) { memset(ma, 0, sizeof ma); sk_init(&a, 5, ma); tn_do(&a, O_TAKE, take, 0); do step(); while (a.b.step < 17); tn_do(&a, O_EVENT, 1, 0); tn_do(&a, O_DIAL, P_LEAN, 50); tn_do(&a, O_DIAL, P_FULL, 5); tn_do(&a, O_DIAL, P_OFTEN, often); }
static void press(void) { tn_do(&a, O_NOW, 0, 0); bars(1); }
static int foreign(int l, int from) { const tn_drift *d = &a.d[l]; return d->has && d->from != a.hand.name && !(from & (d->from / TN_TAKES == a.hand.name / TN_TAKES ? TN_HERE : TN_ELSEWHERE)); }
static int left(int from) { int l, n = 0; for (l = 0; l < KL_N; l++) n += foreign(l, from) && a.d[l].on; return n; }   /* of those that play */
static int leaving(int from, int *was) { int l, n = 0; for (l = 0; l < KL_N; l++) { n += was[l] && !(foreign(l, from) && a.d[l].on); was[l] = foreign(l, from) && a.d[l].on; } return n; }
/* left alone for so many bars: how often home moved on, and to how many scenes */
static int trips, scenes_, takes_;
static void alone(int n) { uint64_t at = 0; int i, was = a.hand.name; trips = scenes_ = takes_ = 0; at |= 1ull << was;
    for (i = 0; i < n; i++) { bars(1); if (a.hand.name != was) { was = a.hand.name; trips++; at |= 1ull << was; } }
    for (i = 0; i < TN_SCENES * TN_TAKES; i++) { takes_ += (int)(at >> i & 1); if (!(i % TN_TAKES)) scenes_ += (at >> i & 15) != 0; } }
/* lf1m, 2026-12-31: "any time i step away for a few minutes - it gets locked into a spot and then never evolves" */
static void travels(void)
{
    static const int LIT[] = { 15, 14, 13, 3, 12, 0 };   /* FROM: all; other scenes; this scene; no small loops; no sounds; nothing */
    int k, i, was, bpm, dials[4];
    for (k = 0; k < 6; k++) {
        start(9, 100); tn_do(&a, O_DIAL, P_ROAM, LIT[k]); alone(k < 2 ? 700 : k == 2 ? 300 : 200);
        printf("FROM %2d: home moved %d times, %d scenes, %d takes\n", LIT[k], trips, scenes_, takes_);
        if (k < 2) OK(scenes_ >= 7 && trips >= 7, "FROM %d: %d scenes", LIT[k], scenes_);
        else if (k == 2) OK(scenes_ == 1 && takes_ == 4, "only this scene: %d scenes, %d takes", scenes_, takes_);
        else OK(!trips, "FROM %d: home moved", LIT[k]);
    }
    for (k = 22; k < 100; k += 53) { start(9, k); tn_do(&a, O_DIAL, P_ROAM, 15); alone(900); printf("OFTEN %d: %d times\n", k, trips); OK(trips >= (k < 50 ? 1 : 3), "OFTEN %d: %d", k, trips); }
    start(9, 0); tn_do(&a, O_DIAL, P_ROAM, 15); alone(150); OK(!trips, "OFTEN at 0, and home moved");
    start(9, 100); tn_do(&a, O_DIAL, P_ROAM, 15); bars(40); tn_do(&a, O_STAY, 1, 0); alone(150); OK(!trips, "STAY, and home moved");
    start(9, 100); tn_do(&a, O_DIAL, P_ROAM, 15); bars(20); tn_do(&a, O_AGAIN, 1, 0); alone(150); OK(!trips, "these 8 bars again, and home moved");
    /* a hand that comes by now and then: it isn't pulled away from under it */
    start(9, 100); tn_do(&a, O_DIAL, P_ROAM, 15); was = a.hand.name;
    for (i = 0; i < 40; i++) { tn_do(&a, O_DIAL, P_SPACE, 40 + i % 5); bars(12); } OK(a.hand.name == was, "a hand was on it, and home moved");
    /* their loops come along, and are still theirs; and BACK is where they left it */
    start(9, 100); tn_do(&a, O_DIAL, P_ROAM, 15); OK(hd_here(&a, 2, 71.0f) >= 0, "no loop"); bars(20);
    { static hd_set lay; lay = a.hands.s; bpm = a.hand.bpm; for (i = 0; i < 4; i++) dials[i] = a.p[i];
      for (i = 0; i < 400 && a.hand.name == 9; i++) bars(1);
      OK(a.hand.name != 9 && tn_loops_of(&a) == 2, "home %d, loops of %d", a.hand.name, tn_loops_of(&a));
      OK(!memcmp(lay.pt, a.hands.s.pt, sizeof lay.pt) && !memcmp(lay.loop, a.hands.s.loop, sizeof lay.loop), "the loops are not what they were");
      bars(200); OK(tn_loops_of(&a) == 2, "further on: loops of %d", tn_loops_of(&a)); }
    for (i = 0; i < TN_MARKS; i++) { tn_do(&a, O_BACK, 1, 0); bars(1); }   /* (as far as it goes) */
    OK(a.hand.name == 9 && a.hand.bpm == bpm && a.p[0] == dials[0] && a.p[3] == dials[3] && tn_loops_of(&a) == 2 && !a.loops_of, "BACK: take %d, loops of %d", a.hand.name, tn_loops_of(&a));
    OK(hd_home(&a, 2) > 0, "their loop is gone");
    tn_do(&a, O_TAKE, 20, 0); bars(2); OK(tn_loops_of(&a) == 5, "a take by hand has its own scene's loops: %d", tn_loops_of(&a));
}
int main(void)
{
    travels(); if (getenv("QUICK")) return bad != 0;
    int take, i, l, was[KL_N], total = 0;
    for (take = 0; take < TN_SCENES * TN_TAKES; take += 5) {
        static const int LIT[] = { TN_ITS, 0, TN_HERE, TN_HERE | TN_ITS };
        int k;
        for (k = 0; k < 4; k++) {
            const int lit = LIT[k];
            int n, first;
            start(take, 0);
            tn_do(&a, O_DIAL, P_ROAM, TN_HERE | TN_ELSEWHERE);
            for (i = 0; i < 6; i++) press();
            tn_do(&a, O_DIAL, P_ROAM, lit);
            memset(was, 0, sizeof was); (void)leaving(lit, was);
            first = n = left(lit); total += n;
            bars(1);
            OK(left(lit) == n, "take %d: the light goes out and so does a sound, at once", take);
            for (i = 0; i < first; i++) {
                n = left(lit);
                press();
                OK(leaving(lit, was) == 1 && left(lit) == n - 1, "take %d FROM %d, press %d: %d left over, then %d", take, lit, i, n, left(lit));
            }
            for (i = 0; i < 4; i++) { press(); OK(!left(lit), "take %d FROM %d: one came that isn't lit", take, lit); }
            if (!(lit & 3)) for (l = 0; l < KL_N; l++) OK(!a.d[l].has || !a.d[l].on, "take %d FROM %d: place %d is not its own", take, lit, l);
        }
        /* by itself: one at a time */
        start(take, 100);
        tn_do(&a, O_DIAL, P_ROAM, TN_HERE | TN_ELSEWHERE); for (i = 0; i < 6; i++) press();
        tn_do(&a, O_DIAL, P_ROAM, TN_ITS);
        memset(was, 0, sizeof was); (void)leaving(TN_ITS, was);
        for (i = 0; i < 80 && left(TN_ITS); i++) { bars(1); OK(leaving(TN_ITS, was) <= 1, "take %d: two at once", take); }
        OK(!left(TN_ITS), "take %d: after %d bars by itself %d are still there", take, i, left(TN_ITS));
        /* its own loops: each press one, another each time, wherever HOW FAR is */
        for (k = 0; k <= 100; k += 50) {
            int before = -1;
            start(take, 0); tn_do(&a, O_DIAL, P_LEAN, k); tn_do(&a, O_DIAL, P_ROAM, TN_ITS); bars(2);
            for (i = 0; i < 6; i++) {
                int out_ = 0, j, f;
                tn_do(&a, O_NOW, 0, 0); do step(); while (a.b.step % 16); for (j = 0; j < 3; j++) step();
                OK(a.small.asked && a.small.at != before && (a.small.who[0] | a.small.who[1]), "take %d far %d press %d: no small loop", take, k, i);
                before = a.small.at;
                for (j = 0; j < 28; j++) { step(); for (l = 0; l < HD_OUTS; l++) { f = a.hands.out[l].used && a.hands.out[l].on; out_ |= f; } }
                OK(out_, "take %d far %d press %d: it moved nothing", take, k, i);
            }
            bars(8); OK(!a.small.asked, "take %d: what was asked for never ends", take);
        }
    }
    /* left alone for half an hour with the small loops and every sound lit: it has become something else, and at OFTEN's pace */
    for (take = 1; take < TN_SCENES * TN_TAKES; take += 28) {
        static const int OFTEN[] = { 22, 75, 100 };
        int k, last = 0;
        for (k = 0; k < 3; k++) {
            int from[KL_N], cut[KL_N], other = 0, news = 0, home = take, floor = take / TN_TAKES == 1 ? 4 : KL_N, n;
            start(take, OFTEN[k]); tn_do(&a, O_DIAL, P_ROAM, 15);
            for (l = 0; l < KL_N; l++) { from[l] = a.d[l].has ? a.d[l].from : a.hand.name; cut[l] = 0; }
            n = 30 * a.hand.bpm / 4;
            for (i = 0; i < n; i++) { bars(1); for (l = 0; l < KL_N; l++) { const int f = a.d[l].has ? a.d[l].from : a.hand.name; if (f != from[l]) { from[l] = f; news += a.hand.name == home; cut[l] = 1; } } home = a.hand.name; }
            for (l = 0; l < KL_N; l++) other += cut[l];
            printf("take %2d OFTEN %3d: %2d new sounds in half an hour, in %d places\n", take, OFTEN[k], news, other);
            OK(other >= floor - 2 && news > last && news <= n / 8, "take %d OFTEN %d: %d new, %d places", take, OFTEN[k], news, other);
            last = news;
        }
    }
    OK(total > 40, "only %d left over in all: this proves little", total);
    /* only theirs, and there are none: nothing to bring. BACK: to before it */
    start(0, 0); tn_do(&a, O_DIAL, P_ROAM, TN_YOURS); bars(2); press(); OK(!a.small.asked, "a loop of theirs, and they have none");
    start(0, 0); tn_do(&a, O_DIAL, P_ROAM, TN_ITS); bars(9); press(); bars(1); OK(a.small.asked, "asked"); tn_do(&a, O_BACK, 1, 0); bars(1); OK(!a.small.asked, "BACK, and it is still there");
    printf("now: %d checks, %d left over sounds, %d bad\n", checks, total, bad);
    return bad != 0;
}
