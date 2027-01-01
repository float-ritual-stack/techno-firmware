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
 *           NOTES at DRIVE puts other stones in its ring: straight, between the kicks, one pitch and a pickup, as Low End
 *           Lab's bunker rumble has its bass.
 *   KICK TO MURK   (GN_LINK) what opens the murk's filter. At 0 it sways by itself, over 13 bars. At 1 each kick opens it and it falls back
 *           over the beat (the idea is HYP-1's Links; no code of it is here). Between, some of each.
 *   VALUES  everything above that has a number can be turned: SK_PAR (core.c) has each one's name, unit, range and default.
 *           The four knobs lean on them, they do not replace them. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 71                       /* before sk.h: the knobs and the values under them */
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"
#include "p_lfo.h"

#define SK_TITLE "GNOMON"
#define SK_ABOUT "The floor of GNOMON: a kick, the same kick drowned in a dark room, and one low note that moves; KICK TO MURK goes from a murk that sways by itself to one that each kick opens."
#define APP_SETTINGS_AT 0xD8000u
#define SK_NK 4
#define GN_CTRL 32u                      /* a control tick, in samples: also the room's sample */
#define GN_TAPS 1516u                    /* 1.1 s at 1378 Hz */
#define GN_HIST (GN_TAPS + 280u)         /* what went into it: the room, and up to 200 ms before it */
#define GN_ROLL 4728u                    /* the roll: a bar at 70 BPM, at the room's rate */
#define SK_MEM_FLOATS (2u * GN_TAPS + 2u * GN_HIST + GN_ROLL)   /* the noise, the room cut from it, and its past, written twice so that it reads in one run */
#define GN_SLOTS 32u
#define GN_VOICES 2u

enum {
    GN_TEMPO, GN_RUMBLE, GN_MURK, GN_LINK,
    K_START, K_REST, K_DROP, K_LENGTH,   K_CLICK, K_TONE, K_DRIVE, K_LEVEL,   K_ATTACK, K_HOLD, K_CLEN, K_CLATE,
    R_LEVEL, R_TONE, R_DRIVE, R_LENGTH,  R_DUCK, R_BACK, R_LOW, R_LATE,
    M_ATTACK, M_LENGTH, M_PLUCK, M_LEVEL,   M_CUT, M_OPENS, M_RES, M_DRIVE,   M_BED, M_BCUT, M_BOPENS, M_DUCK,
    M_CEIL, M_LOW, M_DETUNE, M_TUNE,
    L_DEPTH, L_OPENS, L_FALL, L_SWAY,
    /* from Low End Lab, 2026-12-22. New values go at the end: the sounds people have saved are in this order (app.c) */
    R_ROLL, R_RTIME, R_SWEEP, R_EVERY, R_SHAPE,   M_BEND, M_EVERY, M_SHAPE,
    /* what moves a sound's values, two for each (GN_MOVES): the target's place in its voice's list, how far, how often, the
     * shape. The rumble's and the murk's first are the sweep and the bend above, with a target */
    K_AT, K_AD, K_AE, K_AS,   K_BT, K_BD, K_BE, K_BS,   R_AT,   R_BT, R_BD, R_BE, R_BS,   M_AT,   M_BT, M_BD, M_BE, M_BS,
    M_NOTES
};
enum { NT_WANDER, NT_DRIVE, GN_LINES };   /* which stones the murk's ring has */

/* The movements. A value a movement has hold of goes to and fro around where its dial stands, in the dial's own places, so
 * that a swing feels the same at 60 Hz as at 600. It never leaves the dial's range */
#define GN_MOVES 6
typedef struct { uint8_t voice, at, depth, every, shape; } gn_move;   /* voice 0 kick, 1 rumble, 2 murk; the rest: which values */
extern const gn_move GN_MOVE[GN_MOVES];
enum { SH_SINE, SH_TRI, SH_RAMP, SH_STEP, SH_RAND, SH_RISE, SH_FALL, GN_SHAPES };
int gn_targets(int voice);               /* how many values of a voice can be moved */
int gn_target(int voice, int i);         /* the i-th of them: its place in SK_PAR */
int gn_per_hit(int p);                   /* 1: read when the kick lands, so it moves from kick to kick */
float gn_shape(int shape, uint32_t s16, uint32_t every, float part, uint32_t who);   /* -1..1 (0..1 RISE, FALL), at 16th s16 and a part */
float gn_moved(int p, float v, float by);   /* v pushed by a part of its dial's range */
float gn_place(int p, float v);          /* where v is on its dial, 0..1 */
int gn_is_every(int p);

/* the last beat as it sounded, for the screen: each bin the most since the one before, 0..255, written as the blade passes.
 * The voices as the square root of their level, before EDIT's solo; the click by itself; how open the murk is (1.6 is full) */
#define GN_BINS 112u
enum { SC_KICK, SC_CLICK, SC_RUMBLE, SC_MURK, SC_OPEN, GN_SCOPES };

/* the five takes of 2026-12-22, as what each has that is not at its default (take 2 is the default); and the two patches
 * Evan made in Low End Lab the same day, as near as this engine comes to them */
#define GN_TAKES 5
#define GN_LAB 5
#define GN_SINISTER 6                    /* "a nice sinister energy" */
#define GN_WALK 7
#define GN_CLIMB 8
#define GN_BUNKER 9                      /* Low End Lab's own first patch: "a 'yes this is le techno' vibe" */
int gn_take(int take, int p);            /* value p in take 0..4 or one of these */
/* e detents from v: fine steps at small numbers, wider ones at large, held in the range */
int gn_step(int p, int v, int e);
/* hear one voice alone: 0 all, 1 kick, 2 rumble, 3 murk */
void gn_solo(sk_core *c, int voice);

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
    float beat_s;                        /* a beat in seconds */
    float val[SK_DEEP];                  /* every value, in its unit, as it sounds: moved or not */
    float base[SK_DEEP];                 /* where its dial stands */
    float tone_now, bend_now;            /* the swept tone, Hz, and the bend, semitones: for the screen */
    float mv[GN_MOVES];                  /* how far each movement pushes now, smoothed */
    uint8_t mv_on[GN_MOVES];             /* what it has hold of; 0 nothing (GN_TEMPO is no target) */
    float solo[3], solo_t[3];            /* kick, rumble, murk: slewed */
    /* the kick */
    uint32_t k_ph, k_n, k_nz;            /* k_n: samples since it was struck */
    uint32_t k_drop, k_settle, k_hold, k_late;   /* in samples: the first fall's end, the second's, the hold's, the click */
    float k_f, k_m1, k_m2, k_amp, k_at, k_e, k_d, k_c, k_cd, k_hc, k_dr, k_out;
    float k_last, k_rest;                /* the kick as it was a sample ago; what is left of the one before, fading */
    p_op k_hp;
    float duck, duck_to, duck_i;         /* 1 at the kick, 0 again R_BACK later: how far the others are pushed down */
    /* the room */
    float *raw, *ir, *hist;
    uint32_t w, late, cut, cut_at;       /* where the past is written; the wait; the room's length and how far it is cut */
    float *roll, roll_g, roll_t;         /* the kick again, a few 16ths late and again: into the room too */
    uint32_t roll_w, roll_n, turns;      /* where it is written, how late; whole turns of the blade */
    float cut_e, room_g, room_t;         /* its energy so far; the gain that levels it, slewed */
    p_svf_k dk1, dk2, rk0, rk1, rk2;
    p_svf d1, d2, r0, r1, r2;
    float dry, room, room_i;                /* what goes in; its output, and the step to the next */
    float send, send_t, rum, rum_t;      /* RUMBLE: into the room and out of it, slewed */
    /* the murk */
    gn_voice v[GN_VOICES];
    uint32_t vi, bed_ph[3];
    p_lfo sway;
    float link, link_t, link_hit, link_env, link_d;   /* LINK, slewed; the kick's opening, struck, smoothed, falling */
    float open, open_k, wide, wide_t, lev, lev_t;     /* how open, how fast; MURK's reach and level, slewed */
    float bed, bed_t, mlev, mlev_t, cut1, cut2, res, det, tune, bend, drive, mduck, mduck_t, rdrive, rduck, rduck_t;
    p_svf_k bed_k, top_k, low_k;
    p_svf bed_f, top_f, low_f;
    p_dc dc;
    float t_kick, t_rum, t_murk;         /* the three as they go to the sum, for a measure */
    float click, sc_env[4], sc_max[4];   /* the click alone; each one's level, held and falling; its most in this bin */
    uint8_t only;                        /* a second core, that draws: 1 + the one voice it is asked for; 0, the one that sounds */
    float lo, hi, clo, chi;              /* its voice's wave, and the click's, since the last column */
    uint32_t sc_at;                      /* the bin the blade is in: the beat starts at 0 */
    uint8_t sc[GN_SCOPES][GN_BINS];
};

