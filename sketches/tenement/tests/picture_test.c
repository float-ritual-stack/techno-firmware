/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's machine, tested (make sketch S=tenement builds and runs a file of this name): every state with every event; the diary; that a
 * mode is left with the sound as it was heard; that undo is undo; that every preset of every voice makes a sound; the loops of the dials. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * TN_CTL];
static int bad, broken;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static float go(int looks)               /* and how loud the loudest of it was */
{
    float most = 0.0f;
    uint32_t i;
    while (looks-- > 0) {
        sk_render(&c, out, TN_CTL);
        for (i = 0; i < 2u * TN_CTL; i++)
{
            if (!(out[i] - out[i] == 0.0f)) broken = 1;   /* NaN or infinity */
            most = out[i] > most ? out[i] : -out[i] > most ? -out[i] : most;
        }
    }
    return most;
}
static int one_line(void)               /* to just after the next 8-bar line; and how many bars that was */
{
    uint32_t from = c.b.step, at = c.b.step / 128u;
    while (c.b.step / 128u == at) sk_render(&c, out, TN_CTL);
    sk_render(&c, out, TN_CTL);
    return (int)((c.b.step - from) / 16u);
}
static void fresh(void) { sk_init(&c, 1u, mem); go(400); }

/* the kick alone, as a small speaker has it: how loud each octave from 125 Hz up is, in the hit's front, its body and its tail */
#define OCTS 7
#define PARTS 4
static void hear_kick(int cut, int f, int v, float g[OCTS][PARTS])
{
    static const int END[PARTS] = { 500, 2200, 7000, 20000 };
    float x1[OCTS] = { 0 }, x2[OCTS] = { 0 }, y1[OCTS] = { 0 }, y2[OCTS] = { 0 };
    int i, q, p, n, at = 1 << 28;
    uint32_t hits;
    fresh();
    tn_do(&c, O_EVENT, EV_NOO, 0);
    tn_do(&c, O_PICK, KL_FLOOR, 0);
    tn_do(&c, O_CUT, cut, 0);
    tn_do(&c, O_ALONE, KL_FLOOR, 0);
    if (f == F_HOLD || f == F_FADE)      /* (they need less SUSTAIN, and say so) */
        tn_do(&c, O_FIELD, F_FLOOR, 0);
    if (f >= 0)
        tn_do(&c, O_FIELD, f, v);
    go(400);
    memset(g, 0, sizeof(float) * OCTS * PARTS);
    hits = c.b.lane[KL_FLOOR].hits;
    for (n = 0; n < 500; n++) {          /* two kicks or three */
        go(1);
        if (c.b.lane[KL_FLOOR].hits != hits) {
            hits = c.b.lane[KL_FLOOR].hits;
            at = 0;
        }
        for (i = 0; i < (int)TN_CTL; i++, at++) {
            for (p = 0; p < PARTS && at >= END[p]; p++) { }
            for (q = 0; q < OCTS; q++) {
                float w = 6.2831853f * 125.0f * (float)(1 << q) / 44100.0f, a = 0.35f * sinf(w), x = out[2 * i];
                float y = (a * (x - x2[q]) + 2.0f * cosf(w) * y1[q] - (1.0f - a) * y2[q]) / (1.0f + a);
                x2[q] = x1[q]; x1[q] = x; y2[q] = y1[q]; y1[q] = y;
                if (p < PARTS)
                    g[q][p] += y * y;
            }
        }
    }
}
static float apart(float a[OCTS][PARTS], float b[OCTS][PARTS])   /* dB, where they are furthest apart: 3 is plain to hear */
{
    static const float EAR[OCTS] = { -16.0f, -9.0f, -3.0f, 0.0f, 1.0f, 1.0f, -1.0f };
    float top = -200.0f, most = 0.0f, x[2];
    int q, p, k, go_;
    for (go_ = 0; go_ < 2; go_++)
        for (q = 0; q < OCTS; q++)
            for (p = 0; p < PARTS; p++) {
                for (k = 0; k < 2; k++) {
                    x[k] = 10.0f * log10f((k ? b : a)[q][p] + 1e-9f) + EAR[q];
                    if (!go_) top = x[k] > top ? x[k] : top;
                    else x[k] = x[k] > top - 35.0f ? x[k] : top - 35.0f;
                }
                if (go_) most = fabsf(x[0] - x[1]) > most ? fabsf(x[0] - x[1]) : most;
            }
    return most;
}

/* does this voice read prop p while it rings, or only as it is struck? One and the same hit, run on with p where it was and with p turned */
static int only_struck(int voice, int p)
{
    static float line_[2][K_TICK], out_[4][K_TICK];
    const k_voice *w = &K_VOICE[voice];
    const k_prop *q = tn_prop_of(voice, p);
    int k, i, t;
    for (k = 0; k < K_CUTS; k++) {
        k_state a, b;
        k_env e;
        k_hit h = { .vel = 1.0f, .hz = 87.3f, .len = 8000.0f, .n = 1, .root = 87.3f };
        float va[K_PROPS], vb[K_PROPS], far = 0.35f * (float)(q->hi - q->lo);
        if (K_CUT[k].voice != voice)
            continue;
        memset(&a, 0, sizeof a);
        memset(&e, 0, sizeof e);
        e.floor = line_[0]; e.wet = line_[1]; e.open = 1.0f;
#ifdef K_STEPS
        e.bend = 1.0f;                   /* (no slide on its way: at 0 every note stands at 0 Hz and nothing is heard) */
#endif
        for (i = 0; i < K_PROPS; i++)
            va[i] = vb[i] = (float)K_CUT[k].v[i];
        vb[p] += va[p] + far > (float)q->hi ? -far : far;
        w->strike(&a, va, &e, &h);
        b = a;
        for (t = 0; t < 900; t++) {
            memset(out_, 0, sizeof out_);
            w->run(&a, va, &e, out_[0], out_[1], K_TICK);
            w->run(&b, vb, &e, out_[2], out_[3], K_TICK);
            for (i = 0; i < (int)K_TICK; i++)
                if (fabsf(out_[0][i] - out_[2][i]) > 1e-5f)
                    return 0;
        }
    }
    return 1;
}

