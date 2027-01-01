/* SPDX-License-Identifier: MPL-2.0 */
/* SINE WALL, for the FM-1: scene III of lf1m's browser piece "tarantula / mutation", as something to put hands on.
 *   FLOOR   the kick and the clicks: the same columns all the way through. (Now and then the kick leaves out two beats.)
 *   TIDE    all the rest comes and goes over it, each sound at its own slow rate, column by column and louder: the buzz every 40
 *           bars, the wall every 56, the hum every 34 and never quite gone. They meet differently every time. While the buzz is
 *           out it changes, so it is something else that comes back. Slower still, it all comes a little apart, and mends.
 *   MOOD    slower than all of that, the whole moves from one mood to another: eight of them, some two minutes each, in another
 *           order every time round, and never twice quite the same. That is the sound EIGHT MOODS; all the others stay in THE WALL. A mood bends the values of every sound but the kick's place
 *           (it stays where it is), changes the hum's chord, and leaves some sounds out. THE WALL is the values as they are.
 *           And each sound that has been away comes back a little other than it left; in THE WALL only after its first eight
 *           minutes, and from then on some of the buzzes loop in 12 to 15 columns, so that the bars walk over the kick, and
 *           the wall and the pips sit a turn out now and then.
 *   COLUMN  a 16th. Sixteen columns are the bar, the screen and the white keys, all three.
 *   HUM     three sines: the root, 1.5 and 2.003 times it. BREATH adds a second root a part of a Hz off, and they swell together.
 *   KICK    a sine from 64 to 46 Hz and half a hundredth of a second of noise.
 *   CLICK   the noise alone, over 3 kHz, five in a bar.
 *   BUZZ    a square wave ring-modulated by a sine 2.71 times as high, gated. Each hit lights its column.
 *   WALL    low-passed noise, gated in 16ths.
 *   PIP     four short high sines, every other bar.
 *   LINE    the red sine that only drifted over the page there: here it is what moves things. Each voice can hang one of its
 *           values on it. A hit takes the line's height at its own column, at that moment, so what bends a sound is where the
 *           line crosses its bar.
 * What it opens with is the scene as the page has it (its numbers are the defaults here); the page's way through it, a build, a
 * gap with a riser and a new start every 32 bars, is not here: lf1m likes a pattern that stays while things fade over it. Nothing of the page's code is here but
 * the numbers, the patterns' formula and its random generator, so that the rounds fall as they do there. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 107                      /* before sk.h: every value */
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define SK_TITLE "SINE WALL"
#define SK_ABOUT "Scene III of tarantula / mutation: a low hum, a clicky sine kick that stays where it is, and buzzing bars, pips and a wall of noise that come and go over it like tides, each at its own slow rate. Sixteen columns, sixteen white keys."
#define APP_SPLASH_RGB RGB(255, 40, 60)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 240u)      /* a bar is as tall as the screen */
#define APP_SETTINGS_AT 0xDA000u
#define SK_NK 4
#define SW_COLS 16
#define SW_CTRL 32u                      /* a control tick, in samples */
#define SW_NOTES 4
#define SW_ROOM (1103u + 1321u + 1543u + 1801u + 142u + 379u)   /* the room's lines, at half the sample rate */
#define SK_MEM_FLOATS SW_ROOM
#define SK_AUD_START(c) sw_jump((c), 26)   /* the renderer's audibility check starts here: the buzz on its way out, the wall in */

#define SK_AUD_ALONE(c, p) sw_alone((c), (p))   /* and hears each voice's values on that voice alone: a click is 30 dB under the kick */

enum { SW_HUM, SW_KICK, SW_CLICK, SW_BUZZ, SW_WALL, SW_PIP, SW_VOICES };

