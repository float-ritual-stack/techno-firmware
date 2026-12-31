/* SPDX-License-Identifier: MPL-2.0 */
/* The rule TENEMENT is held to (make sketch S=tenement runs this; a number runs that part alone): only a hand writes the take, and only the
 * dial it moved. What moves by itself, a lean, a loop, a big dial's sway, goes on top, and adds exactly nothing when it is not there. A new
 * thing that moves the sounds gets its line in here: with it off, the take plays as it is written, bit for bit. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

#define TAKES (TN_SCENES * TN_TAKES)
static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * TN_CTL];
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static uint64_t sum;
static void bars(float n)
{
    const uint32_t to = c.b.step + (uint32_t)(16.0f * n);
    while (c.b.step < to) {
        uint32_t i, w;
        sk_render(&c, out, TN_CTL);
        for (i = 0; i < 2u * TN_CTL; i++) { memcpy(&w, &out[i], 4); sum = (sum ^ w) * 1099511628211ull; }
    }
}
static void open_take(int t, int mode)
{
    memset(mem, 0, sizeof mem);
    sk_init(&c, 1u, mem);
    tn_do(&c, O_EVENT, EV_GEN + mode, 0);
    tn_do(&c, O_TAKE, t, 1);
    bars(1.25f);
    sum = 14695981039346656037ull;
}
static void leans(int lean)              /* GENERATIVE as far as it goes: everything that moves by itself */
{
    tn_do(&c, O_EVENT, EV_GEN, 0);
    c.p[P_ROAM] = TN_HERE | TN_ELSEWHERE;   /* (leaning and swaying, as before the small loops) */
    tn_do(&c, O_DIAL, P_LEAN, lean);
}
static int same(const void *a, const void *b, size_t n) { return !memcmp(a, b, n); }
static int fields_off(const tn_take *a, const tn_take *b, int *lane, int *f)   /* how many dials of the sounds differ; the last of them */
{
    int l, i, n = 0;
    for (l = 0; l < KL_N; l++)
        for (i = 0; i < F_N; i++)
            if (tn_field(&a->s[l], i) != tn_field(&b->s[l], i)) { n++; *lane = l; *f = i; }
    return n;
}
static int dials_off(const float *a, const float *b) { int i, n = 0; for (i = 0; i < 4; i++) n += fabsf(a[i] - b[i]) > 0.001f; return n; }
static int a_loop(int lane, int f)       /* a hand's loop over a bar of one dial */
{
    int i, v = tn_field(&c.hand.s[lane], f);
    hd_set_to(&c, HS_REC, 1);
    hd_touch(&c, 1, lane, f);
    for (i = 0; i < 16; i++) { hd_move(&c, 1, (float)(v + (i < 8 ? 3 * i : 3 * (16 - i)))); bars(0.0625f); }
    hd_lift_off(&c, 1);
    hd_set_to(&c, HS_REC, 0);
    bars(1.0f);
    return tn_moves(&c) & MV_LOOPS;
}

static void nothing_on(void)
{
    static tn_take was;
    int t, off = 0, moved = 0, far = 0;
    for (t = 0; t < TAKES; t++) {        /* what the band gets is what the take says */
        int l, i;
        open_take(t, M_NOO);
        for (l = 0; l < 4; l++) tn_do(&c, O_DIAL, l, 50);
        for (l = 0; l < KL_N; l++) { c.hand.s[l].lfo.depth = 0; c.p[P_WANDER] = c.p[P_REACT] = 0; }
        was = c.hand;
        bars(6.0f);
        moved += !same(&was, &c.hand, sizeof was);
        for (l = 0; l < KL_N; l++) {
            const tn_sound *s = &c.hand.s[l];
            const k_cut *k = &K_CUT[s->cut];
            int over = 0;
            if (k->voice == KV_METAL || tn_station(&c)) continue;   /* (the pipes are as they were picked by ear: METAL, below; the hall has rules of its own) */
            for (i = 0; i < K_PROPS; i++) over |= s->v[i] > k->v[i];   /* (over what the preset has, a dial reaches further than the kit's own) */
            for (i = 0; i < K_PROPS && !over; i++) {
                const float d = fabsf(c.b.lane[l].v[i] - (float)s->v[i]);
                if (!l && i == KK_DRIVE) continue;   /* (the floor is never a bare sine) */
                if (d > 0.5f + 0.01f * fabsf((float)s->v[i])) { far++; if (far < 8) printf("     take %d %s %s: written %d, plays %.1f\n", t, k->name, tn_prop_of(k->voice, i)->label, s->v[i], (double)c.b.lane[l].v[i]); }
            }
        }
        off += tn_moves(&c) & MV_LOOPS;
    }
    check(!off && !moved, "nothing on: six bars and the take is as it was, to the byte");
    check(!far, "and what is written on its dials is what plays");
}

