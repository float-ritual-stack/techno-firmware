/* SPDX-License-Identifier: MPL-2.0 */
/* SCAB: a groove you can pick at. It heals.
 *
 * It remembers four bars. Knock the one that plays and its hits scatter; leave it alone and they go back, one hit at a time, to
 * whichever of the four the mess is most like. That may not be the one it came from.
 *
 * This is an associative memory (Hopfield, 1982; the version with an exponential, Ramsauer and others, 2020). A cell is one lane at one
 * 16th, on or off, 80 of them. How much the playing bar is like each remembered one (`like`) goes through a softmax, and that mix
 * of the four pulls on every cell. The cell that is pulled hardest gives way first, so what all the likely bars agree on heals before what
 * they don't. Two things are not in the textbook:
 *   TIRED   the longer it sits in one bar the less that bar holds it, until another one wins: so it walks from bar to bar by itself,
 *           a hit at a time, and the screen can say when (sc_next)
 *   SCARS   each time a bar has healed, one hit of it stays a little wrong. Only the last few: the bar as it was taught is always kept
 *           underneath, and scars are laid over that, never over one another
 * The kick is in the memory but is never knocked, unless SLIPS is on, and never leaves its first beat.
 *
 * Not all of it at once: the memory holds five lanes, but only a few of them (and the hum) are heard, and which ones changes slowly
 * (parts/k_rest.h). One that rests is still remembered, knocked and healed. AT ONCE at 5 is all of them all the time, as it was at first.
 *
 * What sounds: THUMP's SIMMER kick, a bass in two parts, SMEAR's hits in its tiled room as the backbeat and the hats, a dull bell, a hum. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 46                       /* (before sk.h: T_ALL, below) */
#include "sk.h"
#include "k_hiss.h"
#include "k_kick.h"
#include "k_low.h"
#include "k_top.h"
#include "k_air.h"
#include "k_room.h"
#include "k_tile.h"
#include "k_rest.h"
#include "k_cuts.h"                      /* (its table names every voice, so the compiler sees none unused) */

#define SK_TITLE "SCAB"
#define SK_ABOUT "A groove you can pick at. It remembers four bars: knock the hits loose and they heal, one at a time, into whichever bar the mess is most like."
#define APP_SPLASH_RGB RGB(206, 32, 34)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* the picture alone fills all under the head */
#define APP_SETTINGS_AT 0xC4000u
#define SK_NK 4
#define SC_ECHO 15200u                   /* 0.69 s at half the rate: a dotted 8th at 66 BPM */
#define SK_MEM_FLOATS (KR_LOW_FLOATS + KB_TILE_FLOATS + SC_ECHO)

enum { L_KICK, L_BASS, L_SNARE, L_HAT, L_BELL, SC_LANES };
#define SC_MEM 4                         /* how many bars it remembers */
#define SC_SCARS 6

enum {
    T_HEALS, T_ITCH, T_MURK, T_ROOM,     /* the four the renderer calls knobs */
    T_KNOCK, T_SORE, T_STAYS, T_SCARS,
    T_FORGETS, T_SWELLS, T_SLIPS, T_WANDER,
    T_KTUNE, T_KKNOCK, T_KLENGTH, T_RUMBLE,
    T_BTONE, T_BLENGTH, T_BBODY, T_BGLIDE,
    T_STONE, T_SLENGTH, T_SWET, T_STHUD,
    T_HTONE, T_HLENGTH, T_HWET, T_HVARY,
    T_CTUNE, T_CLENGTH, T_CECHO, T_CMETAL,
    T_SIZE, T_RING, T_DUCK, T_AGAIN,
    T_LKICK, T_LBASS, T_LSNARE, T_LHAT, T_LBELL, T_LHUM,
    T_TEMPO, T_SWING, T_KEY,
    T_MANY,
    T_ALL
};
typedef char sc_all_there[T_ALL == SK_DEEP ? 1 : -1];
#define SC_SPEEDS 8
#define SC_ITCHES 8
extern const uint16_t SC_HEAL16[SC_SPEEDS];   /* 16ths to a healed hit; 0: never */
extern const uint8_t SC_ITCHBARS[SC_ITCHES];

/* a bar: how loud each cell is (0 none, 1 soft, 2, 3 loud), the bass's notes, and the light it stands in */
typedef struct {
    uint8_t v[SC_LANES][16];
    int8_t note[16];
    int8_t tint[4];                      /* bass open (tenths of an octave), room (%), hats (semitones), hum (semitones over the key) */
    int8_t from;                         /* which of SC_POOL; -1: taught by hand */
} sc_bar;
typedef struct { const char *name; const char *grid[SC_LANES]; int8_t note[8]; int8_t tint[4]; } sc_def;
#define SC_POOLN 14
extern const sc_def SC_POOL[SC_POOLN];

