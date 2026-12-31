/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's scenes: nine rooms, four takes in each, every take one line a sound. The first take is the toy as it was; the next three
 * go somewhere from there. A line: the cut, its pattern, how loud (70 as measured), its envelope, its LFO and what that moves, and how
 * far its tone and its length are from the cut's own (hundredths of two octaves). All the takes of a scene share its tempo. */
#ifndef TN_SCENES_H
#define TN_SCENES_H
#include "core.h"

enum { E_MADE, E_PLUCK, E_CHOP, E_GATED, E_SWELL, E_BREATH, E_REVERSE, E_TAIL };
enum { W_OFF, W_TIDE, W_BREATH, W_SHIVER, W_STAIRS, W_PUMP, W_DRUNK, W_LIMP };

typedef struct { const char *cut, *phrase; uint8_t level, env, lfo, to; int8_t tone, len; } tn_line;
typedef struct { const char *name; int8_t key; uint8_t swing, room, echo, lid, ring; tn_line s[KL_N]; } tn_rom;
typedef struct { uint8_t bpm; tn_rom take[TN_TAKES]; } tn_room;

const char *const TN_SCENE[TN_SCENES] = { "LOW TIDE", "SINE WALL", "SWEATBOX", "PLATTER", "BUNKER", "WOE", "NOCTURNAL", "BASEMENT", "DEPARTURES" };
const char *const TN_ABOUT[TN_SCENES] = {
    "A DROWNED FLOOR, AND THINGS THAT DRIP IN IT", "BARE SINES, CLICKS AND ONE BUZZ", "A WAREHOUSE WITH PIPES IN IT",
    "A RECORD HELD DOWN UNTIL IT GROANS", "A LOW ROOM WITH A HEAVY DOOR", "BLOCKS, RUBBER, A LIMP",
    "SKINS AND INSECTS, FAR AWAY", "TILES, STEAM AND LONG DROPS", "EVERY TRAIN IS A SOUND" };
const uint8_t TN_HUE[TN_SCENES][3] = { { 255, 176, 84 }, { 236, 236, 230 }, { 255, 128, 64 }, { 246, 84, 80 }, { 255, 184, 64 }, { 206, 222, 110 }, { 188, 176, 255 }, { 170, 232, 190 }, { 255, 224, 128 } };

/* what plays when a take opens, over its kick. The rest of its line-up waits for a tap, or for GENERATIVE. After lf1m, 2026-12-25: "don't start
 * every new scene with like all voices and audio spectrum occupied". Never both of a pair that sits in one place (dust and air, voice and metal);
 * SIMMER brings its own rumble, so its takes leave the low to it; two takes of a scene never open the same way */
#define OL (1 << KL_LOW)
#define OD (1 << KL_DUST)
#define OV (1 << KL_VOICE)
#define OM (1 << KL_METAL)
#define OA (1 << KL_AIR)
static const uint8_t OPENS[TN_SCENES][TN_TAKES] = {
    { OL | OV, OD | OV, OL | OD, OV | OA },          /* LOW TIDE */
    { OL | OD | OV | OM | OA, OL | OM | OA, OV | OM | OA, OL | OM | OA },   /* SINE WALL: what FLOODS is out when it opens, and comes by itself */
    { OL | OD, OL | OM, OD | OV, OL | OD | OV },     /* SWEATBOX */
    { OL | OV, OL | OA, OD | OV, OL | OM },          /* PLATTER */
    { OL, OL | OD, OL | OM, OV },                    /* BUNKER */
    { OL | OD, OL | OV, OL | OA, OL | OM },          /* WOE */
    { OD | OV, OV | OA, OA, OL | OD },               /* NOCTURNAL */
    { OD | OV, OD | OM, OD, OL | OV },               /* BASEMENT */
    { OL | OD, OL | OM, OL | OA, OL | OD | OM },     /* DEPARTURES: always on its low, with one train; the last is a whoop and its crack */
};

