/* SPDX-License-Identifier: MPL-2.0 */
/* NOCTURNAL ACCUMULATOR's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "TEMPO", "DARK", "ECHO", "SWING" };
const float SK_DEF[] = { 0.8f, 0.2f, 0.5f, 0.0f };

/* what the check has to do before a value can be heard: put its layer there. (Also what the screen says when it isn't) */
#define FREE 0, 0, 0
#define OF(l) 1 + NA_P(l, V_IN), IN_AWAY, IN_HERE
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define QUICK NEEDS(G_PACE, -1, 1)       /* (never silent; at the slowest pace, only slow to be heard) */
#define SHAPES "RISE AND FALL GO ONE WAY, OVER AGAIN"

#define LAYER(L, n, lev, snd) LAYER_IN(L, n, lev, snd, 0, 0, 0)
#define LAYER_IN(L, n, lev, snd, a, b, c) \
    { n ".in", "", "GOES WITH THE TIDE, OR PUT HERE OR SENT AWAY BY YOU", 0, 2, IN_NIGHT, 0, a, b, c }, \
    { n ".level", "%", "HOW LOUD IT IS WHEN IT IS ALL THE WAY HERE", 0, 200, (lev), 0, OF(L) }, \
    { n ".send", "%", "HOW MUCH OF IT GOES INTO THE ECHO", 0, 100, (snd), 0, OF(L) }
/* a layer's movement: which of its values, how far (a part of the dial), over how many 16ths, how */
#define MOVE(L, n, at, dep, ev) \
    { n ".target", "", "WHAT IT PUSHES", 0, NA_TARGETS - 1, (at) - V_LEVEL, 0, NEEDS(NA_P(L, V_SHAPE), -1, SH_FALL) }, \
    { n ".depth", "%", "HOW FAR IT STRAYS. UNDER 0: THE OTHER WAY", -100, 100, (dep), 0, OF(L) }, \
    { n ".every", "", "HOW LONG ONE TURN OF IT TAKES", 1, 1024, (ev), 0, NEEDS(NA_P(L, V_DEPTH), 0, 45) }, \
    { n ".shape", "", SHAPES, 0, NA_SHAPES - 1, SH_WANDER, 0, NEEDS(NA_P(L, V_DEPTH), 0, 45) }
#define BARS(n) (16 * (n))
#define TUNE(L, n, def) { n ".tune", "st", "UP OR DOWN, IN SEMITONES", -24, 24, (def), 0, OF(L) }

