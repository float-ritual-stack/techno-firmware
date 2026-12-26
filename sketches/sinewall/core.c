/* SPDX-License-Identifier: MPL-2.0 */
/* SINE WALL's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "TEMPO", "HUM", "BUZZ", "WALL" };
const float SK_DEF[] = { 0.5f, 0.5f, 0.5f, 0.5f };

#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define NTARGET 5
#define OWN(n) { n, "", "THE COLUMNS YOUR KEYS HAVE CHOSEN", -32768, 32767, 0, 0, FREE }
#define HITS(n, d) { n, "", "HOW MANY OF THE 16 COLUMNS IT HITS", 0, 16, (d), 0, FREE }
#define TURN(n, d) { n, "", "THE SAME HITS, STARTING ELSEWHERE", 0, 15, (d), 0, FREE }
#define IN(n, d) { n, "", "THE BAR IT FIRST COMES IN AT", 0, 64, (d), 0, FREE }
#define ROOM(n, d) { n, "%", "HOW MUCH OF IT GOES INTO THE ROOM", 0, 200, (d), 0, FREE }
#define TIDE(n, d, e, t) { n "tide", "bars", "HOW LONG IT TAKES TO COME IN, GO OUT AND COME AGAIN. 0: IT STAYS", 0, 256, (d), 0, FREE }, \
                      { n "ebb", "%", "HOW FAR OUT IT GOES. 100: ALL THE WAY", 0, 100, (e), 0, NEEDS(t, 0, 40) }
#define LEVEL(n) { n, "%", "HOW LOUD IT IS", 0, 200, 100, 0, FREE }
#define LINE(n, by) { n "line-to", "", "WHICH OF ITS VALUES HANGS ON THE LINE", 0, NTARGET - 1, 0, 0, NEEDS(by, 0, 70) }, \
                    { n "line", "%", "HOW FAR THE LINE BENDS IT, WHERE IT CROSSES", -100, 100, 0, 0, FREE }
const sk_par SK_PAR[SK_DEEP] = {
    { "tempo", "BPM", "HOW FAST IT ALL GOES", 70, 170, 120, 0, FREE },
    LEVEL("hum.level"), LEVEL("buzz.level"), LEVEL("wall.level"),

    { "hum.fifth", "%", "THE SINE A FIFTH OVER THE ROOT", 0, 200, 35, 0, FREE },
    { "hum.octave", "%", "THE SINE AN OCTAVE UP, A HAIR SHARP", 0, 200, 25, 0, FREE },
    { "hum.beat", "/1000", "HOW SHARP THE OCTAVE IS. MORE BEATS FASTER", 0, 120, 3, 0, FREE },
    { "hum.tune", "st", "THE KEY: HUM, BUZZ AND PIPS TOGETHER", -12, 12, 0, 0, FREE },
    { "hum.rise", "s", "HOW SLOWLY IT FADES IN WHEN YOU START", 1, 160, 30, 1, FREE },
    { "hum.duck", "%", "HOW FAR EACH KICK PUSHES THE HUM DOWN", 0, 100, 0, 0, FREE },
    { "hum.drive", "x", "FOLDED OVER. MORE GROWLS", 10, 120, 10, 1, FREE },
    ROOM("hum.room", 55), TIDE("hum.", 34, 60, H_TIDE),
    { "hum.breath", "Hz", "A SECOND ROOT THIS FAR OFF: SO MANY SWELLS A SECOND", 0, 80, 0, 1, FREE },

    { "line.waves", "", "HOW MANY WAVES CROSS THE BAR", 0, 80, 15, 1, NEEDS(Z_BY, 0, 70) },
    { "line.travel", "bars", "HOW LONG A WAVE TAKES TO PASS. UNDER 0: THE OTHER WAY. 0: IT STANDS", -320, 320, 45, 1, NEEDS(Z_BY, 0, 70) },
    { "line.height", "%", "HOW TALL THE LINE IS: ALL IT BENDS, IT BENDS THIS FAR", 0, 100, 100, 0, NEEDS(Z_BY, 0, 70) },
    { "line.shape", "", "THE LINE'S SHAPE", 0, LS_SHAPES - 1, 0, 0, NEEDS(Z_BY, 0, 70) },

    LEVEL("kick.level"),
    { "kick.top", "Hz", "WHERE THE SINE FALLS FROM", 40, 800, 64, 0, FREE },
    { "kick.rest", "Hz", "WHERE IT LANDS. A SLOW DROP NEVER GETS THERE", 25, 120, 46, 0, NEEDS(K_DROP, 800, 60) },
    { "kick.drop", "ms", "HOW LONG IT TAKES TO FALL", 5, 800, 400, 0, NEEDS(K_TOP, 64, 300) },
    { "kick.length", "ms", "HOW LONG UNTIL IT IS GONE", 30, 1500, 400, 0, FREE },
    { "kick.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 200, 45, 0, FREE },
    { "kick.click-tone", "Hz", "THE CLICK'S COLOUR. LOWER IS A KNOCK", 200, 9000, 2000, 0, NEEDS(K_CLICK, 0, 100) },
    { "kick.click-length", "ms", "HOW LONG THE CLICK LASTS", 10, 900, 50, 1, NEEDS(K_CLICK, 0, 100) },
    { "kick.drive", "x", "HOW HARD THE SINE IS PUSHED", 10, 120, 10, 1, FREE },
    ROOM("kick.room", 0), HITS("kick.hits", 4), TURN("kick.turn", 0), OWN("kick.columns"), IN("kick.in", 0), LINE("kick.", K_BY),
    { "kick.gone", "beats", "NOW AND THEN IT LEAVES OUT THIS MANY BEATS", 0, 16, 2, 0, NEEDS(K_EVERY, 32, 2) },
    { "kick.gone-every", "bars", "HOW OFTEN IT DOES THAT", 1, 128, 32, 0, NEEDS(K_GONE, 0, 4) },

    LEVEL("click.level"),
    { "click.tone", "Hz", "NOTHING OF THE CLICK UNDER THIS", 200, 12000, 3000, 0, FREE },
    { "click.length", "ms", "A TICK, OR A HISS", 5, 1500, 50, 1, FREE },
    { "click.split", "%", "HOW OFTEN A CLICK BREAKS INTO TWO, THREE, FOUR", 0, 100, 0, 0, FREE },
    { "click.spread", "%", "LEFT TO RIGHT AS THE COLUMNS GO", 0, 100, 0, 0, FREE },
    ROOM("click.room", 0), HITS("click.hits", 5), TURN("click.turn", 10), OWN("click.columns"), IN("click.in", 0), LINE("click.", T_BY), TIDE("click.", 0, 100, T_TIDE),

    { "buzz.ring", "x", "THE SINE IT IS RUNG BY, TIMES ITS NOTE", 25, 1600, 271, 2, FREE },
    { "buzz.tune", "st", "THE BUZZ ALONE, UP OR DOWN", -36, 36, 0, 0, FREE },
    { "buzz.step", "st", "WHERE IT GOES FOR FOUR BARS IN EVERY EIGHT", -24, 24, -5, 0, FREE },
    { "buzz.length", "%", "HOW MUCH OF ITS COLUMN IT FILLS", 2, 400, 90, 0, FREE },
    { "buzz.low-cut", "Hz", "WHAT IS CUT FROM UNDER IT", 20, 4000, 150, 0, FREE },
    { "buzz.hold", "", "SAMPLES HELD. MORE IS MORE BROKEN", 1, 60, 1, 0, FREE },
    { "buzz.spread", "%", "LEFT TO RIGHT AS THE COLUMNS GO", 0, 125, 80, 0, FREE },
    ROOM("buzz.room", 15), HITS("buzz.hits", 7), TURN("buzz.turn", 13), OWN("buzz.columns"), IN("buzz.in", 6), LINE("buzz.", Z_BY), TIDE("buzz.", 40, 100, Z_TIDE),

    { "wall.tone", "Hz", "HOW BRIGHT THE NOISE IS WHEN IT IS FAR OUT", 40, 6000, 600, 0, FREE },
    { "wall.opens", "Hz", "HOW MUCH BRIGHTER IT GETS AS IT COMES IN", 0, 12000, 2200, 0, FREE },
    { "wall.resonance", "", "THE PEAK AT THE NOISE'S EDGE", 5, 200, 11, 1, FREE },
    { "wall.length", "%", "HOW MUCH OF ITS COLUMN EACH GATE FILLS", 3, 100, 100, 0, FREE },
    { "wall.accent", "%", "THE BEAT LOUDER THAN THE REST", 0, 200, 100, 0, FREE },
    { "wall.width", "%", "ONE COLUMN LEFT, THE NEXT ONE RIGHT", 0, 100, 30, 0, FREE },
    ROOM("wall.room", 0), HITS("wall.hits", 16),
    { "wall.turn", "", "THE SAME HITS, STARTING ELSEWHERE", 0, 15, 0, 0, NEEDS(W_HITS, 16, 5) }, OWN("wall.columns"), IN("wall.in", 14),
    LINE("wall.", W_BY), TIDE("wall.", 56, 100, W_TIDE),

    LEVEL("pip.level"),
    { "pip.tune", "st", "HOW FAR OVER THE BUZZ THE PIPS ARE", 0, 60, 36, 0, FREE },
    { "pip.length", "ms", "HOW LONG EACH ONE IS", 5, 900, 50, 0, FREE },
    { "pip.run", "", "HOW MANY IN A ROW", 0, 16, 4, 0, FREE },
    { "pip.every", "bars", "EVERY HOW MANY BARS", 1, 16, 2, 0, FREE },
    ROOM("pip.room", 0), OWN("pip.columns"), IN("pip.in", 4), LINE("pip.", I_BY), TIDE("pip.", 26, 100, I_TIDE),

    { "round.changes", "", "WHAT IS DIFFERENT EACH TIME THE BUZZ COMES BACK", 0, MU_KINDS - 1, MU_RING, 0, FREE },
    { "round.crumble", "%", "HOW FAR IT ALL COMES APART, OVER THE KICK", 0, 100, 40, 0, FREE },
    { "round.crumble-tide", "bars", "HOW LONG IT TAKES TO COME APART AND MEND. 0: IT STAYS APART", 0, 256, 72, 0, NEEDS(R_CRUMBLE, 0, 70) },
    { "round.slip", "%", "HOW LOOSE A SOUND IS FAR OUT, OR APART. IT SETTLES AS IT COMES IN", 0, 95, 60, 0, FREE },
    { "round.fill", "%", "THE TIDE BRINGS A SOUND COLUMN BY COLUMN. 0: ALL AT ONCE, ONLY LOUDER", 0, 100, 100, 0, FREE },
    { "round.fade", "bars", "HOW SLOWLY ARP TAKES A SOUND OUT, AND BRINGS IT BACK", 0, 32, 4, 0, FREE },
    { "room.time", "ms", "HOW LONG THE ROOM RINGS", 200, 9000, 2400, 0, FREE },
    { "room.tone", "Hz", "HOW BRIGHT THE ROOM IS", 200, 9000, 5000, 0, FREE },
    { "squeeze", "%", "HOW HARD THE WHOLE IS HELD DOWN. THE KICK PUMPS IT", 0, 200, 100, 0, FREE },

    { "mood.which", "", "STAY IN ONE MOOD, OR LET IT GO FROM ONE TO THE NEXT BY ITSELF", 0, SW_MOODS, 1, 0, FREE },
    { "mood.far", "%", "HOW FAR A MOOD BENDS EVERYTHING. 0: NO MOODS", 0, 150, 100, 0, NEEDS(M_WHICH, 1, 0) },
    { "mood.every", "bars", "HOW LONG IT STAYS IN ONE, MORE OR LESS", 16, 256, 64, 0, NEEDS(M_WHICH, 1, 0) },
    { "mood.cross", "bars", "HOW SLOWLY ONE TURNS INTO THE NEXT", 1, 128, 32, 0, NEEDS(M_WHICH, 1, 0) },
};
_Static_assert(SW_NVAL == SK_DEEP, "a value each");

const sw_part SW_PART[SW_VOICES] = {
    { -1, -1, -1, -1, -1, -1, H_LEVEL, H_ROOM, H_TIDE, H_EBB },
    { K_HITS, K_TURN, K_OWN, K_IN, K_AT, K_BY, K_LEVEL, K_ROOM, -1, -1 },
    { T_HITS, T_TURN, T_OWN, T_IN, T_AT, T_BY, T_LEVEL, T_ROOM, T_TIDE, T_EBB },
    { Z_HITS, Z_TURN, Z_OWN, Z_IN, Z_AT, Z_BY, Z_LEVEL, Z_ROOM, Z_TIDE, Z_EBB },
    { W_HITS, W_TURN, W_OWN, W_IN, W_AT, W_BY, W_LEVEL, W_ROOM, W_TIDE, W_EBB },
    { I_RUN, -1, I_OWN, I_IN, I_AT, I_BY, I_LEVEL, I_ROOM, I_TIDE, I_EBB },
};
static const uint8_t TARGET[SW_VOICES][NTARGET] = {
    { H_LEVEL, H_LEVEL, H_LEVEL, H_LEVEL, H_LEVEL },
    { K_TOP, K_REST, K_LENGTH, K_CLICK, K_TONE },
    { T_TONE, T_LENGTH, T_LEVEL, T_SPLIT, T_SPREAD },
    { Z_RING, Z_TUNE, Z_LENGTH, Z_LEVEL, Z_LOW },
    { W_TONE, W_LENGTH, W_LEVEL, W_RES, W_WIDTH },
    { I_TUNE, I_LENGTH, I_LEVEL, I_LEVEL, I_LEVEL },
};
int sw_targets(int voice) { return voice == SW_HUM ? 0 : voice == SW_PIP ? 3 : NTARGET; }
int sw_target(int voice, int i)
{
    int n = sw_targets(voice);
    return TARGET[voice][i < 0 ? 0 : i < n ? i : n ? n - 1 : 0];
}

/* the sounds the black keys start with: what each has that is not as the page has it. All but the first are Claude's */
const char *const SW_SOUND[SW_SOUNDS] = { "THE WALL", "LOW TIDE", "BARCODE", "HUM ROOM", "ALWAYS FALLING", "EIGHT MOODS" };
static const struct { uint8_t k, p; int16_t v; } SOUND[] = {
    /* slower, lower: the line opens and shuts the ring; the wall stays dull */
    { 1, SW_TEMPO, 96 }, { 1, H_LEVEL, 125 }, { 1, H_BEAT, 14 }, { 1, K_TOP, 90 }, { 1, K_REST, 41 }, { 1, K_DROP, 90 }, { 1, K_LENGTH, 620 },
    { 1, K_CLICK, 34 }, { 1, K_TONE, 900 }, { 1, T_TONE, 1700 }, { 1, T_LENGTH, 90 }, { 1, T_ROOM, 40 }, { 1, Z_TUNE, -12 }, { 1, Z_RING, 141 },
    { 1, Z_LOW, 60 }, { 1, Z_LEVEL, 130 }, { 1, Z_ROOM, 40 }, { 1, Z_BY, 45 }, { 1, Z_IN, 4 }, { 1, W_TONE, 220 }, { 1, W_OPENS, 700 },
    { 1, W_LEVEL, 170 }, { 1, Z_TIDE, 64 }, { 1, W_TIDE, 90 }, { 1, W_IN, 10 }, { 1, H_TIDE, 51 }, { 1, H_BREATH, 5 }, { 1, R_CTIDE, 110 }, { 1, W_BY, 25 }, { 1, I_LEVEL, 0 },
    /* the line sets how wide each bar is */
    { 2, SW_TEMPO, 131 }, { 2, H_LEVEL, 80 }, { 2, K_TOP, 150 }, { 2, K_DROP, 40 }, { 2, K_LENGTH, 260 }, { 2, K_REST, 49 }, { 2, T_HITS, 9 },
    { 2, T_SPLIT, 35 }, { 2, T_SPREAD, 70 }, { 2, T_LEVEL, 80 }, { 2, Z_HITS, 11 }, { 2, Z_LENGTH, 45 }, { 2, Z_AT, 2 }, { 2, Z_BY, 22 },
    { 2, Z_RING, 503 }, { 2, Z_TUNE, -5 }, { 2, Z_IN, 2 }, { 2, W_IN, 8 }, { 2, Z_TIDE, 28 }, { 2, W_TIDE, 45 }, { 2, T_TIDE, 19 }, { 2, T_EBB, 60 }, { 2, W_LENGTH, 30 }, { 2, L_WAVES, 23 }, { 2, L_TRAVEL, -30 },
    { 2, L_SHAPE, LS_TRI }, { 2, K_BY, 20 }, { 2, K_AT, 3 },
    /* the hum is the piece: two kicks a bar, a long room, everything else far off */
    { 3, SW_TEMPO, 84 }, { 3, H_LEVEL, 170 }, { 3, H_FIFTH, 60 }, { 3, H_OCT, 55 }, { 3, H_BEAT, 9 }, { 3, H_DUCK, 65 }, { 3, H_DRIVE, 28 },
    { 3, H_ROOM, 110 }, { 3, H_RISE, 60 }, { 3, H_TUNE, -2 }, { 3, K_HITS, 2 }, { 3, K_LENGTH, 700 }, { 3, K_TONE, 700 }, { 3, K_ROOM, 25 },
    { 3, T_LEVEL, 45 }, { 3, T_ROOM, 120 }, { 3, Z_HITS, 3 }, { 3, Z_LEVEL, 60 }, { 3, Z_ROOM, 120 }, { 3, Z_TUNE, -12 }, { 3, Z_RING, 200 },
    { 3, Z_LENGTH, 220 }, { 3, Z_BY, 18 }, { 3, W_TONE, 160 }, { 3, W_OPENS, 500 }, { 3, W_ROOM, 60 }, { 3, I_ROOM, 120 }, { 3, I_LEVEL, 50 },
    { 3, H_BREATH, 3 }, { 3, H_TIDE, 21 }, { 3, H_EBB, 45 }, { 3, Z_TIDE, 32 }, { 3, W_TIDE, 74 }, { 3, T_TIDE, 27 }, { 3, K_EVERY, 16 }, { 3, K_GONE, 4 }, { 3, R_MTIME, 6500 }, { 3, R_MTONE, 1800 },
    /* only the kick is whole */
    { 4, SW_TEMPO, 112 }, { 4, R_CRUMBLE, 90 }, { 4, R_CTIDE, 14 }, { 4, R_SLIP, 90 }, { 4, R_MUTATE, MU_KEY }, { 4, H_RISE, 12 }, { 4, T_HITS, 7 }, { 4, T_SPLIT, 20 },
    { 4, Z_IN, 0 }, { 4, Z_HITS, 9 }, { 4, Z_HOLD, 9 }, { 4, Z_LENGTH, 130 }, { 4, Z_AT, 1 }, { 4, Z_BY, 17 }, { 4, Z_TUNE, -7 }, { 4, L_SHAPE, LS_JAG },
    { 4, W_IN, 2 }, { 4, W_TIDE, 22 }, { 4, Z_TIDE, 18 }, { 4, Z_EBB, 70 }, { 4, W_TONE, 300 }, { 4, W_BY, 40 }, { 4, K_DRIVE, 22 }, { 4, I_IN, 1 }, { 4, I_BY, 30 },
    /* the page's sound again, but on its way through all the moods */
    { 5, M_WHICH, 0 },
};
int sw_sound(int k, int p)
{
    uint32_t i;
    for (i = 0; i < sizeof SOUND / sizeof SOUND[0]; i++)
        if (SOUND[i].k == k && SOUND[i].p == p)
            return SOUND[i].v;
    return SK_PAR[p].def;
}

