/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "TEMPO", "RUMBLE", "MURK", "KICK-TO-MURK" };
const float SK_DEF[] = { 0.2f, 0.5f, 0.5f, 1.0f };

/* a value that another one silences: which, and what that one is at when it does */
#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define CLK NEEDS(K_CLICK, 0, 60)
#define BED NEEDS(M_BED, 0, 300)
#define KIK NEEDS(GN_LINK, 0, 100)
#define ALN NEEDS(GN_LINK, 100, 0)
#define SHAPES "RISE AND FALL GO ONE WAY, OVER AGAIN"
/* a movement's four values: which of the voice's targets, how far (a part of the dial), over how many 16ths, how */
#define MOVE(n, d, last, every) \
    { n "-target", "", "WHAT IT PUSHES", 0, (last), 0, 0, NEEDS(d, 0, 60) }, \
    { n "-depth", "%", "HOW FAR. UNDER 0: THE OTHER WAY", -100, 100, 0, 0, FREE }, \
    { n "-every", "", "HOW LONG ONE SWING TAKES", 1, 1024, (every), 0, NEEDS(d, 0, 60) }, \
    { n "-shape", "", SHAPES, 0, GN_SHAPES - 1, 0, 0, NEEDS(d, 0, 60) }
const sk_par SK_PAR[SK_DEEP] = {
    { "tempo", "BPM", "HOW FAST IT ALL GOES", 70, 140, 84, 0, FREE },
    { "rumble", "", "HOW MUCH OF THE FLOOR IS DROWNED KICK", 0, 100, 50, 0, FREE },
    { "murk", "", "BURIED AND SHUT, UP TO NEAR AND HALF OPEN", 0, 100, 50, 0, FREE },
    { "kick-to-murk", "", "AT 0 THE MURK SWAYS BY ITSELF. AT 100 EACH KICK OPENS IT UP", 0, 100, 100, 0, FREE },

    { "kick.start", "Hz", "WHERE THE KICK FALLS FROM. HIGHER KNOCKS HARDER", 60, 800, 228, 0, FREE },
    { "kick.rest", "Hz", "THE LOW NOTE THE KICK LANDS ON", 30, 90, 45, 0, FREE },
    { "kick.drop", "ms", "HOW LONG THE PITCH TAKES TO FALL", 5, 150, 35, 0, FREE },
    { "kick.length", "ms", "HOW LONG THE BODY RINGS AFTER THE HIT", 20, 500, 106, 0, FREE },
    { "kick.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 100, 40, 0, FREE },
    { "kick.click-tone", "Hz", "THE CLICK'S COLOUR. LOWER IS A THUD, HIGHER A TICK", 300, 9000, 2200, 0, CLK },
    { "kick.drive", "x", "HOW HARD THE BODY IS PUSHED. MORE IS ROUGHER", 5, 80, 10, 1, FREE },
    { "kick.level", "%", "HOW LOUD THE WHOLE KICK IS", 0, 150, 100, 0, FREE },
    { "kick.attack", "ms", "HOW SOFTLY THE BODY STARTS UNDER THE CLICK", 0, 300, 20, 1, FREE },
    { "kick.hold", "ms", "HOW LONG IT STAYS FULL BEFORE IT FADES", 0, 200, 35, 0, FREE },
    { "kick.click-length", "ms", "HOW LONG THE CLICK LASTS", 2, 400, 20, 1, CLK },
    { "kick.click-late", "ms", "HOW FAR BEHIND THE BODY THE CLICK LANDS", 0, 600, 0, 1, CLK },

    { "rumble.level", "%", "HOW LOUD THE DROWNED KICK COMES BACK", 0, 200, 100, 0, FREE },
    { "rumble.tone", "Hz", "HOW HIGH THE RUMBLE REACHES", 50, 800, 105, 0, FREE },
    { "rumble.drive", "x", "HOW HARD THE ROOM IS PUSHED. MORE IS A WALL", 3, 150, 30, 1, FREE },
    { "rumble.length", "ms", "HOW LONG THE ROOM TAKES TO DIE", 120, 1100, 1100, 0, FREE },
    { "rumble.duck", "%", "HOW FAR EACH KICK PUSHES THE RUMBLE DOWN", 0, 100, 76, 0, NEEDS(R_BACK, -1, 600) },   /* (never silent; quick to come back, it hides under the kick) */
    { "rumble.back", "ms", "HOW LONG RUMBLE AND MURK TAKE TO COME BACK", 20, 700, 200, 0, FREE },
    { "rumble.low-cut", "Hz", "WHAT IS CUT FROM UNDER THE RUMBLE", 20, 100, 34, 0, FREE },
    { "rumble.late", "ms", "HOW LATE THE ROOM IS. A FEW MS CAN DOUBLE THE KICK OR CANCEL IT", 0, 200, 0, 0, FREE },

    { "murk.attack", "ms", "HOW SLOWLY EACH NOTE LEANS IN", 5, 600, 160, 0, FREE },
    { "murk.length", "ms", "HOW LONG EACH NOTE RINGS", 40, 1500, 214, 0, FREE },
    { "murk.pluck", "%", "A WUB ON THE FRONT OF EACH NOTE", 0, 200, 0, 0, FREE },
    { "murk.level", "%", "HOW LOUD THE MURK'S NOTES ARE", 0, 200, 100, 0, FREE },
    { "murk.cutoff", "Hz", "HOW BRIGHT A NOTE IS WHEN THE MURK IS SHUT", 30, 800, 80, 0, FREE },
    { "murk.opens", "Hz", "HOW MUCH BRIGHTER IT GETS WHEN IT OPENS", 0, 3000, 390, 0, FREE },
    { "murk.resonance", "", "THE PEAK AT THE FILTER'S EDGE. MORE SINGS", 5, 120, 18, 1, FREE },
    { "murk.drive", "x", "HOW HARD THE NOTES ARE PUSHED. MORE GROWLS", 3, 120, 14, 1, FREE },
    { "murk.drone", "%", "THE LOW DRONE UNDER THE NOTES", 0, 400, 100, 0, FREE },
    { "murk.drone-cutoff", "Hz", "HOW BRIGHT THE DRONE IS WHEN SHUT", 30, 800, 90, 0, BED },
    { "murk.drone-opens", "Hz", "HOW MUCH BRIGHTER THE DRONE GETS WHEN OPEN", 0, 3000, 520, 0, BED },
    { "murk.duck", "%", "HOW FAR EACH KICK PUSHES THE MURK DOWN", 0, 100, 42, 0, FREE },
    { "murk.lid", "Hz", "THE LID: NOTHING OF THE NOTES GETS OVER THIS", 150, 5000, 560, 0, FREE },
    { "murk.low-cut", "Hz", "WHAT IS CUT FROM UNDER THE NOTES", 20, 400, 105, 0, FREE },
    { "murk.detune", "ct", "TWO SOURCES PULLED APART. MORE IS WOOZIER", 0, 60, 7, 0, FREE },
    { "murk.tune", "st", "THE NOTES AND THE DRONE, UP OR DOWN", -12, 12, 0, 0, FREE },

    { "opening.depth", "%", "HOW FAR EACH KICK OPENS THE MURK", 0, 250, 110, 0, KIK },
    { "opening.rise", "ms", "HOW SLOWLY IT OPENS. SHORT WUBS, LONG SWELLS", 5, 600, 150, 0, KIK },
    { "opening.fall", "%", "HOW LONG IT STAYS OPEN, IN PARTS OF A BEAT", 5, 200, 50, 0, KIK },
    { "opening.sway", "bars", "HOW LONG ITS OWN SLOW SWAY TAKES", 1, 32, 13, 0, ALN },

    { "rumble.roll", "%", "THE KICK AGAIN, LATE, INTO THE ROOM", 0, 90, 0, 0, FREE },
    { "rumble.roll-time", "/16", "HOW MANY 16THS LATE THE ROLL COMES", 1, 16, 3, 0, NEEDS(R_ROLL, 0, 60) },
    { "rumble.sweep", "st", "HOW FAR. UNDER 0: THE OTHER WAY", -36, 36, 0, 0, FREE },
    { "rumble.sweep-every", "", "HOW LONG ONE SWING TAKES", 1, 1024, 8, 0, NEEDS(R_SWEEP, 0, 24) },
    { "rumble.sweep-shape", "", SHAPES, 0, GN_SHAPES - 1, 0, 0, NEEDS(R_SWEEP, 0, 24) },
    { "murk.bend", "st", "HOW FAR. UNDER 0: THE OTHER WAY", -36, 36, 0, 0, FREE },
    { "murk.bend-every", "", "HOW LONG ONE SWING TAKES", 1, 1024, 32, 0, NEEDS(M_BEND, 0, 6) },
    { "murk.bend-shape", "", SHAPES, 0, GN_SHAPES - 1, 0, 0, NEEDS(M_BEND, 0, 6) },

    MOVE("kick.lfo", K_AD, 11, 12), MOVE("kick.lfo-two", K_BD, 11, 20),
    { "rumble.sweep-target", "", "WHAT IT PUSHES", 0, 9, 0, 0, NEEDS(R_SWEEP, 0, 24) },
    MOVE("rumble.lfo-two", R_BD, 9, 16),
    { "murk.bend-target", "", "WHAT IT PUSHES", 0, 18, 0, 0, NEEDS(M_BEND, 0, 6) },
    MOVE("murk.lfo-two", M_BD, 18, 16),
    { "murk.notes", "", "WANDER: ITS OWN LOOSE LINE. DRIVE: STRAIGHT, BETWEEN THE KICKS", 0, GN_LINES - 1, 0, 0, FREE },
};

/* two patches Evan made in Low End Lab on 2026-12-22, matched by measurement: what each has that is not at its default */
static const struct { uint8_t p; int16_t first, sinister; } LAB[] = {
    { GN_TEMPO, 128, 134 }, { GN_RUMBLE, 56, 34 },
    { K_START, 220, 292 }, { K_REST, 49, 46 }, { K_DROP, 36, 33 }, { K_LENGTH, 45, 85 }, { K_CLICK, 80, 70 },
    { K_TONE, 1800, 1800 }, { K_DRIVE, 40, 66 }, { K_LEVEL, 87, 78 }, { K_ATTACK, 5, 5 }, { K_HOLD, 30, 30 }, { K_CLEN, 28, 28 },
    { R_LEVEL, 109, 192 }, { R_TONE, 480, 80 }, { R_DRIVE, 20, 25 }, { R_LENGTH, 314, 1100 }, { R_DUCK, 90, 39 },
    { R_BACK, 80, 200 }, { R_LOW, 30, 30 }, { R_LATE, 3, 2 }, { R_ROLL, 62, 5 }, { R_RTIME, 3, 1 },
    { R_SWEEP, 24, 24 }, { R_EVERY, 8, 1 }, { R_SHAPE, 2, 3 },
    { M_LEVEL, 0, 0 }, { M_BED, 23, 0 }, { M_BOPENS, 0, 520 }, { M_TUNE, 2, 0 }, { M_DUCK, 80, 42 },
    { M_BEND, 6, 0 }, { M_EVERY, 32, 32 }, { M_SHAPE, 2, 0 },
};

/* Low End Lab's bunker rumble, its default patch, matched by measurement on 2026-12-22 (on each 16th of the beat, within
 * 3 dB under 60 Hz and 5 dB up to 600). What drives it is the rumble: as loud between the kicks as the kick is, in tune with it and in step with it. R_LATE
 * keeps it in step: at 12 ms the room is upside down under the kick, and 5 dB of the beat is gone. The two patches above had that */
static const struct { uint8_t p; int16_t v; } BUNKER[] = {
    { GN_TEMPO, 134 }, { GN_RUMBLE, 46 }, { GN_LINK, 0 },
    { K_START, 292 }, { K_REST, 46 }, { K_DROP, 33 }, { K_LENGTH, 84 }, { K_CLICK, 59 }, { K_TONE, 1800 }, { K_DRIVE, 68 }, { K_LEVEL, 56 },
    { K_ATTACK, 5 }, { K_HOLD, 30 }, { K_CLEN, 28 },
    { R_LEVEL, 200 }, { R_TONE, 102 }, { R_DRIVE, 109 }, { R_DUCK, 85 }, { R_BACK, 80 }, { R_LOW, 38 }, { R_LATE, 7 },
    { R_ROLL, 81 }, { R_SWEEP, 6 }, { R_EVERY, 192 },
    { M_NOTES, NT_DRIVE }, { M_TUNE, -12 }, { M_ATTACK, 5 }, { M_LENGTH, 40 }, { M_PLUCK, 174 }, { M_LEVEL, 97 }, { M_CUT, 30 }, { M_OPENS, 0 },
    { M_RES, 7 }, { M_DUCK, 49 }, { M_CEIL, 785 }, { M_LOW, 20 }, { M_DETUNE, 0 }, { M_BED, 0 }, { L_DEPTH, 0 },
};

/* two more, by Claude, to show what moves: the default floor with a kick that is another length every beat of three and clicks
 * where it likes; and one whose kick climbs for eight bars, over a rumble that opens and shuts against it in fives */
static const struct { uint8_t p; int16_t v; } WALK[] = {
    { K_AT, 3 }, { K_AD, 30 }, { K_AE, 12 }, { K_AS, SH_SINE },
    { K_BT, 6 }, { K_BD, 35 }, { K_BE, 4 }, { K_BS, SH_RAND },
}, CLIMB[] = {
    { GN_TEMPO, 118 }, { K_START, 150 }, { K_REST, 46 }, { K_LENGTH, 70 }, { K_DRIVE, 24 }, { K_ATTACK, 8 },
    { K_AT, 0 }, { K_AD, 45 }, { K_AE, 128 }, { K_AS, SH_RISE },
    { K_BT, 9 }, { K_BD, 30 }, { K_BE, 12 }, { K_BS, SH_RAMP },
    { R_TONE, 130 }, { R_LENGTH, 600 }, { R_SWEEP, 14 }, { R_EVERY, 20 }, { R_SHAPE, SH_FALL },
    { R_ROLL, 30 }, { M_LEVEL, 60 }, { M_AT, 5 }, { M_BEND, 9 }, { M_EVERY, 28 }, { M_SHAPE, SH_TRI },
};

int gn_take(int take, int p)
{
    uint32_t i;
    if (take == GN_WALK) {
        for (i = 0; i < sizeof WALK / sizeof WALK[0]; i++)
            if (WALK[i].p == p)
                return WALK[i].v;
        return SK_PAR[p].def;
    }
    if (take == GN_CLIMB) {
        for (i = 0; i < sizeof CLIMB / sizeof CLIMB[0]; i++)
            if (CLIMB[i].p == p)
                return CLIMB[i].v;
        return SK_PAR[p].def;
    }
    if (take == GN_BUNKER) {
        for (i = 0; i < sizeof BUNKER / sizeof BUNKER[0]; i++)
            if (BUNKER[i].p == p)
                return BUNKER[i].v;
        return SK_PAR[p].def;
    }
    if (take >= GN_LAB) {
        for (i = 0; i < sizeof LAB / sizeof LAB[0]; i++)
            if (LAB[i].p == p)
                return take == GN_LAB ? LAB[i].first : LAB[i].sinister;
        return SK_PAR[p].def;
    }
    if (take != 1) {                     /* the wub as it first was */
        if (p == M_ATTACK) return 55;
        if (p == M_PLUCK) return 100;
        if (p == L_DEPTH) return 160;
        if (p == L_OPENS) return 57;
    }
    if (take == 2 && p == R_LEVEL) return 50;
    if (take == 3 && p == K_CLICK) return 0;
    if (take == 4 && p == GN_LINK) return 0;
    if (take == 4 && p == M_DUCK) return 76;
    return SK_PAR[p].def;
}

/* what can be moved, by voice. What people save is a place in these: new ones go at the end */
static const uint8_t KICK_T[] = { K_START, K_REST, K_DROP, K_LENGTH, K_ATTACK, K_HOLD, K_CLICK, K_TONE, K_CLEN, K_CLATE, K_DRIVE, K_LEVEL };
static const uint8_t RUMBLE_T[] = { R_TONE, R_LEVEL, R_DRIVE, R_LENGTH, R_DUCK, R_BACK, R_LOW, R_LATE, R_ROLL, R_RTIME };
static const uint8_t MURK_T[] = { M_TUNE, M_LEVEL, M_ATTACK, M_LENGTH, M_PLUCK, M_CUT, M_OPENS, M_RES, M_DRIVE, M_BED, M_BCUT,
                                  M_BOPENS, M_DUCK, M_CEIL, M_LOW, M_DETUNE, L_DEPTH, L_OPENS, L_FALL };
const gn_move GN_MOVE[GN_MOVES] = {
    { 0, K_AT, K_AD, K_AE, K_AS }, { 0, K_BT, K_BD, K_BE, K_BS },
    { 1, R_AT, R_SWEEP, R_EVERY, R_SHAPE }, { 1, R_BT, R_BD, R_BE, R_BS },
    { 2, M_AT, M_BEND, M_EVERY, M_SHAPE }, { 2, M_BT, M_BD, M_BE, M_BS },
};

int gn_targets(int voice) { return voice == 0 ? (int)sizeof KICK_T : voice == 1 ? (int)sizeof RUMBLE_T : (int)sizeof MURK_T; }

int gn_target(int voice, int i)
{
    int n = gn_targets(voice);
    i = i < 0 ? 0 : i >= n ? n - 1 : i;
    return voice == 0 ? KICK_T[i] : voice == 1 ? RUMBLE_T[i] : MURK_T[i];
}

/* the kick is made when it lands. The room's length, its wait, the roll's and the way back jump: under the kick, where it is hidden */
int gn_per_hit(int p) { return (p >= K_START && p <= K_CLATE) || p == R_LENGTH || p == R_BACK || p == R_LATE || p == R_RTIME; }

/* a value's place in dial steps, and back: the steps of gn_step as one line of five slopes */
static float steps_of(float v)
{
    return v < 100.0f ? v : v < 300.0f ? 100.0f + (v - 100.0f) * 0.5f : v < 1000.0f ? 200.0f + (v - 300.0f) * 0.2f
         : v < 3000.0f ? 340.0f + (v - 1000.0f) * 0.05f : 440.0f + (v - 3000.0f) * 0.02f;
}

static float of_steps(float s)
{
    return s < 100.0f ? s : s < 200.0f ? 100.0f + (s - 100.0f) * 2.0f : s < 340.0f ? 300.0f + (s - 200.0f) * 5.0f
         : s < 440.0f ? 1000.0f + (s - 340.0f) * 20.0f : 3000.0f + (s - 440.0f) * 50.0f;
}

float gn_place(int p, float v)
{
    float lo = steps_of((float)SK_PAR[p].lo), hi = steps_of((float)SK_PAR[p].hi);
    return p_clamp((steps_of(v) - lo) / (hi - lo), 0.0f, 1.0f);
}

float gn_moved(int p, float v, float by)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi;
    v = p_clamp(of_steps(steps_of(v) + by * (steps_of(hi) - steps_of(lo))), lo, hi);
    return p == R_RTIME ? (float)(int)(v + 0.5f) : v;   /* (a roll between 16ths would be off the beat) */
}