const sk_par SK_PAR[SK_DEEP] = {
    { "tempo", "BPM", "HOW FAST IT ALL GOES", 70, 140, 126, 0, FREE },
    { "dark", "%", "HOW FAR THE LID IS DOWN ON ALL OF IT", 0, 100, 20, 0, FREE },
    { "echo", "%", "HOW LOUD THE ECHO IS, AND HOW LONG IT KEEPS COMING BACK", 0, 100, 50, 0, FREE },
    { "swing", "%", "HOW LATE EVERY OTHER 16TH LANDS", 0, 100, 0, 0, FREE },
    { "echo-time", "/32", "HOW FAR APART THE ECHOES ARE, IN 32NDS", 1, 12, 3, 0, FREE },
    { "echo-damp", "Hz", "HOW BRIGHT AN ECHO STAYS AS IT REPEATS", 200, 5000, 1500, 0, FREE },
    { "echo-blur", "%", "EACH REPEAT SMEARS INTO A ROOM", 0, 100, 45, 0, FREE },
    { "duck", "%", "HOW FAR THE KICK PUSHES THE LOW ONES DOWN", 0, 100, 30, 0, OF(L_SUB) },
    { "pace", "BARS", "HOW LONG UNTIL SOMETHING ELSE COMES OR GOES", 1, 64, 8, 0, FREE },
    { "crowd", "", "HOW FULL THE NIGHT GETS BEFORE IT THINS OUT", 1, NL, 9, 0, QUICK },
    { "fade", "BARS", "HOW LONG A LAYER TAKES TO COME OR GO", 1, 32, 6, 0, QUICK },
    { "far", "%", "HOW FAR OFF A LAYER IS WHEN IT STARTS TO COME", 0, 100, 70, 0, QUICK },
    { "night", "", "THE TIDE: WHETHER LAYERS COME AND GO BY THEMSELVES", 0, 1, 1, 0, QUICK },

    LAYER(L_INSECTS, "insects", 100, 40),
    TUNE(L_INSECTS, "insects", 0),
    { "insects.length", "ms", "WHERE EACH CLICK IS CUT OFF. SHORT IS DRIER", 1, 80, 12, 0, OF(L_INSECTS) },
    { "insects.hits", "/8", "HOW MANY OF EVERY EIGHT 16THS CLICK", 1, 8, 5, 0, OF(L_INSECTS) },
    { "insects.fall", "ms", "HOW FAST A CLICK FADES BEFORE IT IS CUT", 5, 600, 125, 1, OF(L_INSECTS) },
    { "insects.dust", "%", "THE DRY GRIT BETWEEN THE CLICKS", 0, 200, 100, 0, OF(L_INSECTS) },
    { "insects.dust-hits", "/16", "HOW MANY OF EVERY SIXTEEN HAVE GRIT", 1, 16, 13, 0, OF(L_INSECTS) },
    { "insects.wide", "%", "HOW FAR APART THEY SIT", 0, 100, 80, 0, OF(L_INSECTS) },
    MOVE(L_INSECTS, "insects", V_LEVEL, 26, BARS(3)),

    LAYER(L_KICK, "kick", 100, 0),
    { "kick.start", "Hz", "WHERE THE KICK FALLS FROM. HIGHER KNOCKS HARDER", 50, 600, 150, 0, OF(L_KICK) },
    { "kick.length", "ms", "HOW LONG THE BODY RINGS", 20, 600, 130, 0, OF(L_KICK) },
    { "kick.every", "", "HOW FAR APART THE KICKS ARE", 1, 8, 4, 0, OF(L_KICK) },
    { "kick.rest", "Hz", "THE LOW NOTE IT LANDS ON", 28, 90, 41, 0, OF(L_KICK) },
    { "kick.drop", "ms", "HOW LONG THE PITCH TAKES TO FALL", 3, 150, 40, 0, OF(L_KICK) },
    { "kick.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 100, 30, 0, OF(L_KICK) },
    { "kick.drive", "x", "HOW HARD IT IS PUSHED. MORE IS ROUGHER", 3, 80, 15, 1, OF(L_KICK) },
    MOVE(L_KICK, "kick", KIK_LEN, 0, BARS(5)),

    LAYER_IN(L_SUB, "sub", 100, 0, 1 + NA_P(L_KICK, KIK_EVERY), -1, 1),   /* (nothing is in its way; DUCK is heard with both of them there) */
    { "sub.cutoff", "Hz", "HOW BRIGHT THE LOW NOTE IS", 40, 3000, 330, 0, OF(L_SUB) },
    { "sub.resonance", "", "THE PEAK AT THE FILTER'S EDGE. MORE SINGS", 5, 120, 11, 1, OF(L_SUB) },
    { "sub.drive", "x", "HOW HARD IT IS PUSHED. MORE GROWLS", 3, 80, 15, 1, OF(L_SUB) },
    TUNE(L_SUB, "sub", 0),
    { "sub.step", "st", "HOW FAR IT STEPS IN THE LAST BAR OF FOUR", -12, 12, 3, 0, OF(L_SUB) },
    { "sub.glide", "ms", "HOW LONG THE STEP TAKES", 1, 1500, 25, 0, NEEDS(NA_P(L_SUB, V_IN), IN_AWAY, IN_HERE) },
    { "sub.pull", "Hz", "A SECOND ONE THIS FAR OFF. SLOW THROBS", 0, 60, 5, 1, OF(L_SUB) },
    MOVE(L_SUB, "sub", SUB_CUT, 24, BARS(7)),

    LAYER(L_HATS, "hats", 100, 8),
    { "hats.tone", "Hz", "THE HISS'S COLOUR", 1000, 12000, 6500, 0, OF(L_HATS) },
    { "hats.length", "ms", "HOW LONG A SHUT HAT IS", 3, 200, 20, 0, OF(L_HATS) },
    { "hats.open", "ms", "HOW LONG THE OPEN ONE IS", 20, 600, 90, 0, OF(L_HATS) },
    { "hats.every", "", "THE HAT OPENS ONCE IN THIS MANY HALF BARS", 1, 8, 1, 0, OF(L_HATS) },
    { "hats.play", "%", "HOW MANY OF THEM PLAY. THE SAME ONES EACH TIME", 0, 100, 100, 0, OF(L_HATS) },
    { "hats.ring", "%", "FROM A HISS TO A WHISTLE", 0, 100, 10, 0, OF(L_HATS) },
    { "hats.wide", "%", "HOW FAR APART THEY SIT", 0, 100, 40, 0, OF(L_HATS) },
    MOVE(L_HATS, "hats", HAT_LEN, 18, BARS(5)),

    LAYER(L_WALL, "wall", 100, 0),
    TUNE(L_WALL, "wall", 0),
    { "wall.length", "ms", "HOW LONG EACH STAB IS", 5, 250, 50, 0, OF(L_WALL) },
    { "wall.drive", "x", "HOW HARD IT IS PUSHED INTO THE WALL", 3, 200, 30, 1, OF(L_WALL) },
    { "wall.hits", "/16", "HOW MANY OF EVERY SIXTEEN ARE HIT", 1, 16, 16, 0, OF(L_WALL) },
    { "wall.metal", "%", "THE METAL TICKING ON TOP", 0, 200, 60, 0, OF(L_WALL) },
    { "wall.metal-tone", "Hz", "THE METAL'S PITCH", 300, 8000, 2400, 0, OF(L_WALL) },
    { "wall.metal-length", "ms", "HOW LONG THE METAL RINGS", 1, 120, 10, 0, OF(L_WALL) },
    MOVE(L_WALL, "wall", WAL_LEN, 16, BARS(3)),

    LAYER(L_REACH, "reach", 100, 30),
    { "reach.cutoff", "Hz", "HOW BRIGHT THE CHORD IS", 80, 6000, 620, 0, OF(L_REACH) },
    { "reach.length", "ms", "HOW FAST EACH PULSE OF IT FADES", 10, 800, 125, 0, OF(L_REACH) },
    { "reach.hits", "/16", "HOW MANY OF EVERY SIXTEEN PULSE", 1, 16, 11, 0, OF(L_REACH) },
    { "reach.gate", "%", "WHERE A PULSE IS CUT, IN PARTS OF A 16TH", 5, 100, 70, 0, OF(L_REACH) },
    { "reach.voices", "", "HOW MANY NOTES: F, C, F, A FLAT, C", 1, 5, 5, 0, OF(L_REACH) },
    TUNE(L_REACH, "reach", 0),
    { "reach.wide", "%", "HOW FAR APART THE NOTES SIT", 0, 100, 70, 0, OF(L_REACH) },
    MOVE(L_REACH, "reach", REA_CUT, 24, BARS(11)),

    LAYER(L_TABLA, "tabla", 100, 18),
    TUNE(L_TABLA, "tabla", 0),
    { "tabla.length", "ms", "HOW LONG THE SKIN RINGS", 8, 500, 67, 0, OF(L_TABLA) },
    { "tabla.hits", "/8", "HOW MANY OF EVERY EIGHT ARE HIT", 1, 8, 5, 0, OF(L_TABLA) },
    { "tabla.bend", "%", "HOW FAR EACH HIT FALLS IN PITCH", 0, 200, 50, 0, OF(L_TABLA) },
    { "tabla.skin", "%", "THE SLAP ON THE FRONT", 0, 200, 70, 0, OF(L_TABLA) },
    { "tabla.notes", "", "HOW MANY PITCHES. THREE AGAINST EIGHT TAKES 24 STEPS", 1, 5, 3, 0, OF(L_TABLA) },
    { "tabla.wide", "%", "HOW FAR APART THEY SIT", 0, 100, 50, 0, OF(L_TABLA) },
    MOVE(L_TABLA, "tabla", TAB_LEN, 14, BARS(7)),

    LAYER(L_DEMBOW, "dembow", 100, 0),
    { "dembow.start", "Hz", "WHERE IT FALLS FROM", 50, 600, 100, 0, OF(L_DEMBOW) },
    { "dembow.length", "ms", "HOW LONG THE BODY RINGS", 20, 600, 110, 0, OF(L_DEMBOW) },
    { "dembow.stretch", "/16", "3 HITS OVER 16 OF THESE. 1: A REAL DEMBOW", 1, 8, 4, 0, OF(L_DEMBOW) },
    { "dembow.rest", "Hz", "THE LOW NOTE IT LANDS ON", 28, 90, 44, 0, OF(L_DEMBOW) },
    { "dembow.drop", "ms", "HOW LONG THE PITCH TAKES TO FALL", 3, 150, 40, 0, OF(L_DEMBOW) },
    { "dembow.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 100, 25, 0, OF(L_DEMBOW) },
    { "dembow.drive", "x", "HOW HARD IT IS PUSHED. MORE IS ROUGHER", 3, 80, 15, 1, OF(L_DEMBOW) },
    MOVE(L_DEMBOW, "dembow", KIK_LEN, 0, BARS(5)),

    LAYER(L_SOUL, "soul", 100, 35),
    { "soul.attack", "ms", "HOW SLOWLY EACH LONG NOTE LEANS IN", 5, 4000, 500, 0, OF(L_SOUL) },
    { "soul.fade", "ms", "HOW LONG IT SPENDS LEAVING", 20, 6000, 2000, 0, OF(L_SOUL) },
    { "soul.every", "BARS", "HOW LONG EACH NOTE STAYS: C, G, C, E FLAT", 1, 8, 1, 0, OF(L_SOUL) },
    TUNE(L_SOUL, "soul", 0),
    { "soul.warm", "%", "FROM A PURE TONE TO A WARM ONE", 0, 100, 15, 0, OF(L_SOUL) },
    { "soul.pull", "Hz", "A SECOND ONE THIS FAR OFF. SLOW THROBS", 0, 60, 3, 1, OF(L_SOUL) },
    { "soul.wide", "%", "THE TWO OF THEM, EACH TO A SIDE", 0, 100, 50, 0, OF(L_SOUL) },
    MOVE(L_SOUL, "soul", SOU_WARM, 20, BARS(13)),

    LAYER(L_MELODY, "melody", 100, 60),
    { "melody.tone", "Hz", "HOW BRIGHT THE NOTES ARE", 150, 6000, 900, 0, OF(L_MELODY) },
    { "melody.length", "ms", "HOW LONG A NOTE RINGS", 20, 2000, 333, 0, OF(L_MELODY) },
    { "melody.hits", "/8", "HOW MANY OF EVERY EIGHT ARE NOTES", 1, 8, 3, 0, OF(L_MELODY) },
    TUNE(L_MELODY, "melody", 0),
    { "melody.soft", "ms", "HOW SOFTLY A NOTE STARTS", 1, 300, 6, 0, OF(L_MELODY) },
    { "melody.notes", "", "HOW MANY PITCHES IT GOES ROUND", 1, 7, 4, 0, OF(L_MELODY) },
    { "melody.every", "BARS", "PLAYS ONE BAR IN THIS MANY. THE ECHO HAS THE REST", 1, 8, 2, 0, OF(L_MELODY) },
    MOVE(L_MELODY, "melody", MEL_TONE, 18, BARS(5)),
};

/* ------------------------------------------------------------------ nights --- */
/* what each has that is not at its default. By Claude, after what lf1m comes back to; unheard */
typedef struct { uint8_t p; int16_t v; } na_set;
static const na_set CONSUMED[] = {       /* slow, deep and nearly empty: a kick you lean on, an echo, long notes */
    { G_TEMPO, 118 }, { G_DARK, 28 }, { NA_P(L_HATS, HAT_TONE), 3500 }, { G_ECHO, 68 }, { G_SWING, 18 }, { G_ETIME, 6 }, { G_EDAMP, 900 }, { G_CROWD, 5 }, { G_PACE, 12 }, { G_FADE, 10 },
    { NA_P(L_KICK, KIK_EVERY), 1 }, { NA_P(L_KICK, KIK_CLICK), 10 }, { NA_P(L_KICK, KIK_START), 105 }, { NA_P(L_KICK, KIK_LEN), 150 },
    { NA_P(L_SUB, SUB_CUT), 160 }, { NA_P(L_SUB, V_LEVEL), 80 }, { NA_P(L_INSECTS, INS_TUNE), -12 }, { NA_P(L_INSECTS, INS_HITS), 3 },
    { NA_P(L_INSECTS, V_SEND), 60 }, { NA_P(L_TABLA, TAB_TUNE), -7 }, { NA_P(L_TABLA, V_SEND), 45 }, { NA_P(L_TABLA, TAB_HITS), 3 },
    { NA_P(L_SOUL, SOU_EVERY), 2 }, { NA_P(L_MELODY, MEL_TUNE), -12 }, { NA_P(L_MELODY, MEL_EVERY), 4 }, { NA_P(L_REACH, REA_CUT), 300 },
};
static const na_set DRONE[] = {          /* 84, woozy: the notes and the sub are most of it, the kick far apart and soft */
    { G_TEMPO, 84 }, { G_DARK, 33 }, { NA_P(L_HATS, HAT_TONE), 3000 }, { NA_P(L_HATS, V_LEVEL), 150 }, { G_ECHO, 72 }, { G_SWING, 45 }, { G_ETIME, 6 }, { G_EDAMP, 700 }, { G_EBLUR, 80 }, { G_CROWD, 6 }, { G_PACE, 8 }, { G_FADE, 8 },
    { NA_P(L_KICK, KIK_EVERY), 2 }, { NA_P(L_KICK, KIK_CLICK), 6 }, { NA_P(L_KICK, KIK_LEN), 200 }, { NA_P(L_SUB, SUB_CUT), 210 },
    { NA_P(L_SUB, SUB_PULL), 8 }, { NA_P(L_SUB, SUB_DRIVE), 32 }, { NA_P(L_SUB, SUB_GLIDE), 300 }, { NA_P(L_SOUL, SOU_ATT), 1200 },
    { NA_P(L_SOUL, SOU_WARM), 45 }, { NA_P(L_SOUL, V_LEVEL), 140 }, { NA_P(L_WALL, WAL_HITS), 5 }, { NA_P(L_WALL, WAL_LEN), 140 },
    { NA_P(L_WALL, WAL_METAL), 20 }, { NA_P(L_HATS, HAT_PLAY), 45 }, { NA_P(L_MELODY, MEL_TUNE), -12 }, { NA_P(L_MELODY, MEL_LEN), 700 },
};
static const na_set CLICKS[] = {         /* small dry sounds, a kick on every beat, hardly any notes */
    { G_TEMPO, 130 }, { G_DARK, 18 }, { G_ECHO, 30 }, { G_EBLUR, 10 }, { G_CROWD, 6 }, { G_PACE, 8 },
    { NA_P(L_KICK, KIK_EVERY), 1 }, { NA_P(L_KICK, KIK_LEN), 80 }, { NA_P(L_KICK, KIK_CLICK), 45 }, { NA_P(L_SUB, SUB_CUT), 120 },
    { NA_P(L_INSECTS, INS_HITS), 7 }, { NA_P(L_INSECTS, INS_LEN), 5 }, { NA_P(L_INSECTS, V_LEVEL), 130 }, { NA_P(L_INSECTS, INS_DHITS), 9 },
    { NA_P(L_TABLA, TAB_LEN), 25 }, { NA_P(L_TABLA, TAB_NOTES), 5 }, { NA_P(L_WALL, WAL_LEN), 18 }, { NA_P(L_WALL, WAL_MTONE), 1300 },
    { NA_P(L_WALL, WAL_MLEN), 35 }, { NA_P(L_REACH, V_LEVEL), 50 }, { NA_P(L_REACH, REA_GATE), 25 }, { NA_P(L_MELODY, MEL_NOTES), 1 },
    { NA_P(L_MELODY, MEL_LEN), 60 }, { NA_P(L_HATS, HAT_LEN), 9 }, { NA_P(L_HATS, HAT_EVERY), 4 },
};
static const na_set PRESSURE[] = {       /* the wall at home: low, driven, close */
    { G_TEMPO, 122 }, { G_DARK, 28 }, { G_ECHO, 40 }, { G_DUCK, 60 }, { G_CROWD, 7 }, { G_EDAMP, 800 },
    { NA_P(L_KICK, KIK_EVERY), 1 }, { NA_P(L_KICK, KIK_DRIVE), 40 }, { NA_P(L_SUB, SUB_DRIVE), 40 }, { NA_P(L_SUB, SUB_RES), 25 },
    { NA_P(L_SUB, SUB_CUT), 200 }, { NA_P(L_WALL, WAL_DRIVE), 90 }, { NA_P(L_WALL, WAL_HITS), 11 }, { NA_P(L_WALL, V_AT), WAL_LEN - V_LEVEL },
    { NA_P(L_WALL, V_DEPTH), 30 }, { NA_P(L_WALL, V_EVERY), BARS(4) }, { NA_P(L_DEMBOW, KIK_EVERY), 1 }, { NA_P(L_DEMBOW, V_LEVEL), 60 },
    { NA_P(L_SOUL, SOU_TUNE), -7 }, { NA_P(L_REACH, REA_TUNE), -12 }, { NA_P(L_REACH, REA_CUT), 380 }, { NA_P(L_MELODY, V_LEVEL), 50 },
};
static const na_set UNDERWATER[] = {     /* everything through the echo, nothing over the surface */
    { G_TEMPO, 112 }, { G_DARK, 38 }, { NA_P(L_HATS, HAT_TONE), 2600 }, { G_ECHO, 82 }, { G_SWING, 25 }, { G_ETIME, 3 }, { G_EDAMP, 1200 }, { G_EBLUR, 100 }, { G_CROWD, 6 }, { G_FADE, 12 }, { G_FAR, 100 },
    { NA_P(L_KICK, KIK_EVERY), 2 }, { NA_P(L_KICK, KIK_CLICK), 4 }, { NA_P(L_INSECTS, INS_TUNE), -5 }, { NA_P(L_INSECTS, V_SEND), 100 }, { NA_P(L_INSECTS, INS_DUST), 20 },
    { NA_P(L_TABLA, V_SEND), 80 }, { NA_P(L_TABLA, TAB_TUNE), 5 }, { NA_P(L_TABLA, TAB_BEND), 120 }, { NA_P(L_TABLA, TAB_SKIN), 15 },
    { NA_P(L_SUB, SUB_CUT), 140 }, { NA_P(L_MELODY, V_SEND), 100 }, { NA_P(L_MELODY, MEL_LEN), 120 }, { NA_P(L_REACH, V_SEND), 70 }, { NA_P(L_HATS, V_LEVEL), 120 },
};
const char *const NA_NIGHT[NA_NIGHTS] = { "ACCUMULATOR", "NEARLY EMPTY", "WOOZY DRONE", "SMALL CLICKS", "PRESSURE", "UNDERWATER" };

int na_night(int n, int p)
{
    static const na_set *const SET[NA_NIGHTS] = { 0, CONSUMED, DRONE, CLICKS, PRESSURE, UNDERWATER };
    static const uint8_t N[NA_NIGHTS] = { 0, sizeof CONSUMED / sizeof(na_set), sizeof DRONE / sizeof(na_set), sizeof CLICKS / sizeof(na_set),
                                          sizeof PRESSURE / sizeof(na_set), sizeof UNDERWATER / sizeof(na_set) };
    int i;
    if (n > 0 && n < NA_NIGHTS)
        for (i = 0; i < N[n]; i++)
            if (SET[n][i].p == p)
                return SET[n][i].v;
    return SK_PAR[p].def;
}

/* ------------------------------------------------------------------- dials --- */
static int kind(int p) { return p < NG ? -1 : (p - NG) % NV; }
int na_is_every(int p) { return kind(p) == V_EVERY; }
int na_target(int l, int i) { return NA_P(l, V_LEVEL + (i < 0 ? 0 : i >= NA_TARGETS ? NA_TARGETS - 1 : i)); }

static float steps_of(float v)           /* a value's place in dial steps: na_step's as one line of five slopes, and back */
{
    return v < 100.0f ? v : v < 300.0f ? 100.0f + (v - 100.0f) * 0.5f : v < 1000.0f ? 200.0f + (v - 300.0f) * 0.2f
         : v < 3000.0f ? 340.0f + (v - 1000.0f) * 0.05f : 440.0f + (v - 3000.0f) * 0.02f;
}
static float of_steps(float s)
{
    return s < 100.0f ? s : s < 200.0f ? 100.0f + (s - 100.0f) * 2.0f : s < 340.0f ? 300.0f + (s - 200.0f) * 5.0f
         : s < 440.0f ? 1000.0f + (s - 340.0f) * 20.0f : 3000.0f + (s - 440.0f) * 50.0f;
}

float na_place(int p, float v)
{
    float lo = steps_of((float)SK_PAR[p].lo), hi = steps_of((float)SK_PAR[p].hi);
    return p_clamp((steps_of(v) - lo) / (hi - lo), 0.0f, 1.0f);
}

float na_moved(int p, float v, float by)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi;
    v = p_clamp(of_steps(steps_of(v) + by * (steps_of(hi) - steps_of(lo))), lo, hi);
    return hi - lo <= 24.0f ? (float)((int)(v - lo + 0.5f)) + lo : v;   /* what is counted moves in whole ones */
}

static uint32_t hash(uint32_t a, uint32_t b)
{
    uint32_t z = (a + 1u) * 2654435761u ^ (b + 1u) * 0x9E3779B1u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u;
    return z ^ z >> 15;
}
static float hash1(uint32_t a, uint32_t b) { return (float)(hash(a, b) >> 8) * (1.0f / 8388608.0f) - 1.0f; }   /* -1 .. 1 */

float na_shape(int shape, uint32_t s16, uint32_t every, float part, uint32_t who)
{
    float x = ((float)(s16 % every) + part) / (float)every, a, b;
    switch (shape) {
    case SH_SINE: return p_sin((uint32_t)(int32_t)((x - 0.5f) * 4294967040.0f) + 0x80000000u);
    case SH_TRI: return x < 0.25f ? 4.0f * x : x < 0.75f ? 2.0f - 4.0f * x : 4.0f * x - 4.0f;
    case SH_RAMP: return x < 0.5f ? 2.0f * x : 2.0f * x - 2.0f;
    case SH_STEP: return x < 0.5f ? 1.0f : -1.0f;
    case SH_RISE: return x;
    case SH_FALL: return 1.0f - x;
    case SH_RAND: return hash1(s16 / every, who);
    default: break;
    }
    a = s16 < every ? 0.0f : hash1(s16 / every, who);   /* WANDER: from where the dial stands to one random place after another, no corners */
    b = hash1(s16 / every + 1u, who);
    return a + (b - a) * x * x * (3.0f - 2.0f * x);
}

int na_step(int p, int v, int e)
{
    static const int16_t EVERY[] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 80, 96, 112, 128, 176, 208, 256, 384, 512, 768, 1024 };
    const sk_par *q = &SK_PAR[p];
    int d = e < 0 ? -1 : 1, i, n = (int)(sizeof EVERY / sizeof EVERY[0]);
    for (; e; e -= d) {
        int a = d > 0 ? v : v - 1, s = a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        if (na_is_every(p)) {
            for (i = d > 0 ? 0 : n - 1; i >= 0 && i < n && (d > 0 ? EVERY[i] <= v : EVERY[i] >= v); i += d)
                ;
            if (i < 0 || i >= n)
                break;
            v = EVERY[i];
            continue;
        }
        v = s == 1 ? v + d : d > 0 ? (v / s + 1) * s : (v - 1) / s * s;
        if (v <= q->lo || v >= q->hi)
            break;
    }
    return v < q->lo ? q->lo : v > q->hi ? q->hi : v;
}

