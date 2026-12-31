/* SPDX-License-Identifier: MPL-2.0 */
/* What was heard, caught as a loop (catch.h), without ears: the loop's frames against the ones it was made of.
 *   cc -O2 -std=c99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/catch_test.c sketches/tenement/core.c -lm -o build/catch_test && build/catch_test */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N (HD_BARS * HD_PT)
static sk_core a, b;
static float ma[SK_MEM_FLOATS], mb[SK_MEM_FLOATS], out[2 * 4096];
static struct { tn_sound s[KL_N]; float big[4]; uint8_t in, held, kit, alone; uint32_t read; } was[N];
static int bad, checks, seed = 1;
static double sq; static long sn;        /* how loud */
static float env[4][512]; static int env_at;   /* and by 16ths */
#define OK(x, ...) do { checks++; if (!(x)) { bad++; printf("FAILED %d  ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void on(sk_core *c, uint32_t n) { uint32_t i; while (n) { uint32_t k = n > 32 ? 32 : n; sk_render(c, out, k); for (i = 0; i < 2 * k; i++) { if (!(out[i] - out[i] == 0.0f)) { printf("not a number\n"); exit(1); } sq += out[i] * out[i]; sn++; } n -= k; } }
static void step(sk_core *c) { uint32_t s = c->b.step; while (c->b.step == s) on(c, 32); }
static void to_bar(sk_core *c) { do step(c); while ((c->b.step - 1u) % 16u); }
static float db(void) { float x = sn ? 10.0f * log10f((float)(sq / sn) + 1e-12f) : -120.0f; sq = 0; sn = 0; return x; }
static void bars(sk_core *c, int n, int e) { int i; for (i = 0; i < 16 * n; i++) { double q = sq; long k = sn; step(c); if (e >= 0 && env_at < 512) env[e][env_at++] = sqrtf((float)((sq - q) / (sn - k))); } }
static float same(int n) { double x = 0, y = 0, xx = 0, yy = 0, xy = 0; int i; for (i = 0; i < n; i++) { x += env[0][i]; y += env[1][i]; xx += env[0][i] * env[0][i]; yy += env[1][i] * env[1][i]; xy += env[0][i] * env[1][i]; } return (float)((n * xy - x * y) / sqrt((n * xx - x * x) * (n * yy - y * y) + 1e-12)); }
static hd_shelf shelf;
static void start(sk_core *c, float *m, int take) { memset(m, 0, sizeof ma); sk_init(c, (uint32_t)seed, m); tn_do(c, O_TAKE, take, 0); on(c, 22050); to_bar(c); }
static void keep(const sk_core *c) { memcpy(was, c->hands.frame, sizeof was); }
/* (join: the loop's first two beats, where it still goes there from its end. Everywhere: two points on end, for a jump may land one of them off) */
/* the last n points against the ones n before: the worst dial, as a part of its way, and how many points are in or out otherwise */
static float worst, join; static int wrong, parts_wrong, keys_wrong; static char where[80];
static void against(const sk_core *c, uint32_t end, int n)
{
    int i, l, f;
    float run[KL_N][F_N + 4] = { { 0 } }, d_, w_;
    worst = join = 0; wrong = parts_wrong = keys_wrong = 0; where[0] = 0;
    for (i = 0; i < n - 1; i++) {   /* (the last one is still being heard) */
        const int now = (int)((end + 1u + (uint32_t)i) % N), old = (int)((end - (uint32_t)n + 1u + (uint32_t)i) % N);
        keys_wrong += c->hands.frame[now].held != was[old].held;
        for (f = 0; f < 4; f++) { float d = fabsf(c->hands.frame[now].big[f] - was[old].big[f]) * 0.01f; d_ = d, w_ = run[0][F_N + f] < d ? run[0][F_N + f] : d, run[0][F_N + f] = d_; if (i < 16) join = w_ > join ? w_ : join; else if (w_ > worst) worst = w_, sprintf(where, "big %d at %d", f, i); }
        for (l = 0; l < KL_N; l++) {
            const tn_sound *x = &c->hands.frame[now].s[l], *y = &was[old].s[l];
            if ((c->hands.frame[now].in ^ was[old].in) >> l & 1) { wrong++; continue; }
            if (!(was[old].in >> l & 1)) continue;
            if (x->cut != y->cut || x->phrase != y->phrase || x->add != y->add || x->off != y->off) { parts_wrong++; continue; }
            for (f = 0; f < F_N; f++) {
                int lo, hi; float d;
                tn_ends(y, f, &lo, &hi);
                if (f == F_NAME || hi <= lo) continue;
                d = fabsf((float)(tn_field(x, f) - tn_field(y, f))) / (float)(hi - lo);
                w_ = run[l][f] < d ? run[l][f] : d, run[l][f] = d; if (i < 16) join = w_ > join ? w_ : join; else if (w_ > worst) worst = w_, sprintf(where, "sound %d dial %d at %d: %d, was %d", l, f, i, tn_field(x, f), tn_field(y, f));
            }
        }
    }
}
static int count(const sk_core *c, int loop, int what) { int i, n = 0; if (what == 0) for (i = 0; i < HD_SIGNS; i++) n += c->hands.s.sign[i].on == loop + 1; if (what == 1) for (i = 0; i < HD_LAYERS; i++) n += c->hands.s.layer[i].on && c->hands.s.layer[i].loop == loop; if (what == 2) for (i = 0; i < HD_TAPS; i++) n += c->hands.s.tap[i].layer && c->hands.s.layer[c->hands.s.tap[i].layer - 1].loop == loop; return n; }