/* ----------------------------------------------------------------- numbers --- */
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float log_2(float x)              /* x over 0 */
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}
/* the factor that goes from a to b in n samples. (p_exp2 is a little low just under 0, which would add up) */
static float ratio(float a, float b, float n)
{
    float x = log_2(b / a) / n;
    return 1.0f + x * (0.6931472f + x * 0.2402265f);
}
static float semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static uint32_t ms(float v) { return (uint32_t)(v * (0.001f * P_SR)) + 1u; }
static float hash(uint32_t a, uint32_t b, uint32_t c)   /* 0..1, always the same for the same three */
{
    uint32_t z = (a + 1u) * 2654435761u ^ (b + 1u) * 0x9E3779B1u ^ (c + 1u) * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 16777216.0f);
}

static int in_hz(int p) { return SK_PAR[p].unit[0] == 'H' || p == Z_RING; }
float sw_moved(int p, float v, float by)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi;
    v = in_hz(p) ? v * p_exp2(4.0f * by) : v + by * (hi - lo);   /* four octaves, or the dial */
    return p_clamp(v, lo, hi);
}

int sw_step(int p, int v, int e)
{
    int d = e < 0 ? -1 : 1, n = e * d, wide = SK_PAR[p].hi - SK_PAR[p].lo > 130 && SK_PAR[p].dec != 1 && !(SK_PAR[p].lo < 0);
    while (n-- > 0) {
        int a = v + (d < 0 ? -1 : 0), w = !wide ? 1 : a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        if (SK_PAR[p].dec == 1 && SK_PAR[p].hi > 160)
            w = (a < 0 ? -a : a) < 100 ? 1 : 5;
        v += d * w;
        v = w > 1 ? (d > 0 ? v / w * w : (v + w - 1) / w * w) : v;
    }
    return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
}

