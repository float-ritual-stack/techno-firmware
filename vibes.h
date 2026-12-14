/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE - the VIBES: places to start from. Each is the defaults with these knobs moved (knob, value in
 * hundredths; 255 ends it). The app's VIBES page loads them, and tools/render.c (vibe=SEC:N) so they can be measured. */
#ifndef TM_VIBES_H
#define TM_VIBES_H
#include "tm_core.h"

#define NVIBE 13
/* what a vibe leaves alone, on the device and in the renderer: the temper is yours, and so is every sound sculpted on
 * SOUND, and the scrunch and GRAVITY (the knobs from TM_P_DEEP on), and the other macros: DEPTH, HEAT and SPIN. A hand
 * on the wash, the grit or the weather keeps it through every place (no vibe below sets one). MATTER's KIND goes with
 * its SOUND four: they mean that kind's own things, so a vibe that set the kind and kept the four turned a STRING's
 * PLUCK into a GHOST's IMPULSE. No vibe sets MATTER's kind. PATIENCE is not kept: it is a vibe's (LOW BLOW sets it, every
 * other vibe puts it back to 0) */
#define VIBE_KEEPS(p) ((p) == TM_P_TEMPER || ((p) >= TM_P_DEEP && (p) != TM_P_PATIENCE) || (p) == TM_P_DEPTH || (p) == TM_P_HEAT \
                       || (p) == TM_P_SPIN || (p) == TM_PV(TM_V_CHORD, TM_VP_KIND))
/* the VIBES page's places: 0 BACK, 1 SAVED, the first twelve vibes, RITUAL and SKELETON, a white key each (sixteen); the vibes
 * past the keys (LOW BLOW) come after them, on the cursor alone. A vibe keeps its place in VIBE[] (the renderer's vibe=) */
#define VIBE_KEYED 12
#define SLOT_RITUAL (VIBE_KEYED + 2)
#define SLOT_BONES (VIBE_KEYED + 3)
#define VIBE_SLOT(v) ((v) < VIBE_KEYED ? (v) + 2 : (v) + 4)            /* a vibe's place on the page */
#define SLOT_VIBE(k) ((k) < SLOT_RITUAL ? (k) - 2 : (k) - 4)           /* and back (for the places that are vibes) */
static const char *const VIBE_NAME[NVIBE + 4] = {"BACK", "SAVED", "AS BUILT", "DUB ROOM", "WAREHOUSE", "ACID BATH", "BLEEP SCHOOL",
                                                "DEEP END", "STATIC", "INSECTS", "WOBBLE", "THE WALL", "INDIA", "PYTHON", "RITUAL", "SKELETON",
                                                "LOW BLOW"};
/* RITUAL walks these, in this order, and round again (Evan's five phases: insects at dusk, the wobble, the wall, the light
 * of India, the dembow comedown) */