/* ---------------------------------------------------------------- patterns --- */
/* k of n, spread out. The script's own lists where it has one (they are not quite what the rule gives) */
static int spread(uint32_t i, uint32_t k, uint32_t n)
{
    i %= n;
    if (n == 8u && k == 5u)
        return (int)(0xD5u >> i & 1u);   /* 1 0 1 0 1 0 1 1 */
    if (n == 16u && k == 13u)
        return (int)(0xEEF7u >> i & 1u); /* 1 1 1 0 1 1 1 1 0 1 1 1 0 1 1 1 */
    if (n == 16u && k == 11u)
        return (int)(0xDDBBu >> i & 1u); /* 1 1 0 1 1 1 0 1 1 0 1 1 1 0 1 1 */
    return i * k % n < k;
}

static uint32_t whole(float v) { return v > 1.0f ? (uint32_t)(v + 0.5f) : 1u; }

int na_on(const float *val, int l, uint32_t s)
{
    const float *v = val + NA_P(l, 0);
    uint32_t n;
    switch (l) {
    case L_INSECTS: return spread(s, whole(v[INS_HITS]), 8u);
    case L_KICK: return s % (4u * whole(v[KIK_EVERY])) == 0;
    case L_SUB: return s % 16u ? 0 : s / 16u % 4u == 3u ? 2 : 1;
    case L_HATS:
        if (!(s & 1u) || (float)(hash(s % 64u, 77u) % 100u) >= v[HAT_PLAY])
            return 0;
        return (s & 7u) == 7u && s / 8u % whole(v[HAT_EVERY]) == 0 ? 2 : 1;
    case L_WALL: return spread(s, whole(v[WAL_HITS]), 16u);
    case L_REACH: return spread(s, whole(v[REA_HITS]), 16u);
    case L_TABLA: return spread(s, whole(v[TAB_HITS]), 8u);
    case L_DEMBOW:                       /* three over sixteen: 0, 4 and 10, each step STRETCH 16ths long */
        n = whole(v[KIK_EVERY]);
        if (s % n)
            return 0;
        s = s / n % 16u;
        return s == 0 || s == 4u || s == 10u;
    case L_SOUL: return s % (16u * whole(v[SOU_EVERY])) == 0;
    default: return s / 16u % whole(v[MEL_EVERY]) == 0 && spread(s, whole(v[MEL_HITS]), 8u);
    }
}