float gn_shape(int shape, uint32_t s16, uint32_t every, float part, uint32_t who)
{
    float x = ((float)(s16 % every) + part) / (float)every;
    uint32_t z;
    switch (shape) {
    case SH_SINE: return p_sin((uint32_t)(int32_t)((x - 0.5f) * 4294967040.0f) + 0x80000000u);
    case SH_TRI: return x < 0.25f ? 4.0f * x : x < 0.75f ? 2.0f - 4.0f * x : 4.0f * x - 4.0f;
    case SH_RAMP: return x < 0.5f ? 2.0f * x : 2.0f * x - 2.0f;
    case SH_STEP: return x < 0.5f ? 1.0f : -1.0f;
    case SH_RISE: return x;
    case SH_FALL: return 1.0f - x;
    default: break;
    }
    z = (s16 / every + 1u) * 2654435761u ^ (who + 1u) * 0x9E3779B1u;   /* another place each time round, always the same ones */
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

int gn_is_every(int p)
{
    int i;
    for (i = 0; i < GN_MOVES; i++)
        if (GN_MOVE[i].every == p)
            return 1;
    return 0;
}

int gn_step(int p, int v, int e)
{
    static const int16_t EVERY[] = { 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 80, 96, 112, 128,
                                     192, 256, 384, 512, 768, 1024 };   /* 16ths: beats, the odd ones up to 13, then bars */
    const sk_par *q = &SK_PAR[p];
    int d = e < 0 ? -1 : 1, i, n = (int)(sizeof EVERY / sizeof EVERY[0]);
    if (gn_is_every(p)) {
        for (; e; e -= d) {
            for (i = d > 0 ? 0 : n - 1; i >= 0 && i < n && (d > 0 ? EVERY[i] <= v : EVERY[i] >= v); i += d)
                ;
            if (i < 0 || i >= n)
                break;
            v = EVERY[i];
        }
        return v;
    }
    for (; e; e -= d) {
        int a = d > 0 ? v : v - 1, s = a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        v = s == 1 ? v + d : d > 0 ? (v / s + 1) * s : (v - 1) / s * s;
        if (v <= q->lo || v >= q->hi)
            break;
    }
    return v < q->lo ? q->lo : v > q->hi ? q->hi : v;
}

/* the stones: how hard each is struck, 0 none */
static const float KICK[GN_SLOTS] = {
    [0] = 1.0f, [4] = 1.0f, [8] = 1.0f, [12] = 1.0f, [16] = 1.0f, [20] = 1.0f, [24] = 1.0f, [28] = 1.0f,
};
static const float MURK[GN_SLOTS] = {
    [3] = 0.8f, [6] = 0.5f, [9] = 0.9f, [14] = 0.6f, [19] = 0.8f, [22] = 0.5f, [25] = 0.9f, [30] = 0.4f,
};
/* the other line: every off-beat, and one pickup, three semitones up. No swing and no bends (Low End Lab's bunker rumble) */
#define PICKUP 11u
static const float DRIVE[GN_SLOTS] = {
    [2] = 0.8f, [6] = 0.8f, [10] = 0.8f, [11] = 0.8f, [14] = 0.8f, [18] = 0.8f, [22] = 0.8f, [26] = 0.8f, [27] = 0.8f, [30] = 0.8f,
};

#define SLOT 134217728u                  /* a 32nd of a turn */
#define SWING 14763950u                  /* 0.11 of a place: how late the odd ones stand */
#define F1 43.6535f

/* 2^x for the small x of a glide's step. Not p_exp2: just under 0 that is 0.00075 low, which a glide applied every sample
 * multiplies up (the kick fell to 2 Hz in 100 ms instead of resting at 45) */
static float step2(float x) { return 1.0f + x * (0.6931472f + x * 0.2402265f); }

static float log_2(float x)            /* for x over 0: coefficients only */
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}