/* lf1m, 2026-12-29: "is it possible to set 'off for now' myself?" */
static int plays_(int l) { return c.d[l].on && !(c.mute >> l & 1); }
static void outs(void)
{
    int s, l, n, bars, ok, soon, late, slow;
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    for (ok = 1, l = 0; l < KL_N; l++) {
        tn_do(&c, O_ALL, 0, 0); tn_do(&c, O_ALL, 0, 0);
        tn_do(&c, O_OUT, l, 1);
        ok &= !c.mute && !c.d[l].on && c.d[l].in == 0.0f;
        tn_do(&c, O_OUT, l, 2);
        ok &= c.mute == 1 << l;
        tn_do(&c, O_MUTE, l, 0);
        ok &= !c.mute && plays_(l) && c.d[l].in == 1.0f && !c.d[l].rests;
        tn_do(&c, O_OUT, l, 1);
        tn_do(&c, O_MUTE, l, 0);
        ok &= !c.mute && plays_(l) && c.d[l].in == 1.0f;
        tn_do(&c, O_OUT, l, 1);
        tn_do(&c, O_ALL, 0, 0);
        ok &= plays_(l);
    }
    check(ok, "out for now, off for good, and back, each of the six");
    for (s = 0, soon = 999, late = slow = 0; s < TN_SCENES; s++)   /* every scene, OFTEN as it comes or at NEVER, by turns: each of them comes back by itself, and not at once */
        for (l = 0; l < KL_N; l++) {
            n = (s + l) & 1;
            fresh();
            tn_do(&c, O_EVENT, EV_GEN, 0);
            tn_do(&c, O_TAKE, s * TN_TAKES, 0);
            go(700);
            if (n) tn_do(&c, O_DIAL, P_OFTEN, 0);
            if (!plays_(l)) tn_do(&c, O_MUTE, l, 0);
            tn_do(&c, O_OUT, l, 1);
            for (bars = 0; !plays_(l) && bars < 100; ) bars += one_line();
            soon = bars < soon ? bars : soon;
            if (l) late = bars > late ? bars : late; else slow = bars > slow ? bars : slow;
        }
    printf("    back after %d bars at the soonest, %d at the latest, the kick %d\n", soon, late, slow);
    check(soon >= 7 && late <= 48 && slow <= 17, "whatever a hand puts out for now comes back by itself, in every scene, also with OFTEN at NEVER");
    fresh();                             /* a take on its way does not undo it */
    tn_do(&c, O_EVENT, EV_GEN, 0);
    go(700);
    tn_do(&c, O_TAKE, TN_TAKES, 0);
    ok = c.land >= 0;
    tn_do(&c, O_OUT, 0, 1);
    go(300);
    check(ok && c.land < 0 && !plays_(0), "put out for now while another take is on its way, it is out in that one");
    fresh();                             /* the kick is there on the one, all of it, and what a hand switched off stays off */
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_OUT, KL_LOW, 2);
    tn_do(&c, O_OUT, 0, 1);
    while (!c.d[0].on) go(1);
    check(c.b.step % 128u == 0u && c.d[0].in == 1.0f, "the kick comes back on the one of an 8-bar line, all of it");
    for (ok = 1, bars = 0; bars < 80; bars += one_line()) ok &= c.mute >> KL_LOW & 1;
    check(ok, "and one that is off for good stays off");
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_STAY, 1, 0);
    tn_do(&c, O_OUT, 0, 1);
    for (bars = 0; bars < 48; ) bars += one_line();
    ok = !plays_(0);
    tn_do(&c, O_STAY, 0, 0);
    for (bars = 0; bars < 17; ) bars += one_line();
    check(ok && plays_(0), "STAY holds it out, and let go it comes back");
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_OUT, 0, 1);
    tn_do(&c, O_EVENT, EV_NOO, 0);
    for (bars = 0; bars < 24; ) bars += one_line();
    ok = !plays_(0);
    tn_do(&c, O_EVENT, EV_GEN, 0);
    for (bars = 0; bars < 17; ) bars += one_line();
    check(ok && plays_(0), "in NOODLE it waits for a hand, and in GENERATIVE again it comes back");
}

static void announced(void)              /* DEPARTURES: the announcer is heard now and then, whatever TANNOY, TRAFFIC and the mode say */
{
    static const int IN[2] = { 32, 34 };   /* the two takes that have one */
    int i, m, d, k, most = 0, quiet = 1, some = 1, bar = (int)(4.0f * 60.0f / 118.0f * P_SR / (float)TN_CTL);
    for (i = 0; i < 2; i++)
        for (m = EV_GEN; m <= EV_NOO; m += EV_NOO - EV_GEN)
            for (d = 0; d < 4; d++) {
                uint32_t was, all;
                int gap = 0;
                fresh();
                tn_do(&c, O_TAKE, IN[i], 0);
                go(700);
                tn_do(&c, O_EVENT, m, 0);
                tn_do(&c, O_DIAL, d & 1 ? P_BIG4 : P_BIG, d & 2 ? 100 : 40);
                tn_do(&c, O_ALL, 0, 0);
                go(10 * bar);
                all = c.b.lane[KL_VOICE].hits;
                for (k = 0; k < 8; k++) {
                    was = c.b.lane[KL_VOICE].hits;
                    go(bar);
                    gap += c.b.lane[KL_VOICE].hits - was < 2u;
                }
                all = c.b.lane[KL_VOICE].hits - all;
                most = (int)all > most ? (int)all : most;
                quiet &= gap >= 2;
                some &= all > 0;
            }
    printf("    at most %d syllables in eight bars\n", most);
    check(most <= 14 && quiet && some, "DEPARTURES: the announcer says its name and leaves a gap, with every dial and in both modes");
}

static void stays(void)                  /* STAY, BACK, AGAIN, KEEP */
{
    int i, ok;
    float most;
    const int bar = (int)(P_SR * 240.0f / 120.0f / (float)TN_CTL);
    static tn_take was, kept;
    static tn_drift d0[KL_N];
    static uint32_t adds[4][32];
    int l, laps, moved = 0, still = 1, plays, went, same = 1, other = 0;
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_DIAL, P_OFTEN, 100);
    tn_do(&c, O_DIAL, P_WANDER, 100);
    tn_do(&c, O_DIAL, P_LINGER, 0);
    go(30 * bar);
    tn_do(&c, O_STAY, 1, 0);
    go(6 * bar);                     /* (what was half done gets there) */
    for (l = 0; l < KL_N; l++) d0[l] = c.d[l];
    for (i = 0; i < 60; i++) {
        go(bar);
        for (l = 0; l < KL_N; l++)
            still &= d0[l].in == c.d[l].in && d0[l].lean == c.d[l].lean && d0[l].has == c.d[l].has && !memcmp(&d0[l].got, &c.d[l].got, sizeof c.d[l].got);
    }
    tn_do(&c, O_STAY, 0, 0);
    for (i = 0; i < 40; i++) {
        go(bar);
        for (l = 0; l < KL_N; l++)
            moved |= d0[l].in != c.d[l].in;
    }
    check(still, "STAY: for 60 bars nothing comes, goes or leans by itself");
    check(moved, "let go of, it does again");

    for (plays = l = 0; l < KL_N; l++) plays |= tn_plays(&c, l) << l;
    went = c.mark_n;
    check(went > 2 && tn_can_back(&c), "there is a way back");
    tn_do(&c, O_BACK, 1, 0);
    go(bar);
    check(c.went == 2 && c.still, "BACK: one further, and it stays there");
    tn_do(&c, O_BACK, 1, 0);
    go(bar);
    check(c.went == 3, "and one further");
    tn_do(&c, O_BACK, -1, 0);
    tn_do(&c, O_BACK, -1, 0);
    go(bar);
    for (i = l = 0; l < KL_N; l++) i |= tn_plays(&c, l) << l;
    check(!c.went && !c.still && i == plays, "the other way leads home, and there it goes on by itself");

    fresh();                         /* a hand wrecks it */
    tn_do(&c, O_EVENT, EV_NOO, 0);
    go(9 * bar);
    was = c.hand;
    tn_do(&c, O_EVENT, EV_TAB, 0);
    go(bar);
    tn_do(&c, O_TAKE, 13, 0);
    go(2 * bar);
    tn_do(&c, O_BACK, 1, 0);
    go(bar);
    check(!memcmp(&was.s, &c.hand.s, sizeof was.s) && was.bpm == c.hand.bpm, "another take, and BACK: what was there is there");

    fresh();                         /* AGAIN: the same changes at the same places, three times round */
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_DIAL, P_OFTEN, 100);
    tn_do(&c, O_DIAL, P_WANDER, 100);
    tn_do(&c, O_DIAL, P_LINGER, 0);
    while (c.b.step < 128u * 9u + 100u) go(1);
    tn_do(&c, O_AGAIN, 1, 0);
    for (laps = 0; laps < 4; laps++) {
        while (c.b.step < 128u * (uint32_t)(10 + laps) + 8u) go(1);
        for (i = 0; i < 7; i++) {
            while (c.b.step < 128u * (uint32_t)(10 + laps) + 8u + 16u * (uint32_t)i) go(1);
            for (l = 0; l < 4; l++) adds[laps][i * 4 + l] = c.stray[2 + l].add ^ c.stray[2 + l].cut * 3u ^ (uint32_t)tn_plays(&c, 2 + l) << 31;
        }
    }
    for (laps = 1; laps < 4; laps++) same &= !memcmp(adds[0], adds[laps], 28 * sizeof adds[0][0]);
    for (i = 4; i < 28; i++) other |= adds[0][i] != adds[0][i - 4];
    check(same && other, "AGAIN: what changes in the 8 bars changes at the same place, four times round");
    check(c.b.loop_n == 128u && c.b.loop_at == 128u * 9u, "and the patterns go round with it");
    tn_do(&c, O_CUT, c.hand.s[KL_DUST].cut, 0);
    tn_do(&c, O_AGAIN, 0, 0);
    go(4);
    check(!c.b.loop_n && !c.again, "let go of, it goes on");

    go(20 * bar);                    /* KEEP: as heard */
    tn_caught(&c, &kept);
    for (ok = 1, l = 1; l < KL_N; l++) {
        const tn_sound *h = tn_heard(&c, l);
        ok &= (kept.s[l].add & c.stray[l].add) == c.stray[l].add && (kept.s[l].off & c.stray[l].cut) == c.stray[l].cut && kept.s[l].phrase == h->phrase;
        ok &= (!tn_plays(&c, l)) == (kept.waits >> l & 1) || c.d[l].in >= 0.5f;
    }
    check(ok, "KEEP: what is heard, walks and all, is in the take");
    {                                /* all of it thrown about */
        uint32_t r = 99u;
        for (most = 0.0f, i = 0; i < 4000; i++) {
            float p;
            r = r * 1664525u + 1013904223u;
            switch (r >> 28) {
            case 0: tn_do(&c, O_STAY, 2, 0); break;
            case 1: case 2: tn_do(&c, O_BACK, 1, 0); break;
            case 3: tn_do(&c, O_BACK, -1, 0); break;
            case 4: tn_do(&c, O_AGAIN, 2, 0); break;
            case 5: tn_do(&c, O_EVENT, EV_GEN + (int)(r >> 20) % 4, 0); break;
            case 6: tn_do(&c, O_TAKE, (int)(r >> 20) % (TN_SCENES * TN_TAKES), 0); break;
            case 7: tn_do(&c, O_UNDO, 0, 0); break;
            case 8: tn_do(&c, O_NOW, 0, 0); break;
            case 9: tn_do(&c, O_DIAL, (int)(r >> 20) % P_TEMPO, (int)(r >> 12) % 101); break;
            case 10: tn_do(&c, O_STOP, 0, (int)(r >> 20) & 1); break;
            default: break;
            }
            (void)tn_can_back(&c);
            p = go(1 + (int)(r >> 8) % 60);
            most = p > most ? p : most;
        }
        tn_do(&c, O_STOP, 0, 0);
        check(!broken && most <= 1.0f && most > 0.05f, "STAY, BACK, AGAIN, takes, modes and stops thrown about: never over full, never broken");
    }
}

