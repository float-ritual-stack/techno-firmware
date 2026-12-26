/* SPDX-License-Identifier: MPL-2.0 */
/* SINE WALL in coffee table mode (coffee/coffee.h). Far: the kick and the hum in the next room. Near: all of it in, bright and rough. */
#define CF_SOUND(k, p) sw_sound(k, p)
#ifdef SW_MOODS                          /* it has moods of its own. The Wall is its first sound and stays as it is; the other three are moods, over its sound EIGHT MOODS,
                                          * and after a while they go on by themselves */
#define WALL 2                           /* the button the page opens on: lf1m likes that one best (2026-12-25) */
static const uint8_t MOOD[4] = { 5, 5, 0, 5 }, CF_GO[4] = { 6, 4, 0, 2 };   /* STILL, ENGINE, THE WALL, WIRE */
#define CF_OWN_MOODS
#define NEAR_HUM 75                      /* percent of its own, close up */
#define NEAR_DRIVE 600
#else
static const uint8_t MOOD[4] = { 3, 1, 0, 4 };   /* HUM ROOM, LOW TIDE, THE WALL, ALWAYS FALLING */
#define NEAR_HUM 100
#define NEAR_DRIVE 320
#endif
static const struct { uint8_t p; int16_t v; } KEEP[] = { { H_RISE, 40 } };   /* the hum is there in four seconds, not thirty */
static const struct { uint8_t p, abs; float far, near; } MOVES[] = {
    { W_LEVEL, 0, 0, 190 }, { Z_LEVEL, 0, 0, 185 }, { I_LEVEL, 0, 0, 200 }, { T_LEVEL, 0, 20, 200 },
    { K_LEVEL, 0, 82, 100 }, { K_CLICK, 0, 8, 170 }, { K_TONE, 0, 35, 150 }, { K_DRIVE, 0, 100, 260 }, { K_ROOM, 1, 45, 0 },
    { H_LEVEL, 0, 95, NEAR_HUM }, { H_ROOM, 0, 150, 80 }, { H_FIFTH, 0, 40, 160 }, { H_DRIVE, 0, 100, NEAR_DRIVE },
    { Z_EBB, 0, 100, 15 }, { W_EBB, 0, 100, 25 }, { I_EBB, 0, 100, 40 },
    { W_TONE, 0, 60, 260 }, { W_OPENS, 0, 50, 230 }, { Z_LENGTH, 0, 100, 160 }, { T_SPLIT, 1, 0, 50 }, { T_HITS, 0, 60, 150 }, { Z_HITS, 0, 100, 130 },
    { R_MTONE, 0, 30, 120 }, { R_SQUEEZE, 0, 70, 125 },
#ifdef CF_OWN_MOODS                      /* its moods leave the levels less room, so close up goes further another way: harsher, higher, longer */
    { Z_RING, 0, 90, 230 }, { T_LENGTH, 0, 70, 400 }, { T_TONE, 0, 100, 60 }, { K_LENGTH, 0, 115, 70 }, { H_OCT, 0, 60, 320 }, { W_RES, 0, 100, 300 },
#endif
};
static const uint8_t FLIP[] = {
    H_TUNE, H_TIDE, L_SHAPE, K_HITS, K_TURN, K_OWN, K_IN, K_AT, K_GONE, K_EVERY, T_HITS, T_TURN, T_OWN, T_IN, T_AT, T_TIDE,
    Z_STEP, Z_HITS, Z_TURN, Z_OWN, Z_IN, Z_AT, Z_TIDE, W_HITS, W_TURN, W_OWN, W_IN, W_AT, W_TIDE, I_RUN, I_EVERY, I_OWN, I_IN, I_AT, I_TIDE,
    R_MUTATE, R_CTIDE,
};
static void cf_open(uint32_t seed)       /* somewhere in the piece where there is something to hear, and not the same place each time */
{
    int32_t b = 24 + (int32_t)(seed % 200u), i;   /* within its first eight minutes: the piece as it was made */
    for (i = 0; i < 200 && sw_tide(&core, SW_BUZZ, (float)b) + sw_tide(&core, SW_WALL, (float)b) < 0.9f; i++)
        b++;
    want_round = (int32_t)(seed / 200u % 6u);
    want_place = b;
}
static void cf_lean(int on) { want_break = on; }   /* the kick goes, the rest comes in and apart; back with the next beat */
static void cf_again(void) { want_round = core.round + 1; }   /* another buzz */
#ifdef CF_OWN_MOODS
static int on_wall;
static void cf_go(int b)
{
    on_wall = b == WALL;
    want_mood = CF_GO[b];
}
static int cf_now(void)
{
    int b, m = mood_now();
    if (on_wall || m == CF_GO[WALL])     /* (gone on to THE WALL as a mood, it will not stay there: no button is lit) */
        return on_wall ? WALL : -1;
    for (b = 0; b < 4 && CF_GO[b] != m; b++)
        ;
    return b < 4 ? b : -1;
}
static void cf_ran(void)
{
    want[M_WHICH] = (int16_t)on_wall;    /* a choice: it does not slide */
    if (want_break) {                    /* some of its moods keep the noise low: leaned on, it comes up all the same */
        want[W_LEVEL] = SK_PAR[W_LEVEL].hi;
        want[Z_LEVEL] = SK_PAR[Z_LEVEL].hi;
        want[T_LEVEL] = SK_PAR[T_LEVEL].hi;
    }
    want_loose = 1;                      /* the dial's values are no hand's: the mood goes on bending all of them */
}
#endif
#include "coffee.h"
