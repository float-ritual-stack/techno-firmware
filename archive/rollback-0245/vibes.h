/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the VIBES: places to start from. Each is the defaults with these knobs moved (knob, value in
 * hundredths; 255 ends it). The app's VIBES page loads them, and tools/render.c (vibe=SEC:N) so they can be measured. */
#ifndef TM_VIBES_H
#define TM_VIBES_H
#include "tm_core.h"

#define NVIBE 7
static const char *const VIBE_NAME[NVIBE + 2] = {"BACK", "SAVED", "AS BUILT", "DUB ROOM", "WAREHOUSE", "ACID BATH", "BLEEP SCHOOL",
                                                "DEEP END", "STATIC"};
static const uint8_t VIBE[NVIBE][32][2] = {
    {{255, 0}},
    /* DUB ROOM, 126: an 808, the bass a long pulse on the off-beat, hardly an unz, everything into the echo */
    {{TM_P_TEMPO, 20}, {TM_P_SWING, 35}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_PV(TM_V_KICK, TM_VP_ENV), 65}, {TM_P_BASS, 30},
     {TM_P_ROLL, 80}, {TM_P_PLUCK, 25}, {TM_P_UNZ, 30}, {TM_P_RUMBLE, 30}, {TM_P_CLAP, 0}, {TM_P_ECHO + TM_V_CHORD, 80},
     {TM_P_ECHO + TM_V_HATS, 55}, {TM_P_DELAY, 70}, {TM_P_RETURN, 70}, {TM_P_REVERB, 65}, {TM_P_STAB, 75}, {TM_P_DENSITY, 40},
     {TM_P_DRIVE, 35}, {TM_PV(TM_V_CHORD, TM_VP_KIND), 37}, {TM_PV(TM_V_HATS, TM_VP_LEVEL), 40}, {TM_P_WET, 60}, {TM_P_FXDUCK, 50},
     {255, 0}},
    /* WAREHOUSE, 142: hard and low, the bunker's bassline, the rumble up, every unz, metal hats, the clap */
    {{TM_P_TEMPO, 75}, {TM_P_DRIVE, 80}, {TM_PV(TM_V_KICK, TM_VP_TUNE), 40}, {TM_P_BASS, 50}, {TM_P_ROLL, 85}, {TM_P_PLUCK, 60},
     {TM_PV(TM_V_SUB, TM_VP_KIND), 87}, {TM_P_RUMBLE, 80}, {TM_P_UNZ, 100}, {TM_PV(TM_V_HATS, TM_VP_KIND), 37}, {TM_P_CLAP, 80},
     {TM_P_CAVE + TM_V_KICK, 45}, {TM_P_HITS_HATS, 70}, {TM_P_RAT_HATS, 40}, {TM_P_HEAT, 70}, {TM_P_DOOM, 70}, {TM_P_CLANG, 70},
     {TM_P_DENSITY, 70}, {TM_P_STAB, 40}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 30}, {TM_P_REVERB, 60}, {TM_P_SWING, 0}, {255, 0}},
    /* ACID BATH, 136: a zap for a kick, the machine's roll wide open and ratcheting, the figure over it */
    {{TM_P_TEMPO, 55}, {TM_PV(TM_V_KICK, TM_VP_KIND), 62}, {TM_P_ROLL, 100}, {TM_P_PLUCK, 90}, {TM_P_RAT_ROLL, 50}, {TM_P_UNZ, 62},
     {TM_P_RUMBLE, 20}, {TM_P_SWING, 20}, {TM_P_ARP, 58}, {TM_P_ARATE, 83}, {TM_P_ARANGE, 70}, {TM_P_ACHANCE, 70},
     {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 80}, {TM_PV(TM_V_BLEEP, TM_VP_DEPTH), 70}, {TM_PV(TM_V_BLEEP, TM_VP_RATE), 30},
     {TM_P_ECHO + TM_V_BLEEP, 75}, {TM_P_STAB, 80}, {TM_PV(TM_V_CHORD, TM_VP_LEVEL), 70}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 25},
     {255, 0}},
    /* BLEEP SCHOOL, 130: half-time, a hollow bass in a loop of twelve that walks against them, clicks, no unz */
    {{TM_P_TEMPO, 35}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_P_BEAT, 37}, {TM_P_BASS, 70}, {TM_P_ROLL, 65}, {TM_P_PLUCK, 70},
     {TM_PV(TM_V_SUB, TM_VP_KIND), 62}, {TM_P_UNZ, 0}, {TM_P_RUMBLE, 10}, {TM_P_CLAP, 0}, {TM_P_ARP, 75}, {TM_P_ARATE, 50},
     {TM_P_ARANGE, 60}, {TM_P_ACHANCE, 85}, {TM_PV(TM_V_BLEEP, TM_VP_KIND), 62}, {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 85},
     {TM_PV(TM_V_HATS, TM_VP_KIND), 87}, {TM_PV(TM_V_TICK, TM_VP_LEVEL), 70}, {TM_P_CAVE + TM_V_BLEEP, 70}, {TM_P_TIME, 62},
     {TM_P_DELAY, 60}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 35}, {TM_P_DENSITY, 35}, {TM_P_SIREN, 0}, {TM_P_DOOM, 0}, {TM_P_STAB, 30},
     {255, 0}},
    /* DEEP END, 120: a dembow of long 808s, a wobbling sub on the off-beat, the abyss for a pad, no hats to speak of */
    {{TM_P_TEMPO, 0}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_PV(TM_V_KICK, TM_VP_ENV), 72}, {TM_P_BEAT, 62}, {TM_P_BASS, 30},
     {TM_P_ROLL, 50}, {TM_P_PLUCK, 15}, {TM_PV(TM_V_SUB, TM_VP_KIND), 37}, {TM_PV(TM_V_SUB, TM_VP_LEVEL), 68}, {TM_P_UNZ, 0},
     {TM_P_RUMBLE, 60}, {TM_P_CLAP, 0}, {TM_PV(TM_V_HATS, TM_VP_LEVEL), 25}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 80},
     {TM_PV(TM_V_PAD, TM_VP_KIND), 87}, {TM_P_DENSITY, 25}, {TM_P_DROPS, 70}, {TM_P_DEPTH, 80}, {TM_P_REVERB, 80},
     {TM_P_CAVE + TM_V_PAD, 80}, {TM_P_FILTER, 40}, {TM_P_WET, 65}, {TM_P_STAB, 20}, {TM_P_WIND, 70}, {255, 0}},
    /* STATIC, 146: a wall of dusty kicks on every 8th, the bass limping in sevens, dust and ratchets, the world loud */
    {{TM_P_TEMPO, 88}, {TM_PV(TM_V_KICK, TM_VP_KIND), 87}, {TM_P_BEAT, 90}, {TM_P_BASS, 95}, {TM_P_ROLL, 75},
     {TM_P_PLUCK, 45}, {TM_P_UNZ, 45}, {TM_P_SWING, 0}, {TM_PV(TM_V_HATS, TM_VP_KIND), 62}, {TM_P_RAT_HATS, 60}, {TM_P_RAT_STAB, 50},
     {TM_PV(TM_V_PAD, TM_VP_KIND), 62}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 40}, {TM_P_CLANG, 90}, {TM_P_WIND, 85}, {TM_P_SIREN, 80},
     {TM_P_HITS_BLEEP, 75}, {TM_PV(TM_V_BLEEP, TM_VP_KIND), 37}, {TM_P_MUTATE, 85}, {TM_P_WALK, 80}, {TM_P_SPIN, 80},
     {TM_P_AMOUNT, 80}, {TM_P_TIME, 12}, {TM_P_ECHO + TM_V_HATS, 70}, {TM_P_DRIVE, 65}, {255, 0}},
};

#endif
