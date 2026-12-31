/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_cuts.h - the bin: every voice of the kit, and the CUTS made from them, each named for what it is and the toy it is
 * from. A new sound is one line here: a voice, eight numbers, a level, a look. tools/kit_level.c measures the levels. */
#ifndef K_CUTS_H
#define K_CUTS_H
#include "k_voice.h"
#include "k_low.h"
#include "k_top.h"
#include "k_air.h"
#include "k_smear.h"
#include "k_throat.h"
#ifdef K_DRUMS                           /* TENEMENT's phone pages (core.h there). The voice and its cuts come last, so without it all is as it was */
#include "k_drum.h"
#endif

enum { KV_KICK, KV_BASS, KV_RUBBER, KV_MURK, KV_RUMBLE, KV_GRAIN, KV_PING, KV_DRIP, KV_METAL, KV_BUZZ, KV_HUM, KV_WALL, KV_STRINGS, KV_HISS, KV_THROAT,
#ifdef K_DRUMS
    KV_DRUM,
#endif
    KV_N };

#ifndef K_SPECKS                         /* (TENEMENT has it duller: core.h there) */
#define K_SPECKS { 3400, 7, 300, 100, 60, 90, 0, 40 }
#endif
#define TUNE_(d) { "TUNE", "ST", -24, 72, d, 0, "ITS NOTE, OVER THE KEY" }
static const k_voice K_VOICE[KV_N] = {
    { "KICK", "A sine that falls, a grain of noise on its front", sizeof(kv_kick), {
        { "TOP", "HZ", 48, 400, 150, 0, "WHERE ITS FALL STARTS" },
        { "TUNE", "HZ", 300, 900, 450, 1, "THE NOTE THE KICK LANDS ON" },
        { "DROP", "MS", 4, 200, 30, 0, "HOW SLOWLY IT GETS THERE" },
        { "HOLD", "MS", 0, 200, 0, 0, "HOW LONG IT STAYS FULL BEFORE IT FADES" },
        { "LENGTH", "MS", 60, 1500, 600, 0, "HOW LONG IT TAKES TO FADE" },
        { "CLICK", "%", 0, 200, 40, 0, "THE NOISE ON ITS FRONT" },
        { "CLICK AT", "HZ", 300, 6000, 1500, 0, "HOW BRIGHT THAT NOISE IS" },
        { "DRIVE", "", 10, 80, 12, 1, "HOW HARD IT IS PUSHED" } }, kv_kick_strike, kv_kick_run },
    { "BASS", "A sine with corners, pushed, then shut in", sizeof(kv_bass), {
        TUNE_(0),
        { "LENGTH", "%", 10, 400, 130, 0, "HOW MUCH OF ITS STEP IT LASTS" },
        { "TONE", "HZ", 60, 3000, 190, 0, "HOW FAR IT IS SHUT IN" },
        { "DRIVE", "", 5, 90, 22, 1, "HOW HARD IT IS PUSHED" },
        { "CORNERS", "%", 0, 100, 35, 0, "A TRIANGLE IN WITH THE SINE" },
        { "SLIDE", "MS", 0, 400, 20, 0, "HOW LONG IT TAKES FROM NOTE TO NOTE" },
        { "SOFT", "MS", 1, 200, 3, 0, "HOW GENTLY IT STARTS" },
        { "BREATHE", "%", 0, 100, 40, 0, "ITS TONE LEANS OPEN AND SHUT OVER THE BARS" } }, kv_bass_strike, kv_bass_run },
    { "RUBBER", "A saw through a filter that rings and slides", sizeof(kv_rubber), {
        TUNE_(12),
        { "CUT", "HZ", 60, 3000, 140, 0, "WHERE ITS FILTER COMES TO REST" },
        { "SQUELCH", "DB", 0, 280, 220, 1, "HOW MUCH THAT FILTER RINGS" },
        { "OPENS", "%", 100, 1200, 260, 0, "HOW FAR EACH HIT THROWS IT OPEN" },
        { "LENGTH", "%", 20, 400, 130, 0, "HOW MUCH OF ITS STEP IT LASTS" },
        { "SLIDE", "MS", 0, 400, 60, 0, "HOW LONG IT TAKES FROM NOTE TO NOTE" },
        { "ACCENT", "%", 0, 200, 100, 0, "HOW MUCH MORE THE LOUD ONES GET" },
        { "BODY", "%", 0, 150, 0, 0, "A PLAIN SINE UNDER IT" } }, kv_rubber_strike, kv_rubber_run },
    { "MURK", "Leans in rather than starts, under a lid", sizeof(kv_murk), {
        TUNE_(12),
        { "LEAN", "MS", 0, 900, 160, 0, "HOW LONG IT TAKES TO LEAN IN" },
        { "LENGTH", "MS", 80, 6000, 1400, 0, "HOW LONG IT TAKES TO LEAVE" },
        { "CUT", "HZ", 50, 3000, 80, 0, "HOW DARK IT IS SHUT" },
        { "OPENS", "HZ", 0, 3000, 390, 0, "HOW FAR IT LEANS OPEN" },
        { "RESO", "", 5, 90, 18, 1, "HOW MUCH THE LID RINGS" },
        { "DRIVE", "", 5, 60, 14, 1, "HOW HARD IT IS PUSHED" },
        { "APART", "CT", 0, 50, 7, 0, "ITS TWO HALVES OUT OF TUNE" } }, kv_murk_strike, kv_murk_run },
    { "RUMBLE", "The floor drowned in a low room, out of its way", sizeof(kv_rumble), {
        { "FROM", "%", 0, 100, 100, 0, "0 IS NOISE, 100 IS THE FLOOR ITSELF, DROWNED" },
        { "TONE", "HZ", 50, 900, 105, 0, "HOW DARK IT IS" },
        { "WIDTH", "", 5, 80, 14, 1, "THE NOISE: HOW WIDE ROUND ITS NOTE" },
        { "GRIT", "", 5, 200, 30, 1, "HOW HARD IT IS DRIVEN" },
        { "BACK", "MS", 20, 600, 200, 0, "HOW LONG IT TAKES TO COME BACK AFTER THE FLOOR" },
        { "DUCK", "%", 0, 100, 76, 0, "HOW FAR IT GETS OUT OF THE FLOOR'S WAY" },
        { "LOW CUT", "HZ", 20, 120, 34, 0, "WHAT IS UNDER THIS IS LEFT TO THE FLOOR" },
        { "LENGTH", "%", 10, 200, 100, 0, "HOW MUCH OF ITS STEP IT LASTS" } }, kv_rumble_strike, kv_rumble_run },
    { "GRAIN", "Noise through one filter, gone in milliseconds", sizeof(kv_grain), {
        { "TONE", "HZ", 200, 12000, 2700, 0, "HOW HIGH IT SITS" },
        { "NARROW", "", 5, 200, 11, 1, "NARROW ENOUGH, IT IS NEARLY A NOTE" },
        { "AIRY", "%", 0, 100, 0, 0, "ONLY THE TOP OF THE NOISE" },
        { "LENGTH", "MS", 3, 600, 90, 0, "HOW LONG IT TAKES TO FADE" },
        { "SOFT", "MS", 0, 300, 10, 1, "HOW GENTLY IT STARTS" },
        { "BODY", "%", 0, 200, 0, 0, "A SHORT TONE UNDER IT" },
        { "BODY AT", "HZ", 60, 4000, 600, 0, "WHERE THAT TONE IS" },
        { "WIDE", "%", 0, 100, 30, 0, "HOW FAR LEFT AND RIGHT THE HITS LAND" } }, kv_grain_strike, kv_grain_run },
    { "PING", "A sine that is struck: pip, drum or bell", sizeof(kv_ping), {
        TUNE_(43),
        { "LENGTH", "MS", 8, 6000, 380, 0, "HOW LONG IT TAKES TO FADE" },
        { "METAL", "%", 0, 200, 0, 0, "HOW MUCH LIKE A BELL" },
        { "RATIO", "", 50, 900, 141, 2, "WHICH BELL" },
        { "BEND", "%", 0, 200, 0, 0, "HOW FAR IT FALLS INTO ITS NOTE, LIKE A SKIN" },
        { "SKIN", "%", 0, 200, 0, 0, "THE HAND ON IT" },
        { "SOFT", "MS", 0, 2000, 0, 1, "HOW GENTLY IT STARTS" },
        { "WIDE", "%", 0, 100, 30, 0, "HOW FAR LEFT AND RIGHT THE HITS LAND" } }, kv_ping_strike, kv_ping_run },
    { "DRIP", "A few partials, and a filter that falls shut", sizeof(kv_drip), {
        TUNE_(24),
        { "TONE", "HZ", 100, 6000, 520, 0, "WHERE ITS FILTER FALLS TO" },
        { "RESO", "", 5, 150, 28, 1, "HOW MUCH THAT FILTER RINGS" },
        { "LENGTH", "MS", 20, 2000, 110, 0, "HOW LONG IT LASTS" },
        { "FALL", "MS", 5, 1000, 110, 0, "HOW SLOWLY THE FILTER FALLS" },
        { "BRIGHT", "%", 0, 200, 100, 0, "HOW MUCH THERE IS TO SHUT" },
        { "SOFT", "MS", 0, 2000, 6, 1, "HOW GENTLY IT STARTS" },
        { "WIDE", "%", 0, 100, 30, 0, "HOW FAR LEFT AND RIGHT THE HITS LAND" } }, kv_drip_strike, kv_drip_run },
    { "METAL", "Ducts, pipes and sheets, struck, shaken by the floor", sizeof(kv_metal), {
        { "THING", "", 1, 16, 6, 0, "WHAT IS HIT: DUCTS, PIPES, SHEETS" },
        { "HIT WITH", "HZ", 150, 6000, 1000, 0, "A FIST, A SHOE, A SPANNER" },
        { "RING", "%", 10, 400, 120, 0, "HOW LONG IT RINGS" },
        { "TUNE", "ST", -12, 24, 0, 0, "ALL OF IT, HIGHER OR LOWER" },
        { "RATTLE", "%", 0, 200, 60, 0, "LOOSE SCREWS" },
        { "SHAKE", "%", 0, 200, 80, 0, "HOW MUCH THE FLOOR KEEPS IT RINGING" },
        { "HAND", "%", 0, 200, 100, 0, "THE THUD OF WHAT HITS IT" },
        { "WIDE", "%", 0, 100, 60, 0, "HOW FAR LEFT AND RIGHT THE HITS LAND" } }, kv_metal_strike, kv_metal_run },
    { "BUZZ", "A square, rung by a sine that does not fit it", sizeof(kv_buzz), {
        TUNE_(12),
        { "RING", "", 20, 900, 271, 2, "THE SINE THAT DOES NOT FIT" },
        { "LENGTH", "%", 5, 200, 90, 0, "HOW MUCH OF ITS STEP IT LASTS" },
        { "HOLD", "", 1, 40, 1, 0, "SAMPLES HELD: CRUSHED" },
        { "THIN", "HZ", 40, 2000, 150, 0, "WHAT IS UNDER THIS IS GONE" },
        { "TONE", "HZ", 200, 12000, 5000, 0, "WHAT IS OVER THIS IS GONE" },
        { "SOFT", "MS", 0, 1000, 0, 1, "HOW GENTLY IT STARTS" },
        { "WIDE", "%", 0, 100, 40, 0, "HOW FAR LEFT AND RIGHT THE HITS LAND" } }, kv_buzz_strike, kv_buzz_run },
    { "HUM", "Sines: a root, a fifth, an octave, a beat", sizeof(kv_hum), {
        TUNE_(0),
        { "FIFTH", "%", 0, 100, 35, 0, "THE FIFTH OVER IT" },
        { "OCTAVE", "%", 0, 100, 25, 0, "THE OCTAVE OVER IT" },
        { "BEAT", "HZ", 0, 80, 3, 1, "TWO OF THEM, SO MANY TIMES A SECOND APART" },
        { "DRIVE", "", 10, 90, 10, 1, "HOW HARD IT IS PUSHED" },
        { "SWELL", "MS", 5, 6000, 60, 0, "HOW LONG IT TAKES TO COME" },
        { "FADE", "MS", 5, 6000, 300, 0, "HOW LONG IT TAKES TO GO" },
        { "LENGTH", "%", 5, 200, 100, 0, "HOW MUCH OF ITS STEP IT LASTS" } }, kv_hum_strike, kv_hum_run },
    { "WALL", "Noise behind a filter, let through in slabs", sizeof(kv_wall), {
        { "TONE", "HZ", 100, 12000, 600, 0, "HOW BRIGHT IT IS" },
        { "RESO", "", 5, 120, 11, 1, "HOW MUCH THE FILTER RINGS" },
        { "THIN", "HZ", 20, 6000, 60, 0, "WHAT IS UNDER THIS IS GONE" },
        { "LENGTH", "%", 5, 200, 100, 0, "HOW MUCH OF ITS STEP IT LASTS" },
        { "SOFT", "MS", 0, 3000, 0, 0, "HOW SLOWLY IT COMES AND GOES" },
        { "SPECKS", "%", 0, 100, 0, 0, "SINGLE CRACKS INSTEAD OF A HISS" },
        { "GRIT", "", 0, 100, 0, 1, "HOW HARD IT IS PUSHED" },
        { "WIDE", "%", 0, 100, 30, 0, "HOW FAR LEFT AND RIGHT THE SLABS STAND" } }, kv_wall_strike, kv_wall_run },
    { "STRINGS", "Saws in pairs, bowed or held, shut in", sizeof(kv_strings), {
        TUNE_(12),
        { "CHORD", "", 1, KS_CHORDS, 2, 0, "WHICH NOTES TOGETHER" },
        { "TONE", "HZ", 80, 6000, 400, 0, "HOW FAR IT IS SHUT IN" },
        { "APART", "CT", 0, 60, 10, 0, "EACH PAIR OUT OF TUNE" },
        { "SWELL", "MS", 0, 6000, 400, 0, "HOW LONG IT TAKES TO COME" },
        { "FADE", "MS", 0, 6000, 800, 0, "HOW LONG IT TAKES TO GO" },
        { "LEANS", "%", 0, 100, 40, 0, "ITS TONE OPENS AND SHUTS OVER THE BARS" },
        { "LENGTH", "%", 5, 200, 100, 0, "HOW MUCH OF ITS STEP IT LASTS" } }, kv_strings_strike, kv_strings_run },
    { "HISS", "Steam, drops and thin metal, no two hits alike", sizeof(kv_hiss), {
        { "TONE", "HZ", 300, 9000, 3700, 0, "HOW HIGH THE HIT SITS" },
        { "LENGTH", "MS", 8, 600, 70, 0, "HOW LONG THE HIT ITSELF LASTS, BEFORE THE ROOM" },
        { "SOFT", "MS", 0, 60, 6, 0, "HOW SLOWLY IT STARTS.  MORE: THE TICK GOES" },
        { "FALL", "%", -100, 100, 0, 0, "LEFT: IT RISES, LIKE A DROP.  RIGHT: IT SIGHS DOWN" },
        { "NARROW", "%", 0, 100, 18, 0, "LEFT: OPEN AIR.  RIGHT: IT RINGS ON ONE NOTE" },
        { "METAL", "%", 0, 100, 25, 0, "FROM NOISE TO A THIN SHEET OF METAL" },
        { "GRAINS", "%", -100, 100, 0, 0, "LEFT: DROPS OF WATER.  RIGHT: IT BREAKS INTO GRAINS" },
        { "VARY", "%", 0, 200, 100, 0, "HOW DIFFERENT EACH HIT IS.  0: ALL ALIKE" } }, kv_hiss_strike, kv_hiss_run },
    { "THROAT", "Something that opens and shuts, through a small loudspeaker", sizeof(kv_throat), {
        TUNE_(12),
        { "LENGTH", "MS", 60, 4000, 320, 0, "HOW LONG IT TAKES TO SHUT AGAIN" },
        { "SPEAKER", "HZ", 200, 6000, 1050, 0, "THE LOUDSPEAKER: A TIN CAN, OR A WHOLE HALL" },
        { "DRIVE", "", 5, 90, 30, 1, "HOW HARD IT IS PUSHED" },
        { "SIZE", "%", 50, 180, 100, 0, "HOW BIG THE HEAD IS.  LEFT: A GIANT" },
        { "GLIDE", "MS", 0, 900, 60, 0, "HOW SLOWLY ITS MOUTH MOVES" },
        { "BREATH", "%", 0, 200, 25, 0, "THE AIR IN IT" },
        { "APART", "%", 0, 100, 0, 0, "0: IT SPEAKS.  MORE: THREE OF THEM, HUMMING" } }, kv_throat_strike, kv_throat_run },
#ifdef K_DRUMS
    { "DRUM", "A skin with wires under it, struck and over", sizeof(kv_drum), {
        { "TUNE", "ST", 9, 36, 20, 0, "THE NOTE OF THE SKIN" },
        { "FALL", "%", 0, 100, 30, 0, "HOW FAR OVER ITS NOTE IT STARTS" },
        { "LENGTH", "MS", 60, 420, 200, 0, "HOW LONG IT TAKES TO BE OVER.  NEVER MORE THAN A BEAT" },
        { "SKIN", "%", 0, 100, 40, 0, "LEFT: ROUND.  RIGHT: A HAND ON A TIGHT SKIN" },
        { "WIRES", "%", 0, 100, 0, 0, "FROM A TOM TO A SNARE.  THE SKIN STAYS UNDER IT" },
        { "TONE", "HZ", 400, 3200, 1200, 0, "HOW DARK THE WIRES AND THE DIRT ARE" },
        { "DIRT", "%", 0, 100, 20, 0, "HOW HARD IT IS PUSHED" },
        { "HANDS", "", 1, 4, 1, 0, "MORE THAN ONE: THEY CLAP" } }, kv_drum_strike, kv_drum_run },
#endif
};

