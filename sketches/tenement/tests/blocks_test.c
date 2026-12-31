/* SPDX-License-Identifier: MPL-2.0 */
/* The presets in a loop as blocks (blocks.h), without ears.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/blocks_test.c sketches/tenement/core.c -lm -o build/blocks_test && build/blocks_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
static sk_core a;
static float ma[SK_MEM_FLOATS], out[256];
static int bad, checks;
#define OK(x, ...) do { checks++; if (!(x)) { bad++; printf("FAILED %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void on(uint32_t n) { uint32_t i, k; while (n) { k = n > 128 ? 128 : n; sk_render(&a, out, k); for (i = 0; i < 2 * k; i++) if (!(out[i] - out[i] == 0.0f)) { bad++; printf("not a number\n"); return; } n -= k; } }
static void upto(float at) { while (a.hands.play[a.hands.s.cur].at >= at) on(64); while (a.hands.play[a.hands.s.cur].at < at) on(64); }
static int nth(int l, int part, int k)   /* the k-th block of a ring by where it begins */
{
    int i, j, at = -1, best = -1;
    for (j = 0; j <= k; j++) {
        best = -1;
        for (i = 0; i < HD_SIGNS; i++) { const hd_sign *q = &a.hands.s.sign[i]; if (q->on && q->lane == l && q->part == part && q->at > at && (best < 0 || q->at < a.hands.s.sign[best].at)) best = i; }
        if (best < 0) return -1;
        at = a.hands.s.sign[best].at;
    }
    return best;
}
static int layers(void) { int i, n = 0; for (i = 0; i < HD_LAYERS; i++) n += a.hands.s.layer[i].on != 0; return n; }
static int at(int i) { return a.hands.s.sign[i].at; }
static float gap(float x, float y) { return x > y ? x - y : y - x; }
static int whole(int l, int part)        /* the ring fills the loop once */
{
    int k, i, n = 0;
    for (k = 0; (i = nth(l, part, k)) >= 0; k++) n += hd_block(&a, i);
    return n == a.hands.s.loop[0].bars * HD_PT;
}