enum {
    SW_TEMPO, H_LEVEL, Z_LEVEL, W_LEVEL,                                   /* the four the renderer calls knobs */
    H_FIFTH, H_OCT, H_BEAT, H_TUNE, H_RISE, H_DUCK, H_DRIVE, H_ROOM, H_TIDE, H_EBB, H_BREATH,
    L_WAVES, L_TRAVEL, L_HEIGHT, L_SHAPE,
    K_LEVEL, K_TOP, K_REST, K_DROP, K_LENGTH, K_CLICK, K_TONE, K_CLEN, K_DRIVE, K_ROOM, K_HITS, K_TURN, K_OWN, K_IN, K_AT, K_BY, K_GONE, K_EVERY,
    T_LEVEL, T_TONE, T_LENGTH, T_SPLIT, T_SPREAD, T_ROOM, T_HITS, T_TURN, T_OWN, T_IN, T_AT, T_BY, T_TIDE, T_EBB,
    Z_RING, Z_TUNE, Z_STEP, Z_LENGTH, Z_LOW, Z_HOLD, Z_SPREAD, Z_ROOM, Z_HITS, Z_TURN, Z_OWN, Z_IN, Z_AT, Z_BY, Z_TIDE, Z_EBB,
    W_TONE, W_OPENS, W_RES, W_LENGTH, W_ACCENT, W_WIDTH, W_ROOM, W_HITS, W_TURN, W_OWN, W_IN, W_AT, W_BY, W_TIDE, W_EBB,
    I_LEVEL, I_TUNE, I_LENGTH, I_RUN, I_EVERY, I_ROOM, I_OWN, I_IN, I_AT, I_BY, I_TIDE, I_EBB,
    R_MUTATE, R_CRUMBLE, R_CTIDE, R_SLIP, R_FILL, R_FADE, R_MTIME, R_MTONE, R_SQUEEZE,
    M_WHICH, M_FAR, M_EVERY, M_CROSS,                                      /* (at the end: saved sounds keep their places) */
    SW_NVAL
};
enum { LS_SINE, LS_TRI, LS_RAMP, LS_STEP, LS_JAG, LS_SHAPES };
enum { MU_NOTHING, MU_TURN, MU_HITS, MU_RING, MU_KEY, MU_KINDS };   /* what changes while the buzz is out: each has the ones before it */

/* one voice's pattern, as values: how many hits, turned how far, the hand's own columns instead (0: none), the bar it comes in,
 * what of it hangs on the line and how far. -1: it has none of that */
typedef struct { int8_t hits, turn, own, in, at, by, level, room, tide, ebb; } sw_part;
extern const sw_part SW_PART[SW_VOICES];
int sw_targets(int voice);               /* how many of a voice's values can hang on the line */
int sw_target(int voice, int i);         /* the i-th: its place in SK_PAR */
float sw_moved(int p, float v, float by);   /* v pushed by the line, by -1..1 */
int sw_step(int p, int v, int e);        /* e detents from v */

#define SW_MOODS 8
#define SW_BENT 44                       /* how many values a mood bends */
extern const char *const SW_MOOD[SW_MOODS];

#define SW_SOUNDS 6
extern const char *const SW_SOUND[SW_SOUNDS];
int sw_sound(int k, int p);              /* value p of factory sound k */

/* what a hit was, for the screen: written when it is struck */
typedef struct {
    float x;                             /* how late in its column, in columns: 0 on its line */
    float a, b, len;                     /* buzz: Hz, ring ratio, length in columns. click: tone. wall: its corner, Hz. pip: Hz. kick: its top, Hz */
} sw_hit;

