/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's modes: one flat list of states and one table that says where each event takes each of them. Nothing else in the toy
 * decides what mode it is in: the core asks tn_next, does what the change calls for (tn_enter in core.c), and writes it down (tn_trace).
 *
 *   GENERATIVE     ROAMS <-turn, quiet-> CAUGHT
 *   COFFEE TABLE   RESTS <-turn, quiet-> NUDGED;  RESTS -quiet-> DRIFTS -turn-> NUDGED
 *   NOODLE         LISTENS <-turn, quiet-> TWEAKS
 *   PERFORMANCE    OPEN <-hold, free-> HOLDS
 *
 * The loops a hand recorded (hands.h) are no state: they go on in all of these.
 *
 * What may move by itself in a state is a column of the same table, so "why is this moving" has one place to look. What stops it whatever the
 * mode (STAY, REC, a catch, a solo) is who.h's.
 * Included by the core, the app, the phone page and the test, which walks every state with every event. */
#ifndef TN_MODES_H
#define TN_MODES_H
#include <stdint.h>

enum { M_GEN, M_TAB, M_NOO, M_PER, M_N };
enum { ST_ROAMS, ST_CAUGHT, ST_RESTS, ST_NUDGED, ST_DRIFTS, ST_LISTENS, ST_TWEAKS, ST_OPEN, ST_HOLDS, ST_N };
enum { EV_NEXT, EV_GEN, EV_TAB, EV_NOO, EV_PER, EV_TURN, EV_QUIET, EV_HOLD, EV_FREE, EV_N };
/* what moves by itself: the sounds, toward their relatives, and which of them play; the four dials; what a hand recorded (that one is in no state: tn_moves);
 * the small loops that pass by themselves. The sway and the small loops are never both there: FROM says which (tn_moves) */
enum { MV_WEATHER = 1, MV_SWAY = 2, MV_LOOPS = 4, MV_NUDGE = 8 };

typedef struct {
    const char *name, *say;
    uint8_t mode, moves;
    uint8_t quiet;                       /* seconds without a hand until EV_QUIET; 0: never */
    uint8_t next[EV_N];
} tn_state;

static const char *const TN_MODE[M_N] = { "GENERATIVE", "COFFEE TABLE", "NOODLE", "PERFORMANCE" };
static const char *const TN_EVENT[EV_N] = { "NEXT MODE", "GENERATIVE", "COFFEE TABLE", "NOODLE", "PERFORMANCE", "A TURN", "QUIET", "KEY DOWN", "KEYS UP" };

#define TO_(g, t, n, p) ST_##g, ST_##t, ST_##n, ST_##p
static const tn_state TN_STATE[ST_N] = {
    /*                                                                                             NEXT        GEN    TAB    NOO      PER      TURN        QUIET       HOLD       FREE */
    [ST_ROAMS]   = { "ROAMS", "IT GOES WHERE IT LIKES", M_GEN, MV_WEATHER | MV_SWAY | MV_NUDGE, 0,          { ST_RESTS,   TO_(ROAMS, RESTS, LISTENS, OPEN),   ST_CAUGHT,  ST_ROAMS,   ST_ROAMS,   ST_ROAMS } },
    [ST_CAUGHT]  = { "CAUGHT", "IT WAITS WHILE YOUR HAND IS ON IT", M_GEN, 0, 6,                 { ST_RESTS,   TO_(CAUGHT, RESTS, LISTENS, OPEN),  ST_CAUGHT,  ST_ROAMS,   ST_CAUGHT,  ST_CAUGHT } },
    [ST_RESTS]   = { "RESTS", "IT STAYS AS YOU LEFT IT", M_TAB, MV_NUDGE, 45,                           { ST_LISTENS, TO_(ROAMS, RESTS, LISTENS, OPEN),   ST_NUDGED,  ST_DRIFTS,  ST_RESTS,   ST_RESTS } },
    [ST_NUDGED]  = { "NUDGED", "YOUR HAND HAS IT", M_TAB, 0, 4,                                  { ST_LISTENS, TO_(ROAMS, NUDGED, LISTENS, OPEN),  ST_NUDGED,  ST_RESTS,   ST_NUDGED,  ST_NUDGED } },
    [ST_DRIFTS]  = { "DRIFTS", "LEFT ALONE, THE DIALS WANDER A LITTLE", M_TAB, MV_SWAY | MV_NUDGE, 0,       { ST_LISTENS, TO_(ROAMS, DRIFTS, LISTENS, OPEN),  ST_NUDGED,  ST_DRIFTS,  ST_DRIFTS,  ST_DRIFTS } },
    [ST_LISTENS] = { "LISTENS", "NOTHING MOVES BUT ITS LFOS", M_NOO, 0, 0,                       { ST_OPEN,    TO_(ROAMS, RESTS, LISTENS, OPEN),   ST_TWEAKS,  ST_LISTENS, ST_LISTENS, ST_LISTENS } },
    [ST_TWEAKS]  = { "TWEAKS", "OCT- TAKES ALL OF THIS BACK", M_NOO, 0, 5,                       { ST_OPEN,    TO_(ROAMS, RESTS, TWEAKS, OPEN),    ST_TWEAKS,  ST_LISTENS, ST_TWEAKS,  ST_TWEAKS } },
    [ST_OPEN]    = { "OPEN", "HOLD A KEY.  REC: WHAT YOU DO GOES ROUND", M_PER, 0, 0,                           { ST_ROAMS,   TO_(ROAMS, RESTS, LISTENS, OPEN),   ST_OPEN,    ST_OPEN,    ST_HOLDS,   ST_OPEN } },
    [ST_HOLDS]   = { "HOLDS", "LET GO AND IT IS AS IT WAS", M_PER, 0, 0,                         { ST_ROAMS,   TO_(ROAMS, RESTS, LISTENS, HOLDS),  ST_HOLDS,   ST_HOLDS,   ST_HOLDS,   ST_OPEN } },
};
#undef TO_

static inline int tn_next(int state, int event) { return state >= 0 && state < ST_N && event >= 0 && event < EV_N ? TN_STATE[state].next[event] : state; }
#endif