int main(void)
{
    enum { L = KL_DUST };
    int i, id[4];
    tn_sound t;
    sk_init(&a, 1u, ma);
    a.p[P_ROAM] = TN_HERE;
    tn_do(&a, O_TAKE, 0, 0); tn_do(&a, O_STAY, 1, 0); tn_do(&a, O_PICK, L, 0);
    on(22050);
    hd_bars(&a, 2);
    hd_set_to(&a, HS_REC, 1);
    { static const int WHICH[4] = { 1, 2, 3, 4 }; for (i = 0; i < 4; i++) { upto(2.0f + 16.0f * (float)i); tn_do(&a, O_LFO, WHICH[i], 0); on(64); } }
    hd_set_to(&a, HS_REC, 0);
    for (i = 0; i < 4; i++) { id[i] = nth(L, SG_LFO, i); OK(id[i] >= 0, "preset %d is not there", i); }
    if (bad) return 1;
    OK(whole(L, SG_LFO), "the blocks don't fill the loop");
    for (i = 0; i < 4; i++) OK(!hd_block_bent(&a, id[i]), "block %d is bent already", i);

    /* an edge: only the two on either side of it change, and neither goes to nothing */
    { const int was = at(id[1]), third = at(id[2]);
      hd_block_edge(&a, id[1], 6); OK(at(id[1]) == was + 6 && at(id[2]) == third, "%d %d", at(id[1]), at(id[2]));
      hd_block_edge(&a, id[1], 500); OK(at(id[1]) == third - 2, "past the next one: %d, %d", at(id[1]), third);
      hd_block_edge(&a, id[1], -500); OK(at(id[1]) == at(id[0]) + 2, "past the one before: %d", at(id[1]));
      hd_block_edge(&a, id[1], was - at(id[1])); OK(at(id[1]) == was, "and back: %d", at(id[1]));
      OK(whole(L, SG_LFO), "an edge left a hole"); }

    /* drawn on: a line there, nowhere else, and the preset it came from is as it was */
    { const int len = hd_block(&a, id[1]), before = layers(); const tn_lfo_preset was = TN_LFO[2]; float x;
      hd_block_draw(&a, id[1], F_DEPTH, 0, len - 1, 0.1f, 0.9f);
      OK(layers() == before + 1, "%d lines", layers());
      OK(gap(hd_block_at(&a, id[1], F_DEPTH, 0), 0.1f) < 0.02f && gap(hd_block_at(&a, id[1], F_DEPTH, len - 1), 0.9f) < 0.02f, "drawn: %f %f", hd_block_at(&a, id[1], F_DEPTH, 0), hd_block_at(&a, id[1], F_DEPTH, len - 1));
      OK(hd_block_bent(&a, id[1]) && !hd_block_bent(&a, id[0]) && !hd_block_bent(&a, id[2]), "bent: %d %d %d", hd_block_bent(&a, id[0]), hd_block_bent(&a, id[1]), hd_block_bent(&a, id[2]));
      OK(!memcmp(&was, &TN_LFO[2], sizeof was), "the preset itself was written");
      upto((float)(at(id[1]) + len - 2)); hd_heard(&a, L, &t); x = (float)tn_field(&t, F_DEPTH); OK(x > 75.0f, "and it is heard: %f", x);
      /* shoved to the end: its line and its length go with it */
      hd_block_order(&a, id[1], 3);
      OK(nth(L, SG_LFO, 3) == id[1] && nth(L, SG_LFO, 1) == id[2], "it did not move");
      OK(hd_block(&a, id[1]) == len && whole(L, SG_LFO), "%d points long, was %d", hd_block(&a, id[1]), len);
      OK(gap(hd_block_at(&a, id[1], F_DEPTH, len - 1), 0.9f) < 0.02f && !hd_block_bent(&a, id[2]) && !hd_block_bent(&a, id[3]), "its line stayed behind");
      hd_block_order(&a, id[1], 1); OK(nth(L, SG_LFO, 1) == id[1] && hd_block(&a, id[1]) == len, "and back");
      /* in two: each has its half of the line */
      { const int two = hd_block_split(&a, id[1]), n1 = hd_block(&a, id[1]);
        OK(two >= 0 && n1 + hd_block(&a, two) == len, "%d and %d of %d", n1, hd_block(&a, two), len);
        OK(gap(hd_block_at(&a, two, F_DEPTH, hd_block(&a, two) - 1), 0.9f) < 0.02f, "the line's end is not the second's");
        hd_block_plain(&a, two); OK(!hd_block_bent(&a, two) && hd_block_bent(&a, id[1]), "one back to its preset, the other not");
        hd_block_off(&a, two); OK(hd_block(&a, id[1]) == len && whole(L, SG_LFO), "deleted: the one before goes on"); }
      /* set all along: the line is over, it knows where it came from, and goes back there */
      hd_block_set(&a, id[1], F_DEPTH, 33); OK(!hd_block_lined(&a, id[1], F_DEPTH) && gap(hd_block_at(&a, id[1], F_DEPTH, 3), 0.33f) < 0.01f && hd_block_bent(&a, id[1]), "set: %f", hd_block_at(&a, id[1], F_DEPTH, 3));
      OK(layers() == before, "an empty line is still there");
      hd_block_set(&a, id[1], F_SHAPE, SH_STEPS);
      OK(hd_block_came(&a, id[1], &t) && t.lfo.rate == was.rate && t.lfo.depth == was.depth, "it forgot its preset");
      hd_block_plain(&a, id[1]); OK(!hd_block_bent(&a, id[1]) && a.hands.s.sign[id[1]].v[1] == was.depth, "back to its preset"); }

    /* another in its place; and longer loops keep what a block came from */
    hd_block_set(&a, id[0], F_DEPTH, 12);
    hd_bars(&a, 4); OK(hd_block_came(&a, id[0], &t) && t.lfo.depth == TN_LFO[1].depth, "a longer loop: it forgot its preset"); OK(whole(L, SG_LFO), "a longer loop has holes"); hd_bars(&a, 2);
    hd_block_swap(&a, id[0], 6); OK(!hd_block_bent(&a, id[0]) && a.hands.s.sign[id[0]].v[0] == TN_LFO[6].rate, "swapped");

    /* a voice of another kind: it is drawn on by its own dials */
    hd_set_to(&a, HS_REC, 1);
    upto(4.0f); tn_do(&a, O_CUT, a.hand.s[L].cut, 0); on(64);
    hd_set_to(&a, HS_REC, 0);
    { uint8_t all[TN_MANY]; const int v = nth(L, SG_VOICE, 0); int two, f, n;
      OK(v >= 0, "no voice in the loop"); if (v < 0) return 1;
      two = hd_block_split(&a, v);
      n = tn_presets(&a, KV_METAL, all); OK(n > 1, "%d", n);
      hd_block_swap(&a, two, all[1]);
      for (f = 0; f < 4; f++) { hd_block_draw(&a, two, f, 4, 12, 1.0f, 1.0f); OK(gap(hd_block_at(&a, two, f, 8), 1.0f) < 0.02f, "dial %d: %f", f, hd_block_at(&a, two, f, 8)); }
      OK(hd_block_bent(&a, two) && !hd_block_bent(&a, v), "%d %d", hd_block_bent(&a, two), hd_block_bent(&a, v));
      hd_block_plain(&a, two); OK(!hd_block_bent(&a, two), "still bent"); }

    /* a pattern's steps, and one alone: its line is the hands' */
    hd_set_to(&a, HS_REC, 1);
    upto(4.0f); tn_do(&a, O_PHRASE, a.hand.s[L].phrase, 0); on(64);
    hd_set_to(&a, HS_REC, 0);
    { const int p = nth(L, SG_PHRASE, 0); OK(p >= 0, "no pattern"); if (p < 0) return 1;
      hd_block_step(&a, p, 1); OK(hd_block_bent(&a, p), "a step changed nothing"); hd_block_step(&a, p, 1); OK(!hd_block_bent(&a, p), "and back it is bent");
      hd_block_set(&a, p, F_LOOP, 12); OK(a.hands.s.sign[p].v[2] == 12 && hd_block_bent(&a, p), "LENGTH"); hd_block_plain(&a, p); OK(!hd_block_bent(&a, p), "still bent"); 
      hd_block_edge(&a, p, 7); hd_block_order(&a, p, 1); OK(hd_block(&a, p) == 64, "alone: %d", hd_block(&a, p)); }

    /* what isn't one is left alone */
    hd_block_edge(&a, -1, 4); hd_block_draw(&a, HD_SIGNS, F_RATE, 0, 9, 0, 1); hd_block_set(&a, id[0], F_ATTACK, 9); hd_block_off(&a, 400);
    on(44100);
    printf("%d checks, %d failed\n", checks, bad);
    return bad != 0;
}