static float mix(float a, float b, float t) { return a + (b - a) * t; }

/* the room: noise that darkens, always the same, whatever the seed. This noise was picked out of 2000 for having no hole
 * where the kick lives (43 to 60 Hz) and no peak over it (70 to 130 Hz), at the full 1.1 s */
static void room_noise(float *raw)
{
    uint32_t i, z = 1966u;
    float y = 0.0f;
    for (i = 0; i < GN_TAPS; i++) {
        float k = 1.0f - mix(0.2f, 0.03f, (float)i / (float)GN_TAPS);
        k *= k; k *= k; k *= k; k *= k; k *= k;   /* 32 samples' worth of its one-pole */
        y += (p_noise(&z) - y) * (1.0f - k);
        raw[i] = y;
    }
}

/* the next few taps of a room of this length: it dies over c->cut taps. A new length is cut in 70 ms, as it sounds */
static void room_cut(sk_core *c, uint32_t n)
{
    while (n-- && c->cut_at < GN_TAPS) {
        uint32_t i = c->cut_at++;
        float l = 1.0f - (float)i / (float)c->cut;
        l = l > 0.0f ? l * l * l * p_sqrt(p_sqrt(l)) : 0.0f;
        c->ir[i] = c->raw[i] * l;
        c->cut_e += c->ir[i] * c->ir[i];
        if (c->cut_at == GN_TAPS)
            c->room_t = 0.75f / p_sqrt(c->cut_e + 1e-9f);
    }
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    uint32_t i;
    sk_zero(c, sizeof *c);
    c->raw = mem;
    c->ir = mem + GN_TAPS;
    c->hist = mem + 2u * GN_TAPS;
    c->roll = c->hist + 2u * GN_HIST;
    for (i = 0; i < GN_ROLL; i++)
        *(volatile float *)&c->roll[i] = 0.0f;
    room_noise(c->raw);
    for (i = 0; i < 2u * GN_HIST; i++)
        *(volatile float *)&c->hist[i] = 0.0f;
    c->k_nz = seed;
    c->k_n = 1u << 30;
    p_svf_set(&c->dk1, 400.0f, 0.541f);  /* before the room's slow rate: 24 dB an octave */
    p_svf_set(&c->dk2, 400.0f, 1.307f);
    for (i = 0; i < GN_VOICES; i++)
        c->v[i].hz = c->v[i].hz_to = 2.0f * F1;
    for (k = 0; k < SK_DEEP; k++)
        sk_deep(c, k, SK_PAR[k].def);
    room_cut(c, GN_TAPS);
    c->room_g = c->room_t;
    gn_solo(c, 0);
    for (i = 0; i < 3u; i++)
        c->solo[i] = 1.0f;
    c->send = c->send_t;
    c->rum = c->rum_t;
    c->link = c->link_t;
    c->wide = c->wide_t;
    c->lev = c->lev_t;
    c->bed = c->bed_t;
    c->mlev = c->mlev_t;
    c->rduck = c->rduck_t;
    c->mduck = c->mduck_t;
}

