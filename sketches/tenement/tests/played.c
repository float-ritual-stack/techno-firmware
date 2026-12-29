/* SPDX-License-Identifier: MPL-2.0 */
/* A take played by a list of orders, to a WAV: for comparing two ways of the same bars.
 *   cc -O2 -std=c99 -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/played.c sketches/tenement/core.c -lm -o /tmp/played
 *   /tmp/played OUT.wav SECS MODE TAKE [SECOND ORDER A B]...    MODE: 0 generative .. 3; ORDER A B: core.h's O_ numbers, and for them the dials' (P_) and fields' (F_)
 * Prints each change of who plays, a measure of time a second of sound takes, the loudest sample, and any that is not a number. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * 128];
static void four(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
int main(int argc, char **argv)
{
    uint32_t n, all, bad = 0, over = 0, was_n = 0;
    int i, j, next = 5, on, had = -1, take = -1, far = 0;
    float most = 0.0f, jump = 0.0f, last[2] = { 0, 0 };
    clock_t t0;
    FILE *f;
    if (argc < 5 || !(f = fopen(argv[1], "wb"))) return 1;
    all = (uint32_t)(atof(argv[2]) * 44100.0 / 128.0);
    sk_init(&c, 1u, mem);
    tn_do(&c, O_EVENT, EV_GEN + atoi(argv[3]), 0);
    tn_do(&c, O_TAKE, atoi(argv[4]), 0);
    fwrite("RIFF", 4, 1, f); four(f, 36 + all * 512); fwrite("WAVEfmt ", 8, 1, f); four(f, 16); four(f, 1 | 2 << 16); four(f, 44100); four(f, 176400);
    four(f, 4 | 16 << 16); fwrite("data", 4, 1, f); four(f, all * 512);
    t0 = clock();
    for (n = 0; n < all; n++) {
        double now = n * 128.0 / 44100.0;
        while (next + 3 < argc && atof(argv[next]) <= now) { tn_do(&c, atoi(argv[next + 1]), atoi(argv[next + 2]), atoi(argv[next + 3])); next += 4; }
        sk_render(&c, out, 128);
        for (i = 0; i < 256; i++) {
            float x = out[i], a = x < 0 ? -x : x, d = x - last[i & 1];
            int16_t s;
            if (!(x - x == 0.0f)) { bad++; x = a = 0.0f; }
            over += a >= 1.0f;
            most = a > most ? a : most;
            d = d < 0 ? -d : d;
            jump = d > jump ? d : jump;
            last[i & 1] = x;
            s = (int16_t)(32767.0f * (x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x));
            fwrite(&s, 2, 1, f);
        }
        for (i = on = 0; i < KL_N; i++) on |= (tn_plays(&c, i) && !(c.mute >> i & 1)) << i;
        for (i = j = 0; i < KL_N; i++) j = j * 8 + tn_astray(&c, i);
        if (on != had || c.hand.name != take || c.was_n != was_n || j != far) {
            far = j;
            had = on; take = c.hand.name; was_n = c.was_n;
            printf("%7.2f  bar %-4u %-14s ", now, c.b.step / 16u + 1u, tn_take_name(take));
            for (j = 0; j < KL_N; j++) putchar(on >> j & 1 ? "KLDVMA"[j] : '.');
            for (j = 0; j < KL_N; j++) printf(" %d", tn_astray(&c, j));
            putchar('\n');
        }
    }
    fclose(f);
    printf("peak %.3f, biggest step %.3f, %u at full scale, %u not numbers, %.1f ms a second\n", (double)most, (double)jump, over, bad, 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / atof(argv[2]));
    return 0;
}