/* ------------------------------------------------------------- the pattern --- */
/* the page's own generator, so that round n here is mutation n + 1 there */
static uint32_t mulberry(uint32_t *a)
{
    uint32_t t;
    *a += 0x6D2B79F5u;
    t = (*a ^ *a >> 15) * (1u | *a);
    t = (t + (t ^ t >> 7) * (61u | t)) ^ t;
    return t ^ t >> 14;
}
static void page_round(int32_t n, int32_t *turn, int32_t *hits)
{
    uint32_t a = (uint32_t)n * 7919u + 17u;
    int i;
    *turn = (int32_t)(mulberry(&a) >> 28);
    for (i = 0; i < 6; i++)
        (void)mulberry(&a);
    *hits = 5 + (int32_t)(mulberry(&a) >> 30);
}

static void now_round(sk_core *c, int round)
{
    static const int8_t KEY[6] = { 0, 5, -2, 3, 7, -4 }, GRIP[6] = { 0, 22, -30, 45, -14, 60 };
    static const uint8_t STRIDE[8] = { 16, 15, 16, 14, 16, 13, 16, 12 };   /* how long the buzz's loop is, in columns */
    static const float RING[6] = { 1.0f, 0.52f, 1.37f, 0.74f, 1.86f, 0.37f };
    int32_t t0, h0, t, h, kind = (int32_t)c->eff[R_MUTATE], r;
    float ring, grip;
    c->round = round = round < 0 ? 0 : round > 9999 ? 9999 : round;
    r = round % 6;
    ring = round < 6 ? RING[r] : p_exp2(2.6f * hash((uint32_t)round, 3u, 90u) - 1.6f);   /* after the page's six it finds its own */
    grip = round < 6 ? (float)GRIP[r] : 130.0f * hash((uint32_t)round, 4u, 91u) - 65.0f;
    page_round(0, &t0, &h0);
    page_round(round, &t, &h);
    c->m_turn = kind >= MU_TURN ? t - t0 : 0;
    c->m_hits = kind >= MU_HITS ? h - h0 : 0;
    c->m_ring = kind >= MU_RING ? ring : 1.0f;
    c->m_grip = kind >= MU_RING ? 0.01f * grip : 0.0f;
    c->m_key = kind >= MU_KEY ? KEY[r] : 0;
    c->m_loop = kind >= MU_TURN && round >= 6 ? STRIDE[(int)(8.0f * hash((uint32_t)round, 5u, 92u))] : 16;
}

void sw_round(sk_core *c, int round)
{
    now_round(c, round);
    c->off = c->round - c->cyc;
}

/* where in its tide a voice is at a bar: whole turns, 0 at a moment it is all the way out. A voice's tide starts as it comes in */
static float turns(const sk_core *c, int voice, float at)
{
    const sw_part *q = &SW_PART[voice];
    return voice == SW_HUM ? 0.4f + at / c->eff[H_TIDE] : 0.1125f + (at - c->eff[q->in]) / c->eff[q->tide];
}

/* out for a fifth of the time, all in for another, a slow slope between */
static float swell(float x)
{
    x -= (float)(int)x;
    return p_clamp((0.38f - 0.5f * p_sin((uint32_t)(x * 4294967040.0f) + 0x40000000u)) * 1.25f, 0.0f, 1.0f);
}

static float guest(const sk_core *c, int voice, float at);   /* how much of it the mood lets in */

/* it stays in THE WALL: the piece as it was before there were moods */
static int whole(const sk_core *c) { return (int)c->eff[M_WHICH] == 1; }

/* THE WALL is as the page has it until all six buzzes have been, some eight minutes: whether a voice's n-th time is after that */
static int later(const sk_core *c, int voice, int n) { return whole(c) && (float)n * c->eff[SW_PART[voice].tide] >= 240.0f; }

/* from then on the wall and the pips sit a turn out now and then, never two in a row, and the bars have the room. (Between two turns a sound is as far
 * out as it goes, so nothing is cut) */
static int rests(const sk_core *c, int voice, float x)
{
    uint32_t n = (uint32_t)x;
    return (voice == SW_WALL || voice == SW_PIP) && c->eff[R_MUTATE] >= 1.0f && later(c, voice, (int)n) &&
           hash(n, (uint32_t)voice, 93u) < 0.33f && hash(n - 1u, (uint32_t)voice, 93u) >= 0.33f;
}

float sw_tide(const sk_core *c, int voice, float at)
{
    const sw_part *q = &SW_PART[voice];
    float x;
    if (voice != SW_HUM && at < c->eff[q->in])
        return 0.0f;
    if (q->tide < 0 || c->eff[q->tide] < 1.0f)
        return guest(c, voice, at);
    x = turns(c, voice, at);
    return guest(c, voice, at) * (1.0f - 0.01f * c->eff[q->ebb] * (1.0f - (rests(c, voice, x) ? 0.0f : swell(x))));
}

/* ---------------------------------------------------------------- the moods --- */
const char *const SW_MOOD[SW_MOODS] = { "THE WALL", "DEEP", "WIRE", "BELLS", "ENGINE", "RAIN", "STILL", "MORNING" };

/* what each does to a value: OCT in 12ths of an octave, MUL in % of the dial, ADD in the value's own steps. The kick's columns, its
 * pitch and its level are not here: it is what all the rest goes over */
