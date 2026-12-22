/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_rng.h - the first engine's two generators (tm_rnd, the kick's click noise): xorshift32 for decisions, an LCG
 * for audio noise. Keep them apart: a decision drawn from the noise's stream moves every later sample. */
#ifndef P_RNG_H
#define P_RNG_H
#include <stdint.h>

typedef struct { uint32_t s; } p_rng;

static inline void p_rng_seed(p_rng *r, uint32_t seed) { r->s = seed ? seed : 2654435769u; }   /* never 0: xorshift sticks there */
static inline uint32_t p_rnd(p_rng *r)
{
    uint32_t x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return r->s = x;
}
static inline float p_rndf(p_rng *r) { return (float)(p_rnd(r) >> 8) * (1.0f / 16777216.0f); }   /* 0 .. 1 */
static inline int p_chance(p_rng *r, float p) { return p_rndf(r) < p; }

/* white noise, -1 .. 1, one LCG step a sample */
static inline float p_noise(uint32_t *z)
{
    *z = *z * 1664525u + 1013904223u;
    return (float)(int32_t)*z * (1.0f / 2147483648.0f);
}

#endif
