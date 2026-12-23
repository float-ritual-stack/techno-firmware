/* SPDX-License-Identifier: MPL-2.0 */
/* SWEATBOX: the story played by a machine, to a file and to a list of claims. 
 *   cc -O2 -Isketches/sweatbox -Isketches/common -Iparts sketches/sweatbox/tests/story.c sketches/sweatbox/core.c -lm -o story
 *   story OUT.raw [name=V ...]   s16 stereo at 44.1 kHz: 16 bars of track, the cut, a hand that finds a rhythm, the kick, 24 bars on */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static float mem[SK_MEM_FLOATS];
static sk_core c;
static FILE *out;
static double sum[3], peak;              /* power: all, under 120 Hz, over 2.5 kHz */
static long cnt;
static double l1, l2, h1;
static int bad, fails;
static void run_to(uint32_t step)        /* until the clock reads this 16th */
{
    float b[2];
    int16_t o[2];
    while (c.n16 < step) {
        double x;
        sk_render(&c, b, 1);
        x = 0.5 * (b[0] + b[1]);
        bad += !isfinite(x);
        peak = fmax(peak, fmax(fabs(b[0]), fabs(b[1])));
        l1 += 0.017 * (x - l1); l2 += 0.017 * (l1 - l2); h1 += 0.30 * (x - h1);
        sum[0] += x * x; sum[1] += l2 * l2; sum[2] += (x - h1) * (x - h1); cnt++;
        o[0] = (int16_t)(32767.0f * b[0]); o[1] = (int16_t)(32767.0f * b[1]);
        if (out) fwrite(o, 2, 2, out);
    }
}
static double db(double p) { return 10.0 * log10(p + 1e-12); }
static double say(const char *what)
{
    double a = db(sum[0] / (double)cnt);
    printf("%-34s bar %3u  rms %6.1f  under 120 Hz %6.1f  over 2.5 kHz %6.1f  peak %5.1f  metal held to %4.2f\n", what, c.n16 / 16 + 1, a, db(sum[1] / (double)cnt),
           db(sum[2] / (double)cnt), 20 * log10(peak + 1e-9), (double)c.m_g);
    sum[0] = sum[1] = sum[2] = peak = 0; cnt = 0;
    return a;
}
static void claim(int ok, const char *what) { printf("  %s: %s\n", ok ? "ok" : "FAILED", what); fails += !ok; }
static void start(int argc, char **argv)
{
    int i, p;
    memset(mem, 0, sizeof mem);
    sk_init(&c, 1, mem);
    for (i = 0; i < argc; i++)
        for (p = 0; p < SK_DEEP; p++) {
            size_t n = strlen(SK_PAR[p].name);
            if (!strncmp(argv[i], SK_PAR[p].name, n) && argv[i][n] == '=')
                sk_deep(&c, p, atoi(argv[i] + n + 1));
        }
}
int main(int argc, char **argv)
{
    static const struct { uint8_t at, key; } HAND[] = { { 2, 6 }, { 7, 9 }, { 11, 6 }, { 14, 3 }, { 16, 6 }, { 19, 9 }, { 22, 6 }, { 24, 0 }, { 27, 9 }, { 30, 12 } };
    double track, bare, room;
    uint32_t t0, back;
    int i, j, left;
    start(argc - 2, argv + 2);
    if (argc > 1) out = fopen(argv[1], "wb");
    run_to(8); say("the first half bar");
    run_to(256); track = say("the track");
    sb_cut(&c);
    run_to(258); say("the cut, two 16ths");
    run_to(272); say("the room's tail");
    run_to(288); bare = say("the bare room");
    claim(bare < track - 18, "the cut leaves a room, 18 dB under the track at least");
    claim(bare > -62, "and not nothing: its air is there");
    t0 = c.n16;
    for (j = 0; c.st == SB_CUT && j < 8; j++) {
        for (i = 0; i < 10 && c.st == SB_CUT; i++) {
            run_to(t0 + 32u * (uint32_t)j + HAND[i].at);
            sb_bang(&c, HAND[i].key);
        }
        say(j == 0 ? "banging, one hand" : "banging, and the crowd");
    }
    claim(c.st == SB_COMING, "enough bangs: it is coming");
    left = sb_left(&c);
    back = c.n16 + (uint32_t)left;
    claim(left >= 4 && back % 16 == 0, "on a one, a beat away at least");
    run_to(back); room = say("the crowd, just before");
    claim(c.st == SB_ON, "and it is there when it said");
    claim(room > bare + 10, "the crowd is a good deal louder than the room");
    run_to(back + 16); say("the kick is back, bar 1");
    run_to(back + 64); say("bars 2 to 4");
    run_to(back + 192); say("to bar 12");
    run_to(back + 384); say("to bar 24");
    if (out) fclose(out);
    out = 0;
    /* nobody bangs; and the same button */
    for (i = 0; i < 40; i++) {
        start(argc - 2, argv + 2);
        run_to(33u + (uint32_t)i); sb_cut(&c);
        run_to(c.n16 + (uint32_t)(i % 7));
        if (i & 1) sb_bang(&c, i & 15);
        if (i % 5 == 4) sb_back(&c);
        left = sb_left(&c); back = c.n16 + (uint32_t)left;
        if (left < 1 || left > 16 * (int)c.val[C_WAIT] + 16) fails++, printf("  FAILED: %d to go\n", left);
        run_to(back - 1); if (c.st == SB_ON) fails++, printf("  FAILED: back before it said\n");
        run_to(back); if (c.st != SB_ON || c.k_n > 2) fails++, printf("  FAILED: not back when it said (%d)\n", i);
    }
    claim(!fails, "with nobody banging, or the same button, it is back exactly when the count says");
    /* every way of banging at once never runs away */
    start(argc - 2, argv + 2);
    sk_deep(&c, M_RING, 400); sk_deep(&c, C_BANGS, 96); sk_deep(&c, O_LEVEL, 200); sk_deep(&c, O_PEOPLE, 100); sk_deep(&c, M_LEVEL, 200);
    sb_cut(&c);
    for (i = 0; i < 400; i++) { sb_bang(&c, 5 + i % 3); run_to(c.n16 + 1); }
    say("400 bangs, everything up");
    for (i = 1; i < SB_SOUNDS; i++) {
        start(0, 0);
        for (j = 0; j < SK_DEEP; j++) sk_deep(&c, j, sb_sound(i, j));
        run_to(256); say(SB_SOUND[i]);
        sb_cut(&c); run_to(288); say("  its room");
        for (j = 0; c.st == SB_CUT; j++) { sb_bang(&c, HAND[j % 10].key); run_to(c.n16 + 3); }
        while (c.st != SB_ON) run_to(c.n16 + 1);
        say("  banging"); run_to(c.n16 + 64); say("  back");
    }
    claim(!bad, "no NaN, no infinity");
    printf("%s\n", fails ? "FAILED" : "the story: ok");
    return fails != 0;
}