enum { OCT, MUL, ADD };
static const struct { uint8_t p, how; int16_t by[SW_MOODS]; } BEND[SW_BENT] = {
    /*                 WALL  DEEP  WIRE BELLS ENGIN  RAIN STILL MORNING */
    { H_LEVEL, MUL,   { 0,   15,  -60,    0,    8,  -35,  -20,    5 } },
    { H_FIFTH, ADD,   { 0,  -10,  -25,   30,  -10,   20,   20,   45 } },
    { H_OCT, ADD,     { 0,  -20,   35,   15,  -10,   35,  -10,   45 } },
    { H_BEAT, ADD,    { 0,    0,   14,    5,    0,   22,    2,    9 } },
    { H_BREATH, ADD,  { 0,    4,    0,    2,   11,    0,    3,    5 } },
    { H_DRIVE, ADD,   { 0,    6,    0,    0,   26,    0,    0,    4 } },
    { H_DUCK, ADD,    { 0,   30,    0,    0,   45,    0,   10,   15 } },
    { H_ROOM, ADD,    { 0,  -20,  -45,   20,  -30,    0,   30,   25 } },
    { K_CLICK, ADD,   { 0,  -20,   15,  -15,    0,  -20,  -12,   -5 } },
    { K_TONE, OCT,    { 0,  -16,   10,   -8,   -5,    6,   -8,    0 } },
    { K_LENGTH, MUL,  { 0,   25,  -30,   10,   10,  -10,   20,    0 } },
    { T_TONE, OCT,    { 0,  -18,   14,   -3,  -14,  -12,    6,    3 } },
    { T_LENGTH, MUL,  { 0,   80,  -40,  200,   60,  300,    0,  120 } },
    { T_LEVEL, MUL,   { 0,    0,   45,  -35,   15,   10,  -30,  -15 } },
    { T_SPLIT, ADD,   { 0,    0,   40,    0,    8,   14,    0,    4 } },
    { T_SPREAD, ADD,  { 0,    0,   60,   50,    0,   80,   30,   40 } },
    { T_ROOM, ADD,    { 0,   20,    0,   90,    0,   30,   60,   40 } },
    { Z_RING, OCT,    { 0,  -14,   10,   12,  -17,    6,   -5,   -5 } },
    { Z_TUNE, ADD,    { 0,  -12,    0,   12,  -24,    0,  -12,    0 } },
    { Z_LENGTH, MUL,  { 0,   70,  -62,  -72,  240,  -76,  150,   40 } },
    { Z_LEVEL, MUL,   { 0,   20,    5,  -30,   30,  -25,  -40,  -10 } },
    { Z_LOW, OCT,     { 0,  -20,   14,   12,  -24,   10,  -14,    0 } },
    { Z_HOLD, ADD,    { 0,    0,    4,    0,    6,    0,    0,    0 } },
    { Z_SPREAD, ADD,  { 0,  -50,   30,   20,  -60,   40,    0,   20 } },
    { Z_ROOM, ADD,    { 0,   30,  -12,   95,    0,   45,   95,   55 } },
    { Z_HITS, ADD,    { 0,   -2,    4,   -3,    0,    3,   -5,    0 } },
    { W_TONE, OCT,    { 0,  -20,   12,  -10,  -16,   24,  -14,    4 } },
    { W_OPENS, OCT,   { 0,  -26,    0,  -14,  -24,    6,  -24,    0 } },
    { W_RES, ADD,     { 0,   12,   25,    4,    0,   22,    6,   12 } },
    { W_LENGTH, ADD,  { 0,    0,  -70,    0,    0,  -62,    0,  -30 } },
    { W_LEVEL, MUL,   { 0,   70,  -20,   30,   40,   90,   50,  -10 } },
    { W_WIDTH, ADD,   { 0,   20,   40,   50,  -20,   60,   30,   20 } },
    { W_ROOM, ADD,    { 0,   10,    0,   40,    0,   15,   50,   20 } },
    { W_HITS, ADD,    { 0,    0,   -5,    0,    0,   -6,   -8,   -3 } },
    { I_TUNE, ADD,    { 0,  -12,    7,   -9,  -24,   12,  -12,   -5 } },
    { I_LENGTH, MUL,  { 0,  200,  -40,  900,   60,    0, 1200,  300 } },
    { I_RUN, ADD,     { 0,   -2,    3,    1,   -1,   -1,   -3,    2 } },
    { I_EVERY, ADD,   { 0,    2,   -1,   -1,    2,   -1,    2,    0 } },
    { I_LEVEL, MUL,   { 0,   10,  -20,   20,    0,    0,   30,   10 } },
    { I_ROOM, ADD,    { 0,   60,    0,  120,   20,   50,  150,   90 } },
    { R_MTIME, OCT,   { 0,   12,  -20,   16,   -8,    4,   20,   14 } },
    { R_MTONE, OCT,   { 0,  -24,    0,  -10,  -20,    4,  -16,    0 } },
    { L_WAVES, ADD,   { 0,   -8,   20,   -5,    0,   12,  -11,   -3 } },
    { K_DRIVE, ADD,   { 0,    0,    0,    0,    9,    0,    0,    0 } },
};
static const int8_t KEY[SW_MOODS] = { 0, -2, 0, 3, -5, 0, -4, 5 };
/* the hum's second note: a fifth, a minor third, a fifth, a seventh, a fifth, a fourth, a sixth, a fourth */
static const float CHORD[SW_MOODS] = { 1.5f, 1.1892f, 1.5f, 1.7818f, 1.4983f, 1.3348f, 1.5874f, 1.3348f };
/* who is there: click, buzz, wall, pip */
static const float GUEST[SW_VOICES][SW_MOODS] = {
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 0.55f, 1.0f, 0.45f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 0.0f, 0.4f, 0.4f, 1.0f, 0.55f, 0.5f }, { 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.5f, 1.0f, 1.0f },
};
/* how long the loops of the buzz, the wall and the pips are, in columns */
static const uint8_t LOOP[3][SW_MOODS] = {
    { 16, 16, 15, 13, 16, 14, 16, 11 }, { 16, 16, 16, 16, 16, 9, 16, 12 }, { 16, 16, 7, 13, 16, 11, 16, 14 },
};

int sw_bends(int p)
{
    int i;
    for (i = 0; i < SW_BENT; i++)
        if (BEND[i].p == p)
            return 1;
    return 0;
}

/* the n-th mood: all eight, then all eight in another order. The first time round goes by contrast */
static int mood_at(int n)
{
    static const uint8_t FIRST[SW_MOODS] = { 0, 1, 2, 6, 4, 3, 5, 7 };
    uint8_t o[SW_MOODS], x;
    int i, j, k = n / SW_MOODS, last;
    if (n < SW_MOODS)
        return FIRST[n < 0 ? 0 : n];
    for (last = -1; ; last = o[SW_MOODS - 1], k++) {
        if (last < 0 && k > 0)
            k--;                         /* the round before first: its last one is not to come twice */
        for (i = 0; i < SW_MOODS; i++)
            *(volatile uint8_t *)&o[i] = FIRST[i];
        for (i = SW_MOODS - 1; k > 0 && i > 0; i--) {
            j = (int)(hash((uint32_t)k, (uint32_t)i, 70u) * (float)(i + 1));
            x = o[i];
            o[i] = o[j];
            o[j] = x;
        }
        if (last >= 0)
            break;
    }
    if (o[0] == last) {
        x = o[0];
        o[0] = o[3];
        o[3] = x;
    }
    return o[n % SW_MOODS];
}

/* the mood the n-th really is: the hand's, while that lasts */
static int mood_id(const sk_core *c, int n) { return c->ask && n >= c->ask_n && n <= c->ask_to ? c->ask - 1 : mood_at(n); }

static float mood_from(const sk_core *c, int n)   /* the bar the n-th starts at: no two are as long */
{
    return n <= 0 ? 0.0f : c->eff[M_EVERY] * ((float)n + 0.4f * (hash((uint32_t)n, 5u, 71u) - 0.5f));
}

static int mood_n(const sk_core *c, float at)
{
    int n = (int)(at / c->eff[M_EVERY]);
    if (at < mood_from(c, n))
        n--;
    return at >= mood_from(c, n + 1) ? n + 1 : n;
}

int sw_mood(const sk_core *c)
{
    int w = (int)c->eff[M_WHICH];
    return w ? w - 1 : mood_id(c, c->mood_n);
}

int sw_mood_next(const sk_core *c, int *bar)
{
    if ((int)c->eff[M_WHICH] || c->eff[M_FAR] <= 0.0f)
        return -1;
    *bar = (int)mood_from(c, c->mood_n + 1) + 1;
    if (c->ask && c->mood_n + 1 <= c->ask_to)
        *bar = (int)mood_from(c, c->ask_to + 1) + 1;
    return mood_id(c, (c->ask && c->mood_n + 1 <= c->ask_to ? c->ask_to : c->mood_n) + 1);
}

/* how far over from the mood before a sound is at a bar. They do not go at once: one after another, in another order every time */
static float over(const sk_core *c, int n, int voice, float at)
{
    float x = c->eff[M_CROSS], most = 0.7f * c->eff[M_EVERY], turn = (float)(((uint32_t)(voice + 1) * 3u + (uint32_t)n * 5u) % 7u) * (0.6f / 6.0f);
    if (n <= 0 || (c->ask && n == c->ask_n))
        return 1.0f;                     /* (the hand's is there at once) */
    x = x < most ? x : most;
    return p_clamp(((at - mood_from(c, n)) / x - turn) * 2.5f, 0.0f, 1.0f);
}

/* how much of a voice a mood lets in */
static float guest(const sk_core *c, int voice, float at)
{
    int n, w = (int)c->eff[M_WHICH];
    float far = 0.01f * c->eff[M_FAR], g;
    if (w)
        g = GUEST[voice][w - 1];
    else {
        n = mood_n(c, at);
        g = GUEST[voice][mood_id(c, n)];
        if (n > 0)
            g = mix(GUEST[voice][mood_id(c, n - 1)], g, over(c, n, voice, at));
    }
    return p_clamp(1.0f - (1.0f - g) * far, 0.0f, 1.0f);
}

/* after the first time round each mood comes with a tint of another: fifty-six pairs. -1: none */
static int tint(const sk_core *c, int n)
{
    int m = mood_id(c, n), o;
    if (n < SW_MOODS || m != mood_at(n))
        return -1;
    o = (int)(7.0f * hash((uint32_t)n, 6u, 74u));
    return o >= m ? o + 1 : o;
}

/* row i in the n-th mood: never twice quite as much */
static float bend_of(const sk_core *c, int i, int n, int m, int o)    /* m, o: its mood and its tint, looked up once for all rows */
{
    float x = (float)BEND[i].by[m];
    if ((int)c->eff[M_WHICH])
        return x;
    x *= 0.65f + 0.6f * hash((uint32_t)n, (uint32_t)i, 72u);
    return o < 0 ? x : x + 0.5f * (float)BEND[i].by[o];
}

