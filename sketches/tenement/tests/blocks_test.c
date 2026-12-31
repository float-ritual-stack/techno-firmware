/* SPDX-License-Identifier: MPL-2.0 */
/* The presets in a loop as blocks (blocks.h), without ears.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/blocks_test.c sketches/tenement/core.c -lm -o build/blocks_test && build/blocks_test */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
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
static sk_core b;
static float mb[SK_MEM_FLOATS];
static float db_of(sk_core *c, uint32_t n) { double s = 0; uint32_t i, k = n; while (k) { sk_render(c, out, 128); for (i = 0; i < 256; i++) s += (double)out[i] * out[i]; k -= k > 128 ? 128 : k; } return 10.0f * log10f((float)(s / (2.0 * n)) + 1e-12f); }
static float apart(uint32_t n) { static float o[256]; double d = 0, s = 0; uint32_t i, k; for (k = 0; k < n; k += 128) { sk_render(&a, out, 128); sk_render(&b, o, 128); for (i = 0; i < 256; i++) { d += (double)(out[i] - o[i]) * (out[i] - o[i]); s += (double)o[i] * o[i]; } } return 10.0f * log10f((float)(d / (s + 1e-12)) + 1e-12f); }
static int hd_owned_is(const sk_core *c, int l) { int i, is = 0; for (i = 0; i < HD_SIGNS; i++) if (c->hands.s.sign[i].on == c->hands.s.cur + 1 && c->hands.s.sign[i].lane == l && c->hands.s.sign[i].part == SG_MIX) is |= c->hands.s.sign[i].spare; return is; }
static int of(const sk_core *c, int l, int part) { int i, n = 0; for (i = 0; i < HD_SIGNS; i++) n += c->hands.s.sign[i].on == c->hands.s.cur + 1 && c->hands.s.sign[i].lane == l && c->hands.s.sign[i].part == part; return n; }
/* two that play the same: in one a preset is opened */
static void opened(void)
{
    int L = KL_N;
    sk_core *const two[2] = { &a, &b };
    int j, i, l, one = -1, x, y;
    for (j = 0; j < 2; j++) {
        sk_core *c = two[j];
        sk_init(c, 3u, j ? mb : ma);
        tn_do(c, O_TAKE, 0, 0); db_of(c, 9 * 44100);
        x = hd_catch(c, 2); hd_pick(c, x); hd_set_to(c, HS_PIN, 1); db_of(c, 44100);
    }
    OK(x >= 0 && apart(44100) < -100.0f, "the two aren't the same to begin with");
    for (l = KL_DUST; l < KL_N && L == KL_N; l++) if (of(&a, l, SG_VOICE)) L = l;
    for (i = 0; i < HD_SIGNS && one < 0; i++) if (a.hands.s.sign[i].on == x + 1 && a.hands.s.sign[i].lane == L && a.hands.s.sign[i].part == SG_VOICE) one = i;
    OK(one >= 0, "nothing small in it"); if (one < 0) return;
    hd_block_hear(&a, one);
    { const float how = apart(88200); OK(how > -12.0f, "opened, it is as good as the same: %f dB", how); }
    for (l = 0; l < KL_N; l++) {
        OK(l == L ? a.b.lane[l].ear >= 1.0f : a.b.lane[l].ear < 0.4f, "sound %d: %f", l, a.b.lane[l].ear);
        OK(a.mix[l] == b.mix[l] && a.loud[l] == b.loud[l] && a.b.lane[l].level == b.b.lane[l].level, "the mix was moved: %d", l);
    }
    OK(a.alone == b.alone && a.mute == b.mute, "a solo or a mute was");
    /* a catch meanwhile is the one there would have been */
    x = hd_catch(&a, 2); y = hd_catch(&b, 2);
    OK(x >= 0 && x == y && !memcmp(&a.hands.s, &b.hands.s, sizeof a.hands.s), "and it was caught");
    /* a hand has the sound off, or alone: that goes first */
    hd_pick(&a, a.hands.s.sign[one].on - 1); hd_pick(&b, a.hands.s.cur); hd_set_to(&a, HS_PIN, 1);
    a.mute = b.mute = 1u << L; OK(hd_ear(&a, L) == 1.0f && hd_ear(&a, 0) == 1.0f, "off, the others went"); a.mute = b.mute = 0;
    /* the view shut, whatever the page forgot; and closed */
    hd_set_to(&a, HS_PIN, 0); OK(hd_ear(&a, 0) == 1.0f, "the loop isn't looked at"); hd_set_to(&a, HS_PIN, 1); OK(hd_ear(&a, 0) < 1.0f, "looked at again");
    hd_block_hear(&a, -1); db_of(&a, 12 * 44100); db_of(&b, 12 * 44100);
    for (l = 0; l < KL_N; l++) OK(a.b.lane[l].ear == 1.0f, "sound %d stayed at %f", l, a.b.lane[l].ear);
    { const float how = apart(4 * 44100); OK(how < -60.0f, "closed, it is another mix: %f dB", how); }
}
/* a preset pressed over a catch */
static void pressed(int old)
{
    int L;
    static hd_set was;
    int k, p, l, e[KL_N][SG_N], at_, cut;
    sk_init(&a, 3u, ma);
    if (old) hd_set_to(&a, HS_BURIED, 1);
    tn_do(&a, O_TAKE, 0, 0); on(9 * 44100);
    k = hd_catch(&a, 2); hd_pick(&a, k);
    for (L = KL_DUST; L < KL_N - 1 && !of(&a, L, SG_VOICE); L++) { }
    tn_do(&a, O_PICK, L, 0); on(44100);
    was = a.hands.s;
    for (l = 0; l < KL_N; l++) for (p = 0; p < SG_N; p++) e[l][p] = of(&a, l, p);
    OK(e[L][SG_VOICE] > 0, "nothing small caught");
    { uint8_t all[TN_MANY]; const int n = tn_presets(&a, K_CUT[tn_heard(&a, L)->cut].voice, all); cut = all[0] == tn_heard(&a, L)->cut ? all[1] : all[0]; OK(n > 1, "%d", n); }
    hd_set_to(&a, HS_REC, 1); upto(20.0f); tn_do(&a, O_CUT, cut, 0); on(64);
    if (old) { OK(of(&a, L, SG_VOICE) == e[L][SG_VOICE] + 1, "the old way: %d, was %d", of(&a, L, SG_VOICE), e[L][SG_VOICE]); return; }
    OK(of(&a, L, SG_VOICE) == 1, "%d of them", of(&a, L, SG_VOICE));
    for (l = 0; l < KL_N; l++) for (p = 0; p < SG_N; p++) if (l != L || p != SG_VOICE) OK(of(&a, l, p) == e[l][p], "sound %d part %d: %d, was %d", l, p, of(&a, l, p), e[l][p]);
    for (at_ = 0; at_ < 40; at_++) { on(6000); if (tn_heard(&a, L)->cut != cut) break; }
    OK(at_ == 40, "the caught one came back after %d", at_);
    /* the next is one among them, and so is one of another part the first */
    upto(44.0f); { uint8_t all[TN_MANY]; const int n = tn_presets(&a, K_CUT[cut].voice, all); tn_do(&a, O_CUT, all[n - 1] == cut ? all[n - 2] : all[n - 1], 0); } on(64);
    OK(of(&a, L, SG_VOICE) == 2, "a second: %d", of(&a, L, SG_VOICE));
    tn_do(&a, O_ENV, 2, 0); on(64); OK(of(&a, L, SG_ENV) == 1 && of(&a, L, SG_LFO) == e[L][SG_LFO], "an envelope");
    /* what Undo puts back is all of it (the page keeps the bytes) */
    a.hands.s = was; hd_back(&a, 0); on(64); OK(of(&a, L, SG_VOICE) == e[L][SG_VOICE] && hd_owned_is(&a, L) == 0, "undone, it isn't as it was caught");
    /* a caught one that a hand has cut in two is a hand's: a preset pressed goes in beside it */
    for (p = 0; p < HD_SIGNS && !(a.hands.s.sign[p].on == k + 1 && a.hands.s.sign[p].lane == L && a.hands.s.sign[p].part == SG_VOICE); p++) { }
    hd_block_split(&a, p); l = of(&a, L, SG_VOICE); upto(24.0f); tn_do(&a, O_CUT, cut, 0); on(64); OK(of(&a, L, SG_VOICE) >= l, "it took a hand's: %d, was %d", of(&a, L, SG_VOICE), l);
}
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
    opened(); pressed(0); pressed(1);
    printf("%d checks, %d failed\n", checks, bad);
    return bad != 0;
}
