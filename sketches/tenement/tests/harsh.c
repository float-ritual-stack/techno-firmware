/* SPDX-License-Identifier: MPL-2.0 */
/* METAL does not turn harsh by itself (lf1m, 2026-12-29: "seems like its really easy for metal to end up in some harsh lands").
 *   cc -O2 -std=c99 -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/harsh.c sketches/tenement/core.c -lm -o build/harsh && build/harsh
 * SWEATBOX's first take, HEAT at 50, 74 (where the take has it) and 100; each of METAL's presets alone; what it has at 1.5 to 7 kHz, against the whole
 * take as it opens. And in every take with a pipe in it, the dial that digs it up, both ways: the blow's top is not over what the take has as it is
 * written, a softer pipe's not over LOCKER's as that is (2026-12-30: "glitch overload crunchy"; it was up to eight times that). As each preset stands it stays under the take's own loudness; and each of its rough dials, two fifths up its way, is still there or close to it (HEAT all the way up: 6 dB over) */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static sk_core c, c0, c1;
static float mem[SK_MEM_FLOATS], mem0[SK_MEM_FLOATS], mem1[SK_MEM_FLOATS];
static double z[3][2], q[3][5];
static void filter(int k, int high, double hz)
{
    const double w = 2.0 * 3.14159265 * hz / P_SR, al = sin(w) * 0.7071, cs = cos(w), a0 = 1.0 + al, b = high ? 0.5 * (1.0 + cs) : 0.5 * (1.0 - cs);
    q[k][0] = b / a0; q[k][1] = (high ? -2.0 : 2.0) * b / a0; q[k][2] = b / a0; q[k][3] = -2.0 * cs / a0; q[k][4] = (1.0 - al) / a0;
}
static double run(int k, double x)
{
    const double y = q[k][0] * x + z[k][0];
    z[k][0] = q[k][1] * x - q[k][3] * y + z[k][1]; z[k][1] = q[k][2] * x - q[k][4] * y;
    return y;
}
static double level(int bars, int top)
{
    const long n = (long)((float)bars * 240.0f / tn_scene_bpm(c.hand.name / TN_TAKES) * P_SR);
    float b[128];
    double e = 0.0, x;
    long t, i;
    memset(z, 0, sizeof z);
    for (t = 0; t < n; t += 64) {
        sk_render(&c, b, 64);
        for (i = 0; i < 64; i++) { x = 0.5 * (double)(b[2 * i] + b[2 * i + 1]); x = top ? run(2, run(1, run(0, x))) : run(0, x); e += x * x; }
    }
    return 10.0 * log10(e / (double)n + 1e-12);
}
static float spit(int take, int dial, int at, float *kit)   /* the most of the blow's top in some three bars, the pipe alone; 0: no pipe. kit: and with its cut as that is written */
{
    const k_lane *n = &c.b.lane[KL_METAL];
    float b[2 * TN_CTL], most = 0.0f, x, hand;
    int i;
    sk_init(&c, 7u, mem);
    tn_do(&c, O_TAKE, take, 0); tn_do(&c, O_ALONE, KL_METAL, 1);
    for (i = 0; i < (int)(P_SR * 0.6f / (float)TN_CTL); i++) sk_render(&c, b, TN_CTL);
    if (dial >= 0) tn_do(&c, O_DIAL, P_BIG + dial, at);
    for (i = 0; i < (int)(P_SR * 7.0f / (float)TN_CTL); i++) {
        sk_render(&c, b, TN_CTL);
        if (n->cut < 0 || K_CUT[n->cut].voice != KV_METAL) continue;
        x = ((const kv_metal *)(const void *)&n->s)->thud * ((const kv_metal *)(const void *)&n->s)->tc;
        most = x > most ? x : most;
        hand = 2.0f * (float)K_CUT[n->cut].v[KT_HAND];   /* (twice: piped()) */
        *kit = 1.15f * 0.008f * hand * kv_metal_over(hand) * kv_metal_thud((float)K_CUT[n->cut].v[KT_WITH]);
    }
    return most;
}
int main(void)
{
    float made, x, kit = 0.0f;
    static const int heat[3] = { 50, 74, 100 }, rough[4] = { KT_WITH, KT_RATTLE, KT_SHAKE, KT_HAND };
    double all, as, up;
    int cut, h, d, lo, hi, bad = 0, n = 0;
    sk_init(&c, 7u, mem);
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, 8, 0); tn_do(&c, O_ALL, 0, 0);
    filter(0, 1, 500.0); level(8, 0);
    c0 = c; memcpy(mem0, mem, sizeof mem);
    all = level(8, 0);
    filter(0, 1, 1500.0); filter(1, 1, 1500.0); filter(2, 0, 7000.0);
    for (cut = 0; cut < K_CUTS; cut++) {
        if (K_CUT[cut].voice != KV_METAL)
            continue;
        for (h = 0; h < 3; h++) {
            c = c0; memcpy(mem, mem0, sizeof mem);
            tn_do(&c, O_DIAL, P_BIG, heat[h]); tn_do(&c, O_PICK, KL_METAL, 0); tn_do(&c, O_CUT, cut, 0); tn_do(&c, O_ALONE, KL_METAL, 1);
            c1 = c; memcpy(mem1, mem, sizeof mem);
            level(1, 1); as = level(4, 1) - all;
            n++;
            if (as > 0.5) { bad++; printf("FAILED  %s, HEAT %d: %+.1f dB as it stands\n", K_CUT[cut].name, heat[h], as); }
            for (d = 0; d < 4; d++) {
                c = c1; memcpy(mem, mem1, sizeof mem);
                tn_ends(tn_heard(&c, KL_METAL), rough[d], &lo, &hi);
                tn_do(&c, O_FIELD, rough[d], tn_field(tn_heard(&c, KL_METAL), rough[d]) + 2 * (hi - tn_field(tn_heard(&c, KL_METAL), rough[d])) / 5);
                level(1, 1); up = level(4, 1) - all;
                n++;
                if (up > (h == 2 ? 6.0 : 0.5) && up > as + 5.0) { bad++; printf("FAILED  %s, HEAT %d, %s two fifths up: %+.1f dB, from %+.1f\n", K_CUT[cut].name, heat[h], K_VOICE[KV_METAL].prop[rough[d]].label, up, as); }
            }
        }
    }
    for (cut = 0; cut < TN_SCENES * TN_TAKES; cut++) {
        if ((made = spit(cut, -1, 0, &kit)) <= 0.0f)
            continue;
        made = kit > made ? kit : made;
        for (d = 0; d < 4; d++)
            for (h = 0; h < 2; h++)
                if (TN_BIG[cut / TN_TAKES][d].to[h][A_SINK] < 0) {
                    n++;
                    x = spit(cut, d, 100 * h, &kit);
                    if (x > 1.3f * made && x > (1.7f * made < 5.3f ? 1.7f * made : 5.3f)) { bad++; printf("FAILED  %s, %s at %d: its blow spits, %.1f times what is written\n", tn_take_name(cut), TN_BIG[cut / TN_TAKES][d].name, 100 * h, (double)(x / made)); }
                }
    }
    printf("%d of %d places of METAL's: harsh\n", bad, n);
    return bad > 0;
}