/* and what a sound brings along from having been away, the how-manieth time */
static float brought(const sk_core *c, int p, int voice)
{
    static const int8_t STEP[8] = { 0, -5, 3, -12, 7, -2, -9, 10 }, LESS[8] = { 0, -5, -3, -7, 0, -2, -4, -9 };
    int n;
    float r;
    if (voice != SW_WALL && voice != SW_PIP && voice != SW_HUM)
        return 0.0f;
    n = c->back[voice];
    if (whole(c) && !later(c, voice, n))
        return 0.0f;
    if (n <= 0 || c->eff[R_MUTATE] < 1.0f)
        return 0.0f;
    r = hash((uint32_t)n, (uint32_t)p, 73u);
    switch (p) {
    case H_FIFTH: return 60.0f * r - 25.0f;
    case H_OCT: return 50.0f * r - 20.0f;
    case W_TONE: return 20.0f * r - 11.0f;
    case W_RES: return 22.0f * r * r;
    case W_LENGTH: return whole(c) ? 0.0f : -65.0f * r * r;      /* THE WALL's wall comes back as full as it was: its breath is half the bite */
    case W_HITS: return whole(c) ? 0.0f : (float)LESS[(int)(8.0f * r)];
    case I_TUNE: return (float)STEP[(int)(8.0f * r)];
    case I_LENGTH: return 300.0f * r * r;
    case I_RUN: return (float)((int)(5.0f * r) - 2);
    default: return 0.0f;
    }
}

int sw_on(const sk_core *c, int voice, int col)
{
    const sw_part *q = &SW_PART[voice];
    int own, k, turn, n = 16;
    if (voice == SW_HUM)
        return 0;
    own = (int)c->eff[q->own];
    if (own)
        return own >> col & 1;
    k = (int)(c->eff[q->hits] + 0.5f);
    /* some loops are not a bar long, and walk over the kick: in THE WALL the buzz's, once the page's six have been; else as the mood says */
    if (whole(c))
        n = voice == SW_BUZZ ? c->m_loop : 16;
    else if (voice >= SW_BUZZ && c->eff[M_FAR] >= 50.0f)
        n = LOOP[voice - SW_BUZZ][sw_mood(c)];
    if (n != 16)
        col = (int)(((c->bars & 0xFFFFu) * 16u + (uint32_t)col) % (uint32_t)n);
    if (voice == SW_PIP)
        return col < k;
    turn = (int)c->eff[q->turn];
    if (voice == SW_BUZZ)                /* (the clicks stay put: they and the kick are the floor) */
        turn += c->m_turn + 16;
    if (voice == SW_BUZZ && k) {
        k += c->m_hits;
        k = k < 1 ? 1 : k > 16 ? 16 : k;
    }
    if (n != 16) {
        k = (k * n + 8) / 16;
        turn %= n;
    }
    return (col + turn) * k % n < k;
}

uint32_t sw_mask(const sk_core *c, int voice)
{
    uint32_t m = 0;
    int i;
    for (i = 0; i < SW_COLS; i++)
        m |= (uint32_t)sw_on(c, voice, i) << i;
    return m;
}

float sw_line(const sk_core *c, float x)
{
    float w = 0.1f * c->eff[L_WAVES] * x, h = 0.01f * c->eff[L_HEIGHT], t;
    uint32_t ph;
    w -= (float)(int)w;
    ph = c->line_ph + (uint32_t)(w * 4294967040.0f);
    t = (float)(ph >> 8) * (1.0f / 16777216.0f);
    switch ((int)c->eff[L_SHAPE]) {
    case LS_TRI: return h * (t < 0.25f ? 4.0f * t : t < 0.75f ? 2.0f - 4.0f * t : 4.0f * t - 4.0f);
    case LS_RAMP: return h * (2.0f * t - 1.0f);
    case LS_STEP: return t < 0.5f ? h : -h;
    case LS_JAG: return h * (2.0f * hash(ph >> 29, 77u, 5u) - 1.0f);
    default: return h * p_sin(ph);
    }
}

/* value p of a voice for a hit in this column: its dial, bent by the line when it hangs on it */
static float bent(const sk_core *c, int voice, int p, int col)
{
    const sw_part *q = &SW_PART[voice];
    float v = c->eff[p], by = 0.01f * c->eff[q->by];
    if (p == Z_RING)
        v = p_clamp(v * c->m_ring, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi);
    if (voice == SW_BUZZ && (int)c->eff[Z_AT] == 0)
        by += c->m_grip;
    if (by == 0.0f || sw_target(voice, (int)c->eff[q->at]) != p)
        return v;
    return sw_moved(p, v, by * sw_line(c, ((float)col + 0.5f) * (1.0f / 16.0f)));
}

/* ------------------------------------------------------------------ values --- */
/* value p is v from now on: what follows from it */
static void apply(sk_core *c, int p, float v)
{
    uint32_t i;
    c->eff[p] = v;
    if (p == SW_TEMPO) {
        float n = P_SR * 15.0f / v;
        c->step_n = (uint32_t)n;
        c->inc = (uint32_t)(P_TURN / n);
    }
    if (p == SW_TEMPO || p == L_TRAVEL) {
        float t = 0.1f * c->eff[L_TRAVEL];
        c->line_inc = t == 0.0f ? 0u : p_pm(P_TURN * (float)SW_CTRL * c->eff[SW_TEMPO] / (P_SR * 240.0f * t));
    }
    if (p == H_RISE)
        c->h_rate = 10.0f / (v * P_SR);
    if (p == R_MUTATE)
        now_round(c, c->round);
    if (p == R_MTIME)
        for (i = 0; i < 4u; i++) {
            static const float LEN[4] = { 1103.0f, 1321.0f, 1543.0f, 1801.0f };
            c->lg[i] = 0.5f * p_exp2(-9.9658f * LEN[i] / (0.5f * P_SR * 0.001f * v));   /* (a half: the lines are mixed four by four) */
        }
    if (p == R_MTONE)
        c->lc = p_op_coef(2.0f * v);     /* (it runs at half the rate) */
    if (p == W_RES)
        p_svf_set(&c->w_lp, 600.0f, 0.1f * v);
}

void sw_loose(sk_core *c)
{
    int p;
    for (p = 0; p < SK_DEEP; p++)        /* hand0 too: or letting go of REC brings back what is over */
        *(volatile uint8_t *)&c->hand[p] = *(volatile uint8_t *)&c->hand0[p] = 0;
}

static void put(sk_core *c, int p, float v)
{
    if (p == M_WHICH && c->val[p] != v)
        sw_loose(c);                     /* another mood to stay in: a new one like any other */
    if (c->val[p] != v)
        c->hand[p] = 1;                  /* the hand's, until the next mood. (sk_init clears them) */
    c->val[p] = v;
    apply(c, p, v);
}

/* once a 16th: every value the moods have a say in goes a little on its way. now: at once */
static void moods(sk_core *c, float at, int now)
{
    int i, v, a, b, m0, m1, o0, o1, n = (int)c->eff[M_WHICH] ? c->mood_n : mood_n(c, at);
    float far = 0.01f * c->eff[M_FAR], t, key;
    if (n != c->mood_n) {                /* a new one: what the hand had held is the mood's again */
        c->mood_n = n;
        sw_loose(c);
    }
    m1 = sw_mood(c);
    o1 = tint(c, n);
    m0 = n > 0 ? mood_id(c, n - 1) : m1;
    o0 = n > 0 ? tint(c, n - 1) : -1;
    for (i = 0; i < SW_BENT; i++) {
        int p = BEND[i].p;
        float x, to, y = c->val[p], lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi;
        v = sw_voice_of(p);
        x = bend_of(c, i, n, m1, o1);
        if (n > 0 && !(int)c->eff[M_WHICH])
            x = mix(bend_of(c, i, n - 1, m0, o0), x, over(c, n, v, at));
        to = (x + brought(c, p, v)) * far;
        if (c->hand[p])
            to = 0.0f;
        x = to - c->bend[i];
        c->bend[i] = now || c->hand[p] || (x < 0.02f && x > -0.02f) ? to : c->bend[i] + 0.06f * x;
        x = c->bend[i];
        if (x != 0.0f) {
            y = BEND[i].how == OCT ? y * p_exp2(x * (1.0f / 12.0f)) : BEND[i].how == MUL ? y * (1.0f + 0.01f * x) : y + x;
            y = p_clamp(y, lo, hi);
        }
        if (y != c->eff[p])
            apply(c, p, y);
    }
    /* the key and the chord change half way over, and slide there */
    if (n > 0 && !(int)c->eff[M_WHICH] && over(c, n, SW_HUM, at) < 0.5f)
        n--;
    a = (int)c->eff[M_WHICH] ? sw_mood(c) : mood_id(c, n);
    b = (int)c->eff[M_WHICH] ? -1 : tint(c, n);     /* the tint brings its chord, and half the time its key */
    key = far >= 0.5f ? (float)KEY[b >= 0 && n & 1 ? b : a] : 0.0f;
    t = far >= 0.5f ? CHORD[b >= 0 ? b : a] : 1.5f;
    if (now) {
        c->key = key;
        c->chord = t;
    } else {
        c->key += p_clamp(key - c->key, -0.05f, 0.05f);     /* a semitone in some 20 sixteenths */
        c->chord += p_clamp(t - c->chord, -0.004f, 0.004f);
    }
}

