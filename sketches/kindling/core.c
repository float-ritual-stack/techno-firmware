/* SPDX-License-Identifier: MPL-2.0 */
#include "core.h"

const char *const SK_KNOB[] = { "FIRE", "FLICKER", "ROOM", "TEMPO" };
const float SK_DEF[] = { 0.7f, 0.3f, 0.4f, 0.45f };

static const struct { const char *cut, *phrase; float from; } PLAYS[KL_N] = {   /* from: where on FIRE it comes in */
    [KL_FLOOR] = { "NIGHT WALK", "FOUR", -1.0f },
    [KL_LOW] = { "DROWNED", "BY THE BEAT", 0.05f },
    [KL_AIR] = { "REACH", "ANSWER", 0.2f },
    [KL_METAL] = { "MAIN PIPE", "KNOCK 14", 0.35f },
    [KL_VOICE] = { "DRIP", "DRIPPING 11", 0.5f },
    [KL_DUST] = { "SHAKER", "GHOSTS", 0.7f },
};

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int l;
    sk_zero(c, sizeof *c);
    k_band_init(&c->b, mem);
    for (l = 0; l < KL_N; l++) {
        k_band_put(&c->b, l, k_cut_at(PLAYS[l].cut), k_phrase_at(PLAYS[l].phrase));
        c->b.lane[l].how.turn = l > KL_LOW ? (int)(seed * (uint32_t)l & 3u) * 2 : 0;
    }
    for (l = 0; l < SK_NK; l++) sk_set(c, l, SK_DEF[l]);
}

void sk_set(sk_core *c, int k, float v)
{
    int l;
    if (k == 0)
        for (l = 0; l < KL_N; l++) c->b.lane[l].level = p_clamp(8.0f * (v - PLAYS[l].from), 0.0f, 1.0f);
    if (k == 1) {                        /* fewer of the pattern's hits, or all of them; and the drip hangs on for longer */
        for (l = KL_DUST; l < KL_N; l++) c->b.lane[l].how.trim = 0.8f * (1.0f - v);
        c->b.lane[KL_VOICE].v[3] = 70.0f + 330.0f * v;   /* (DRIP's LENGTH, ms: parts/k_cuts.h) */
    }
    if (k == 2) c->b.room = v;
    if (k == 3) c->b.bpm = 84.0f + 44.0f * v;
}

void sk_render(sk_core *c, float *lr, uint32_t n) { k_band_run(&c->b, lr, n); }
int sk_step(const sk_core *c) { return k_band_step(&c->b); }
