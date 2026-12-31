/* SPDX-License-Identifier: MPL-2.0 */
/* The looper (hands.h), without ears.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/hands_test.c sketches/tenement/core.c -lm -o build/hands_test && build/hands_test */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sk_core a, b;
#ifdef TN_ROOMY
static hd_shelf shelf;
#endif
static hd_set before;                    /* the FM-1's one step back */
static float ma[SK_MEM_FLOATS], mb[SK_MEM_FLOATS], out[2 * 4096];
static int bad, checks;
static float loudest;
#define OK(x, ...) do { checks++; if (!(x)) { bad++; printf("FAILED %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void on(sk_core *c, uint32_t n) { uint32_t i, k; while (n) { k = n > 128 ? 128 : n; sk_render(c, out, k); for (i = 0; i < 2 * k; i++) { float x = out[i]; if (!(x - x == 0.0f)) { bad++; printf("not a number\n"); exit(1); } x = x < 0 ? -x : x; if (x > loudest) loudest = x; } n -= k; } }
static uint32_t six(const sk_core *c) { return (uint32_t)(44100.0f * 15.0f / c->b.bpm); }
static void to_bar(sk_core *c) { while ((c->b.step - 1u) % 16u != 15u) on(c, 128); while ((c->b.step - 1u) % 16u != 0u) on(c, 128); }
static void bars(sk_core *c, float n) { on(c, (uint32_t)(n * 16.0f * (float)six(c))); }
static void start(sk_core *c, float *m, int take) { memset(m, 0, sizeof ma); sk_init(c, 1u, m); c->p[P_ROAM] = TN_HERE; tn_do(c, O_TAKE, take, 0); tn_do(c, O_STAY, 1, 0); on(c, 22050); to_bar(c); }
static int pages(const sk_core *c) { int i, n = 0; for (i = 0; i < HD_PAGES; i++) n += c->hands.used[i]; return n; }
static int layers(const sk_core *c, int loop) { int i, n = 0; for (i = 0; i < HD_LAYERS; i++) n += c->hands.s.layer[i].on && c->hands.s.layer[i].loop == loop; return n; }
#ifdef TN_ROOMY
static int hd_find_in(const sk_core *c, int loop, int lane, int f) { int i; for (i = 0; i < HD_LAYERS; i++) if (c->hands.s.layer[i].on && c->hands.s.layer[i].loop == loop && c->hands.s.layer[i].lane == lane && c->hands.s.layer[i].f == f) return 1; return 0; }
#endif
static float kat(const sk_core *c, int l) { int all = hd_period(c, l), r = (int)(2u * (c->b.step - 1u - c->hands.play[l].begun)) % all; return (float)(r < 0 ? r + all : r) + 2.0f * c->hands.in; }
static int signs(const sk_core *c, int loop) { int i, n = 0; for (i = 0; i < HD_SIGNS; i++) n += c->hands.s.sign[i].on == loop + 1; return n; }
static const tn_sound *called(const sk_core *c) { static tn_sound t; hd_named(c, c->picked, 0, &t); return &t; }
static int env_is(const sk_core *c) { return tn_env_is(called(c)); }
static int lfo_is(const sk_core *c) { return tn_lfo_is(called(c)); }
static int cut_is(const sk_core *c) { return tn_preset_is(c, called(c)); }
static void upto(sk_core *c, float at) { while (c->hands.play[c->hands.s.cur].at >= at) on(c, 64); while (c->hands.play[c->hands.s.cur].at < at) on(c, 64); }   /* to that point of the open loop, the next time */
static int taps(const sk_core *c, int loop) { int i, n = 0; for (i = 0; i < HD_TAPS; i++) n += c->hands.s.tap[i].layer && c->hands.s.layer[c->hands.s.tap[i].layer - 1].loop == loop; return n; }
static float near(float x, float y) { return x > y ? x - y : y - x; }