void gn_solo(sk_core *c, int voice)
{
    int i;
    for (i = 0; i < 3; i++)
        c->solo_t[i] = voice == 0 || voice == i + 1 ? 1.0f : 0.0f;
}

static void rumble_tone(sk_core *c, float st)
{
    float hz = p_clamp(c->val[R_TONE] * p_exp2(st * (1.0f / 12.0f)), 20.0f, 8000.0f);
    c->tone_now = hz;
    p_svf_set(&c->rk1, 1.238f * hz, 1.08f);
    p_svf_set(&c->rk2, hz, 1.10f);
}

/* movement m where the blade is now, -1..1 */
static float swing(const sk_core *c, int m)
{
    const gn_move *v = &GN_MOVE[m];
    return gn_shape((int)c->val[v->shape], c->turns * GN_SLOTS + (c->blade >> 27), (uint32_t)c->val[v->every],
                    (float)(c->blade & (SLOT - 1u)) * (1.0f / (float)SLOT), (uint32_t)m);
}

static void put(sk_core *c, int p, float v)
{
    float *x = c->val;
    x[p] = v;
    switch (p) {                         /* the kick's own are read when it is struck, and the notes' when they are */
    case GN_TEMPO:
        c->beat_s = 60.0f / v;
        c->inc = p_inc(P_TURN / (8.0f * c->beat_s * P_SR));
        break;
    case GN_RUMBLE:                      /* never none: a floor that is only felt, to one that swallows the bar */
    case R_LEVEL:
        c->send_t = 0.9f * 3.2f * mix(0.3f, 1.45f, 0.01f * x[GN_RUMBLE]);
        c->rum_t = 0.28f * p_exp2(2.4f * (0.01f * x[GN_RUMBLE] - 0.5f)) * 0.01f * x[R_LEVEL];
        break;
    case GN_MURK:                        /* buried and shut, to near and half open */
        c->wide_t = p_exp2(2.0f * (0.01f * v - 0.5f));
        c->lev_t = p_exp2(2.4f * (0.01f * v - 0.5f));
        break;
    case GN_LINK: c->link_t = 0.01f * v; break;
    case R_TONE:
    case R_SWEEP:
    case R_AT:
        rumble_tone(c, 0.0f);
        break;
    case R_ROLL: c->roll_t = 0.01f * v; break;
    case R_DRIVE: c->rdrive = 0.1f * v; break;
    case R_LENGTH:
        c->cut = (uint32_t)(v * (0.001f * P_SR / (float)GN_CTRL)) + 1u;
        c->cut_at = 0;
        c->cut_e = 0.0f;
        break;
    case R_DUCK: c->rduck_t = 0.01f * v; break;
    case R_BACK: c->duck_i = 1.0f / (0.001f * v * P_SR); break;
    case R_LOW: p_svf_set(&c->rk0, v, 0.71f); break;
    case R_LATE: c->late = (uint32_t)(v * (0.001f * P_SR / (float)GN_CTRL)); break;
    case M_LEVEL: c->mlev_t = v; break;
    case M_CUT: c->cut1 = v; break;
    case M_RES: c->res = 0.1f * v; break;
    case M_DRIVE: c->drive = 0.1f * v; break;
    case M_BED: c->bed_t = 0.0012f * v; break;
    case M_BCUT: c->cut2 = v; break;
    case M_DUCK: c->mduck_t = 0.01f * v; break;
    case M_CEIL: p_svf_set(&c->top_k, v, 1.07f); break;
    case M_LOW: p_svf_set(&c->low_k, v, 1.08f); break;
    case M_DETUNE: c->det = p_exp2(v * (1.0f / 1200.0f)); break;
    case M_TUNE: c->tune = p_exp2(v * (1.0f / 12.0f)); break;
    case L_OPENS: c->open_k = 1.0f / (0.001f * v * P_SR); break;
    default: break;
    }
    if (p == GN_TEMPO || p == L_SWAY)
        p_lfo_period(&c->sway, 4.0f * x[L_SWAY] * c->beat_s, P_SR / (float)GN_CTRL);
    if (p == GN_TEMPO || p == R_RTIME) {
        float n = x[R_RTIME] * 0.25f * c->beat_s * (P_SR / (float)GN_CTRL) + 0.5f;
        c->roll_n = n < (float)(GN_ROLL - 1u) ? (uint32_t)n : GN_ROLL - 1u;
    }
    if (p == M_TUNE)
        c->bend = c->tune;
    if (p == GN_TEMPO || p == L_FALL)
        c->link_d = p_fall(0.01f * x[L_FALL] * c->beat_s);
}