int main(int argc, char **argv)          /* (anything: only STAY and what goes with it, which takes a minute) */
{
    int s, e, i, n, ok = 1, modes = 1, seen = 0;
    float least = 9.0f, most;
    char what[96];
    uint8_t list[TN_MANY];
    tn_take was;

    (void)argv;
    if (argc > 1 && !strcmp(argv[1], "outs")) {   /* only what a hand puts out for now */
        outs();
        return bad != 0;
    }
    if (argc > 1) {
        stays();
        return bad != 0;
    }
    for (s = 0; s < ST_N; s++) {         /* the table: every way out leads somewhere, a mode's event leads to that mode, all can be reached */
        for (e = 0; e < EV_N; e++)
            ok &= tn_next(s, e) < ST_N;
        for (e = 0; e < M_N; e++)
            modes &= TN_STATE[tn_next(s, EV_GEN + e)].mode == e;
        modes &= TN_STATE[tn_next(s, EV_NEXT)].mode == (TN_STATE[s].mode + 1) % M_N;
        modes &= TN_STATE[tn_next(s, EV_TURN)].mode == TN_STATE[s].mode;
    }
    check(ok && modes, "eleven states, ten events: each leads somewhere, and to the mode it is named for");
    for (n = 1; n != seen;)              /* from ROAMS */
        for (seen = n, s = 0; s < ST_N; s++)
            for (e = 0; e < EV_N && seen >> s & 1; e++)
                n |= 1 << tn_next(s, e);
    check(seen == (1 << ST_N) - 1, "every state can be got to");

    fresh();
    for (ok = 1, s = 0; s < 4000; s++) { /* four thousand events, thrown at the running thing */
        int from = c.state, w;
        e = (int)((uint32_t)s * 2654435761u >> 24) % (EV_TURN);
        w = tn_next(from, e);
        tn_do(&c, O_EVENT, e, 0);
        ok &= c.state == w || TN_STATE[c.state].mode == TN_STATE[w].mode;
        go(1);
    }
    check(ok && c.was_n > 1000u, "the core goes where the table says, four thousand times, and writes it down");

    fresh();
    tn_do(&c, O_EVENT, EV_TAB, 0);
    was = c.hand;
    tn_do(&c, O_EVENT, EV_NOO, 0);
    tn_do(&c, O_PICK, KL_VOICE, 0);
    tn_do(&c, O_FIELD, F_LEVEL, 11);
    tn_do(&c, O_CUT, 40, 0);
    go(50);
    check(c.had && memcmp(&was, &c.hand, sizeof was), "NOODLE changes the take");
    tn_do(&c, O_UNDO, 0, 0);
    check(!memcmp(&was, &c.hand, sizeof was), "OCT- and it is as it was, to the byte");

    for (ok = 1, i = 0; i < KV_N; i++) { /* every preset of every voice, alone, two bars of it */
        n = tn_presets(&c, i, list);
        ok &= n >= 4;
        for (s = 0; s < n; s++) {
            int lane = K_CUT[list[s] >= 200 ? TN_BEND[list[s] - 200].o.cut : list[s]].lane;
            lane = lane < KL_N ? lane : KL_VOICE;   /* (no lane's own: DEPARTURES' two) */
            fresh();
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_PICK, lane, 0);
            tn_do(&c, O_CUT, list[s], 0);
            tn_do(&c, O_ALONE, lane, 0);
            c.hand.s[lane].level = 80;
            go(300);
            most = go(1400);
            if (tn_preset_is(&c, &c.hand.s[lane]) != list[s] || most > 1.0f || most < 0.004f) {
                snprintf(what, sizeof what, "%s: preset %d of it (peak %.3f)", K_VOICE[i].name, s + 1, (double)most);
                check(0, what);
            }
            least = most < least ? most : least;
        }
    }
    snprintf(what, sizeof what, "every voice has four presets or more, and all of them sound (the quietest peaks at %.3f)", (double)least);
    check(ok, what);
#ifdef K_DRUMS
    {
        uint8_t from[TN_MANY];
        n = tn_presets(&c, KV_METAL, list);
        ok = tn_presets(&c, KV_DRUM, from) == n && !memcmp(from, list, (size_t)n);
        for (i = 0, s = 0; s < n; s++) {
            const int drum = K_CUT[list[s] >= 200 ? TN_BEND[list[s] - 200].o.cut : list[s]].voice == KV_DRUM;
            ok &= drum || !i;                /* (nothing of the pipes' after the first drum) */
            i += drum;
        }
    }
    check(ok && i >= 4 && n > i, "the drums are in METAL's list, behind the pipes, and from a drum it is the same list");