/* What a beat will be, drawn before it sounds: a second core takes the state of the one that sounds, and the main loop runs it
 * on to the end of the next beat, only the voice that is asked for. The engine's own code, so the picture is the sound. A column holds the wave's lowest and highest
 * there. The last GN_PRE columns' time, the end of the beat, is drawn before the hit. For the kick the time is stretched: its
 * first 50 ms are half of the picture; the other two have it even */
#define GN_COLS 220
#define GN_PRE 10
typedef struct {
    int8_t lo[GN_COLS], hi[GN_COLS], clo[GN_COLS], chi[GN_COLS];   /* -127..127, through gn_curve */
    uint8_t line[GN_COLS];               /* the kick: its pitch (gn_pitch), 0 when it is gone; the rumble: how far it is pushed down; the murk: how open */
} gn_pic;
typedef struct {
    sk_core *g;
    float *mem;                          /* GN_AHEAD_FLOATS of its own */
    uint32_t beat, lead, j;              /* the beat it draws; samples to run before it; the column it is at */
    uint16_t at[GN_COLS + 1];            /* where each column starts, in samples from the hit */
    gn_pic p;
} gn_ahead;
int gn_curve(float a);                   /* a level, 0..127: a little of what is quiet lifted; 1.3 is the top */
uint32_t gn_beat(const sk_core *c);      /* the beat it is in, counted from the start */
void gn_columns(const sk_core *c, int voice, uint16_t *at);   /* GN_COLS + 1 starts, for this voice at this tempo */
#define GN_AHEAD_FLOATS (SK_MEM_FLOATS - GN_TAPS)
int gn_pitch(float hz);                  /* 1..255: 30 Hz to 9 kHz, an octave as tall everywhere */
void gn_ahead_start(gn_ahead *a, const sk_core *c, int voice);   /* from c as it is now; then sk_deep on a->g for what is being turned */
int gn_ahead_run(gn_ahead *a, uint32_t n);   /* n samples or so of it; 1 when the beat is drawn */

#endif