static int held(const sk_core *c, int p)   /* a movement has hold of p */
{
    int m;
    for (m = 0; m < GN_MOVES; m++)
        if (c->mv_on[m] == p)
            return 1;
    return 0;
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p < 0 || p >= SK_DEEP)
        return;
    c->base[p] = p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi);
    if (!p || !held(c, p))
        put(c, p, c->base[p]);           /* (what is held goes there with the movement's next step) */
}

/* the movements' next step: hit, the kick lands now, for what is read then; else a control tick, for the rest. The sweep on the
 * tone and the bend on the tune are in semitones and have their own way (tick), as they had before there were targets */
static void move(sk_core *c, int hit)
{
    int m, j;
    for (m = 0; m < GN_MOVES; m++) {
        const gn_move *v = &GN_MOVE[m];
        int at = (int)c->val[v->at], own = m == 2 || m == 4, p = 0, was = c->mv_on[m];
        if (c->val[v->depth] != 0.0f && !(own && at == 0))
            p = gn_target(v->voice, at);
        if (p != was) {                  /* let go: back to where its dial stands, or to what the other one makes of it */
            c->mv_on[m] = (uint8_t)p;
            c->mv[m] = 0.0f;
            if (was && !held(c, was))
                put(c, was, c->base[was]);
        }
        if (p && gn_per_hit(p) == hit) {
            float to = swing(c, m) * c->val[v->depth] / (float)SK_PAR[v->depth].hi;
            c->mv[m] = hit ? to : c->mv[m] + (to - c->mv[m]) * 0.25f;   /* 3 ms: a step does not click */
        }
    }
    for (m = 0; m < GN_MOVES; m++) {
        int p = c->mv_on[m];
        float by = 0.0f, x;
        if (!p || gn_per_hit(p) != hit)
            continue;
        for (j = 0; j < GN_MOVES; j++)
            if (c->mv_on[j] == p)
                by += c->mv[j];
        x = gn_moved(p, c->base[p], by);
        if (x != c->val[p])
            put(c, p, x);
    }
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k >= 0 && k < SK_NK)
        put(c, k, c->base[k] = mix((float)SK_PAR[k].lo, (float)SK_PAR[k].hi, v));
}

