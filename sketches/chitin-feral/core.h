/* SPDX-License-Identifier: MPL-2.0 */
/* CHITIN: the voice in parts/p_chitin.h alone over the least floor that lets it be heard as it will be heard: LOW BLOW's kick on
 * every beat at 122 and its 41 Hz sub swelling back after it (parts/), nothing else. Four knobs, SHELL CRAWL SWARM
 * THREAT; PRESENCE has no knob here and wanders by itself, out of the dark, close, away again, over tens of seconds (its
 * own stream: no knob moves it). The floor never changes. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_sub.h"
#include "p_chitin_feral.h"

#define SK_TITLE "CHITIN FERAL"
#define SK_ABOUT "Something alive in the walls over a kick and a 41 Hz sub: articulated limbs of clicks, wet narrow resonances and inharmonic chirps that fall into step and scatter, coming near and going away by itself."
#define SK_NK 4
#define SK_MEM_FLOATS CHITIN_MEM_FLOATS

struct sk_core {
    chitin ch;
    p_kick kick;
    p_sub sub;
    uint32_t n, len16;                   /* samples into this 16th; a 16th */
    int step;                            /* 0..15, -1 before the first sample */
    /* PRESENCE's wander: a glide from pr_a to pr_b over pr_len samples, then a rest of pr_rest */
    p_rng pw;
    float pr, pr_a, pr_b;
    uint32_t pr_i, pr_len, pr_rest, pr_ct;
    int pr_near;                         /* the glide under way goes near */
    /* for a measure: the floor's gain (1 as built, 0 the voice alone) and the voice on (1 as built) or off (0) */
    float g_floor, g_chitin;
};

#endif
