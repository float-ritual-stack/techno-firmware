/* SPDX-License-Identifier: MPL-2.0 */
/* What a hand draws on the steps of a pattern (k_line in k_phrase.h): how hard, how high, which slide. And that nothing drawn is nothing changed. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * TN_CTL];
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static void go(int take, int lane)
{
    memset(mem, 0, sizeof mem);
    memset(&c, 0, sizeof c);
    sk_init(&c, 1u, mem);
    tn_do(&c, O_EVENT, EV_NOO, 0);
    tn_do(&c, O_TAKE, take, 1);
    tn_do(&c, O_PICK, lane, 0);
}
static void bars(float n) { const uint32_t to = c.b.step + (uint32_t)(16.0f * n); while (c.b.step < to) sk_render(&c, out, TN_CTL); }

static int same_read(const k_read_t *a, const k_read_t *b) { return a->c == b->c && a->at == b->at && a->note == b->note && a->hold == b->hold && a->lap == b->lap && a->vowel == b->vowel; }
static void reading(void)
{
    static const k_line none;
    int p, t, l, i, n = 0, m = 0;
    for (p = 0; p < K_PHRASES; p++) for (t = -20; t < 100; t += 15) for (l = 0; l < 14; l += 5) {
        k_how a, b;
        k_read_t x, y;
        memset(&a, 0, sizeof a); a.trim = 0.01f * (float)t; a.loop = l; a.turn = l; b = a; b.line = &none;
        for (i = 0; i < 70; i++) { k_read(&K_PHRASE[p], &a, (uint32_t)i, &x); k_read(&K_PHRASE[p], &b, (uint32_t)i, &y); n += !same_read(&x, &y); }
    }
    check(!n, "nothing drawn reads as written, in every pattern, thinned and cut short");
    for (i = 0; i < 32; i++) { m += fabsf(k_weight_drawn(40, i) - k_weight('o', i)) > 1e-5f; m += fabsf(k_weight_drawn(80, i) - k_weight('x', i)) > 1e-5f; m += fabsf(k_weight_drawn(92, i) - k_weight('X', i)) > 1e-5f; }
    check(!m, "a step drawn as loud as it is written weighs what it did when THIN chooses");
    for (i = m = 0; i < 32; i++) for (t = 2; t <= 100; t++) m += k_weight_drawn(t, i) <= k_weight_drawn(t - 1, i);
    check(!m, "and harder always weighs more");
}
static int first_gone(const k_phrase *q, const k_line *d)   /* the hit that THIN takes first */
{
    int t, i;
    for (t = 1; t < 100; t++) for (i = 0; i < k_length(q); i++) {
        k_how h; k_read_t r;
        memset(&h, 0, sizeof h); h.line = d; h.trim = 0.01f * (float)t;
        k_read(q, &h, (uint32_t)i, &r);
        if (k_is_hit(q->grid[i]) && r.c == '.') return i;
    }
    return -1;
}
static void thinning(void)
{
    int p, i, n = 0, had = 0;
    for (p = 0; p < K_PHRASES; p++) for (i = 0; i < k_length(&K_PHRASE[p]); i++) {
        k_line d;
        int hits = 0, k;
        for (k = 0; k < k_length(&K_PHRASE[p]); k++) hits += k_is_hit(K_PHRASE[p].grid[k]);
        if (!k_is_hit(K_PHRASE[p].grid[i]) || hits < 3) continue;
        memset(&d, 0, sizeof d); d.hit[i] = 5; had++;
        n += first_gone(&K_PHRASE[p], &d) != i;
    }
    printf("     (%d of %d)\n", had - n, had);
    check(had > 100 && !n, "a step drawn quiet is the one THIN takes first, whichever it is");
}

static float level(int hit, float *high)   /* one hit on every 4th step at that strength: how loud, and how much of it is up high */
{
    double e = 0.0, h = 0.0;
    float was = 0.0f;
    int i, k;
    for (i = 0; i < 32; i++) tn_do(&c, O_STEP, i, 0), tn_do(&c, O_HIT, i, hit);
    bars(1.0f);
    for (k = 0; k < 700; k++) {
        sk_render(&c, out, TN_CTL);
        for (i = 0; i < (int)TN_CTL; i++) { const float x = out[2 * i]; e += (double)x * x; h += (double)(x - was) * (x - was); was = x; }
    }
    *high = (float)(h / (e + 1e-12));
    return (float)sqrt(e);
}