int na_cells(const float *val, int l, int *unit)
{
    *unit = l == L_KICK || l == L_SUB || l == L_SOUL ? 4 : l == L_DEMBOW ? (int)whole(val[NA_P(l, KIK_EVERY)]) : 1;
    return l == L_TABLA ? 24 : 16;
}

/* --------------------------------------------------------------- the values --- */
#define F1 43.65f
#define X(l, v) c->val[NA_P(l, v)]
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static uint32_t samples(float ms) { return (uint32_t)(0.001f * P_SR * ms + 0.5f); }

/* the coefficients of what is not read when a layer is struck */
static void put(sk_core *c, int p, float v)
{
    static const float REACH[5] = { 87.3f, 130.8f, 174.6f, 207.7f, 261.6f };
    int k = kind(p), l, i;
    c->val[p] = v;
    if (k < 0) {
        if (p == G_TEMPO) {
            c->beat_s = 60.0f / v;
            c->inc = p_inc(P_TURN * 8.0f / (c->beat_s * P_SR));
        }
        if (p == G_TEMPO || p == G_ETIME)
            c->etime_t = p_clamp(c->val[G_ETIME] * 0.125f * c->beat_s * 0.25f * P_SR, 16.0f, (float)NA_LINE - 8.0f);
        if (p == G_ECHO)
            c->fb_t = 0.0093f * v, c->ret_t = 0.032f * v - 0.00012f * v * v;
        if (p == G_SWING)
            c->swing = (uint32_t)(0.0066f * v * 4294967040.0f);
        if (p == G_EDAMP)
            c->damp = p_op_coef(4.0f * v);   /* (the echo runs at a quarter of the rate) */
        if (p == G_EBLUR)
            c->blur = 0.0065f * v;
        return;
    }
    l = (p - NG) / NV;
    switch (l) {
    case L_SUB:
        if (k == SUB_CUT || k == SUB_RES)
            p_svf_set(&c->sub_f, X(l, SUB_CUT), 0.1f * X(l, SUB_RES));
        if (k == SUB_GLIDE)
            c->sub_k = 1.0f - p_exp2(-(float)NA_CTRL * 1.4427f * 3.0f / (0.001f * v * P_SR + (float)NA_CTRL));
        break;
    case L_HATS:
        if (k == HAT_TONE || k == HAT_RING) {
            float q = 0.55f * p_exp2(0.055f * X(l, HAT_RING));
            p_svf_set(&c->hat_f, X(l, HAT_TONE), q);
            c->hat_out = 0.36f * c->hat_f.k * (0.6f + 0.55f * p_sqrt(q));
        }
        break;
    case L_WALL:
        if (k == WAL_TUNE)
            c->wal_inc = p_hz(F1 * semis(v));
        if (k == WAL_DRIVE)
            c->wal_dr = 0.1f * v;
        if (k == WAL_MTONE)
            c->met_inc = p_hz(v);
        break;
    case L_REACH:
        if (k == REA_CUT)
            p_svf_set(&c->rea_f, v, 0.75f);
        if (k == REA_TUNE)
            for (i = 0; i < 5; i++)
                c->rea_inc[i] = p_hz(REACH[i] * semis(v));
        break;
    case L_MELODY:
        if (k == MEL_TONE)
            c->mel_k = p_op_coef(v);
        break;
    default: break;
    }
}