static void metal(void)
{
    static const float IS[K_PROPS] = { 6, 337, 194, 0, 98, 4, 200, -96 };   /* BOILER's, the reference lf1m picked by ear, 2026-12-29 */
    float a[K_PROPS] = { 0 };
    int i, n = 0, ok = 1;
    open_take(9, M_NOO);
    bars(1.0f);
    for (; c.b.step < 16u * 8u; n++) { bars(0.0625f); for (i = 0; i < K_PROPS; i++) a[i] += c.b.lane[KL_METAL].v[i]; }
    for (i = 0; i < K_PROPS; i++) { a[i] /= (float)n; ok &= fabsf(a[i] - IS[i]) < 1.0f + 0.03f * fabsf(IS[i]); }
    if (!ok) for (i = 0; i < K_PROPS; i++) printf("     %s %.1f, was picked at %.0f\n", tn_prop_of(KV_METAL, i)->label, (double)a[i], (double)IS[i]);
    check(ok, "METAL is as it was picked");
}

static void loops_off(void)
{
    static tn_take was;
    uint64_t bare;
    int t, i, heard = 1, wrote = 0, back = 1, had = 1, l, f;
    for (t = 1; t < TAKES; t += 7) {     /* a loop comes and goes: what is left is the take */
        open_take(t, M_NOO); was = c.hand;
        had &= !!a_loop(KL_VOICE, F_V0 + 1);
        wrote += fields_off(&was, &c.hand, &l, &f);
        hd_set_to(&c, HS_WAIT, 1); bars(1.0f);
        for (i = 0; i < K_PROPS; i++) back &= c.shown[KL_VOICE][i] == (float)was.s[KL_VOICE].v[i];
        hd_set_to(&c, HS_WAIT, 0); bars(1.0f);
        tn_do(&c, O_LOOP, HO_WIPE, 0); bars(1.0f);
        for (i = 0; i < K_PROPS; i++) back &= c.shown[KL_VOICE][i] == (float)was.s[KL_VOICE].v[i];
        wrote += fields_off(&was, &c.hand, &l, &f);
    }
    check(had && !wrote, "a loop writes nothing in the take");
    check(back, "paused or wiped, the dial is where the take has it");
    for (t = 2; t < TAKES; t += 9) {     /* what is not a change changes nothing */
        open_take(t, M_NOO); bars(8.0f); bare = sum;
        open_take(t, M_NOO); was = c.hand;
        for (l = 0; l < 4; l++) {
            tn_do(&c, O_DIAL, l, c.p[l]);
            tn_do(&c, O_FIELD, F_V0 + l, tn_field(&c.hand.s[c.picked], F_V0 + l));
            tn_do(&c, O_DIAL, P_LEVEL + l, c.hand.s[l].level);
            hd_set_to(&c, HS_WAIT, 1); hd_set_to(&c, HS_WAIT, 0);
        }
        bars(8.0f);
        heard &= bare == sum && same(&was, &c.hand, sizeof was);
    }
    check(heard, "a dial put where it is, the loops paused and let go with none there: bit for bit the same");
}

/* A loop turned down to nothing, or that skips every step, or that luck never picks, is not there: bit for bit. The dots go home without a trace. */
static void nudges(void)
{
    static tn_take was;
    static const char *const WHAT[4] = { "AMOUNT at 0", "every step skipped", "CHANCE at 0", "sent home" };
    int off[4] = { 0, 0, 0, 0 }, wrote = 0, heard = 0, t, k;
    for (t = 0; t < TAKES; t += 5) {
        uint64_t bare;
        open_take(t, M_NOO); bars(1.0f); bars(8.0f); bare = sum;
        for (k = 0; k < 5; k++) {
            open_take(t, M_NOO); was = c.hand;
            if (k == 0) hd_set_to(&c, HS_PULL, 0);
            if (k == 1) hd_hole(&c, 0, 16 * HD_BARS, 1);
            if (k == 2) hd_set_to(&c, HS_CHANCE, 0);
            bars(1.0f);                  /* (what goes while it is heard goes over a moment) */
            hd_here(&c, 1, c.p[1] > 50 ? 5.0f : 95.0f);
            if (k == 3) hd_home(&c, -1);
            bars(8.0f);
            if (k < 4) off[k] += sum != bare; else heard += sum != bare;
            wrote += !same(&was, &c.hand, sizeof was);
        }
    }
    for (k = 0; k < 4; k++) { char s[64]; sprintf(s, "%s: the preset, bit for bit", WHAT[k]); check(!off[k], s); }
    check(heard > 5, "and with all of it, the loop is heard");
    check(!wrote, "none of it writes in the take");
}