/* SINE WALL is the toy's own way to have less: its sounds are all there, and each is gone and then all there on a long round of its own (an LFO
 * that FLOODS), over a kick, clicks and a hum that stay. lf1m, 2026-12-26: "get the one in tenant more alinged with what the older one was like".
 * ONE HEARTBEAT is THE WALL, its columns and its bars (sketches/sinewall/core.c); the other three are pulled out of the same wall.
 * { the take, whose, its round in bars (0: it stays), how deep, in after so many bars, its columns if not the pattern's own (bit 0: the first),
 *   round after so many 16ths (0: the pattern's), 1: four bars here and four a fourth down } */
#define TN_WALL 1
#define TN_SWEATS 2
typedef struct { uint8_t name, lane, bars, deep, after; uint16_t cols; uint8_t loop, fall; } tn_flood;
static const tn_flood FLOOD[] = {
    { 4, KL_LOW, 34, 60, 0, 0, 0, 0 }, { 4, KL_DUST, 0, 0, 0, 0x2449, 0, 0 }, { 4, KL_VOICE, 26, 100, 4, 0x000F, 32, 0 },
    { 4, KL_METAL, 40, 100, 6, 0xA54A, 0, 1 }, { 4, KL_AIR, 56, 100, 14, 0, 0, 0 },
    { 5, KL_METAL, 26, 100, 3, 0, 0, 0 }, { 5, KL_AIR, 40, 100, 8, 0, 0, 0 },
    { 6, KL_METAL, 34, 100, 4, 0, 0, 1 }, { 6, KL_AIR, 56, 100, 8, 0, 0, 0 },
    { 7, KL_METAL, 26, 100, 4, 0, 0, 0 }, { 7, KL_AIR, 34, 100, 8, 0, 0, 0 },
};

/* DEPARTURES: how near each train is, how late, whether it is stuck, and how much less of it goes out into the hall, %, as the take has them
 * (web/departures is where it is from). LAST TRAIN's METAL is the crack to its DUST's whoop: as late as that, right here, and dry. lf1m, 2026-12-31,
 * of the whoop by itself: "its like all 'whiiiii' of a whip, but no crack to make it actually connect" */
static const uint8_t TRAIN[TN_TAKES][KL_N][4] = {
    { { 100, 0, 0 }, { 94, 0, 0 }, { 92, 6, 0 }, { 84, 12, 0 }, { 78, 0, 0 }, { 76, 0, 0 } },
    { { 100, 0, 0 }, { 96, 26, 0 }, { 74, 58, 0 }, { 70, 76, 0 }, { 84, 42, 0 }, { 78, 60, 0 } },
    { { 100, 0, 0 }, { 92, 0, 0 }, { 76, 20, 0 }, { 90, 34, 0 }, { 68, 50, 0 }, { 70, 0, 0 } },
    { { 100, 0, 0 }, { 94, 0, 0 }, { 88, 18, 0 }, { 66, 18, 0 }, { 100, 18, 0, 80 }, { 78, 0, 0 } },
};

