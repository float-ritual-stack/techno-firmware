/* SPDX-License-Identifier: MPL-2.0 */
/* REST: which of a groove's sounds are here, so that they are not all here at once. The patterns stay as they are; one sound at a time
 * fades out over two bars, sits out some whole phrases, and comes back at full strength on a one.
 *
 * Sound 0 is the kick: never touched. One other is the LOW: it is never away for more than twelve bars, and never with fewer than two others here. How many are here goes up and down
 * like a tide, about a hundred bars from one low to the next. A sound that a hand is on comes at once and stays for sixteen bars.
 * With `most` at the number of sounds less the kick, every g is exactly 1 and nothing is drawn: the toy as it was without this.
 *
 *   k_rest_init(&r, 6, 1, 0x06, seed);            six sounds, 1 is the low, it opens with 1 and 2
 *   k_rest_bar(&r, most, muted);                  just before a bar's first hit; returns the sounds that came back on this one
 *   k_rest_run(&r, bars);                         now and then: this much of a bar has passed
 *   level * r.g[l]                                and don't strike it at r.g[l] == 0 */
#ifndef K_REST_H
#define K_REST_H
#include "p_rng.h"
#define K_REST_N 8
typedef struct {
    uint8_t n, low, in;                  /* in: a bit a sound */
    uint8_t hold[K_REST_N];              /* bars left that a hand keeps it */
    uint16_t since[K_REST_N];            /* bars since it came or went */
    int16_t next;                        /* bars until the next change */
    uint32_t bar;
    float g[K_REST_N];
    p_rng dice;
} k_rest;

static inline void k_rest_init(k_rest *r, int n, int low, unsigned in, uint32_t seed)
{
    int l;
    r->n = (uint8_t)n; r->low = (uint8_t)low; r->in = (uint8_t)(in | 1u);
    r->next = 8; r->bar = 0;
    for (l = 0; l < K_REST_N; l++) {
        r->hold[l] = 0;
        r->since[l] = (uint16_t)(8 + (l * 5) % 7);
        r->g[l] = r->in >> l & 1u || l >= n ? 1.0f : 0.0f;
    }
    p_rng_seed(&r->dice, seed * 2654435761u + 77u);
}
static inline void k_rest_put(k_rest *r, int l, int in)
{
    if ((r->in >> l & 1u) == (unsigned)in)
        return;
    r->in ^= (uint8_t)(1u << l);
    r->since[l] = 0;
    if (in)
        r->g[l] = 1.0f;
}
static inline void k_rest_touch(k_rest *r, int l) { k_rest_put(r, l, 1); r->g[l] = 1.0f; r->hold[l] = 16; }

/* the one that has been in (or out) longest, more or less; -1: none that may */
static inline int k_rest_pick(k_rest *r, int in, unsigned muted)
{
    int l, best = -1, n = 0;
    float top = 0.0f;
    for (l = 1; l < r->n; l++)
        n += (int)((r->in & ~muted) >> l & 1u);
    for (l = 1; l < r->n; l++) {
        float w = ((float)r->since[l] + 1.0f) * (0.5f + p_rndf(&r->dice));
        if ((int)(r->in >> l & 1u) != in || muted >> l & 1u || (in && (r->hold[l] || r->since[l] < 8)))
            continue;
        if (in && l == r->low) {
            if (n < 3)                   /* never one thin sound over a kick and nothing under it */
                continue;
            w *= 0.4f;
        }
        if (w > top) { top = w; best = l; }
    }
    return best;
}
static inline unsigned k_rest_bar(k_rest *r, int most, unsigned muted)
{
    int l, n = 0, want, a, b;
    unsigned was = 0;
    for (l = 0; l < r->n; l++)
        was |= r->g[l] > 0.0f ? 1u << l : 0u;
    if (most >= r->n - 1) {
        for (l = 1; l < r->n; l++) { k_rest_put(r, l, 1); r->g[l] = 1.0f; }
        return ~was & r->in;
    }
    for (l = 1; l < r->n; l++) {
        r->since[l] = (uint16_t)(r->since[l] < 60000u ? r->since[l] + 1u : r->since[l]);
        r->hold[l] = (uint8_t)(r->hold[l] ? r->hold[l] - 1 : 0);
        n += (int)((r->in & ~muted) >> l & 1u);
    }
    r->next--;
    if (r->bar++ & 3u)                   /* only where a phrase starts */
        return 0;
    if (!(r->in >> r->low & 1u) && !(muted >> r->low & 1u) && r->since[r->low] >= 12) {
        k_rest_put(r, r->low, 1);
        if (n >= most && (a = k_rest_pick(r, 1, muted | 1u << r->low)) >= 0)
            k_rest_put(r, a, 0);
        r->next = r->next < 8 ? 8 : r->next;
        return ~was & r->in;
    }
    if (n > most) {                      /* turned down, or a hand brought one */
        if ((a = k_rest_pick(r, 1, muted)) >= 0)
            k_rest_put(r, a, 0);
        return 0;
    }
    if (r->next > 0)
        return 0;
    /* the tide: up from one or two to `most` and back */
    a = (int)((r->bar + 24u) % 96u);
    a = a < 48 ? a : 96 - a;
    b = most > 2 ? most - 2 : 1;
    want = b + ((most - b) * a + 24) / 48;
    if (n > want && n > 1) {
        if ((a = k_rest_pick(r, 1, muted)) >= 0)
            k_rest_put(r, a, 0);
    } else if (n < want) {
        if ((b = k_rest_pick(r, 0, muted)) >= 0)
            k_rest_put(r, b, 1);
    } else {                             /* as many as there should be: one for another */
        a = k_rest_pick(r, 1, muted);
        b = k_rest_pick(r, 0, muted);
        if (a >= 0 && b >= 0) { k_rest_put(r, a, 0); k_rest_put(r, b, 1); }
    }
    r->next = (int16_t)(8 + 4 * (int)(p_rndf(&r->dice) * 2.99f));
    return ~was & r->in;
}
static inline void k_rest_run(k_rest *r, float bars)
{
    int l;
    for (l = 1; l < r->n; l++)
        if (!(r->in >> l & 1u) && r->g[l] > 0.0f) {
            r->g[l] -= r->g[l] > 0.3f ? 0.5f * bars : 0.25f * bars;   /* two bars and a bit */
            r->g[l] = r->g[l] < 0.0f ? 0.0f : r->g[l];
        }
}
#endif
