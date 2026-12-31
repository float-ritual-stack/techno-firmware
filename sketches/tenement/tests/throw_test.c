/* SPDX-License-Identifier: MPL-2.0 */
/* THROW IT on a pattern, an envelope and an LFO (throw.h): another take of the same seed, the groove kept, and all of it undone by one step back.   throw_test [show] */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

static sk_core c, was;
static float mem[SK_MEM_FLOATS], out[2 * TN_CTL];
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static void go(int take, int lane)
{
    memset(mem, 0, sizeof mem); memset(&c, 0, sizeof c);
    sk_init(&c, 1u + (unsigned)take, mem);
    tn_do(&c, O_EVENT, EV_NOO, 0); tn_do(&c, O_TAKE, take, 1); tn_do(&c, O_PICK, lane, 0);
}
static void bars(float n) { const uint32_t to = c.b.step + (uint32_t)(16.0f * n); while (c.b.step < to) sk_render(&c, out, TN_CTL); }
static tn_sound now(void) { tn_sound s; hd_heard(&c, c.picked, &s); return s; }
static int same(const tn_sound *a, const tn_sound *b) { return a->phrase == b->phrase && a->add == b->add && a->off == b->off && !memcmp(&a->line, &b->line, sizeof a->line) && !memcmp(&a->env, &b->env, sizeof a->env) && !memcmp(&a->lfo, &b->lfo, sizeof a->lfo) && !memcmp(a->v, b->v, sizeof a->v) && a->cut == b->cut && a->level == b->level && a->turn == b->turn && a->loop == b->loop && a->trim == b->trim; }
static int hit(const tn_sound *s, int i) { const k_phrase *q = &K_PHRASE[s->phrase]; return ((i < k_length(q) && k_is_hit(q->grid[i])) || s->add >> i & 1u) && !(s->off >> i & 1u); }
static int hard(const tn_sound *s, int i) { const k_phrase *q = &K_PHRASE[s->phrase]; return s->line.hit[i] ? s->line.hit[i] : i < k_length(q) && k_is_hit(q->grid[i]) ? k_hit_of(q->grid[i]) : 80; }
static int len_of(const tn_sound *s) { return s->loop ? s->loop : k_is_name(&K_PHRASE[s->phrase]) && c.picked == KL_LOW ? 16 : k_length(&K_PHRASE[s->phrase]); }
static void draw(const tn_sound *s, const char *what)
{
    int i;
    printf("    %-14s ", what);
    for (i = 0; i < len_of(s); i++) { const int h = hit(s, i) ? hard(s, i) : 0; putchar(!h ? '.' : h >= 90 ? 'X' : h >= 62 ? 'x' : h >= 40 ? 'o' : ','); if (i % 4 == 3) putchar(' '); }
    for (i = 0; i < len_of(s); i++) if (hit(s, i) && s->line.pitch[i]) printf(" %d:%+d", i + 1, s->line.pitch[i]);
    for (i = 0; i < len_of(s); i++) if (hit(s, i) && s->line.slide >> i & 1u) printf(" %d~", i + 1);
    printf("  [%d%s g%d gap%d mv%d hit%d nt%d sl%d]\n", c.threw[0], c.threw[1] ? " again" : "", c.threw[2], c.threw[3], c.threw[4], c.threw[5], c.threw[6], c.threw[7]);
}

