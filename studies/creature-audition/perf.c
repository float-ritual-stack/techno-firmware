/* Plays CHITIN (parts/p_chitin.h through its sketch core), writes its stem, the kick+sub floor, and every click as an event.
 * perf LEASH BARS creature.f32 floor.f32 events.txt */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
static sk_core c, fl; static float mem[2][SK_MEM_FLOATS];
int main(int a, char **v)
{
    float leash = (float)atof(v[1]); uint32_t n, i, last = 0;
    FILE *fc = fopen(v[3], "wb"), *ff = fopen(v[4], "wb"), *fe = fopen(v[5], "w");
    (void)a;
    sk_init(&c, 7, mem[0]); sk_init(&fl, 7, mem[1]);
    sk_set(&c, 2, leash);
    c.g_floor = 0; fl.g_chitin = 0;
    n = c.len16 * 16u * (uint32_t)atoi(v[2]);
    for (i = 0; i < n; i++) {
        float y[2], z[2];
        c.pr = c.pr_a = c.pr_b = 0.85f; c.pr_i = 0; c.pr_len = 1u << 30;   /* near and holding still, so nothing fades mid-comparison */
        sk_render(&c, y, 1); sk_render(&fl, z, 1);
        fwrite(y, 4, 2, fc); fwrite(z, 4, 2, ff);
        while (last < c.ch.ev_n) {
            uint32_t e = last++ % CHITIN_EV; chitin_limb *l = &c.ch.L[c.ch.ev_l[e]];
            fprintf(fe, "%u %d %d %.3f %.4f %d %d %d %.4f %.4f %d\n", c.ch.ev_t[e], c.ch.ev_l[e], c.ch.ev_j[e], (double)l->hz,
                    (double)(l->fe0 / (0.35f + 0.35f * c.ch.knob[CHITIN_SHELL])), l->fig, l->facc, l->fend,
                    (double)l->gl, (double)l->gr, c.ch.step);
        }
    }
    {   /* host cost of the voice alone, in blocks of 256 */
        static float b[512]; clock_t t0 = clock(); int k;
        for (k = 0; k < 6000; k++) { for (i = 0; i < 512; i++) b[i] = 0; sk_render(&c, b, 256); }
        printf("chitin sketch (voice+silent floor) %.1f ns/sample\n", 1e9 * (double)(clock() - t0) / CLOCKS_PER_SEC / (6000.0 * 256));
    }
    return 0;
}