static uint32_t samples(float ms) { return (uint32_t)(0.001f * P_SR * ms + 0.5f); }

static void kick(sk_core *c, float vel)
{
    const float *x = c->val;
    float top = x[K_START], end = x[K_REST], knee = 1.3f * end, d = 0.1f * x[K_DRIVE];
    knee = knee < top ? knee : top;      /* most of the way in K_DROP, the last of it in 165 ms */
    c->k_ph = 0;
    c->k_n = 0;
    c->k_drop = samples(x[K_DROP]);
    c->k_settle = c->k_drop + samples(165.0f);
    c->k_hold = samples(x[K_HOLD]);
    c->k_late = samples(0.1f * x[K_CLATE]) + 1u;
    c->k_f = top;
    c->k_m1 = step2(log_2(knee / top) / (float)c->k_drop);
    c->k_m2 = step2(log_2(end / knee) / (0.165f * P_SR));
    c->k_amp = 0.95f * vel;
    c->k_at = 1.0f / (0.0001f * P_SR * x[K_ATTACK] + 1.0f);
    c->k_e = 1.0f;
    c->k_d = p_fall(0.001f * x[K_LENGTH]);
    c->k_dr = d;
    c->k_out = 0.01f * x[K_LEVEL] * 1.31f * p_soft(0.95f) / p_soft(0.95f * d);   /* as loud, however hard it is pushed */
    c->k_cd = p_fall(0.0001f * x[K_CLEN]);
    c->k_hc = p_op_coef(x[K_TONE]);
    c->duck_to = 1.0f;
    c->link_hit = 1.0f;
}

static float kick_run(sk_core *c)
{
    float y, n;
    if (c->k_n >= 1u << 30)
        return c->k_last = c->click = 0.0f;
    c->k_n++;
    if (c->k_n < c->k_drop)
        c->k_f *= c->k_m1;
    else if (c->k_n < c->k_settle)
        c->k_f *= c->k_m2;
    if (c->k_n >= c->k_hold)
        c->k_e *= c->k_d;
    c->k_ph += p_hz(c->k_f);
    y = p_sin(c->k_ph) * c->k_amp * c->k_e;
    if ((float)c->k_n * c->k_at < 1.0f)
        y *= (float)c->k_n * c->k_at;
    if (c->k_n == c->k_late)
        c->k_c = 0.00526f * c->k_amp * 0.01f * c->val[K_LEVEL] * c->val[K_CLICK];
    n = p_op_hp(&c->k_hp, c->k_hc, p_noise(&c->k_nz)) * c->k_c;
    c->click = n;
    c->k_c *= c->k_cd;
    if (c->k_e < 1e-6f && c->k_n > c->k_late && c->k_c < 1e-6f)
        c->k_n = 1u << 30;
    y = c->k_out * p_soft(c->k_dr * y) + n;
    if (c->k_rest != 0.0f) {
        y += c->k_rest;
        c->k_rest *= 0.95f;
        if (c->k_rest < 1e-5f && c->k_rest > -1e-5f)
            c->k_rest = 0.0f;
    }
    return c->k_last = y;
}

static void murk(sk_core *c, uint32_t s, float vel)
{
    int drive = c->val[M_NOTES] >= 1.0f;
    gn_voice *v = &c->v[c->vi];
    uint32_t s16 = s & 15u;
    float len = (0.545f + 0.455f * vel) * 0.001f * c->val[M_LENGTH], semi = drive ? s16 == PICKUP ? 3.0f : 0.0f : s16 == 14u ? -2.0f : s16 == 9u ? 3.0f : 0.0f, bend = 0.0f;
    c->vi = (c->vi + 1u) % GN_VOICES;
    if (!drive && (s & 7u) == 6u)
        bend = s > 16u ? -2.0f : 3.0f;
    v->hz = 2.0f * F1 * p_exp2(semi * (1.0f / 12.0f));
    v->hz_to = v->hz * p_exp2(bend * (1.0f / 12.0f));
    v->hz_k = step2(bend * (1.0f / 12.0f) * (float)GN_CTRL / (0.2f * P_SR));   /* there in 200 ms */
    v->amp = 0.5f * vel + 0.14f;
    v->at = 0.0f;
    v->ak = 1.0f / (0.001f * c->val[M_ATTACK] * P_SR);   /* it leans in */
    v->dk = p_fall(len);
    v->fall = 0.01f * c->val[M_PLUCK];
    v->vel = vel;
}

/* what moves slowly, and the room's next sample */
static void tick(sk_core *c)
{
    uint32_t i;
    float sway, open2, late, y = 0.0f;
    const float *h;
    p_lfo_tick(&c->sway);
    sway = 0.5f + 0.5f * p_lfo_sin(&c->sway);
    c->open = mix(sway, 0.01f * c->val[L_DEPTH] * c->link_env, c->link);
    open2 = c->open * c->open;
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float fc = (c->cut1 + c->val[M_OPENS] * open2 + 90.0f * v->vel) * c->wide;
        if (v->hz_k > 1.0f ? v->hz < v->hz_to : v->hz > v->hz_to)
            v->hz *= v->hz_k;
        v->fall *= 0.9836f;              /* some 45 ms */
        p_svf_set(&v->k, fc * (0.75f + 0.95f * v->fall), c->res);
    }
    p_svf_set(&c->bed_k, (c->cut2 + c->val[M_BOPENS] * open2) * c->wide, 1.33f);
    /* the room: newest first, in one run */
    move(c, 0);
    if (c->val[R_SWEEP] != 0.0f && c->val[R_AT] == 0.0f)
        rumble_tone(c, c->val[R_SWEEP] * swing(c, 2));
    c->bend = c->tune;
    if (c->val[M_BEND] != 0.0f && c->val[M_AT] == 0.0f) {
        float sw = swing(c, 4);
        c->bend_now = c->val[M_BEND] * sw;
        c->bend = c->tune * p_exp2(c->val[M_BEND] * (1.0f / 12.0f) * sw);
    }
    if (c->only == 1 || c->only == 3)
        return;
    room_cut(c, 16u);
    c->room_g += (c->room_t - c->room_g) * 0.02f;
    c->w = c->w ? c->w - 1u : GN_HIST - 1u;
    late = c->roll[(c->roll_w + GN_ROLL - c->roll_n) % GN_ROLL];
    c->roll_g += (c->roll_t - c->roll_g) * 0.02f;
    c->roll[c->roll_w] = p_tidy(c->dry + 0.55f * c->roll_g * late);
    c->roll_w = c->roll_w + 1u < GN_ROLL ? c->roll_w + 1u : 0u;
    c->hist[c->w] = c->hist[c->w + GN_HIST] = c->dry + c->roll_g * late;
    h = c->hist + c->w + c->late;
    for (i = 0; i < GN_TAPS; i += 4u)
        y += c->ir[i] * h[i] + c->ir[i + 1u] * h[i + 1u] + c->ir[i + 2u] * h[i + 2u] + c->ir[i + 3u] * h[i + 3u];
    c->room_i = (c->room_g * y - c->room) * (1.0f / (float)GN_CTRL);
}