int main(int n_, char **v_)
{
    int take, lane, k, i, still = 0, first = 0, kick = 0, dense = 0, undone = 0, base = 0, other = 0, all = 0, none = 0, tune = 0, thrown = 0, lost = 0;
    (void)v_;
    printf("throw:\n");
    for (take = 0; take < TN_SCENES * TN_TAKES; take++) for (lane = 0; lane < KL_N; lane++) {
        tn_sound seed, s, last;
        int hits = 0;
        go(take, lane); bars(0.2f);
        seed = last = now(); all++;
        if (n_ > 1 && take % 5 == 0) printf("  take %d, lane %d, %s\n", take, lane, K_PHRASE[seed.phrase].name), draw(&seed, "seed");
        for (i = 0; i < 32; i++) hits += i < len_of(&seed) && hit(&seed, i);
        for (k = 0; k < 6; k++) {
            int got = 0, moved = 0;
            tn_do(&c, O_THROW, SG_PHRASE, 0); s = now(); thrown++;
            if (k == 3) bars(0.3f);
            if (n_ > 1 && take % 5 == 0 && k < 4) draw(&s, "thrown");
            none += (s.add == seed.add && s.off == seed.off && !memcmp(&s.line, &seed.line, sizeof s.line)) || (k && same(&s, &last));
            still += s.phrase != seed.phrase || s.turn != seed.turn || s.loop != seed.loop || s.trim != seed.trim || memcmp(s.v, seed.v, sizeof s.v) || memcmp(&s.env, &seed.env, sizeof s.env) || memcmp(&s.lfo, &seed.lfo, sizeof s.lfo);
            for (i = 0; i < len_of(&seed) && !hit(&seed, i); i++) { }
            first += i < len_of(&seed) && !hit(&s, i);
            for (i = 0; i < len_of(&seed); i++) {
                got += hit(&s, i); moved += hit(&s, i) != hit(&seed, i);
                if (lane == KL_FLOOR && hit(&seed, i) && hard(&seed, i) >= 60) kick += !hit(&s, i) || abs(hard(&s, i) - hard(&seed, i)) > 14;
                lost += hit(&seed, i) && hard(&seed, i) >= 90 && !hit(&s, i);
            }
            dense += got > hits + 3 || got < hits - 2 || moved > 9;   /* what is round it is small, the sixth time too: never a take of a take */
            tune += c.threw[0] != SG_PHRASE || (c.threw[1] != 0) != (k > 0);
            last = s;
        }
        bars(0.3f);
        tn_do(&c, O_UNDO, 0, 0); s = now(); undone += !same(&s, &seed);
        tn_do(&c, O_UNDO, 0, 0); s = now(); base += !same(&s, &last);
        tn_do(&c, O_THROW, SG_PHRASE, 0); other += !c.threw[1];
    }
    printf("     (%d sounds, %d throws)\n", all, thrown);
    check(!none, "every throw is another take: not the seed, nor the one before");
    check(!still, "of the pattern only: which it is, START, LENGTH, THIN, voice, envelope and LFO stay");
    check(!first && !lost, "the first hit and the loud ones are never taken away");
    check(!kick, "a kick stays where it is: at the most it leans on a beat a little less");
    check(!dense, "six in a row are no further from the seed than one");
    check(!undone, "one step back, after all six, has it exactly as it was");
    check(!base && !other && !tune, "and back again: thrown once more it is still a take of the same seed");

    /* a long while between two of them, and another dial turned between them */
    { tn_sound seed, s; int t;
      go(4, KL_DUST); bars(1.0f); seed = now();
      tn_do(&c, O_THROW, SG_PHRASE, 0); bars(24.0f); tn_do(&c, O_THROW, SG_PHRASE, 0); bars(24.0f); tn_do(&c, O_THROW, SG_PHRASE, 0);
      check(c.threw[1], "after a while it is still that seed");
      tn_do(&c, O_UNDO, 0, 0); s = now(); check(same(&s, &seed), "and one step back goes to it, not to the throw before");
      go(4, KL_DUST); bars(1.0f); tn_do(&c, O_FIELD, F_TRIM, 20); tn_do(&c, O_THROW, SG_PHRASE, 0); tn_do(&c, O_UNDO, 0, 0); s = now();
      check(s.trim == 20 && s.add == seed.add && s.off == seed.off, "a dial turned just before it stays turned");
      go(4, KL_DUST); bars(1.0f); tn_do(&c, O_THROW, SG_PHRASE, 0); tn_do(&c, O_FIELD, F_TRIM, 20); tn_do(&c, O_THROW, SG_PHRASE, 0); s = now();
      check(c.threw[1] && s.trim == 20, "THIN turned between two of them is no new pattern, and stays");
      tn_do(&c, O_STEP, 3, 0); s = now(); tn_do(&c, O_THROW, SG_PHRASE, 0); t = !c.threw[1];
      { tn_sound u; tn_do(&c, O_UNDO, 0, 0); u = now(); check(t && same(&u, &s), "a step put in by hand makes that the seed, and a step back goes to it"); } }
    /* a voice, thrown as ever: same dice, same sound */
    { tn_sound a, b; go(8, KL_VOICE); bars(1.0f); was = c; tn_do(&c, O_THROW, 0, 0); a = now(); k = c.thrown[KL_VOICE][2].on; c = was; tn_do(&c, O_THROW, 0, 0); b = now();
      tn_sound s0; hd_heard(&was, KL_VOICE, &s0); check(!k && same(&a, &b) && a.add == s0.add && !memcmp(&a.line, &s0.line, sizeof a.line) && (a.cut != s0.cut || memcmp(a.v, s0.v, sizeof a.v)), "on the voice it is what it was, and the pattern is left alone"); }
    /* envelope, LFO */
    for (take = i = k = still = undone = none = 0; take < 36; take++) for (lane = 0; lane < KL_N; lane++) for (k = SG_ENV; k <= SG_LFO; k++) {
        tn_sound seed, s, last; int j, f, lo, hi;
        go(take, lane); bars(0.1f); seed = last = now();
        for (j = 0; j < 5; j++) {
            tn_do(&c, O_THROW, k, 0); s = now();
            still += s.add != seed.add || s.off != seed.off || s.lfo.to != seed.lfo.to || (k == SG_ENV ? memcmp(&s.lfo, &seed.lfo, sizeof s.lfo) : memcmp(&s.env, &seed.env, sizeof s.env)) || memcmp(s.v, seed.v, sizeof s.v);
            none += same(&s, &last) || same(&s, &seed);
            for (f = F_ATTACK; f <= F_SHAPE; f++) { tn_ends(&s, f, &lo, &hi); i += tn_field(&s, f) < lo || tn_field(&s, f) > hi; }
            if (k == SG_ENV ? seed.env.floor < 99 && (s.env.fade > 2 * seed.env.fade + 10 || abs(s.env.floor - seed.env.floor) > 15) : seed.lfo.depth > 0 && (abs(s.lfo.rate - seed.lfo.rate) > 1 || abs(s.lfo.depth - seed.lfo.depth) > 15)) i++;
            last = s;
        }
        if (n_ > 1 && take % 9 == 0 && lane == 2) printf("    %d: env %d %d %d %d > %d %d %d %d, lfo %d %d %d > %d %d %d\n", k, seed.env.attack, seed.env.hold, seed.env.fade, seed.env.floor, s.env.attack, s.env.hold, s.env.fade, s.env.floor, seed.lfo.rate, seed.lfo.depth, seed.lfo.shape, s.lfo.rate, s.lfo.depth, s.lfo.shape);
        tn_do(&c, O_UNDO, 0, 0); s = now(); undone += !same(&s, &seed);
    }
    check(!still, "an envelope or an LFO thrown moves nothing else, and what the LFO moves stays");
    check(!none, "each throw of them is another"); check(!i, "within their dials, and near what was there however often");
    check(!undone, "and one step back has them as they were");
    /* into a loop with REC on, and in a solo */
    { tn_sound s; int signs = 0; go(3, KL_VOICE); bars(1.0f); hd_pick(&c, 0); hd_bars(&c, 1); hd_set_to(&c, HS_REC, 1); bars(1.1f);
      tn_do(&c, O_THROW, SG_PHRASE, 0); bars(0.2f); tn_do(&c, O_THROW, SG_PHRASE, 0); s = now(); hd_set_to(&c, HS_REC, 0);
      for (i = 0; i < HD_SIGNS; i++) signs += c.hands.s.sign[i].on && c.hands.s.sign[i].part == SG_PHRASE;
      check(signs >= 1 && c.threw[1], "with REC on it goes into the loop, and the next is of the same seed"); bars(1.0f); (void)s; }
    { tn_sound a, b; go(3, KL_VOICE); bars(1.0f); tn_do(&c, O_ALONE, KL_VOICE, 1); a = now(); tn_do(&c, O_THROW, SG_PHRASE, 0); bars(2.0f); b = now(); k = !same(&a, &b); tn_do(&c, O_UNDO, 0, 0); bars(1.0f); b = now();
      check(k && same(&a, &b), "in a solo the same, and back"); }
    /* all of it played: finite */
    for (take = i = 0; take < 36; take += 3) { go(take, 0); for (k = 0; k < 40; k++) { tn_do(&c, O_PICK, k % KL_N, 0); tn_do(&c, O_THROW, 1 + k % 3, 0); for (lane = 0; lane < 40; lane++) { int j; sk_render(&c, out, TN_CTL); for (j = 0; j < 2 * (int)TN_CTL; j++) i += !(fabsf(out[j]) <= 1.0f); } } }
    check(!i, "thrown all over while it plays: finite, and within full scale");
    printf(bad ? "%d FAILED\n" : "all well\n", bad);
    return bad != 0;
}