void sw_grab(sk_core *c, int p)
{
    if (p < 0 || p >= SK_DEEP)
        return;
    c->hand[p] = 1;
    apply(c, p, c->val[p]);
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p >= 0 && p < SK_DEEP)
        put(c, p, p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi));
}

void sk_set(sk_core *c, int k, float v)
{
    if (k >= 0 && k < SK_NK)
        put(c, k, mix((float)SK_PAR[k].lo, (float)SK_PAR[k].hi, p_clamp(v, 0.0f, 1.0f)));
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    static const uint16_t LEN[6] = { 1103, 1321, 1543, 1801, 142, 379 };
    uint32_t i;
    sk_zero(c, sizeof *c);
    for (i = 0; i < 6u; i++) {
        if (i < 4u)
            c->line[i] = mem;
        else
            c->ap[i - 4u] = mem;
        mem += LEN[i];
    }
    c->seed = seed;
    c->k_nz = seed * 77u + 1u;
    c->t_nz = seed * 91u + 5u;
    c->w_nz = seed * 13u + 9u;
    for (i = 0; i < SK_DEEP; i++)
        c->val[i] = c->eff[i] = (float)SK_PAR[i].def;
    for (i = 0; i < SK_DEEP; i++)
        put(c, (int)i, (float)SK_PAR[i].def);
    for (i = 0; i < SW_VOICES; i++)
        c->solo[i] = c->solo_t[i] = c->out[i] = c->out_t[i] = 1.0f;
    c->h_ph[0] = 0x60000000u;            /* so that no beat finds it upside down under the kick's tail */
    c->h_f = c->h_to = 55.0f;
    c->k_n = 1u << 30;
    c->z_n = c->z_len = c->w_n = c->w_len = 1u;
    p_svf_set(&c->k_hp, 2000.0f, 1.12f);
    p_svf_set(&c->t_hp, 3000.0f, 1.12f);
    p_svf_set(&c->z_hp, 150.0f, 1.12f);
    for (i = 0; i < SK_DEEP; i++)
        c->hand[i] = c->hand0[i] = 0;
    c->chord = 1.5f;
    c->h5 = 0.01f * c->eff[H_FIFTH];
    c->h8 = 0.01f * c->eff[H_OCT];
    c->hd = 0.1f * c->eff[H_DRIVE];
    c->gain = 1.0f;
    c->fresh = 1;
    c->s = 15;
    c->ph = 0u - c->inc;
}

/* ------------------------------------------------------------------ strikes --- */
static float root(const sk_core *c) { return 110.0f * semis(c->eff[H_TUNE] + (float)c->m_key + c->key); }

/* where a hit sits between the speakers: pan -1..1, as much power everywhere */
static void pan(float p, float *l, float *r)
{
    uint32_t q = (uint32_t)((p_clamp(p, -1.0f, 1.0f) + 1.0f) * 536870912.0f);
    *l = 1.4142f * p_sin(0x40000000u - q);   /* (1.41: a voice in the middle is as loud as one that has no pan) */
    *r = 1.4142f * p_sin(q);
}

static void strike(sk_core *c, int v, int col, float late, float in)   /* in: how far in it is */
{
    sw_hit *h = &c->hit[v][col];
    float place = (float)col * (1.0f / 7.5f) - 1.0f, a, b, n, fill = 0.01f * c->eff[R_FILL];
    float lv = v == SW_KICK ? 1.0f : in * (1.0f - fill) + (0.3f + 0.7f * in) * fill;   /* what comes column by column is there at once, if low */
    h->x = late;
    c->at[v] = (uint8_t)col;
    switch (v) {
    case SW_KICK:
        a = bent(c, v, K_TOP, col);
        b = bent(c, v, K_REST, col);
        h->a = a;
        c->k_rest = c->k_last;           /* what is cut off fades instead, in 2 ms */
        c->k_ph = 0;
        c->k_n = 0;
        c->k_f = a;
        c->k_drop = ms(c->eff[K_DROP]);
        c->k_m = ratio(a, b, (float)c->k_drop);
        c->k_a = 1.45f * 0.01f * c->eff[K_LEVEL];
        c->k_e = 1.0f;
        c->k_d = p_fall(0.001f / 6.96f * bent(c, v, K_LENGTH, col));
        c->k_c = 0.000105f * c->eff[K_LEVEL] * bent(c, v, K_CLICK, col);
        c->k_cd = p_fall(0.0001f / 6.2f * c->eff[K_CLEN]);
        c->k_dr = 0.1f * c->eff[K_DRIVE];
        p_svf_set(&c->k_hp, bent(c, v, K_TONE, col), 1.12f);
        c->h_duck = 1.0f;
        break;
    case SW_CLICK:
        h->a = a = bent(c, v, T_TONE, col);
        p_svf_set(&c->t_hp, a, 1.12f);
        c->t_e = lv * 0.25f * 0.01f * bent(c, v, T_LEVEL, col);
        c->t_d = p_fall(0.0001f / 5.5f * bent(c, v, T_LENGTH, col));
        pan(place * 0.01f * bent(c, v, T_SPREAD, col), &c->t_l, &c->t_r);
        break;
    case SW_BUZZ:
        a = root(c) * semis(bent(c, v, Z_TUNE, col) + ((c->bars & 7u) >= 4u ? c->eff[Z_STEP] : 0.0f));
        b = 0.01f * bent(c, v, Z_RING, col);
        n = 0.01f * bent(c, v, Z_LENGTH, col);
        h->a = a;
        h->b = b;
        h->len = n;
        c->z_ph = c->z_rp = 0;
        c->z_i = p_hz(a);
        c->z_ri = p_hz(a * b);
        c->z_n = 0;
        c->z_h = 0;
        c->z_len = (uint32_t)(n * (float)c->step_n) + 8u;
        c->z_flat = c->z_len - (c->z_len >> 3);
        c->z_dn = 1.0f / (float)(c->z_len - c->z_flat);
        c->z_a = lv * 0.07f * 0.01f * bent(c, v, Z_LEVEL, col);
        p_svf_set(&c->z_hp, bent(c, v, Z_LOW, col), 1.12f);
        pan(0.5f * 0.01f * c->eff[Z_SPREAD] * place, &c->z_l, &c->z_r);
        break;
    case SW_WALL:
        a = bent(c, v, W_TONE, col) + c->eff[W_OPENS] * in;
        h->a = a;
        n = 0.01f * bent(c, v, W_LENGTH, col) * (1.0f - 0.8f * c->crumble * hash(c->bars, (uint32_t)col, 31u));
        h->len = n;
        p_svf_set(&c->w_lp, a, 0.1f * bent(c, v, W_RES, col));
        b = col % 4 == 0 ? 0.12f : col & 1 ? 0.05f : 0.08f;
        c->w_a = p_clamp(0.08f + (b - 0.08f) * 0.01f * c->eff[W_ACCENT], 0.0f, 1.0f) * in * 0.01f * bent(c, v, W_LEVEL, col);
        c->w_n = 0;
        c->w_len = (uint32_t)(n * (float)c->step_n) + 8u;
        c->w_flat = c->w_len - c->w_len / 5u;
        c->w_dn = 1.0f / (float)(c->w_len - c->w_flat);
        pan((col & 1 ? 0.01f : -0.01f) * bent(c, v, W_WIDTH, col), &c->w_l, &c->w_r);
        break;
    case SW_PIP:
        h->a = a = root(c) * semis(bent(c, v, I_TUNE, col));
        c->i_ph = 0;
        c->i_i = p_hz(a);
        c->i_at = 0.0f;
        c->i_e = lv * 0.06f * 0.01f * bent(c, v, I_LEVEL, col);
        c->i_d = p_fall(0.001f / 4.1f * bent(c, v, I_LENGTH, col));
        break;
    default:
        break;
    }
}

void sw_mood_go(sk_core *c, int mood)
{
    int v, far;
    if (mood < 0 || mood >= SW_MOODS)
        return;
    c->mood_n = mood_n(c, (float)c->place);
    c->ask = mood + 1;
    c->ask_n = c->mood_n;
    far = (float)c->place + 0.5f * c->eff[M_EVERY] > mood_from(c, c->mood_n + 1);
    c->ask_to = c->mood_n + far;         /* half as long as any other at the least */
    sw_loose(c);
    for (v = SW_BUZZ; v < SW_VOICES; v++)    /* and who is at home there comes in, whatever its tide */
        if (GUEST[v][mood] >= 0.9f)
            sw_touch(c, v);
        else
            c->touch[v] = 0;
}

void sw_touch(sk_core *c, int voice)
{
    if (voice >= 0 && voice < SW_VOICES)
        c->touch[voice] = 8 * SW_COLS;
}

void sw_strike(sk_core *c, int voice, int col)
{
    sw_touch(c, voice);
    strike(c, voice, col & 15, 0.0f, 1.0f);
}

void sw_fade(sk_core *c, uint32_t mask)
{
    int v;
    for (v = 0; v < SW_VOICES; v++)
        c->out_t[v] = mask >> v & 1u ? 0.0f : 1.0f;
}

void sw_heard(sk_core *c, uint32_t mask)
{
    int v;
    for (v = 0; v < SW_VOICES; v++)
        c->solo_t[v] = mask >> v & 1u ? 1.0f : 0.0f;
}

