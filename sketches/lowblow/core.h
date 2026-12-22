/* SPDX-License-Identifier: MPL-2.0 */
/* LOW BLOW: a groove after Bug vs Hawtin's "Low Blow" (make less happen, make what happens matter more). Its ecosystem:
 *   KICK   the dependable heartbeat: short, on every beat at 122, over a 41 Hz sub on E1 that swells back after it.
 *   WHOMP  the intoxicated, bodily groove (Evan, 2026-12-14: "a slow-rolling whomp ... the dancing scene from Pulp
 *          Fiction ... through the lens of ketamine and nitrous oxide in a Berlin basement"; "Swung, not rolling. Woozy,
 *          not frantic."). A few long low notes a bar, each dragged late into the beat (a shuffle's long-short, 2:1 as
 *          built), a resonant low-pass that opens slowly and closes, a sag at the tail, two layers beating a few seconds
 *          apart and a wah of its own: round, heavy, mono, under 200 Hz.
 *   SMEAR  wet movement across the room (Evan, of the dub stab it replaced: "like the snares have been smeared across a
 *          wet room ... slithery, smeared, sinister --- not bright and plucky"). A burst of noise in two bands a minor
 *          second apart, never heard dry: only through a dense room whose delays slowly slither. It swells, it does not
 *          crack; its tails overlap into one wet presence that breathes with the kick. Wide, never in the lows.
 *   CHITIN something alive in the walls (parts/p_chitin.h, the one copy; sketches/chitin plays it alone). It visits: out
 *          of the dark, near, away again, over minutes, by its own schedule (a rest, the herald, the approach, near, the
 *          retreat), decided on bar lines from its own draws. K4 is how much it comes: 0 never; the middle, now and then
 *          (at the middle, near some 30 % of five minutes: a visit of a minute and a half, then minutes of nothing: it
 *          is gone between visits, not rendered); from 0.8 it is held near, and there is no herald (nothing arrives).
 *          A turn of K4 while it rests calls it: the herald from the next bar line. Out of the lows (its own high-pass
 *          at 180 Hz), ducked under each kick, on the leash (LB_LEASH 0.85: its figure in the groove, on E's places,
 *          the mix's duck its only one, none of the level its own sketch gives back; a little of the feral left), and its first visit is at once (the herald on the second bar, 2 s in) so that a
 *          listener meets it.
 *   TOK    the herald (Evan: "a few bars of really crisp clicky percussive elements ... a clean simple wooden sounding
 *          'tok' ... and then evil bugs arrive"): a dry wooden knock, three modes struck by a click, no ring (some 40 ms to
 *          -40 dB), a touch of the room. It plays a small figure of four knocks for the 2 to 4 bars before CHITIN's
 *          approach, growing a knock a bar, and two of it in the approach's first bar, softly; then it steps back. Swung
 *          with the groove (an odd 16th's knock waits for the swing, as the hats do; it was on the straight grid, some
 *          15 ms ahead of them). Silent with nothing arriving (K4 0, and from 0.8). It heralds CHITIN only.
 *   and the hats on the off-beat with a tick now and then, fixed where TOP stood at 0.55.
 * Three loops of different lengths run against the bar: the hats 16 sixteenths, the whomp 3 beats (two notes and a rest:
 * its rest falls a beat later each bar), the smear 5 backbeats (on the 'e' after beats 2 and 4). The whomp's three against
 * the bar's four beats come round every 3 bars; the smear's five against the bar's two every 5 bars; all three every 15.
 *
 * The process is Marbles' DEJA VU (Mutable Instruments, MIT; reimplemented, nothing copied), turned round and named for
 * what you hear: every step of every loop keeps two random values (whether it sounds, its colour), and DRIFT is the
 * chance that a step draws new ones when the loop comes round to it. Marbles' SPREAD is tied to it: what you hear is
 * DRIFT of the way from an authored home to those values. At 0 it is home, and nothing is ever drawn again. The draws are
 * stateless (a hash of the seed, the loop, its pass and the step), so a higher DRIFT re-draws a superset of what a lower
 * one does, and no other knob moves them. Whether a step sounds is Grids' rule (the idea only): an authored weight per
 * step plus the step's value, against a threshold.
 *
 * The room is Dattorro's plate (1997): four diffusers, then a figure-eight tank of two halves, each a slithering all-pass,
 * a delay, an all-pass and a delay (his line lengths at 29.8 kHz, taken as samples at 44.1: a room two thirds as large;
 * the algorithm is published, nothing is copied). The kick and the sub never drift: the floor is the floor. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"
#include "p_hats.h"
#include "p_filter.h"
#include "p_lfo.h"
#include "p_chitin.h"

#define SK_TITLE "LOW BLOW"
#define SK_ABOUT "A short kick, a 41 Hz sub, a swung woozy whomp in threes, off-beat hats and a backbeat smeared across a slithering wet room, on loops of 16 steps, 3 beats and 5 backbeats; something with an exoskeleton visits from the walls, a wooden tok heralding it; DRIFT goes from locked for ever to steps drawn anew."
#define SK_NK 4
#define LB_EXC 48u                       /* the slithering all-passes swing their time this far either way, in samples */
#define LB_ROOM (142u + 107u + 379u + 277u + 2u * (2u * LB_EXC + 4u) + 672u + 908u + 4453u + 1800u + 3720u + 4217u \
                 + 2656u + 3163u)