int main(int n_, char **v)
{
    int take, i, l, most_signs = 0, most_layers = 0;
    float far = 0.0f, least = 1.0f;
    int first = n_ > 2 ? atoi(v[2]) : 0, by = n_ > 3 ? atoi(v[3]) : 1;   /* (seed, first take, every so many: to run it in parts) */
    if (n_ > 1) seed = atoi(v[1]);
    /* GENERATIVE by itself, every scene and take, with all of FROM lit and it moving a lot */
    for (take = first; take < TN_SCENES * TN_TAKES; take += by) {
        uint32_t end; float d, e, d2; int to, k;
        start(&a, ma, take);
        tn_do(&a, O_DIAL, P_ROAM, take % 4 ? 15 : 1); tn_do(&a, O_DIAL, P_LEAN, 80); tn_do(&a, O_DIAL, P_OFTEN, 90); tn_do(&a, O_DIAL, P_WANDER, take & 1 ? 70 : 0); tn_do(&a, O_DIAL, P_MINDS, take & 2 ? 80 : 0);
        for (i = 0; i < 24 + take; i++) to_bar(&a);
        tn_do(&a, O_NOW, 0, 0);          /* (and something changes in there) */
        db(); env_at = 0; bars(&a, 4, 0); d = db();
        keep(&a); end = a.hands.newest;
        to = hd_catch(&a, 4);
        OK(to >= 0, "take %d: not caught", take);
        if (to < 0) continue;
        k = count(&a, to, 0); most_signs = k > most_signs ? k : most_signs; k = count(&a, to, 1); most_layers = k > most_layers ? k : most_layers;
        env_at = 0; bars(&a, 4, 1); e = db();
        against(&a, end, 4 * HD_PT);
        OK(wrong <= 6 && parts_wrong <= 6, "take %d: %d points in or out otherwise, %d another sound", take, wrong, parts_wrong);
        OK(worst < 0.27f, "take %d: %.3f %s", take, worst, where);
        far = fabsf(e - d) > far ? fabsf(e - d) : far; least = same(64) < least ? same(64) : least;
        if (n_ > 4) printf("take %2d: %3d signs %2d layers %2d presses, %+.2f dB, 16ths %.3f, worst %.3f %s, in/out %d, other %d\n", take, count(&a, to, 0), count(&a, to, 1), count(&a, to, 2), e - d, same(64), worst, where, wrong, parts_wrong);
        keep(&a); end = a.hands.newest;  /* and round again: the same */
        env_at = 0; bars(&a, 4, 1); d2 = db();
        against(&a, end, 4 * HD_PT);
        OK(wrong == 0 && parts_wrong == 0 && worst < 0.02f, "take %d, round 2: %d %d %.3f %s", take, wrong, parts_wrong, worst, where);
        (void)d2;
        tn_do(&a, O_LOOP, HO_LET, 0); bars(&a, 1, -1);
        OK(!a.hands.led && a.hands.s.wait, "take %d: it does not let go", take);
    }
    printf("by itself: most signs %d, layers %d; furthest %.2f dB; least alike by 16ths %.3f\n", most_signs, most_layers, far, least);
    /* fingers: out and back on the beat, a mute, a solo */
    start(&a, ma, 0);
    tn_do(&a, O_DIAL, P_ROAM, 0);
    for (i = 0; i < 9; i++) to_bar(&a);
    for (l = 1; l < KL_N; l++) if (!tn_plays(&a, l)) tn_do(&a, O_MUTE, l, 0);
    to_bar(&a);
    db(); env_at = 0;
    for (i = 0; i < 64; i++) {
        double q = sq; long k = sn;
        if (i < 32 && i % 4 == 0) tn_do(&a, O_OUT, 0, 1);
        if (i < 32 && i % 4 == 2) tn_do(&a, O_MUTE, 0, 0);
        if (i == 33) tn_do(&a, O_OUT, 3, 2);
        if (i == 41) tn_do(&a, O_MUTE, 3, 0);
        if (i == 48) tn_do(&a, O_ALONE, 1, 1);
        if (i == 56) tn_do(&a, O_ALONE, 1, 2);
        if (i == 60) tn_do(&a, O_HOLD, 4, 1);
        if (i == 63) tn_do(&a, O_HOLD, 4, 0);
        step(&a); env[0][env_at++] = sqrtf((float)((sq - q) / (sn - k)));
    }
    { float d = db(), e; uint32_t end = a.hands.newest; int to; keep(&a);
      tn_do(&a, O_LOOP, HO_CATCH, 4); to = a.hands.answer;
      OK(to >= 0, "fingers: not caught");
      env_at = 0; bars(&a, 4, 1); e = db();
      against(&a, end, 4 * HD_PT);
      OK(!wrong && !parts_wrong && keys_wrong <= 1 && worst < 0.05f, "fingers: %d %d %d %.3f %s", wrong, parts_wrong, keys_wrong, worst, where);
      OK(fabsf(e - d) < 0.8f && same(64) > 0.95f, "fingers: %.2f dB, %.3f", e - d, same(64));
      printf("fingers: %d signs, %d layers, %d presses; %+.2f dB, 16ths %.3f\n", count(&a, to, 0), count(&a, to, 1), count(&a, to, 2), e - d, same(64));
      /* a hand over it: a mute wins, a tap on one the loop has out has it back until the loop says so again, a fader stays */
      tn_do(&a, O_OUT, 1, 1); step(&a); OK(a.mute == 2, "over it a tap is a mute"); bars(&a, 5, -1); OK(a.mute == 2, "and stays"); tn_do(&a, O_MUTE, 1, 0); step(&a); OK(!a.mute && tn_plays(&a, 1), "and it is back");
      while ((int)a.hands.play[to].at / 2 != 35) step(&a);
      OK(!tn_plays(&a, 3), "the loop has it out"); tn_do(&a, O_MUTE, 3, 0); step(&a); OK(tn_plays(&a, 3), "a tap has it back");
      while ((int)a.hands.play[to].at / 2 != 50) step(&a);
      OK(!tn_plays(&a, 3), "and the loop's solo has it out again");
      tn_do(&a, O_DIAL, P_LEVEL + 2, 33); bars(&a, 9, -1); OK(tn_dial(&a, P_LEVEL + 2) == 33, "a fader stays: %d", tn_dial(&a, P_LEVEL + 2));
      tn_do(&a, O_NOW, 0, 0); step(&a); OK(!a.hands.led, "CHANGE NOW lets go"); }
    /* CATCH where the hands play (hd_take): what they did, and else what was heard */
    { int to, k, cut[2], v; uint32_t end; tn_sound own;
      hd_shelve(&a, &shelf);
      start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_EVENT, EV_NOO, 0);
      OK(hd_grab(&a, 4) < 0, "the hands did nothing, and that is caught"); bars(&a, 4, -1); keep(&a); end = a.hands.newest;
      to = hd_take(&a, 4); OK(to >= 0 && hd_caught(&a, to), "hands still: it is what was heard (%d)", to);
      bars(&a, 4, -1); against(&a, end, 4 * HD_PT); OK(!wrong && !parts_wrong && worst < 0.1f, "and that comes round: %d %d %.3f %s", wrong, parts_wrong, worst, where);
      /* a throw, and another two bars later: both, each in its place */
      for (v = 0; v < 5; v++) {          /* and the same in a solo, which stays one; and its pattern, its envelope, its LFO */
          const int part = v < 2 ? SG_VOICE : v == 2 ? SG_PHRASE : v == 3 ? SG_ENV : SG_LFO;
          start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_PICK, KL_VOICE, 0); tn_do(&a, O_EVENT, EV_NOO, 0); if (!tn_plays(&a, KL_VOICE)) tn_do(&a, O_MUTE, KL_VOICE, 0);
          if (v == 1) tn_do(&a, O_ALONE, KL_VOICE, 1);
          bars(&a, 4, -1); { int off = 0; tn_do(&a, O_THROW, part, 0); bars(&a, 2, -1); cut[0] = tn_heard(&a, KL_VOICE)->v[0]; tn_do(&a, O_THROW, part, 0); bars(&a, 2, -1); cut[1] = tn_heard(&a, KL_VOICE)->v[0]; keep(&a); end = a.hands.newest;
            to = hd_take(&a, 4); OK(to >= 0 && hd_caught(&a, to), "%d: thrown, and not caught (%d; %d %d)", v, to, cut[0], cut[1]);
            bars(&a, 4, -1); against(&a, end, 4 * HD_PT); OK(!wrong && !parts_wrong && worst < 0.1f, "%d: thrown twice, as it was: %d %d %.3f %s", v, wrong, parts_wrong, worst, where);
            if (v == 1) { OK(a.alone == KL_VOICE + 1 && a.goes_on == 2, "the solo is one yet: %d %d", a.alone, a.goes_on); tn_do(&a, O_ALONE, KL_VOICE, 2); bars(&a, 5, -1);
                for (k = 1; k < 4 * HD_PT; k++) off += a.hands.frame[(end + (uint32_t)(5 * HD_PT + k)) % N].in != was[(end - (uint32_t)(4 * HD_PT) + (uint32_t)(HD_PT + k) % (4 * HD_PT)) % N].kit;
                OK(off < 8, "after the solo the others aren't who they were: %d points", off); } } }
      /* hands alone: just those, as ever. With one mute too */
      start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_EVENT, EV_NOO, 0); bars(&a, 2, -1); tn_do(&a, O_MUTE, KL_AIR, 0); bars(&a, 1, -1);
      hd_touch(&a, 1, KL_LOW, F_FADE); for (k = 0; k < 8; k++) { hd_move(&a, 1, 200.0f + 40.0f * (float)k); step(&a); } hd_lift_off(&a, 1); own = a.hand.s[KL_LOW]; (void)own;
      to = hd_take(&a, 4); OK(to >= 0 && !hd_caught(&a, to) && count(&a, to, 1) == 1, "hands: %d, %d of the kit, %d layers", to, to < 0 ? 0 : hd_caught(&a, to), to < 0 ? 0 : count(&a, to, 1));
      /* out and back is played, too */
      start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_EVENT, EV_NOO, 0); bars(&a, 2, -1); for (k = 0; k < 4; k++) { tn_do(&a, O_MUTE, KL_FLOOR, 0); step(&a); step(&a); step(&a); }
      to = hd_take(&a, 1); OK(to >= 0 && hd_caught(&a, to) && count(&a, to, 2) >= 2, "a rhythm of mutes: %d", to < 0 ? -1 : count(&a, to, 2)); }
    /* a dial, a throw and a solo at one point: the throw is what counts. And a catch in a solo that waits, while the solo ends: the others are in it */
    { int k, to, others = 0;
      start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_EVENT, EV_NOO, 0); bars(&a, 2, -1);
      hd_touch(&a, 1, KL_LOW, F_FADE); hd_move(&a, 1, 300.0f); step(&a); hd_lift_off(&a, 1); tn_do(&a, O_PICK, KL_VOICE, 0); tn_do(&a, O_THROW, 0, 0); tn_do(&a, O_ALONE, KL_VOICE, 1);
      to = hd_take(&a, 2); OK(to >= 0 && hd_caught(&a, to), "a throw at the point of a solo is lost: %d", to);
      start(&a, ma, 5); hd_shelve(&a, &shelf); tn_do(&a, O_EVENT, EV_NOO, 0); tn_do(&a, O_ALONE, KL_VOICE, 1); bars(&a, 5, -1);
      for (k = 0; k < HD_LOOPS; k++) a.hands.s.layer[k] = (hd_layer){ .on = 1, .loop = (uint8_t)k, .lane = KL_LOW, .f = F_FADE };
      OK(hd_take(&a, 2) < 0 && hd_waits(&a) == HA_HEARD, "in a solo, no loop free: it waits"); tn_do(&a, O_ALONE, KL_VOICE, 2);
      to = hd_aside_in(&a, 3); OK(to == 3 && hd_caught(&a, 3) && !a.alone, "it goes in when the solo has ended: %d", to);
      bars(&a, 1, -1); for (k = 0; k < KL_N; k++) others += k != KL_VOICE && tn_plays(&a, k); OK(others > 1, "and only the solo is in it: %d others", others); }
    /* kept, and opened again */
    start(&a, ma, 5); bars(&a, 6, -1); hd_catch(&a, 2); bars(&a, 2, -1);
    start(&b, mb, 5); memcpy(&b.hands.s, hd_kept(&a), sizeof b.hands.s); OK(hd_back(&b, 1) == 1, "back"); bars(&b, 2, -1); OK(b.hands.led == 63, "it leads there too: %d", b.hands.led);
    /* it goes round until it is let go, or until the next has its turn, where turns were asked for */
    { int one, two, moved = 0;
      start(&a, ma, 5); bars(&a, 6, -1); one = hd_catch(&a, 1); bars(&a, 2, -1); two = hd_catch(&a, 1);
      OK(one >= 0 && two >= 0 && hd_caught(&a, one) && hd_caught(&a, two) && !hd_caught(&a, 7), "both are catches, an empty one is not");
      a.hands.s.chain = HC_ORDER; a.hands.s.rounds = 1;
      for (i = 0; i < 8; i++) { to_bar(&a); moved |= a.hands.s.main != two; }
      OK(moved, "turns are turns, in GENERATIVE too"); a.hands.s.wait = 0; hd_let_go(&a); OK(a.hands.s.wait, "let go with turns: all of them wait");
      a.hands.s.chain = 0; a.hands.s.wait = 0; hd_pick(&a, two); for (moved = 0, i = 0; i < 2; i++) to_bar(&a); for (i = 0; i < 6; i++) { to_bar(&a); moved |= a.hands.s.main != two; } OK(!moved, "with none it goes on");
      /* and let go whatever its CHANCE does with it just now, or before it has come back */
      start(&a, ma, 5); bars(&a, 6, -1); one = hd_catch(&a, 1); bars(&a, 1, -1);
      /* AMOUNT and CHANCE are about what moves in it: the kit, and who is in it, stays (it used to swap whole, a beat at a time) */
      { uint32_t end = a.hands.newest; int k, less = 0;
        keep(&a); a.hands.s.nudge[one].miss = 60; a.hands.s.nudge[one].roll = HR_BEAT;
        for (k = 0; k < 256; k++) { step(&a); less += a.hands.led != 63; }
        against(&a, end, HD_PT);
        OK(!less && !wrong && !parts_wrong, "CHANCE by the beat: %d of 256 without it, %d in or out, %d another sound", less, wrong, parts_wrong);
        a.hands.s.nudge[one].miss = 0; a.hands.s.nudge[one].less = 80; for (k = 0; k < 64; k++) { step(&a); less += a.hands.led != 63; } OK(!less, "nor does AMOUNT let go of it");
        a.hands.s.nudge[one].less = 0; a.hands.s.nudge[one].hole[0] = 0x00F0; bars(&a, 1, -1); for (k = 0; k < 64; k++) { step(&a); less += !a.hands.led; } OK(less >= 14 && less <= 18, "a beat skipped by hand is a beat without it: %d of 64", less); }
      hd_let_go(&a); OK(a.hands.s.wait, "and it can be let go");
      start(&a, ma, 5); bars(&a, 6, -1); one = hd_catch(&a, 1); bars(&a, 1, -1); hd_pick(&a, 7); bars(&a, 2, -1); step(&a); hd_pick(&a, one);
      OK(a.hands.queue == one, "it comes at the next bar"); hd_let_go(&a); bars(&a, 2, -1); OK(!a.hands.led && a.hands.s.main == 7, "or not, let go before that"); }
    /* no loop free: what was heard is kept safe, and goes into whichever makes way, as it would have then */
    { static hd_set all; int k, g, one, two, n[3], same_ = 1;
      for (g = 0; g < 2; g++) {
          sk_core *c = g ? &b : &a;
          start(c, g ? mb : ma, 5);
          for (k = 0; k < HD_LOOPS; k++) { if (g && k == 11) continue; hd_pick(c, k); hd_here(c, 2, 30.0f + (float)k); }
          hd_set_to(c, HS_WAIT, 1); bars(c, 6, -1);
      }
      hd_shelve(&a, &shelf); OK(hd_aside_in(&a, 3) < 0, "nothing waits yet");
      all = a.hands.s; one = hd_catch(&a, 4); two = hd_catch(&b, 4);
      OK(one < 0 && a.hands.full && hd_waits(&a) == HA_HEARD && !memcmp(&all, &a.hands.s, sizeof all), "sixteen in use: no loop for it, none touched, and it is kept");
      OK(two == 11, "the one empty loop, among the second eight: %d", two);
      bars(&a, 24, -1);                  /* (more than what was heard is remembered for) */
      OK(hd_aside_in(&a, -1) < 0 && hd_waits(&a), "still none free");
      OK(hd_aside_in(&a, 11) == 11 && !hd_waits(&a) && a.hands.s.main == 11 && hd_caught(&a, 11), "it goes into the one that was chosen");
      for (k = 0; k < 3; k++) n[k] = count(&a, 11, k) - count(&b, 11, k);
      OK(!n[0] && !n[1] && !n[2], "all of it: %d signs, %d layers, %d presses more or less", n[0], n[1], n[2]);
      for (g = k = 0; k < HD_SIGNS; k++) {
          if (a.hands.s.sign[k].on != 12) continue;
          while (g < HD_SIGNS && b.hands.s.sign[g].on != 12) g++;
          same_ &= g < HD_SIGNS && a.hands.s.sign[k].at == b.hands.s.sign[g].at && !memcmp(a.hands.s.sign[k].v, b.hands.s.sign[g].v, sizeof a.hands.s.sign[k].v); g++;
      }
      OK(same_ && !memcmp(&a.hands.s.from[11], &b.hands.s.from[11], sizeof a.hands.s.from[11]), "and the same as if there had been room");
      for (k = 0; k < HD_LOOPS; k++) if (k != 11) same_ &= count(&a, k, 1) == 1; OK(same_, "the others are as they were");
      bars(&a, 2, -1); OK(a.hands.led == 63, "and it plays: %d", a.hands.led);
      hd_catch(&a, 2); OK(hd_waits(&a) == HA_HEARD, "again"); hd_empty(&a, 4); OK(!count(&a, 4, 1) && !a.hands.full && hd_aside_in(&a, -1) == 4, "one was emptied: there it goes");
      hd_catch(&a, 2); hd_aside_off(&a); OK(!hd_waits(&a) && hd_aside_in(&a, 2) < 0, "or it isn't wanted");
      /* no room at all, even so: nothing is lost, and it waits on */
      hd_catch(&a, 4); for (k = 0; k < HD_SIGNS; k++) if (!a.hands.s.sign[k].on) { a.hands.s.sign[k] = a.hands.s.sign[0]; a.hands.s.sign[k].on = 1; }
      a.hands.play[9].on = a.hands.play[9].fire = 1; all = a.hands.s; OK(hd_aside_in(&a, 9) < 0 && a.hands.full && hd_waits(&a) == HA_HEARD && !memcmp(all.layer, a.hands.s.layer, sizeof all.layer) && !memcmp(all.sign, a.hands.s.sign, sizeof all.sign) && !memcmp(all.pt, a.hands.s.pt, sizeof all.pt), "no room even so: all is as it was");
      OK(a.hands.play[9].on && a.hands.play[9].fire, "and the loop it was to go into plays on");
      /* one that waits is not lost to a second one: not here, and not in another scene, which has a place of its own */
      { const uint32_t was = shelf.of[5 / TN_TAKES].newest; bars(&a, 1, -1); hd_catch(&a, 2); OK(shelf.of[5 / TN_TAKES].newest == was && shelf.of[5 / TN_TAKES].bars == 4, "a second one, and the first is still there");
        tn_do(&a, O_TAKE, 2 * TN_TAKES, 0); bars(&a, 6, -1); OK(!hd_waits(&a), "nothing waits in another scene");
        for (k = 0; k < HD_LOOPS; k++) { hd_pick(&a, k); hd_here(&a, 2, 30.0f + (float)k); }
        OK(hd_catch(&a, 2) < 0 && hd_waits(&a) == HA_HEARD, "one waits there too"); OK(shelf.of[5 / TN_TAKES].newest == was && shelf.of[5 / TN_TAKES].kind, "and the first scene's is still there"); } }
    printf("%d checks, %d failed; %u B of frames\n", checks, bad, (unsigned)sizeof a.hands.frame);
    return bad != 0;
}
