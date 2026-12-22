/* SPDX-License-Identifier: MPL-2.0 */
/* INC: In C's texture over a floor that never moves. A kick on every beat at 122 and a sub on E1 under it (LOW BLOW's,
 * from parts/). Over them, three players read one ring of sixteen short cells: the hats (a rhythm) and two players of
 * one strange tone voice (a melody), panned apart. The cells are of different lengths (3 to 16 sixteenths), so each
 * loops against the bar and against the others: three cells of 12, 7 and 8 sixteenths come round together only every
 * 21 bars. That polymeter is the process; nothing else changes by itself. The cells are this sketch's own, not In C's.
 *
 * HEADING is the cell the first tone player stands on, set by the hand. SPREAD is how many cells behind it the others
 * stand: the hats up to 4, the second tone player up to 7; at 0 all three are on one cell, in unison. When either knob
 * moves a player's place, it travels there a cell at a time: the first step on the next beat, then one a bar. Every
 * player reads its cell from one clock, so two players on one cell always play it together. A still hand: the groove
 * stays where it is. Kick and sub are never moved by anything.
 * In the dark (sketches/README.md rule 11): over the floor everything sits back and low. The hats are dull ticks under
 * 2 kHz, the tone voice grinds a body an octave under each note in a lopsided clip and is heard through a wall, the echo
 * is dark, thin and long, all of them well under the kick.
 * Only TONE's last quarter opens the top. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_sub.h"
#include "p_hats.h"
#include "p_echo.h"

#define SK_TITLE "INC"
#define SK_ABOUT "In C's texture over a kick and a sub, in the dark: dull ticks and two muffled, ground tone players on cells of different lengths, as far apart as SPREAD, where HEADING says."
#define SK_NK 4

#define INC_NC 16                        /* cells in the ring */
#define INC_LEN16 5422u                  /* a sixteenth at 122 a minute, in samples */
#define INC_DL (3u * INC_LEN16 + 1u)     /* the echo's left line: 3/16 */
#define INC_DR (5u * INC_LEN16 + 1u)     /* the right: 5/16 */
#define SK_MEM_FLOATS (INC_DL + INC_DR)

typedef struct {                         /* one player of the tone voice: two-operator FM and a body, ground in a clip, then a low-pass */
    uint32_t ph, mph, inc, bph;          /* the carrier, the modulator, its step; the body an octave under */
    float hz, lvl, peak, ad, ixe;
    int att;
    p_svf_k wk;                          /* its wall (TONE's low-pass, set from its note) */
    p_svf lp, lp2;
    p_op dc;                             /* what the lopsided clip leaves under the note, taken out */
} inc_fm;

typedef struct {                         /* a player's place in the ring */
    int pos;                             /* its place, counted without wrapping (under 0 behind cell 1) */
    int cur;                             /* the cell it plays, 0..15: pos mod 16 */
    uint32_t wait;                       /* sixteenths until it may take its next step on */
    int dir;                             /* its last step's way: +1 on, -1 back */
    uint32_t hits;                       /* what it struck, all told */
} inc_walk;

struct sk_core {
    uint32_t seed;
    p_kick kick;
    p_sub sub;
    p_hband_k hk;                        /* only p_hat_strike reads it (the band is the sketch's own: hk_hp, hk_lp) */
    p_svf_k hk_hp, hk_lp;                /* the hats' band */
    p_svf hb_hp, hb_hp2, hb_lp;
    p_op hb_op, sl;                      /* the hats' last pole; the echo's send, darkened before the first repeat */
    p_hat hat;
    float hrise;                         /* the hats' rise: no hit starts on its loudest sample */
    inc_fm fa, fb, fh;                   /* tone player 1, 2, and the white keys' */
    p_echo el, er;
    p_svf_k shk;                         /* the send's high-pass (280 Hz) */
    p_svf shp;
    /* the one clock */
    uint32_t n, gstep;                   /* samples into the sixteenth; sixteenths since the start */
    int head;                            /* HEADING: the cell, 0..15 */
    inc_walk w[3];                       /* 0 the hats, 1 tone 1, 2 tone 2 */
    /* the knobs: as set, and what follows them sample by sample */
    float k[4];
    float ix_t, ix, rat_t, rat, drv_t, drv, dn, wall;   /* TONE: the FM index, its ratio, the drive and what brings it back, the wall (times the note, set at once) */
    float snd_t, snd, fbk_t, fbk;       /* SPACE: send, feedback (the loop's corner is set at once) */
    float sdc;                           /* SPACE: the sends' corner */
    float dcc;                           /* the tone voice's floor: p_op_coef(90) */
    uint32_t kicks, keyn;
};

/* for the app only (white keys): play place w (0..15 in the corridor from E4, the figures' register) on the tone voice, now */
void inc_key(sk_core *c, int w);
/* the cell player v (0 hats, 1 tone 1, 2 tone 2) is on; whether any player is still on its way */
static inline int inc_cell(const sk_core *c, int v) { return c->w[v].cur; }
int inc_travelling(const sk_core *c);

#endif
