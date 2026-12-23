/* SPDX-License-Identifier: MPL-2.0 */
/* How loud each sound on the white keys is beside the kick it starts with (SIMMER), and the LEVEL (its last number in sounds.h, tenths of a
 * dB) that puts them all at the same place:
 *     cc -O2 -w -Isketches/common -Iparts -Isketches/smear sketches/smear/tests/level.c sketches/smear/core.c -lm -o build/sm_level && build/sm_level [write sketches/smear/sounds.h]
 * All sixteen steps at 126, 16 bars, K-weighted (BS.1770) power over all of it, ducking and all. Wanted: 14 dB under the kick. */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (44100 * 30)
#define WANT -14.0
static float lr[2 * N], mem[SK_MEM_FLOATS];
static double loud(int s, int level)     /* s -1: the kick alone */
{
    static sk_core k;
    double tot = 0;
    int i, c;
    memset(mem, 0, sizeof mem);
    sk_init(&k, 1, mem);
    sm_own(&k, SM_SOUND[s < 0 ? 0 : s].v);
    if (s < 0) sm_steps(&k, 0, 0, 0);
    else sk_deep(&k, T_KICK, 0), sk_deep(&k, T_LEVEL, level);
    sk_render(&k, lr, N);
    for (c = 0; c < 2; c++) {
        double a1 = 0, a2 = 0, b1 = 0, b2 = 0;
        for (i = 0; i < N; i++) {
            double x = lr[2 * i + c], y, z;
            y = 1.5308412300503478 * x + a1;
            a1 = -2.6509799951547297 * x + 1.6636551132560202 * y + a2;
            a2 = 1.1690790799215869 * x - 0.7125954280732254 * y;
            z = y + b1;
            b1 = -2 * y + 1.9891696736297957 * z + b2;
            b2 = y - 0.9891990357870394 * z;
            tot += z * z;
        }
    }
    return 10 * log10(tot / N + 1e-12);
}
int main(int argc, char **argv)
{
    int s, i, set[SM_KEYS];
    double kick = loud(-1, 0);
    for (s = 0; s < SM_KEYS; s++) {
        int v = SM_SOUND[s].v[T_NOWN - 1];
        for (i = 0; i < 2; i++) {
            v += (int)lround(10.0 * (WANT - (loud(s, v) - kick)));
            v = v > 120 ? 120 : v < -240 ? -240 : v;
        }
        set[s] = v;
        printf("%-13s level %5.1f  %6.1f dB beside the kick\n", SM_SOUND[s].name, 0.1 * v, loud(s, v) - kick);
    }
    if (argc > 2 && !strcmp(argv[1], "write")) {
        static char in[1 << 14], out[1 << 14];
        FILE *f = fopen(argv[2], "r");
        char *line, *o = out, *e;
        if (!f) {
            perror(argv[2]);
            return 1;
        }
        in[fread(in, 1, sizeof in - 1, f)] = 0;
        fclose(f);
        for (s = 0, line = strtok(in, "\n"); line; line = strtok(NULL, "\n")) {
            if (!strstr(line, "{ \"") || s >= SM_KEYS) {   /* (a comment; the two made by hand keep theirs) */
                o += sprintf(o, "%s\n", line);
                continue;
            }
            *strrchr(line, ',') = 0;
            e = strrchr(line, ',');
            o += sprintf(o, "%.*s, %d } },\n", (int)(e - line), line, set[s++]);
        }
        f = fopen(argv[2], "w");
        if (!f) {
            perror(argv[2]);
            return 1;
        }
        fputs(out, f);
        fclose(f);
    }
    return 0;
}
