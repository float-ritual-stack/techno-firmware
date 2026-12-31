/* SPDX-License-Identifier: MPL-2.0 */
/* A groove from TENEMENT with things done to it at given bars, as raw stereo floats on stdout.
 *     build/drum-clip TAKE BARS [LANES] [BAR WHAT A B]...      LANES: the sounds that play, bits (0: as the take opens, -1 all)
 * WHAT: cut NAME, phrase NAME (both for the picked sound), pick LANE, dial F V, in LANE / out LANE, alone LANE, set P V, throw SEED (all eight dials of the
 * picked sound anywhere), as (the picked sound's dials as its preset has them) */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sk_core c;
static float mem[SK_MEM_FLOATS];
int main(int argc, char **argv)
{
    if (argc < 3) return fprintf(stderr, "drum-clip TAKE BARS [LANES] [BAR WHAT A B]...\n"), 1;
    const int take = atoi(argv[1]), bars = atoi(argv[2]), lanes = argc > 3 ? atoi(argv[3]) : 0;
    const double bar = 240.0 / tn_scene_bpm(take / TN_TAKES) * P_SR;
    float b[128]; long t; int i, k = 4, l;
    sk_init(&c, 7u, mem);
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, take, 0);
    for (i = 0; i < 8; i++) sk_render(&c, b, 64);
    if (lanes) for (l = 0; l < KL_N; l++) if ((c.mute >> l & 1) == (lanes >> l & 1)) tn_do(&c, O_MUTE, l, 0);
    for (t = -(long)(4 * bar); t < (long)(bars * bar); t += 64) {   /* four bars nobody hears: the rooms fill */
        while (k + 3 < argc && t + 200 >= (long)(atof(argv[k]) * bar)) {
            const char *w = argv[k + 1], *a = argv[k + 2]; const int v = atoi(argv[k + 3]);
            if (!strcmp(w, "cut")) { if (k_cut_at(a) < 0) return fprintf(stderr, "no cut %s\n", a), 1; tn_do(&c, O_CUT, k_cut_at(a), 0); }
            else if (!strcmp(w, "phrase")) { if (k_phrase_at(a) < 0) return fprintf(stderr, "no phrase %s\n", a), 1; tn_do(&c, O_PHRASE, k_phrase_at(a), 0); }
            else if (!strcmp(w, "pick")) tn_do(&c, O_PICK, atoi(a), 0);
            else if (!strcmp(w, "dial")) tn_do(&c, O_FIELD, atoi(a), v);
            else if (!strcmp(w, "in") || !strcmp(w, "out")) { if ((c.mute >> atoi(a) & 1) == (w[0] == 'i')) tn_do(&c, O_MUTE, atoi(a), 0); }
            else if (!strcmp(w, "alone")) tn_do(&c, O_ALONE, atoi(a), v ? 1 : 2);
            else if (!strcmp(w, "set")) tn_do(&c, O_DIAL, atoi(a), v);
            else if (!strcmp(w, "throw")) { uint32_t d = (uint32_t)atoi(a) * 2654435761u; for (i = 0; i < K_PROPS; i++) { int L, H; tn_ends(&c.hand.s[c.picked], i, &L, &H); d = d * 1664525u + 1013904223u; tn_do(&c, O_FIELD, i, L + (int)((d >> 8) % (uint32_t)(H - L + 1))); } }
            else if (!strcmp(w, "as")) { const int q = c.hand.s[c.picked].cut; for (i = 0; i < K_PROPS; i++) tn_do(&c, O_FIELD, i, K_CUT[q].v[i]); }
            k += 4;
        }
        sk_render(&c, b, 64);
        if (t >= 0) fwrite(b, 8, 64, stdout);
    }
    return 0;
}