/* the pool: the room (22,694 floats, some 89 KB), then CHITIN's (7,038 floats, some 27.5 KB) */
#define SK_MEM_FLOATS (LB_ROOM + CHITIN_MEM_FLOATS)
#define LB_CTRL 32u                      /* a control tick, in samples: coefficients that move slowly */
#define LB_PIECE 64u                     /* CHITIN is rendered and steered in pieces that end every 64 samples (counted) */
enum { EP_REST, EP_HERALD, EP_COME, EP_NEAR, EP_GO };   /* a visit's stages */
#define LB_LOG 32                        /* the visits remembered, for the measure */
#define LB_LEASH 0.85f                   /* CHITIN on the leash: in the groove, on E, repeating; a little of the feral left */
#ifndef LB_RECOIL
#define LB_RECOIL 0.0f                   /* none of its own shrinking from the kick (its own sketch 0.85): the mix ducks it (0.6), one duck */
#endif
#ifndef LB_MKUP
#define LB_MKUP 0.0f                     /* none of the level its own sketch gives back on the leash: the mids stay empty */
#endif
#define LB_HERE 0.8f                     /* from here on K4 holds CHITIN near: no herald, nothing arrives */

enum { LB_HATS, LB_LOW, LB_SM, LB_NLOOP };          /* the three loops (LB_LOW: the whomp) */
enum { LB_V_KICK, LB_V_LOW, LB_V_HAT, LB_V_TICK, LB_V_SM, LB_V_TOK, LB_V_CH, LB_NV };   /* what sounded, for the screen and the measure */
#define LB_MAXLEN 16

typedef struct { float *b; uint32_t len, w; } lb_line;   /* a line of the room: written at w, read behind it */

