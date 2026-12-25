/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's machine, tested (make sketch S=tenement builds and runs a file of this name): every state with every event; the diary; that a
 * mode is left with the sound as it was heard; that undo is undo; that every preset of every voice makes a sound; the loops of the dials. */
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
static void fresh(void) { sk_init(&c, 1u, mem); go(400); }

int main(void)
{
    int s, e, i, n, ok = 1, modes = 1, seen = 0;
    float least = 9.0f, most;
    char what[96];
    uint8_t list[TN_MANY];
    tn_take was;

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

    fresh();
    tn_do(&c, O_EVENT, EV_REC, 0);
    go(200);
    for (i = 0; i < 40; i++) {
        tn_do(&c, O_DIAL, P_MELT, 50 + i);
        go(12);
    }
    tn_do(&c, O_EVENT, EV_REC, 0);
    check(c.looped == 1 << P_MELT, "a loop is only of the dial the hand was on");
    for (most = 0.0f, least = 100.0f, i = 0; i < 6000; i++) {
        go(1);
        most = c.dial[P_MELT] > most ? c.dial[P_MELT] : most;
        least = c.dial[P_MELT] < least ? c.dial[P_MELT] : least;
    }
    check(most > 80.0f && least < 60.0f, "and it goes round");
    tn_do(&c, O_EVENT, EV_TAB, 0);
    go(400);
    for (most = 0.0f, i = 0; i < 2000; i++) {
        float a = c.dial[P_MELT];
        go(1);
        a = c.dial[P_MELT] - a;
        a = a < 0.0f ? -a : a;
        most = a > most ? a : most;
    }
    check(most < 0.2f, "on the COFFEE TABLE nothing goes round");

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
    n = c.hand.s[KL_LOW].level;
    check(n * n * 10 > i * i * 4 && n * n * 10 < i * i * 6, "caught half faded in, a sound stays as loud as it was");
    check(!broken, "and no sample anywhere was broken");
    printf(bad ? "the machine: %d FAILED\n" : "the machine: ok\n", bad);
    return bad != 0;
}