#define NRITUAL 5
static const uint8_t RITUAL[NRITUAL] = {7, 8, 9, 10, 11};
static const uint8_t VIBE[NVIBE][32][2] = {
    {{255, 0}},
    /* DUB ROOM, 126: an 808, the bass a long pulse on the off-beat, hardly an unz, everything into the echo */
    {{TM_P_TEMPO, 20}, {TM_P_SWING, 35}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_PV(TM_V_KICK, TM_VP_ENV), 65}, {TM_P_BASS, 30},
     {TM_P_ROLL, 80}, {TM_P_PLUCK, 25}, {TM_P_UNZ, 30}, {TM_P_RUMBLE, 30}, {TM_P_CLAP, 0}, {TM_P_ECHO + TM_V_CHORD, 80},
     {TM_P_ECHO + TM_V_HATS, 55}, {TM_P_DELAY, 70}, {TM_P_RETURN, 70}, {TM_P_REVERB, 65}, {TM_P_STAB, 75}, {TM_P_DENSITY, 40},
     {TM_P_DRIVE, 35}, {TM_PV(TM_V_HATS, TM_VP_LEVEL), 40}, {TM_P_WET, 60}, {TM_P_FXDUCK, 50},
     {255, 0}},
    /* WAREHOUSE, 142: hard and low, the bunker's bassline, the rumble up, every unz, metal hats, the clap */
    {{TM_P_TEMPO, 75}, {TM_P_DRIVE, 80}, {TM_PV(TM_V_KICK, TM_VP_TUNE), 40}, {TM_P_BASS, 50}, {TM_P_ROLL, 85}, {TM_P_PLUCK, 60},
     {TM_PV(TM_V_SUB, TM_VP_KIND), 87}, {TM_P_RUMBLE, 80}, {TM_P_UNZ, 100}, {TM_PV(TM_V_HATS, TM_VP_KIND), 37}, {TM_P_CLAP, 80},
     {TM_P_CAVE + TM_V_KICK, 45}, {TM_P_HITS_HATS, 70}, {TM_P_RAT_HATS, 40}, {TM_P_DOOM, 70}, {TM_P_CLANG, 70},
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
     {TM_PV(TM_V_PAD, TM_VP_KIND), 87}, {TM_P_DENSITY, 25}, {TM_P_DROPS, 70}, {TM_P_REVERB, 80},
     {TM_P_CAVE + TM_V_PAD, 80}, {TM_P_FILTER, 40}, {TM_P_WET, 65}, {TM_P_STAB, 20}, {TM_P_WIND, 70}, {255, 0}},
    /* STATIC, 146: a wall of dusty kicks on every 8th, the bass limping in sevens, dust and ratchets, the world loud */
    {{TM_P_TEMPO, 88}, {TM_PV(TM_V_KICK, TM_VP_KIND), 87}, {TM_P_BEAT, 90}, {TM_P_BASS, 95}, {TM_P_ROLL, 75},
     {TM_P_PLUCK, 45}, {TM_P_UNZ, 45}, {TM_P_SWING, 0}, {TM_PV(TM_V_HATS, TM_VP_KIND), 62}, {TM_P_RAT_HATS, 60}, {TM_P_RAT_STAB, 50},
     {TM_PV(TM_V_PAD, TM_VP_KIND), 62}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 40}, {TM_P_CLANG, 90}, {TM_P_WIND, 85}, {TM_P_SIREN, 80},
     {TM_P_HITS_BLEEP, 75}, {TM_PV(TM_V_BLEEP, TM_VP_KIND), 37}, {TM_P_MUTATE, 85}, {TM_P_WALK, 80},
     {TM_P_AMOUNT, 80}, {TM_P_TIME, 12}, {TM_P_ECHO + TM_V_HATS, 70}, {TM_P_DRIVE, 65}, {255, 0}},
    /* INSECTS, 125: dusk. No kick and no bass: clicks that miss, a figure of chirps thrown about, wind, a long room */
    {{TM_P_TEMPO, 17}, {TM_P_HITS_KICK, 0}, {TM_P_RUMBLE, 0}, {TM_P_ROLL, 0}, {TM_P_UNZ, 0}, {TM_P_CLAP, 0}, {TM_P_STAB, 0},
     {TM_PV(TM_V_HATS, TM_VP_KIND), 87}, {TM_P_HITS_HATS, 80}, {TM_P_RAT_HATS, 60}, {TM_PV(TM_V_HATS, TM_VP_LEVEL), 35},
     {TM_P_ARP, 92}, {TM_P_ARATE, 83}, {TM_P_ARANGE, 90}, {TM_P_ACHANCE, 45}, {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 60},
     {TM_PV(TM_V_BLEEP, TM_VP_TUNE), 85}, {TM_P_ECHO + TM_V_BLEEP, 70}, {TM_P_ECHO + TM_V_TICK, 70}, {TM_P_REVERB, 85},
     {TM_P_WIND, 70}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 45}, {TM_PV(TM_V_SUB, TM_VP_LEVEL), 30}, {TM_P_SYMMETRY, 0}, {255, 0}},
    /* WOBBLE, 125: the bass comes out of the soil. A half-time 808 and the clap, a sub that wobbles wide, drive */
    {{TM_P_TEMPO, 17}, {TM_P_BEAT, 37}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_PV(TM_V_KICK, TM_VP_ENV), 60}, {TM_P_CLAP, 90},
     {TM_PV(TM_V_SUB, TM_VP_KIND), 37}, {TM_PV(TM_V_SUB, TM_VP_LEVEL), 75}, {TM_PV(TM_V_SUB, TM_VP_RATE), 55},
     {TM_PV(TM_V_SUB, TM_VP_DEPTH), 90}, {TM_PV(TM_V_SUB, TM_VP_TONE), 70}, {TM_P_BASS, 30}, {TM_P_ROLL, 70}, {TM_P_PLUCK, 50},
     {TM_P_UNZ, 20}, {TM_P_RUMBLE, 40}, {TM_P_DRIVE, 60}, {TM_P_STAB, 20}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 25}, {TM_P_SWING, 25},
     {255, 0}},
    /* THE WALL, 128: a kick on every 8th and nothing dirty. No unz, no clap, no roll; one low tone that does not move */
    {{TM_P_TEMPO, 27}, {TM_P_BEAT, 90}, {TM_P_DRIVE, 25}, {TM_PV(TM_V_KICK, TM_VP_ENV), 30}, {TM_PV(TM_V_KICK, TM_VP_TONE), 20},
     {TM_P_UNZ, 0}, {TM_P_CLAP, 0}, {TM_P_ROLL, 0}, {TM_P_RUMBLE, 15}, {TM_PV(TM_V_HATS, TM_VP_KIND), 87},
     {TM_PV(TM_V_HATS, TM_VP_LEVEL), 30}, {TM_P_HITS_HATS, 60}, {TM_P_STAB, 0}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 30}, {TM_P_DOOM, 50},
     {TM_P_REVERB, 30}, {TM_P_DELAY, 30}, {TM_P_SWING, 0}, {TM_P_DROPS, 0}, {255, 0}},
    /* INDIA, 132: the crescendo. The figure up and down on 16ths, eleven in sixteen sounding, ticks, the stab, the unz */
    {{TM_P_TEMPO, 40}, {TM_P_ARP, 58}, {TM_P_ARATE, 83}, {TM_P_ARANGE, 85}, {TM_P_ACHANCE, 69}, {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 80},
     {TM_PV(TM_V_BLEEP, TM_VP_TONE), 70}, {TM_P_ECHO + TM_V_BLEEP, 70}, {TM_PV(TM_V_TICK, TM_VP_LEVEL), 75}, {TM_P_ECHO + TM_V_TICK, 60},
     {TM_P_HITS_HATS, 75}, {TM_P_RAT_HATS, 50}, {TM_P_STAB, 70}, {TM_PV(TM_V_CHORD, TM_VP_LEVEL), 65}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 55},
     {TM_P_UNZ, 62}, {TM_P_ROLL, 60}, {TM_P_PLUCK, 65}, {TM_P_DENSITY, 75}, {TM_P_CLANG, 50}, {255, 0}},
    /* PYTHON, 120: the comedown. A dembow of 808s, the tick for a rim, a long sine under it, the figure answering in the echo */
    {{TM_P_TEMPO, 0}, {TM_P_BEAT, 62}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37}, {TM_PV(TM_V_KICK, TM_VP_ENV), 45},
     {TM_PV(TM_V_TICK, TM_VP_LEVEL), 80}, {TM_P_ECHO + TM_V_TICK, 65}, {TM_P_BASS, 30}, {TM_P_ROLL, 45}, {TM_P_PLUCK, 20},
     {TM_PV(TM_V_SUB, TM_VP_LEVEL), 65}, {TM_P_UNZ, 10}, {TM_P_CLAP, 0}, {TM_P_ARP, 75}, {TM_P_ARATE, 50}, {TM_P_ARANGE, 50},
     {TM_P_ACHANCE, 38}, {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 55}, {TM_P_ECHO + TM_V_BLEEP, 80}, {TM_P_DELAY, 75}, {TM_P_RETURN, 65},
     {TM_P_REVERB, 70}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 65}, {TM_P_SWING, 30}, {TM_P_DRIVE, 30}, {TM_P_WET, 60}, {255, 0}},
    /* LOW BLOW, 122 (after Bug vs Hawtin; Evan, 2026-12-14: "the groove IS the interesting thing"): a short kick that falls to
     * 38 Hz, just under the sub on E1 (41 Hz), which ducks under it and swells back slowly (WEIGHT: the sub's ENV 55, TONE
     * and LEVEL against the kick's ENV and LEVEL), a low pulse on each off-beat between the kicks (OFFBEAT), the off-beats
     * open and wide, the tick now and then (into the echo as built). PATIENCE keeps the arranger to that (no peak, no pad, no
     * chord, no bleep) and moves what is there: the pocket (around SWING 5, so it pushes as well as pulls), the kick's and
     * the roll's lengths, the sub's swell, the off-beat's length and accents. DROPS 0: no break. The middle is carved out:
     * no stab, no world, the cavern low. Rows as built are left out; the row is full (31 and the end) */
    {{TM_P_PATIENCE, 80}, {TM_P_TEMPO, 7}, {TM_P_SWING, 5}, {TM_P_AMOUNT, 30}, {TM_P_DROPS, 0}, {TM_P_DRIVE, 40},
     {TM_PV(TM_V_KICK, TM_VP_TUNE), 20}, {TM_PV(TM_V_KICK, TM_VP_ENV), 10}, {TM_PV(TM_V_KICK, TM_VP_LEVEL), 45},
     {TM_PV(TM_V_KICK, TM_VP_TONE), 40}, {TM_PV(TM_V_SUB, TM_VP_TUNE), 30}, {TM_PV(TM_V_SUB, TM_VP_TONE), 30},
     {TM_PV(TM_V_SUB, TM_VP_LEVEL), 70}, {TM_PV(TM_V_SUB, TM_VP_ENV), 55},
     {TM_P_BASS, 30}, {TM_P_ROLL, 50}, {TM_P_PLUCK, 10},
     {TM_P_UNZ, 70}, {TM_P_CLAP, 0}, {TM_P_STAB, 0}, {TM_P_SIREN, 0}, {TM_P_CLANG, 0}, {TM_P_WIND, 0}, {TM_P_DOOM, 0},
     {TM_PV(TM_V_HATS, TM_VP_LEVEL), 68}, {TM_PV(TM_V_TICK, TM_VP_LEVEL), 45},
     {TM_P_REVERB, 25}, {TM_P_WET, 30}, {TM_P_DELAY, 40}, {TM_P_CAVE + TM_V_HATS, 20}, {TM_P_CAVE + TM_V_TICK, 20}, {255, 0}},
};

#endif
