/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_kick.h with nothing new turned up is the kit's kick, sample for sample: the kit's six, through both, forty hits of each at
 * changing levels, cut short and left to ring. And th_pos / th_at give back every value of every dial, and a fat dial there and back too.
 *     cc -O2 -Isketches/common -Iparts -Isketches/thump sketches/thump/tests/same.c sketches/thump/core.c -o /tmp/same && /tmp/same */
#include "core.h"
#include <stdio.h>
#include <string.h>
int main(void)
{
    int c, i, bad = 0, first = k_cut_first(KL_FLOOR);
    for (c = first; c < first + k_cut_count(KL_FLOOR); c++) {
        const int16_t *q = K_CUT[c].v;
        float p[8];
        static kv_kick a;
        static kx_kick b;
        k_env e = { 0, 0, 1.0f, 0.0f, 0 };
        kx_vals v = { 0 };
        long t, n = 0, diff = 0;
        for (i = 0; i < 8; i++) p[i] = q[i];
        memset(&a, 0, sizeof a);
        memset(&b, 0, sizeof b);
        v.top = p[0]; v.rest = 0.1f * p[1]; v.drop = p[2]; v.hold = p[3]; v.length = p[4]; v.click = p[5]; v.click_at = p[6]; v.drive = 0.1f * p[7];
        v.click_ms = 3.0f; v.dark = KX_OPEN;
        for (t = 0; t < 40; t++) {
            k_hit h = { 0.5f + 0.02f * t, 0, 0, 0, 0, 0, 0 };
            int m = t % 3 ? 640 : 3000;
            kv_kick_strike(&a, p, &e, &h);
            kx_strike(&b, &v, h.vel);
            while (m--) {
                float l[32] = { 0 }, r[32] = { 0 }, o[32] = { 0 };
                kv_kick_run(&a, p, &e, l, r, 32);
                kx_run(&b, &v, o, 32, 0);
                for (i = 0; i < 32; i++, n++) diff += l[i] != o[i];
            }
        }
        printf("%-11s %ld of %ld samples differ\n", K_CUT[c].name, diff, n);
        bad |= diff != 0;
    }
    for (c = T_OWN; c <= T_LEVEL; c++)
        for (i = SK_PAR[c].lo; i <= SK_PAR[c].hi; i++)
            if (th_at(c, th_pos(c, (float)i)) != i) { printf("%s %d comes back as %d\n", SK_PAR[c].name, i, th_at(c, th_pos(c, (float)i))); bad = 1; break; }
    for (c = 0; c < TH_KICKS; c++) {
        th_set s;
        int k, was[T_NOWN];
        memset(&s, 0, sizeof s);
        th_load(&s, TH_KICK[c].v);
        for (i = 0; i < T_NOWN; i++) if ((was[i] = th_value(&s, T_OWN + i)) != TH_KICK[c].v[i]) { printf("%s %s\n", TH_KICK[c].name, SK_PAR[T_OWN + i].name); bad = 1; }
        for (k = 0; k < 4; k++) { th_turn(&s, k, 100); th_turn(&s, k, -100); th_turn(&s, k, 0); }
        for (i = 0; i < T_NOWN; i++) bad |= th_value(&s, T_OWN + i) != was[i];
        for (k = 0; k < 4; k++) th_turn(&s, k, 70 - 45 * k);
        for (i = T_OWN; i <= T_LEVEL; i++) {   /* under all four, a value's own dial still sets what it says */
            int x = (SK_PAR[i].lo + 2 * SK_PAR[i].hi) / 3;
            th_turn(&s, i, x);
            if (th_value(&s, i) != x) { printf("%s under the fat dials: %d, not %d\n", SK_PAR[i].name, th_value(&s, i), x); bad = 1; }
        }
    }
    puts(bad ? "FAILED" : "the same: ok");
    return bad;
}