typedef struct { uint8_t lane, at, to, kind; } sc_scar;   /* kind 0: louder or softer; 1: a 16th off; 2: a soft one beside it; 3: another note */
typedef struct { uint8_t lane, from, to, kind; float pull; } sc_op;   /* one hit to put right. kind 0: goes from, to; 1: comes (to); 2: goes away (from); 3: as loud and as high as it was */

/* what the hand asks: made in the main loop, done at the next tick */
typedef enum { SC_KNOCK, SC_POKE, SC_HEAL, SC_HEAL_ALL, SC_PULL, SC_TEACH, SC_ON, SC_CELL, SC_WAIT, SC_KEEP, SC_STOP, SC_MUTE, SC_SET, SC_HAND, SC_CMDS } sk_cmd;

/* what happened last, for the screen */
enum { EV_NONE, EV_KNOCK, EV_HEALED, EV_HOME, EV_LEAVES, EV_LEARNED, EV_ITCH, EV_SCAR };

struct sk_core {
    int16_t v[SK_DEEP];
    /* the memory */
    sc_bar now, base[SC_MEM], mem[SC_MEM];   /* what plays; what it was taught; that with its scars */
    sc_scar scar[SC_MEM][SC_SCARS];
    uint8_t scars[SC_MEM], scar_at[SC_MEM];
    float like[SC_MEM], mix[SC_MEM], tired[SC_MEM];   /* -1..1; adds up to 1; 0 fresh, about 1 has had enough */
    float sore[SC_LANES][16];            /* knocked loose, and not back yet */
    uint8_t fresh[SC_LANES][16];         /* just put right: its next hit is a little louder */
    int8_t at, to;                       /* the bar it is in, or -1: on its way; the bar it is going to */
    uint8_t waiting, keep, stopped, itched, owed, mute;   /* a hand holds it open; stay like this; ...; a knock on the next one; mute: a bit a lane */
    int32_t heal_in, left;               /* 16ths until the next one; how many are still wrong */
    uint32_t since_itch, since_forget, pool_next, knocks;
    p_rng dice;
    float tint[4];
    k_rest rest;                         /* the lanes, and 5: the hum */
    /* the clock */
    float due, len;
    uint32_t step, tick, now_n;
    int32_t wait[SC_LANES];
    uint8_t wait_s[SC_LANES];
    /* the voices */
    kx_kick k;
    kx_vals kv;
    kv_rumble rum;
    k_lowroom low;
    kv_bass bass;
    kv_murk murk;
    kh_hiss h[4];                        /* two for the backbeat, two for the hats */
    float hd[4][2], hs[4][2];            /* dry and into the room, left and right */
    uint8_t hi[2];
    kv_ping bell;
    kv_hum hum;
    k_tile tile;
    float rv[K_PROPS], bv[K_PROPS], mv[K_PROPS], cv[K_PROPS], uv[K_PROPS];
    float *echo, e_lp, e_hp, e_y0, e_fb, e_c;
    uint32_t e_w, e_n;
    float duck, ducked, g[8], bell_send;
    float dry[K_TICK], wet[K_TICK], l[K_TICK], r[K_TICK], il[K_TICK], ir[K_TICK], tl[K_TICK], tr[K_TICK], a[K_TICK], b[K_TICK], out[2 * K_TICK];
    uint32_t at_n;
    /* for the screen */
    volatile uint32_t struck[SC_LANES][16];   /* now_n when it last sounded, 0: never */
    volatile uint32_t ev_n;
    volatile uint8_t ev, ev_lane, ev_from, ev_to;
};

void sc_do(sk_core *c, sk_cmd what, int a, int b);
#define SK_DO sc_do
/* KNOCK a hits; POKE column a, lane b or -1; HEAL a hits now; HEAL_ALL; PULL to bar a; TEACH bar a; ON: go on to the next; CELL lane a, 16th b: off, on, soft, loud;
 * WAIT a: held open; KEEP a: stays as it is; STOP a; MUTE lanes a; SET dial a to b; HAND: one is on dial a, whose sound comes back if it rests */
int sc_plan(const sk_core *c, int slot, sc_op *op, int max);   /* what it would take to be that bar */
int sc_next(const sk_core *c, int *bars);   /* the bar it goes to when it has had enough of this one, and in how many bars; -1: it stays */
const char *sc_name(const sk_core *c, int slot);
void sc_restore(sk_core *c, int slot, const sc_bar *b);   /* a taught bar, back from the store */
/* skins: what else the same bars can wear. The dials a skin doesn't name go back to where they came; how it heals and remembers stays */
typedef struct { const char *name; struct { int8_t p; int16_t v; } d[14]; } sc_skin;
#define SC_SKINS 5
extern const sc_skin SC_SKIN[SC_SKINS];
void sc_wear(int16_t *v, int k);         /* v: SK_DEEP values */
void sc_sore_start(sk_core *c, int p);   /* for the check (tools/sketch_render.c): a state in which dial p is heard */
#define SK_AUD_START(c) sc_sore_start(c, -1)
#define SK_AUD_ALONE(c, p) sc_sore_start(c, p)
#endif
