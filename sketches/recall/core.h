/* SPDX-License-Identifier: MPL-2.0 */
/* RECALL: the pleasure of finding a loop and keeping it. A kick on every beat at 122 (LOW BLOW's, from parts/) is the
 * floor and never moves: it is the ruler a found loop is judged against. Over it three lanes loop the same few cells:
 * the SUB (a 41 Hz bassline that never lands on the kick and never plays two sixteenths running), the PERC (a dull knock,
 * noise in a low box, 520 Hz .. 1.2 kHz, that may ring out longer), and the PING (a low tone, E3 and round it, that drops
 * onto its note, swells in over some 28 ms, driven and heard through a wall, into the echo, and only speaks in the
 * sixteenths the knock leaves: one voice occupies the spaces the other leaves). Dark by default (README rule 11): the
 * floor is in front, the rest sits back behind it, and almost nothing but the kick's click sounds above 4 kHz at any
 * knob position. The sub is part of what you find: a bassline is where a groove's identity is.
 *
 * Each cell holds four raw random bytes (gate, pitch, length, colour). The knobs are lenses on them, Marbles' way: what
 * the cells hold is changed only by WANDER, and only as the loop comes round.
 *   WANDER  Marbles' DEJA VU: 0 most cells new each time round (six in ten) .. a slow leak .. the middle (47..53, where it boots)
 *           locked for ever .. 1 the same cells read in another order, a sixteenth at a time (nothing is written: back
 *           at the middle is exactly the loop that was there). A square from the edge of the middle: 46 writes some two
 *           cells a minute, 40 some twenty-five
 *   LENGTH  how many cells the loop has: 2 .. 16 .. 32 sixteenths. Odd ones turn against the bar
 *   STRAY   how far the loop may go from home, read live: at 0 only the home places sound (the off-beats, the sub not on
 *           all of them) and every note is E; up, cells that were hidden come out on the other sixteenths and the notes
 *           reach further
 *   SPACE   the knock and the ping into a dub echo, dry .. a long tail, darker as it grows
 * The white keys are sixteen SLOTS. An empty one, tapped, keeps the loop as it is now (its cells, its LENGTH and its
 * STRAY, from the cell the bar began on); a kept one, tapped or held and let go, comes back on the next bar line with
 * LENGTH and STRAY (the knobs go with it); held for 2.5 s (longer than a bar: a key held to cue the one is a recall) it
 * keeps again over what was there. Slot 1 holds the loop the machine boots with and is never kept over: a way home. The
 * first three black keys HOLD a lane (sub, perc, ping): a held lane neither leaks nor reshuffles, whatever WANDER says,
 * and a recall leaves it as it is (a splice). Nothing is saved across power-off. The screen's count is of the places
 * that would sound otherwise than as kept.  */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_hats.h"
#include "p_echo.h"

#define SK_TITLE "RECALL"
#define SK_ABOUT "Find a loop and keep it: a fixed kick, and a sub, a dull knock and a low ping heard through a wall, looping a few random cells that WANDER leaks or reshuffles; the white keys keep and recall, a held lane stays through a recall."
#define SK_NK 4

#define RC_L16 5422u                     /* a sixteenth at 122 a minute, in samples */
#define RC_MAXL 32                       /* cells a lane, at the most */
#define RC_NSLOT 16
#define RC_NLEN 18                       /* LENGTH's places */
#define RC_DL (3u * RC_L16 + 1u)         /* the echo's left line: 3/16 */
#define RC_DR (5u * RC_L16 + 1u)         /* the right: 5/16 */
#define RC_SLOT_BYTES ((uint32_t)RC_NSLOT * 3u * RC_MAXL * 4u)
#define SK_MEM_FLOATS (RC_DL + RC_DR + RC_SLOT_BYTES / 4u)

enum { RC_SUB, RC_PERC, RC_PING, RC_NL };            /* the found lanes */
enum { RV_KICK, RV_SUB, RV_PERC, RV_PING, RC_NV };   /* what sounded */

typedef struct { uint8_t g, a, b, c; } rc_cell;      /* gate, pitch (or accent), length, colour */

typedef struct {                         /* the sub: a sine, a little folded, a note at a time */
    uint32_t ph, inc;
    float amp, pk, ad;
    int att;
} rc_sub;

typedef struct {                         /* the ping: a sine that drops onto its note, ring-modulated, driven, through a wall */
    uint32_t ph, rph;
    float hz, amp, pk, ad, pe, pd, drop, ratio, depth, pan;
    int att;
    p_svf_k lk;
    p_svf ls;
} rc_ping;

struct sk_core {
    uint32_t seed;
    /* the clock: one, never bent */
    uint32_t n, gstep;                   /* samples into the sixteenth; sixteenths since the start */
    /* the knobs */
    float k[4];
    float p;                             /* WANDER as a chance a visit */
    int reshuffle;                       /* WANDER over the middle: jumps, not new cells */
    int len_ix, len;                     /* LENGTH */
    float stray;
    /* the loop */
    rc_cell cell[RC_NL][RC_MAXL];
    uint32_t off[RC_NL];                 /* each lane reads cell (gstep + off) mod len (set by a recall) */
    int cur[RC_NL];                      /* the cell each lane read this sixteenth */
    uint8_t held[RC_NL];                 /* HOLD */
    uint8_t out[RC_NL][RC_MAXL];         /* what each cell did the last time it was read: 0 nothing, 1 + its note's place */
    uint32_t fresh[RC_NL][RC_MAXL];      /* the sixteenth it was last drawn anew, + 1 (0: never) */
    int sub_last;                        /* the sub sounded on the sixteenth before */
    /* the slots: their cells in the pool (mem) */
    uint8_t *slot;
    uint8_t slot_full[RC_NSLOT], slot_len[RC_NSLOT], slot_stray[RC_NSLOT], slot_rot[RC_NSLOT][RC_NL];
    int pend;                            /* a slot coming back on the next bar line, or -1 */
    int from;                            /* the slot last kept or recalled, or -1 */
    int away;                            /* places that sound otherwise than in it, counted on the bar line */
    uint32_t knob_gen;                   /* bumped when a recall moved LENGTH and STRAY (the app moves the knobs with it) */
    /* the voices */
    p_kick kick;
    rc_sub sub;
    p_hband_k hk;                        /* only for p_hat_strike's metal (never struck here) */
    p_hat hat;                           /* the perc's noise and its fall */
    p_svf_k pk_bp;                       /* the perc: a dull knock, band-passed low, the corner by its colour */
    p_svf pk_s;
    p_op pk_lp;
    float pk_att, pk_lpc, hpan;
    rc_ping ping;
    p_echo el, er;
    p_op shp, shp2;                      /* the send's own high-pass, two poles: the repeats begin over the sub's folds */
    float shpc, duck, snd, snd_t, fbk, fbk_t;
    /* counts, for the screen and the measure */
    uint32_t hits[RC_NV], redraws, jumps;
};

/* for the app (the audio side calls them, between renders) */
void rc_keep(sk_core *c, int slot);      /* the loop as it is now into slot (0..15), over what was there (never slot 0's) */
void rc_recall(sk_core *c, int slot);    /* a kept slot back on the next bar line */
void rc_hold(sk_core *c, int lane);      /* HOLD a lane, or let it go */
int rc_away(const sk_core *c);           /* places that sound otherwise than in the slot last kept or recalled (-1: none) */

#endif