struct sk_core {
    uint32_t seed;
    /* the clock: sixteenths of 5422 samples, the odd ones swung late */
    uint32_t n, len16, swing, g;          /* samples into this 16th; a 16th; the swing's delay; the 16th's count */
    int odd_due;                          /* an odd 16th waits for its swing */
    uint32_t ct;                          /* samples into this control tick */
    /* the loops: two values a step (hit, colour), redrawn by DRIFT */
    float v[LB_NLOOP][LB_MAXLEN], w[LB_NLOOP][LB_MAXLEN];
    uint32_t fresh[LB_NLOOP];             /* steps whose redraw was heard this pass, for the screen */
    uint8_t chg[8];                       /* heard redraws in each of the last 8 bars; ci is this bar's */
    uint32_t ci;
    uint32_t pass[LB_NLOOP];
    float p_redraw, spread;               /* DRIFT as a chance a visit, and how far a draw goes from home */
    float top;                            /* the hats' thinning (TOP of before), fixed */
    /* the kick */
    p_kick kick;
    /* the sub, and its phase (the whomp's weight rides on it) */
    uint32_t ph;
    float duck_t, duck, duck_d, sub_g;
    /* the whomp: two saw layers a little apart and a sine on the sub's phase, through a resonant low-pass that opens
     * slowly and closes; the note waits wl samples after its beat (the drag) */
    uint32_t wl, wpa, wpb, wia, wib;      /* the wait; the layers' phases and steps */
    int w_due;
    float w_lag;                          /* the drag, a share of the beat (WHOMP) */
    float wvel, wnext_vel, wsemi, wnext_semi;   /* this note's strength and pitch (a ratio), and the next one's */
    float wfall, wfall_d, wg;             /* the note's fall, its factor, and the gain slewed to it (12 ms) */
    float cf, cf_d, ce, ce_k;             /* the filter's target (falls), its factor, the envelope opening to it, its rate */
    p_lfo wah, wdrift;                    /* the filter's throb; the pitch's drift */
    p_svf_k wk;
    p_svf ws;
    p_op w_lp;
    float w_lpk, w_out;                   /* w_out: the whomp as it goes to the sum (the measure reads it) */
    /* the hats and the tick */
    p_hband_k hk, tk;
    p_hband hb[2];
    p_hat hat, tick;
    float h_pan, t_pan, hs, hs_t, h_room; /* hs: the off-beat's send to the room, slewed; h_room: how much (SPACE) */
    uint32_t nz;                          /* the top's side noise */
    p_op s_hp1, s_hp2;
    float hp3k;
    /* the smear: a burst (noise through two bands a minor second apart, a little body), only into the room */
    uint32_t sz;
    float b_rise, b_fall, b_rk, b_fd, b_vel, b_lvl;   /* its rise toward 1, its fall; their rates; strength; SMEAR's level */
    float sm_thr;                         /* SMEAR's threshold for the smear's steps */
    p_svf_k bk1, bk2, bkb;
    p_svf bs1, bs2, bsb;
    p_op b_hp, b_lp;
    float b_hpk, b_lpk;
    p_lfo bdrift;                         /* the bands' slow drift, some 23 s */
    float b_hz;                           /* the struck band's centre, before the drift */
    /* the room */
    lb_line di[4], am, ad1, aa, ad2, bm, bd1, ba, bd2;
    p_lfo la, lb;                         /* the two slithering all-passes' times */
    float dec, dec_t, damp_k, ta_lp, tb_lp, o_hpk, o_lpk, o_g, o_w, o_w_t;   /* o_w: SPACE's wetness, slewed */
    p_op ohl[2], ohr[2], oll, olr;
    float sm_l, sm_r;                     /* the room as it leaves, before the mix (the measure reads it) */
    /* CHITIN, and its visits */
    chitin ch;
    int ch_ok, ch_run;                    /* its memory is there; it is rendered in this piece (not gone) */
    uint32_t cp;                          /* samples into this piece */
    float ch_k;                           /* K4 */
    int ep_st, ep_never;                  /* the stage; no visit will come (K4 at 0) */
    uint32_t ep_left, ep_i, ep_len, ep_n; /* bars left in the stage, bars into it, its length; visits begun */
    float ep_x, pres;                     /* how far it has come (0 .. 1); the PRESENCE sent */
    float ch_g, ch_l, ch_r;               /* its level in the mix; its stem as it goes to the sum */
    uint32_t log_herald[LB_LOG], log_come[LB_LOG], log_tok[LB_LOG];   /* bars: the herald's first, the approach's first,
                                          * the first knock heard */
    /* TOK: three modes and a click */
    int tk_fig;                           /* the visit's figure */
    uint32_t tk_ph[3], tk_inc[3], tk_z;
    float tk_a[3], tk_d[3], tk_cl, tk_cd, tk_pan, tk_out;
    int tk_live;
    p_op tk_hp;
    float tk_hpk;
    float t_kick;                         /* the kick as it goes to the sum (the measure reads it) */
    /* counts, for the screen and the measure */
    uint32_t hits[LB_NV], redraws;
    float knob[SK_NK];
};

/* the screen's view of the loops: which steps sound as things stand, and where each loop is. The whomp is shown on the
 * bar's sixteen steps (its three places fall on this bar's four beats, drawn on their off-beats: it comes late) */
typedef struct {
    uint32_t on[LB_NLOOP], fresh[LB_NLOOP];
    int pos[LB_NLOOP];
    uint32_t hits[LB_NV];
    int tok;                              /* the herald is up: tok_on is this bar's figure, as it stands */
    uint32_t tok_on;
    float near;                           /* how near CHITIN is, 0 .. 1 */
} lb_view;
void lb_view_of(const sk_core *c, lb_view *o);
/* a white key (0..15) strikes the smear, its band from low (0) to high (15): a colour, never a note */
void lb_key(sk_core *c, int white);
/* the redraws heard in the last 8 bars (a step that began or stopped sounding, or changed its colour while it sounds);
 * -1 while DRIFT is at 0 */
int lb_changes(const sk_core *c);

#endif