int sw_voice_of(int p)
{
    int v, i;
    for (v = SW_HUM; v < SW_VOICES; v++)  /* by its name: "buzz.ring" */
        for (i = 0; SK_PAR[p].name[i] && SK_PAR[p].name[i] == SK_PAR[SW_PART[v].level].name[i]; i++)
            if (SK_PAR[p].name[i] == '.')
                return v;
    return -1;
}

void sw_alone(sk_core *c, int p)
{
    int v = sw_voice_of(p);
    sw_heard(c, v < 0 ? (1u << SW_VOICES) - 1u : 1u << v);
    if (v >= 0)
        apply(c, M_WHICH, 1.0f);         /* in a mood that leaves it out nothing of it would tell */
    /* and at a bar where it tells: a tide's two ends differ while the slowest is out, an ebb's while it is out, the changes after one */
    if (v >= 0 && p == SW_PART[v].tide)
        sw_jump(c, v == SW_HUM ? 153 : SK_PAR[SW_PART[v].in].def + 227);
    else if (v >= 0 && p == SW_PART[v].ebb)
        sw_jump(c, v == SW_HUM ? 20 : SK_PAR[SW_PART[v].in].def + 36);
    else if (v == SW_PIP)
        sw_jump(c, 14);
    else if (p == R_MUTATE)
        sw_jump(c, 56);
    else if (p == M_FAR || p == M_CROSS || p == M_EVERY) {
        apply(c, M_WHICH, 0.0f);
        sw_jump(c, 96);
    }
}

void sw_hold(sk_core *c, int on) { c->hold = (uint8_t)on; }

void sw_break(sk_core *c, int on)
{
    int p;
    for (p = 0; p < SK_DEEP; p++)        /* what was the mood's before is the mood's again after */
        if (on)
            *(volatile uint8_t *)&c->hand0[p] = c->hand[p];
        else if (c->brk)
            *(volatile uint8_t *)&c->hand[p] = c->hand0[p];
    if (on) {
        c->brk = 1;
        c->brk_off = 0;
    } else if (c->brk)
        c->brk_off = 1;                  /* with the next beat */
}

void sw_jump(sk_core *c, int bar)
{
    c->place = bar < 0 ? 0 : bar > 99999 ? 99999 : bar;
    c->bars = (uint32_t)c->place;
    moods(c, (float)c->place, 1);
}

/* ------------------------------------------------------------------ a 16th --- */
static void on_step(sk_core *c)
{
    int v, every = (int)c->eff[K_EVERY], cyc, gone;
    float cr, at;
    c->s = (c->s + 1u) & 15u;
    if (!c->s) {
        if (!c->fresh) {
            c->bars++;
            if (!c->hold)
                c->place++;
        }
        c->fresh = 0;
    }
    at = (float)c->place + (float)c->s * (1.0f / 16.0f);
    if (c->brk_off && !(c->s & 3u))
        c->brk = c->brk_off = 0;
    c->br = c->brk ? p_clamp(c->br + 1.0f / 32.0f, 0.0f, 1.0f) : 0.0f;

    /* the tides. While the buzz is out it becomes the next one */
    cyc = at < c->eff[Z_IN] ? 0 : c->eff[Z_TIDE] < 1.0f ? (int)(at - c->eff[Z_IN]) / 32 : (int)turns(c, SW_BUZZ, at);
    if (cyc != c->cyc) {
        c->cyc = cyc;
        now_round(c, cyc + c->off);
    }
    for (v = 0; v < SW_VOICES; v++)      /* the others too come back as something else */
        c->back[v] = SW_PART[v].tide < 0 || c->eff[SW_PART[v].tide] < 1.0f || (v != SW_HUM && at < c->eff[SW_PART[v].in]) ? 0 : (int)turns(c, v, at);
    moods(c, at, 0);
    for (v = 0; v < SW_VOICES; v++) {
        float t = sw_tide(c, v, at), n = c->eff[R_FADE] * 16.0f;
        c->touch[v] -= c->touch[v] > 0;
        c->up[v] = p_clamp(c->up[v] + (c->touch[v] ? 1.0f / 8.0f : -1.0f / 64.0f), 0.0f, 1.0f);
        t = c->up[v] > t ? c->up[v] : t;
        c->tide[v] = c->br > t && v != SW_PIP ? c->br : t;
        n = n < 1.0f ? 1.0f : 1.0f / n;  /* ARP: out and in by the bar */
        c->out[v] = p_clamp(c->out[v] + (c->out_t[v] > c->out[v] ? n : -n), 0.0f, 1.0f);
    }
    cr = 0.01f * c->eff[R_CRUMBLE];
    if (c->eff[R_CTIDE] >= 1.0f)         /* whole to begin with */
        cr *= swell(at / c->eff[R_CTIDE]);
    c->crumble = cr = cr > c->br ? cr : c->br;
    gone = c->brk || (!c->hold && c->place % every == every - 1 && (int)c->s >= 16 - 4 * (int)c->eff[K_GONE] && c->place >= every - 1);

    for (v = SW_KICK; v < SW_VOICES; v++) {
        uint32_t s = c->s;
        float late = 0.0f, t = c->tide[v];
        float loose = v == SW_PIP || v == SW_WALL ? 0.0f : 1.0f - t;
        int n = 1;
        if (!sw_on(c, v, (int)s) || t <= 0.0f || (v == SW_KICK && gone))
            continue;
        if (v != SW_KICK && v != SW_PIP && v != SW_WALL && t < 1.0f && hash((uint32_t)c->round, s, (uint32_t)v) > 1.0f - 0.01f * c->eff[R_FILL] * (1.0f - t))
            continue;                    /* the columns that come first are the last to go */
        if (v == SW_PIP && c->bars % (uint32_t)(c->eff[I_EVERY] + 0.5f))
            continue;
        if (v == SW_CLICK && hash(c->bars + c->seed, s, 7u) < 0.01f * bent(c, v, T_SPLIT, (int)s))
            n = 2 + (int)(2.99f * hash(c->bars, s, 8u));
        if (cr > 0.0f && v != SW_KICK && v != SW_PIP) {   /* it comes apart, but the kick and the pips keep the time */
            if (v != SW_WALL && hash((uint32_t)c->round, s, (uint32_t)v + 60u) < 0.65f * cr)
                continue;                /* this column is gone, until it mends */
            if (v != SW_WALL && hash(c->bars, s, (uint32_t)v + 40u) < 0.45f * cr)
                n = 2 + (int)(2.99f * hash(c->bars, s, 9u));
        }
        if (v != SW_KICK && v != SW_PIP) {   /* each column has its own place off the grid, the same each bar, and slides to its line */
            loose = loose > cr ? loose : cr;
            late = 0.01f * c->eff[R_SLIP] * loose * hash((uint32_t)c->round, s, (uint32_t)v + 20u);
        }
        c->due[v].wait = (uint32_t)(late * (float)c->step_n) + 1u;
        c->due[v].n = (uint8_t)n;
        c->due[v].col = (uint8_t)s;
        c->due[v].gap = c->step_n / (uint32_t)n;
    }
}

/* ------------------------------------------------------------- a control tick --- */
/* what the page's two compressors do to a level x dB: how far down, dB (a soft one from -16, a hard one from -3) */
static float soft_down(float x)
{
    float o = x + 16.0f;
    return o <= 0.0f ? 0.0f : o < 30.0f ? 0.0125f * o * o : 11.25f + 0.75f * (o - 30.0f);
}

static void tick(sk_core *c)
{
    static const float NORM[SW_VOICES] = { 1.0f, 1.0f / 1.9f, 1.0f / 0.18f, 1.0f / 0.07f, 1.0f / 0.1f, 1.0f / 0.055f };
    static const float FALL[SW_VOICES] = { 1.0f, 0.9945f, 0.991f, 0.9870f, 0.984f, 0.986f };
    int v, i;
    float x, t, sq = 0.01f * c->eff[R_SQUEEZE];
    c->line_ph += c->line_inc;
    c->h_to = 0.5f * root(c);
    c->h_f += (c->h_to - c->h_f) * 0.004f;   /* a key change slides, some 0.2 s */
    c->h5 += (0.01f * c->eff[H_FIFTH] - c->h5) * 0.01f;
    c->h8 += (0.01f * c->eff[H_OCT] - c->h8) * 0.01f;
    c->hd += (0.1f * c->eff[H_DRIVE] - c->hd) * 0.01f;
    c->h_two += ((c->eff[H_BREATH] > 0.0f ? 1.0f : 0.0f) - c->h_two) * 0.01f;
    c->h_lev += (0.225f * 0.01f * c->eff[H_LEVEL] * c->tide[SW_HUM] - c->h_lev) * 0.03f;
    /* the squeeze: down in 3 ms and 1 ms, back in 200 and 80 */
    x = c->pk > 1e-4f ? 6.0206f * log_2(c->pk) : -80.0f;
    c->pk = 0.0f;
    t = soft_down(x);
    c->g1 += (t - c->g1) * (t > c->g1 ? 0.21f : 0.0036f);
    t = x - c->g1 + 1.9f + 3.0f;
    t = t > 0.0f ? 0.45f * t : 0.0f;
    c->g2 += (t - c->g2) * (t > c->g2 ? 0.5f : 0.009f);
    t = p_exp2((3.6f - sq * (c->g1 + c->g2)) * (1.0f / 6.0206f)) * 0.85f;
    c->gain_i = (t - c->gain) * (1.0f / (float)SW_CTRL);
    /* what the screen shows: how loud each column's sound is, as it is heard */
    for (v = SW_KICK; v < SW_VOICES; v++) {
        for (i = 0; i < SW_COLS; i++)
            c->glow[v][i] = p_tidy(c->glow[v][i] * FALL[v]);
        x = p_clamp(c->top[v] * NORM[v], 0.0f, 1.6f);
        if (x > c->glow[v][c->at[v]])
            c->glow[v][c->at[v]] = x;
        c->top[v] = 0.0f;
    }
    c->hum_now = c->h_env * c->h_lev * c->solo[SW_HUM];
}

