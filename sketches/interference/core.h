/* SPDX-License-Identifier: MPL-2.0 */
/* INTERFERENCE: two players of one short figure, after Reich's Piano Phase, over a floor that never moves. The kick (every
 * beat at 124) and the sub under it (LOW BLOW's, from parts/) are the reference clock: nothing phases against them, so
 * the one is always the one. A plays the figure on the grid, a bar long. B plays the same figure in a bar of its own,
 * some sixteenths ahead of A's, and slides further ahead: it holds a relation for a while, then glides one sixteenth
 * forward over three bars and locks again. While it glides the two copies flam, then comb (each note starts its sine at
 * phase 0, so two copies a few milliseconds apart cancel and reinforce: tape phasing), then lock a step on.
 * B's place in its bar is its count of sixteenths, nothing else: no knob but DRIFT and the keys moves it.
 *
 * The hand tunes the relationship, never the notes:
 *   CYCLE  how much of the figure B plays before it starts it again inside its bar: 16 (the whole figure), 12 (three
 *          against four within the bar; B's bar line restarts it), 10 .. 5. Its place against A stays.
 *   DRIFT  how long B holds each relation: held (it stays where it is, even mid-glide) .. 45 bars .. none (a glide every
 *          3 bars, never more than 3% fast). Turned up, the hold ends at once; turned down, B stays.
 *   AGREE  what a meeting (A and B within 0.4 of a sixteenth) does: 0 B gives way, its note a sixteenth later in the gap
 *          A leaves (a hocket) and into the echo; the middle all of both, dry; 1 the meetings sound, louder, longer and
 *          into the echo, and the rest are ghosts some 16 dB down.
 *   BEAT   B's pitch over A's: 0 (unison: meetings reinforce or cancel by their timing) .. 25 cents (some 5 beats a second
 *          on E4), in tune with itself all the way.
 * The voicing is dark and sits back (sketches/README.md, rule 11; 2026-12-14): the players are ground sines heard through
 * a wall (nothing of them reaches 2 kHz; the grind is warmth more than sludge at this pitch), some 11 dB under the kick
 * with a soft 4 ms front; the hats a dull tok of band-passed noise between 400 and 900 Hz; the echo fed through the
 * players' wall and darker than they are (950 and 750 Hz in the loop), and longer. The floor is LOW BLOW's, as built:
 * its kick's click is all there is over 4 kHz.
 * A white key k puts B k sixteenths ahead of A at once (Reich's Clapping Music move, by hand); it holds there first.
 * A still hand: B keeps sliding at DRIFT's pace, through all sixteen relations. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_sub.h"
#include "p_hats.h"
#include "p_echo.h"

#define SK_TITLE "INTERFERENCE"
#define SK_ABOUT "Piano Phase over a kick: two players of one figure, one sliding ahead a sixteenth at a time, heard where they meet; the hand tunes how they relate."
#define SK_NK 4

#define IF_LEN16 5335u                   /* a sixteenth at 124 a minute, in samples */
#define IF_DL (3u * IF_LEN16 + 1u)       /* the echo's left line: 3/16 */
#define IF_DR (5u * IF_LEN16 + 1u)       /* the right: 5/16 */
#define SK_MEM_FLOATS (IF_DL + IF_DR)
#define IF_SLOTS 4                       /* notes a player can have ringing */
#define IF_GLIDE_BARS 3                  /* a glide, one sixteenth on */

typedef struct {                         /* one ringing note */
    uint32_t ph;
    float hz, lvl, ad, att, pe, send;
} if_note;

typedef struct {                         /* a player's sound after its notes: the grind, then the wall */
    p_dc dc;
    p_svf w1, w2;
} if_wall;

struct sk_core {
    uint32_t seed;
    p_kick kick;
    p_sub sub;
    p_hband_k hk;
    p_hat hat;
    if_note na[IF_SLOTS], nb[IF_SLOTS];  /* player A's notes, B's */
    if_wall wa, wb, ws;                  /* A's wall, B's, and the echo send's */
    p_svf_k wk;                          /* the wall both players are heard through */
    p_svf_k hk_hp, hk_lp;                /* the hats' own band, under p_hband's lowest corner */
    p_svf hb_hp, hb_hp2, hb_lp, hb_lp2;
    p_op hb_op, send_lp;
    float hrise;
    p_echo el, er;
    /* the clock: A and the floor */
    uint32_t n, g;                       /* samples into the sixteenth; sixteenths since the start */
    /* B: its sixteenths are A's plus off_int plus a glide (0..1 of a sixteenth); its place in its bar is its count & 15 */
    uint32_t off_int;
    uint32_t hold_n, hold_len;           /* samples held so far, and how many to hold before the next glide */
    uint32_t gph;                        /* the glide's phase, a turn over IF_GLIDE_BARS */
    int gliding, drift_on;
    float offf;                          /* the glide in samples, 0..IF_LEN16 */
    uint32_t ib_last;                    /* B's last sixteenth begun, counted as A's are */
    int len_b;                           /* CYCLE: how much of the figure B plays before it starts it again */
    int key;                             /* a white key waiting for the next sample, or -1 */
    uint32_t pend;                       /* samples until B's note that gave way sounds (AGREE under the middle), or 0 */
    char pend_ch;
    float pend_g;
    /* the knobs */
    float k[4];
    float agree, beat_t, beat;           /* AGREE; BEAT as B's pitch over A's, wanted and slewed */
    /* what happened, for the screen and the measures */
    uint32_t kicks, hats, strikes_a, strikes_b, hits_a, hits_b, meets, flams, keyn;
};

/* for the app only (white keys): put B k sixteenths ahead of A, 0..15 */
void if_key(sk_core *c, int k);

/* the figure, and the knobs' laws: the core and the screen read the same */
extern const char IF_FIG[16];
static const int8_t IF_CYC[8] = { 16, 12, 10, 9, 8, 7, 6, 5 };   /* 15, 14 and 11 differ from 16 or 12 by an accent only; 13 left out to keep the quarter turns apart */
static inline int if_cycle(float v) { return IF_CYC[(int)(p_clamp(v, 0.0f, 1.0f) * 7.0f + 0.5f)]; }
/* B's note at its own place p (a count of its sixteenths): the figure, started again after len of it, and on B's bar line */
static inline char if_bch(int len, uint32_t p) { return IF_FIG[(int)(p & 15u) % len]; }
/* DRIFT: bars from one relation to the next, a hold and a glide: 48 .. 24 .. 12 .. 6 .. 3; 0 is held */
static inline float if_drift_bars(float v) { return 48.0f * p_exp2(-4.0f * v); }
/* BEAT: cents of B over A, 0..25 */
static inline float if_cents(float v) { return 25.0f * v; }
/* what AGREE makes of a strike that meets the other player by cl (0..1). Under the middle only B gives way (and moves on
 * a sixteenth), A keeps its note; over it the meetings are rewarded and the rest fall to ghosts (0.15 at 1, never silent) */
static inline float if_gain(float cl, float agree, int is_b)
{
    float w;
    if (agree < 0.5f)
        return is_b ? 1.0f - 2.0f * (0.5f - agree) * cl : 1.0f;
    w = 2.0f * (agree - 0.5f);
    return (1.0f - 0.85f * w * (1.0f - cl)) * (1.0f + 0.7f * w * cl);
}
static inline float if_ahead(const sk_core *c) { return (float)(c->off_int & 15u) + c->offf * (1.0f / (float)IF_LEN16); }

#endif
