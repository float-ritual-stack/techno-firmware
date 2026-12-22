/* SPDX-License-Identifier: MPL-2.0 */
/* The picture of the next beat is the sound (core.h, gn_ahead): run by make sketch.
 *   1. For several sounds and all three voices, the columns drawn ahead against the same columns of the wave as it then sounds.
 *   2. Every value of the kick, turned a few clicks from its default, changes its picture. With "-v", by how much, beside
 *      what the level bars of the beat that had just sounded (the screen before this one) made of it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

static sk_core live, ghost;
static float mem[SK_MEM_FLOATS], own[GN_AHEAD_FLOATS];
static gn_ahead a = { .g = &ghost, .mem = own };

static int far_off(int take, int voice)  /* the most a column is off, of 127 */
{
    float lr[2];
    uint32_t j, n;
    int p, worst = 0;
    sk_init(&live, 1u, mem);
    for (p = 0; p < SK_DEEP; p++)
        sk_deep(&live, p, gn_take(take, p));
    while (live.turns < 2u || live.blade < 0x55555555u)   /* somewhere in the middle of a beat */
        sk_render(&live, lr, 1u);
    gn_ahead_start(&a, &live, voice);
    while (!gn_ahead_run(&a, 256u))
        ;
    while (gn_beat(&live) < a.beat)
        sk_render(&live, lr, 1u);
    for (j = 0; j < GN_COLS; j++) {
        uint32_t i = (j + GN_PRE) % GN_COLS;
        float lo = 1.0f, hi = -1.0f;
        for (n = a.at[j]; n < a.at[j + 1u]; n++) {
            float y;
            sk_render(&live, lr, 1u);
            y = voice == 0 ? live.t_kick - live.click * 0.95f : voice == 1 ? live.t_rum : live.t_murk;   /* (its click is noise: another each hit) */
            lo = y < lo ? y : lo;
            hi = y > hi ? y : hi;
        }
        if (voice == 0 && (a.p.clo[i] || a.p.chi[i]))
            continue;
        lo = lo > 0.0f ? 0.0f : lo;
        hi = hi < 0.0f ? 0.0f : hi;
        if (abs(gn_curve(hi) - (a.p.hi[i] < 0 ? 0 : a.p.hi[i])) > worst)
            worst = abs(gn_curve(hi) - (a.p.hi[i] < 0 ? 0 : a.p.hi[i]));
        if (abs(gn_curve(lo) + (a.p.lo[i] > 0 ? 0 : a.p.lo[i])) > worst)
            worst = abs(gn_curve(lo) + (a.p.lo[i] > 0 ? 0 : a.p.lo[i]));
    }
    return worst;
}

static gn_pic seen(int p, int clicks, uint8_t bars[2][GN_BINS])
{
    float lr[128];
    int i;
    sk_init(&live, 1u, mem);
    sk_deep(&live, p, gn_step(p, SK_PAR[p].def, clicks));
    gn_ahead_start(&a, &live, 0);
    while (!gn_ahead_run(&a, 256u))
        ;
    for (i = 0; i < 1500; i++)
        sk_render(&live, lr, 64u);
    memcpy(bars[0], live.sc[SC_KICK], GN_BINS);
    memcpy(bars[1], live.sc[SC_CLICK], GN_BINS);
    return a.p;
}

int main(int argc, char **argv)
{
    static const char *const V[3] = { "kick", "rumble", "murk" };
    static const int TAKE[] = { 1, 0, 4, GN_LAB, GN_SINISTER, GN_WALK, GN_CLIMB };
    uint32_t t;
    int v, p, bad = 0, most = 0, least = GN_COLS;
    (void)argv;
    for (t = 0; t < sizeof TAKE / sizeof TAKE[0]; t++)
        for (v = 0; v < 3; v++) {
            int w = far_off(TAKE[t], v);
            most = w > most ? w : most;
            if (w > 12) {
                printf("picture: sound %d, the %s: %d of 127 off what sounds\n", TAKE[t], V[v], w);
                bad = 1;
            }
        }
    for (p = K_START; p <= K_CLATE; p++) {
        uint8_t b0[2][GN_BINS], b[2][GN_BINS];
        gn_pic q0 = seen(p, 0, b0);
        int c, n[2], o[2], d[2] = { 5, 17 };
        for (c = 0; c < 2; c++) {
            /* the click is drawn at its tone's height */
            int up = p != K_TONE ? 0 : gn_pitch((float)gn_step(p, SK_PAR[p].def, d[c])) - gn_pitch((float)SK_PAR[p].def);
            gn_pic q = seen(p, d[c], b);
            uint32_t i;
            n[c] = o[c] = 0;
            for (i = 0; i < GN_COLS; i++)    /* a pixel is 2.8 of 127, and 2.4 of 255 of the pitch; the bars had 8 of 255 */
                n[c] += abs(q.lo[i] - q0.lo[i]) > 2 || abs(q.hi[i] - q0.hi[i]) > 2 || abs(q.clo[i] - q0.clo[i]) > 2 ||
                        abs(q.chi[i] - q0.chi[i]) > 2 || abs(q.line[i] - q0.line[i]) > 2 || (up > 2 && q.chi[i]);
            for (i = 0; i < GN_BINS; i++)
                o[c] += abs(b[0][i] - b0[0][i]) > 7 || abs(b[1][i] - b0[1][i]) > 7;
        }
        least = n[1] < least ? n[1] : least;
        if (argc > 1)
            printf("%-18s 5 clicks: %3d%% of the picture, was %3d%%    17: %3d%%, was %3d%%\n", SK_PAR[p].name,
                   n[0] * 100 / GN_COLS, o[0] * 100 / (int)GN_BINS, n[1] * 100 / GN_COLS, o[1] * 100 / (int)GN_BINS);
        if (!n[1]) {
            printf("picture: 17 clicks of %s change nothing\n", SK_PAR[p].name);
            bad = 1;
        }
    }
    printf("picture: at most %d of 127 off what then sounds; 17 clicks of any kick value change %d columns or more: %s\n",
           most, least, bad ? "FAILED" : "ok");
    return bad;
}
