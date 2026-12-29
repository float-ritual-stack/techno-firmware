/* SPDX-License-Identifier: MPL-2.0 */
/* ROSIN's wheel, tested (make sketch S=rosin builds and runs a file of this name): pushed it runs, let go it coasts down and never stands;
 * the kick is never gone, in any cellar, pushed, dragged or left alone; the brake slows it and STOP alone stops it; the other string stays off sour notes. */
#include <stdio.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[1024], gap, loudest;
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static void play(float secs)                 /* and the longest there was between two kicks */
{
    int n = (int)(secs * 44100.0f / 512.0f), i;
    while (n-- > 0) {
        float g;
        sk_render(&c, out, 512);
        g = (float)(c.now_n - c.struck[L_KICK]) / 44100.0f;
        gap = g > gap ? g : gap;
        for (i = 0; i < 1024; i++)
            loudest = out[i] > loudest ? out[i] : -out[i] > loudest ? -out[i] : loudest;
    }
}
static void wear(int k)
{
    int16_t v[SK_DEEP];
    int i;
    for (i = 0; i < SK_DEEP; i++)
        v[i] = SK_PAR[i].def;
    ro_wear(v, k);
    for (i = 0; i < SK_DEEP; i++)
        sk_deep(&c, i, v[i]);
}

int main(void)
{
    int k, i, sour = 0;
    float before, top, after;
    sk_init(&c, 3u, mem);
    sk_deep(&c, T_SOMEONE, 0);
    play(60.0f);
    before = c.bpm;
    check(before > 60.0f && before < 68.0f, "left alone, with nobody else about, it crawls");
    for (i = 0; i < 30; i++) {
        ro_do(&c, RO_PUSH, 1, 0);
        play(0.1f);
    }
    play(1.0f);
    top = c.bpm;
    check(top > before + 35.0f, "thirty clicks of the crank and it runs");
    play(12.0f);
    after = c.bpm;
    check(after < top - 15.0f && after > before + 1.0f, "twelve seconds on it is coasting: slower, not yet slow");
    play(40.0f);
    check(c.bpm < before + 3.0f && c.run > 0.99f, "and then it crawls again, and goes on");
    ro_do(&c, RO_PIN_IT, 1, 0);
    play(6.0f);
    check(c.sp > 0.97f, "held flat out");
    ro_do(&c, RO_PIN_IT, 0, 0);
    ro_do(&c, RO_BRAKE, 1, 0);
    play(10.0f);
    check(c.sp < 0.05f && c.run > 0.5f, "a hand on the rim slows it and doesn't stop it");
    ro_do(&c, RO_BRAKE, 0, 0);
    for (k = 0; k < RO_SKINS; k++) {
        char t[96];
        wear(k);
        gap = 0.0f;
        c.struck[L_KICK] = c.now_n;
        play(90.0f);                         /* alone, and whoever comes */
        for (i = 0; i < 40; i++) {
            ro_do(&c, RO_PUSH, i % 3 ? 4 : -5, 0);
            play(0.25f);
        }
        snprintf(t, sizeof t, "%s: never more than %.1f s without a kick", RO_SKIN[k].name, (double)gap);
        check(gap < 3.6f, t);
    }
    wear(0);
    for (i = 0; i <= 27; i++) {
        c.v[T_SECOND] = (int16_t)i;
        for (k = -1; k <= 1; k += 2) {
            float to;
            c.event = (float)k;
            to = ro_second(&c);
            sour |= to < 0.0f || to > 27.0f || (k < 0 && to != 5.0f && to != 7.0f);
        }
    }
    check(!sour, "the other string goes to a fourth, a fifth or an octave away");
    ro_do(&c, RO_STOP, 1, 0);
    play(6.0f);
    check(c.run <= 0.0f, "STOP stops it");
    ro_do(&c, RO_STOP, 0, 0);
    play(2.0f);
    check(c.run > 0.9f, "and it starts");
    check(loudest < 1.0f, "under full scale all the way");
    printf(bad ? "%d FAILED\n" : "the wheel: all passed\n", bad);
    return bad != 0;
}