static int same_line(const k_line *a, const k_line *b) { return !memcmp(a->pitch, b->pitch, sizeof a->pitch) && !memcmp(a->hit, b->hit, sizeof a->hit) && a->slide == b->slide && a->pitch_n == b->pitch_n && a->hit_n == b->hit_n; }

int main(void)
{
    int i, n, take, lane;
    printf("steps:\n");
    reading();
    thinning();
    { int up = 0, open = 0, all = 0;     /* harder is louder and more open, whatever plays it */
      for (take = 0; take < 36; take += 5) for (lane = 0; lane < KL_N; lane++) {
        float a, b, ha, hb;
        go(take, lane); bars(0.2f);
        if (c.b.lane[lane].cut < 0) continue;
        for (i = 0; i < KL_N; i++) if (i != lane) tn_do(&c, O_FIELD, F_LEVEL, tn_field(&c.hand.s[lane], F_LEVEL));
        c.alone = (uint8_t)(lane + 1);
        a = level(25, &ha); b = level(100, &hb);
        if (a < 1e-4f) continue;
        all++; up += b > a; open += hb > ha;
      }
      printf("     (louder %d, brighter %d of %d)\n", up, open, all);
      check(all >= 20 && up >= all - 1, "a hit drawn harder is louder");
      check(open >= all * 2 / 3, "and brighter, not only louder"); }
    /* pitch */
    go(0, KL_LOW); bars(1.0f);
    { float at, to; int k;
      for (i = 0; i < 32; i++) tn_do(&c, O_PITCH, i, 0);
      bars(2.0f); at = c.b.lane[KL_LOW].bend_hz;
      for (i = 0; i < 32; i++) tn_do(&c, O_PITCH, i, 12);
      for (k = n = 0; k < 40; k++) { bars(0.0625f); to = c.b.lane[KL_LOW].bend_hz; n += fabsf(to / at - 2.0f) < 0.01f; }
      check(n > 0, "a step drawn 12 up is played an octave higher"); }
    /* a row of its own length goes round by itself */
    { k_line d; k_how h; k_read_t r; int seen[5] = { 0 }, first = 0;
      memset(&d, 0, sizeof d); memset(&h, 0, sizeof h); h.line = &d; d.pitch_n = 5;
      for (i = 0; i < 5; i++) d.pitch[i] = (int8_t)(i + 1);
      for (i = 0; i < 160; i++) { k_read(&K_PHRASE[0], &h, (uint32_t)i, &r); if (r.c != '.' && r.at == 0) { seen[r.pitch - 1]++; first++; } }
      check(first >= 5 && seen[0] && seen[1] && seen[2] && seen[3] && seen[4], "five pitches over a longer pattern: its first step has each of them in turn"); }
    /* a slide */
    { int jumps = 0, slid = 0, k; float was = 0.0f;
      go(0, KL_LOW);
      for (i = 0; i < 32; i++) { tn_do(&c, O_STEP, i, 0); tn_do(&c, O_PITCH, i, i & 4 ? 12 : 0); tn_do(&c, O_GLIDE, i, 1); }
      bars(1.0f);
      for (k = 0; k < 1500; k++) {
        const k_lane *l = &c.b.lane[KL_LOW];
        float hz;
        sk_render(&c, out, TN_CTL); hz = l->bend_hz * l->bend;
        if (was > 0.0f && fabsf(hz / was - 1.0f) > 0.25f) jumps++;
        slid += l->bend != 1.0f; was = hz;
      }
      printf("     (%d jumps, %d sliding)\n", jumps, slid);
      check(slid > 40 && !jumps, "a step slid into starts from the note before, without a jump"); }
    /* finite, everywhere, with all of it drawn */
    for (take = n = 0; take < 36; take++) {
      go(take, take % KL_N);
      for (lane = 0; lane < KL_N; lane++) { tn_do(&c, O_PICK, lane, 0); for (i = 0; i < 32; i++) { tn_do(&c, O_PITCH, i, (i * 17 + take) % 49 - 24); tn_do(&c, O_HIT, i, 1 + (i * 37) % 100); tn_do(&c, O_GLIDE, i, i & 1); } tn_do(&c, O_ROW, ROW_PITCH, 5); tn_do(&c, O_ROW, ROW_HIT, 7); }
      for (i = 0; i < 1400; i++) { int k; sk_render(&c, out, TN_CTL); for (k = 0; k < 2 * (int)TN_CTL; k++) n += !(fabsf(out[k]) <= 1.0f); }
    }
    printf("     (%d samples over)\n", n);
    check(!n, "every take with all of its steps drawn on, wildly: finite, and within full scale");
    /* where it is kept */
    go(3, KL_LOW); bars(1.0f);
    tn_do(&c, O_PITCH, 3, 7); bars(0.5f); tn_do(&c, O_HIT, 2, 30);
    check(c.hand.s[KL_LOW].line.pitch[3] == 7 && c.hand.s[KL_LOW].line.hit[2] == 30, "it is in the sound in hand");
    { static hd_set k; k = *hd_kept(&c); tn_do(&c, O_ROW, ROW_PITCH, -1); tn_do(&c, O_ROW, ROW_HIT, -1);
      check(!c.hand.s[KL_LOW].line.pitch[3] && !c.hand.s[KL_LOW].line.hit[2], "a row is cleared at once");
      c.hands.s = k; hd_back(&c, 1); check(c.hand.s[KL_LOW].line.pitch[3] == 7 && c.hand.s[KL_LOW].line.hit[2] == 30, "a step back has both rows again"); }
    tn_do(&c, O_PHRASE, 1, 0); bars(1.0f);
    check(!c.hand.s[KL_LOW].line.pitch[3] && !c.hand.s[KL_LOW].line.hit[2], "another pattern comes without what was drawn on the one before");
    /* a pattern recorded into a loop has what is drawn on it */
    go(3, KL_LOW); bars(1.0f); hd_pick(&c, 0); hd_bars(&c, 1); hd_set_to(&c, HS_REC, 1); bars(1.1f);
    tn_do(&c, O_PHRASE, 1, 0); bars(0.1f); tn_do(&c, O_PITCH, 3, 9); bars(0.1f); hd_set_to(&c, HS_REC, 0);
    for (i = n = 0; i < HD_SIGNS; i++) if (c.hands.s.sign[i].on && c.hands.s.sign[i].part == SG_PHRASE) n += c.hands.s.sign[i].line.pitch[3] == 9;
    check(n == 1, "drawn on while a loop records: it is on the loop's pattern");
    for (i = n = 0; i < 40; i++) { tn_sound s; bars(0.1f); hd_heard(&c, KL_LOW, &s); n += s.line.pitch[3] == 9; }
    check(n > 0, "and it is heard when the loop goes round");
    /* a catch */
    go(3, KL_LOW); bars(1.0f); tn_do(&c, O_PITCH, 3, 5); tn_do(&c, O_HIT, 4, 20); bars(5.0f);
    n = hd_catch(&c, 4); bars(1.0f);
    { tn_sound s; tn_do(&c, O_PITCH, 3, 0); bars(0.3f); hd_heard(&c, KL_LOW, &s); check(n >= 0 && s.line.hit[4] == 20, "a catch has what was drawn"); }
    /* a solo holds */
    go(3, KL_LOW); bars(1.0f); tn_do(&c, O_PITCH, 3, 5); tn_do(&c, O_ALONE, KL_LOW, 1); bars(2.0f);
    { tn_sound s; hd_heard(&c, KL_LOW, &s); check(s.line.pitch[3] == 5, "a solo holds it"); tn_do(&c, O_PITCH, 3, -4); bars(0.2f); hd_heard(&c, KL_LOW, &s); check(s.line.pitch[3] == -4, "and in a solo a hand still draws"); }
    /* the takes that come with something drawn (ROWS in scenes.h) */
    { static const k_line none; k_line was, d; int others = 0, plain = 0, borrowed = 0; char s[64];
      static const struct { int take, lane; } HAS[] = { { 7, KL_LOW }, { 11, KL_DUST }, { 17, KL_LOW }, { 18, KL_LOW }, { 21, KL_LOW } };
      for (take = n = 0; take < 36; take++) {
        go(take, 0);
        for (lane = 0; lane < KL_N; lane++) {
          int has = 0;
          for (i = 0; i < 5; i++) has |= HAS[i].take == take && HAS[i].lane == lane;
          n += has && !same_line(&c.hand.s[lane].line, &none); others += !has && !same_line(&c.hand.s[lane].line, &none);
        }
      }
      check(n == 5 && !others, "five takes come with a row drawn, on one sound each, and no other does");
      for (i = 0; i < 5; i++) {
        sprintf(s, "take %d:", HAS[i].take);
        go(HAS[i].take, HAS[i].lane); d = c.hand.s[HAS[i].lane].line;
        n = tn_line_came(&c, &c.hand.s[HAS[i].lane], HAS[i].lane, &was) && same_line(&was, &d);
        for (lane = 0; lane < 3; lane++) tn_do(&c, O_ROW, lane, -1);
        n += same_line(&c.hand.s[HAS[i].lane].line, &none);
        for (lane = 0; lane < 3; lane++) tn_do(&c, O_ROW, lane, -2);
        n += same_line(&c.hand.s[HAS[i].lane].line, &d);
        printf("  %s %s emptied, and put back\n", n == 3 ? "ok" : "FAIL", s); bad += n != 3;
        hd_set_to(&c, HS_PLAIN, 1); tn_do(&c, O_TAKE, 0, 1); tn_do(&c, O_TAKE, HAS[i].take, 1);
        plain += same_line(&c.hand.s[HAS[i].lane].line, &none) && !tn_line_came(&c, &c.hand.s[HAS[i].lane], HAS[i].lane, &was);
      }
      check(plain == 5, "a session from before they had any plays them plain");
      go(7, KL_LOW); tn_do(&c, O_PHRASE, 1, 0); tn_do(&c, O_PHRASE, -1, 0);
      check(same_line(&c.hand.s[KL_LOW].line, &none), "the pattern picked by its name comes plain");
      go(3, KL_LOW); tn_do(&c, O_HIT, 2, 30); tn_do(&c, O_ROW, ROW_HIT, -2);
      check(same_line(&c.hand.s[KL_LOW].line, &none), "where the preset has nothing drawn, putting it back empties the row");
      go(0, KL_LOW); { sk_core b; b = c; tn_do(&b, O_TAKE, 7, 1); tn_copy(&c.hand.s[KL_LOW], &b.hand.s[KL_LOW], sizeof c.hand.s[0]); }
      borrowed = tn_line_came(&c, &c.hand.s[KL_LOW], KL_LOW, &was) && same_line(&was, &c.hand.s[KL_LOW].line);
      check(borrowed, "a sound GENERATIVE brought in from such a take is still known as its preset"); }
    /* loops kept before any take had a row: they go on over the plain take */
    { static const k_line none; static hd_set k; k_line was; int in, again, other, empty;
      go(7, KL_LOW); bars(1.0f); hd_pick(&c, 0); hd_bars(&c, 1); hd_set_to(&c, HS_REC, 1); bars(1.1f); tn_do(&c, O_ENV, 1, 0); bars(0.2f); hd_set_to(&c, HS_REC, 0); bars(1.0f);
      for (i = n = 0; i < HD_SIGNS; i++) n += c.hands.s.sign[i].on == 1;
      check(n && !same_line(&c.hand.s[KL_LOW].line, &none), "a loop over a take with a row, made now: the row is there");
      k = *hd_kept(&c); go(7, KL_LOW); c.hands.s = k; hd_back(&c, 0); n = !same_line(&c.hand.s[KL_LOW].line, &none);
      check(n, "opened again: still there");
      k.rows = 0; go(7, KL_LOW); c.hands.s = k; hd_back(&c, 0); in = same_line(&c.hand.s[KL_LOW].line, &none) && !tn_line_came(&c, &c.hand.s[KL_LOW], KL_LOW, &was);
      tn_do(&c, O_TAKE, 4, 1); tn_do(&c, O_TAKE, 7, 1); again = same_line(&c.hand.s[KL_LOW].line, &none);
      tn_do(&c, O_TAKE, 11, 1); other = !same_line(&c.hand.s[KL_DUST].line, &none);
      check(in && again && other, "the same loops from before: plain, also when the take is picked again, and other scenes have theirs");
      go(7, KL_LOW); memset(&k, 0, sizeof k); k.magic = HD_MAGIC; k.rounds = 2; c.hands.s = k; hd_back(&c, 0); empty = !same_line(&c.hand.s[KL_LOW].line, &none);
      check(empty, "from before and without a loop in it: as new"); }
    printf(bad ? "%d FAILED\n" : "steps: all well\n", bad);
    return bad != 0;
}