static float saw(uint32_t ph) { return (float)(int32_t)ph * (1.0f / 2147483648.0f); }

static float murk_run(sk_core *c)
{
    uint32_t i;
    float y = 0.0f, bed;
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float t, x;
        if (v->amp < 1e-6f)
            continue;
        v->ph += p_hz(v->hz * c->bend);
        v->ph2 += p_hz(v->hz * c->bend * c->det);
        t = saw(v->ph2);
        t = t < 0.0f ? -2.0f * t - 1.0f : 2.0f * t - 1.0f;
        x = p_svf_run(&v->f, &v->k, saw(v->ph) + t).lp;
        x = 1.13f * p_soft(c->drive * x);
        if (v->at < 1.0f)
            v->at += v->ak;
        else
            v->amp *= v->dk;
        y += x * v->amp * (v->at < 1.0f ? v->at : 1.0f);
    }
    y = p_svf_run(&c->low_f, &c->low_k, p_svf_run(&c->top_f, &c->top_k, y).lp).hp * 0.01f * c->mlev;
    c->bed_ph[0] += p_hz(F1 * c->bend);
    c->bed_ph[1] += p_hz(F1 * c->bend + 0.25f);
    c->bed_ph[2] += p_hz(65.5f * c->bend);
    bed = saw(c->bed_ph[0]) + saw(c->bed_ph[1]) + saw(c->bed_ph[2]);
    bed = p_svf_run(&c->bed_f, &c->bed_k, bed).lp;
    return y + c->bed * bed;
}

/* the blade has just crossed a stone of this ring: which one, or -1 */
static int struck(uint32_t rel, uint32_t inc, uint32_t swing)
{
    uint32_t s = rel / SLOT, at = s * SLOT + (s & 1u ? swing : 0u);
    return rel - at < inc ? (int)s : -1;
}

static uint8_t byte_of(float x) { return (uint8_t)(255.0f * p_clamp(x, 0.0f, 1.0f)); }

/* what the screen draws: nothing here is heard */
static void scope(sk_core *c)
{
    const float x[4] = { c->t_kick, c->click, c->t_rum, c->t_murk };
    if (c->only) {
        float y = c->only == 1 ? c->t_kick : c->only == 2 ? c->t_rum : c->t_murk;
        c->lo = y < c->lo ? y : c->lo;
        c->hi = y > c->hi ? y : c->hi;
        c->clo = c->click < c->clo ? c->click : c->clo;
        c->chi = c->click > c->chi ? c->click : c->chi;
        return;
    }
    /* eight beats a turn. In 32 bits (so GN_BINS is 256 at most): the FM-1's processor now and then spoils a register where a
     * 64-bit multiply sits among loads (fm1-base bsp/docs/CPU.md), and this runs at every sample */
    uint32_t i, at = ((c->blade << 3) >> 8) * GN_BINS >> 24;
    for (i = 0; i < 4u; i++) {
        float a = x[i] < 0.0f ? -x[i] : x[i], e = c->sc_env[i] * (i < 2u ? 0.9985f : 0.9993f);   /* 15 and 32 ms: over the humps of a low note */
        c->sc_env[i] = e = p_tidy(a > e ? a : e);
        c->sc_max[i] = e > c->sc_max[i] ? e : c->sc_max[i];
    }
    if (at == c->sc_at)
        return;
    for (i = 0; i < 4u; i++) {
        c->sc[i][c->sc_at] = byte_of(p_sqrt(0.8f * c->sc_max[i]));
        c->sc_max[i] = 0.0f;
    }
    c->sc[SC_OPEN][c->sc_at] = byte_of(c->open * (1.0f / 1.6f));
    c->sc_at = at;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float *line;
        float k, r, m, y;
        int s;
        if ((s = struck(c->blade - c->a_kick, c->inc, SWING)) >= 0 && KICK[s] > 0.0f) {
            move(c, 1);
            if (c->mv_on[0] || c->mv_on[1])   /* a moved kick can still be ringing: what is cut off fades instead, in 2 ms */
                c->k_rest = c->k_last;
            kick(c, KICK[s]);
        }
        line = c->val[M_NOTES] >= 1.0f ? DRIVE : MURK;
        if ((s = struck(c->blade - c->a_murk, c->inc, line == MURK ? SWING : 0u)) >= 0 && line[s] > 0.0f)
            murk(c, (uint32_t)s, line[s]);
        c->blade += c->inc;
        c->turns += c->blade < c->inc;
        c->send += (c->send_t - c->send) * 0.001f;
        c->rum += (c->rum_t - c->rum) * 0.001f;
        c->link += (c->link_t - c->link) * 0.001f;
        c->wide += (c->wide_t - c->wide) * 0.001f;
        c->lev += (c->lev_t - c->lev) * 0.001f;
        c->mlev += (c->mlev_t - c->mlev) * 0.001f;
        c->bed += (c->bed_t - c->bed) * 0.001f;
        c->rduck += (c->rduck_t - c->rduck) * 0.001f;
        c->mduck += (c->mduck_t - c->mduck) * 0.001f;
        c->link_hit *= c->link_d;
        c->link_env += (c->link_hit - c->link_env) * c->open_k;
        c->duck_to = c->duck_to > c->duck_i ? c->duck_to - c->duck_i : 0.0f;
        c->duck += (c->duck_to - c->duck) * 0.015f;   /* 1.5 ms: no click of its own under the kick's */

        k = kick_run(c);
        c->dry = p_svf_run(&c->d2, &c->dk2, p_svf_run(&c->d1, &c->dk1, k).lp).lp;
        if (c->ct == 0)
            tick(c);
        if (++c->ct >= GN_CTRL)
            c->ct = 0;
        r = m = 0.0f;
        if (!c->only || c->only == 2) {  /* (a kick or a murk that is only drawn needs no room) */
            c->room = p_tidy(c->room + c->room_i);
            r = p_svf_run(&c->r0, &c->rk0, c->room * c->send).hp;   /* nothing under the kick's floor to drive */
            r = p_svf_run(&c->r1, &c->rk1, r).lp;
            r = p_svf_run(&c->r2, &c->rk2, p_soft(c->rdrive * r)).lp;
        }
        if (!c->only || c->only == 3)
            m = murk_run(c);

        c->t_kick = 0.95f * k;
        c->t_rum = (1.0f - c->rduck * c->duck) * c->rum * r;
        c->t_murk = (1.0f - c->mduck * c->duck) * c->lev * m;
        scope(c);
        for (s = 0; s < 3; s++)
            c->solo[s] += (c->solo_t[s] - c->solo[s]) * 0.002f;
        y = p_dc_run(&c->dc, c->solo[0] * c->t_kick + c->solo[1] * c->t_rum + c->solo[2] * c->t_murk);
        lr[2u * i] = lr[2u * i + 1u] = 0.72f * p_soft(1.247f * y);
    }
}