static void modes(void)
{
    static tn_take was;
    float v[KL_N][K_PROPS];
    int dial[4], t, k, l, i, f, wrote = 0, big = 0, mute = 0, jump = 0, leant = 0;
    for (t = 0; t < TAKES; t += 5) {
        open_take(t, M_NOO);
        was = c.hand; for (l = 0; l < 4; l++) dial[l] = c.p[l];
        tn_do(&c, O_MUTE, KL_AIR, 0); k = c.mute;
        for (int visit = 0; visit < 6; visit++) {
            leans(45); bars(2.5f);
            for (l = 0; l < KL_N; l++) { leant += c.d[l].lean > 0.0f; memcpy(v[l], c.shown[l], sizeof v[l]); }
            tn_do(&c, O_EVENT, visit & 1 ? EV_PER : EV_NOO, 0);
            sk_render(&c, out, TN_CTL);
            for (l = 0; l < KL_N; l++) for (i = 0; i < K_PROPS; i++) {
                const k_prop *q = tn_prop_of(K_CUT[tn_heard(&c, l)->cut].voice, i);
                jump += fabsf(c.shown[l][i] - v[l][i]) > 1.0f + 0.02f * (float)(q->hi - q->lo);
            }
            wrote += fields_off(&was, &c.hand, &l, &f);
            for (l = 0; l < 4; l++) big += c.p[l] != dial[l];
            mute += c.mute != k;
            bars(0.5f);
        }
    }
    check(leant > 0, "GENERATIVE leans, or this says nothing");
    check(!wrote, "in and out of GENERATIVE six times: not a dial of the take has moved");
    check(!big, "nor one of the four big ones");
    check(!mute, "and what was off is off");
    check(!jump, "nothing jumps at the switch");
    if (wrote || big || mute || jump) printf("     %d dials, %d big, %d mutes, %d jumps\n", wrote, big, mute, jump);
}

static void one_dial(void)
{
    static tn_take was, kept;
    static const int8_t TURN[] = { F_V0 + 1, F_LEVEL, F_V0, F_NEAR };
    int n, l = 0, f = 0, i, one = 1, from = 1, others = 1, keep = 1;
    for (n = 0; n < 12; n++) {
        const int lane = KL_LOW + n % 5, turn = TURN[n % 4];
        int v, dirty;
        float o[K_PROPS];
        open_take(3 * n, M_NOO); leans(80); bars(20.0f);
        if (c.d[lane].has || (turn == F_FADE && c.hand.s[lane].env.floor >= 100)) continue;
        tn_do(&c, O_PICK, lane, 0); bars(0.1f);
        was = c.hand; memcpy(o, c.shown[lane], sizeof o);
        { tn_sound now; tn_now(&c, lane, &now); v = tn_field(&now, turn); }
        hd_touch(&c, 1, lane, turn); hd_move(&c, 1, (float)v); sk_render(&c, out, TN_CTL);
        one &= !fields_off(&was, &c.hand, &l, &f);   /* a finger that has not moved */
        hd_move(&c, 1, (float)(v > 20 ? v - 5 : v + 5)); sk_render(&c, out, TN_CTL); hd_lift_off(&c, 1);
        dirty = fields_off(&was, &c.hand, &l, &f);
        one &= dirty <= 1 && (!dirty || (l == lane && f == turn));
        from &= abs(tn_field(&c.hand.s[lane], turn) - (v > 20 ? v - 5 : v + 5)) <= 1;
        for (i = 0; i < K_PROPS; i++)
            if (F_V0 + i != turn) others &= fabsf(c.shown[lane][i] - o[i]) <= 1.0f + 0.01f * fabsf(o[i]);
        tn_caught(&c, &kept);
        for (i = 0; i < K_PROPS; i++) keep &= fabsf((float)kept.s[lane].v[i] - c.shown[lane][i]) <= 1.0f;
       
    }
    check(one, "a hand on one dial of a sound that leans: that one is written, and no other");
    check(from, "from where it was heard");
    check(others, "and the rest goes on leaning as it was");
    check(keep, "KEEP has what is heard");
}

static void undo(void)
{
    static tn_take was;
    float dial[4];
    int t, l = 0, f = 0, ok = 1, big = 1, note = 1;
    for (t = 0; t < TAKES; t += 6) {
        open_take(t, M_NOO); was = c.hand; memcpy(dial, c.dial, sizeof dial);
        leans(60); bars(12.0f); tn_do(&c, O_EVENT, EV_NOO, 0); bars(1.0f);
        tn_do(&c, O_UNDO, 0, 0); bars(1.0f);
        ok &= !fields_off(&was, &c.hand, &l, &f);
        for (l = 0; l < KL_N; l++) for (f = 0; f < K_PROPS; f++) ok &= c.shown[l][f] == (float)was.s[l].v[f];
        big &= !dials_off(dial, c.dial);
        for (l = 0; l < 4; l++) big &= tn_dial(&c, l) == (int)(dial[l] + 0.5f);
        for (l = 0; l < 2 && !(c.mute >> KL_AIR & 1); l++) tn_do(&c, O_MUTE, KL_AIR, 0);   /* (one that waited comes first) */
        tn_do(&c, O_PICK, KL_AIR, 0); tn_do(&c, O_NOTE, 0, 0); tn_do(&c, O_DIAL, P_LEVEL + KL_AIR, c.hand.s[KL_AIR].level); bars(0.5f);
        note &= c.mute >> KL_AIR & 1;
    }
    check(ok, "UNDO after GENERATIVE: the sounds as they were before it");
    check(big, "and the four big dials");
    check(note, "a sound that is off stays off: a note on it, or its level put where it is, does not bring it back");
}

