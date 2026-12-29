/* SPDX-License-Identifier: MPL-2.0 */
/* The four big dials, which every scene has its own of. lf1m, of four that were the same everywhere: "i was expecting like each scene to be a
 * little different". A dial has a name, two ends and a line; to either side of the middle it pulls at some of the AIMS, which are what the
 * core knows how to do to six sounds at once (hear() in core.c). In the middle the take is as it was written; where a take starts is START. */
#ifndef TN_DIALS_H
#define TN_DIALS_H
#include "core.h"

#define TO(...) { __VA_ARGS__ }
#define ON(a, v) [A_##a] = v
/* name, left, right, what it does; at full left; at full right (hundredths of what that aim can do; KEY: semitones) */
const tn_big TN_BIG[TN_SCENES][4] = {
    {   /* LOW TIDE */
        { "TIDE", "OUT", "OVER US", "THE WATER.  RIGHT: IT CLOSES OVER ALL OF IT", { TO(ON(SINK, -70), ON(DUST, 40)), TO(ON(SINK, 100), ON(HEAVY, 70), ON(DUST, -60)) } },
        { "DRIPS", "ONE", "RAIN", "HOW MUCH FALLS INTO IT", { TO(ON(CROWD, -100), ON(DUST, -30)), TO(ON(CROWD, 85), ON(VOICE, 50)) } },
        { "PULL", "STILL", "UNDERTOW", "RIGHT: EVERY KICK DRAGS THE REST UNDER", { TO(ON(MELT, -80), ON(PUMP, -60)), TO(ON(PUMP, 100), ON(HEAVY, 60), ON(PUSH, 50), ON(SWING, 40)) } },
        { "FOG", "CLEAR", "THICK", "HOW FAR OFF THE SHORE IS", { TO(ON(FAR, -80), ON(AIR, -100)), TO(ON(FAR, 90), ON(AIR, 60), ON(MELT, 50)) } },
    }, { /* SINE WALL */
        { "BARS", "FEW", "ALL", "HOW MANY OF THE SIXTEEN LIGHT UP", { TO(ON(CROWD, -110), ON(DUST, -40)), TO(ON(CROWD, 100), ON(VOICE, 30)) } },
        { "BEND", "STRAIGHT", "BENT", "LEFT: CUT SHORT.  RIGHT: NOTHING STAYS IN TUNE", { TO(ON(MELT, -90), ON(RING, -60)), TO(ON(WARP, 100), ON(ECHO, 50)) } },
        { "EDGE", "ROUND", "RAZOR", "LEFT: SOFT AND LOW.  RIGHT: IT CUTS", { TO(ON(SINK, 80), ON(PUSH, -80)), TO(ON(PUSH, 110), ON(SINK, -40)) } },
        { "GAP", "FULL", "NOTHING", "RIGHT: THE KICK EATS THE WALL", { TO(ON(AIR, 80), ON(PUMP, -100), ON(MELT, 40)), TO(ON(PUMP, 120), ON(AIR, -90), ON(HEAVY, 60)) } },
    }, { /* SWEATBOX */
        { "HEAT", "COLD", "BOILING", "HOW HARD EVERYTHING IS DRIVEN", { TO(ON(PUSH, -90), ON(SINK, 40), ON(HEAVY, -40)), TO(ON(PUSH, 110), ON(HEAVY, 60), ON(WARP, 20)) } },
        { "SWEAT", "DRY", "DRIPPING", "IT RUNS DOWN THE WALLS AND ECHOES", { TO(ON(MELT, -90), ON(FAR, -50), ON(VOICE, -40)), TO(ON(ECHO, 90), ON(VOICE, 60), ON(MELT, 50)) } },
        { "PIPES", "OFF", "BANGING", "SOMEBODY IS HITTING THEM", { TO(ON(METAL, -300), ON(CROWD, -50)), TO(ON(METAL, 70), ON(CROWD, 75), ON(RING, 60)) } },
        { "DOOR", "SHUT", "OPEN", "LEFT: YOU ARE OUT ON THE STREET", { TO(ON(SINK, 110), ON(HEAVY, 50)), TO(ON(SINK, -80), ON(DUST, 50), ON(FAR, -30)) } },
    }, { /* PLATTER */
        { "THUMB", "OFF", "DOWN", "HOW HARD IT LEANS ON THE RECORD", { TO(ON(HEAVY, -70), ON(SINK, -50), ON(KEY, 5)), TO(ON(HEAVY, 100), ON(SINK, 50), ON(PUSH, 50), ON(KEY, -5)) } },
        { "FLUFF", "CLEAN", "FILTHY", "WHAT HAS GATHERED ON THE NEEDLE", { TO(ON(DUST, -200), ON(AIR, -200)), TO(ON(DUST, 60), ON(AIR, 90), ON(CROWD, 50)) } },
        { "WARP", "FLAT", "WARPED", "RIGHT: LEFT ON THE RADIATOR", { TO(ON(MELT, -90), ON(RING, -60)), TO(ON(WARP, 120), ON(MELT, 40)) } },
        { "GROOVE", "LOCKED", "SLIPS", "LEFT: DEAD STRAIGHT.  RIGHT: IT SKIPS", { TO(ON(SWING, -100), ON(CROWD, -70)), TO(ON(SWING, 100), ON(CROWD, 70), ON(ECHO, 40)) } },
    }, { /* BUNKER */
        { "PRESS", "HOLLOW", "CRUSHING", "HOW MUCH CONCRETE IS ON TOP", { TO(ON(HEAVY, -90), ON(PUSH, -60)), TO(ON(HEAVY, 120), ON(PUSH, 90), ON(SINK, 25)) } },
        { "SLABS", "BARE", "STACKED", "HOW MUCH IS PILED IN HERE", { TO(ON(CROWD, -110), ON(METAL, -60)), TO(ON(CROWD, 95), ON(METAL, 50)) } },
        { "HATCH", "SHUT", "OPEN", "THE ONLY LIGHT THERE IS", { TO(ON(SINK, 110)), TO(ON(SINK, -90), ON(DUST, 40)) } },
        { "HALL", "HERE", "THE END", "HOW LONG THE CORRIDOR IS", { TO(ON(FAR, -90), ON(MELT, -70)), TO(ON(FAR, 110), ON(RING, 50), ON(ECHO, 40)) } },
    }, { /* WOE */
        { "LIMP", "MARCHES", "LAME", "WHICH LEG IT FAVORS", { TO(ON(SWING, -100), ON(PUMP, -40), ON(MELT, -40)), TO(ON(SWING, 130), ON(PUMP, 70)) } },
        { "BLOCKS", "TWO", "A PILE", "HOW MANY FELL OFF THE TRUCK", { TO(ON(CROWD, -110), ON(VOICE, -40)), TO(ON(CROWD, 100), ON(VOICE, 40)) } },
        { "RUBBER", "STIFF", "STRETCHY", "HOW FAR IT GIVES", { TO(ON(MELT, -100), ON(PUSH, -40)), TO(ON(WARP, 80), ON(MELT, 60), ON(PUSH, 70)) } },
        { "SULK", "FINE", "NOT FINE", "ASK IT HOW IT IS", { TO(ON(SINK, -80), ON(KEY, 3)), TO(ON(SINK, 90), ON(KEY, -5), ON(HEAVY, 60)) } },
    }, { /* NOCTURNAL */
        { "SWARM", "ONE", "THEM ALL", "HOW MANY OF THEM ARE UP", { TO(ON(CROWD, -110), ON(DUST, -80)), TO(ON(CROWD, 100), ON(DUST, 60), ON(WARP, 20)) } },
        { "DUSK", "STILL RED", "BLACK", "HOW MUCH LIGHT IS LEFT", { TO(ON(SINK, -80), ON(HEAVY, -30)), TO(ON(SINK, 100), ON(HEAVY, 70)) } },
        { "SKIN", "DRY", "WET", "THE DRUM AND WHAT IT IS MADE OF", { TO(ON(RING, -90), ON(MELT, -70)), TO(ON(PUSH, 80), ON(VOICE, 60), ON(ECHO, 70), ON(RING, 40)) } },
        { "AWAY", "PORCH", "FIELD", "HOW FAR OUT YOU ARE STANDING", { TO(ON(FAR, -90), ON(AIR, -60)), TO(ON(FAR, 110), ON(AIR, 40), ON(MELT, 40)) } },
    }, { /* BASEMENT */
        { "STEAM", "COLD", "SCALDING", "RIGHT: YOU CAN'T SEE THE WALLS", { TO(ON(AIR, -200), ON(DUST, -80), ON(MELT, -60)), TO(ON(AIR, 80), ON(MELT, 70), ON(WARP, 40)) } },
        { "LEAK", "SEALED", "POURING", "THE PIPE OVER THE STAIRS", { TO(ON(CROWD, -110), ON(VOICE, -60)), TO(ON(CROWD, 85), ON(VOICE, 50), ON(ECHO, 60)) } },
        { "DROP", "A STEP", "A SHAFT", "HOW FAR DOWN IT GOES", { TO(ON(HEAVY, -70), ON(KEY, 5), ON(RING, -50)), TO(ON(KEY, -7), ON(HEAVY, 90), ON(ECHO, 50), ON(RING, 60)) } },
        { "BURY", "DUG UP", "BURIED", "HOW MUCH EARTH IS OVER IT", { TO(ON(SINK, -90), ON(DUST, 30)), TO(ON(SINK, 120), ON(HEAVY, 50), ON(AIR, -60)) } },
    }, { /* DEPARTURES */
        { "TRAFFIC", "NONE", "RUSH HOUR", "HOW MANY TRAINS ARE RUNNING", { TO(ON(TRAINS, -100), ON(CROWD, -70)), TO(ON(TRAINS, 100), ON(CROWD, 60)) } },
        { "DELAYS", "ON TIME", "ALL LATE", "HOW FAR BEHIND THE KICK THEY COME", { TO(ON(LATE, -100), ON(SWING, -60), ON(ECHO, -40)), TO(ON(LATE, 100), ON(SWING, 30), ON(ECHO, 60)) } },
        { "PLATFORM", "HERE", "THE END", "HOW FAR DOWN THE LINE YOU STAND", { TO(ON(NEAR, 60), ON(FAR, -90)), TO(ON(NEAR, -80), ON(FAR, 80)) } },
        { "TANNOY", "SILENT", "ALL NIGHT", "HOW MUCH THE STATION HAS TO SAY", { TO(ON(VOICE, -250), ON(AIR, -60)), TO(ON(VOICE, 110), ON(ECHO, 50), ON(RING, 60)) } },
    },
};
#undef TO
#undef ON