struct sk_core {
    float val[SK_DEEP];                  /* the dials */
    float eff[SK_DEEP];                  /* what is heard: the dials, bent by the mood */
    float bend[SW_BENT];                 /* by how much, now */
    uint8_t hand[SK_DEEP], hand0[SK_DEEP];   /* a hand has turned it: the mood leaves it alone until the next one */
    int32_t mood_n, back[SW_VOICES];     /* the how-manieth mood; how many times each sound has come back */
    int32_t ask, ask_n, ask_to;          /* the mood a hand asked for, from 1, and the how-manieths it stands in for */
    float key, chord;                    /* the mood's key, st, and the hum's second note, times the root: they slide */
    float h5, h8, hd;                    /* the hum's values, a step a tick */
    /* the clock */
    uint32_t ph, inc, ct, step_n;        /* a 32-bit phase a 16th; samples in one */
    uint32_t s, bars;                    /* the column; bars since the start, for what alternates */
    int32_t place, round, cyc, off;      /* the bar, from the start; how many times the buzz has come back; of these, by itself and by hand */
    uint8_t fresh, hold, brk, brk_off;
    float crumble, br;                   /* how far it has come apart; the hand's break */
    float up[SW_VOICES], tide[SW_VOICES];   /* what a hand is on comes in for a while; how far in each voice is, 0..1 */
    int32_t touch[SW_VOICES];            /* 16ths */
    uint32_t seed, line_ph, line_inc;
    /* the round's own changes */
    int32_t m_key, m_turn, m_hits, m_loop;
    float m_ring, m_grip;
    /* what waits to be struck: one a voice, and its repeats */
    struct { uint32_t wait, gap; uint8_t n, col; } due[SW_VOICES];
    float solo[SW_VOICES], solo_t[SW_VOICES], out[SW_VOICES], out_t[SW_VOICES];
    /* hum */
    uint32_t h_ph[4];
    float h_f, h_to, h_env, h_rate, h_lev, h_duck, h_two;
    /* kick */
    uint32_t k_ph, k_n, k_nz, k_drop;
    float k_f, k_m, k_e, k_d, k_a, k_c, k_cd, k_last, k_rest, k_dr;
    p_svf_k k_hp;
    p_svf k_hps;
    /* click */
    uint32_t t_nz;
    float t_e, t_d, t_l, t_r;
    p_svf_k t_hp;
    p_svf t_hps;
    /* buzz */
    uint32_t z_ph, z_rp, z_i, z_ri, z_n, z_len, z_flat, z_h;
    float z_a, z_l, z_r, z_x, z_dn;
    p_svf_k z_hp;
    p_svf z_hps;
    /* wall */
    uint32_t w_nz, w_n, w_len, w_flat;
    float w_a, w_l, w_r, w_dn;
    p_svf_k w_lp;
    p_svf w_lps;
    /* pip */
    uint32_t i_ph, i_i;
    float i_e, i_d, i_at;
    /* the room, at half the rate */
    float *line[4], *ap[2];
    uint32_t lw[4], aw[2];
    float lg[4], ld[4], lc, rin, rl, rr, rl1, rr1;
    uint8_t odd;
    /* the squeeze: two stages, in dB */
    float pk, g1, g2, gain, gain_i;
    /* the screen's */
    float glow[SW_VOICES][SW_COLS], top[SW_VOICES], hum_now;
    uint8_t at[SW_VOICES];               /* the column each voice struck last */
    sw_hit hit[SW_VOICES][SW_COLS];
};

float sw_line(const sk_core *c, float x);     /* the line over the bar, x 0..1: -1..1 times its height */
int sw_on(const sk_core *c, int voice, int col);   /* this column is in the voice's pattern, as the round has it */
uint32_t sw_mask(const sk_core *c, int voice);     /* all sixteen */
float sw_tide(const sk_core *c, int voice, float at);   /* how far in a voice is at bar `at` by itself, 0..1 */
int sw_mood(const sk_core *c);           /* the mood it is in, or on its way to */
int sw_mood_next(const sk_core *c, int *bar);   /* the one after, and the bar it starts at; -1: it stays */
void sw_mood_go(sk_core *c, int mood);  /* to this mood now, in a bar or two; some time later the rest go on */
void sw_loose(sk_core *c);               /* what was set just now was no hand: the moods may bend all of it */
void sw_grab(sk_core *c, int p);        /* a hand is on this value: heard as its dial has it, also where the dial has not moved */
int sw_bends(int p);                     /* a mood moves this value */
void sw_touch(sk_core *c, int voice);         /* a hand is on it: it comes in, and stays for eight bars */
void sw_jump(sk_core *c, int bar);            /* to this bar, now */
void sw_round(sk_core *c, int round);         /* the buzz as it is the round-th time, now */
void sw_hold(sk_core *c, int on);             /* the tides stay where they are */
void sw_fade(sk_core *c, uint32_t mask);      /* bit v: voice v goes out, as slowly as round.fade says */
void sw_break(sk_core *c, int on);            /* held: no kick, all the rest in and coming apart; let go: back with the next beat */
void sw_strike(sk_core *c, int voice, int col);   /* a hand's */
int sw_voice_of(int p);                  /* whose value p is, or -1: everybody's */
void sw_alone(sk_core *c, int p);
void sw_heard(sk_core *c, uint32_t mask);     /* bit v: voice v is let through */
#endif