/* ------------------------------------------------------------------- voices --- */
static float driven(float d, float x)    /* d 1: as it is; more: into the clip, as loud */
{
    float w = d - 1.0f, y;
    if (w <= 0.0f)
        return x;
    y = p_soft(d * x);
    return w < 1.0f ? x + (y - x) * w : y;
}

static float hum(sk_core *c)
{
    float y, d;
    c->h_env = c->h_env + c->h_rate < 1.0f ? c->h_env + c->h_rate : 1.0f;
    c->h_ph[0] += p_hz(c->h_f);
    c->h_ph[1] += p_hz(c->chord * c->h_f);
    c->h_ph[2] += p_hz((2.0f + 0.001f * c->eff[H_BEAT]) * c->h_f);
    c->h_ph[3] += p_hz(c->h_f + 0.1f * c->eff[H_BREATH]);
    y = p_sin(c->h_ph[0]) * (1.0f - 0.25f * c->h_two) + 0.55f * c->h_two * p_sin(c->h_ph[3]) + c->h5 * p_sin(c->h_ph[1]) + c->h8 * p_sin(c->h_ph[2]);
    d = c->hd;
    y = driven(d, y);
    c->h_duck *= 0.99984f;               /* back in some 140 ms */
    return y * c->h_env * c->h_lev * (1.0f - 0.01f * c->eff[H_DUCK] * c->h_duck);
}

static float kick(sk_core *c)
{
    float y = 0.0f, n;
    if (c->k_n < 1u << 30) {
        c->k_n++;
        if (c->k_n < c->k_drop)
            c->k_f *= c->k_m;
        c->k_ph += p_hz(c->k_f);
        y = p_sin(c->k_ph) * c->k_e * (c->k_n < 88u ? (float)c->k_n * (1.0f / 88.0f) : 1.0f);
        c->k_e *= c->k_d;
        n = p_svf_run(&c->k_hps, &c->k_hp, p_noise(&c->k_nz)).hp * c->k_c;
        c->k_c *= c->k_cd;
        y = driven(c->k_dr, y) * c->k_a + n;
        if (c->k_e < 1e-5f && c->k_c < 1e-5f)
            c->k_n = 1u << 30;
    }
    if (c->k_rest != 0.0f) {
        y += c->k_rest;
        c->k_rest *= 0.95f;
        if (c->k_rest < 1e-5f && c->k_rest > -1e-5f)
            c->k_rest = 0.0f;
    }
    return c->k_last = y;
}

static float click(sk_core *c)
{
    float y;
    if (c->t_e < 1e-6f)
        return 0.0f;
    y = p_svf_run(&c->t_hps, &c->t_hp, p_noise(&c->t_nz)).hp * c->t_e;
    c->t_e *= c->t_d;
    return y;
}

/* a square's edge, rounded over a sample to each side (polyBLEP) */
static float edge(uint32_t ph, uint32_t inc)
{
    float t;
    if (ph < inc) {
        t = (float)ph / (float)inc;
        return t + t - t * t - 1.0f;
    }
    if (ph > 0u - inc) {
        t = -(float)(0u - ph) / (float)inc;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

static float buzz(sk_core *c)
{
    float y, a;
    if (c->z_n >= c->z_len)
        return 0.0f;
    if (!c->z_h) {
        y = (c->z_ph < 0x80000000u ? 1.0f : -1.0f) + edge(c->z_ph, c->z_i) - edge(c->z_ph + 0x80000000u, c->z_i);
        c->z_x = y * p_sin(c->z_rp);
        c->z_h = (uint32_t)(c->eff[Z_HOLD] + 0.5f);
    }
    c->z_h--;
    c->z_ph += c->z_i;
    c->z_rp += c->z_ri;
    a = c->z_n > c->z_flat ? c->z_a * (float)(c->z_len - c->z_n) * c->z_dn : c->z_a;
    c->z_n++;
    return p_svf_run(&c->z_hps, &c->z_hp, c->z_x).hp * a;
}

static float wall(sk_core *c)
{
    float a;
    if (c->w_n >= c->w_len)
        return 0.0f;
    a = c->w_n > c->w_flat ? c->w_a * (float)(c->w_len - c->w_n) * c->w_dn : c->w_a;
    c->w_n++;
    return p_svf_run(&c->w_lps, &c->w_lp, p_noise(&c->w_nz)).lp * a;
}

static float pip(sk_core *c)
{
    float y;
    if (c->i_e < 1e-6f)
        return 0.0f;
    c->i_ph += c->i_i;
    if (c->i_at < 1.0f)
        c->i_at += 1.0f / 44.0f;
    y = p_sin(c->i_ph) * c->i_e * c->i_at;
    c->i_e *= c->i_d;
    return y;
}

/* four lines that feed each other, after two all-passes; every other sample */
static void room(sk_core *c)
{
    static const uint16_t LEN[4] = { 1103, 1321, 1543, 1801 }, AP[2] = { 142, 379 };
    float x = p_tidy(0.5f * c->rin), y[4], sum = 0.0f;
    int i;
    c->rin = 0.0f;
    for (i = 0; i < 2; i++) {
        float *m = &c->ap[i][c->aw[i]], d = *m;
        x = x - 0.6f * d;
        *m = p_tidy(x);
        x = d + 0.6f * x;
        c->aw[i] = c->aw[i] + 1u < AP[i] ? c->aw[i] + 1u : 0u;
    }
    for (i = 0; i < 4; i++) {
        c->ld[i] = p_tidy(c->ld[i] + c->lc * (c->line[i][c->lw[i]] - c->ld[i]));
        y[i] = c->ld[i];
        sum += y[i];
    }
    for (i = 0; i < 4; i++) {            /* a Householder mix: each line less half of all */
        c->line[i][c->lw[i]] = p_tidy(x + 2.0f * c->lg[i] * (y[i] - 0.5f * sum));
        c->lw[i] = c->lw[i] + 1u < LEN[i] ? c->lw[i] + 1u : 0u;
    }
    c->rl1 = c->rl;
    c->rr1 = c->rr;
    c->rl = y[0] - y[2] + 0.5f * y[3];
    c->rr = y[1] - y[3] + 0.5f * y[2];
}

/* straight up to 0.7, then bent: never over 0.98 */
static float ceiling(float x)
{
    float a = x < 0.0f ? -x : x;
    if (a > 0.7f)
        a = 0.7f + 0.28f * p_soft((a - 0.7f) * (1.0f / 0.28f));
    return x < 0.0f ? -a : a;
}

static float size_of(float x) { return x < 0.0f ? -x : x; }

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    int v;
    for (i = 0; i < n; i++) {
        float y[SW_VOICES], l, r, a, wl, wr;
        c->ph += c->inc;
        if (c->ph < c->inc)
            on_step(c);
        for (v = SW_KICK; v < SW_VOICES; v++)
            if (c->due[v].wait && !--c->due[v].wait) {
                strike(c, v, c->due[v].col, 1.0f - (float)((0u - c->ph) >> 8) * (1.0f / 16777216.0f), c->tide[v]);
                if (--c->due[v].n)
                    c->due[v].wait = c->due[v].gap;
            }
        if (!c->ct)
            tick(c);
        c->ct = c->ct + 1u < SW_CTRL ? c->ct + 1u : 0u;

        y[SW_HUM] = hum(c);
        y[SW_KICK] = kick(c);
        y[SW_CLICK] = click(c);
        y[SW_BUZZ] = buzz(c);
        y[SW_WALL] = wall(c);
        y[SW_PIP] = pip(c);
        for (v = 0; v < SW_VOICES; v++) {
            c->solo[v] += (c->solo_t[v] * c->out[v] - c->solo[v]) * 0.0025f;
            y[v] *= c->solo[v];
            a = size_of(y[v]);
            c->top[v] = a > c->top[v] ? a : c->top[v];
            c->rin += 0.01f * c->eff[SW_PART[v].room] * y[v];
        }
        if (c->odd)
            room(c);
        wl = c->odd ? c->rl1 : 0.5f * (c->rl1 + c->rl);   /* (half the rate, joined by straight lines) */
        wr = c->odd ? c->rr1 : 0.5f * (c->rr1 + c->rr);
        c->odd ^= 1u;
        l = y[SW_HUM] + y[SW_KICK] + y[SW_PIP];
        r = l;
        l += c->t_l * y[SW_CLICK] + c->z_l * y[SW_BUZZ] + c->w_l * y[SW_WALL] + 0.34f * wl;
        r += c->t_r * y[SW_CLICK] + c->z_r * y[SW_BUZZ] + c->w_r * y[SW_WALL] + 0.34f * wr;
        a = size_of(l) > size_of(r) ? size_of(l) : size_of(r);
        c->pk = a > c->pk ? a : c->pk;
        c->gain += c->gain_i;
        lr[2u * i] = ceiling(c->gain * l);
        lr[2u * i + 1u] = ceiling(c->gain * r);
    }
}

int sk_step(const sk_core *c) { return (int)c->s; }