static void hands(void)
{
    int t, l, i, wrong = 0, n = 0, let = 1;
    for (t = 0; t < TAKES; t++) {        /* an FM-1 dial, one step down */
        open_take(t, M_NOO);
        for (l = 0; l < KL_N; l++) for (i = 0; i < K_PROPS; i++) {
            const int v = tn_field(&c.hand.s[l], F_V0 + i);
            int lo, hi;
            tn_ends(&c.hand.s[l], F_V0 + i, &lo, &hi);
            if (v <= lo + 2) continue;
            tn_do(&c, O_HAND, l * 64 + F_V0 + i, -2);
            wrong += tn_field(&c.hand.s[l], F_V0 + i) != (v < hi ? v : hi) - 2; n++;
            sk_render(&c, out, TN_CTL);
        }
    }
    check(!wrong, "every dial of every take, two down: two down");
    if (wrong) printf("     %d of %d\n", wrong, n);
    open_take(36, M_NOO); tn_do(&c, O_PICK, KL_DUST, 0); tn_do(&c, O_FIELD, F_V0 + 1, tn_field(&c.hand.s[KL_DUST], F_V0 + 1) - 5);
    bars(1.0f); let &= c.lead != 0; bars(20.0f); let &= c.lead == 0 && c.hush == 0.0f;
    check(let, "what was turned is in front for some bars, and then it is mixed as it is written");
}

static void jobs_do(void)                /* JOBS, and each sound's own ECHO and ROOM: on top of the take, and at 0 nothing at all */
{
    static tn_take was;
    uint64_t bare;
    int t, l, moved = 0, none = 1, turned = 1, pipes = 1, alone = 1, sent = 1, wet = 1;
    float least = 1.0f, most = 0.0f;
    for (t = 0; t < TAKES; t++) {
        open_take(t, M_NOO); was = c.hand;
        tn_do(&c, O_DIAL, P_JOBS, 100); bars(4.0f);
        moved += !same(&was, &c.hand, sizeof was);
        if (tn_station(&c)) continue;
        pipes &= c.b.lane[KL_METAL].to_echo == 1.0f && c.b.lane[KL_METAL].to_room == 1.0f;
        tn_do(&c, O_ALONE, KL_VOICE, 1); bars(8.0f);
        alone &= fabsf(c.b.lane[KL_VOICE].to_echo - 1.0f) < 0.02f && fabsf(c.b.lane[KL_VOICE].to_room - 1.0f) < 0.02f;
        wet &= c.b.space.part_to == 1.0f;
        tn_do(&c, O_DIAL, P_JOBS, 0); tn_do(&c, O_ALONE, KL_VOICE, 0); bars(1.0f);
        wet &= c.b.space.part_to == 1.0f;
        for (l = 0; l < KL_N; l++) none &= fabsf(c.b.lane[l].to_echo - 1.0f) < 1e-3f && fabsf(c.b.lane[l].to_room - 1.0f) < 1e-3f;
    }
    check(!moved, "JOBS all the way up writes nothing in the take");
    check(none, "at 0 every sound sends what it sent");
    check(pipes, "METAL's echo and room are its own at any JOBS");
    check(alone, "a sound by itself has all of its echo and room");
    check(wet, "nor does the echo or the room make way for it, nor for anything at 0");
    open_take(29, M_NOO); bars(8.0f);    /* LONG DROP */
    for (l = 0; l < 5000; l++) {         /* (looked at often: a dip is shorter than a 16th) */
        sk_render(&c, out, TN_CTL);
        least = c.b.space.part < least ? c.b.space.part : least; most = c.b.space.part > most ? c.b.space.part : most;
    }
    check(least < 0.6f && most > 0.9f, "LONG DROP's echo and room step back for a hit, and come back");
    for (t = 3; t < TAKES; t += 11) {
        open_take(t, M_NOO); tn_do(&c, O_DIAL, P_JOBS, 0); bars(4.0f); bare = sum;
        open_take(t, M_NOO); tn_do(&c, O_DIAL, P_JOBS, 0); tn_do(&c, O_PICK, KL_VOICE, 0); tn_do(&c, O_FIELD, F_ECHO, 0); tn_do(&c, O_FIELD, F_ROOM, 0); bars(4.0f);
        turned &= bare == sum;
        tn_do(&c, O_FIELD, F_ECHO, -100); tn_do(&c, O_FIELD, F_ROOM, 100); bars(2.0f);
        sent &= c.b.lane[KL_VOICE].to_echo < 0.01f && fabsf(c.b.lane[KL_VOICE].to_room - 4.0f) < 0.05f && fabsf(c.b.lane[KL_AIR].to_echo - 1.0f) < 1e-3f;
        tn_do(&c, O_DIAL, P_JOBS, 50);
    }
    check(turned, "ECHO and ROOM at 0: bit for bit as written");
    check(sent, "turned, they are that sound's and nobody else's");
    {                                    /* two that would start together take turns: only in GENERATIVE, never METAL, never the same one twice in a row, and never in the take */
        int lets = 0, pipe = 0, noodle = 0, mode, i;
        moved = 0;
        for (mode = 0; mode < 2; mode++)
            for (t = 4; t < TAKES; t += 5) {
                open_take(t, mode ? M_NOO : M_GEN); was = c.hand;
                tn_do(&c, O_DIAL, P_JOBS, 100);
                for (i = 0; i < 16 * 16; i++) {
                    bars(0.0625f);
                    sk_render(&c, out, TN_CTL); sk_render(&c, out, TN_CTL);
                    pipe += c.lets[KL_METAL] != 0;
                    for (l = 0; l < KL_N; l++) *(mode ? &noodle : &lets) += c.let_step == c.b.step && c.lets[l];
                }
                moved += !same(&was, &c.hand, sizeof was);
            }
        check(lets > 20 && !pipe, "in GENERATIVE two that clash take turns, and METAL gives way to nobody");
        check(!noodle, "in NOODLE a pattern plays as it is written");
        check(!moved, "and none of it is written in the take");
    }
}

