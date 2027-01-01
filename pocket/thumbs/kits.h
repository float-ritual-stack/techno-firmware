/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/kits.h - the cubes: what each face is, and what is on it when it comes out of the box. Less is more: a cube opens on the
 * kick and two or three sounds, and the faces left empty are for what gets thrown there. */
#ifndef KITS_H
#define KITS_H
#include "cube.h"

typedef struct {
    const char *cut, *grid;              /* X loud  x a hit  o soft  . nothing */
    int8_t note[4];                      /* its hits take these in turn, semitones over the key */
    float db, length, send;              /* over the cut's own; times its own length; how much of it the room hears */
} kit_face;
typedef struct {
    const char *name, *kick, *beat;      /* beat: one of the kit's phrases */
    float bpm, swing, room, kick_db;
    uint8_t opens;                       /* the face to look at first */
    kit_face face[CF_N];                 /* LOW, HATS, VOICE, TICK, METAL, AIR */
} kit;

#define NOTHING "................"
static const kit KIT[] = {
    { "LAST BUS", "NIGHT WALK", "FOUR", 118.0f, 0.18f, 0.34f, 0.0f, CF_LOW, {
        { "ONE LINE", "..x...x...x..x..", { 0, 0, 0, 3 }, -4.0f, 1.0f, 1.0f },
        { "IN THE TILES", "..x...x...x...x.", { 0 }, -4.0f, 1.0f, 1.0f },
        { "DRIP", NOTHING, { 0 }, 1.0f, 1.0f, 1.0f },
        { "KNOCK", "....x.......x..o", { 0 }, 4.0f, 1.0f, 1.0f },
        { "MAIN PIPE", NOTHING, { 0 }, 6.0f, 1.0f, 1.0f },
        { "REACH", NOTHING, { 0 }, 0.0f, 1.0f, 1.0f } } },
    { "WET PAVEMENT", "HEARTBEAT", "LEAN", 112.0f, 0.24f, 0.45f, 2.5f, CF_VOICE, {
        { "UNDERTOW", "..x.....x.......", { 0, 3 }, -1.0f, 1.5f, 1.0f },
        { "DRIPS", NOTHING, { 0 }, -2.0f, 1.0f, 1.0f },
        { "WET DOT", "x..x..x....o....", { 0, 7, 3, 0 }, 0.0f, 1.0f, 1.2f },
        { "RIM", "....x..o....x...", { 0 }, 1.0f, 1.0f, 1.0f },
        { "BIG DUCT", NOTHING, { 0 }, 8.0f, 1.0f, 1.0f },
        { "GARBAGE BAGS", NOTHING, { 0 }, -2.0f, 2.0f, 1.0f } } },
    { "CORNER SHOP", "SHYPHT", "LIMP", 120.0f, 0.22f, 0.26f, 2.0f, CF_LOW, {
        { "LATEX", "X.o..x....x..o..", { 0, 12, 0, 3 }, 2.0f, 1.0f, 1.0f },
        { "SHAKER", NOTHING, { 0 }, 6.0f, 1.0f, 1.0f },
        { "TABLA", NOTHING, { 0, 5 }, 2.0f, 1.0f, 1.0f },
        { "SHARP CLICK", "o.o.x.o.o.o.x.oo", { 0 }, 5.0f, 1.0f, 1.0f },
        { "DULL SNARE", "....X.......X..o", { 0 }, 2.0f, 1.0f, 1.0f },
        { "BOWED", NOTHING, { 0 }, 0.0f, 2.0f, 1.0f } } },
    { "SODIUM LIGHT", "RED LINE", "FOUR", 124.0f, 0.10f, 0.40f, 0.0f, CF_AIR, {
        { "HUM", "..x...x...x...x.", { 0 }, -4.0f, 1.0f, 1.0f },
        { "HATS", "....o.......o...", { 0 }, 3.0f, 1.0f, 1.0f },
        { "REED", NOTHING, { 0 }, 1.0f, 1.0f, 1.0f },
        { "DOT", NOTHING, { 0 }, 3.0f, 1.0f, 1.0f },
        { "SPRINKLER", NOTHING, { 0 }, 1.0f, 1.0f, 1.0f },
        { "REACH", "...x..x....x..o.", { 0, 0, 3, -2 }, 0.0f, 1.6f, 1.2f } } },
    { "LONG BLOCK", "BUNKER", "FOUR", 126.0f, 0.14f, 0.30f, 0.0f, CF_METAL, {
        { "THE STONES", "..x.......x.....", { 0, 3 }, 2.0f, 1.0f, 1.0f },
        { "STEAM", NOTHING, { 0 }, -2.0f, 1.0f, 1.0f },
        { "PIP", NOTHING, { 0, 7 }, 2.0f, 1.0f, 1.0f },
        { "KNOCK", "....x..o....x...", { 0 }, 4.0f, 1.0f, 1.0f },
        { "LOCKER", "x..o..x..o..x.o.", { 0 }, 4.0f, 1.0f, 1.0f },
        { "THE AC", NOTHING, { 0 }, -2.0f, 2.0f, 1.0f } } },
    { "KEYS OUT", "WAREHOUSE", "DEMBOW", 104.0f, 0.12f, 0.36f, 0.0f, CF_VOICE, {
        { "ONE LINE", "x.....x...x.....", { 0, 0, -2, 0 }, -4.0f, 1.8f, 1.0f },
        { "CONDENSE", "..o...x...o...x.", { 0 }, -4.0f, 1.0f, 1.0f },
        { "LOCKED BELL", "...x......x..o..", { 0, 3, 7 }, 1.0f, 1.0f, 1.3f },
        { "SHARP CLICK", NOTHING, { 0 }, 5.0f, 1.0f, 1.0f },
        { "LOW TOM", NOTHING, { 0, 5 }, -3.0f, 1.0f, 1.0f },
        { "LONG NOTES", NOTHING, { 0 }, 0.0f, 2.0f, 1.0f } } },
};
#define KITS ((int)(sizeof KIT / sizeof KIT[0]))

static void kit_fill(cube *c, const kit *k)                               /* as it comes out of the box */
{
    int f, i, n;
    for (f = 0; f < CF_N; f++)
        for (i = n = 0; i < 16; i++) {
            const char g = k->face[f].grid[i];
            c->at[f * 16 + i] = (cb_tile){ g == 'X' ? 3 : g == 'x' ? 2 : g == 'o' ? 1 : 0, 0, (uint8_t)(f * 16 + i), 0 };
            if (g != '.') c->at[f * 16 + i].note = k->face[f].note[n++ & 3];
        }
    c->turns = 0;
}
#endif