void sk_deep(sk_core *c, int p, int v)
{
    int k, l;
    if (p < 0 || p >= SK_DEEP)
        return;
    c->base[p] = p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi);
    k = kind(p);
    if (k < 0 || c->mv_on[(p - NG) / NV] != p)
        put(c, p, c->base[p]);
    if (k != V_IN)
        return;
    l = (p - NG) / NV;                   /* a hand: at once, part of the way, and all of it within a bar */
    if (v == IN_HERE || v == IN_AWAY) {
        float to = v == IN_HERE ? 1.0f : 0.0f;
        if (to != c->here_to[l])
            c->since[l] = c->bar;
        c->here_to[l] = to;
        c->here_d[l] = (float)NA_CTRL / (4.0f * c->beat_s * P_SR);
        if (to > 0.0f && c->here[l] < 0.4f)
            c->here[l] = 0.4f;
    }
}

void sk_set(sk_core *c, int k, float v)
{
    if (k >= 0 && k < SK_NK)
        put(c, k, c->base[k] = mix((float)SK_PAR[k].lo, (float)SK_PAR[k].hi, p_clamp(v, 0.0f, 1.0f)));
}

void na_solo(sk_core *c, int layer) { c->solo = (uint8_t)layer; }
void na_hold(sk_core *c, int mask) { c->hold = (uint8_t)mask; }

/* ---------------------------------------------------------------- the night --- */
static int with_night(const sk_core *c, int l) { return (int)X(l, V_IN) == IN_NIGHT; }

static void send_to(sk_core *c, int l, int in)
{
    if (l < 0 || (c->here_to[l] > 0.5f) == in)
        return;
    c->here_to[l] = in ? 1.0f : 0.0f;
    c->here_d[l] = (float)NA_CTRL / (4.0f * c->beat_s * P_SR * (float)whole(c->val[G_FADE]));
    c->since[l] = c->bar;
}

static int count(const sk_core *c)
{
    int l, n = 0;
    for (l = 0; l < NL; l++)
        n += c->here_to[l] > 0.5f;
    return n;
}

static int is_low(int l) { return l == L_KICK || l == L_SUB || l == L_SOUL || l == L_DEMBOW; }

/* one of those here (or away), the longer the likelier; -1: none the night may touch */
static int pick(sk_core *c, int here)
{
    int l, best = -1, lows = 0, n = count(c);
    float top = -1.0f;
    for (l = 0; l < NL; l++)
        lows += is_low(l) && c->here_to[l] > 0.5f;
    for (l = 0; l < NL; l++) {
        float w = (float)(c->bar - c->since[l]) + 1.0f, r = p_rndf(&c->rng);   /* (drawn for each: a held one does not shift the rest) */
        if ((c->here_to[l] > 0.5f) != here || !with_night(c, l))
            continue;
        if (here && (l == L_KICK || l == c->anchor || (is_low(l) && lows < 2)))
            continue;                    /* the kick, once it has come, is only a hand's to send away; without it, something low is left */
        if (!here && l == L_WALL && n < 4)
            continue;                    /* the wall needs something to lean on */
        w *= 0.35f + r;
        if (w > top) {
            top = w;
            best = l;
        }
    }
    return best;
}

/* the script's order: the insects are there already */
static const int8_t FIRST[] = { L_KICK, L_HATS, L_WALL, L_TABLA, L_REACH, L_SOUL, L_DEMBOW, L_MELODY };
#define NFIRST ((int)sizeof FIRST)

static void plan(sk_core *c)
{
    static const int8_t STAY[4] = { L_SUB, L_INSECTS, L_SUB, L_SOUL };
    int n = count(c), most = (int)whole(c->val[G_CROWD]), i;
    c->next_in = 1;
    c->next_l = -1;
    c->next_bar = c->bar + (c->stage ? whole(c->val[G_PACE]) : whole(0.5f * c->val[G_PACE]));
    if (n > most)                        /* a hand, or CROWD turned down */
        c->ebb = 1;
    if (!c->ebb && n >= most) {          /* full: it thins out, down to a low mark, with one that stays */
        c->ebb = 1;
        c->anchor = STAY[p_rnd(&c->rng) & 3u];
        c->low = (uint8_t)(2 + most / 4 + (int)(p_rnd(&c->rng) % 2u));
    }
    if (c->ebb && n <= (c->low < most ? c->low : most - 1))
        c->ebb = 0;
    if (c->ebb && (c->next_l = (int8_t)pick(c, 1)) >= 0) {
        c->next_in = 0;
        return;
    }
    if (n >= most)
        return;
    while (c->stage < NFIRST) {
        i = FIRST[c->stage];
        if (c->here_to[i] < 0.5f && with_night(c, i)) {
            c->next_l = (int8_t)i;
            return;
        }
        c->stage++;
    }
    c->next_l = (int8_t)pick(c, 0);
}

static void night(sk_core *c)            /* each bar's start */
{
    int l = c->next_l, w = L_WALL;
    if (c->val[G_NIGHT] < 0.5f) {
        c->next_bar = c->bar + 1u;       /* still; it takes up again a bar after it may */
        return;
    }
    if ((int32_t)(c->bar - c->next_bar) < 0) {
        if (c->next_bar - c->bar > whole(c->val[G_PACE]))   /* PACE turned down: sooner, not after the old wait */
            c->next_bar = c->bar + whole(c->val[G_PACE]);
        return;
    }
    if (with_night(c, w) && c->here_to[w] > 0.5f && c->since[w] != c->bar)
        send_to(c, w, 0);                /* the only one that never stays: what it was holding up is there when it has gone */
    if (l < 0 || !with_night(c, l) || (c->here_to[l] > 0.5f) == c->next_in) {   /* a hand was there first */
        plan(c);
        l = c->next_l;
    }
    if (l >= 0) {
        send_to(c, l, c->next_in);
        if (c->stage == 0 && l == L_KICK && with_night(c, L_SUB))
            send_to(c, L_SUB, 1);        /* the body comes together */
        if (c->stage < NFIRST && l == FIRST[c->stage])
            c->stage++;
    }
    plan(c);
}