int gn_curve(float a)
{
    a = p_clamp(a < 0.0f ? -a : a, 0.0f, 1.3f);
    a = p_sqrt(a);
    return (int)(127.0f * 0.8214f * a * p_sqrt(a) + 0.5f);   /* to the 0.75: 1 at 1.3 */
}

uint32_t gn_beat(const sk_core *c)
{
    uint32_t t, b;
    do {                                 /* (the interrupt can turn the blade over between the two) */
        t = *(const volatile uint32_t *)&c->turns;
        b = *(const volatile uint32_t *)&c->blade;
    } while (t != *(const volatile uint32_t *)&c->turns);
    return t * 8u + (b >> 29);
}

void gn_columns(const sk_core *c, int voice, uint16_t *at)
{
    float beat = 536870912.0f / (float)c->inc;
    uint32_t j, m = GN_COLS - GN_PRE;
    for (j = 0; j <= GN_COLS; j++) {
        float x = (float)j / (float)GN_COLS, a;
        if (voice == 0 && j < m)         /* e^5u: 2^(7.2u) */
            x = (float)m / (float)GN_COLS * (p_exp2(7.2f * (float)j / (float)m) - 1.0f) * (1.0f / 146.03f);
        a = x * beat + 0.5f;
        at[j] = (uint16_t)(a < 65535.0f ? a : 65535.0f);
        if (j && at[j] <= at[j - 1u])
            at[j] = (uint16_t)(at[j - 1u] + 1u);
    }
}

int gn_pitch(float hz) { return (int)(255.0f * p_clamp(log_2(hz * (1.0f / 30.0f)) * (1.0f / 8.23f), 0.004f, 1.0f) + 0.5f); }

void gn_ahead_start(gn_ahead *a, const sk_core *c, int voice)
{
    sk_core *g = a->g;
    const uint8_t *from = (const uint8_t *)c;
    uint8_t *to = (uint8_t *)g;
    uint32_t i, n, tries = 0, at;
    do {                                 /* whole, between two of the interrupt's blocks */
        at = *(const volatile uint32_t *)&c->blade;
        for (i = 0; i < sizeof *g; i++)
            *(volatile uint8_t *)&to[i] = *(const volatile uint8_t *)&from[i];
        for (i = 0, n = voice == 1 ? GN_AHEAD_FLOATS : 0u; i < n; i++)   /* (only the rumble has a room to know) */
            *(volatile float *)&a->mem[i] = *(const volatile float *)&c->ir[i];
    } while (*(const volatile uint32_t *)&c->blade != at && ++tries < 4u);
    g->ir = a->mem;                      /* (the noise it is cut from is the other's: nobody writes that) */
    g->hist = a->mem + GN_TAPS;
    g->roll = g->hist + 2u * GN_HIST;
    g->only = (uint8_t)(voice + 1);
    g->k_nz = 1u;                        /* the same click each time: only what is turned changes the picture */
    a->beat = gn_beat(g) + 1u;
    a->j = GN_COLS + 1u;                 /* not begun: gn_ahead_run does, when the tempo is known */
}

static int8_t wave(float x) { return (int8_t)(x < 0.0f ? -gn_curve(x) : gn_curve(x)); }

int gn_ahead_run(gn_ahead *a, uint32_t n)
{
    static float lr[2u * 64u];
    sk_core *g = a->g;
    float y;
    if (a->j > GN_COLS) {                /* from where it is to the beat; the kick starts afresh there */
        gn_columns(g, g->only - 1, a->at);
        a->j = 0;
        a->lead = (0x20000000u - (g->blade & 0x1FFFFFFFu) + g->inc - 1u) / g->inc;
        if (g->only == 1) {
            g->blade = a->beat << 29;
            g->turns = a->beat >> 3;
            a->lead = 0;
        }
    }
    while (n && a->lead) {
        uint32_t m = a->lead < 64u ? a->lead : 64u;
        sk_render(g, lr, m);
        a->lead -= m;
        n = n > m ? n - m : 0u;
    }
    if (!a->j)
        g->lo = g->hi = g->clo = g->chi = 0.0f;
    while (n && a->j < GN_COLS) {
        uint32_t left = (uint32_t)(a->at[a->j + 1u] - a->at[a->j]), i = (a->j + GN_PRE) % GN_COLS;
        n = n > left ? n - left : 0u;
        while (left) {
            uint32_t m = left < 64u ? left : 64u;
            sk_render(g, lr, m);
            left -= m;
        }
        a->p.lo[i] = wave(g->lo);
        a->p.hi[i] = wave(g->hi);
        a->p.clo[i] = wave(g->clo);
        a->p.chi[i] = wave(g->chi);
        y = g->only == 1 ? (g->k_e > 0.01f ? (float)gn_pitch(g->k_f) * (1.0f / 255.0f) : 0.0f)
          : g->only == 2 ? g->rduck * g->duck : g->open * (1.0f / 1.6f);
        a->p.line[i] = byte_of(y);
        g->lo = g->hi = g->only == 1 ? g->t_kick : g->only == 2 ? g->t_rum : g->t_murk;   /* a wave has no gaps */
        g->clo = g->chi = 0.0f;
        a->j++;
    }
    return a->j >= GN_COLS;
}

int sk_step(const sk_core *c) { return (int)(c->blade / SLOT & 15u); }
