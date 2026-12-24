/* SPDX-License-Identifier: MPL-2.0 */
/* PLATTER in coffee table mode (coffee/coffee.h). Far: a worn needle, the kick and the rumble through a wall. Near: a sharp one, and
 * everything cut hot. In the middle it is PLATTER as it is. */
#define CF_SOUND(k, p) pl_sound(k, p)
static const uint8_t MOOD[4] = { 1, 2, 0, 4 };   /* RUN-OUT, DUBPLATE, FIRST PRESSING, WARPED */
static struct { uint8_t p; int16_t v; } KEEP[] = { { S_SIDE, 0 } };
static const struct { uint8_t p, abs; float far, near; } MOVES[] = {
    { N_TONE, 1, 420, 9000 }, { P_TICK, 0, 0, 175 }, { P_PING, 0, 0, 180 }, { P_MURK, 0, 55, 150 }, { P_KICK, 0, 85, 100 },
    { P_RUMBLE, 0, 110, 100 }, { P_DUST, 0, 160, 130 }, { K_CLICK, 0, 0, 190 }, { K_DRIVE, 0, 100, 230 }, { R_GRIT, 0, 60, 170 },
    { M_TONE, 0, 60, 280 }, { T_HITS, 0, 100, 160 }, { I_HITS, 0, 100, 170 }, { M_HITS, 0, 100, 150 }, { N_SECOND, 0, 50, 190 },
    { E_LEVEL, 0, 130, 115 }, { S_SQUEEZE, 0, 90, 140 },
};
static const uint8_t FLIP[] = {
    K_HITS, K_TURN, M_TUNE, M_HITS, M_TURN, M_TIDE, T_HITS, T_TURN, T_TIDE, I_HITS, I_TURN, I_TIDE, I_TUNE, N_BEHIND, E_TIME, C_MODE, C_SWING,
    S_RPM, S_PITCH, S_SIDE,
};
static void cf_open(uint32_t seed)
{
    pl_start(&core, 12 + (int32_t)(seed % 300u));
    ui.hinted = 1;                       /* the picture's own hint is about a key that is not here */
}
static void cf_lean(int on)              /* the red line: a hand on the record, as black key 3 */
{
    static const uint8_t B[11] = PLAT_BLACK_KEYS;
    held_keys = on ? held_keys | 1u << B[2] : held_keys & ~(1u << B[2]);
}
static void cf_again(void) { KEEP[0].v = (int16_t)((KEEP[0].v + 1) % 100); }   /* another side: other bars, the same sounds */
#include "coffee.h"