static const tn_room ROOM[TN_SCENES] = {
    { 116, {
        { "HIGH WATER", 0, 6, 42, 60, 72, 20, {
            { "RED LINE", "FOUR", 70, 0, 0, 0, 0, 0 }, { "DROWNED", "BY THE BEAT", 60, 0, W_TIDE, TO_TONE, 0, 0 },
            { "BRUSH", "GHOSTS", 72, 0, 0, 0, 0, 0 }, { "DRIP", "DRIPPING 11", 64, 0, W_BREATH, TO_TONE, 0, 0 },
            { "MAIN PIPE", "KNOCK 14", 60, 0, 0, 0, 0, 0 }, { "GARBAGE BAGS", "SLOW TURN", 54, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "SLACK", 0, 10, 56, 66, 58, 25, {
            { "SIMMER", "LEAN", 70, 0, 0, 0, 0, 0 }, { "DROWNED", "BY THE BEAT", 64, 0, W_BREATH, TO_TONE, -10, 0 },
            { "WET CLOTH", "HARDLY", 44, 0, 0, 0, 0, 20 }, { "TABLA", "SEVEN ROUND", 62, 0, W_DRUNK, TO_LEVEL, 0, 25 },
            { "BIG DUCT", "ONCE", 54, 0, 0, 0, 0, 30 }, { "LONG NOTES", "SLOW TURN", 52, 0, W_TIDE, TO_LEVEL, 0, 0 } } },
        { "MUD", -2, 14, 36, 55, 50, 34, {
            { "NIGHT WALK", "LIMP", 70, 0, 0, 0, 0, 0 }, { "SILT", "SHADOW", 90, 0, W_TIDE, TO_TONE, 10, 10 },
            { "LONG DROP", "ELEVEN", 62, 0, 0, 0, 0, 0 }, { "DRIP", "CALLING", 64, 0, W_STAIRS, TO_TONE, -20, 20 },
            { "LOCKER", "SIX", 66, E_PLUCK, 0, 0, -10, 0 }, { "GARBAGE BAGS", "ANSWER", 64, 0, 0, 0, -10, 0 } } },
        { "GULLS", 3, 4, 62, 72, 80, 15, {
            { "RED LINE", "HALF TIME", 74, 0, 0, 0, 0, 0 }, { "UNDERTOW", "HELD", 64, 0, W_TIDE, TO_TONE, 0, 0 },
            { "BREATH", "FIVE", 34, 0, W_BREATH, TO_LEVEL, 0, 20 }, { "FAR SONG", "ONE, FAR OFF", 56, 0, 0, 0, 0, 20 },
            { "SPRINKLER", "THIRTEEN", 44, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "REACH", "SLOW TURN", 66, E_BREATH, 0, 0, 0, 0 } } } } },
    { 120, {
        { "ONE HEARTBEAT", 4, 0, 30, 6, 100, 0, {
            { "FIRST KICK", "FOUR", 78, 0, 0, 0, 0, 0 }, { "HUM", "HELD", 52, 0, 0, 0, 0, 0 },
            { "SHARP CLICK", "OFF BEATS", 45, 0, 0, 0, 0, 0 }, { "PIP", "FOUR IN A ROW", 24, 0, 0, 0, 0, 0 },
            { "BARE BUZZ", "SINE WALL 7", 28, 0, 0, 0, 0, 0 }, { "FULL WALL", "SLABS", 85, 0, 0, 0, 0, 0 } } },
        { "TEST TONE", 0, 0, 20, 30, 92, 10, {
            { "FIRST KICK", "LEAN", 76, 0, 0, 0, 0, 0 }, { "HUM", "BY THE BEAT", 76, E_CHOP, W_BREATH, TO_TONE, 0, 0 },
            { "SURFACE", "EVERY 16TH", 64, 0, W_LIMP, TO_LEVEL, 0, -10 }, { "PIP", "THREE NOTES", 74, 0, 0, 0, 0, 20 },
            { "CRUSHED", "THIRTEEN", 36, 0, 0, 0, 0, 0 }, { "WHITE WALL", "REACHING", 50, 0, 0, 0, 0, 0 } } },
        { "CARRIER", -5, 4, 44, 60, 70, 20, {
            { "BUNKER", "FOUR", 68, 0, 0, 0, 0, 0 }, { "HUM", "SEVEN", 62, 0, W_TIDE, TO_PUSH, 20, 0 },
            { "GRIT", "SEVEN OF 16", 44, 0, 0, 0, 0, 0 }, { "PIP", "SEVEN ROUND", 66, 0, W_TIDE, TO_PITCH, 0, 40 },
            { "BARE BUZZ", "ONCE", 40, E_TAIL, 0, 0, -20, 40 }, { "LONG NOTES", "SLOW TURN", 56, 0, 0, 0, 0, 0 } } },
        { "LINE OUT", 0, 8, 30, 60, 84, 10, {
            { "FIRST KICK", "HALF TIME", 84, 0, 0, 0, 0, 0 }, { "ONE LINE", "OFF BEAT", 62, 0, W_TIDE, TO_TONE, -10, 0 },
            { "SHARP CLICK", "ELEVEN", 86, 0, 0, 0, -20, 20 }, { "WET DOT", "CALLING", 74, 0, W_DRUNK, TO_TONE, 0, 0 },
            { "BARE BUZZ", "SIX", 34, 0, 0, 0, 0, -20 }, { "WHITE WALL", "UNDER THE KICK", 50, 0, 0, 0, 0, 0 } } } } },
    { 122, {
        { "FIRST FLOOR", 0, 5, 40, 58, 74, 22, {
            { "WAREHOUSE", "FOUR", 72, 0, 0, 0, 0, 0 }, { "ONE LINE", "SWEATBOX 2", 74, 0, W_TIDE, TO_TONE, 0, 0 },
            { "SHAKER", "OFF BEATS", 42, 0, 0, 0, -25, 0 }, { "WET DOT", "THREE NOTES", 70, 0, W_DRUNK, TO_TONE, 0, 0 },
            { "LOCKER", "THIRTEEN", 44, 0, 0, 0, 0, 0 }, { "THE AC", "ALL OF IT", 52, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "BOILER", 0, 7, 48, 64, 56, 30, {
            { "WAREHOUSE", "LEAN", 72, 0, 0, 0, 0, 0 }, { "ONE LINE", "SWEATBOX 1", 64, 0, W_BREATH, TO_PUSH, -12, 10 },
            { "STEAM", "FIVE", 46, 0, W_BREATH, TO_LEVEL, 0, 0 }, { "DRIP", "DRIPPING 11", 48, 0, 0, 0, 0, 10 },
            { "MAIN PIPE", "BACK OF IT", 42, 0, 0, 0, 0, 20 }, { "GARBAGE BAGS", "HALF A BAR", 60, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "LOADING DOCK", -3, 10, 54, 70, 66, 25, {
            { "SHYPHT", "DEMBOW", 70, 0, 0, 0, 0, 0 }, { "DROWNED", "BY THE BEAT", 60, 0, 0, 0, 0, 0 },
            { "RIM", "SEVEN OF 16", 42, 0, W_DRUNK, TO_LEVEL, -20, 0 }, { "LOCKED BELL", "ONE, FAR OFF", 62, 0, 0, 0, 0, 40 },
            { "BIG DUCT", "FACTORY", 33, 0, W_STAIRS, TO_TONE, 0, 0 }, { "THE AC", "UNDER THE KICK", 62, 0, 0, 0, 10, 0 } } },
        { "LIGHTS UP", 5, 3, 34, 55, 86, 12, {
            { "WAREHOUSE", "FOUR", 72, 0, 0, 0, 0, 0 }, { "LATEX", "SHADOW", 84, 0, W_TIDE, TO_TONE, 0, -10 },
            { "HATS", "EVERY 16TH", 36, E_PLUCK, W_LIMP, TO_LEVEL, -30, 0 }, { "TABLA", "SKIN", 62, 0, 0, 0, 0, 0 },
            { "SPRINKLER", "SIX", 42, 0, W_TIDE, TO_LEVEL, 0, 0 }, { "SPECKS", "ALL OF IT", 68, 0, W_BREATH, TO_LEVEL, 0, 0 } } } } },
    { 118, {
        { "SIDE A", 0, 4, 34, 56, 66, 30, {
            { "RED LINE", "FOUR", 70, 0, 0, 0, 0, 0 }, { "RUN-OUT", "HELD", 62, 0, W_TIDE, TO_TONE, 0, 0 },
            { "SURFACE", "GHOSTS", 72, 0, 0, 0, 0, 0 }, { "LOCKED BELL", "SEVEN ROUND", 70, 0, W_DRUNK, TO_LEVEL, 0, 0 },
            { "MAIN PIPE", "ONCE", 56, 0, 0, 0, 0, 0 }, { "SPECKS", "ALL OF IT", 78, 0, W_TIDE, TO_LEVEL, 0, 0 } } },
        { "THUMB ON IT", -4, 12, 28, 60, 44, 45, {
            { "RED LINE", "LIMP", 68, 0, 0, 0, 0, 20 }, { "SILT", "STRETCHED", 74, 0, W_DRUNK, TO_PITCH, 0, 0 },
            { "DOT", "ELEVEN", 86, 0, 0, 0, 0, 0 }, { "LOCKED BELL", "DRIPPING 11", 92, E_REVERSE, 0, 0, 0, 0 },
            { "CRUSHED", "KNOCK 14", 42, 0, 0, 0, -20, 0 }, { "SPECKS", "ALL OF IT", 78, 0, 0, 0, -10, 0 } } },
        { "RUN-OUT GROOVE", 0, 6, 58, 76, 56, 25, {
            { "SIMMER", "HALF TIME", 74, 0, 0, 0, 0, 0 }, { "RUN-OUT", "BY THE BEAT", 64, 0, W_BREATH, TO_TONE, 10, 0 },
            { "TILE MIST", "HARDLY", 64, 0, 0, 0, 0, 0 }, { "FAR SONG", "CALLING", 62, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "BIG DUCT", "SIX", 46, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "BOWED", "SLOW TURN", 58, 0, W_TIDE, TO_TONE, -10, 0 } } },
        { "SIDE B", 3, 8, 38, 50, 72, 25, {
            { "NIGHT WALK", "FOUR", 70, 0, 0, 0, 0, 0 }, { "THE STONES", "SHADOW", 86, 0, W_TIDE, TO_PUSH, 0, 0 },
            { "SURFACE", "OFF BEATS", 74, 0, W_BREATH, TO_TONE, 0, 15 }, { "REED", "THREE NOTES", 62, 0, W_DRUNK, TO_LEVEL, 0, -10 },
            { "LOCKER", "BACK OF IT", 56, 0, 0, 0, 0, 0 }, { "THE AC", "SLABS", 56, 0, 0, 0, 0, 0 } } } } },
    { 126, {
        { "DOOR SHUT", 0, 3, 38, 50, 58, 30, {
            { "BUNKER", "FOUR", 70, 0, 0, 0, 0, 0 }, { "DROWNED", "BY THE BEAT", 58, 0, 0, 0, 0, 0 },
            { "DOT", "OFF BEATS", 72, 0, 0, 0, 0, 0 }, { "DRIP", "SEVEN ROUND", 62, 0, W_TIDE, TO_TONE, -10, 0 },
            { "LOCKER", "KNOCK 14", 56, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "THE AC", "ALL OF IT", 54, 0, W_TIDE, TO_TONE, -15, 0 } } },
        { "THE STONES", 0, 6, 44, 58, 50, 35, {
            { "BUNKER", "LEAN", 68, 0, 0, 0, 0, 0 }, { "THE STONES", "THREES", 84, E_CHOP, W_TIDE, TO_TONE, 0, 0 },
            { "GRIT", "GHOSTS", 52, 0, 0, 0, -10, 0 }, { "TABLA", "DRIPPING 11", 58, 0, 0, 0, 0, 10 },
            { "BIG DUCT", "BACK OF IT", 90, 0, 0, 0, 0, 0 }, { "GARBAGE BAGS", "UNDER THE KICK", 92, 0, 0, 0, 0, 0 } } },
        { "GENERATOR", -2, 2, 26, 62, 66, 40, {
            { "WAREHOUSE", "FOUR", 74, 0, 0, 0, 0, 0 }, { "LATEX", "THREES", 82, 0, W_TIDE, TO_TONE, -10, -10 },
            { "THIN METAL", "SEVEN OF 16", 31, 0, W_STAIRS, TO_LEVEL, 0, 0 }, { "PIP", "SKIN", 64, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "CRUSHED", "SINE WALL 7", 52, 0, W_TIDE, TO_TONE, 0, 0 }, { "WHITE WALL", "SLABS", 70, 0, W_DRUNK, TO_TONE, 0, 0 } } },
        { "LAST ONE OUT", 0, 9, 66, 74, 46, 25, {
            { "SIMMER", "FOUR", 68, 0, 0, 0, 0, 0 }, { "DROWNED", "HELD", 62, 0, W_BREATH, TO_TONE, -10, 0 },
            { "DRIPS", "FIVE", 38, 0, 0, 0, 0, 0 }, { "FAR SONG", "ONE, FAR OFF", 68, 0, 0, 0, 0, 0 },
            { "MAIN PIPE", "THIRTEEN", 92, E_TAIL, 0, 0, 0, 30 }, { "BOWED", "ANSWER", 92, 0, W_TIDE, TO_TONE, -20, 0 } } } } },
    { 98, {
        { "BLOCKS", 0, 12, 30, 55, 74, 25, {
            { "SHYPHT", "DEMBOW", 72, 0, 0, 0, 0, 0 }, { "LATEX", "STRETCHED", 76, 0, W_BREATH, TO_TONE, 0, 0 },
            { "RIM", "ELEVEN", 78, 0, 0, 0, 0, 0 }, { "WET DOT", "SKIN", 68, 0, W_DRUNK, TO_TONE, 0, 0 },
            { "SPRINKLER", "SIX", 46, 0, 0, 0, 0, 0 }, { "SPECKS", "ALL OF IT", 76, 0, W_TIDE, TO_LEVEL, 0, 0 } } },
        { "SCRAP", -1, 16, 40, 66, 60, 35, {
            { "SHYPHT", "LIMP", 76, 0, 0, 0, 0, 0 }, { "LATEX", "TWELVE", 92, 0, W_STAIRS, TO_TONE, -8, 0 },
            { "DOT", "SEVEN OF 16", 74, 0, W_LIMP, TO_TONE, 0, 0 }, { "TABLA", "CALLING", 72, 0, 0, 0, 0, 0 },
            { "CRUSHED", "FACTORY", 44, E_PLUCK, W_DRUNK, TO_TONE, 0, 0 }, { "GARBAGE BAGS", "HALF A BAR", 62, 0, 0, 0, 0, 0 } } },
        { "SLOW WEEK", 0, 18, 56, 74, 54, 25, {
            { "NIGHT WALK", "HALF TIME", 76, 0, 0, 0, 0, 0 }, { "THE STONES", "SEVEN", 78, 0, W_TIDE, TO_PUSH, 0, 20 },
            { "CONDENSE", "HARDLY", 62, 0, 0, 0, 0, 0 }, { "REED", "THREE NOTES", 60, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "MAIN PIPE", "ONCE", 72, 0, 0, 0, 0, 0 }, { "BOWED", "SLOW TURN", 58, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "BAD KNEE", -5, 14, 26, 48, 68, 30, {
            { "BUNKER", "LIMP", 70, 0, 0, 0, 0, 0 }, { "SILT", "SHADOW", 92, 0, W_LIMP, TO_TONE, 0, 0 },
            { "RIM", "FIVE", 70, 0, 0, 0, -15, 15 }, { "WET DOT", "SEVEN ROUND", 74, E_GATED, 0, 0, 0, 0 },
            { "LOCKER", "FACTORY", 54, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "THE AC", "UNDER THE KICK", 64, 0, 0, 0, 0, 0 } } } } },
    { 104, {
        { "INSECTS", 0, 8, 54, 64, 70, 18, {
            { "NIGHT WALK", "LEAN", 70, 0, 0, 0, 0, 0 }, { "UNDERTOW", "HELD, MOVING", 64, 0, W_TIDE, TO_TONE, 0, 0 },
            { "INSECTS", "SEVEN OF 16", 68, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "TABLA", "SKIN", 64, 0, 0, 0, 0, 0 },
            { "SPRINKLER", "ONCE", 50, 0, 0, 0, 0, 0 }, { "REACH", "ANSWER", 72, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "PORCH", -2, 14, 60, 70, 60, 20, {
            { "NIGHT WALK", "HALF TIME", 76, 0, 0, 0, 0, 0 }, { "UNDERTOW", "SHADOW", 92, E_SWELL, 0, 0, 0, 0 },
            { "BRUSH", "ELEVEN", 74, 0, W_BREATH, TO_LEVEL, 0, 0 }, { "REED", "CALLING", 62, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "MAIN PIPE", "THIRTEEN", 56, 0, 0, 0, 0, 20 }, { "LONG NOTES", "SLOW TURN", 50, 0, W_TIDE, TO_LEVEL, 0, 0 } } },
        { "FAR FIELD", 3, 6, 74, 78, 66, 15, {
            { "SIMMER", "HALF TIME", 74, 0, 0, 0, 0, 0 }, { "HUM", "HELD, MOVING", 52, 0, W_TIDE, TO_PUSH, 0, 0 },
            { "BREATH", "HARDLY", 56, 0, 0, 0, 0, 25 }, { "FAR SONG", "THREE NOTES", 48, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "BIG DUCT", "ONCE", 80, E_TAIL, 0, 0, 0, 40 }, { "REACH", "SLOW TURN", 60, E_BREATH, 0, 0, -10, 0 } } },
        { "BAT HOUSE", 0, 12, 46, 72, 72, 28, {
            { "NIGHT WALK", "DEMBOW", 66, 0, 0, 0, 0, 0 }, { "THE STONES", "TWELVE", 82, 0, W_TIDE, TO_PUSH, 0, 0 },
            { "INSECTS", "FIVE", 72, 0, W_STAIRS, TO_PITCH, 0, -20 }, { "TABLA", "DRIPPING 11", 64, 0, W_DRUNK, TO_PITCH, 0, 0 },
            { "BUZZ", "SIX", 34, 0, W_TIDE, TO_LEVEL, 0, -20 }, { "BOWED", "REACHING", 62, 0, 0, 0, 0, 0 } } } } },
    { 112, {
        { "WET TILES", 0, 10, 40, 58, 72, 18, {
            { "SIMMER", "FOUR", 72, 0, 0, 0, 0, 0 }, { "DROWNED", "BY THE BEAT", 62, 0, W_TIDE, TO_TONE, 0, 0 },
            { "IN THE TILES", "GHOSTS", 54, 0, 0, 0, 0, 0 }, { "DRIP", "ONE, FAR OFF", 74, 0, 0, 0, 0, 20 },
            { "MAIN PIPE", "ONCE", 58, 0, 0, 0, 0, 0 }, { "THE AC", "ALL OF IT", 52, 0, W_TIDE, TO_TONE, -20, 0 } } },
        { "LONG DROP", 0, 14, 50, 66, 64, 24, {
            { "SIMMER", "LEAN", 70, 0, 0, 0, 0, 0 }, { "HUM", "BY THE BEAT", 62, E_SWELL, 0, 0, 0, 0 },
            { "LONG DROP", "SEVEN OF 16", 48, 0, W_DRUNK, TO_TONE, 0, 0 }, { "TABLA", "SEVEN ROUND", 64, 0, W_DRUNK, TO_LEVEL, 0, 0 },
            { "LOCKER", "THIRTEEN", 52, 0, 0, 0, 0, 0 }, { "GARBAGE BAGS", "SLOW TURN", 54, 0, W_TIDE, TO_TONE, -10, 0 } } },
        { "HAT GREMLIN", 0, 8, 30, 72, 78, 20, {
            { "SIMMER", "FOUR", 72, 0, 0, 0, 0, 0 }, { "ONE LINE", "SHADOW", 68, 0, W_TIDE, TO_TONE, -10, 0 },
            { "LONG DROP", "EVERY 16TH", 46, 0, 0, 0, 0, 0 }, { "WET DOT", "SKIN", 64, 0, W_STAIRS, TO_TONE, 0, 0 },
            { "SPRINKLER", "SIX", 42, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "SPECKS", "ALL OF IT", 78, 0, 0, 0, 0, 0 } } },
        { "STEAM ROOM", -3, 6, 62, 70, 52, 22, {
            { "RED LINE", "LEAN", 70, 0, 0, 0, 0, 0 }, { "RUN-OUT", "HELD", 64, 0, W_BREATH, TO_TONE, 0, 0 },
            { "STEAM", "OFF BEATS", 64, 0, W_BREATH, TO_LEVEL, 0, 20 }, { "FAR SONG", "CALLING", 52, 0, 0, 0, 0, 0 },
            { "BIG DUCT", "KNOCK 14", 30, 0, 0, 0, 0, 0 }, { "WHITE WALL", "HALF A BAR", 84, 0, W_TIDE, TO_TONE, 0, 0 } } } } },
    { 118, {
        { "FIRST TRAIN", 0, 13, 52, 46, 70, 14, {
            { "SIMMER", "LEAN", 74, 0, 0, 0, 0, 0 }, { "TRACK BED", "THE POOL", 96, 0, 0, TO_LEVEL, 0, 0 },
            { "IN THE TILES", "GHOSTS", 29, 0, 0, TO_LEVEL, -10, 0 }, { "TANNOY", "NOWHERE", 84, 0, 0, TO_LEVEL, -20, 0 },
            { "RAILS", "CAR PARK", 56, 0, 0, TO_LEVEL, 0, 0 }, { "UNDER THE HALL", "THE SEA", 80, 0, 0, TO_LEVEL, 0, 0 } } },
        { "SIGNAL FAILURE", 0, 16, 50, 56, 72, 16, {
            { "SIMMER", "LEAN", 72, 0, 0, 0, 0, 0 }, { "TRACK BED", "BOILER ROOM", 98, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "WET FLOOR", "NIGHT BUS", 52, 0, 0, TO_LEVEL, -10, 10 }, { "STATION BELL", "QUARRY", 76, 0, 0, TO_LEVEL, 0, 0 },
            { "RAILS", "LOW BLOW", 60, 0, 0, TO_LEVEL, 0, 0 }, { "UNDER THE HALL", "SMOKING AREA", 80, 0, W_TIDE, TO_TONE, 0, 0 } } },
        { "MIND THE GAP", 0, 13, 50, 56, 74, 16, {
            { "SIMMER", "FOUR", 73, 0, 0, 0, 0, 0 }, { "TRACK BED", "PIPE ORGAN", 98, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "WET FLOOR", "AFTERS", 56, 0, 0, TO_LEVEL, 0, 0 }, { "TANNOY", "UNDERPASS", 80, 0, 0, TO_LEVEL, -20, 0 },
            { "RAILS", "KEBAB", 58, 0, W_DRUNK, TO_LEVEL, 0, 0 }, { "UNDER THE HALL", "DEAD AIR", 74, 0, 0, TO_LEVEL, 0, 0 } } },
        { "LAST TRAIN", 0, 10, 48, 62, 84, 16, {
            { "SIMMER", "HALF TIME", 73, 0, 0, 0, 0, 0 }, { "TRACK BED", "BOILER ROOM", 100, 0, W_TIDE, TO_LEVEL, 0, 0 },
            { "LONG DROP", "HARDLY", 60, 0, 0, TO_LEVEL, 0, 0 }, { "STATION BELL", "LOW BLOW", 86, 0, 0, TO_LEVEL, 0, 0 },
            { "LOCKER", "BACK OF IT", 84, E_PLUCK, 0, TO_LEVEL, 60, 0 }, { "UNDER THE HALL", "THE LONG WAY", 80, 0, W_TIDE, TO_TONE, 0, 0 } } } } },
};
#ifdef K_STEPS
/* What a few takes have drawn on the steps of one sound (k_line; on a phone only, the FM-1 has no room for it and plays them as they are written above).
 * Few on purpose: the ones whose pattern was one note, or one strength, over and over. PITCH and HIT with a length go round by themselves, against the
 * pattern. Picking the pattern by its name is the plain one; so is a session from before 2026-12-31's second half (HS_PLAIN) */
typedef struct { uint8_t name, lane, pitch_n, hit_n; uint32_t slide; int8_t pitch[16], hit[16]; } tn_rows;
static const tn_rows ROWS[] = {
    /* LINE OUT, ONE LINE on the off beats: three notes over its four hits, home every three bars, and the last of the bar slides */
    { 7, KL_LOW, 12, 0, 1u << 14, { 0, 0, 0, 0, 0, 0, -2, 0, 0, 0, 3, 0 }, { 0, 0, 80, 0, 0, 0, 62, 0, 0, 0, 86, 0, 0, 0, 52, 0 } },
    /* LIGHTS UP, HATS on every 16th: twelve strengths over sixteen steps, so the one that leans walks from beat to beat */
    { 11, KL_DUST, 0, 12, 0, { 0 }, { 78, 26, 62, 40, 92, 22, 70, 46, 76, 32, 58, 42 } },
    /* THE STONES, THREES: each three leans on its last, and the fourth sinks and slides home */
    { 17, KL_LOW, 0, 0, 1u << 13 | 1u << 15, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, -2, 0 }, { 0, 68, 52, 92, 0, 72, 48, 94, 0, 64, 54, 88, 0, 82, 92, 44 } },
    /* GENERATOR, THREES again: as even as it was, but every fifth 16th sags, so the dip never falls where it did */
    { 18, KL_LOW, 5, 0, 0, { 0, 0, 0, -2, 0 }, { 0 } },
    /* SCRAP, LATEX in twelve: rubber. It is pulled into the soft one and into the last */
    { 21, KL_LOW, 0, 0, 1u << 6 | 1u << 9, { 0 }, { 86, 0, 0, 60, 0, 0, 44, 0, 0, 74 } },
};
#define TN_ROWS ((int)(sizeof ROWS / sizeof ROWS[0]))
#endif
#endif
