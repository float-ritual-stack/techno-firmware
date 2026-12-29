/* SPDX-License-Identifier: MPL-2.0 */
/* The four renders of DRIPPING 11 (LOW TIDE, HIGH WATER), and any habit or take, to a WAV: one seed, nothing else different.
 *   cc -O2 -std=c99 -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/echo.c -lm -o /tmp/echo
 *   /tmp/echo OUT.wav SECS TAKE LANE HOW [alone]     HOW: written, gone (each second hit left out), always (the echo plays each of them), or a habit's number
 * What the habit did goes to stdout with its second; `alone` renders that sound by itself. */
#define KW_LAB
#include "k_when.h"
static const k_rule ALWAYS = { KW_LAP, 1, 1, KW_ALL, 0, 0, 0, 0, 0, 0, 2 };
#define TN_RULE(h) ((h) == 99 ? &ALWAYS : (h) > 0 && (h) < TN_HABITS ? &TN_HABIT[h].r : 0)
#include "core.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * 128];
static void four(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
int main(int argc, char **argv)
{
    int take, lane, i, alone = argc > 6;
    uint32_t n, all, stood = 0, hits = 0, missed = 0;
    float most = 0.0f;
    FILE *f;
    if (argc < 6 || !(f = fopen(argv[1], "wb"))) return 1;
    all = (uint32_t)(atof(argv[2]) * 44100.0 / 128.0);
    take = atoi(argv[3]); lane = atoi(argv[4]);
    sk_init(&c, 1u, mem);
    tn_do(&c, O_EVENT, EV_NOO, 0);       /* nothing moves by itself */
    tn_do(&c, O_TAKE, take, 0);
    c.hand.s[lane].habit = (int16_t)(argv[5][0] == 'w' ? 0 : argv[5][0] == 'g' || argv[5][0] == 'a' ? 99 : atoi(argv[5]));
    kw_lab = argv[5][0] == 'g';
    if (alone) tn_do(&c, O_ALONE, lane, 1);
    fwrite("RIFF", 4, 1, f); four(f, 36 + all * 512); fwrite("WAVEfmt ", 8, 1, f); four(f, 16); four(f, 1 | 2 << 16); four(f, 44100); four(f, 176400);
    four(f, 4 | 16 << 16); fwrite("data", 4, 1, f); four(f, all * 512);
    for (n = 0; n < all; n++) {
        const k_lane *l = &c.b.lane[lane];
        sk_render(&c, out, 128);
        for (i = 0; i < 256; i++) {
            int16_t s = (int16_t)(32767.0f * out[i]);
            most = out[i] > most ? out[i] : -out[i] > most ? -out[i] : most;
            fwrite(&s, 2, 1, f);
        }
        if (l->when.stood != stood) { stood = l->when.stood; printf("%7.2f  bar %u  the echo plays it\n", n * 128.0 / 44100.0, c.b.step / 16u + 1u); }
        else if (l->when.rule && l->when.rule->stands == 0 && l->when.fired != missed) { missed = l->when.fired; printf("%7.2f  bar %u  %s\n", n * 128.0 / 44100.0, c.b.step / 16u + 1u, TN_HABIT[c.hand.s[lane].habit].name); }
    }
    hits = c.b.lane[lane].hits;
    fclose(f);
    printf("%u written hits, %u played by the echo; peak %.3f\n", hits, stood, (double)most);
    return 0;
}