/* --------------------------------------------------------------- the strikes --- */
static float side(uint32_t s, uint32_t who, float wide) { return 0.01f * wide * hash1(s % 32u, who); }

static void mark(sk_core *c, int l, int note, float pan)
{
    c->hits[l]++;
    c->note[l] = (int8_t)note;
    c->pan[l] = pan;
}

static void hit_kick(sk_core *c, na_kick *k, int l, float vel)
{
    const float *v = c->val + NA_P(l, 0);
    float d = 0.1f * v[KIK_DRIVE];
    k->tail = k->last;                   /* what is cut off fades instead, in 2 ms */
    k->ph = 0;
    k->n = 1;
    k->amp = 0.85f * vel;
    k->e = 1.0f;
    k->d = p_fall(0.001f * v[KIK_LEN]);
    k->rest = v[KIK_REST];
    k->f = v[KIK_START] - k->rest;
    k->fd = p_fall(0.001f * v[KIK_DROP]);
    k->click = 0.016f * v[KIK_CLICK] * vel;
    k->drive = d;
    k->out = 0.86f / p_soft(0.85f * d);
}

static float run_kick(sk_core *c, na_kick *k)
{
    float y;
    if (!k->n)
        return 0.0f;
    k->n++;
    k->ph += p_hz(k->rest + k->f);
    k->f *= k->fd;
    y = p_sin(k->ph) * k->amp * k->e + k->click * p_noise(&c->nz);
    k->e *= k->d;
    k->click *= 0.99546f;                /* 5 ms */
    if (k->n < 24u)
        y *= (float)k->n * (1.0f / 24.0f);
    y = k->out * p_soft(k->drive * y) + k->tail;
    k->tail *= 0.955f;
    if (k->e < 1e-5f && k->tail < 1e-5f && k->tail > -1e-5f)
        k->n = 0;
    return k->last = y;
}

/* a voice afresh, field by field (a struct set whole can become memset, and the FM-1 has none) */
static na_ping *ping(na_ping *g, float hz, float d, float pan)
{
    g->ph = g->ph2 = g->len = 0;
    g->n = 1;
    g->hz = hz;
    g->amp = 1.0f;
    g->d = d;
    g->pan = pan;
    g->bend = g->bd = g->noise = g->nd = g->at = g->ak = 0.0f;
    return g;
}

static void strike(sk_core *c, uint32_t s)
{
    static const float CLICK[4] = { 1047.0f, 1245.0f, 1568.0f, 2093.0f }, TABLA[5] = { 180.0f, 240.0f, 320.0f, 213.0f, 285.0f };
    static const float SOUL[4] = { 65.4f, 98.0f, 130.8f, 155.6f };
    static const float MEL[7] = { 261.6f, 311.1f, 392.0f, 523.3f, 466.2f, 233.1f, 349.2f };
    na_ping *g;
    uint32_t i;
    int l, on, was;
    c->s16 = s;
    if (s % 16u == 0) {
        c->bar = s / 16u;
        night(c);
    }
    for (l = 0; l < NL; l++) {           /* what is read when it is struck */
        const float *v = c->val + NA_P(l, 0);
        if (l == L_INSECTS && spread(s, whole(v[INS_DHITS]), 16u)) {
            c->dust = 0.01f * v[INS_DUST];
            c->dust_d = p_fall(0.0083f);
            c->dust_pan = side(s, 3u, v[INS_WIDE]);
        }
        on = na_on(c->val, l, s);
        if (l == L_SUB && s % 16u == 0) {
            c->sub_to = F1 * semis(v[SUB_TUNE] + (on == 2 ? v[SUB_STEP] : 0.0f));
            if (c->here[l] <= 0.0f)
                c->sub_hz = c->sub_to;
        }
        if (!on)
            continue;
        switch (l) {
        case L_INSECTS:
            i = s & 3u;
            g = ping(&c->ins, CLICK[i] * semis(v[INS_TUNE]), p_fall(0.0001f * v[INS_FALL]), side(s, 1u, v[INS_WIDE]));
            g->len = samples(v[INS_LEN]);
            mark(c, l, (int)i, g->pan);
            break;
        case L_KICK:
            hit_kick(c, &c->kik, l, 1.0f);
            c->duck = 1.0f;
            mark(c, l, 0, 0.0f);
            break;
        case L_DEMBOW:                   /* where the kick lands too, it steps back: two of them would be twice as loud */
            was = na_on(c->val, L_KICK, s);
            hit_kick(c, &c->dem, l, was ? mix(0.9f, 0.4f, c->here[L_KICK]) : 0.9f);
            mark(c, l, 0, 0.0f);
            break;
        case L_SUB:
            mark(c, l, on - 1, 0.0f);
            break;
        case L_HATS:
            c->hat = on == 2 ? 0.8f : (s & 7u) == 5u ? 1.0f : (s & 7u) == 1u ? 0.8f : 0.6f;
            c->hat_d = p_fall(0.001f * v[on == 2 ? HAT_OPEN : HAT_LEN]);
            c->hat_pan = side(s, 2u, v[HAT_WIDE]);
            mark(c, l, on - 1, c->hat_pan);
            break;
        case L_WALL:
            c->wal_ph = 0;
            c->wal = 1.0f;
            c->wal_d = p_fall(0.001f * v[WAL_LEN]);
            mark(c, l, 0, 0.0f);
            break;
        case L_REACH:
            c->rea = 1.0f;
            c->rea_d = p_fall(0.001f * v[REA_LEN]);
            c->rea_n = (uint32_t)(0.01f * v[REA_GATE] * 0.25f * c->beat_s * P_SR);
            mark(c, l, 0, 0.0f);
            break;
        case L_TABLA:
            i = s % whole(v[TAB_NOTES]);
            g = ping(&c->tab[c->tab_i++ % 3u], TABLA[i % 5u] * semis(v[TAB_TUNE]), p_fall(0.001f * v[TAB_LEN]), side(i, 5u, v[TAB_WIDE]));
            g->bend = 0.01f * v[TAB_BEND];
            g->bd = p_fall(0.0333f);
            g->noise = 0.005f * v[TAB_SKIN];
            g->nd = p_fall(0.0125f);
            mark(c, l, (int)i, g->pan);
            break;
        case L_SOUL:
            i = s / (16u * whole(v[SOU_EVERY])) % 4u;
            g = ping(&c->sol[c->sol_i++ % 2u], SOUL[i] * semis(v[SOU_TUNE]), 1.0f / (0.001f * v[SOU_FADE] * P_SR + 1.0f), 0.0f);
            g->len = (uint32_t)(4.0f * (float)whole(v[SOU_EVERY]) * c->beat_s * P_SR);
            g->ak = 1.0f / (0.001f * v[SOU_ATT] * P_SR + 1.0f);
            mark(c, l, (int)i, 0.0f);
            break;
        default:                         /* the melody */
            i = s % whole(v[MEL_NOTES]);
            g = ping(&c->mel[c->mel_i++ % 3u], MEL[i % 7u] * semis(v[MEL_TUNE]), p_fall(0.001f * v[MEL_LEN]), 0.6f * na_shape(SH_WANDER, s, 176u, 0.0f, 9u));
            g->ph = 1u << 30;            /* from the middle of its rise: no step at the start */
            g->ak = 1.0f / (0.001f * v[MEL_SOFT] * P_SR);
            mark(c, l, (int)i, g->pan);
            break;
        }
    }
}

static void metal(sk_core *c)            /* the wall's ticking, on the 32nds */
{
    c->met_ph = 0;
    c->met = 0.01f * X(L_WALL, WAL_METAL);
    c->met_d = p_fall(0.001f * X(L_WALL, WAL_MLEN));
}