static float dust_alone(int cut, int length, int grains, int vary)   /* dB, of DUST by itself. Under 0: as the preset has it */
{
    double e = 0.0;
    uint32_t to, i;
    open_take(4, M_NOO);
    tn_do(&c, O_PICK, KL_DUST, 0); tn_do(&c, O_CUT, cut, 0); tn_do(&c, O_ALONE, KL_DUST, 1);
    if (length) { tn_do(&c, O_FIELD, F_V0 + KY_LENGTH, length); tn_do(&c, O_FIELD, F_V0 + KY_GRAINS, grains); tn_do(&c, O_FIELD, F_V0 + KY_VARY, vary); }
    bars(2.0f);
    for (to = c.b.step + 128u; c.b.step < to;) { sk_render(&c, out, TN_CTL); for (i = 0; i < 2u * TN_CTL; i++) e += out[i] * out[i]; }
    return 10.0f * log10f((float)e + 1e-9f);
}
static void dust(void)                   /* SMEAR's hats bent by hand: another sound, not a louder one. A preset itself: exactly as written */
{
    int i, j, k, as_is = 1, n = 0, m = 0, t;
    float most = -99.0f;
    for (i = 0; i < K_CUTS; i++) {
        if (K_CUT[i].voice != KV_HISS) continue;
        k = K_CUT[i].v[KY_LENGTH] > 40;  /* (LONG DROP is 30 ms of nearly nothing: five times that is another thing) */
        if (k) {
            const float was = dust_alone(i, 0, 0, 0), a = dust_alone(i, 5 * K_CUT[i].v[KY_LENGTH], K_CUT[i].v[KY_GRAINS], K_CUT[i].v[KY_VARY]) - was,
                        b = dust_alone(i, K_CUT[i].v[KY_LENGTH], -67, 23) - was;
            printf("     %-13s five times as long %+.1f dB, drops all alike %+.1f dB\n", K_CUT[i].name, (double)a, (double)b);
            most = fmaxf(most, fmaxf(a, b)); n++;
        }
    }
    for (t = 0; t < TAKES; t++)
        for (j = -2; j < TN_BENDS; j++) {    /* the take, its cut, and the bends there are of any */
            if (j >= 0 && K_CUT[TN_BEND[j].o.cut].voice != KV_HISS) continue;
            open_take(t, M_NOO);
            if (K_CUT[c.hand.s[KL_DUST].cut].voice != KV_HISS) break;
            tn_do(&c, O_PICK, KL_DUST, 0);
            if (j > -2) tn_do(&c, O_CUT, j < 0 ? c.hand.s[KL_DUST].cut : 200 + j, 0);
            bars(1.0f);
            as_is &= c.b.lane[KL_DUST].gain == k_gain(0.1f * (float)K_CUT[c.hand.s[KL_DUST].cut].db) * 1.6f;
            m++;
        }
    check(as_is && m > 40, "everything written for the dust is as loud as it was written, to the bit");
    check(n > 5 && most < 5.0f, "one made longer, or into drops, is no whistle over it");
}