/* two of these numbers aren't an amount but a place in a list: what is there is called this. 0: a number like any other */
static inline const char *k_prop_name(int voice, int i, int v)
{
    return voice == KV_METAL && i == KT_THING ? KT_THE[(v - 1) & (KT_THINGS - 1)].name : voice == KV_STRINGS && i == KS_CHORD ? KS_NAME[(uint32_t)(v - 1) % KS_CHORDS] : 0;
}

typedef union {                          /* room for any of them */
    uint32_t u;
    kv_kick a; kv_bass b; kv_rubber c; kv_murk d; kv_rumble e; kv_grain f; kv_ping g; kv_drip h; kv_metal i; kv_buzz j; kv_hum k; kv_wall l; kv_strings m; kv_hiss n; kv_throat o;
#ifdef K_DRUMS
    kv_drum p;                           /* (smaller than the largest of them: no RAM of its own) */
#endif
} k_state;

/* what a cut is for */
enum { KL_FLOOR, KL_LOW, KL_DUST, KL_VOICE, KL_METAL, KL_AIR, KL_N };
/* how it is drawn (k_look.h) */
enum { LK_DISC, LK_EMBER, LK_BLOCKS, LK_BAR, LK_SPECK, LK_RING, LK_PIPE, LK_GROOVE, LK_STRING, LK_RAMP, LK_N };

