/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/sounds.h - the shelves: every sound a place on the cube can have, and the kick's place too, sixteen to a shelf as the page shows them.
 * lf1m, 2027-01-01: "like replacing air with a tom, or making everything a different high hat sample". What a sound is (its kind) is its mark
 * and its word, wherever it is put. (Not here: DROWNED. It is the kick in a low room, and where there is no kick beside it, nothing.) A cube's own way with a sound (kits.h) goes before what is said here. */
#ifndef SOUNDS_H
#define SOUNDS_H
typedef enum { SK_LOW, SK_HATS, SK_VOICE, SK_TICK, SK_METAL, SK_AIR, SK_KICK, SK_TOM, SK_SNARE } sk_kind;   /* index.html's KINDS and MARK */
typedef struct { const char *cut; sk_kind kind; float db, length; } shelf_sound;   /* db: over the cut's own, to sit beside the others; length: times its own */
#define BARE { 0, SK_LOW, 0.0f, 1.0f }
enum { SHELVES = 4, SHELF_N = 16 };
static const shelf_sound SHELF[SHELVES * SHELF_N] = {
    /* Kicks, and what goes under them */
    { "HEARTBEAT", SK_KICK, 2.5f, 1 }, { "WAREHOUSE", SK_KICK, 0, 1 }, { "RED LINE", SK_KICK, 0, 1 }, { "BUNKER", SK_KICK, 0, 1 },
    { "SHYPHT", SK_KICK, 2, 1 }, { "NIGHT WALK", SK_KICK, 0, 1 }, { "SIMMER", SK_KICK, 2, 1 }, BARE,
    { "ONE LINE", SK_LOW, -4, 1 }, { "LATEX", SK_LOW, 2, 1 }, { "THE STONES", SK_LOW, 2, 1 }, { "UNDERTOW", SK_LOW, -1, 1.5f },
    { "HUM", SK_LOW, -4, 1 }, { "SILT", SK_LOW, 0, 1 }, { "RUN-OUT", SK_LOW, 0, 1 }, BARE,
    /* Hats */
    { "HATS", SK_HATS, 3, 1 }, { "SHAKER", SK_HATS, 6, 1 }, { "BRUSH", SK_HATS, 3, 1 }, { "SURFACE", SK_HATS, 3, 1 },
    { "IN THE TILES", SK_HATS, -4, 1 }, { "STEAM", SK_HATS, -2, 1 }, { "TILE MIST", SK_HATS, -3, 1 }, { "CONDENSE", SK_HATS, -4, 1 },
    { "BREATH", SK_HATS, -5, 1 }, { "THIN METAL", SK_HATS, -4, 1 }, { "GRIT", SK_HATS, -4, 1 }, { "INSECTS", SK_HATS, 3, 1 },
    { "SHARP CLICK", SK_TICK, 5, 1 }, { "RIM", SK_TICK, 1, 1 }, { "DOT", SK_TICK, 3, 1 }, { "LONG DROP", SK_HATS, -3, 1 },
    /* Drums */
    { "LOW TOM", SK_TOM, -3, 1 }, { "OLD SKIN", SK_TOM, 4, 1 }, { "KNOCK", SK_TICK, 4, 1 }, { "DULL SNARE", SK_SNARE, 2, 1 },
    { "MAIN PIPE", SK_METAL, 6, 1 }, { "LOCKER", SK_METAL, 4, 1 }, { "BIG DUCT", SK_METAL, 8, 1 }, { "SPRINKLER", SK_METAL, 1, 1 },
    { "BUZZ", SK_METAL, -5, 1 }, { "CRUSHED", SK_METAL, 0, 1 }, { "WET CLOTH", SK_HATS, -6, 1 }, { "DRIPS", SK_HATS, -2, 1 },
    { "TABLA", SK_VOICE, 2, 1 }, BARE, BARE, BARE,
    /* Notes, and air */
    { "PIP", SK_VOICE, 2, 1 }, { "DRIP", SK_VOICE, 1, 1 }, { "WET DOT", SK_VOICE, 0, 1 }, { "LOCKED BELL", SK_VOICE, 1, 1 },
    { "REED", SK_VOICE, 1, 1 }, { "FAR SONG", SK_VOICE, 1, 1 }, { "TANNOY", SK_VOICE, 0, 1 }, { "PLATFORM HUM", SK_AIR, -4, 1 },
    { "REACH", SK_AIR, 0, 1 }, { "BOWED", SK_AIR, 0, 2 }, { "GARBAGE BAGS", SK_AIR, -2, 2 }, { "LONG NOTES", SK_AIR, 0, 2 },
    { "WHITE WALL", SK_AIR, 0, 1 }, { "THE AC", SK_AIR, -2, 2 }, { "SPECKS", SK_AIR, 5, 1 }, BARE,
};
/* Whole kits of ours, to flip through: the six sides as kits.h has them (LOW, HATS, VOICE, TICK, METAL, AIR), then the kick */
enum { SETS_OURS = 4 };
static const struct { const char *name, *cut[7]; } OURS[SETS_OURS] = {
    { "SKINS", { "LOW TOM", "SHAKER", "TABLA", "KNOCK", "DULL SNARE", "OLD SKIN", "SHYPHT" } },
    { "RAIN", { "CONDENSE", "IN THE TILES", "WET DOT", "DRIPS", "LONG DROP", "TILE MIST", "HEARTBEAT" } },
    { "PIPES", { "BIG DUCT", "THIN METAL", "LOCKER", "RIM", "MAIN PIPE", "THE AC", "BUNKER" } },
    { "PLATFORM", { "HUM", "BRUSH", "TANNOY", "DOT", "LOCKED BELL", "FAR SONG", "SIMMER" } },
};
#define PCM_DB 6.0f                     /* the recorded ones, all of them, beside ours. Measured: tests/cube.mjs */
#endif
