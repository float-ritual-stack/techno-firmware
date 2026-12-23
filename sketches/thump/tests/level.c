/* SPDX-License-Identifier: MPL-2.0 */
/* How loud each kick on the white keys is, and the LEVEL (its last number in kicks.h, tenths of a dB) that brings it beside the others:
 *     cc -O2 -Isketches/common -Iparts -Isketches/thump sketches/thump/tests/level.c sketches/thump/core.c -lm -o build/th_level && build/th_level [write sketches/thump/kicks.h]
 * Four on the floor at 126, eight bars. Loudness: K-weighted (BS.1770) power of the loudest tenth of its 50 ms windows. Wanted: -11, but no
 * peak over -1.5 dBFS after the output's soft clip, and never more than 6 dB up. Also what is left of a hit when the next one cuts it. */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (44100 * 60 / 126 * 32)
static float lr[2 * N], mem[SK_MEM_FLOATS];
static int cmp(const void *a, const void *b) { double d = *(const double *)a - *(const double *)b; return d < 0 ? 1 : d > 0 ? -1 : 0; }
static double loud(int c, int level, double *peak, double *left)
{
    static sk_core k;
    static double w[2000];
    double a1 = 0, a2 = 0, b1 = 0, b2 = 0, s = 0, tot = 0;
    int i, n = 0, top;
    memset(mem, 0, sizeof mem);
    sk_init(&k, 1, mem);
    for (i = 0; i < T_NOWN; i++) sk_deep(&k, T_OWN + i, TH_KICK[c].v[i]);
    sk_deep(&k, T_LEVEL, level);
    sk_render(&k, lr, N);
    *peak = 0;
    *left = k.k.env;                     /* (the last hit, just before the bar's end) */
    for (i = 0; i < N; i++) {            /* the two filters of BS.1770, at 44.1 kHz */
        double x = lr[2 * i], y, z;
        *peak = fmax(*peak, fabs(x));
        y = 1.5308412300503478 * x + a1;
        a1 = -2.6509799951547297 * x + 1.6636551132560202 * y + a2;
        a2 = 1.1690790799215869 * x - 0.7125954280732254 * y;
        z = y + b1;
        b1 = -2 * y + 1.9891696736297957 * z + b2;
        b2 = y - 0.9891990357870394 * z;
        s += z * z;
        if (i % 2205 == 2204) { w[n++] = s / 2205; s = 0; }
    }
    qsort(w, n, sizeof *w, cmp);
    top = n / 10;
    for (i = 0; i < top; i++) tot += w[i];
    return 10 * log10(tot / top + 1e-12) - 0.69 + 3.01;
}
int main(int argc, char **argv)
{
    int c, i, set[TH_KICKS];
    double pk, left, l;
    for (c = 0; c < TH_KICKS; c++) {
        int v = 0;
        for (i = 0; i < 12; i++) {
            l = loud(c, v, &pk, &left);
            v += (int)lround(5.0 * fmin(-11.0 - l, -1.5 - 20 * log10(pk) < 0.05 ? 0 : 99));
            if (-1.5 - 20 * log10(pk) < 0) v -= 5;
            v = v > 60 ? 60 : v < -240 ? -240 : v;
        }
        l = loud(c, v, &pk, &left);
        set[c] = v;
        printf("%-11s level %5.1f  loud %6.1f  peak %5.1f  when the next lands %5.1f dB\n", TH_KICK[c].name, 0.1 * v, l, 20 * log10(pk), 20 * log10(left + 1e-9));
    }
    if (argc > 2 && !strcmp(argv[1], "write")) {
        static char in[1 << 14], out[1 << 14];
        FILE *f = fopen(argv[2], "r");
        char *line, *o = out;
        in[fread(in, 1, sizeof in - 1, f)] = 0;
        fclose(f);
        for (c = 0, line = strtok(in, "\n"); line; line = strtok(NULL, "\n"), c++) {
            *strrchr(line, ',') = 0;     /* the line's own, then the last number's */
            char *e = strrchr(line, ',');
            o += sprintf(o, "%.*s, %d } },\n", (int)(e - line), line, set[c]);
        }
        f = fopen(argv[2], "w");
        fputs(out, f);
        fclose(f);
    }
    return 0;
}
