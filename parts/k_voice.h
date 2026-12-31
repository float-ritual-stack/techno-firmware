/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_voice.h - the kit: what a VOICE is, and what a CUT is. Think of a component and its variants.
 *
 *   a VOICE   the component: some code, and eight props with a name, a unit, a range and a sentence each (k_prop). It knows
 *             nothing of patterns, lanes, levels or who else plays
 *   a CUT     a variant: a voice, eight prop values, the toy it was cut from, a level and a look (k_cuts.h)
 *   a PHRASE  when it is struck, and on which note (k_phrase.h)
 *
 * The life of a voice, always on a buffer of n <= K_TICK samples that it ADDS to:
 *   strike(state, props, env, hit)      a hit, now. The hit's place in time is the caller's: split the buffer there
 *   run(state, props, env, l, r, n)     sound; 0 if it added none, and need not be mixed. Props may be different at every call: that is how anything moves them
 * State is plain memory, all zero to begin with. A voice that has rung out costs next to nothing.
 * No libm, no libc, no double, no struct set whole (the FM-1 has no memset). */
#ifndef K_VOICE_H
#define K_VOICE_H
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define K_TICK 32u
#define K_PROPS 8

typedef struct {
    const char *label, *unit;            /* 8 letters at most, capitals; "HZ" */
    int16_t lo, hi, def;
    uint8_t dec;                         /* how many of its digits are decimals */
    const char *say;                     /* what turning it does, a plain sentence */
} k_prop;

typedef struct {
    float vel;                           /* 0..1.3 */
    float hz;                            /* the phrase's note, in the octave from the key's root; each voice has a TUNE of its own */
    float len;                           /* how long the note is held, samples */
    uint8_t col;                         /* where in the bar, 0..15: for what sits left and right */
    uint8_t slide;                       /* come from the note before */
    uint8_t accent;
    uint32_t n;                          /* counts up for ever: what differs from hit to hit hangs on it */
    float root;                          /* the same without the phrase's own note in it: what speaks does not sing. (Only where vowel is not 0) */
    uint8_t vowel;                       /* 1..5, A E I O U: what a name says here (k_phrase.h), for what has a throat. 0: nothing in particular */
    uint8_t echo, room, how;             /* how this one hit is played (k_when.h). 0, 0, 0: as they all are */
#ifdef K_STEPS                           /* a hand has drawn on its step (k_phrase.h) */
    uint8_t drawn, glide;                /* how hard is a hand's; it comes sliding from the note before, whatever the voice does by itself */
    float force;                         /* drawn: -1 hardly .. 0 as a plain hit .. 1 as hard as it goes. It opens with it, not only gets louder */
#endif
} k_hit;
#ifdef K_STEPS
#define K_UNDRAWN , 0, 0, 0.0f          /* the end of one that is written out */
#else
#define K_UNDRAWN
#endif

typedef struct {
    const float *floor;                  /* what the floor lane plays in these samples: what shakes the metal */
    const float *wet;                    /* the same in a big low room (k_room.h): what a drowned rumble is made of. Or 0 */
    float open;                          /* 1: as it is. More: every filter opens. Another lane's loudness can be on it */
    float bright;                        /* -1..1: the bar's slow lean, for what breathes */
    const float (*bar)[16];              /* or 0. What makes the bar's sixteen hits differ, when it is to be the same bar each time (k_smear.h) */
#ifdef K_STEPS
    float bend;                          /* the newest note is this many times where it is going: a slide on its way there. 1: it is there */
#endif
} k_env;
#ifdef K_STEPS
#define K_BENT(e, hz) ((hz) * (e)->bend)
#define K_BENT_IF(e, newest, hz) ((newest) ? (hz) * (e)->bend : (hz))   /* where notes ring on beside each other only the newest slides */
#define K_GLIDES(h) ((h)->glide)
static inline uint32_t k_bent_inc(const k_env *e, uint32_t inc) { return e->bend == 1.0f ? inc : (uint32_t)((float)inc * e->bend); }
#else
#define K_BENT(e, hz) (hz)
#define K_BENT_IF(e, newest, hz) (hz)
#define K_GLIDES(h) 0
#define k_bent_inc(e, inc) (inc)
#endif

typedef struct {
    const char *name, *about;
    uint16_t size;                       /* of its state, bytes */
    k_prop prop[K_PROPS];
    void (*strike)(void *s, const float *v, const k_env *e, const k_hit *h);
    int (*run)(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n);
} k_voice;

/* ------------------------------------------------ what more than one voice leans on --- */
static inline float k_abs(float x) { return x < 0.0f ? -x : x; }
static inline float k_mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float k_semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static inline float k_saw(uint32_t ph) { return (float)(int32_t)ph * (1.0f / 2147483648.0f); }
static inline float k_tri(uint32_t ph) { return 2.0f * k_abs(k_saw(ph)) - 1.0f; }
static inline float k_fall60(float ms) { return p_fall(0.001f / 6.9078f * ms); }   /* down 60 dB in so many ms */
static inline float k_gain(float db) { return p_exp2(db * (1.0f / 6.0206f)); }

static inline float k_hash(uint32_t a, uint32_t b, uint32_t c)   /* 0..1, always the same for the same three */
{
    uint32_t z = a * 2654435761u ^ (b + 0x7F4A7C15u) * 0x9E3779B1u ^ (c + 0x3C6EF372u) * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 16777216.0f);
}

/* a square's or a saw's edge, rounded over a sample to each side (polyBLEP) */
static inline float k_edge(uint32_t ph, uint32_t inc)
{
    float t;
    if (!inc)
        return 0.0f;
    if (ph < inc) {
        t = (float)ph / (float)inc;
        return t + t - t * t - 1.0f;
    }
    if (ph > 0u - inc) {
        t = -(float)(0u - ph) / (float)inc;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
static inline float k_saw_soft(uint32_t ph, uint32_t inc) { return k_saw(ph) - k_edge(ph + 0x80000000u, inc); }

static inline float k_driven(float d, float x)   /* d 1: as it is; more: into the clip, as loud */
{
    float w = d - 1.0f, y;
    if (w <= 0.0f)
        return x;
    y = p_soft(d * x);
    return w < 1.0f ? x + (y - x) * w : y;
}

/* where a hit sits between the speakers, -1..1, as much power everywhere, 1 and 1 in the middle */
static inline void k_pan(float p, float *l, float *r)
{
    uint32_t q = (uint32_t)((p_clamp(p, -1.0f, 1.0f) + 1.0f) * 536870912.0f);
    *l = 1.4142f * p_sin(0x40000000u - q);
    *r = 1.4142f * p_sin(q);
}
static inline float k_side(const k_hit *h, float wide, uint32_t who)
{
    float x = 2.0f * k_hash(h->col, who, 3u) - 1.0f;
    return wide < 0.0f ? -0.01f * wide * (x < 0.0f ? 0.6f * x - 0.4f : 0.6f * x + 0.4f) : 0.01f * wide * x;   /* under 0: as far, and none in the middle */
}

/* a filter's corner, opened by what opens it, held where the filter is good */
static inline float k_open(const k_env *e, float hz) { return p_clamp(hz * e->open, 30.0f, 15000.0f); }
#endif
