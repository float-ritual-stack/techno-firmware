/* SPDX-License-Identifier: MPL-2.0 */
/* ROSIN: a heavy wheel in a cellar, and you are the motor.
 *
 * There is no tempo here. There is a wheel, a little off its centre. Shove it and it speeds up; let go and it coasts down to a crawl
 * by itself. It never quite stops. Everything that sounds hangs on where the wheel is, so everything speeds up, limps and sinks with it:
 *   KICK     falls at four places on the rim, and so four to a turn. It is there at every speed
 *   STRING   two strings the rim rubs, like a hurdy-gurdy's: a sawing drone, opened and roughened by speed
 *   DOG      a loose bridge under the string (on the real thing it is the dog, or the trumpet). It rattles where the wheel jerks.
 *            Every 16th of the rim has a weight: the faster the wheel, the lighter the places that still set it off. So more speed is
 *            more of the same pattern, never another one. A shove always sets it off
 *   PIPE     something in the cellar that is knocked now and then
 *
 * SLOW THINGS   four dials lean on four walks, loops of 17, 23, 29 and 43 turns that change a little each time round. A hand on such a
 * dial stills its walk for some seconds, then it leans again, round where the hand left it. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 36                       /* (before sk.h: T_ALL, below) */
#include "sk.h"
#include "k_kick.h"
#include "k_low.h"
#include "k_top.h"
#include "k_room.h"
#include "k_tile.h"
#include "k_cuts.h"                      /* (its table names every voice, so the compiler sees none unused) */

#define SK_TITLE "ROSIN"
#define SK_ABOUT "A heavy wheel in a cellar, and you are the motor. Shove it and it runs, roughens and rattles; let go and it coasts down to a crawl."
#define APP_SPLASH_RGB RGB(226, 142, 40)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* the picture alone fills all under the head */
#define APP_SETTINGS_AT 0xBE000u
#define SK_NK 4
#define SK_MEM_FLOATS (KR_LOW_FLOATS + KB_TILE_FLOATS)

enum { L_KICK, L_STRING, L_DOG, L_PIPE, RO_LANES };
enum {
    T_HOLD, T_GRIP, T_LURCH, T_CELLAR,   /* the four the renderer calls knobs */
    T_COAST, T_SHOVE, T_CRAWL, T_TOP,
    T_HEAVY, T_SAG, T_FLUTTER, T_SOMEONE,
    T_WANDER, T_KEY,
    T_KTUNE, T_KKNOCK, T_KLENGTH, T_RUMBLE, T_KDIRT, T_FALLS,
    T_TONE, T_BEAT, T_SECOND, T_BREATH,
    T_LOOSE, T_DTONE, T_DLENGTH, T_DDIRT,
    T_PIPE, T_PRING, T_POFTEN,
    T_SIZE, 
    T_LKICK, T_LSTRING, T_LDOG, T_LPIPE,
    T_ALL
};
typedef char ro_all_there[T_ALL == SK_DEEP ? 1 : -1];

/* what a hand does, done at the next tick */
typedef enum { RO_PUSH, RO_PIN_IT, RO_BRAKE, RO_STOP, RO_MUTE, RO_ANCHOR, RO_WEIGHT, RO_CMDS } sk_cmd;
/* PUSH a detents (under 0: drag it); PIN_IT a: held at full speed; BRAKE a: a hand on the rim; STOP a: it stops for real, and starts;
 * MUTE lanes a; ANCHOR: the walks start again from nothing (the app has put what they leaned into the dials); WEIGHT of 16th a: b, 0..4 */
void ro_do(sk_core *c, sk_cmd what, int a, int b);
#define SK_DO ro_do

#define RO_WALKS 4
#define RO_LONGEST 43
extern const uint8_t RO_TURNS[RO_WALKS];
extern const uint8_t RO_LEANS[RO_WALKS]; /* the dial each leans on */
extern const uint8_t RO_RIM[16];         /* the weights as they come, 0..4 */

struct sk_core {
    int16_t v[SK_DEEP];
    /* the wheel */
    uint32_t ph, turn;                   /* where it is, a full turn is 2^32; how many it has made */
    float e, sp, jerk, bpm, rate, run;   /* what is in it 0..1; its speed 0..1; a shove just now; BPM; how fast just here; 0 stopped, 1 going */
    float wow;                           /* the pitch it gives the strings, in semitones, just now */
    int32_t last;                        /* the 32nd it was in */
    uint8_t pinned, brake, stopped, mute;
    uint8_t rim[16];
    /* somebody else at the crank */
    int32_t alone, nudges;               /* turns until they come; shoves they have left */
    /* the walks */
    int16_t ring[RO_WALKS][RO_LONGEST];
    float lean[RO_WALKS], amt[RO_WALKS], fade[RO_WALKS];
    int32_t hand[RO_WALKS];              /* ticks a hand still stills it */
    float event;                         /* the other string has gone elsewhere: 1, -1, or 0 */
    p_rng dice;
    /* the voices */
    kx_kick k;
    kx_vals kv, kn;
    k_lowroom low;
    kv_rumble rum;
    kv_metal pipe;
    float rv[K_PROPS], pv[K_PROPS];
    struct { uint32_t ph; float hz, jit, sub, noise; } s[3];
    uint32_t nz;
    p_svf_k fk, bk, hk, dk, dk2;
    p_svf fl, fr, bl, br, h1, d1, d2;
    float second, tone, duck, ducked, de, dd, dv, bounce, dn;
    uint32_t dp;
    k_tile tile;
    float g[RO_LANES], wet;
    float dry[K_TICK], wetk[K_TICK], l[K_TICK], r[K_TICK], il[K_TICK], ir[K_TICK], tl[K_TICK], tr[K_TICK], a[K_TICK], b[K_TICK], out[2 * K_TICK];
    uint32_t at_n, tick, now_n, stale;
    /* for the screen */
    volatile uint32_t struck[RO_LANES], bark[32];   /* now_n when it last sounded, 0: never */
    volatile float loud;                 /* the string's own loudness, slowly */
};

float ro_second(const sk_core *c);
float ro_leans(const sk_core *c, int p); /* how far dial p is leaned just now, in its own units */
/* skins: the same wheel in another cellar. The dials one doesn't name go back to where they came */
typedef struct { const char *name; struct { uint8_t p; int16_t v; } d[16]; } ro_skin;
#define RO_SKINS 5
extern const ro_skin RO_SKIN[RO_SKINS];
void ro_wear(int16_t *v, int k);         /* v: SK_DEEP values */
void ro_start(sk_core *c, int p);        /* for the check (tools/sketch_render.c): a state in which dial p is heard */
#define SK_AUD_START(c) ro_start(c, -1)
#define SK_AUD_ALONE(c, p) ro_start(c, p)
#endif