/* where each take has them when it lands: a scene is not only its sounds but how its room stands that night */
static const uint8_t START[TN_SCENES * TN_TAKES][4] = {
    { 58, 42, 64, 40 }, { 44, 30, 40, 58 }, { 74, 36, 72, 34 }, { 34, 62, 46, 62 },
    { 50, 50, 50, 50 }, { 60, 30, 70, 58 }, { 38, 74, 36, 40 }, { 30, 62, 64, 74 },
    { 62, 48, 50, 46 }, { 74, 60, 58, 34 }, { 46, 66, 64, 42 }, { 66, 34, 40, 66 },
    { 60, 48, 42, 50 }, { 74, 40, 58, 62 }, { 46, 62, 66, 44 }, { 54, 38, 36, 64 },
    { 58, 46, 40, 40 }, { 66, 56, 32, 48 }, { 70, 64, 52, 28 }, { 52, 32, 44, 72 },
    { 60, 48, 56, 48 }, { 68, 68, 62, 44 }, { 54, 32, 66, 64 }, { 76, 46, 40, 60 },
    { 60, 56, 54, 54 }, { 40, 66, 46, 44 }, { 34, 48, 56, 62 }, { 72, 60, 68, 46 },
    { 48, 50, 56, 52 }, { 42, 44, 72, 56 }, { 36, 66, 50, 42 }, { 72, 58, 60, 60 },
    { 50, 46, 44, 50 }, { 56, 64, 52, 44 }, { 46, 48, 46, 66 }, { 42, 54, 66, 46 },
};
#endif