#endif

    fresh();
    tn_do(&c, O_EVENT, EV_PER, 0);
    tn_do(&c, O_DIAL, P_BIG2, 50);
    tn_do(&c, O_LOOP_SET, HS_REC, 1);
    go(200);
    for (i = 0; i < 40; i++) {
        tn_do(&c, O_HAND, HD_BIG * 64 + P_BIG2, 1);
        go(12);
    }
    tn_do(&c, O_LOOP_SET, HS_REC, 0);
    for (n = i = 0; i < 4; i++)
        n |= tn_round(&c, i) << i;
    check(n == 1 << P_BIG2 && c.p[P_BIG2] == 50, "a loop is only of the dial the hand was on, and the dial stands where it stood");
    for (most = 0.0f, least = 100.0f, i = 0; i < 6000; i++) {
        go(1);
        most = c.dial[P_BIG2] > most ? c.dial[P_BIG2] : most;
        least = c.dial[P_BIG2] < least ? c.dial[P_BIG2] : least;
    }
    check(most > 80.0f && least < 60.0f, "and it goes round");
    for (s = 0; s < 3; s++) {            /* it goes on in the other three */
        float low = 100.0f, high = 0.0f;
        tn_do(&c, O_EVENT, EV_GEN + s, 0);
        for (i = 0; i < 9000; i++) {
            go(1);
            high = c.dial[P_BIG2] > high ? c.dial[P_BIG2] : high;
            low = c.dial[P_BIG2] < low ? c.dial[P_BIG2] : low;
        }
        snprintf(what, sizeof what, "it goes on in %s (%.0f to %.0f)", TN_MODE[tn_mode(&c)], (double)low, (double)high);
        check(high - low > 34.0f, what);   /* (the wandering goes on under it, slowly) */
    }
    {                                    /* a hand on it there has it for as long as it turns, and the loop is as it was */
        float a = c.dial[P_BIG2], b;
        const int stood = c.p[P_BIG2];   /* (a change of mode keeps what the wandering had made of the dial, so not 50) */
        for (i = 0; i < 20; i++) {
            tn_do(&c, O_HAND, HD_BIG * 64 + P_BIG2, a > 60.0f ? -2 : 2);
            go(12);
        }
        b = c.dial[P_BIG2] - a;
        check((b < 0.0f ? -b : b) > 25.0f && c.p[P_BIG2] == stood, "a hand on it has it while it turns");
        for (most = 0.0f, least = 100.0f, go(600), i = 0; i < 9000; i++) {
            go(1);
            most = c.dial[P_BIG2] > most ? c.dial[P_BIG2] : most;
            least = c.dial[P_BIG2] < least ? c.dial[P_BIG2] : least;
        }
        check(most - least > 34.0f, "and then it goes round as it did");
    }
    tn_do(&c, O_EVENT, EV_TAB, 0);
    go(400);
    {
        float a = c.dial[P_BIG2];
        tn_do(&c, O_LOOP_SET, HS_WAIT, 1);
        go(2);
        a -= c.dial[P_BIG2];
        check(a < 1.0f && a > -1.0f, "told to wait, the dial doesn't jump");
    }
    for (go(400), most = 0.0f, i = 0; i < 2000; i++) {
        float a = c.dial[P_BIG2];
        go(1);
        a = c.dial[P_BIG2] - a;
        a = a < 0.0f ? -a : a;
        most = a > most ? a : most;
    }
    check(most < 0.2f, "and on the COFFEE TABLE nothing goes round then");
    tn_do(&c, O_EVENT, EV_PER, 0);
    tn_do(&c, O_LOOP_SET, HS_WAIT, 0);
    for (most = 0.0f, least = 100.0f, i = 0; i < 9000; i++) {
        go(1);
        most = c.dial[P_BIG2] > most ? c.dial[P_BIG2] : most;
        least = c.dial[P_BIG2] < least ? c.dial[P_BIG2] : least;
    }
    check(most - least > 34.0f, "told to go on, it goes round again");

    for (s = 0; s < 3; s++) {            /* CHANGE NOW, eight times: another sound every time, the kick among them, and the beat goes on */
        int had[KL_N], moved = 0, each = 1, kicks = 0;
        fresh();
        tn_do(&c, O_TAKE, s * TN_TAKES * 2, 0);
        go(4000);
        tn_do(&c, O_EVENT, EV_GEN, 0);
        tn_do(&c, O_DIAL, P_ROAM, s ? TN_HERE | TN_ELSEWHERE : TN_HERE);   /* (just after a dial was turned, too) */
        for (n = 0; n < 8; n++) {
            int k, other = 0;
            for (k = 0; k < KL_N; k++)
                had[k] = tn_heard(&c, k)->cut;
            tn_do(&c, O_NOW, 0, 0);
            for (i = 0; i < 40 && !other; i++) {
                go(80);
                for (k = 0; k < KL_N; k++)
                    other |= (tn_heard(&c, k)->cut != had[k]) << k;
            }
            each &= other && !(other & (other - 1));
            moved |= other;
            kicks |= other & 1;
        }
        snprintf(what, sizeof what, "%s, CHANGE NOW eight times: one other sound each time (lanes %d)", TN_SCENE[c.hand.name / 4], moved);
        check(each && (kicks || !s), what);
        check(c.d[0].on && c.hand.s[0].phrase == tn_heard(&c, 0)->phrase, "and the kick is there, in its own pattern");
    }

    fresh();                             /* every sound called for and sent away again before it came: the kick stays */
    tn_do(&c, O_EVENT, EV_GEN, 0);
    for (n = 1, i = 0; i < 40; i++) {
        tn_do(&c, O_DIAL, P_FULL, i & 1 ? 5 : 1);
        for (s = 0; s < 4000 && c.count; s++) {
            go(1);
            n &= c.d[0].on;
        }
    }
    check(n, "HOW MANY, up and down, never takes the kick");
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    c.d[KL_LOW].in = 0.25f;
    i = c.hand.s[KL_LOW].level;
    tn_do(&c, O_EVENT, EV_NOO, 0);
    check(c.d[KL_LOW].in == 0.25f && c.hand.s[KL_LOW].level == i, "caught half faded in, a sound stays as loud as it was");
    go(2000);
    check(c.d[KL_LOW].in == 1.0f, "and gets to where it was going");

    for (ok = n = 1, i = 0; i < TN_SCENES * TN_TAKES; i++) {   /* no take opens with everything in it, and its floor is always there */
        int on = 0, at[KL_N];
        fresh();
        tn_do(&c, O_EVENT, EV_TAB, 0);
        tn_do(&c, O_TAKE, i, 0);
        go(900);
        for (s = 0; s < KL_N; s++)
            on += at[s] = c.d[s].on && c.d[s].in == 1.0f && !tn_ebbs(&c, s);   /* (one that floods is out until its time) */
        ok &= at[0] && on >= 2 && on <= 4;
        ok &= !(at[KL_DUST] && at[KL_AIR]) && !(at[KL_VOICE] && at[KL_METAL]);
        tn_do(&c, O_ALL, 0, 0);
        for (s = 0; s < KL_N; s++)
            n &= c.d[s].on && !(c.hand.waits >> s & 1);
    }
    check(ok, "a take opens with one to three sounds over its kick, never two in one place");
    check(n, "ALL brings in what waits");
    fresh();
    for (s = 1; s < KL_N - 1 && c.d[s].on; s++) { }
    n = c.d[s].on;
    tn_do(&c, O_MUTE, s, 0);
    check(!n && c.d[s].on && !(c.mute >> s & 1), "its key brings in a sound that waits");
    tn_do(&c, O_MUTE, s, 0);
    check(c.mute >> s & 1, "and puts it out again");
    fresh();
    for (s = 1; s < KL_N - 1 && c.d[s].on; s++) { }
    tn_do(&c, O_PICK, s, 0);
    n = c.d[s].on;
    tn_do(&c, O_FIELD, F_LEVEL, 60);
    check(!n && c.d[s].on, "so does a dial of its own, and picking it does not");

    fresh();                             /* SWEATBOX, LOADING DOCK: PIPES brings METAL in, and VOICE steps out for it; turned back, all is as it was */
    tn_do(&c, O_EVENT, EV_PER, 0);
    tn_do(&c, O_TAKE, 2 * TN_TAKES + 2, 0);
    go(1500);
    i = c.p[P_BIG3];
    n = c.d[KL_METAL].in == 0.0f && c.d[KL_VOICE].in == 1.0f;
    tn_do(&c, O_DIAL, P_BIG3, i + 12);
    go(3000);
    n &= c.d[KL_METAL].in == 0.0f && c.d[KL_VOICE].in == 1.0f;
    check(n, "a small turn of a dial brings nothing in");
    tn_do(&c, O_DIAL, P_BIG3, 100);
    go(3000);
    check(c.d[KL_METAL].in == 1.0f && c.d[KL_VOICE].in == 0.0f, "a long one brings its sound in, and the one in its place steps out");
    tn_do(&c, O_DIAL, P_BIG3, i);
    go(3000);
    check(c.d[KL_METAL].in == 0.0f && c.d[KL_VOICE].in == 1.0f, "turned back, it is as it was");

    fresh();                             /* leaving, to come back as another, and a hand wants it: it stays */
    tn_do(&c, O_EVENT, EV_GEN, 0);
    c.d[KL_VOICE].on = 0;
    c.d[KL_VOICE].wants = 1;
    c.d[KL_VOICE].in = 0.5f;
    tn_do(&c, O_ALL, 0, 0);
    go(400);
    check(c.d[KL_VOICE].in == 1.0f && c.d[KL_VOICE].on, "a hand stops a sound that is on its way out");

    fresh();                             /* GENERATIVE with sounds only in FROM, five minutes: never more than HOW MANY, never nothing over the floor for long, one change at a time */
    c.p[P_ROAM] = TN_HERE;
    tn_do(&c, O_EVENT, EV_GEN, 0);
    {
        int before = 0, now, most_on = 0, fewest = 9, jump = 0, moves = 0;
        for (s = 1; s < KL_N; s++)
            before |= (c.d[s].on || c.d[s].wants) << s;
        for (i = 0; i < 200000; i++) {
            int many = 0, diff;
            go(1);
            for (now = 0, s = 1; s < KL_N; s++)
                now |= (c.d[s].on || c.d[s].wants) << s;
            for (s = 1; s < KL_N; s++)
                many += now >> s & 1;
            for (diff = 0, s = 1; s < KL_N; s++)
                diff += (now ^ before) >> s & 1;
            jump = diff > jump ? diff : jump;
            moves += diff > 0;
            most_on = many > most_on ? many : most_on;
            fewest = many < fewest ? many : fewest;
            ok &= c.d[0].on && c.d[0].in == 1.0f;
            before = now;
        }
        printf("  %d changes, %d at once at most, %d to %d sounds over the floor\n", moves, jump, fewest, most_on);
        check(ok && jump == 1 && moves > 4, "GENERATIVE changes one thing at a time, and never the floor");
        check(most_on <= c.p[P_FULL] && fewest == 1, "it thins out to one sound over the kick, and never fills up past HOW MANY");
    }
    for (ok = 1, i = 0; i < KL_N; i++)   /* a dial of an envelope or an LFO that is off moves itself and no other, and says which one it waits for. In a session from before, it turned it on */
        for (n = 2 * F_ATTACK; n <= 2 * F_TO + 1; n++) {
            const int old = n & 1, f = n >> 1;
            int lo, hi;
            if (f == F_FLOOR || f == F_DEPTH)
                continue;
            fresh();
            hd_set_to(&c, HS_OLD, old);
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_PICK, i, 0);
            tn_do(&c, O_ENV, 0, 0);
            tn_do(&c, O_LFO, 0, 0);
            tn_ends(&c.hand.s[i], f, &lo, &hi);
            s = tn_field(&c.hand.s[i], f);
            tn_do(&c, O_FIELD, f, s);
            ok &= c.hand.s[i].env.floor == 100 && !c.hand.s[i].lfo.depth;
            ok &= (tn_waits(0, i, &c.hand.s[i], f) != 0) == (f != F_ATTACK);   /* (ATTACK is heard at any SUSTAIN) */
            tn_do(&c, O_FIELD, f, s == lo ? lo + 1 : lo);
            ok &= (f <= F_FADE ? c.hand.s[i].env.floor < 100 : c.hand.s[i].lfo.depth > 0) == old;
        }
    hd_set_to(&c, HS_OLD, 0);
    check(ok, "a dial of an envelope or an LFO that is off moves itself alone");
    {   /* gray is what is not heard, not a number (2026-12-31: "why are soem values grayed out?", of a Swell that was heard) */
        static float block[256];
        int left[2] = { 0, 0 }, dry, wet, hiss, name = !strcmp(K_CUT[6].name, "SIMMER");
        for (int k = 0; k < 2; k++) {    /* the same LENGTH, 100%: struck all the time, and once a bar */
            sk_init(&c, 7, mem);
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_TAKE, 4, 1);
            tn_do(&c, O_PICK, KL_LOW, 0);
            tn_do(&c, O_ALONE, KL_LOW, 1);
            for (i = 0; K_CUT[i].voice != KV_HUM; i++) { }
            tn_do(&c, O_CUT, i, 0);
            tn_do(&c, O_FIELD, KH_LENGTH, k ? 10 : 100);
            for (i = 0; i < 60 * 250; i++) sk_render(&c, block, 128);
            left[k] = tn_waits(&c, KL_LOW, &c.hand.s[KL_LOW], KH_SWELL) != 0;
        }
        tn_do(&c, O_DIAL, P_ECHO, 0);
        for (i = 0; i < 400; i++) sk_render(&c, block, 128);
        dry = tn_waits(&c, KL_LOW, &c.hand.s[KL_LOW], F_ECHO) != 0;
        tn_do(&c, O_DIAL, P_ECHO, 60);
        for (i = 0; i < 400; i++) sk_render(&c, block, 128);
        wet = tn_waits(&c, KL_LOW, &c.hand.s[KL_LOW], F_ECHO) != 0;
        for (i = 0; K_CUT[i].voice != KV_HISS; i++) { }
        tn_do(&c, O_PICK, KL_DUST, 0);
        tn_do(&c, O_CUT, i, 0);
        tn_do(&c, O_DIAL, P_ROOM, 0);
        hiss = tn_waits(&c, KL_DUST, &c.hand.s[KL_DUST], F_ROOM) != 0;
        printf("  hum held %d, let go %d; scene echo 0 %d, 60 %d; a hiss with no room %d; SIMMER is SIMMER %d\n", left[0], left[1], dry, wet, hiss, name);
        check(left[0] && !left[1] && dry && !wet && !hiss && name, "a dial is gray where it is silent, and not where it is heard");
    }
    for (ok = 1, i = 0; i < K_CUTS; i++) {   /* "why can't i target top / tune / drop or hold?": every dial of every sound, and nothing else moves */
        int l = K_VOICE[K_CUT[i].voice].strike == K_VOICE[KV_KICK].strike ? KL_FLOOR : KL_VOICE, at, k, n_ = tn_tos(K_CUT[i].voice);
        for (at = 0; at < n_; at++) {
            float lo_[K_PROPS + 1], hi_[K_PROPS + 1];
            int moved = 0;
            fresh();
            c.p[P_ROAM] = TN_HERE;       /* (a small loop from before would still be on its way home) */
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_PICK, l, 0);
            tn_do(&c, O_CUT, i, 0);
            tn_do(&c, O_ENV, 0, 0);
            tn_do(&c, O_FIELD, F_RATE, 2);
            tn_do(&c, O_FIELD, F_SHAPE, SH_SINE);
            tn_do(&c, O_FIELD, F_TO, at);
            tn_do(&c, O_FIELD, F_DEPTH, 100);
            for (n = 0; n < 4; n++)      /* (the scene's dials out of it, and the kick: they move sounds too) */
                tn_do(&c, O_DIAL, P_BIG + n, 50);
            tn_do(&c, O_DIAL, P_SPACE, 0);   /* (nor the mixer, bringing the sound in hand forward) */
            tn_do(&c, O_ALONE, l, 0);
            ok &= tn_field(&c.hand.s[l], F_TO) == at;
            go(60);
            for (n = 0; n < 1200; n++) {   /* (some bars: what is read as a hit begins has a new place with each) */
                go(1);
                for (k = 0; k <= K_PROPS; k++) {
                    float v = k < K_PROPS ? c.b.lane[l].v[k] : c.b.lane[l].level;
                    if (!n || v < lo_[k]) lo_[k] = v;
                    if (!n || v > hi_[k]) hi_[k] = v;
                }
            }
            for (k = 0; k <= K_PROPS; k++)
                moved += hi_[k] - lo_[k] > (k < K_PROPS ? 0.02f * (float)(tn_prop_of(K_CUT[i].voice, k)->hi - tn_prop_of(K_CUT[i].voice, k)->lo) : 0.05f * hi_[k]);
            if (moved != 1 && !(moved > 1 && !strcmp(tn_to_name(K_CUT[i].voice, at), "TONE") && (K_CUT[i].voice == KV_BASS || K_CUT[i].voice == KV_DRIP))) {   /* (a sine's TONE brings in something for it to open on) */
                printf("    %s: %s moves %d\n", K_CUT[i].name, tn_to_name(K_CUT[i].voice, at), moved);
                ok = 0;
            }
        }
    }
    check(ok, "an LFO moves any dial of any sound, and that one alone");
    for (ok = 1, i = 0; i < K_CUTS; i++) {
        if (i && K_CUT[i].voice == K_CUT[i - 1].voice)
            continue;
        for (n = 0; n < K_PROPS; n++) {
            const k_prop *q = tn_prop_of(K_CUT[i].voice, n);
            tn_sound one = c.hand.s[KL_VOICE], loud;
            one.cut = (int16_t)i;
            one.lfo.to = TO_LEVEL;
            loud = one;                  /* (a voice whose LEVEL goes by hits: all of it does) */
            one.lfo.to = (int16_t)(TO_N + n);
            if (q->hi > q->lo && tn_by_hits(&one) != only_struck(K_CUT[i].voice, n) && !(tn_by_hits(&one) && tn_by_hits(&loud))) {
                printf("    %s: %s is read %s\n", K_VOICE[K_CUT[i].voice].name, q->label, tn_by_hits(&one) ? "while it rings too" : "only as it is struck");
                ok = 0;
            }
        }
    }
    check(ok, "which dials are read only as a hit begins (STRUCK in core.c) is as the voices have it");
    for (ok = 1, i = 0; TN_RATE[i] <= 128; i++)   /* lf1m, 2026-12-25: TOP, DROP and HOLD stood still. A kick on every beat, and an LFO of a beat, found the same place each time.
                                                      * (The rounds of 26 bars and more go by the clock, as the 8 bars do) */
        for (n = 0; n < SH_N; n++) {
            static const uint8_t TO[3] = { 0, 2, 3 };   /* the kick's TOP, DROP, HOLD */
            for (s = 0; s < 3; s++) {
                const k_prop *q = tn_prop_of(KV_KICK, TO[s]);
                float lo_ = 1e9f, hi_ = -1e9f, v = 0.0f;
                uint32_t hits;
                int got = 0, t, to = 0, most_ = i > 6 && (n == SH_STEPS || n == SH_WANDERS) ? 200 : 20;   /* (chance, one throw in eight bars, needs some of them) */
                fresh();
                tn_do(&c, O_EVENT, EV_NOO, 0);
                tn_do(&c, O_PICK, KL_FLOOR, 0);
                tn_do(&c, O_CUT, k_cut_at("HEARTBEAT"), 0);
                tn_do(&c, O_FIELD, F_SHAPE, n);
                tn_do(&c, O_FIELD, F_RATE, i);
                while (to < tn_tos(KV_KICK) && strcmp(tn_to_name(KV_KICK, to), q->label))
                    to++;
                tn_do(&c, O_FIELD, F_TO, to);
                tn_do(&c, O_FIELD, F_DEPTH, 70);
                go(400);
                hits = c.b.lane[KL_FLOOR].hits;
                for (t = 0; t < 60000 && got < most_; t++) {
                    v = c.b.lane[KL_FLOOR].v[TO[s]];
                    go(1);
                    if (c.b.lane[KL_FLOOR].hits == hits)
                        continue;
                    hits = c.b.lane[KL_FLOOR].hits;
                    lo_ = v < lo_ ? v : lo_;
                    hi_ = v > hi_ ? v : hi_;
                    got++;
                }
                if (got < most_ || hi_ <= lo_ || (hi_ < 1.6f * lo_ && hi_ - lo_ < 0.15f * (float)(q->hi - q->lo))) {
                    printf("    %s, rate %d, shape %d: %d hits, from %.0f to %.0f\n", q->label, i, n, got, (double)lo_, (double)hi_);
                    ok = 0;
                }
            }
        }
    check(ok, "at every RATE and in every SHAPE, the kick's hits get TOP, DROP and HOLD in different places");
    for (ok = 1, i = 0; TN_RATE[i] <= 128; i++)   /* lf1m, 2026-12-31: "why does 1/16th go flat line?" LOW, FLOODS on LEVEL, DEPTH 60 */
        for (n = 0; n < 2; n++) {        /* in the mix, and alone */
            float lo_ = 9.0f, hi_ = -9.0f, quiet = 9.0f, loud = 0.0f, jump = 0.0f, was_ = 0.0f, at;
            int t, lap;
            fresh();
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_PICK, KL_LOW, 0);
            tn_do(&c, O_FIELD, F_SHAPE, SH_FLOODS);
            tn_do(&c, O_FIELD, F_RATE, i);
            tn_do(&c, O_FIELD, F_TO, tn_tos(K_CUT[c.hand.s[KL_LOW].cut].voice) - 1);
            tn_do(&c, O_FIELD, F_DEPTH, 60);
            if (n) tn_do(&c, O_ALONE, KL_LOW, 1);
            go(400);
            lap = (int)((float)TN_RATE[i] * 44100.0f * 15.0f / c.b.bpm / (float)TN_CTL) + 1;
            for (t = 0; t < 2 * lap; t++) {
                go(1);
                at = c.lfo[KL_LOW];
                jump = t && fabsf(at - was_) > jump ? fabsf(at - was_) : jump;
                was_ = at;
                lo_ = fminf(lo_, at);
                hi_ = fmaxf(hi_, at);
                at = c.b.lane[KL_LOW].level;
                quiet = fminf(quiet, at);
                loud = fmaxf(loud, at);
            }
            if (hi_ < 0.55f || lo_ > -0.55f || jump > (i ? 0.08f : 0.16f) || loud < 3.0f * quiet) {
                printf("    rate %d%s: from %.2f to %.2f, %.2f at once, level %.3f to %.3f\n", i, n ? ", alone" : "", (double)lo_, (double)hi_, (double)jump, (double)quiet, (double)loud);
                ok = 0;
            }
        }
    check(ok, "FLOODS moves a level at every quick RATE, all the way and without steps, alone too");
    for (i = 0; i < 2; i++)              /* lf1m, 2026-12-25: "trying to tune the kick but i can't hear any changes" */
        for (ok = 1, n = 0; n <= F_LEVEL; n = n == F_FLOOR ? F_LEVEL : n + 1) {
            static float was_[OCTS][PARTS], low[OCTS][PARTS], high[OCTS][PARTS];
            int cut = k_cut_at(i ? "NIGHT WALK" : "HEARTBEAT"), lo, hi;
            float a, b;
            if (!n) hear_kick(cut, -1, 0, was_);
            tn_ends(&c.hand.s[KL_FLOOR], n, &lo, &hi);
            hear_kick(cut, n, lo, low);
            hear_kick(cut, n, n >= F_ATTACK && n <= F_FADE ? hi / 4 : hi, high);   /* (at its longest an envelope is as long as the kick) */
            a = apart(n == F_HOLD || n == F_FADE ? high : was_, low);
            b = apart(n == F_HOLD || n == F_FADE ? low : was_, high);
            if (a < 2.5f && b < 2.5f) {
                printf("    %s field %d: %.1f dB at its lowest, %.1f at its highest\n", K_CUT[cut].name, n, (double)a, (double)b);
                ok = 0;
            }
            if (n == F_LEVEL)
                check(ok, i ? "every dial of the kick is heard on a small speaker: NIGHT WALK" : "every dial of the kick is heard on a small speaker: HEARTBEAT");
        }
    for (ok = 1, i = 0; i < TN_SCENES * TN_TAKES; i++) {   /* every take puts the scene's own four dials where it wants them; two taps and undo go back there */
        fresh();
        tn_do(&c, O_EVENT, EV_TAB, 0);
        tn_do(&c, O_TAKE, i, 0);
        go(4000);
        ok &= c.hand.name == i;
        for (n = 0; n < 4; n++) {
            int at = c.hand.big[n];
            ok &= c.p[P_BIG + n] == at && TN_BIG[i / TN_TAKES][n].name && at > 0 && at < 100;
            tn_do(&c, O_DIAL, P_BIG + n, 100 - at / 2);
            ok &= c.p[P_BIG + n] != at;
            tn_do(&c, O_MIDDLE, P_BIG + n, 0);
            ok &= c.p[P_BIG + n] == at;
        }
    }
    check(ok, "every take starts its scene's four dials where it wants them, and they find their way back");
    for (ok = 1, i = 0; i < 2; i++) {    /* by itself for ten minutes: tones are never left for long with no low under them; and SINE WALL is left as it was mixed until a hand is on it */
        const int take = i ? 17 : 0;
        uint32_t was_bar = 0;
        int run = 0, most_run = 0, l, up;
        fresh();
        tn_do(&c, O_EVENT, EV_GEN, 0);
        tn_do(&c, O_TAKE, take, 1);
        go(6000);
        for (n = 0; n < 600 * (int)(P_SR / (float)TN_CTL); n++) {
            go(1);
            if (c.b.step / 16u == was_bar)
                continue;
            was_bar = c.b.step / 16u;
            for (up = 0, l = KL_VOICE; l < KL_N; l++)
                up |= c.d[l].in > 0.4f;
            run = up && c.d[KL_LOW].in < 0.3f ? run + 1 : 0;
            most_run = run > most_run ? run : most_run;
        }
        ok &= most_run <= 56;
        printf("    %s: at most %d bars with no low\n", tn_take_name(take), most_run);
    }
    check(ok, "tones never go on for long with no low under them");
    fresh();
    tn_do(&c, O_EVENT, EV_GEN, 0);
    tn_do(&c, O_TAKE, 4, 1);
    for (ok = 1, n = 0; n < 180 * (int)(P_SR / (float)TN_CTL); n++) {
        int l;
        go(1);
        for (l = 0; l < KL_N && n > 3000; l++)
            ok &= fabsf(c.mix[l]) < 0.01f && fabsf(c.far[l]) < 0.01f && !c.lead;
    }
    tn_do(&c, O_DIAL, P_LEVEL + KL_AIR, 60);
    ok &= c.lead == KL_AIR + 1;
    check(ok, "SINE WALL is mixed as it was written, until a hand puts one in front");
    {                                    /* WANDER: patterns stray, the floor's never; at 0 each is home again, to the hit */
        int l, far = 0, floor = 0, home = 1, bar = (int)(P_SR * 240.0f / 120.0f / (float)TN_CTL);
        fresh();
        tn_do(&c, O_EVENT, EV_NOO, 0);
        was = c.hand;
        for (l = 0; l < KL_N; l++)
            home &= !tn_astray(&c, l);
        tn_do(&c, O_DIAL, P_WANDER, 100);
        tn_do(&c, O_DIAL, P_LINGER, 0);
        for (i = 0; i < 40 * bar; i++) {
            go(1);
            for (l = 0; l < KL_N; l++)
                far = tn_astray(&c, l) > far ? tn_astray(&c, l) : far;
            floor |= tn_astray(&c, KL_FLOOR) | tn_astray(&c, KL_LOW);
        }
        tn_do(&c, O_DIAL, P_WANDER, 0);
        go(12 * bar);
        for (l = 0; l < KL_N; l++)
            home &= !tn_astray(&c, l);
        check(home && far > 1 && !floor && !memcmp(&was.s, &c.hand.s, sizeof was.s), "WANDER: patterns stray and come home; the kick and the low never leave, and the take is not touched");
    }
    {                                    /* the kick muted: SWEATBOX's pipes shake on what they had, and settle */
        fresh();
        tn_do(&c, O_EVENT, EV_NOO, 0);
        tn_do(&c, O_TAKE, 8, 0);
        go(700);
        tn_do(&c, O_DIAL, P_REACT, 100);
        go(3000);
        c.mute = 62;
        most = go(1500);
        c.mute = 63;
        go(10 * (int)(P_SR / (float)TN_CTL));
        least = go(700);
        check(most > 0.05f && least < 0.003f, "REACT in SWEATBOX: with the kick out the pipes settle");
    }
    {                                    /* TWO MINDS: over to the thinner state, home, over to the fuller one, home; and SWEATBOX's pipes with it */
        int bar = (int)(P_SR * 240.0f / 124.0f / (float)TN_CTL), side[2] = { 0, 0 }, homes = 0, was_home = 1, in[2] = { 0, 0 }, held = 1, most_in = 0, l;
        float jump = 0.0f, last = 0.0f, x, shook = 0.0f, home_shook = 1.0f;
        fresh();
        tn_do(&c, O_EVENT, EV_TAB, 0);
        tn_do(&c, O_TAKE, 8, 0);
        go(2 * bar);
        c.b.bpm = (float)c.hand.bpm;
        tn_do(&c, O_DIAL, P_LINGER, 0);
        tn_do(&c, O_DIAL, P_MINDS, 100);
        was = c.hand;
        for (i = 0; i < 90 * bar; i++) {
            go(1);
            x = tn_turned(&c);
            jump = fabsf(x - last) > jump ? fabsf(x - last) : jump;
            last = x;
            if (x < -0.99f) side[0] = 1;
            if (x > 0.99f && side[0]) side[1] = 1;
            homes += x == 0.0f && !was_home;
            was_home = x == 0.0f;
            shook = c.shiver > shook ? c.shiver : shook;
            home_shook = homes && x == 0.0f && c.shiver < home_shook ? c.shiver : home_shook;
            for (l = s = 0; l < KL_N; l++) s += c.d[l].dial > 0;
            most_in = s > most_in ? s : most_in;
            for (l = 0; l < KL_N && fabsf(x) > 0.99f; l++) in[x > 0.0f] |= c.d[l].dial > 0 ? 1 << l : c.d[l].dial < 0 ? 64 << l : 0;
        }
        check(side[0] && side[1] && homes >= 2 && jump < 0.01f, "TWO MINDS: to the thinner state, home, to the fuller one, home, and never a jump");
        check(shook > 0.9f && home_shook == 0.0f, "in SWEATBOX the pipes shake over there, and rest at home");
        check(!in[0] && in[1] && in[1] < 64 && most_in == 1 && !memcmp(&was.s, &c.hand.s, sizeof was.s) && !c.p[P_REACT] && was.waits == c.hand.waits, "the fuller one has one more sound, the thinner one keeps its low and its hats, and neither the take nor REACT is touched");
        for (i = 0; i < 90 * bar && (fabsf(tn_turned(&c)) < 0.3f || fabsf(tn_turned(&c)) > 0.6f); i++) go(1);
        tn_do(&c, O_STAY, 1, 0);
        x = tn_turned(&c);
        for (i = 0; i < 60 * bar; i++) { go(1); held &= tn_turned(&c) == x; }
        check(held, "STAY holds it halfway");
        tn_do(&c, O_STAY, 0, 0);
        for (i = 0; i < 90 * bar && tn_turned(&c) > -0.99f; i++) go(1);
        tn_caught(&c, &was);
        for (l = i = 0; l < KL_N; l++) i += was.s[l].trim > c.hand.s[l].trim;
        check(i >= 3, "KEEP keeps the thinner one as thin as it is heard");
        tn_do(&c, O_TAKE, 9, 0);
        go(bar);
        x = tn_turned(&c);
        tn_do(&c, O_BACK, 1, 0);
        go(bar);
        check(x == 0.0f && tn_turned(&c) < -0.99f, "another take begins at home, and BACK is back in the other state");
        tn_do(&c, O_DIAL, P_MINDS, 0);
        go(4);
        check(tn_turned(&c) == 0.0f && tn_live(&c, P_REACT) == 0.0f, "turned off it is home at once");
        for (ok = 1, s = 0; s < 4; s++) {    /* KEEP with PIPES up: at home the take sounds as it did over there. The dial does its part once, not twice */
            float trim[KL_N], pipes = (float)(s & 1 ? 100 : 80);
            uint32_t add[KL_N], own[KL_N] = { 0 };
            fresh();
            c.p[P_ROAM] = TN_HERE;       /* (what only passes is not kept) */
            tn_do(&c, O_EVENT, EV_TAB, 0);
            tn_do(&c, O_TAKE, 8, 0);
            go(2 * bar);
            tn_do(&c, O_DIAL, 2, (int)pipes);
            tn_do(&c, O_DIAL, P_LINGER, 0);
            tn_do(&c, O_DIAL, P_MINDS, 100);
            for (i = 0; i < 90 * bar && (s & 2 ? tn_turned(&c) < 0.99f : tn_turned(&c) > -0.99f); i++) go(1);
            go(4);
            for (l = 0; l < KL_N; l++) for (i = 0; i < 16; i++) own[l] |= i < k_length(&K_PHRASE[tn_heard(&c, l)->phrase]) && k_is_hit(K_PHRASE[tn_heard(&c, l)->phrase].grid[i]) ? 1u << i : 0u;
            for (l = 0; l < KL_N; l++) trim[l] = c.b.lane[l].how.trim, add[l] = c.b.lane[l].how.add & ~c.b.lane[l].how.cut;
            tn_caught(&c, &was);
            c.kept[8] = &was;                /* (as the app does it: the take is this one from now on) */
            tn_do(&c, O_DIAL, P_MINDS, 0);
            tn_do(&c, O_TAKE, 8, 0);
            go(3 * bar);
            for (l = 0; l < KL_N; l++)
                if (tn_plays(&c, l) && (fabsf(c.b.lane[l].how.trim - trim[l]) > 0.02f || (((c.b.lane[l].how.add & ~c.b.lane[l].how.cut) ^ add[l]) & ~own[l])))
                    ok = 0, printf("    %d, sound %d: %.2f %x heard, %.2f %x kept\n", s, l, (double)trim[l], add[l], (double)c.b.lane[l].how.trim, c.b.lane[l].how.add & ~c.b.lane[l].how.cut);
        }
        check(ok, "KEEP with PIPES up: the take sounds at home as it did over there");
        fresh();                             /* DEPARTURES' first take opens with the low and one more: thinner, it keeps both */
        tn_do(&c, O_EVENT, EV_TAB, 0);
        tn_do(&c, O_TAKE, 32, 0);
        tn_do(&c, O_DIAL, P_LINGER, 0);
        tn_do(&c, O_DIAL, P_MINDS, 100);
        for (ok = 1, i = 0; i < 90 * bar && tn_turned(&c) > -0.99f; i++) go(1);
        for (l = 1; l < KL_N; l++) ok &= c.d[l].dial >= 0;
        check(ok && tn_turned(&c) < -0.99f, "a station with two sounds keeps both of them");
    }
    {                                    /* every habit, REACT and WANDER thrown about fast, in every scene: nothing breaks, nothing runs away, OCT- finds what was there */
        uint32_t r = 7u;
        for (ok = 1, s = 0; s < TN_SCENES; s++) {
            fresh();
            tn_do(&c, O_EVENT, EV_NOO, 0);
            tn_do(&c, O_TAKE, s * TN_TAKES, 0);
            go(700);
            tn_do(&c, O_DIAL, P_ROOM, 90);
            tn_do(&c, O_DIAL, P_ECHO, 90);
            for (most = 0.0f, i = 0; i < 700; i++) {
                float p;
                r = r * 1664525u + 1013904223u;
                if (r >> 30) tn_do(&c, O_PICK, 1 + (int)(r >> 20) % 5, 0), tn_do(&c, O_FIELD, F_HABIT, (int)(r >> 16) % TN_HABITS);
                else tn_do(&c, O_DIAL, P_REACT + (int)(r >> 20) % 4, (int)(r >> 12) % 101);
                p = go(8);
                most = p > most ? p : most;
            }
            ok &= most <= 1.0f && most > 0.05f;
            printf("    %s: peak %.2f\n", tn_take_name(s * TN_TAKES), (double)most);
        }
        check(ok && !broken, "habits, REACT, WANDER, LINGER and TWO MINDS thrown about: never over full, never broken");
    }
    announced();
    outs();
    stays();
    check(!broken, "and no sample anywhere was broken");
    printf(bad ? "the machine: %d FAILED\n" : "the machine: ok\n", bad);
    return bad != 0;
}
