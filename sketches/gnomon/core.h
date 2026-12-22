/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON, its floor: the kick, the rumble and the murk of the browser piece of that name, for the FM-1. Its other rings
 * (sub, bits, hats), the hands on them, the weather and the dial are not here.
 *   CLOCK   there is no step counter. A blade turns once in two bars; each ring has an angle of its own and 32 places for
 *           stones, the odd ones 0.11 of a place late (the swing). A stone sounds when the blade, less its ring's angle,
 *           crosses it. Both rings stand still here: nothing turns them yet.
 *   KICK    a sine that falls in two pieces (227 to 58 Hz in 35 ms, then to 45 Hz by 200 ms), held for 35 ms and then
 *           falling, longer at a slow tempo; a little knock of noise over 2.2 kHz.
 *   RUMBLE  the kick, drowned: through 1.1 s of a dark room, low-passed at 130 Hz, driven, low-passed at 105 Hz, and out of
 *           the next kick's way. The room is a real convolution at a 32nd of the sample rate (1378 Hz): only what is under
 *           some 150 Hz of it is ever heard. Mono.
 *   MURK    one low note that moves (F2, now and then E flat or A flat, bending on two of its places) and a bed of three
 *           saws under it (F1, F1 a quarter hertz up, C2). Nothing over some 700 Hz.
 *   LINK    what opens the murk's filter. At 0 it sways by itself, over 13 bars. At 1 each kick opens it and it falls back
 *           over the beat (the idea is HYP-1's Links; no code of it is here). Between, some of each. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"
#include "p_lfo.h"

#define SK_TITLE "GNOMON"
#define SK_ABOUT "The floor of GNOMON: a kick, the same kick drowned in a dark room, and one low note that moves; LINK goes from a murk that sways by itself to one that each kick opens."
#define SK_NK 4
#define GN_CTRL 32u                      /* a control tick, in samples: also the room's sample */
#define GN_TAPS 1516u                    /* 1.1 s at 1378 Hz */
#define SK_MEM_FLOATS (3u * GN_TAPS)     /* the room, and what went into it, written twice so that it reads in one run */
#define GN_SLOTS 32u
#define GN_VOICES 2u

enum { GN_TEMPO, GN_RUMBLE, GN_MURK, GN_LINK };

typedef struct {
    uint32_t ph, ph2;                    /* the saw's phase, and the triangle's, 7 cents up */
    float hz, hz_to, hz_k;               /* the note, and where a bend is going */
    float amp, at, ak, dk;               /* its strength; the attack's ramp and step; the fall's factor */
    float fall;                          /* the filter's own fall after the strike, 1 to 0 */
    float vel;
    p_svf_k k;
    p_svf f;
} gn_voice;

struct sk_core {
    /* the clock */
    uint32_t blade, inc, ct;             /* two bars are a full turn; samples into this control tick */
    uint32_t a_kick, a_murk;             /* the rings' angles */
    float slow, beat_s;                  /* how much longer things ring at this tempo; a beat in seconds */
    float knob[SK_NK];
    /* the kick */
    uint32_t k_ph, k_n, k_nz;            /* k_n: samples since it was struck */
    float k_f, k_m1, k_m2, k_amp, k_e, k_d, k_c, k_cd;
    p_op k_hp;
    float duck, duck_to, duck_i;                  /* 0.24 at the kick, 1 again 200 ms later */
    /* the room */
    float *ir, *hist;
    uint32_t w;
    p_svf_k dk1, dk2, rk0, rk1, rk2;
    p_svf d1, d2, r0, r1, r2;
    float dry, room, room_i;                /* what goes in; its output, and the step to the next */
    float send, send_t, rum, rum_t;      /* RUMBLE: into the room and out of it, slewed */
    /* the murk */
    gn_voice v[GN_VOICES];
    uint32_t vi, bed_ph[3];
    p_lfo sway;
    float link, link_t, link_hit, link_env, link_d;   /* LINK, slewed; the kick's opening, struck, smoothed, falling */
    float open, wide, wide_t, lev, lev_t;             /* how open; MURK's reach and level, slewed */
    p_svf_k bed_k, top_k, low_k;
    p_svf bed_f, top_f, low_f;
    p_dc dc;
    float t_kick, t_rum, t_murk;         /* the three as they go to the sum, for a measure */
};

#endif
