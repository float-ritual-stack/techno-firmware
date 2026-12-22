/* SPDX-License-Identifier: MPL-2.0 */
/* MAP: a map you travel (it began as the TEND sketch; NOW now follows the hand within half a bar, so it is played). Mutable Grids' idea (a field of drum patterns, interpolated, and a threshold that picks
 * which steps sound), with nodes written for minimal and dub techno, not taken from Grids. The kick stays on the floor;
 * what moves is the off-beat (the sub's pulse), the percussion (one hat) and a dub chord's stabs through a long echo.
 *   BROKEN  across the map: straight 8th off-beats .. a shuffled 16th push .. a 3-against-4 roll
 *   LIFT    up the map: the floor carries the groove (Low Blow) .. the top carries it (Basic Channel)
 *   DENSITY how many of the map's steps sound (Grids' fill)
 *   SPACE   how far the chord's echo reaches
 * BROKEN and LIFT set the HEADING; NOW goes half the way left there each 16th, so a turn is heard on the next 16th and
 * a throw lands within half a bar.
 * Dark by default (README rule 11, 2026-12-14): the hat is a short dull knock (300 .. 620 Hz, a 0.5 ms rise), under the
 * mids. The chord's saws go through their low, wide low-pass, then hard into a soft clip set off centre (odd and even
 * products), held between some 140 Hz and a 320 Hz low-pass: thicker and squashed, a modest grind at 80 .. 500 Hz, less
 * over 500 than clean. It swells in over some 15 ms. The echo's repeats sit under 640 Hz (470 at SPACE's end) and run
 * longer; the kick's click is 0.4 of LOW BLOW's. Only LIFT's last third opens the hat (to 2.1 .. 6.1 kHz) and the chord's
 * corners: the brightness is the top of the map's, a treat. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_sub.h"
#include "p_hats.h"
#include "p_echo.h"

#define SK_TITLE "MAP"
#define SK_ABOUT "A map you travel: kick, sub, a hat and a dub chord through a long echo; turn to set a heading, the groove slides there within half a bar."
#define SK_NK 4
#define MAP_L16 5422u                    /* a 16th at 122 */
#define MAP_EL (3u * MAP_L16)            /* the left echo: a dotted 8th */
#define MAP_ER (5u * MAP_L16)            /* the right: five 16ths */
#define SK_MEM_FLOATS (MAP_EL + 1u + MAP_ER + 1u)

enum { LN_SUB, LN_HAT, LN_CHORD, LN_N };

typedef struct { float vel, len; uint32_t wait; int on; } map_pend;   /* a swung hit waiting for its moment */

struct sk_core {
    /* the clock */
    uint32_t n, nstep;                   /* samples into the 16th; 16ths since the start */
    int step, fresh;
    /* the map: where the hand points, where the groove is */
    float hx, hy, px, py, dens, space;
    uint16_t mask[LN_N];                 /* the bar as it sounds from NOW at DENSITY: a bit a step */
    uint32_t hits[4];                    /* kick, sub, hat, chord: strikes so far (the screen) */
    map_pend pend[LN_N];
    /* voices */
    p_kick kick;
    p_sub sub;
    float s_tgt, s_g, s_fall;
    p_hband_k hk;                        /* the strike reads it; the hat's band is the core's own (below) */
    p_svf_k hlo, hhi;                    /* the hat's band: a high-pass and a low-pass, low and close (LIFT opens them at its top) */
    p_svf hl, hh;
    float h_e, h_open, h_g;                  /* the hat's rise (some 0.5 ms) and how far LIFT has opened it, 0..1; its level */
    p_hat hat;
    uint32_t cph[5], cinc[5];            /* the chord's saws */
    int deg;                             /* the chord's degree in semitones from E: the last white key's */
    float c_amp, c_ad, c_env, c_ed, c_vel, c_bright, c_g;
    p_svf_k ck;
    p_svf cf;
    p_op chp, cbody, cdc;                /* after the drive: two one-pole high-passes (some 140 Hz) and a one-pole low-pass */
    p_svf_k cgk;                         /* and the 2-pole low-pass after it, 320 Hz (485 at LIFT's top) */
    p_svf cg;
    uint32_t ctl;                        /* samples to the next control tick */
    float kenv;                          /* the kick, for the duck */
    /* the echo */
    p_echo el, er;
    float send, send_t, fb, fb_t, tone, tone_t;
};

/* a white key (0..15): the chord shape struck on that degree of E minor, key 7 on E itself, and the pattern's stabs
 * stay on that degree until the next key. The audio side calls it */
void map_key(sk_core *c, int key);

#endif