/* The small loops GENERATIVE and COFFEE TABLE play by themselves (nudges.h): on top, home again, nothing written, and nothing at all when they are off */
static uint64_t runs(int t, int mode, int from, int far, float n)
{
    memset(mem, 0, sizeof mem);
    sk_init(&c, 1u, mem);
    c.p[P_ROAM] = (int16_t)from; c.p[P_LEAN] = (int16_t)far; c.p[P_OFTEN] = 0;
    tn_do(&c, O_EVENT, EV_GEN + mode, 0);
    tn_do(&c, O_TAKE, t, 1);
    sum = 14695981039346656037ull;
    bars(n);
    return sum;
}
static void small(void)
{
    static tn_take was;
    static hd_set loops;
    int t, i, off = 1, on = 0, wrote = 0, kick = 0, kept = 1, borrowed = 0, at, stays = 1, home = 0, n = 0, bare = 1, quiet = 1;
    for (t = 1; t < TAKES; t += 7) {
        const int mode = t & 1 ? M_GEN : M_TAB, all = TN_YOURS | TN_ITS;
        const uint64_t none = runs(t, mode, 0, 55, 9.0f);
        for (i = 0; i < 4; i++) bare &= fabsf(c.sway[i]) < 0.001f && fabsf(c.dial[i] - (float)c.p[i]) < 0.01f;
        for (i = 0; i < KL_N; i++) bare &= c.d[i].lean < 0.0001f;
        if (!bare) for (i = 0; i < 6; i++) printf("     take %d: sway %.4f dial %.4f/%d lean %.4f\n", t, (double)c.sway[i & 3], (double)c.dial[i & 3], c.p[i & 3], (double)c.d[i].lean);
        off &= runs(t, mode, all, 0, 9.0f) == none;
        on += runs(t, mode, all, 55, 9.0f) != none;
        was = c.hand;
        for (i = 0; i < 16 * 28; i++) {
            int k, any = 0;
            bars(0.0625f);
            for (k = 0; k < HD_OUTS; k++) if (c.hands.out[k].used) { kick |= c.hands.out[k].lane == 0; any |= fabsf(c.hands.out[k].now) > 0.03f; }
            home += !any; n++;
        }
        wrote += !same(&was, &c.hand, sizeof was);
        tn_do(&c, O_STAY, 1, 0); at = c.small.at;
        for (i = 0; i < 12; i++) { bars(1.0f); stays &= c.small.at == at; }
        tn_do(&c, O_EVENT, EV_NOO, 0); bars(1.0f);
        for (i = 0; i < HD_OUTS; i++) quiet &= !c.hands.out[i].used;
    }
    check(bare, "FROM is nowhere: no lean, no sway, the dials where the preset has them");
    check(off, "how far, at home: bit for bit as with none of them");
    check(on == (TAKES + 5) / 7, "in the middle they are heard, in every take tried");
    check(!wrote && !kick, "and write nothing in the take, and leave the kick alone");
    check(stays, "STAY: it is the same four bars, over and over");
    check(quiet, "NOODLE: they are home within a bar");
    printf("     home %d%% of the time\n", 100 * home / n);
    check(home * 100 / n > 45 && home * 100 / n < 92, "more often home than away, and not always");
    for (t = 2; t < TAKES; t += 9) {     /* a loop of theirs that is not playing just now: borrowed, softer, and as it was */
        float most = 0.0f;
        open_take(t, M_NOO); a_loop(KL_VOICE, F_V0 + 1);
        c.hands.s.loop[0].kind = HL_ONCE; bars(4.0f);   /* (it waits to be asked) */
        loops = c.hands.s;
        tn_do(&c, O_EVENT, EV_GEN, 0); c.p[P_ROAM] = TN_YOURS; c.p[P_OFTEN] = 0;
        for (i = 0; i < 16 * 24; i++) { int k; bars(0.0625f); borrowed |= tn_small(&c, KL_VOICE) == 1; for (k = 0; k < HD_OUTS; k++) if (c.hands.out[k].used) most = fmaxf(most, fabsf(c.hands.out[k].now)); }
        kept &= same(loops.layer, c.hands.s.layer, sizeof loops.layer) && same(loops.loop, c.hands.s.loop, sizeof loops.loop) && same(loops.nudge, c.hands.s.nudge, sizeof loops.nudge);
        if (most > 0.75f) printf("     take %d: as far as %.2f\n", t, (double)most);
    }
    check(borrowed && kept, "one of their own loops passes, and is as they made it");
}
/* the four that say how the small loops go: those go on under the hand (lf1m's session of 2026-12-30: 42 of 57 seconds of GENERATIVE with them waiting) */
static void their_dials(void)
{
    static const int DIAL[4] = { P_LEAN, P_FULL, P_OFTEN, P_ROAM };
    int m, d, i, on = 1, there = 1, as_was = 1, pads = 1, off = 1, swift = 0;
    for (m = M_GEN; m <= M_TAB; m++) for (d = 0; d < 4; d++) {
        const int p = DIAL[d], from = p == P_FULL ? 2 : p == P_ROAM ? 12 : 40, all = TN_HERE | TN_ELSEWHERE | TN_YOURS | TN_ITS;
        int rests;
        runs(12, m, all, 55, 2.0f); rests = c.state;
        for (i = 0; i < 24; i++) { tn_do(&c, O_DIAL, p, from + i % 4); on &= c.state == rests; bars(0.0625f); there &= c.small.in > 0.99f; }
        tn_do(&c, O_DIAL, 0, c.p[0] > 50 ? 20 : 80); bars(0.5f);
        pads &= c.state != rests && c.small.in <= 0.0f;
        tn_do(&c, O_DIAL, p, from + 3); tn_do(&c, O_DIAL, p, from);
        pads &= c.state != rests && c.small.in <= 0.0f;   /* (it doesn't take them out of the hand either) */
        runs(12, m, TN_HERE | TN_ELSEWHERE, 55, 2.0f);   /* no small loops in FROM: as it was before them */
        tn_do(&c, O_DIAL, p, p == P_ROAM ? TN_HERE : from + 2);
        as_was &= c.state != rests;
        runs(12, m, all, 55, 2.0f);
        tn_do(&c, O_DIAL, P_ROAM, TN_HERE); bars(0.5f);
        off &= c.small.in <= 0.0f;
    }
    runs(12, M_GEN, TN_YOURS | TN_ITS, 55, 2.0f);
    tn_do(&c, O_DIAL, P_FULL, 1); bars(8.0f);
    tn_do(&c, O_DIAL, P_FULL, 5);
    for (i = 0; i < 16 * 12 && (i < 8 || c.count); i++) { bars(0.0625f); swift++; }
    printf("     HOW MANY from 1 to 5: all there in %.1f bars\n", (double)swift / 16.0);
    check(on && there, "how far, how many, often, from: the small loops go on while they are turned");
    check(pads, "a big dial still sends them home, and those four don't fetch them back");
    check(as_was && off, "without small loops in FROM a hand on them is a hand, as before");
    check(swift < 16 * 4, "how many is answered at once all the same");
}