/* ------------------------------------------------------------------- slowly --- */
static void tick(sk_core *c)
{
    int l;
    float part = ((float)c->ph * (1.0f / 4294967296.0f) + (float)(c->n32 & 1u)) * 0.5f, far = 0.01f * c->val[G_FAR];
    for (l = 0; l < NL; l++) {
        float dep = X(l, V_DEPTH), h, to, x;
        int p = dep != 0.0f ? na_target(l, (int)X(l, V_AT)) : 0, was = c->mv_on[l];
        if (p != was) {
            c->mv_on[l] = (uint8_t)p;
            c->mv[l] = 0.0f;
            if (was)
                put(c, was, c->base[was]);
        }
        if (p) {
            to = 0.01f * dep * na_shape((int)X(l, V_SHAPE), c->n32 >> 1, whole(X(l, V_EVERY)), part, (uint32_t)l);
            c->mv[l] += (to - c->mv[l]) * 0.3f;   /* 4 ms: a step does not click */
            x = na_moved(p, c->base[p], c->mv[l]);
            if (x != c->val[p])
                put(c, p, x);
        }
        h = c->here[l];
        if (h < c->here_to[l])
            h = h + c->here_d[l] < 1.0f ? h + c->here_d[l] : 1.0f;
        else if (h > c->here_to[l])
            h = h > c->here_d[l] ? h - c->here_d[l] : 0.0f;
        c->here[l] = h;
        c->gain_t[l] = h * h * 0.01f * X(l, V_LEVEL) * (c->solo && c->solo != l + 1 ? 0.0f : 1.0f);
        c->far_k[l] = h >= 1.0f || far <= 0.0f ? 1.0f : p_op_coef(18000.0f * p_exp2(-7.5f * far * (1.0f - h)));
        c->send[l] = 0.01f * X(l, V_SEND) * (1.0f + 1.5f * far * (1.0f - h));
    }
    c->sub_hz += (c->sub_to - c->sub_hz) * c->sub_k;
    for (l = 0; l < 5; l++)
        c->rea_v[l] = p_clamp(c->rea_v[l] + ((float)l < X(L_REACH, REA_VOICES) - 0.5f ? 0.06f : -0.06f), 0.0f, 1.0f);
    {
        float want = c->hold & NA_DROWN ? 190.0f : 16000.0f * p_exp2(-0.06f * c->val[G_DARK]), thin = c->hold & NA_THIN ? 700.0f : 12.0f;
        if (!c->lid) {
            c->lid = want;
            c->thin = thin;
        }
        c->lid *= p_exp2(0.06f * p_clamp(8.0f * (want / c->lid - 1.0f), -1.0f, 1.0f));   /* the keys go down in half a second, and let go as fast */
        c->thin *= p_exp2(0.06f * p_clamp(8.0f * (thin / c->thin - 1.0f), -1.0f, 1.0f));
        p_svf_set(&c->lid_k, c->lid, 0.75f);
        p_svf_set(&c->thin_k, c->thin, 0.71f);
        c->smear += ((c->hold & NA_SMEAR ? 1.0f : 0.0f) - c->smear) * 0.03f;
    }
}

/* --------------------------------------------------------------------- echo --- */
static float allpass(float *b, uint32_t w, uint32_t n, float g, float x)
{
    float d = b[(w - n) & (NA_APN - 1u)], y = d - g * x;
    b[w & (NA_APN - 1u)] = p_tidy(x + g * y);
    return y;
}

static void echo(sk_core *c)             /* one of its samples, for four of ours */
{
    static const uint16_t LEN[2][NA_AP] = { { 113, 337 }, { 131, 293 } };
    float t, f, y[2], fb = mix(c->fb, 1.02f, c->smear);
    uint32_t i, a, r;
    int k;
    c->etime += (c->etime_t - c->etime) * 0.0006f;   /* like tape: it slides to a new time */
    t = c->etime;
    i = (uint32_t)t;
    f = t - (float)i;
    for (k = 0; k < 2; k++) {
        r = c->ew + NA_LINE - i;
        r = r >= NA_LINE ? r - NA_LINE : r;
        a = r ? r - 1u : NA_LINE - 1u;
        t = c->line[k][r] + (c->line[k][a] - c->line[k][r]) * f;
        t = p_op_lp(&c->e_lp[k], c->damp, t);
        t = p_op_hp(&c->e_hp[k], 0.055f, t);
        for (a = 0; a < NA_AP; a++)
            t = allpass(c->ap[k][a], c->aw[a], LEN[k][a], c->blur, t);
        y[k] = t;
    }
    for (a = 0; a < NA_AP; a++)
        c->aw[a]++;
    for (k = 0; k < 2; k++) {            /* a little of each side crosses over */
        c->line[k][c->ew] = p_tidy(p_soft(0.25f * c->ein[k] + fb * (0.8f * y[k] + 0.2f * y[1 - k])));
        c->ein[k] = 0.0f;
        c->estep[k] = (y[k] - c->eout[k]) * 0.25f;
    }
    c->ew = c->ew + 1u < NA_LINE ? c->ew + 1u : 0u;
}

/* -------------------------------------------------------------------- sound --- */
static float saw(uint32_t ph) { return (float)(int32_t)ph * (1.0f / 2147483648.0f); }

typedef struct { float l, r; } two;
static two at(float x, float pan) { two o = { x * (pan > 0.0f ? 1.0f - pan : 1.0f), x * (pan < 0.0f ? 1.0f + pan : 1.0f) }; return o; }