int main(int argc, char **argv)     /* 1: all but the long mix at the end; 2: only that; nothing: both */
{
    const int part = argc > 1 ? atoi(argv[1]) : 0;
    int i, j, k;
    printf("the looper's state: %u bytes, of which kept %u; a bar of a layer %d; the diary %u\n", (unsigned)sizeof(hd_state), (unsigned)sizeof(hd_set), HD_PT, (unsigned)sizeof a.hands.log);

    if (part == 2) goto mix;
    /* a new layer, round and round, over a dial that stands where it stood */
    start(&a, ma, 0);
    hd_bars(&a, 2);
    hd_set_to(&a, HS_REC, 1);
    { int p = a.p[0]; hd_touch(&a, 1, HD_BIG, 0); for (i = 0; i < 16; i++) { hd_move(&a, 1, (float)(p > 50 ? p - 2 * i : p + 2 * i)); on(&a, six(&a)); } hd_lift_off(&a, 1);
      OK(a.p[0] == p, "REC turned the dial itself: %d, %d", a.p[0], p);
      OK(layers(&a, 0) == 1, "%d layers", layers(&a, 0));
      bars(&a, 0.5f);
      OK(near(a.dial[0], (float)p) > 24.0f, "let go: it stays there to the loop's end: %f, %d", a.dial[0], p);
      hd_set_to(&a, HS_REC, 0);
      to_bar(&a);
      for (i = 0; i < 32; i++) { on(&a, six(&a)); }
      to_bar(&a); to_bar(&a);
      while (a.hands.play[a.hands.s.cur].at > 1.0f) on(&a, 128);
      j = 0;
      { float most = 0, least = 100; for (i = 0; i < 32; i++) { most = a.dial[0] > most ? a.dial[0] : most; least = a.dial[0] < least ? a.dial[0] : least; on(&a, six(&a)); } OK(most - least > 24.0f, "it goes round: %f..%f", least, most); }
    }
    /* a second layer on top, a sound's dial; the first goes on */
    hd_set_to(&a, HS_REC, 1);
    { int v = tn_field(tn_heard(&a, KL_LOW), F_LEVEL); hd_touch(&a, 2, KL_LOW, F_LEVEL); hd_move(&a, 2, 30.0f); bars(&a, 0.5f); hd_lift_off(&a, 2);
      OK(layers(&a, 0) == 2, "two layers: %d", layers(&a, 0)); OK(tn_field(&a.hand.s[KL_LOW], F_LEVEL) == v, "the sound itself was turned"); }
    /* an old layer is written over only where the hand is */
    { float was[64]; int y = -1; for (i = 0; i < HD_LAYERS; i++) if (a.hands.s.layer[i].on && a.hands.s.layer[i].lane == HD_BIG) y = i;
      while (a.hands.play[a.hands.s.cur].at > 1.0f) on(&a, 128);
      for (i = 0; i < 64; i++) was[i] = hd_line_at(&a, y, i);
      bars(&a, 0.5f); hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 50.0f); bars(&a, 0.25f); hd_lift_off(&a, 1); k = (int)a.hands.play[a.hands.s.cur].at;
      for (i = j = 0; i < 64; i++) j += near(was[i], hd_line_at(&a, y, i)) > 0.01f && (i < 15 || i > k + 1);
      OK(!j, "%d points changed where no hand was", j); for (i = 17, j = 0; i < 23; i++) j += near(was[i], hd_line_at(&a, y, i)) > 0.01f; OK(j, "the hand wrote nothing"); 
      /* amount, shift, smooth; drawing bakes them */
      hd_edit(&a, y, HE_AMOUNT, -100); OK(near(hd_line_at(&a, y, 30), 0.0f) > 0.0f, "flat"); { float x = hd_line_at(&a, y, 40); hd_edit(&a, y, HE_AMOUNT, 100); OK(near(x, -hd_line_at(&a, y, 40)) < 0.001f, "upside down"); x = hd_line_at(&a, y, 20); hd_edit(&a, y, HE_SHIFT, 8); OK(near(x, hd_line_at(&a, y, 28)) < 0.001f, "a beat later"); }
      hd_edit(&a, y, HE_SMOOTH, 8); { float x = hd_line_at(&a, y, 50); hd_draw(&a, y, 0, 3, 0.5f, 0.5f); OK(near(x, hd_line_at(&a, y, 50)) < 0.01f, "drawing in it changed the rest"); OK(near(hd_line_at(&a, y, 2), 0.5f) < 0.01f, "it did not draw"); OK(a.hands.s.layer[y].shift == 0, "not baked"); }
      hd_wipe(&a, y, 0, 8); OK(near(hd_line_at(&a, y, 2), 0.0f) < 0.001f, "not wiped"); k = pages(&a); hd_wipe(&a, y, 0, 64); OK(layers(&a, 0) == 1 && pages(&a) == k - 2, "gone, and its bars are free"); }

    /* held keys: a press is as long as it was at any speed, and the kick is back on its one */
    start(&a, ma, 12);
    hd_bars(&a, 4); hd_set_to(&a, HS_REC, 1);
    while (kat(&a, 0) < 112.0f) on(&a, 64);
    hd_key(&a, 0, 1); OK(a.hands.by_hand == 1, "down"); while (kat(&a, 0) > 100.0f) on(&a, 64); hd_key(&a, 0, 0); on(&a, 1024); hd_set_to(&a, HS_REC, 0);
    OK(layers(&a, 0) == 1 && taps(&a, 0) == 1, "%d, %d presses", layers(&a, 0), taps(&a, 0));
    for (k = 0; k < 4; k++) { int n = 0, wrong = 0, all; hd_set_to(&a, HS_SPEED, k); all = hd_period(&a, 0); while (kat(&a, 0) > 2.0f) on(&a, 128); for (i = 0; i < all / 2; i++) { int at = i; on(&a, six(&a) / 2); at = (int)kat(&a, 0); if (a.hands.held & 1) { n++; wrong += at < all - 17; } on(&a, six(&a) / 2); } OK(n >= 7 && n <= 8 && !wrong, "speed %d: NO KICK for %d 16ths of %d, %d of them too soon", k, n, all / 2, wrong); }
    /* a second press takes the place of the one it touches; ERASE takes one away as it goes by */
    hd_set_to(&a, HS_SPEED, 2); on(&a, 128); while (kat(&a, 0) < 116.0f || kat(&a, 0) > 119.0f) on(&a, 128); hd_set_to(&a, HS_REC, 1); hd_key(&a, 1, 1); on(&a, 4 * six(&a)); hd_key(&a, 1, 0); on(&a, 512); hd_set_to(&a, HS_REC, 0);
    OK(taps(&a, 0) == 1, "%d presses", taps(&a, 0)); while (kat(&a, 0) > 10.0f) on(&a, 128); while (kat(&a, 0) < 119.0f) on(&a, 128); OK(a.hands.held == 2, "ONLY KICK it is: %d", a.hands.held);
    { int y; for (y = 0; !a.hands.s.layer[y].on; y++) { } k = hd_tap_add(&a, y, 0, 8, 1); OK(k >= 0 && taps(&a, 0) == 2, "drawn"); hd_tap_add(&a, y, 32, 64, 1); while (kat(&a, 0) > 10.0f) on(&a, 128); hd_set_to(&a, HS_ERASE, 1); hd_key(&a, 0, 1); bars(&a, 0.5f); hd_key(&a, 0, 0); hd_set_to(&a, HS_ERASE, 0); OK(taps(&a, 0) == 2, "erased: %d", taps(&a, 0)); hd_tap_add(&a, y, 0, 8, 1); }
    /* MUTATE: it waits its turn, and comes back on its one */
    start(&a, ma, 12); hd_bars(&a, 1); hd_set_to(&a, HS_REC, 1); hd_key(&a, 0, 1); hd_key(&a, 0, 0); hd_set_to(&a, HS_REC, 0); hd_wipe(&a, -1, 0, 0);
    hd_set_to(&a, HS_REC, 1); while (kat(&a, 0) < 24.0f) on(&a, 64); hd_key(&a, 0, 1); while (kat(&a, 0) > 20.0f) on(&a, 64); hd_key(&a, 0, 0); on(&a, 512); hd_set_to(&a, HS_REC, 0);
    { int plain = 0, much = 0, late = 0, was = 0, m; for (m = 0; m < 2; m++) { hd_set_to(&a, HS_MUTATE, m ? 100 : 0); for (i = 0; i < 64 * 32; i++) { int is; on(&a, six(&a) / 2); is = a.hands.held & 1; if (is && !was) { if (m) much++; else plain++; } if (!is && was && m) { int at = (int)kat(&a, 0); late += at > 2 && at < 30; } was = is; } }
      OK(plain >= 63 && much > 3 && much < 14, "drops in 64 bars: %d as played, %d with MUTATE all the way up", plain, much); OK(!late, "%d came back off the one", late); }

    /* LIFT: a move out of its loop, on the beat it was on; it comes when it is asked, and by itself every so many turns, at the end of the one that goes round */
    start(&a, ma, 0); hd_bars(&a, 4); hd_set_to(&a, HS_REC, 1); hd_touch(&a, 1, HD_BIG, 1); for (i = 0; i < 8; i++) { hd_move(&a, 1, 20.0f + 8.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1);
    while (kat(&a, 0) < 122.0f) on(&a, 64); hd_key(&a, 7, 1); while (kat(&a, 0) < 125.0f && kat(&a, 0) > 100.0f) on(&a, 64); hd_key(&a, 7, 0); on(&a, 512); hd_set_to(&a, HS_REC, 0);
    { int y, to, n = 0, at = 0, times = 0, was = 0; for (y = 0; !a.hands.s.layer[y].on || a.hands.s.layer[y].lane != HD_KEY; y++) { }
      to = hd_lift(&a, y); OK(to == 1 && layers(&a, 0) == 1 && layers(&a, 1) == 1 && a.hands.s.loop[1].bars == 1 && a.hands.s.loop[1].kind == HL_ONCE, "lifted: %d, %d and %d layers, %d bars", to, layers(&a, 0), layers(&a, 1), a.hands.s.loop[1].bars);
      for (i = 0; i < 128; i++) { on(&a, six(&a) / 2); n += a.hands.held >> 7 & 1; } OK(!n, "it still comes by itself");
      hd_fire(&a, 1); for (i = 0; i < 256; i++) { int is; on(&a, six(&a) / 4); is = a.hands.held >> 7 & 1; if (is && !was) times++, at = (int)kat(&a, 0) % 32; was = is; } OK(times == 1 && at >= 25 && at <= 27, "asked for: %d times, at %d", times, at);
      hd_pick(&a, 1); OK(a.hands.s.cur == 1 && a.hands.s.main == 0, "open, and the other goes round"); hd_set_to(&a, HS_OFTEN, 2);
      for (times = was = at = i = 0; i < 16 * 16 * 4; i++) { int is; on(&a, six(&a) / 4); is = a.hands.held >> 7 & 1; if (is && !was) times++, at += (int)kat(&a, 0) < 120; was = is; } OK(times == 2 && !at, "every second turn: %d in 16 bars, %d not at the end", times, at);
      hd_set_to(&a, HS_KIND, HL_UNDER); for (times = was = i = 0; i < 16 * 4 * 4; i++) { int is; on(&a, six(&a) / 4); is = a.hands.held >> 7 & 1; times += is && !was; was = is; } OK(times == 4, "UNDER: %d in 4 bars", times);
      hd_set_to(&a, HS_KIND, HL_NEXT); to_bar(&a); on(&a, 256); OK(a.hands.s.main == 1, "NEXT"); hd_set_to(&a, HS_KIND, HL_UNDER); OK(a.hands.s.main == 0, "and the first again: %d", a.hands.s.main); }
    /* two loops on one dial add up, and a hand with REC leaves what is heard under it as it was */
    { int y; float most = 0; hd_set_to(&a, HS_REC, 1); hd_touch(&a, 1, HD_BIG, 1); hd_move(&a, 1, 80.0f); for (i = 0; i < 16; i++) { on(&a, six(&a)); if (i > 2) most = near(a.dial[1], 80.0f) > most ? near(a.dial[1], 80.0f) : most; } hd_lift_off(&a, 1); hd_set_to(&a, HS_REC, 0); OK(most < 4.0f, "a hand at 80 is heard %f off", most);
      for (y = 0; !a.hands.s.layer[y].on || a.hands.s.layer[y].loop != 1 || a.hands.s.layer[y].lane != HD_BIG; y++) { } OK(1, "%d", y); }

    /* MUTATE 0 is as written; KEEP writes what was heard */
    start(&a, ma, 4); hd_bars(&a, 2); hd_set_to(&a, HS_REC, 1); hd_touch(&a, 1, HD_BIG, 1); for (i = 0; i < 32; i++) { hd_move(&a, 1, (float)(50 + (i % 16 < 8 ? 3 * (i % 8) : 24 - 3 * (i % 8)))); on(&a, six(&a)); } hd_lift_off(&a, 1); hd_set_to(&a, HS_REC, 0);
    while (a.hands.play[a.hands.s.cur].at > 1.0f) on(&a, 128);
    { float d = 0, e = 0; int y = 0; for (y = 0; !a.hands.s.layer[y].on; y++) { } for (i = 0; i < 256; i++) { on(&a, 512); d += near(a.hands.is[y], hd_line_at(&a, y, (int)a.hands.play[a.hands.s.cur].at)); } OK(d / 256 < 0.03f, "MUTATE 0 strays: %f", d / 256);
      hd_set_to(&a, HS_MUTATE, 80); for (i = 0; i < 256; i++) { on(&a, 512); e += near(a.hands.is[y], hd_line_at(&a, y, (int)a.hands.play[a.hands.s.cur].at)); } OK(e / 256 > 0.03f, "MUTATE 80 does not: %f", e / 256);
      while (a.hands.play[a.hands.s.cur].at > 1.0f) on(&a, 128);
      { float was[64]; for (i = 0; i < 64; i++) { while ((int)a.hands.play[a.hands.s.cur].at != i) on(&a, 128); was[i] = a.hands.is[y]; if (i == 40) hd_keep(&a); } for (i = 0, d = 0; i < 64; i++) d += near(was[i], hd_line_at(&a, y, i)); OK(d / 64 < 0.03f, "KEEP kept something else: %f", d / 64); }
      hd_edit(&a, y, HE_LOCK, 1); on(&a, 128); for (i = 0, d = 0; i < 256; i++) { on(&a, 512); d += near(a.hands.is[y], hd_line_at(&a, y, (int)a.hands.play[a.hands.s.cur].at)); } OK(d / 256 < 0.03f, "locked, it strays: %f", d / 256);
      /* CATCH LAST: the round before, as it was */
      { float was[64]; int to, z; hd_edit(&a, y, HE_LOCK, 0); hd_set_to(&a, HS_MUTATE, 100); while (a.hands.play[0].at > 1.0f) on(&a, 128); on(&a, 512); while (a.hands.play[0].at > 1.0f) on(&a, 128);
        for (i = 0; i < 64; i++) { while ((int)a.hands.play[0].at != i) on(&a, 128); was[i] = a.hands.is[y]; } bars(&a, 0.6f); to = hd_last(&a); OK(to == 1 && a.hands.s.loop[1].mutate == 0 && a.hands.s.cur == 0, "caught: %d", to); for (z = 0; !a.hands.s.layer[z].on || a.hands.s.layer[z].loop != 1; z++) { } for (i = 0, d = 0; i < 64; i++) d += near(was[i], hd_line_at(&a, z, i)); OK(d / 64 < 0.03f, "it is another one: %f", d / 64); } }

    /* the last bars, after the fact */
    start(&a, ma, 0);
    { int p = a.p[2], to; hd_touch(&a, 1, HD_BIG, 2); for (i = 0; i < 24; i++) { hd_move(&a, 1, 20.0f + 2.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1); hd_key(&a, 2, 1); bars(&a, 0.25f); hd_key(&a, 2, 0); bars(&a, 0.5f);
      OK(a.p[2] == 66, "no REC: the dial was turned: %d", a.p[2]);
      to = hd_grab(&a, 4); OK(to == 0 && layers(&a, 0) == 2, "grabbed: %d, %d layers", to, layers(&a, 0)); OK(a.p[2] == p, "and the dial is back: %d, %d", a.p[2], p);
      OK(hd_grab(&a, 4) == -1, "twice"); bars(&a, 1.0f);
      { float most = 0, least = 100; int lid = 0; for (i = 0; i < 64; i++) { on(&a, six(&a)); most = a.dial[2] > most ? a.dial[2] : most; least = a.dial[2] < least ? a.dial[2] : least; lid += a.hands.held >> 2 & 1; } OK(least < 25 && most > 60 && lid >= 3 && lid <= 5, "%f..%f, the lid %d 16ths", least, most, lid); }
      /* longer: it goes on. A copy is one of its own */
      hd_bars(&a, 8); { int y; float d = 0; for (y = 0; a.hands.s.layer[y].lane != HD_BIG || !a.hands.s.layer[y].on; y++) { } for (i = 0; i < 128; i++) d += near(hd_line_at(&a, y, i), hd_line_at(&a, y, i + 128)); OK(d < 0.01f, "the new bars differ"); }
      to = hd_copy(&a); OK(to == 1 && layers(&a, 1) == 2, "copy: %d", to); hd_wipe(&a, -1, 0, 0); OK(!layers(&a, 0) && layers(&a, 1) == 2, "the copy went too"); hd_pick(&a, 1); on(&a, 128); OK(a.hands.s.main == 0, "at once"); to_bar(&a); on(&a, 256); OK(a.hands.s.main == 1, "on the bar"); }
    /* in order, and wandering; a loop is played its rounds */
    hd_copy(&a); hd_copy(&a); 
    for (i = 0; i < 4; i++) { a.hands.s.loop[i].bars = 1; a.hands.s.loop[i].speed = 2; }
    hd_set_to(&a, HS_CHAIN, HC_ORDER); hd_set_to(&a, HS_ROUNDS, 2);
    { int seen[HD_LOOPS] = { 0 }, was = a.hands.s.cur, n = 0; for (i = 0; i < 24; i++) { to_bar(&a); on(&a, 256); seen[a.hands.s.cur]++; n += was != a.hands.s.cur; was = a.hands.s.cur; } for (i = j = 0; i < HD_LOOPS; i++) j += seen[i] > 0; OK(j == 3 && n >= 10 && n <= 13, "order: %d loops, %d changes in 24 bars", j, n);
      hd_set_to(&a, HS_REC, 1); was = a.hands.s.cur; for (i = 0; i < 8; i++) to_bar(&a); OK(was == a.hands.s.cur, "it left while REC was on"); hd_set_to(&a, HS_REC, 0);
      hd_set_to(&a, HS_CHAIN, HC_WANDER); memset(seen, 0, sizeof seen); for (i = 0; i < 120; i++) { to_bar(&a); on(&a, 256); seen[a.hands.s.cur]++; } OK(seen[1] > 20 && seen[2] > 20 && seen[3] + seen[0] > 20, "wander: %d %d %d %d", seen[0], seen[1], seen[2], seen[3]); }

    /* another kind of sound in its place: its length goes on as the new one's length; a tone that it has not sleeps, and wakes */
    start(&a, ma, 0); hd_set_to(&a, HS_REC, 1);
    { tn_sound had; int v = K_CUT[a.hand.s[KL_VOICE].cut].voice, t = tn_role(v, TO_LENGTH), other = tn_role(v, TO_TONE), y, role = 0, slept = 0, woke = 0; if (t < 0) t = 0;
      hd_touch(&a, 1, KL_VOICE, t); hd_move(&a, 1, (float)tn_prop(&a.hand.s[KL_VOICE], t)->hi); bars(&a, 0.5f); hd_lift_off(&a, 1);
      hd_touch(&a, 1, KL_VOICE, other); hd_move(&a, 1, (float)tn_prop(&a.hand.s[KL_VOICE], other)->hi); bars(&a, 0.5f); hd_lift_off(&a, 1); hd_set_to(&a, HS_REC, 0);
      had = a.hand.s[KL_VOICE];
      for (k = 0; k < K_CUTS; k++) { if (K_CUT[k].lane != KL_VOICE || K_CUT[k].voice == v) continue; a.picked = KL_VOICE; tn_do(&a, O_CUT, k, 0); on(&a, 512); if (getenv("SAY")) for (y = 0; y < HD_LAYERS; y++) if (a.hands.s.layer[y].on) printf("cut %d voice %d->%d f %d asleep %d t %d other %d\n", k, v, K_CUT[k].voice, a.hands.s.layer[y].f, a.hands.asleep[y], t, other); for (y = 0; y < HD_LAYERS; y++) if (a.hands.s.layer[y].on) { if (a.hands.s.layer[y].f == other) slept += a.hands.asleep[y]; else role += !a.hands.asleep[y]; } }
      a.hand.s[KL_VOICE] = had; on(&a, 512); for (y = 0; y < HD_LAYERS; y++) if (a.hands.s.layer[y].on) woke += !a.hands.asleep[y];
      OK(role && slept && woke == 2, "swaps: the length went on %d times, the other slept %d, awake again %d", role, slept, woke); }

    /* kept, and back in another one */
    start(&a, ma, 0); hd_set_to(&a, HS_REC, 1); hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 90.0f); bars(&a, 1); hd_lift_off(&a, 1); hd_key(&a, 4, 1); bars(&a, 0.5f); hd_key(&a, 4, 0); hd_set_to(&a, HS_REC, 0);
    start(&b, mb, 8); { hd_set *s = hd_kept(&a); memcpy(&b.hands.s, s, sizeof *s); OK(hd_back(&b, 1) == 1 && layers(&b, 0) == 2 && pages(&b) == pages(&a) && b.hand.name == a.hand.name, "kept"); bars(&b, 5);
      for (i = 0; i < (int)sizeof b.hands.s; i++) ((uint8_t *)&b.hands.s)[i] = (uint8_t)(i * 2654435761u >> 13); b.hands.s.magic = HD_MAGIC; hd_back(&b, 1); bars(&b, 4); b.hands.s.magic = 1; hd_back(&b, 1); OK(!layers(&b, 0), "nonsense"); bars(&b, 1); }

    /* a preset flipped, and what the LFO moves, while REC is lit: they stay where they were put, round after round, and make no row; a way beside them goes round. A choice this loop has already is written into it */
    start(&a, ma, 0); hd_bars(&a, 2); hd_set_to(&a, HS_REC, 1); tn_do(&a, O_PICK, KL_VOICE, 0); while (kat(&a, 0) < 30.0f || kat(&a, 0) > 34.0f) on(&a, 64);
    { tn_sound was = a.hand.s[KL_VOICE], own; int n = tn_tos(K_CUT[was.cut].voice), to = (tn_field(&was, F_TO) + 1) % n;
      tn_do(&a, O_LFO, 3, 0); tn_do(&a, O_FIELD, F_TO, to); tn_do(&a, O_ENV, 5, 0);
      hd_touch(&a, 3, KL_VOICE, F_SHAPE); hd_move(&a, 3, (float)((TN_LFO[3].shape + 1) % 5)); bars(&a, 0.25f); hd_lift_off(&a, 3);
      OK(!layers(&a, 0), "a choice made %d rows", layers(&a, 0));
      hd_touch(&a, 1, KL_VOICE, F_LEVEL); for (i = 0; i < 8; i++) { hd_move(&a, 1, 40.0f + 5.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1);
      OK(layers(&a, 0) == 1 && a.hand.s[KL_VOICE].level == was.level, "a way: %d rows, the dial at %d, was %d", layers(&a, 0), a.hand.s[KL_VOICE].level, was.level);
      bars(&a, 5); hd_heard(&a, KL_VOICE, &own);
      OK(own.lfo.rate == TN_LFO[3].rate && own.lfo.shape == (TN_LFO[3].shape + 1) % 5 && tn_field(&own, F_TO) == to && own.env.attack == TN_ENV[5].e.attack, "rounds later: rate %d %d, shape %d, to %d %d", own.lfo.rate, TN_LFO[3].rate, own.lfo.shape, tn_field(&own, F_TO), to);
      hd_set_to(&a, HS_REC, 0); }
    start(&a, ma, 0); tn_do(&a, O_PICK, KL_VOICE, 0); bars(&a, 1);
    { int was = tn_field(&a.hand.s[KL_VOICE], F_TO), n = tn_tos(K_CUT[a.hand.s[KL_VOICE].cut].voice), q; tn_do(&a, O_FIELD, F_TO, (was + 1) % n); bars(&a, 0.5f); tn_do(&a, O_FIELD, F_TO, (was + 2) % n); bars(&a, 0.5f); i = hd_grab(&a, 2);
      OK(i >= 0 && layers(&a, i) == 1 && tn_field(&a.hand.s[KL_VOICE], F_TO) == was, "choices caught: loop %d", i);
      hd_set_to(&a, HS_REC, 1); bars(&a, 0.5f); tn_do(&a, O_FIELD, F_TO, (was + 1) % n); q = tn_field(&a.hand.s[KL_VOICE], F_TO); OK(layers(&a, i) == 1 && q == was, "into the row that is there: %d, was %d", q, was); }
    /* a sound that is off: a hand on one of its dials has it back, a loop does not; and a step back has it off */
    start(&a, ma, 0); a.hands.undo = &before; hd_set_to(&a, HS_REC, 1); hd_touch(&a, 1, KL_DUST, F_LEVEL); for (i = 0; i < 8; i++) { hd_move(&a, 1, 40.0f + 5.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1); hd_set_to(&a, HS_REC, 0);
    tn_do(&a, O_MUTE, KL_DUST, 0); if (!(a.mute >> KL_DUST & 1)) tn_do(&a, O_MUTE, KL_DUST, 0);
    bars(&a, 9); OK(a.mute >> KL_DUST & 1, "a loop switched a sound on");
    { int v = a.hand.s[KL_DUST].level; hd_touch(&a, 1, KL_DUST, F_V0); on(&a, 512); OK(a.mute >> KL_DUST & 1, "a finger that has not moved"); hd_move(&a, 1, (float)(tn_field(&a.hand.s[KL_DUST], F_V0) + 3)); on(&a, 512); hd_lift_off(&a, 1);
      OK(!(a.mute >> KL_DUST & 1) && a.d[KL_DUST].on, "a hand on its dial left it off");
      hd_ask(&a, HO_BACK, 1); OK(a.mute >> KL_DUST & 1 && a.hand.s[KL_DUST].level == v, "a step back left it on"); hd_ask(&a, HO_BACK, -1); OK(!(a.mute >> KL_DUST & 1), "ahead again");
      tn_do(&a, O_MUTE, KL_DUST, 0); tn_do(&a, O_DIAL, P_LEVEL + KL_DUST, 50); OK(!(a.mute >> KL_DUST & 1), "its level left it off"); tn_do(&a, O_UNDO, 0, 0); OK(a.mute >> KL_DUST & 1, "UNDO left it on"); }
    a.hands.undo = 0;
    hd_set_to(&a, HS_SPEEDS, 0); for (i = j = 0; i < HD_LOOPS; i++) j += a.hands.s.loop[i].speed != 0; OK(!j, "%d loops at another speed", j);
    start(&a, ma, 0); tn_do(&a, O_PICK, KL_VOICE, 0); bars(&a, 1); { tn_do(&a, O_LFO, 3, 0); bars(&a, 1); i = hd_grab(&a, 4); OK(i >= 0 && signs(&a, i) == 1, "a preset caught: loop %d, %d of them", i, i < 0 ? 0 : signs(&a, i)); bars(&a, 6); OK(lfo_is(&a) == 3, "caught, and it is called %d", lfo_is(&a)); }

    /* presets while REC is lit. One: every value of it, exactly, and it stays so, over the loop's end too. Two: turn and turn about, each from where it was pressed */
    start(&a, ma, 0); a.hands.undo = &before; hd_bars(&a, 2); tn_do(&a, O_PICK, KL_VOICE, 0); hd_set_to(&a, HS_REC, 1);
    { tn_sound was = a.hand.s[KL_VOICE], t; int c0 = -1, c1 = -1, far = -1; float x;
      for (k = 0; k < K_CUTS; k++) { if (K_CUT[k].lane != KL_VOICE) continue; if (K_CUT[k].voice != K_CUT[was.cut].voice) { far = k; continue; } if (c0 < 0) c0 = k; else if (c1 < 0) c1 = k; }
      upto(&a, 8.0f); tn_do(&a, O_ENV, 5, 0); OK(signs(&a, 0) == 1 && !layers(&a, 0), "one press: %d presets, %d rows", signs(&a, 0), layers(&a, 0)); OK(!memcmp(&a.hand.s[KL_VOICE], &was, sizeof was), "the sound itself was changed");
      for (i = 0; i < 12; i++) { bars(&a, 0.5f); OK(env_is(&a) == 5, "half bar %d: it is called %d", i, env_is(&a)); }
      upto(&a, 40.0f); tn_do(&a, O_ENV, 2, 0); hd_set_to(&a, HS_REC, 0); OK(signs(&a, 0) == 2, "two: %d", signs(&a, 0));
      for (i = 0; i < 3; i++) { upto(&a, 20.0f); OK(env_is(&a) == 5, "round %d, the first: %d", i, env_is(&a)); upto(&a, 50.0f); OK(env_is(&a) == 2, "round %d, the second: %d", i, env_is(&a)); upto(&a, 4.0f); OK(env_is(&a) == 2, "round %d, over the end: %d", i, env_is(&a)); }
      /* on the way from one to the other */
      hd_ask(&a, HO_PICK, 0); hd_set_to(&a, HS_SLIDE, SL_BAR); { float u = (float)TN_ENV[5].e.fade, v = (float)TN_ENV[2].e.fade, lo = u < v ? u : v, hi = u < v ? v : u, m, n;
        upto(&a, 41.0f); m = (float)tn_heard(&a, KL_VOICE)->env.fade; OK(near(m, u) < 0.2f * (hi - lo), "a bar's way, begun: %f of %f..%f", m, u, v);
        upto(&a, 56.0f); n = (float)tn_heard(&a, KL_VOICE)->env.fade; OK(n > lo && n < hi, "halfway: %f of %f..%f", n, u, v); OK(env_is(&a) == 2, "on its way it is called %d", env_is(&a));
        upto(&a, 7.5f); OK(near((float)tn_heard(&a, KL_VOICE)->env.fade, v) < 25.0f, "a bar later it is there: %f, %d", v, tn_heard(&a, KL_VOICE)->env.fade);
        hd_set_to(&a, HS_SLIDE, SL_BEAT); upto(&a, 50.0f); OK((float)tn_heard(&a, KL_VOICE)->env.fade == v, "a beat later it is there");
        hd_set_to(&a, HS_SLIDE, SL_ALL); upto(&a, 9.0f); OK(near((float)tn_heard(&a, KL_VOICE)->env.fade, u) < 0.2f * (hi - lo), "all the way: at its first it is the first"); upto(&a, 24.0f); m = (float)tn_heard(&a, KL_VOICE)->env.fade; OK(m > lo && m < hi, "and between them between them: %f", m); upto(&a, 39.0f); OK(near((float)tn_heard(&a, KL_VOICE)->env.fade, v) < 0.2f * (hi - lo), "it gets there as the second comes");
        hd_set_to(&a, HS_SLIDE, SL_CUT); upto(&a, 38.0f); OK((float)tn_heard(&a, KL_VOICE)->env.fade == u, "cut: it waits"); }
      /* a hand after it: on top until the next one. REC: into the preset, for good */
      upto(&a, 44.0f); hd_touch(&a, 1, KL_VOICE, F_ATTACK); hd_move(&a, 1, (float)TN_ENV[2].e.attack + 90.0f); on(&a, 1024); hd_lift_off(&a, 1); on(&a, 1024); OK(env_is(&a) == -1, "a hand moved it, and it is still called %d", env_is(&a)); upto(&a, 20.0f); OK(env_is(&a) == 5, "the next one: %d", env_is(&a)); upto(&a, 44.0f); OK(env_is(&a) == 2, "and it, again: %d", env_is(&a));
      hd_set_to(&a, HS_REC, 1); tn_do(&a, O_FIELD, F_FLOOR, 77); hd_set_to(&a, HS_REC, 0); upto(&a, 20.0f); upto(&a, 44.0f); hd_heard(&a, KL_VOICE, &t); OK(t.env.floor == 77 || layers(&a, 0), "a hand in REC is not kept: %d", t.env.floor);
      /* taken out one by one, back, ahead */
      i = signs(&a, 0); for (k = 0; k < HD_SIGNS && !a.hands.s.sign[k].on; k++) { }
      hd_ask(&a, HO_SIGN, k); OK(signs(&a, 0) == i - 1, "one out: %d", signs(&a, 0)); hd_ask(&a, HO_BACK, 1); OK(signs(&a, 0) == i, "back: %d", signs(&a, 0)); hd_ask(&a, HO_BACK, -1); OK(signs(&a, 0) == i - 1, "ahead: %d", signs(&a, 0)); hd_ask(&a, HO_BACK, 1);
      /* a copy, a longer loop, an empty one */
      i = hd_copy(&a); OK(i > 0 && signs(&a, i) == signs(&a, 0) && signs(&a, 0) == 2, "a copy: loop %d", i); hd_pick(&a, 0); hd_bars(&a, 4); OK(signs(&a, 0) == 4, "twice as long: %d", signs(&a, 0)); upto(&a, 2.0f); upto(&a, 74.0f); OK(env_is(&a) == 5, "its second half: %d", env_is(&a));
      { static hd_set kept; memcpy(&kept, &a.hands.s, sizeof kept); start(&b, mb, 0); memcpy(&b.hands.s, &kept, sizeof kept); hd_back(&b, 1); OK(signs(&b, 0) == 4, "kept and read again: %d", signs(&b, 0)); bars(&b, 3); kept.sign[0].on = 200; kept.sign[1].lane = 99; kept.sign[2].at = -5; kept.sign[3].cut = 9999; memcpy(&b.hands.s, &kept, sizeof kept); hd_back(&b, 1); bars(&b, 5); }
      hd_ask(&a, HO_WIPE, -1); OK(!signs(&a, 0), "empty: %d", signs(&a, 0)); for (i = 1; i < HD_LOOPS; i++) { hd_pick(&a, i); hd_wipe(&a, -1, 0, 0); } bars(&a, 9); OK(!a.hands.wears[KL_VOICE] && a.hand.s[KL_VOICE].env.fade == was.env.fade, "nothing left of them, and the sound isn't as it was");
      /* voices, the LFO, a pattern; another kind of voice is a cut whatever the way */
      if (c0 >= 0 && far >= 0) { hd_pick(&a, 0); hd_bars(&a, 2); hd_set_to(&a, HS_SLIDE, SL_ALL); hd_set_to(&a, HS_REC, 1); upto(&a, 8.0f); tn_do(&a, O_CUT, c0, 0); upto(&a, 40.0f); tn_do(&a, O_CUT, far, 0); tn_do(&a, O_LFO, 3, 0); hd_set_to(&a, HS_REC, 0); OK(signs(&a, 0) == 3, "voices: %d", signs(&a, 0));
        for (i = 0; i < 2; i++) { upto(&a, 30.0f); OK(tn_heard(&a, KL_VOICE)->cut == c0 && cut_is(&a) == c0, "a voice: %d, called %d", c0, cut_is(&a)); upto(&a, 60.0f); OK(tn_heard(&a, KL_VOICE)->cut == far && cut_is(&a) == far && lfo_is(&a) == 3, "another kind: %d, called %d", far, cut_is(&a)); } }
      if (c1 >= 0) { hd_wipe(&a, -1, 0, 0); hd_set_to(&a, HS_REC, 1); upto(&a, 8.0f); tn_do(&a, O_CUT, c0, 0); upto(&a, 40.0f); tn_do(&a, O_CUT, c1, 0); hd_set_to(&a, HS_REC, 0); for (x = 0, k = -1, i = 0; i < K_PROPS; i++) if (near(K_CUT[c0].v[i], K_CUT[c1].v[i]) > x) x = near(K_CUT[c0].v[i], K_CUT[c1].v[i]), k = i; upto(&a, 24.0f); i = tn_heard(&a, KL_VOICE)->v[k]; OK(i != K_CUT[c0].v[k] && i != K_CUT[c1].v[k], "one kind, all the way, halfway: %d of %d..%d", i, K_CUT[c0].v[k], K_CUT[c1].v[k]); }
      /* the loops wait: the sound is as it was; and a row rides on top of a preset */
      hd_set_to(&a, HS_WAIT, 1); bars(&a, 1); OK(!memcmp(tn_heard(&a, KL_VOICE), &a.hand.s[KL_VOICE], sizeof was), "they wait, and it still wears one"); hd_set_to(&a, HS_WAIT, 0); bars(&a, 1);
      hd_wipe(&a, -1, 0, 0); hd_set_to(&a, HS_SLIDE, SL_CUT); hd_set_to(&a, HS_REC, 1); upto(&a, 2.0f); tn_do(&a, O_ENV, 5, 0); upto(&a, 20.0f); hd_touch(&a, 1, KL_VOICE, F_FADE); for (i = 0; i < 8; i++) { hd_move(&a, 1, 300.0f + 90.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1); hd_set_to(&a, HS_REC, 0); OK(layers(&a, 0) == 1 && signs(&a, 0) == 1, "a row on a preset: %d, %d", layers(&a, 0), signs(&a, 0));
      upto(&a, 10.0f); hd_heard(&a, KL_VOICE, &t); i = t.env.fade; upto(&a, 34.0f); hd_heard(&a, KL_VOICE, &t); OK(t.env.fade != i, "the row does nothing on it: %d", i); }
    a.hands.undo = 0;
    /* no room for another: it says so */
    start(&a, ma, 0); hd_bars(&a, 16); hd_set_to(&a, HS_REC, 1); for (i = 0; i < 6 * HD_SIGNS / 5 && !a.hands.full; i++) { tn_do(&a, O_PICK, i % 6, 0); tn_do(&a, O_ENV, i % 5, 0); tn_do(&a, O_LFO, i % 5, 0); on(&a, 3 * six(&a)); } OK(a.hands.full && signs(&a, 0) == HD_SIGNS, "full of presets: %d", signs(&a, 0));

    /* full: it says so and stays whole */
    start(&a, ma, 0); for (k = 0; k < HD_LOOPS; k++) { hd_pick(&a, k); if (k) { to_bar(&a); on(&a, 256); } hd_bars(&a, 16); hd_set_to(&a, HS_REC, 1); for (i = 0; i < 12; i++) { hd_touch(&a, 1, i % 6, i < 6 ? F_LEVEL : F_TRIM); hd_move(&a, 1, 40.0f + (float)i); on(&a, six(&a)); hd_lift_off(&a, 1); } k == HD_LOOPS - 1 ? (void)0 : hd_set_to(&a, HS_REC, 0); }
    OK(a.hands.full, "full, and it doesn't say"); hd_set_to(&a, HS_REC, 0); bars(&a, 4);
    /* what it says is about the last thing a hand did: a new one that finds room (or needs none) is not refused */
    hd_touch(&a, 1, KL_LOW, F_LEVEL); OK(!a.hands.full, "a new touch, and it still says so"); hd_lift_off(&a, 1);
#ifdef TN_ROOMY
    /* hands caught with no loop free: kept, and into the one that makes way */
    start(&a, ma, 0); hd_shelve(&a, &shelf); for (k = 0; k < HD_LOOPS; k++) { hd_pick(&a, k); hd_here(&a, 1, 20.0f + (float)k); }
    hd_set_to(&a, HS_WAIT, 1); hd_touch(&a, 1, KL_VOICE, F_FADE); for (i = 0; i < 16; i++) { hd_move(&a, 1, 100.0f + 90.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1);
    OK(hd_grab(&a, 1) < 0 && hd_waits(&a) == HA_HANDS, "hands, and no loop free: %d", hd_waits(&a)); bars(&a, 20);
    OK(hd_aside_in(&a, 9) == 9 && hd_find_in(&a, 9, KL_VOICE, F_FADE), "they are in the loop that made way");
    OK(hd_grab(&a, 1) < 0 && !hd_waits(&a), "and not there to be caught again");
    hd_touch(&a, 1, KL_VOICE, F_FADE); hd_move(&a, 1, 900.0f); on(&a, 4 * six(&a)); hd_lift_off(&a, 1); OK(hd_grab(&a, 1) < 0 && hd_waits(&a) == HA_HANDS, "what came after them is"); hd_aside_off(&a);
    /* a loop is free, and not one line or one place for a preset: none of it goes in, and it is kept all the same */
    for (int g = 0; g < 2; g++) {
        start(&a, ma, 0); hd_shelve(&a, &shelf); hd_here(&a, 1, 20.0f); hd_pick(&a, 0); hd_set_to(&a, HS_WAIT, 1);
        if (g) tn_do(&a, O_ENV, 5, 0); else { hd_touch(&a, 1, KL_VOICE, F_FADE); for (i = 0; i < 8; i++) { hd_move(&a, 1, 100.0f + 90.0f * (float)i); on(&a, six(&a)); } hd_lift_off(&a, 1); }
        for (k = 0; k < HD_LAYERS; k++) if (!a.hands.s.layer[k].on) { a.hands.s.layer[k].on = 1; a.hands.s.layer[k].loop = 3; }
        for (k = 0; k < HD_SIGNS; k++) if (!a.hands.s.sign[k].on) a.hands.s.sign[k].on = 4;
        OK(hd_grab(&a, 1) < 0 && a.hands.full && hd_waits(&a) == HA_HANDS, "%s: no room for the first of it, and it is lost", g ? "a preset" : "a line"); hd_aside_off(&a);
        OK(hd_grab(&a, 1) < 0 && !hd_waits(&a), "nothing in the hands is not the same as no room");
    }
#endif

    /* a knob: a finger that comes with the first detent and goes by itself; the FM-1's step back */
    start(&a, ma, 0); a.hands.undo = &before; hd_bars(&a, 2); hd_set_to(&a, HS_REC, 1); bars(&a, 0.25f);
    { int p = a.p[1], up = p > 50 ? -1 : 1, v; for (i = 0; i < 20; i++) { hd_knob(&a, HD_BIG, 1, up); on(&a, six(&a) / 2); }
      OK(a.p[1] == p && near(a.dial[1], (float)(p + 20 * up)) < 1.0f && layers(&a, 0) == 1, "a knob: the dial %d, %d; heard %f; %d lines", p, a.p[1], a.dial[1], layers(&a, 0));
      for (i = j = 0; i < HD_HANDS; i++) j += a.hands.hand[i].on != 0;
      on(&a, 30000); for (i = k = 0; i < HD_HANDS; i++) k += a.hands.hand[i].on != 0; OK(j == 1 && k == 0, "%d fingers while it turned, %d after", j, k);
      hd_set_to(&a, HS_REC, 0); bars(&a, 2.0f);
      hd_ask(&a, HO_BACK, 1); OK(layers(&a, 0) == 0 && a.hands.marked == 2, "back: %d lines, %d", layers(&a, 0), a.hands.marked); bars(&a, 0.5f); OK(near(a.dial[1], (float)p) < 12.0f, "back, and it is heard: %f, %d", a.dial[1], p);
      hd_ask(&a, HO_BACK, -1); OK(layers(&a, 0) == 1 && a.hands.marked == 1, "put back: %d lines", layers(&a, 0));
      hd_ask(&a, HO_WIPE, -1); OK(layers(&a, 0) == 0, "emptied"); hd_ask(&a, HO_BACK, 1); OK(layers(&a, 0) == 1, "and back");
      for (v = 0; !a.hands.s.layer[v].on; v++) { } hd_ask(&a, HO_REST, v); OK(a.hands.s.layer[v].rest, "it rests"); hd_ask(&a, HO_REST, v); hd_ask(&a, HO_LIFT, v); OK(a.hands.answer == 1 && layers(&a, 0) == 0 && layers(&a, 1) == 1, "lifted: %d", a.hands.answer);
      /* a level that is not of the sound in hand, no loop on it: that one's, and the diary has it */
      tn_do(&a, O_PICK, KL_VOICE, 0); i = a.hand.s[KL_VOICE].level; v = a.hand.s[KL_LOW].level; hd_knob(&a, KL_LOW, F_LEVEL, -9); OK(a.hand.s[KL_VOICE].level == i && a.hand.s[KL_LOW].level == v - 9, "a level: %d %d, %d %d", i, a.hand.s[KL_VOICE].level, v, a.hand.s[KL_LOW].level);
      bars(&a, 0.5f); hd_ask(&a, HO_GRAB, 2); OK(a.hands.answer >= 0 && a.hand.s[KL_LOW].level == v, "caught: %d, %d %d", a.hands.answer, v, a.hand.s[KL_LOW].level); }
    /* more knobs than fingers: none is lost, the stillest goes */
    start(&a, ma, 0); hd_set_to(&a, HS_REC, 1); for (i = 0; i < 9; i++) { hd_knob(&a, i % 6, i < 6 ? F_LEVEL : F_TRIM, -3); on(&a, 1000); } OK(layers(&a, 0) == 9, "nine knobs: %d lines", layers(&a, 0));
    /* a nudge: AMOUNT, CHANCE, holes; and the dots home, or put for the whole loop */
#define LONE(c, m, B) start(c, m, 0); hd_bars(c, B); hd_here(c, 0, (c)->p[0] > 50 ? (float)(c)->p[0] - 40.0f : (float)(c)->p[0] + 40.0f); to_bar(c)
    { float full, half; int p, y;
      LONE(&a, ma, 4); a.hands.undo = &before; p = a.p[0]; bars(&a, 1.5f); full = a.dial[0] - (float)p;
      OK(near(full, 0.0f) > 39.0f && near(full, 0.0f) < 41.0f, "hd_here: %f from %d", a.dial[0], p); OK(a.p[0] == p && a.hand.big[0] == p, "the dial itself, or the take, was turned");
      { float least = 1000, most = 0; for (i = 0; i < 64; i++) { float v = near(a.dial[0], (float)p); least = v < least ? v : least; most = v > most ? v : most; on(&a, six(&a)); } OK(most - least < 0.5f, "not still for the whole loop: %f..%f", least, most); }
      hd_set_to(&a, HS_PULL, 30); bars(&a, 1.0f); half = a.dial[0] - (float)p; OK(near(half, 0.3f * full) < 1.0f, "30%% of %f is %f", full, half);
      hd_set_to(&a, HS_PULL, 0); bars(&a, 1.0f); OK(near(a.dial[0], (float)p) < 0.01f, "none of it: %f, %d", a.dial[0], p);
      hd_set_to(&a, HS_PULL, 100); hd_ask(&a, HO_HOLE, 4); hd_ask(&a, HO_HOLE, 5); OK(hd_holes(&a, 4) == 1 && hd_holes(&a, 5) == 1 && !hd_holes(&a, 3) && !hd_holes(&a, 6), "the holes are not where they were put"); to_bar(&a);
      while (a.hands.play[0].at > 1.0f) on(&a, 64);
      for (i = j = k = 0; i < 64; i++) { const int cell = (int)a.hands.play[0].at / 8; const float v = near(a.dial[0], (float)p); if ((int)a.hands.play[0].at % 8 > 4 && (int)a.hands.play[0].at % 8 < 7) { if (cell == 4 || cell == 5) j += v > 4.0f; else k += v < 36.0f; } on(&a, six(&a)); }
      OK(!j && !k, "a skipped step: %d times the loop was in it, %d times it was not in the others", j, k);
      hd_ask(&a, HO_HOLE, 4); OK(!hd_holes(&a, 4) && hd_holes(&a, 5) == 1, "a hole again: closed"); hd_ask(&a, HO_BACK, 1); OK(hd_holes(&a, 4) == 1, "undo brings a hole back");
      y = hd_layer_of(&a, HD_BIG, 0); OK(y >= 0, "no layer"); hd_ask(&a, HO_HOME, 0); bars(&a, 2.0f); OK(hd_layer_of(&a, HD_BIG, 0) < 0 && near(a.dial[0], (float)a.hand.big[0]) < 1.0f, "home: %f, %d", a.dial[0], a.hand.big[0]);
      hd_ask(&a, HO_BACK, 1); bars(&a, 1.0f); OK(hd_layer_of(&a, HD_BIG, 0) >= 0, "undo: the loop's part back"); }
    for (k = 0; k < 3; k++) { int in = 0, all = 0, mixed = 0, p;   /* the dice: how often, and one throw a beat, a bar, a round */
      LONE(&a, ma, 2); LONE(&b, mb, 2); p = a.p[0]; hd_set_to(&a, HS_CHANCE, 40); hd_set_to(&a, HS_ROLL, k); hd_set_to(&b, HS_CHANCE, 40); hd_set_to(&b, HS_ROLL, k); to_bar(&a); to_bar(&b);
      { uint32_t n = (uint32_t)(six(&a) * 16u * 8u); static float one[2], two[2 * 997]; uint32_t u; j = 0; (void)one;
        for (u = 0; u < n; ) { uint32_t w = n - u > 997 ? 997 : n - u, z; static float o1[2 * 997]; for (z = 0; z < w; z += 31) sk_render(&a, o1 + 2 * z, w - z < 31 ? w - z : 31); sk_render(&b, two, w); j += memcmp(o1, two, 8 * w) != 0; u += w; }
        OK(!j, "roll %d: another block size, other sound (%d)", k, j); }
      to_bar(&a);
      { const int len = k == HR_BAR ? 16 : k == HR_BEAT ? 4 : 32; int here = 0; while (a.hands.play[0].at > 1.0f) on(&a, 64);
        for (i = 0; i < 16 * 240; i++) { if (i % len >= len - 1 || (i % 4 > 1 && i % len >= len / 2)) { const int is = near(a.dial[0], (float)p) > 20.0f; if (i % len == len - 1) { all++; in += is; mixed += is != here; } here = is; } on(&a, six(&a)); if (i % 16 == 15) while ((a.b.step - 1u) % 16u) on(&a, 64); } }
      OK(in > all * 25 / 100 && in < all * 55 / 100, "roll %d: %d of %d at 40%%", k, in, all); OK(!mixed, "roll %d: changed %d times inside a throw", k, mixed); }
    { int was, p; LONE(&a, ma, 4); p = a.p[0]; hd_set_to(&a, HS_CHANCE, 50); hd_set_to(&a, HS_ROLL, HR_BEAT); to_bar(&a); bars(&a, 9.0f); hd_ask(&a, HO_KEEP, 0);   /* KEEP: this luck is written */
      OK(!a.hands.s.nudge[0].miss, "it still throws dice"); for (i = was = 0; i < 16; i++) was += hd_holes(&a, i) == 1; OK(was > 1 && was < 15, "%d holes of 16 at 50%%", was); (void)p; }
    { LONE(&a, ma, 1); hd_ask(&a, HO_HOLE, 2); hd_bars(&a, 2); for (i = k = 0; i < 32; i++) k += a.hands.s.nudge[0].hole[i >> 4] >> (i & 15) & 1; OK(k == 2 && a.hands.s.nudge[0].hole[0] == a.hands.s.nudge[0].hole[1], "twice as long: %d holes", k); }
    { int was; LONE(&a, ma, 4); hd_pick(&a, 1); hd_bars(&a, 4); for (i = 0; i < HD_PAGES; i++) if (!a.hands.used[i]) a.hands.used[i] = 1;   /* no room: nothing is touched */
      was = hd_here(&a, 0, 50.0f); OK(was == -1 && hd_layer_of(&a, HD_BIG, 0) < 0, "a whole loop with no room: %d", was);
      for (i = k = 0; i < HD_LAYERS; i++) k += a.hands.s.layer[i].on && a.hands.s.layer[i].rest; OK(!k, "and it rested %d others", k); }
    { sk_core *z[2] = { &a, &b }; int q, n = 0, moved = 0, c1 = -1, c2 = -1, c3 = -1; tn_sound was;   /* a loop turned down to nothing over one that glides: as if it weren't there */
      for (i = 0; i < K_CUTS && c2 < 0; i++) for (k = i + 1; k < K_CUTS && c2 < 0; k++) if (K_CUT[i].lane == KL_VOICE && K_CUT[k].lane == KL_VOICE && K_CUT[i].voice == K_CUT[k].voice) c1 = i, c2 = k;
      for (i = 0; i < K_CUTS; i++) if (K_CUT[i].lane == KL_VOICE && i != c1 && i != c2) c3 = i;
      start(&a, ma, 0); start(&b, mb, 0);
      for (q = 0; q < 2; q++) { sk_core *c = z[q];
        for (k = 0; k < 2; k++) { hd_pick(c, k); hd_bars(c, 2); hd_set_to(c, HS_KIND, HL_UNDER); hd_set_to(c, HS_SLIDE, k ? SL_CUT : SL_ALL); hd_set_to(c, HS_REC, 1); to_bar(c); c->picked = KL_VOICE; tn_do(c, O_CUT, k ? c3 : c1, 0); bars(c, 0.5f); if (!k) tn_do(c, O_CUT, c2, 0); bars(c, 0.25f); hd_set_to(c, HS_REC, 0); }
        if (q) hd_wipe(c, -1, 0, 0); else hd_set_to(c, HS_PULL, 0);
        to_bar(c); bars(c, 2.0f); }
      tn_copy(&was, tn_heard(&b, KL_VOICE), sizeof was);
      for (i = 0; i < 64; i++) { n += memcmp(tn_heard(&a, KL_VOICE), tn_heard(&b, KL_VOICE), sizeof was) != 0; moved += memcmp(&was, tn_heard(&b, KL_VOICE), sizeof was) != 0; on(&a, six(&a)); on(&b, six(&b)); }
      OK(!n && moved > 8, "a loop at nothing over a gliding one: other in %d of 64 (it glides in %d)", n, moved); }
    { start(&a, ma, 0); hd_bars(&a, 2); hd_set_to(&a, HS_REC, 1); hd_key(&a, 0, 1); bars(&a, 0.5f); hd_key(&a, 0, 0); on(&a, 1024); hd_set_to(&a, HS_REC, 0); to_bar(&a);   /* a key is down or it is not */
      for (i = k = 0; i < 64; i++) { k += (int)(TN_HELD(&a) >> 0 & 1); on(&a, six(&a)); } OK(k > 8, "the press goes round: %d", k); hd_set_to(&a, HS_PULL, 40); to_bar(&a); for (i = k = 0; i < 64; i++) { k += (int)(TN_HELD(&a) >> 0 & 1); on(&a, six(&a)); } OK(!k, "a press at 40%%: %d", k); }

    /* a new loop: REC (2) has it begin at its start, on the next bar, and what is in it already goes on as it is */
    { int l, y; const int kinds[3] = { HL_NEXT, HL_UNDER, HL_ONCE };
      for (k = 0; k < 3; k++) {
        start(&a, ma, 0); a.hands.undo = &before; if (k) { hd_pick(&a, 1); hd_set_to(&a, HS_KIND, kinds[k]); } l = a.hands.s.cur; hd_bars(&a, 2); to_bar(&a); bars(&a, 0.4f);
        OK(hd_parked(&a) && !hd_wait(&a), "%d: empty, it stands", k); hd_set_to(&a, HS_REC, 2); OK(hd_wait(&a) == 3, "%d: beats to go: %d", k, hd_wait(&a));
        hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 90.0f); on(&a, 4096); OK(near(a.dial[0], 90.0f) < 12.0f && !layers(&a, l), "%d: heard, not written yet: %f, %d rows", k, a.dial[0], layers(&a, l));
        OK(a.hands.play[l].at == 0.0f, "%d: it stands at %f", k, a.hands.play[l].at); to_bar(&a); on(&a, 1024);
        OK(!hd_wait(&a) && !hd_parked(&a) && kat(&a, l) < 2.0f && a.hands.play[l].at < 2.0f, "%d: the bar, and it begins: %f", k, kat(&a, l)); bars(&a, 0.5f); hd_lift_off(&a, 1); on(&a, 512);
        for (y = 0; y < HD_LAYERS && !(a.hands.s.layer[y].on && a.hands.s.layer[y].loop == l); y++) { }
        OK(y < HD_LAYERS && hd_line_at(&a, y, 0) > 0.05f && near(hd_line_at(&a, y, 0), hd_line_at(&a, y, 10)) < 0.02f, "%d: from the first point on", k);
        hd_set_to(&a, HS_REC, 0); if (k == 2) continue; upto(&a, 20.0f); i = (int)a.hands.play[l].begun; hd_set_to(&a, HS_REC, 2); OK(!hd_wait(&a) && (int)a.hands.play[l].begun == i, "%d: there is something in it: it goes on", k);
        /* emptied under REC, in each way: a new one again */
        for (j = 0; j < 3; j++) {
          upto(&a, 12.0f); if (j == 0) hd_ask(&a, HO_WIPE, -1); if (j == 1) { hd_touch(&a, 1, HD_BIG, 1); hd_move(&a, 1, 80.0f); bars(&a, 0.2f); hd_lift_off(&a, 1); hd_ask(&a, HO_BACK, 1); } if (j == 2) hd_wipe(&a, y, 0, 1000000);
          on(&a, 256); OK(!layers(&a, l) && hd_wait(&a), "%d, %d: emptied, it waits: %d rows", k, j, layers(&a, l)); to_bar(&a); on(&a, 1024); OK(!hd_wait(&a) && kat(&a, l) < 2.0f, "%d, %d: and begins", k, j);
          if (j == 2) break; hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 80.0f); bars(&a, 0.3f); hd_lift_off(&a, 1); for (y = 0; y < HD_LAYERS && !(a.hands.s.layer[y].on && a.hands.s.layer[y].loop == l); y++) { }
          if (j == 0) { hd_ask(&a, HO_WIPE, -1); on(&a, 256); to_bar(&a); on(&a, 1024); } }
      }
      /* a preset while it waits is there from its start; REC off again, and it stands; the band stopped: with its first beat; just on the one: at once */
      start(&a, ma, 0); tn_do(&a, O_PICK, KL_VOICE, 0); bars(&a, 0.5f); hd_set_to(&a, HS_REC, 2); tn_do(&a, O_ENV, 5, 0); on(&a, 256); for (i = 0; i < HD_SIGNS && !a.hands.s.sign[i].on; i++) { }
      OK(i < HD_SIGNS && a.hands.s.sign[i].at == 0 && hd_wait(&a), "a preset, and it waits on"); to_bar(&a); on(&a, 1024); OK(!hd_wait(&a) && kat(&a, 0) < 2.0f && signs(&a, 0) == 1, "and begins with it");
      start(&a, ma, 0); bars(&a, 0.5f); hd_set_to(&a, HS_REC, 2); hd_set_to(&a, HS_REC, 0); to_bar(&a); on(&a, 1024); OK(hd_parked(&a) && !hd_wait(&a), "REC off: it stands");
      tn_do(&a, O_STOP, 0, 1); hd_set_to(&a, HS_REC, 2); OK(hd_wait(&a) == 5, "stopped: %d", hd_wait(&a)); on(&a, 40000); OK(hd_wait(&a) == 5, "stopped, still: %d", hd_wait(&a)); tn_do(&a, O_STOP, 0, 0); on(&a, 1024); OK(!hd_wait(&a) && kat(&a, 0) < 2.0f, "with the first beat: %d, %f", hd_wait(&a), kat(&a, 0));
      start(&a, ma, 0); on(&a, 512); hd_set_to(&a, HS_REC, 2); OK(!hd_wait(&a) && kat(&a, 0) < 2.0f, "on the one: %d", hd_wait(&a));
      /* a key that is held over the bar; and the loop before goes round until this one begins */
      hd_key(&a, 0, 1); bars(&a, 0.3f); hd_key(&a, 0, 0); on(&a, 512); hd_pick(&a, 1); OK(a.hands.s.main == 0 && hd_wait(&a), "another empty one, REC on: %d plays", a.hands.s.main); hd_key(&a, 3, 1); to_bar(&a); on(&a, 1024); OK(a.hands.s.main == 1 && !hd_wait(&a), "its turn: %d", a.hands.s.main);
      bars(&a, 0.25f); hd_key(&a, 3, 0); on(&a, 512); for (i = 0; i < HD_TAPS && !(a.hands.s.tap[i].layer && a.hands.s.layer[a.hands.s.tap[i].layer - 1].loop == 1); i++) { } OK(i < HD_TAPS && a.hands.s.tap[i].a == 0 && a.hands.s.tap[i].n > 6, "the key: from its start"); }
    /* cleared and undone before the bar: it goes on where it would have been. The hands caught while a new one waits: that one is there at once */
    { start(&a, ma, 0); a.hands.undo = &before; hd_bars(&a, 2); hd_set_to(&a, HS_REC, 2); to_bar(&a); hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 80.0f); bars(&a, 0.3f); hd_lift_off(&a, 1); upto(&a, 12.0f); i = (int)a.hands.play[0].begun;
      hd_ask(&a, HO_WIPE, -1); on(&a, 512); OK(hd_wait(&a), "cleared: it waits"); hd_ask(&a, HO_BACK, 1); on(&a, 512); OK(layers(&a, 0) && !hd_wait(&a) && (int)a.hands.play[0].begun == i && kat(&a, 0) > 10.0f, "undone: it goes on, at %f", kat(&a, 0));
      start(&a, ma, 0); to_bar(&a); bars(&a, 0.2f); hd_touch(&a, 1, HD_BIG, 0); hd_move(&a, 1, 80.0f); bars(&a, 0.2f); hd_lift_off(&a, 1); on(&a, 512); hd_set_to(&a, HS_REC, 2); OK(hd_wait(&a), "a new one waits"); k = hd_grab(&a, 1); on(&a, 512); OK(k >= 0 && !hd_wait(&a) && layers(&a, k) && a.hands.play[k].at > 0.0f, "caught: it is there, at %f", k < 0 ? -1.0f : a.hands.play[k].at); }
mix:
    if (part != 1)
    /* the same whatever the block size, with hands on it, for a while; and all of it at once for ten minutes */
    { uint32_t r = 7, n; float x[2 * 128], y[2 * 128]; int same = 1; start(&a, ma, 0); start(&b, mb, 0);
      for (k = 0; k < 2; k++) { sk_core *c = k ? &b : &a; tn_do(c, O_STAY, 0, 0); hd_bars(c, 3); hd_set_to(c, HS_REC, 1); hd_set_to(c, HS_MUTATE, 70); }
      for (n = 0; n < 24000; n++) { int e; r = r * 1664525u + 1013904223u; e = (int)(r >> 24);
          for (k = 0; k < 2; k++) { sk_core *c = k ? &b : &a; if (e == 1) hd_touch(c, 1, (int)(r >> 16 & 7) % 7, (int)(r >> 8 & 3)); if (e == 2) hd_lift_off(c, 1); if (e > 2 && e < 40) hd_move(c, 1, (float)(r >> 8 & 127)); if (e == 41) hd_key(c, (int)(r >> 8 & 7), 1); if (e > 41 && e < 60) hd_key(c, (int)(r >> 8 & 7), 0); if (e == 60) hd_keep(c); if (e == 61 && (r >> 8 & 7) == 0) hd_wipe(c, -1, 0, 0); if (e == 62) hd_set_to(c, HS_REC, (int)(r >> 9 & 1)); if (e == 63) hd_set_to(c, HS_SPEED, (int)(r >> 9 & 3)); if (e == 64) hd_grab(c, 1 + (int)(r >> 9 & 7)); if (e == 65) hd_pick(c, (int)(r >> 9 & 7)); if (e == 66) hd_copy(c); if (e == 67) hd_bars(c, 1 + (int)(r >> 9 & 15)); if (e == 71) hd_set_to(c, HS_KIND, (int)(r >> 9 & 3) % 3); if (e == 72) hd_lift(c, (int)(r >> 9 & 7)); if (e == 73) hd_last(c); if (e == 74) hd_fire(c, (int)(r >> 9 & 7)); if (e == 75) hd_set_to(c, HS_OFTEN, (int)(r >> 9 & 3)); if (e == 76) hd_set_to(c, HS_ERASE, (int)(r >> 9 & 7) == 0); if (e == 77) hd_tap_add(c, (int)(r >> 9 & 15), (int)(r >> 13 & 63), (int)(r >> 13 & 63) + 5, 1); if (e == 68) hd_set_to(c, HS_CHAIN, (int)(r >> 9 & 3) % 3); if (e == 69) hd_edit(c, (int)(r >> 9 & 15), (int)(r >> 14 & 3), (int)(r >> 16 & 127) - 40); if (e == 70 && (r >> 8 & 3) == 0) tn_do(c, O_TAKE, (int)(r >> 12 & 31), 0); }
          sk_render(&a, x, 128); sk_render(&b, y, 1); sk_render(&b, y + 2, 63); sk_render(&b, y + 128, 64); same &= !memcmp(x, y, sizeof x); for (i = 0; i < 256; i++) { float q = x[i] < 0 ? -x[i] : x[i]; if (!(q < 4.0f)) { printf("a sample of %f\n", q); return 1; } if (q > loudest) loudest = q; }
          if (!(n & 255)) { int used = 0; for (i = 0; i < HD_LAYERS; i++) for (j = 0; j < HD_BARS; j++) used += a.hands.s.layer[i].on && a.hands.s.layer[i].page[j]; if (used != pages(&a)) { OK(0, "%d bars in use, %d taken", used, pages(&a)); break; } } }
      OK(same, "it is not the same in other blocks"); }
    printf("%d checks, %d failed; the loudest sample %.3f\n", checks, bad, loudest);
    return bad != 0;
}