/* lf1m, 2026-12-31: "i touch attack, and put it back to 0 --- to me, the settings in both the screenshots are the same - so that curve should look the same" */
static float rise(int floor, int attack, int old)   /* the least that is left of any 40 ms of the kick with this attack, against none */
{
    static float e[2][256];
    float least = 9.0f;
    uint32_t n;
    int k, i;
    for (k = 0; k < 2; k++) {
        open_take(0, M_NOO); hd_set_to(&c, HS_OLD, old);
        tn_do(&c, O_PICK, KL_FLOOR, 0); tn_do(&c, O_ENV, 0, 0); tn_do(&c, O_ALONE, KL_FLOOR, 1);
        c.hand.s[KL_FLOOR].env.floor = (int16_t)floor; c.hand.s[KL_FLOOR].env.attack = (int16_t)(k ? attack : 0);
        bars(8.0f);
        for (i = 0; i < 200; i++) { e[k][i] = 0.0f; for (int j = 0; j < 14; j++) { sk_render(&c, out, TN_CTL); for (n = 0; n < 2u * TN_CTL; n++) e[k][i] += out[n] * out[n]; } }
    }
    for (i = 0; i < 200; i++) if (e[0][i] > 10.0f) least = fminf(least, e[1][i] / e[0][i]);
    return least;
}
static int first_off(const void *a, const void *b, size_t n) { size_t i = 0; while (i < n && ((const char *)a)[i] == ((const char *)b)[i]) i++; return (int)i; }
static void put_back(void)
{
    static tn_take was;
    static float band[2][KL_N][K_PROPS + 5];
    int t, l, f, i, n, one = 1, back = 1, plays = 1, loop = 1, tried = 0, waits = 1, l_ = 0, f_ = 0;
    for (t = 0; t < TAKES; t += 5) {
        for (n = 0; n < 2; n++) {        /* a turn there and back, and one that never was */
            open_take(t, M_NOO); was = c.hand;
            for (l = 0; l < KL_N; l++) {
                tn_do(&c, O_PICK, l, 0);
                if (l & 1) { tn_do(&c, O_ENV, 0, 0); tn_do(&c, O_LFO, 0, 0); }   /* (AS MADE and OFF: the ones that used to wake) */
                was = c.hand;
                for (f = 0; f < F_N && n; f++) {
                    int lo, hi, v = tn_field(&c.hand.s[l], f), off;
                    if (f == F_NAME || f == F_STUCK) continue;   /* (a train's: another name is another pattern) */
                    tn_ends(&c.hand.s[l], f, &lo, &hi);
                    if (v < lo || v > hi || lo == hi) continue;
                    tn_do(&c, O_FIELD, f, v > (lo + hi) / 2 ? lo : hi); bars(0.0625f);
                    off = fields_off(&was, &c.hand, &l_, &f_);
                    if (off > 1 || (off && (l_ != l || f_ != f))) { if (one) printf("     take %d, sound %d, dial %d moved %d, dial %d too\n", t, l, f, l_, f_); one = 0; }
                    tn_do(&c, O_FIELD, f, v); tried++;
                    if (f == F_TO && tn_field(&was.s[l], f) == tn_field(&c.hand.s[l], f)) c.hand.s[l].lfo.to = was.s[l].lfo.to;   /* (METAL keeps "its tone" and "its note" apart, and they are one dial) */
                    if (!same(was.s, c.hand.s, sizeof was.s)) { if (back) printf("     take %d, sound %d, dial %d is not back (byte %d)\n", t, l, f, first_off(&was, &c.hand, sizeof was)); back = 0; c.hand = was; }   /* (one that waited has come in: that is not a dial) */
                }
            }
            while (c.b.step < 16u * 80u) bars(0.0625f);
            for (l = 0; l < KL_N; l++) {
                const k_shape *e = &c.b.lane[l].env;
                for (i = 0; i < K_PROPS; i++) band[n][l][i] = c.hand.s[l].lfo.depth ? 0.0f : c.b.lane[l].v[i];
                band[n][l][K_PROPS] = e->attack; band[n][l][K_PROPS + 1] = e->hold; band[n][l][K_PROPS + 2] = e->fade; band[n][l][K_PROPS + 3] = e->floor; band[n][l][K_PROPS + 4] = e->dip;
            }
        }
        for (l = 0; l < KL_N; l++) for (i = 0; i < K_PROPS + 5; i++) if (fabsf(band[0][l][i] - band[1][l][i]) > 0.5f + 0.01f * fabsf(band[0][l][i])) { if (plays) printf("     take %d, sound %d, %d plays %.2f, was %.2f\n", t, l, i, (double)band[1][l][i], (double)band[0][l][i]); plays = 0; }
    }
    check(one && tried > 500, "a hand on a dial, whichever it is: that one moves, and no other");
    check(back, "put back where it was, the sound is as it was, to the byte");
    check(plays, "and so is what the band gets");
    for (l = 0; l < KL_N; l++) {         /* the same with a loop, and with a finger that goes over what plays */
        tn_sound s;
        open_take(4, M_NOO); tn_do(&c, O_PICK, l, 0); tn_do(&c, O_ENV, 0, 0); tn_do(&c, O_LFO, 0, 0); bars(0.5f);
        a_loop(l, F_ATTACK);
        for (i = 0; i < 64; i++) { bars(0.0625f); hd_heard(&c, l, &s); loop &= s.env.hold == 0 && s.env.fade == 20 && s.env.floor == 100; }
    }
    check(loop, "a loop with ATTACK in it moves ATTACK");
    { const float a = rise(100, 120, 0), b = rise(60, 120, 0), z = rise(100, 120, 1); printf("     what is left of the kick's front: %.3f at SUSTAIN 100, %.3f at 60; as it was before: %.3f\n", (double)a, (double)b, (double)z);
      check(a < 0.1f && b < 0.3f, "ATTACK is heard at any SUSTAIN");
      check(z > 0.99f, "and the old way it was not"); }
    open_take(4, M_NOO); hd_set_to(&c, HS_OLD, 1); tn_do(&c, O_PICK, KL_LOW, 0); tn_do(&c, O_ENV, 0, 0); tn_do(&c, O_FIELD, F_ATTACK, 100);
    check(c.hand.s[KL_LOW].env.floor == 0 && c.hand.s[KL_LOW].env.fade == 300, "a session from before is played as it was");
    for (n = 0; n < 2; n++) {            /* and so is a loop from before, on a page of today */
        tn_sound s; int woke = 0;
        static hd_set k;
        open_take(4, M_NOO); hd_set_to(&c, HS_OLD, !n); tn_do(&c, O_PICK, KL_VOICE, 0); tn_do(&c, O_ENV, 0, 0); a_loop(KL_VOICE, F_ATTACK);
        k = *hd_kept(&c); hd_set_to(&c, HS_OLD, 0); c.hands.s = k; hd_back(&c, 1);
        for (i = 0; i < 32; i++) { bars(0.0625f); hd_heard(&c, KL_VOICE, &s); woke += s.env.floor < 100; }
        waits &= n ? !woke : woke > 16;
    }
    check(waits, "a loop recorded then goes on as it was; one of today moves its own dial");
}

int main(int argc, char **argv)
{
    static void (*const PART[])(void) = { nothing_on, metal, loops_off, nudges, modes, one_dial, undo, hands, jobs_do, dust, small, their_dials, put_back };
    int i, only = argc > 1 ? atoi(argv[1]) : -1;
    for (i = 0; i < (int)(sizeof PART / sizeof PART[0]); i++)
        if (only < 0 || only == i) PART[i]();
    printf(bad ? "%d FAILED\n" : "the take is a hand's\n", bad);
    return bad != 0;
}