static two run(sk_core *c, int l)        /* one layer's next sample, at the script's own levels */
{
    const float *v = c->val + NA_P(l, 0);
    two o = { 0.0f, 0.0f }, q;
    na_ping *g;
    float x, w;
    int i;
    switch (l) {
    case L_INSECTS:
        g = &c->ins;
        if (g->n) {
            g->ph += p_hz(g->hz);
            x = p_sin(g->ph) * g->amp;
            g->amp *= g->d;
            o = at(0.155f * x, g->pan);
            if (++g->n > g->len)
                g->n = 0;                /* cut, not faded: that edge is half of the click */
        }
        if (c->dust > 1e-5f) {
            w = p_noise(&c->nz);
            x = (w - c->dust_x) * c->dust * 0.13f;   /* (a difference: only the top of the noise) */
            c->dust_x = w;
            c->dust *= c->dust_d;
            q = at(x, c->dust_pan);
            o.l += q.l;
            o.r += q.r;
        }
        return o;
    case L_KICK: return at(run_kick(c, &c->kik), 0.0f);
    case L_DEMBOW: return at(run_kick(c, &c->dem), 0.0f);
    case L_SUB:
        c->sub_ph += p_hz(c->sub_hz);
        c->sub_ph2 += p_hz(c->sub_hz + 0.1f * v[SUB_PULL]);
        x = 0.7f * saw(c->sub_ph) + (v[SUB_PULL] > 0.0f ? 0.4f * saw(c->sub_ph2) : 0.4f * saw(c->sub_ph));
        x = p_svf_run(&c->sub_s, &c->sub_f, x).lp;
        w = 0.1f * v[SUB_DRIVE];
        return at(0.35f * p_soft(w * x), 0.0f);
    case L_HATS:
        x = p_svf_run(&c->hat_s, &c->hat_f, p_noise(&c->nz) * c->hat).bp * c->hat_out;
        c->hat *= c->hat_d;
        return at(0.75f * x, c->hat_pan);
    case L_WALL:
        c->wal_ph += c->wal_inc;
        x = c->wal_ph >> 31 ? -0.4f : 0.4f;
        x = p_soft(c->wal_dr * x * c->wal);
        c->wal_last += (x - c->wal_last) * 0.35f;   /* the edges a little round: 3 kHz */
        c->wal *= c->wal_d;
        c->met_ph += c->met_inc;
        o = at(0.3f * c->wal_last, 0.0f);
        x = 0.08f * p_sin(c->met_ph) * c->met;
        c->met *= c->met_d;
        o.l += x;
        o.r += x;
        return o;
    case L_REACH:
        w = 0.0065f * v[REA_WIDE];
        for (i = 0; i < 5; i++) {
            c->rea_ph[i] += c->rea_inc[i];
            x = saw(c->rea_ph[i]) * c->rea_v[i] * (0.1f - 0.01f * (float)i);
            q = at(x, i == 0 ? 0.0f : i & 1 ? -w : w);
            o.l += q.l;
            o.r += q.r;
        }
        if (c->rea_n)
            c->rea_n--;
        else
            c->rea *= 0.985f;
        c->rea *= c->rea_d;
        c->rea_g += (c->rea - c->rea_g) * 0.02f;   /* 1 ms */
        o.l = p_svf_run(&c->rea_sl, &c->rea_f, o.l * c->rea_g).lp;
        o.r = p_svf_run(&c->rea_sr, &c->rea_f, o.r * c->rea_g).lp;
        return o;
    case L_TABLA:
        for (i = 0; i < 3; i++) {
            g = &c->tab[i];
            if (!g->n)
                continue;
            g->n++;
            g->ph += p_hz(g->hz * (1.0f + g->bend));
            g->bend *= g->bd;
            x = 0.2f * p_sin(g->ph) * g->amp + 0.4f * g->noise * p_noise(&c->nz);
            g->amp *= g->d;
            g->noise *= g->nd;
            q = at(x, g->pan);
            o.l += q.l;
            o.r += q.r;
            if (g->amp < 1e-5f && g->noise < 1e-5f)
                g->n = 0;
        }
        return o;
    case L_SOUL:
        for (i = 0; i < 2; i++) {
            float a, b;
            g = &c->sol[i];
            if (!g->n)
                continue;
            g->ph += p_hz(g->hz);
            g->ph2 += p_hz(g->hz + 0.1f * v[SOU_PULL]);
            a = (float)g->n * g->ak;
            b = (float)(g->len - g->n) * g->d;
            w = 0.2f * (a < 1.0f ? a : 1.0f) * (b < 1.0f ? b : 1.0f);
            a = p_sin(g->ph);
            b = p_sin(g->ph2);
            x = 0.01f * v[SOU_WARM];     /* warm: folded a little, which gives it the odd ones */
            if (x > 0.0f) {
                float dr = 1.0f + 5.0f * x, k = 1.0f / (1.0f + 1.1f * x);
                a = k * 1.05f * p_soft(dr * (a + 0.25f * x));
                b = k * 1.05f * p_soft(dr * (b + 0.25f * x));
            }
            x = 0.005f * v[SOU_WIDE];
            o.l += w * ((0.5f + x) * a + (0.5f - x) * b);
            o.r += w * ((0.5f - x) * a + (0.5f + x) * b);
            if (++g->n >= g->len)
                g->n = 0;
        }
        return o;
    default:
        for (i = 0; i < 3; i++) {
            g = &c->mel[i];
            if (!g->n)
                continue;
            g->n++;
            g->ph += p_hz(g->hz);
            x = saw(g->ph);
            x = (x < 0.0f ? -2.0f * x : 2.0f * x) - 1.0f;
            if (g->at < 1.0f)
                g->at += g->ak;
            else
                g->amp *= g->d;
            q = at(0.1f * x * g->amp * (g->at < 1.0f ? g->at : 1.0f), g->pan);
            o.l += q.l;
            o.r += q.r;
            if (g->amp < 1e-5f)
                g->n = 0;
        }
        o.l = p_op_lp(&c->mel_lp[0][1], c->mel_k, p_op_lp(&c->mel_lp[0][0], c->mel_k, o.l));
        o.r = p_op_lp(&c->mel_lp[1][1], c->mel_k, p_op_lp(&c->mel_lp[1][0], c->mel_k, o.r));
        return o;
    }
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    /* measured against the script's own render, a layer at a time: each within 2 dB of its place under the kick there */
    static const float LEVEL[NL] = { 1.7f, 1.0f, 1.1f, 1.35f, 0.92f, 0.92f, 1.25f, 0.85f, 0.95f, 1.1f };
    uint32_t i, was;
    int l;
    for (i = 0; i < n; i++) {
        float y[2] = { 0.0f, 0.0f }, low;
        was = c->ph;
        c->ph += c->inc;
        if (c->ph < was) {
            c->n32++;
            metal(c);
            if (!(c->n32 & 1u)) {
                if (c->n32 & 2u && c->swing)
                    c->pend = 1;
                else
                    strike(c, c->n32 >> 1);
            }
        }
        if (c->pend && c->ph >= c->swing) {
            c->pend = 0;
            strike(c, c->n32 >> 1);
        }
        if (c->ct == 0)
            tick(c);
        if (++c->ct >= NA_CTRL)
            c->ct = 0;
        c->duck *= c->duck_d;
        low = 1.0f - 0.01f * c->val[G_DUCK] * c->duck * c->gain[L_KICK] / (1.0f + c->gain[L_KICK]) * 2.0f;
        low = low > 0.0f ? low : 0.0f;
        for (l = 0; l < NL; l++) {
            two o;
            float g, e;
            c->gain[l] += (c->gain_t[l] - c->gain[l]) * 0.004f;
            g = c->gain[l] * LEVEL[l];
            if (c->gain[l] < 1e-5f && c->gain_t[l] <= 0.0f) {
                c->out[l] = 0.0f;
                c->env[l] = p_tidy(c->env[l] * 0.9993f);
                continue;                /* away: it costs nothing */
            }
            o = run(c, l);
            if (l == L_SUB || l == L_WALL || l == L_SOUL || l == L_REACH)
                g *= low;
            if (c->far_k[l] < 1.0f) {
                o.l = p_op_lp(&c->far_l[l], c->far_k[l], o.l);
                o.r = p_op_lp(&c->far_r[l], c->far_k[l], o.r);
            }
            o.l *= g;
            o.r *= g;
            y[0] += o.l;
            y[1] += o.r;
            e = c->send[l] + 0.5f * c->smear;
            c->ein[0] += e * o.l;
            c->ein[1] += e * o.r;
            c->out[l] = e = 0.5f * (o.l + o.r);
            e = e < 0.0f ? -e : e;
            c->env[l] = e > c->env[l] ? e : p_tidy(c->env[l] * 0.9993f);
        }
        if (c->eq == 0) {
            c->fb += (c->fb_t - c->fb) * 0.004f;
            c->ret += (c->ret_t - c->ret) * 0.004f;
            echo(c);
        }
        c->eq = (c->eq + 1u) & 3u;
        for (l = 0; l < 2; l++) {
            float x = y[l] + c->ret * (c->eout[l] += c->estep[l]);
            x = p_svf_run(&c->thin_s[l], &c->thin_k, x).hp;
            x = p_svf_run(&c->lid_s[l], &c->lid_k, x).lp;
            lr[2u * i + (uint32_t)l] = 0.98f * p_soft(0.8f * p_dc_run(&c->dc[l], x));
        }
    }
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    uint32_t i;
    sk_zero(c, sizeof *c);
    for (i = 0; i < SK_MEM_FLOATS; i++)
        *(volatile float *)&mem[i] = 0.0f;
    for (k = 0; k < 2; k++) {
        c->line[k] = mem + (uint32_t)k * NA_LINE;
        for (i = 0; i < NA_AP; i++)
            c->ap[k][i] = mem + 2u * NA_LINE + ((uint32_t)k * NA_AP + i) * NA_APN;
    }
    c->nz = seed * 2u + 1u;
    p_rng_seed(&c->rng, seed * 7919u);
    c->beat_s = 60.0f / (float)SK_PAR[G_TEMPO].def;
    for (k = 0; k < SK_DEEP; k++)
        sk_deep(c, k, SK_PAR[k].def);
    c->etime = c->etime_t;
    c->fb = c->fb_t;
    c->ret = c->ret_t;
    c->duck_d = p_fall(0.14f);
    c->sub_hz = c->sub_to = F1;
    c->anchor = L_KICK;
    c->low = 3;
    c->here_to[L_INSECTS] = 1.0f;        /* the insects are there when it starts */
    c->here[L_INSECTS] = 0.55f;
    c->here_d[L_INSECTS] = (float)NA_CTRL / (3.0f * P_SR);
    c->n32 = 0xFFFFFFFFu;                /* the first sample is the first step */
    c->ph = 0xFFFFFFFFu;
    plan(c);
}

int sk_step(const sk_core *c) { return (int)(c->s16 & 15u); }