typedef struct {
    const char *name, *from;             /* 12 letters; the toy it was cut from */
    uint8_t voice, lane, look;
    uint8_t r, g, b;                     /* its colour, that toy's */
    int16_t db;                          /* tenths of a dB that bring it to its lane's level */
    int16_t v[K_PROPS];
} k_cut;

#define SINE_ 236, 236, 230
#define SWEAT_ 255, 128, 64             /* (bright enough to be told apart on the FM-1's own screen, and none of them cyan) */
#define PLAT_ 246, 84, 80
#define GNOM_ 255, 184, 64
#define WOE_ 206, 222, 110
#define NOCT_ 188, 176, 255
#define UNDER_ 226, 200, 156
#define THUMP_ 255, 110, 90
#define SMEAR_ 170, 232, 190
#define STATION_ 255, 206, 72
static const k_cut K_CUT[] = {
    /* the floor */
    { "HEARTBEAT", "SINE WALL", KV_KICK, KL_FLOOR, LK_BAR, SINE_, -73, { 64, 460, 130, 0, 400, 45, 2000, 10 } },
    { "WAREHOUSE", "SWEATBOX", KV_KICK, KL_FLOOR, LK_DISC, SWEAT_, -82, { 170, 460, 20, 0, 570, 55, 1300, 16 } },
    { "RED LINE", "PLATTER", KV_KICK, KL_FLOOR, LK_GROOVE, PLAT_, -85, { 150, 460, 34, 11, 950, 40, 3000, 14 } },
    { "BUNKER", "GNOMON", KV_KICK, KL_FLOOR, LK_EMBER, GNOM_, -78, { 228, 450, 13, 35, 730, 40, 2200, 10 } },
    { "SHYPHT", "WOE", KV_KICK, KL_FLOOR, LK_BLOCKS, WOE_, -74, { 120, 400, 40, 0, 550, 18, 1800, 10 } },
    { "NIGHT WALK", "NOCTURNAL", KV_KICK, KL_FLOOR, LK_DISC, NOCT_, -80, { 150, 410, 40, 0, 890, 25, 4000, 15 } },
    { "SIMMER", "THUMP", KV_KICK, KL_FLOOR, LK_EMBER, THUMP_, -112, { 116, 375, 74, 40, 430, 50, 1800, 30 } },   /* lf1m's, 2026-12-23; the rest of it is in sketches/offcuts/kick.h. Its level is set by hand: kit_level says -85, too loud in OFFCUTS */
    /* low */
    { "ONE LINE", "SWEATBOX", KV_BASS, KL_LOW, LK_RAMP, SWEAT_, -157, { 0, 130, 190, 22, 35, 20, 3, 40 } },
    { "LATEX", "WOE", KV_RUBBER, KL_LOW, LK_BLOCKS, WOE_, -180, { 12, 140, 200, 260, 130, 60, 100, 0 } },
    { "DROWNED", "GNOMON", KV_RUMBLE, KL_LOW, LK_EMBER, GNOM_, -119, { 100, 105, 14, 30, 200, 76, 34, 100 } },
    { "RUN-OUT", "PLATTER", KV_RUMBLE, KL_LOW, LK_GROOVE, PLAT_, 12, { 0, 98, 14, 26, 90, 100, 25, 100 } },
    { "THE STONES", "GNOMON", KV_MURK, KL_LOW, LK_EMBER, GNOM_, -203, { 12, 160, 1400, 80, 390, 18, 14, 7 } },
    { "SILT", "PLATTER", KV_MURK, KL_LOW, LK_GROOVE, PLAT_, -140, { 0, 4, 420, 200, 100, 32, 10, 0 } },
    { "HUM", "SINE WALL", KV_HUM, KL_LOW, LK_STRING, SINE_, -114, { 0, 35, 25, 3, 10, 60, 300, 100 } },
    { "UNDERTOW", "NOCTURNAL", KV_STRINGS, KL_LOW, LK_RAMP, NOCT_, -76, { 0, 1, 300, 10, 30, 200, 24, 100 } },
    /* dust */
    { "SHARP CLICK", "SINE WALL", KV_GRAIN, KL_DUST, LK_BAR, SINE_, -21, { 3000, 11, 100, 7, 0, 0, 1000, 20 } },
    { "SHAKER", "SWEATBOX", KV_GRAIN, KL_DUST, LK_SPECK, SWEAT_, -111, { 2700, 11, 0, 97, 10, 0, 600, 30 } },
    { "SURFACE", "PLATTER", KV_GRAIN, KL_DUST, LK_SPECK, PLAT_, -232, { 2100, 60, 25, 60, 0, 0, 600, 30 } },
    { "RIM", "WOE", KV_GRAIN, KL_DUST, LK_BLOCKS, WOE_, -227, { 2300, 60, 0, 32, 0, 40, 1700, 70 } },
    { "DOT", "WOE", KV_GRAIN, KL_DUST, LK_BLOCKS, WOE_, -245, { 1500, 70, 0, 40, 0, 0, 600, 80 } },
    { "HATS", "NOCTURNAL", KV_GRAIN, KL_DUST, LK_SPECK, NOCT_, -113, { 6000, 10, 0, 130, 0, 0, 600, 40 } },
    { "BRUSH", "UNDERPASS", KV_GRAIN, KL_DUST, LK_STRING, UNDER_, -116, { 1500, 8, 30, 170, 25, 26, 470, 40 } },
    { "INSECTS", "NOCTURNAL", KV_PING, KL_DUST, LK_SPECK, NOCT_, -188, { 55, 60, 0, 141, 0, 6, 0, 80 } },
    /* SMEAR's hats (k_smear.h). Their levels are set in OFFCUTS with its room, where most of their sound is: kit_level leaves them */
    { "IN THE TILES", "SMEAR", KV_HISS, KL_DUST, LK_SPECK, SMEAR_, 26, { 3700, 70, 6, 0, 18, 25, 0, 100 } },
    { "STEAM", "SMEAR", KV_HISS, KL_DUST, LK_STRING, SMEAR_, -38, { 3400, 160, 14, -20, 35, 0, 0, 100 } },
    { "TILE MIST", "SMEAR", KV_HISS, KL_DUST, LK_RAMP, SMEAR_, -20, { 3700, 200, 6, 0, 40, 30, -6, 100 } },
    { "CONDENSE", "SMEAR", KV_HISS, KL_DUST, LK_SPECK, SMEAR_, -1, { 2600, 85, 4, 0, 28, 0, 25, 100 } },
    { "BREATH", "SMEAR", KV_HISS, KL_DUST, LK_STRING, SMEAR_, -40, { 2100, 190, 26, 45, 30, 0, 0, 100 } },
    { "THIN METAL", "SMEAR", KV_HISS, KL_DUST, LK_PIPE, SMEAR_, 1, { 3300, 130, 2, 0, 45, 100, 0, 100 } },
    { "GRIT", "SMEAR", KV_HISS, KL_DUST, LK_SPECK, SMEAR_, 2, { 2900, 120, 0, 0, 12, 0, 52, 100 } },
    { "DRIPS", "SMEAR", KV_HISS, KL_DUST, LK_RING, SMEAR_, 23, { 1500, 60, 0, -45, 50, 0, -75, 100 } },
    { "WET CLOTH", "SMEAR", KV_HISS, KL_DUST, LK_BLOCKS, SMEAR_, -1, { 1300, 75, 5, 30, 22, 0, 10, 100 } },
    { "LONG DROP", "SMEAR", KV_HISS, KL_DUST, LK_RING, SMEAR_, 3, { 1407, 30, 8, -80, 1, 28, -68, 186 } },   /* lf1m's, from WET CLOTH, 2026-12-23 */
    /* the voice */
    { "PIP", "SINE WALL", KV_PING, KL_VOICE, LK_BAR, SINE_, -175, { 48, 84, 0, 141, 0, 0, 10, 0 } },
    { "DRIP", "SWEATBOX", KV_DRIP, KL_VOICE, LK_RING, SWEAT_, -226, { 24, 520, 28, 110, 110, 100, 6, 30 } },
    { "LOCKED BELL", "PLATTER", KV_PING, KL_VOICE, LK_GROOVE, PLAT_, -215, { 36, 390, 60, 141, 0, 0, 0, 40 } },
    { "WET DOT", "WOE", KV_DRIP, KL_VOICE, LK_BLOCKS, WOE_, -204, { 36, 1800, 8, 90, 300, 0, 0, 70 } },
    { "TABLA", "NOCTURNAL", KV_PING, KL_VOICE, LK_RING, NOCT_, -217, { 24, 460, 0, 141, 50, 70, 0, 50 } },
    { "FAR SONG", "NOCTURNAL", KV_PING, KL_VOICE, LK_RING, NOCT_, -253, { 36, 2300, 10, 300, 0, 0, 60, 60 } },
    { "REED", "UNDERPASS", KV_PING, KL_VOICE, LK_STRING, UNDER_, -241, { 36, 1500, 55, 100, 0, 0, 200, 50 } },
    /* metal */
    { "MAIN PIPE", "SWEATBOX", KV_METAL, KL_METAL, LK_PIPE, SWEAT_, -341, { 6, 700, 120, 0, 60, 80, 100, 60 } },
    { "LOCKER", "SWEATBOX", KV_METAL, KL_METAL, LK_PIPE, SWEAT_, -285, { 14, 1300, 110, 0, 90, 60, 100, 60 } },
    { "BIG DUCT", "SWEATBOX", KV_METAL, KL_METAL, LK_PIPE, SWEAT_, -342, { 1, 420, 170, 0, 30, 130, 60, 40 } },
    { "SPRINKLER", "SWEATBOX", KV_METAL, KL_METAL, LK_PIPE, SWEAT_, -255, { 10, 1500, 90, 0, 10, 40, 60, 80 } },
    { "BUZZ", "SINE WALL", KV_BUZZ, KL_METAL, LK_BAR, SINE_, -265, { 12, 271, 90, 1, 150, 3200, 0, 40 } },
    { "CRUSHED", "SINE WALL", KV_BUZZ, KL_METAL, LK_BAR, SINE_, -219, { 7, 171, 45, 14, 200, 2400, 20, 60 } },
    /* air */
    { "WHITE WALL", "SINE WALL", KV_WALL, KL_AIR, LK_BAR, SINE_, -296, { 1183, 47, 213, 64, 370, 91, 26, 41 } },   /* as lf1m left it, 2026-12-23, and as loud as it was there: its level is set by hand (kit_level says -271) */
    { "SPECKS", "PLATTER", KV_WALL, KL_AIR, LK_SPECK, PLAT_, -196, K_SPECKS },
    { "THE AC", "SWEATBOX", KV_WALL, KL_AIR, LK_PIPE, SWEAT_, -133, { 420, 9, 60, 100, 400, 0, 0, 10 } },
    { "BOWED", "UNDERPASS", KV_STRINGS, KL_AIR, LK_STRING, UNDER_, -241, { 24, 6, 620, 14, 700, 1400, 40, 100 } },
    { "REACH", "NOCTURNAL", KV_STRINGS, KL_AIR, LK_RAMP, NOCT_, -222, { 24, 4, 620, 10, 8, 180, 24, 70 } },
    { "GARBAGE BAGS", "SWEATBOX", KV_STRINGS, KL_AIR, LK_STRING, SWEAT_, -181, { 12, 2, 260, 9, 900, 1500, 45, 100 } },
    { "LONG NOTES", "NOCTURNAL", KV_HUM, KL_AIR, LK_STRING, NOCT_, -246, { 19, 0, 0, 3, 16, 500, 2000, 100 } },
    /* no lane's: what a toy asks for by name. In no lane's own row, so what picks from one picks as it did */
    { "TANNOY", "DEPARTURES", KV_THROAT, KL_N, LK_BLOCKS, STATION_, -176, { 12, 420, 1050, 50, 100, 50, 25, 0 } },
    { "PLATFORM HUM", "DEPARTURES", KV_THROAT, KL_N, LK_STRING, STATION_, -250, { 24, 1600, 620, 14, 92, 420, 12, 70 } },
#ifdef K_DRUMS
    /* METAL's drums (studies/drums). As loud as LOCKER is, to an ear. Last, and new ones behind them: kept loops know a cut by its number */
    { "KNOCK", "DRUMS", KV_DRUM, KL_METAL, LK_PIPE, SWEAT_, -221, { 28, 30, 110, 80, 12, 900, 60, 1 } },
    { "LOW TOM", "DRUMS", KV_DRUM, KL_METAL, LK_PIPE, SWEAT_, -160, { 13, 45, 300, 35, 8, 650, 60, 1 } },
    { "OLD SKIN", "DRUMS", KV_DRUM, KL_METAL, LK_PIPE, SWEAT_, -236, { 25, 16, 190, 75, 6, 1200, 30, 1 } },
    { "DULL SNARE", "DRUMS", KV_DRUM, KL_METAL, LK_PIPE, SWEAT_, -168, { 21, 35, 190, 45, 60, 1250, 45, 1 } },
#ifdef K_CLAP                            /* lf1m, 2026-12-31: "a bit meh". Not in any toy until it is better */
    { "DIRTY CLAP", "DRUMS", KV_DRUM, KL_METAL, LK_PIPE, SWEAT_, -180, { 18, 20, 180, 20, 100, 1100, 60, 4 } },
#endif
#endif
};
#define K_CUTS ((int)(sizeof K_CUT / sizeof K_CUT[0]))

static inline int k_cut_first(int lane) { int i; for (i = 0; i < K_CUTS && K_CUT[i].lane != lane; i++) { } return i; }
static inline int k_cut_count(int lane) { int i, n = 0; for (i = 0; i < K_CUTS; i++) n += K_CUT[i].lane == lane; return n; }
#endif
