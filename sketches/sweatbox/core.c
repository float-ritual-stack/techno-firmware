/* SPDX-License-Identifier: MPL-2.0 */
/* SWEATBOX's sound core. See core.h. The dials' table, the log, the ratio and the room come from sketches/sinewall/core.c. */
#include "core.h"

static const float TIDE_FROM[SB_VOICES] = { 0.0f, 0.0f, 0.24f, 0.12f, 0.02f, 0.3f };   /* where in its tide each starts */

const char *const SK_KNOB[] = { "TEMPO", "HIT", "RING", "ROOM" };
const float SK_DEF[] = { 0.5f, 0.6699f, 0.28205f, 0.5f };

#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define LEVEL(n) { n, "%", "HOW LOUD IT IS", 0, 200, 100, 0, FREE }
#define TIDE(n, d) { n, "bars", "HOW LONG IT TAKES TO COME IN, GO OUT AND COME AGAIN. 0: IT STAYS", 0, 128, (d), 0, FREE }
const sk_par SK_PAR[SK_DEEP] = {
    { "tempo", "BPM", "HOW FAST IT ALL GOES", 84, 160, 122, 0, FREE },
    { "metal.hit", "Hz", "WHAT YOU HIT IT WITH. LOW: A FIST. HIGH: A WRENCH", 60, 4000, 1000, 0, FREE },
    { "metal.ring", "%", "HOW LONG THE METAL RINGS", 10, 400, 120, 0, FREE },
    { "room.level", "%", "HOW MUCH OF THE WAREHOUSE YOU HEAR", 0, 200, 100, 0, FREE },

    LEVEL("metal.level"),
    { "metal.tune", "st", "ALL THE METAL, BIGGER OR SMALLER", -12, 24, 0, 0, FREE },
    { "metal.rattle", "%", "LOOSE SCREWS. SHEETS AND DUCTS BUZZ MOST", 0, 200, 60, 0, FREE },
    { "metal.spread", "%", "THE WALL FROM LEFT TO RIGHT, AS THE KEYS GO", 0, 100, 70, 0, FREE },
    { "metal.shudder", "%", "HOW HARD THE TRACK SHAKES WHAT YOU JUST HIT", 0, 200, 80, 0, FREE },

    { "back.bangs", "", "HOW MANY BANGS BRING THE BEAT BACK", 2, 96, 24, 0, FREE },
    { "back.wait", "bars", "NOBODY BANGS THIS LONG: IT COMES BACK ANYWAY", 1, 32, 4, 0, FREE },
    { "back.rest", "bars", "AFTER THE KICK: HOW SLOWLY ALL THE REST COMES IN", 0, 32, 6, 0, FREE },
    { "back.stays", "bars", "HOW LONG THE CROWD GOES ON OVER THE BEAT", 0, 64, 12, 0, FREE },

    { "crowd.level", "%", "HOW LOUD THE CROWD IS", 0, 200, 100, 0, FREE },
    { "crowd.people", "%", "HOW MANY JOIN IN ON EACH BANG", 0, 100, 60, 0, NEEDS(O_LEVEL, 0, 100) },
    { "crowd.loose", "%", "HOW FAR OFF THE BEAT THEY ARE. THEY TIGHTEN UP", 0, 100, 55, 0, NEEDS(O_LEVEL, 0, 100) },
    { "crowd.stomp", "%", "FEET ON THE FLOOR, FROM HALF WAY ON", 0, 200, 100, 0, NEEDS(O_LEVEL, 0, 100) },

    LEVEL("kick.level"),
    { "kick.top", "Hz", "WHERE THE KICK FALLS FROM", 50, 800, 170, 0, FREE },
    { "kick.rest", "Hz", "WHERE IT LANDS", 30, 90, 46, 0, FREE },
    { "kick.drop", "ms", "HOW LONG IT TAKES TO FALL", 5, 300, 60, 0, FREE },
    { "kick.length", "ms", "HOW LONG UNTIL IT IS GONE", 60, 900, 330, 0, FREE },
    { "kick.click", "%", "THE KNOCK ON THE FRONT", 0, 200, 55, 0, FREE },
    { "kick.click-tone", "Hz", "THE KNOCK'S COLOUR", 200, 6000, 1300, 0, NEEDS(K_CLICK, 0, 150) },
    { "kick.drive", "x", "HOW HARD IT IS PUSHED", 10, 80, 16, 1, FREE },

    LEVEL("bass.level"),
    { "bass.line", "", "WHICH LINE IT PLAYS. IT KEEPS TO IT", 1, SB_BASSLINES, 1, 0, FREE },
    { "bass.length", "%", "HOW MUCH OF A 16TH EACH NOTE FILLS", 20, 400, 130, 0, FREE },
    { "bass.tone", "Hz", "HOW BRIGHT IT IS", 60, 1500, 190, 0, FREE },
    { "bass.drive", "x", "HOW DIRTY IT IS", 10, 100, 22, 1, FREE },
    { "bass.breathe", "%", "IT OPENS AND SHUTS, SLOWLY, OVER 13 BARS", 0, 100, 40, 0, FREE },

    LEVEL("tick.level"),
    { "tick.tone", "Hz", "DUST, OR A SHAKER", 500, 9000, 2700, 0, FREE },
    { "tick.length", "ms", "A TICK, OR A HISS", 5, 400, 42, 0, FREE },
    { "tick.ghosts", "%", "THE SMALL ONES BETWEEN", 0, 100, 35, 0, FREE },

    LEVEL("drip.level"),
    { "drip.tune", "st", "HOW HIGH THE DRIP IS", -24, 24, 0, 0, FREE },
    { "drip.tone", "Hz", "HOW FAR IT OPENS", 80, 3000, 520, 0, FREE },
    { "drip.reso", "", "HOW WET IT IS", 5, 120, 28, 1, FREE },
    { "drip.length", "ms", "HOW LONG EACH ONE IS", 20, 600, 110, 0, FREE },
    { "drip.loop", "16ths", "ITS LOOP. NOT 16: IT SLIDES OVER THE KICK", 3, 32, 11, 0, FREE },
    { "drip.echo", "%", "HOW MUCH OF IT GOES INTO THE ECHO", 0, 200, 70, 0, FREE },
    { "drip.again", "%", "HOW OFTEN THE ECHO COMES ROUND", 0, 92, 58, 0, NEEDS(D_ECHO, 0, 120) },

    LEVEL("knock.level"),
    { "knock.loop", "16ths", "THE PIPE IN THE BACK: ITS LOOP", 3, 32, 14, 0, FREE },
    { "knock.where", "", "WHICH KEY'S METAL IT KNOCKS ON", 1, 16, 7, 0, FREE },

    LEVEL("drone.level"),
    { "drone.tone", "Hz", "HOW MUCH LIGHT IS IN IT", 60, 2000, 260, 0, FREE },
    { "drone.beat", "Hz", "ITS TWO HALVES, THIS FAR APART: IT THROBS", 0, 80, 6, 1, FREE },
    { "drone.fifth", "%", "THE FIFTH IN IT", 0, 100, 35, 0, FREE },

    TIDE("tick.tide", 44), TIDE("drip.tide", 58), TIDE("knock.tide", 38), TIDE("drone.tide", 74),

    { "room.time", "ms", "HOW LONG THE WAREHOUSE RINGS", 300, 9000, 2900, 0, FREE },
    { "room.tone", "Hz", "BLACK PLASTIC ON THE WALLS, OR NONE", 200, 8000, 1700, 0, FREE },
    { "room.hum", "%", "THE MAINS. YOU HEAR IT WHEN ALL ELSE IS CUT", 0, 200, 100, 0, FREE },
    { "room.air", "%", "THE AC, STILL RUNNING", 0, 200, 100, 0, FREE },

    { "key", "st", "THE KEY: BASS, DRIP AND DRONE", -7, 7, 0, 0, FREE },
    { "swing", "%", "50 IS STRAIGHT. THE KICK NEVER SWINGS", 50, 72, 55, 0, FREE },
    { "push", "%", "HOW FAR THE KICK PUSHES ALL THE REST DOWN", 0, 100, 45, 0, FREE },
    { "dirt", "x", "THE WHOLE THING, HOTTER", 10, 60, 13, 1, FREE },
    { "metal.room", "%", "HOW MUCH OF THE METAL GOES INTO THE ROOM", 0, 200, 100, 0, FREE },
};
_Static_assert(SB_NVAL == SK_DEEP, "a value each");

const char *const SB_THING[SB_KEYS] = { "BIG DUCT", "OIL TANK", "AC UNIT", "ROLLER DOOR", "AIR DUCT", "MAIN PIPE", "STEAM PIPE", "BOILER PIPE",
                                        "GAS PIPE", "SPRINKLER", "RADIATOR", "HANDRAIL", "FIRE DOOR", "LOCKER", "FUSE BOX", "LAMP CAGE" };
/* Hz, and how long it rings to 1/e, s; the ratios are a plate's, a free bar's (each low one twice, a hair apart: a pipe is never quite
 * round), a loose sheet's */
static const struct { float hz, s, level; uint8_t kind; } THING[SB_KEYS] = {
    { 58.0f, 0.20f, 1.25f, SB_DUCT }, { 73.4f, 0.30f, 1.15f, SB_DUCT }, { 87.0f, 0.13f, 1.1f, SB_SHEET }, { 69.0f, 0.24f, 1.1f, SB_SHEET },
    { 98.0f, 0.17f, 1.1f, SB_DUCT }, { 110.0f, 0.62f, 0.95f, SB_PIPE }, { 130.8f, 0.56f, 0.9f, SB_PIPE }, { 146.8f, 0.50f, 0.86f, SB_PIPE },
    { 164.8f, 0.55f, 0.82f, SB_PIPE }, { 196.0f, 0.46f, 0.78f, SB_PIPE }, { 220.0f, 0.36f, 0.74f, SB_PIPE }, { 261.6f, 0.40f, 0.7f, SB_PIPE },
    { 122.0f, 0.26f, 1.0f, SB_SHEET }, { 172.0f, 0.15f, 0.95f, SB_SHEET }, { 233.0f, 0.12f, 0.9f, SB_SHEET }, { 311.0f, 0.20f, 0.72f, SB_SHEET },
};
static const float RATIO[3][SB_MODES] = { { 1.0f, 1.47f, 2.09f, 2.56f, 3.39f }, { 1.0f, 1.0041f, 2.756f, 5.404f, 8.933f }, { 1.0f, 1.19f, 1.71f, 2.43f, 3.83f } };
static const float WEIGHT[3][SB_MODES] = { { 1.0f, 0.7f, 0.6f, 0.45f, 0.4f }, { 0.75f, 0.55f, 0.8f, 0.5f, 0.35f }, { 0.8f, 0.7f, 0.8f, 0.65f, 0.55f } };
static const float LOOSE[3] = { 0.55f, 0.08f, 1.0f };
int sb_kind(int key) { return THING[key].kind; }

const char *const SB_SOUND[SB_SOUNDS] = { "GARBAGE BAGS", "CONSUMED BY IT", "BOILER ROOM", "FOUR AM, SLOW" };
static const struct { uint8_t k, p; int16_t v; } SOUND[] = {
    /* rounder and further off; a long loop over it */
    { 1, P_TEMPO, 116 }, { 1, K_TOP, 110 }, { 1, K_LENGTH, 420 }, { 1, K_CLICK, 25 }, { 1, K_TONE, 700 }, { 1, B_LINE, 3 }, { 1, B_TONE, 130 }, { 1, T_LEVEL, 60 },
    { 1, T_TONE, 1900 }, { 1, D_LOOP, 13 }, { 1, D_TONE, 330 }, { 1, D_LENGTH, 190 }, { 1, D_AGAIN, 72 }, { 1, D_ECHO, 110 }, { 1, G_LEVEL, 130 }, { 1, G_TONE, 190 },
    { 1, M_HIT, 600 }, { 1, M_RING, 180 }, { 1, R_TIME, 4600 }, { 1, R_TONE, 1100 }, { 1, W_DRONE, 90 }, { 1, P_SWING, 57 },
    /* pushed: the metal is part of the track */
    { 2, P_TEMPO, 129 }, { 2, K_TOP, 260 }, { 2, K_DROP, 38 }, { 2, K_LENGTH, 260 }, { 2, K_DRIVE, 22 }, { 2, K_REST, 49 }, { 2, B_LINE, 4 }, { 2, B_DRIVE, 45 }, { 2, B_TONE, 300 },
    { 2, N_LEVEL, 150 }, { 2, N_LOOP, 6 }, { 2, N_WHERE, 5 }, { 2, W_KNOCK, 0 }, { 2, T_GHOST, 60 }, { 2, D_LOOP, 9 }, { 2, D_TONE, 700 }, { 2, D_LEVEL, 75 }, { 2, M_RATTLE, 120 },
    { 2, M_HIT, 1500 }, { 2, R_TIME, 1700 }, { 2, P_DIRT, 12 }, { 2, P_SWING, 52 }, { 2, C_BANGS, 32 }, { 2, M_SHUDDER, 140 },
    /* hardly a track: a kick, a drone, water */
    { 3, P_TEMPO, 98 }, { 3, K_TOP, 90 }, { 3, K_LENGTH, 560 }, { 3, K_REST, 43 }, { 3, K_CLICK, 18 }, { 3, B_LINE, 6 }, { 3, B_LENGTH, 260 }, { 3, B_TONE, 120 }, { 3, P_KEY, -2 },
    { 3, T_LEVEL, 45 }, { 3, T_GHOST, 15 }, { 3, G_LEVEL, 165 }, { 3, G_BEAT, 3 }, { 3, W_DRONE, 48 }, { 3, D_LOOP, 21 }, { 3, D_LENGTH, 60 }, { 3, D_TUNE, 12 }, { 3, D_ECHO, 160 },
    { 3, D_AGAIN, 74 }, { 3, M_RING, 230 }, { 3, M_TUNE, -3 }, { 3, R_TIME, 6200 }, { 3, R_TONE, 1300 }, { 3, P_SWING, 60 }, { 3, C_BANGS, 16 }, { 3, C_STAYS, 20 }, { 3, N_LOOP, 23 },
};
int sb_sound(int k, int p)
{
    uint32_t i;
    for (i = 0; i < sizeof SOUND / sizeof SOUND[0]; i++)
        if (SOUND[i].k == k && SOUND[i].p == p)
            return SOUND[i].v;
    return SK_PAR[p].def;
}

/* ----------------------------------------------------------------- numbers --- */
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float size_of(float x) { return x < 0.0f ? -x : x; }
static float log_2(float x)              /* x over 0 */
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}
static float ratio(float a, float b, float n)   /* the factor that goes from a to b in n samples */
{
    float x = log_2(b / a) / n;
    return 1.0f + x * (0.6931472f + x * 0.2402265f);
}
static float semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static float hash(uint32_t a, uint32_t b, uint32_t c)   /* 0..1, always the same for the same three */
{
    uint32_t z = (a + 1u) * 2654435761u ^ (b + 1u) * 0x9E3779B1u ^ (c + 1u) * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 16777216.0f);
}

int sb_step(int p, int v, int e)
{
    int d = e < 0 ? -1 : 1, n = e * d, wide = SK_PAR[p].hi - SK_PAR[p].lo > 200 && SK_PAR[p].dec != 1;
    while (n-- > 0) {
        int a = v + (d < 0 ? -1 : 0), w = !wide ? 1 : a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        v += d * w;
        v = w > 1 ? (d > 0 ? v / w * w : (v + w - 1) / w * w) : v;
    }
    return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
}

static int name_is(const char *s, const char *t)   /* s begins with t */
{
    while (*t)
        if (*s++ != *t++)
            return 0;
    return 1;
}
int sb_voice_of(int p)
{
    static const char *const NAME[SB_VOICES] = { "kick.", "bass.", "tick.", "drip.", "knock.", "drone." };
    int v;
    for (v = 0; v < SB_VOICES; v++)
        if (name_is(SK_PAR[p].name, NAME[v]))
            return v;
    return -1;
}

/* ------------------------------------------------------------------ values --- */
static void put(sk_core *c, int p, float v)
{
    static const uint16_t LEN[SB_LINES] = { 1103, 1321, 1543, 1801, 2111, 2423, 2707, 3037 };
    int i;
    c->val[p] = v;
    if (p == P_TEMPO) {
        float n = P_SR * 15.0f / v;
        c->step_n = (uint32_t)n;
        c->inc = (uint32_t)(P_TURN / n);
        c->e_n = (uint32_t)(1.5f * n);   /* three 16ths, at half the rate */
        c->e_n = c->e_n > SB_ECHO - 1u ? SB_ECHO - 1u : c->e_n;
    }
    if (p == M_RING || p == M_TUNE || p == M_SPREAD)
        c->stale = (1u << SB_KEYS) - 1u;
    if (p == R_TIME)
        for (i = 0; i < SB_LINES; i++)
            c->lg[i] = p_exp2(-9.9658f * (float)LEN[i] / (0.5f * P_SR * 0.001f * v));
    if (p == R_TONE)
        c->lc = p_op_coef(2.0f * v);     /* (it runs at half the rate) */
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p >= 0 && p < SK_DEEP)
        put(c, p, p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi));
}

void sk_set(sk_core *c, int k, float v)  /* (what is in Hz goes by its ratios) */
{
    float lo, hi;
    if (k < 0 || k >= SK_NK)
        return;
    lo = (float)SK_PAR[k].lo;
    hi = (float)SK_PAR[k].hi;
    v = p_clamp(v, 0.0f, 1.0f);
    put(c, k, k == M_HIT ? lo * p_exp2(v * log_2(hi / lo)) : mix(lo, hi, v));
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    static const uint16_t LEN[SB_LINES + 2] = { 1103, 1321, 1543, 1801, 2111, 2423, 2707, 3037, 142, 379 };
    int i;
    sk_zero(c, sizeof *c);
    for (i = 0; i < SB_LINES + 2; i++) {
        if (i < SB_LINES)
            c->line[i] = mem;
        else
            c->ap[i - SB_LINES] = mem;
        mem += LEN[i];
    }
    c->echo = mem;
    c->seed = seed;
    c->k_nz = seed * 77u + 1u;
    c->t_nz = seed * 91u + 5u;
    c->m_nz = seed * 13u + 9u;
    c->f_nz = seed * 57u + 3u;
    c->h_nz = seed * 29u + 7u;
    for (i = 0; i < SK_DEEP; i++)
        c->val[i] = (float)SK_PAR[i].def;
    for (i = 0; i < SK_DEEP; i++)
        put(c, i, (float)SK_PAR[i].def);
    p_svf_set(&c->k_bp, 1300.0f, 0.8f);
    p_svf_set(&c->t_bp, 2700.0f, 1.1f);
    p_svf_set(&c->d_lp, 300.0f, 2.0f);
    p_svf_set(&c->g_lp, 200.0f, 0.8f);
    c->k_n = 1u << 30;
    c->b_n = c->b_len = 1u;
    c->b_f = c->b_to = 55.0f;
    c->gate = c->tail = 1.0f;
    c->since = 1 << 20;
    c->fresh = 1;
    c->s = 15;
    c->ph = 0u - c->inc;
}

/* ------------------------------------------------------------------- metal --- */
/* thing k's sines: its ratios, how long each rings, where it hangs */
static void tune_thing(sk_core *c, int k)
{
    int m, kind = THING[k].kind;
    float f0 = THING[k].hz * semis(c->val[M_TUNE]), t0 = THING[k].s * 0.01f * c->val[M_RING], place, a;
    uint32_t q;
    for (m = 0; m < SB_MODES; m++) {
        float f = f0 * RATIO[kind][m], t, g, s;
        f = f > 3500.0f ? 3500.0f : f;
        t = t0 / p_sqrt(RATIO[kind][m]);  /* the high ones go first */
        g = 1.0f - 1.0f / (t * 0.5f * P_SR + 1.0f);
        s = p_sin(p_hz(2.0f * f));
        c->mf[k][m] = f;
        c->ms[k][m] = g * s;
        c->mc[k][m] = g * p_sqrt(1.0f - s * s);   /* (not p_sin a quarter on: its small error there would eat the ring) */
    }
    place = ((float)k * (1.0f / 7.5f) - 1.0f) * 0.01f * c->val[M_SPREAD];
    q = (uint32_t)((place + 1.0f) * 536870912.0f);
    a = 1.4142f;
    c->pl[k] = a * p_sin(0x40000000u - q);
    c->pr[k] = a * p_sin(q);
}

/* hit it: vel how hard; hard: what with, against the dial's */
static void hit(sk_core *c, int k, float vel, float hard)
{
    int m, kind = THING[k].kind;
    float a[SB_MODES], e = 0.0f, h = c->val[M_HIT] * hard;
    c->hits_n++;
    if (c->stale >> k & 1u) {
        tune_thing(c, k);
        c->stale &= ~(1u << k);
    }
    for (m = 0; m < SB_MODES; m++) {     /* never on quite the same spot twice */
        a[m] = WEIGHT[kind][m] * p_exp2(-c->mf[k][m] / h) * (0.55f + 0.9f * hash(c->hits_n, (uint32_t)m, c->seed)) * (m & 1 ? -1.0f : 1.0f);
        e += a[m] * a[m];
    }
    e = vel * 0.2f * THING[k].level / p_sqrt(e + 1e-9f);   /* as loud, whatever it is hit with */
    for (m = 0; m < SB_MODES; m++)
        c->mx[k][m] += e * a[m];
    c->awake[k] = 1;
    c->thud += vel * 0.35f;               /* the hand itself */
    c->thud_l = c->pl[k];
    c->thud_r = c->pr[k];
    c->thud_c = p_op_coef(p_clamp(2.4f * h, 80.0f, 5000.0f));
}

static void later(sk_core *c, uint32_t wait, int key, float vel, float hard)
{
    int i;
    for (i = 0; i < SB_NDUE; i++)
        if (!c->due[i].wait) {
            c->due[i].wait = wait + 1u;
            c->due[i].key = (uint8_t)key;
            c->due[i].vel = vel;
            c->due[i].hard = hard;
            c->due_n++;
            return;
        }
}

static void foot(sk_core *c, float vel)
{
    if (c->f_e < 0.05f)
        c->f_ph = 0;
    c->f_e = c->f_e * 0.6f + vel;
    c->f_n = c->f_n * 0.6f + vel;
    c->f_f = 74.0f;
}

/* one sample at half the rate */
static void metal(sk_core *c)
{
    float l = 0.0f, r = 0.0f, rat = 0.0f, n = p_noise(&c->m_nz), x, g;
    int k, m;
    for (k = 0; k < SB_KEYS; k++) {
        float y = 0.0f, d;
        if (!c->awake[k])
            continue;
        d = c->feed * c->shake[k];
        for (m = 0; m < SB_MODES; m++) {
            float a = c->mc[k][m] * c->mx[k][m] - c->ms[k][m] * c->my[k][m] + d, b = c->ms[k][m] * c->mx[k][m] + c->mc[k][m] * c->my[k][m];
            c->mx[k][m] = a;
            c->my[k][m] = b;
            y += b;
        }
        g = size_of(y);
        c->pk[k] = g > c->pk[k] ? g : c->pk[k];
        rat += g * LOOSE[THING[k].kind];
        l += y * c->pl[k];
        r += y * c->pr[k];
    }
    c->thud_y += c->thud_c * (n * c->thud - c->thud_y);
    c->thud = p_tidy(c->thud * 0.985f);  /* some 3 ms */
    c->rat_y += 0.33f * (n * rat * 0.012f * c->val[M_RATTLE] - c->rat_y);
    l += c->thud_y * c->thud_l + c->rat_y;
    r += c->thud_y * c->thud_r + c->rat_y;
    x = size_of(l) > size_of(r) ? size_of(l) : size_of(r);
    c->m_env += (x - c->m_env) * (x > c->m_env ? 0.02f : 0.00025f);
    g = c->m_g += (c->m_to - c->m_g) * 0.03f;
    c->ml1 = c->ml;
    c->mr1 = c->mr;
    c->ml = g * l;
    c->mr = g * r;
}

/* --------------------------------------------------------------- the crowd --- */
static float close_in(const sk_core *c) { return 0.01f * c->val[O_LOOSE] * (1.0f - 0.75f * c->heat); }

static void pick_up(sk_core *c, int key, float vel)
{
    float at = (float)(c->ph >> 8) * (1.0f / 16777216.0f);
    uint32_t s = c->s;
    sb_ev *e;
    int i;
    if (at > 0.5f) {
        at -= 1.0f;
        s = (s + 1u) & 15u;
    }
    for (i = 0; i < SB_NEV; i++)         /* the same thing on the same 16th: the one there */
        if (c->ev[i].on && c->ev[i].step == s && c->ev[i].key == key)
            break;
    if (i == SB_NEV)
        i = (int)(c->ev_i++ % SB_NEV);
    e = &c->ev[i];
    e->on = 1;
    e->key = (uint8_t)key;
    e->step = (uint8_t)s;
    e->dev = at;
    e->vel = vel;
}

static void forget(sk_core *c)
{
    int i;
    for (i = 0; i < SB_NEV; i++)
        c->ev[i].on = 0;
}

/* on each 16th: what they hit on the next one, so that a hand can be early */
static void crowd(sk_core *c)
{
    uint32_t to = (c->s + 1u) & 15u;
    float loose = close_in(c), lv = c->crowd * 0.01f * c->val[O_LEVEL];
    int i, j;
    if (lv < 0.01f)
        return;
    for (i = 0; i < SB_NEV; i++) {
        const sb_ev *e = &c->ev[i];
        int more;
        if (!e->on || e->step != to)
            continue;
        more = (int)(0.01f * c->val[O_PEOPLE] * (1.0f + 3.0f * c->heat) + hash(c->n16, (uint32_t)i, 3u) * 0.9f);
        later(c, (uint32_t)((1.0f + e->dev * loose) * (float)c->step_n), e->key, 0.8f * lv * e->vel, 0.7f);
        for (j = 0; j < more; j++) {     /* the ones beside you, a little late, on what is nearest */
            int k = e->key + (int)(5.0f * hash((uint32_t)i, (uint32_t)j, 11u)) - 2;
            k = k < 0 ? k + 5 : k >= SB_KEYS ? k - 5 : k;
            later(c, (uint32_t)((1.0f + e->dev * loose + (0.05f + 0.3f * loose) * hash(c->n16, (uint32_t)j, (uint32_t)i + 20u)) * (float)c->step_n), k,
                  0.55f * lv * (0.6f + 0.4f * hash(c->n16, (uint32_t)j, 5u)), 0.5f);
        }
    }
    if (c->st != SB_ON && !(to & 3u) && c->heat > 0.45f) {
        float v = 0.01f * c->val[O_STOMP] * p_clamp((c->heat - 0.45f) * 2.2f, 0.0f, 1.0f) * lv;
        for (j = 0; j < 3; j++)
            later(c, (uint32_t)((1.0f + 0.22f * loose * (hash(c->n16, (uint32_t)j, 40u) - 0.3f)) * (float)c->step_n), SB_KEYS, 0.3f * v, 1.0f);
    }
}

/* ----------------------------------------------------------------- the cut --- */
int sb_left(const sk_core *c)
{
    int t;
    if (c->st == SB_ON)
        return 0;
    if (c->st == SB_COMING)
        return c->left;
    t = 16 * (int)c->val[C_WAIT] - c->quiet;
    t = t < 1 ? 1 : t;
    return t + (16 - ((int)c->s + t) % 16) % 16;   /* on a one */
}

void sb_cut(sk_core *c)
{
    int i;
    if (c->st != SB_ON)
        return;
    c->st = SB_CUT;
    c->bangs = c->quiet = c->left = 0;
    c->n_wait = 0;
    if (!c->keep) {
        forget(c);
        for (i = 0; i < SB_NDUE; i++)
            c->due[i].wait = 0;
        c->due_n = 0;
    }
}

void sb_back(sk_core *c)
{
    if (c->st == SB_ON)
        return;
    c->st = SB_COMING;
    c->left = 4 - (int)(c->s & 3u);
}

void sb_keep(sk_core *c, int on) { c->keep = (uint8_t)on; }

void sb_bang(sk_core *c, int key)
{
    float vel;
    key &= 15;
    vel = 0.85f + 0.3f * hash(c->bang_n, 1u, c->seed);
    c->bang_n++;
    c->bang_key = (uint8_t)key;
    hit(c, key, vel, 1.0f);
    c->shake[key] = 1.0f;
    if (c->st != SB_ON || c->keep)
        pick_up(c, key, vel);
    if (c->st != SB_ON) {
        c->quiet = 0;
        c->bangs++;
        if (c->st == SB_CUT && c->bangs >= (int)c->val[C_BANGS]) {
            c->st = SB_COMING;           /* on the next one, and a beat at least to see it coming */
            c->left = 16 - (int)c->s;
            c->left += c->left < 4 ? 16 : 0;
        }
    }
}

void sb_touch(sk_core *c, int voice)
{
    if (voice >= 0 && voice < SB_VOICES)
        c->touch[voice] = 128;
}

void sb_jump(sk_core *c, int bar) { c->place = bar < 0 ? 0 : bar > 99999 ? 99999 : bar; }

void sb_try(sk_core *c, int p)
{
    int v = sb_voice_of(p);
    if (v == SB_KICK || v == SB_BASS || p == M_SHUDDER)
        c->ghost = p == M_SHUDDER ? 3 : 0;
    else if (v >= 0) {                   /* and at a bar where a tide's two ends differ */
        static const uint8_t T[SB_VOICES] = { 0, 0, W_TICK, W_DRIP, W_KNOCK, W_DRONE };
        if (p == T[v])
            sb_jump(c, (int)(128.0f * (1.0f - TIDE_FROM[v])) - 3);
    } else if (p == P_KEY || p == P_SWING || p == P_PUSH || p == P_DIRT || p == P_TEMPO)
        c->ghost = 0;
    else {
        sb_cut(c);
        c->ghost = p == C_WAIT ? 2 : 1;
    }
}

/* the check's hand: a bang every third 16th; 2: three of them; 3: over the track */
static void ghost(sk_core *c)
{
    if (c->n16 % 3u || (c->ghost == 2 && c->bang_n > 2u))
        return;
    sb_bang(c, (int)(16.0f * hash(c->n16 % 48u, 9u, 2u)));
}

/* --------------------------------------------------------------- the track --- */
/* out for a fifth of the time, all in for another, a slow slope between */
static float swell(float x)
{
    x -= (float)(int)x;
    return p_clamp((0.42f - 0.5f * p_sin((uint32_t)(x * 4294967040.0f) + 0x40000000u)) * 1.25f, 0.0f, 1.0f);
}

float sb_tide(const sk_core *c, int voice, float at)
{
    static const uint8_t T[SB_VOICES] = { 0, 0, W_TICK, W_DRIP, W_KNOCK, W_DRONE };
    if (!T[voice] || c->val[T[voice]] < 1.0f)
        return 1.0f;
    return swell(TIDE_FROM[voice] + at / c->val[T[voice]]);
}

#define __ -99
static const int8_t LINE[SB_BASSLINES][16] = {
    { __, __, 0, __, __, __, 0, __, __, __, 0, __, __, 0, __, __ },
    { __, __, 0, 0, __, __, 0, __, __, __, 0, 0, __, __, 3, __ },
    { __, __, __, 0, __, __, 0, __, __, 0, __, __, __, __, -2, __ },
    { __, 0, 0, 0, __, 0, 0, 0, __, 0, 0, 0, __, 0, 0, 3 },
    { __, __, 0, __, __, 0, __, __, __, __, 0, __, __, 7, __, __ },
    { __, __, 0, __, __, __, __, __, __, __, 0, __, __, __, __, __ },
};
#undef __

static void kick_hit(sk_core *c)
{
    c->k_rest = c->k_last;               /* what is cut off fades instead, in 2 ms */
    c->k_ph = 0;
    c->k_n = 0;
    c->k_f = c->val[K_TOP];
    c->k_drop = (uint32_t)(0.001f * P_SR * c->val[K_DROP]) + 1u;
    c->k_m = ratio(c->val[K_TOP], c->val[K_REST], (float)c->k_drop);
    c->k_a = 0.0062f * c->val[K_LEVEL];
    c->k_e = 1.0f;
    c->k_d = p_fall(0.001f / 4.0f * c->val[K_LENGTH]);
    c->k_c = 0.000075f * c->val[K_LEVEL] * c->val[K_CLICK];
    p_svf_set(&c->k_bp, c->val[K_TONE], 0.8f);
    c->duck = 1.0f;
}

static void on_step(sk_core *c)
{
    static const uint8_t DRIP_AT[5] = { 0, 3, 5, 8, 9 };
    static const int8_t DRIP_NOTE[7] = { 0, 0, 3, 0, 7, 0, -2 };
    int v, loop, i;
    float at, sw, late, x, need;
    c->s = (c->s + 1u) & 15u;
    c->n16 += !c->fresh;
    if (!c->s && !c->fresh)
        c->place++;
    c->fresh = 0;
    if (c->since < 1 << 20)
        c->since++;
    if (c->ghost)
        ghost(c);
    if (c->st == SB_CUT && ++c->quiet >= 16 * (int)c->val[C_WAIT] && !c->s) {
        c->st = SB_COMING;
        c->left = 1;
    }
    if (c->st == SB_COMING && --c->left <= 0) {
        c->st = SB_ON;
        c->since = 0;
        c->back_n++;
        c->gate = 1.0f;                  /* the kick is whole from its first sample */
    }
    need = c->val[C_BANGS];
    c->heat = c->st == SB_COMING && c->bangs >= (int)need ? 1.0f : c->st != SB_ON ? p_clamp((float)c->bangs / need, 0.0f, 1.0f) : c->heat;
    at = (float)c->place + (float)c->s * (1.0f / 16.0f);

    /* the crowd: there in the dark, going over the beat, or staying */
    x = c->val[C_STAYS] * 16.0f;
    x = c->st != SB_ON ? 1.0f : (float)c->since < x ? 1.0f - (float)c->since / x : 0.0f;
    c->crowd = c->keep && x < 0.6f ? 0.6f : x;
    for (i = 0; i < SB_NEV && !c->ev[i].on; i++)
        ;
    if (i == SB_NEV)
        c->crowd = 0.0f;                 /* nobody has banged: there is none */
    crowd(c);

    for (v = 0; v < SB_VOICES; v++) {    /* how far in each is: its tide, a hand, how long since the kick came back */
        static const float ORDER[SB_VOICES] = { 0.0f, 0.17f, 0.4f, 0.7f, 0.55f, 0.85f };
        float t = sb_tide(c, v, at), r = c->val[C_REST] * 16.0f;
        c->touch[v] -= c->touch[v] > 0;
        c->up[v] = p_clamp(c->up[v] + (c->touch[v] ? 0.25f : -1.0f / 64.0f), 0.0f, 1.0f);
        c->tide[v] = t = c->up[v] > t ? c->up[v] : t;
        r = r < 1.0f || v == SB_KICK ? 1.0f : p_clamp(((float)c->since - ORDER[v] * r) * (1.0f / 16.0f) + (v == SB_BASS ? 1.0f : 0.0f), 0.0f, 1.0f);
        c->in[v] = c->st != SB_ON ? 0.0f : t * (c->up[v] > r ? c->up[v] : r);
    }
    for (i = 0; i < SB_KEYS; i++)        /* the track shakes what was hit for some eight bars */
        c->shake[i] = p_tidy(c->shake[i] * 0.982f);
    if (c->st != SB_ON)
        return;

    sw = c->s & 1u ? 0.02f * c->val[P_SWING] - 1.0f : 0.0f;
    late = sw * (float)c->step_n;
    if (!(c->s & 3u))
        kick_hit(c);
    i = LINE[(int)c->val[B_LINE] - 1][c->s];
    if (i > -99 && c->in[SB_BASS] > 0.0f) {
        c->b_wait = (uint32_t)late + 1u;
        c->b_next = 55.0f * semis((float)i + c->val[P_KEY]);
    }
    x = (c->s & 3u) == 2u ? 1.0f : hash(c->s, 4u, 4u) < 0.7f ? 0.01f * c->val[T_GHOST] * (0.35f + 0.65f * hash(c->s, (c->n16 >> 4) & 3u, 6u)) : 0.0f;
    x *= c->in[SB_TICK];
    if (x > 0.004f) {
        c->t_wait = (uint32_t)late + 1u;
        c->t_next = x;
    }
    loop = (int)c->val[D_LOOP];
    for (i = 0; i < 5; i++)              /* the same few drips in a loop of its own length */
        if (c->in[SB_DRIP] > 0.02f && (int)(c->n16 % (uint32_t)loop) == DRIP_AT[i] * loop / 11 && (i < 3 || loop > 7)) {
            c->d_wait = (uint32_t)late + 1u;
            c->d_next = 220.0f * semis((float)DRIP_NOTE[(c->n16 / (uint32_t)loop * 5u + (uint32_t)i) % 7u] + c->val[D_TUNE] + c->val[P_KEY]);
            c->d_a = c->in[SB_DRIP] * (i & 1 ? 0.7f : 1.0f);
        }
    loop = (int)c->val[N_LOOP];
    i = (int)(c->n16 % (uint32_t)loop);
    if (c->in[SB_KNOCK] > 0.02f && (i == loop - 2 || i == loop / 3)) {
        c->n_wait = (uint32_t)late + 1u;
        c->n_key = ((uint32_t)c->val[N_WHERE] - 1u + (i == loop / 3 ? 3u : 0u)) & 15u;
    }
}

/* ------------------------------------------------------------------ a tick --- */
static void tick(sk_core *c)
{
    static const float NORM[SB_VOICES] = { 1.6f, 4.0f, 8.0f, 6.0f, 6.0f, 8.0f };
    int k, m, v;
    float x, on = c->st == SB_ON ? 1.0f : 0.0f;
    if (c->stale) {                      /* one thing a tick: the dials stay cheap */
        for (k = 0; !(c->stale >> k & 1u); k++)
            ;
        tune_thing(c, k);
        c->stale &= ~(1u << k);
    }
    c->dark += ((1.0f - on) - c->dark) * 0.003f;
    c->h_lev = mix(0.4f, 1.0f, c->dark);
    /* the drip's filter shuts; the drone's leans on a slow wave */
    x = c->val[D_TONE] * (0.25f + 1.2f * c->d_w);
    c->d_w = p_tidy(c->d_w * (1.0f - 0.0032f * 110.0f / (c->val[D_LENGTH] + 30.0f) * 4.0f));
    p_svf_set(&c->d_lp, x, 0.1f * c->val[D_RES]);
    c->g_lfo += (uint32_t)(P_TURN * (float)SB_CTRL / (P_SR * 23.0f));
    p_svf_set(&c->g_lp, c->val[G_TONE] * (1.0f + 0.45f * p_sin(c->g_lfo)), 0.9f);
    c->g_lev += (0.00085f * c->val[G_LEVEL] * c->in[SB_DRONE] - c->g_lev) * 0.004f;
    x = ((float)c->place + (float)c->s * (1.0f / 16.0f)) * (1.0f / 13.0f);
    x -= (float)(int)x;
    c->b_c += 0.01f * (p_op_coef(c->val[B_TONE] * p_exp2(0.02f * c->val[B_BREATHE] * p_sin((uint32_t)(x * 4294967040.0f)))) - c->b_c);
    x = c->m_env > 0.3f ? p_sqrt(0.3f / c->m_env) : 1.0f;   /* the metal is held: many hands on one pipe add up */
    c->m_to = 0.011f * c->val[M_LEVEL] * x * p_sqrt(x);
    x = 110.0f * semis(c->val[P_KEY]);
    c->g_i[0] = p_hz(x);
    c->g_i[1] = p_hz(x + 0.1f * c->val[G_BEAT]);
    c->g_i[2] = p_hz(1.4983f * x);
    for (k = 0; k < SB_KEYS; k++) {      /* what the screen shows; and what has rung out sleeps */
        float e = 0.0f;
        x = c->pk[k];
        c->pk[k] = 0.0f;
        c->glow[k] = x > c->glow[k] ? x : p_tidy(c->glow[k] * 0.991f);
        if (!c->awake[k] || c->shake[k] > 0.02f)
            continue;
        for (m = 0; m < SB_MODES; m++)
            e += c->mx[k][m] * c->mx[k][m] + c->my[k][m] * c->my[k][m];
        if (e < 1e-9f) {
            for (m = 0; m < SB_MODES; m++)
                c->mx[k][m] = c->my[k][m] = 0.0f;
            c->awake[k] = 0;
        }
    }
    for (v = 0; v < SB_VOICES; v++) {
        x = p_clamp(c->top[v] * NORM[v], 0.0f, 1.3f);
        c->top[v] = 0.0f;
        c->see_v[v] = x > c->see_v[v] ? x : p_tidy(c->see_v[v] * 0.985f);
    }
    c->see_kick = c->see_v[SB_KICK];
    c->see_foot = p_tidy(c->f_e);
    c->see_air = c->h_lev;
}

/* ------------------------------------------------------------------ voices --- */
static float driven(float d, float x)    /* d 1: as it is; more: into the clip */
{
    float w = d - 1.0f, y;
    if (w <= 0.0f)
        return x;
    y = p_soft(d * x);
    return w < 1.0f ? x + (y - x) * w : y;
}

static float kick(sk_core *c)
{
    float y = 0.0f, n;
    if (c->k_n < 1u << 30) {
        c->k_n++;
        if (c->k_n < c->k_drop)
            c->k_f *= c->k_m;
        c->k_ph += p_hz(c->k_f);
        y = p_sin(c->k_ph) * c->k_e * (c->k_n < 60u ? (float)c->k_n * (1.0f / 60.0f) : 1.0f);
        c->k_e *= c->k_d;
        n = p_svf_run(&c->k_bps, &c->k_bp, p_noise(&c->k_nz)).bp * c->k_c;
        c->k_c *= 0.991f;                /* two and a half milliseconds */
        y = driven(0.1f * c->val[K_DRIVE], y) * c->k_a + n;
        if (c->k_e < 1e-5f)
            c->k_n = 1u << 30;
    }
    y += c->k_rest;
    c->k_rest = p_tidy(c->k_rest * 0.95f);
    return c->k_last = y;
}

static float bass(sk_core *c)
{
    float y, t, on = c->b_n < c->b_len ? 1.0f : 0.0f;
    if (c->b_wait && !--c->b_wait) {
        c->b_to = c->b_next;
        c->b_n = 0;
        c->b_len = (uint32_t)(0.01f * c->val[B_LENGTH] * (float)c->step_n);
        c->b_a = c->in[SB_BASS];
    }
    if (on <= 0.0f && c->b_e < 1e-6f && c->b_y2 < 1e-6f && c->b_y2 > -1e-6f) {
        c->b_e = c->b_y = c->b_y2 = 0.0f;
        return 0.0f;
    }
    c->b_n += on > 0.0f;
    c->b_e += (on - c->b_e) * (on > 0.0f ? 0.008f : 0.0016f);
    c->b_e = p_tidy(c->b_e);
    c->b_f += (c->b_to - c->b_f) * 0.004f;
    c->b_ph += p_hz(c->b_f);
    t = (float)(int32_t)c->b_ph * (1.0f / 2147483648.0f);   /* a sine with a triangle's corners, pushed, then shut in */
    t = p_sin(c->b_ph) + 0.35f * (2.0f * size_of(t) - 1.0f);
    y = p_soft(0.1f * c->val[B_DRIVE] * t * c->b_e);
    c->b_y = p_tidy(c->b_y + c->b_c * (y - c->b_y));
    c->b_y2 = p_tidy(c->b_y2 + c->b_c * (c->b_y - c->b_y2));
    return c->b_y2 * 0.0032f * c->val[B_LEVEL] * c->b_a * (1.0f - 0.7f * c->duck);
}

static float shaker(sk_core *c)
{
    float y;
    if (c->t_wait && !--c->t_wait) {
        c->t_e = 0.0024f * c->val[T_LEVEL] * c->t_next;
        c->t_a = 0.0f;
        c->t_d = p_fall(0.001f / 3.0f * c->val[T_LENGTH]);
        p_svf_set(&c->t_bp, c->val[T_TONE], 1.1f);
    }
    if (c->t_e < 1e-6f)
        return 0.0f;
    c->t_a += 0.03f * (1.0f - c->t_a);
    y = p_svf_run(&c->t_bps, &c->t_bp, p_noise(&c->t_nz)).bp * c->t_e * c->t_a;
    c->t_e *= c->t_d;
    return y;
}

static float drip(sk_core *c)
{
    float y;
    if (c->d_wait && !--c->d_wait) {
        c->d_i = p_hz(c->d_next);
        c->d_e = 0.0021f * c->val[D_LEVEL] * c->d_a;
        c->d_at = 0.0f;
        c->d_w = 1.0f;
        c->d_d = p_fall(0.001f / 2.2f * c->val[D_LENGTH]);
    }
    if (c->d_e < 1e-6f)
        return 0.0f;
    c->d_ph += c->d_i;
    c->d_at += 0.02f * (1.0f - c->d_at);
    y = p_sin(c->d_ph) + 0.4f * p_sin(2u * c->d_ph) + 0.25f * p_sin(3u * c->d_ph) + 0.18f * p_sin(5u * c->d_ph);
    y = p_svf_run(&c->d_lps, &c->d_lp, y * c->d_e * c->d_at).lp;
    c->d_e *= c->d_d;
    return y;
}

static float drone(sk_core *c)
{
    float y;
    c->g_ph[0] += c->g_i[0];
    c->g_ph[1] += c->g_i[1];
    c->g_ph[2] += c->g_i[2];
    if (c->g_lev < 1e-5f)
        return 0.0f;
    y = (float)(int32_t)c->g_ph[0] + (float)(int32_t)c->g_ph[1] + 0.01f * c->val[G_CHORD] * (float)(int32_t)c->g_ph[2];
    y = p_svf_run(&c->g_lps, &c->g_lp, y * (1.0f / 2147483648.0f)).lp;
    return y * c->g_lev;
}

static float feet(sk_core *c)
{
    float y;
    if (c->f_e < 1e-5f)
        return 0.0f;
    c->f_f += (47.0f - c->f_f) * 0.0009f;
    c->f_ph += p_hz(c->f_f);
    c->f_e *= 0.99955f;                  /* 50 ms */
    c->f_n *= 0.9985f;
    c->f_y = p_tidy(c->f_y + 0.045f * (p_noise(&c->f_nz) * c->f_n - c->f_y));
    y = p_soft(1.3f * (p_sin(c->f_ph) * c->f_e + 2.0f * c->f_y));
    return 0.5f * y;
}

/* the mains and a fan that has not been serviced */
static float air(sk_core *c)
{
    float w;
    c->h_ph += 11686894u;                /* 60 Hz, at half the rate */
    c->h_fan += 176000u;                  /* a turn in 1.1 s */
    c->h_a = p_tidy(c->h_a + 0.051f * (p_noise(&c->h_nz) - c->h_a));
    c->h_b = p_tidy(c->h_b + 0.051f * (c->h_a - c->h_b));
    w = 1.0f + 0.3f * p_sin(c->h_fan);
    return c->h_lev * (0.00156f * c->val[R_AIR] * c->h_b * w + 0.0001f * c->val[R_HUM] * (p_sin(c->h_ph) + 0.7f * p_sin(2u * c->h_ph) + 0.25f * p_sin(3u * c->h_ph)));
}

/* eight lines that feed each other, after two all-passes; every other sample. First the echo, whose tail goes in too */
static void room(sk_core *c)
{
    static const uint16_t LEN[SB_LINES] = { 1103, 1321, 1543, 1801, 2111, 2423, 2707, 3037 }, AP[2] = { 142, 379 };
    float x, y[SB_LINES], sum = 0.0f;
    uint32_t r = c->e_w + (SB_ECHO - c->e_n);
    int i;
    r = r >= SB_ECHO ? r - SB_ECHO : r;
    c->e_y1 = c->e_y;
    x = c->echo[r];
    c->e_lp = p_tidy(c->e_lp + 0.3f * (x - c->e_lp));       /* each time round darker, and thinner */
    c->e_hp = p_tidy(c->e_hp + 0.03f * (c->e_lp - c->e_hp));
    c->e_y = c->e_lp - c->e_hp;
    c->echo[c->e_w] = p_tidy(0.5f * c->e_in + 0.0118f * c->val[D_AGAIN] * c->e_y * c->tail);
    c->e_w = c->e_w + 1u < SB_ECHO ? c->e_w + 1u : 0u;
    c->e_in = 0.0f;
    x = p_tidy(0.5f * c->rin + 0.35f * c->e_y * c->tail);
    c->rin = 0.0f;
    for (i = 0; i < 2; i++) {
        float *m = &c->ap[i][c->aw[i]], d = *m;
        x = x - 0.6f * d;
        *m = p_tidy(x);
        x = d + 0.6f * x;
        c->aw[i] = c->aw[i] + 1u < AP[i] ? c->aw[i] + 1u : 0u;
    }
    for (i = 0; i < SB_LINES; i++) {
        c->ld[i] = p_tidy(c->ld[i] + c->lc * (c->line[i][c->lw[i]] - c->ld[i]));
        y[i] = c->ld[i];
        sum += y[i];
    }
    for (i = 0; i < SB_LINES; i++) {     /* a Householder mix: each line less a quarter of all */
        c->line[i][c->lw[i]] = p_tidy(x + c->lg[i] * (y[i] - 0.25f * sum));
        c->lw[i] = c->lw[i] + 1u < LEN[i] ? c->lw[i] + 1u : 0u;
    }
    c->rl1 = c->rl;
    c->rr1 = c->rr;
    c->rl = y[0] - y[2] + y[4] - y[6];
    c->rr = y[1] - y[3] + y[5] - y[7];
}

/* straight up to 0.7, then bent: never over 0.98 */
static float ceiling(float x)
{
    float a = size_of(x);
    if (a > 0.7f)
        a = 0.7f + 0.28f * p_soft((a - 0.7f) * (1.0f / 0.28f));
    return x < 0.0f ? -a : a;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    int v, k;
    for (i = 0; i < n; i++) {
        float y[SB_VOICES], l, r, a, wl, wr, m1, m2, push, d;
        c->ph += c->inc;
        if (c->ph < c->inc)
            on_step(c);
        for (k = 0; c->due_n && k < SB_NDUE; k++)
            if (c->due[k].wait && !--c->due[k].wait) {
                c->due_n--;
                if (c->due[k].key == SB_KEYS)
                    foot(c, c->due[k].vel);
                else
                    hit(c, c->due[k].key, c->due[k].vel, c->due[k].hard);
            }
        if (c->n_wait && !--c->n_wait)
            hit(c, (int)c->n_key, 0.0021f * c->val[N_LEVEL] * c->in[SB_KNOCK], 0.6f);
        if (!c->ct)
            tick(c);
        c->ct = c->ct + 1u < SB_CTRL ? c->ct + 1u : 0u;

        if (c->st == SB_ON)
            c->tail = c->tail + 0.0005f < 1.0f ? c->tail + 0.0005f : 1.0f;
        else {
            c->gate = p_tidy(c->gate * 0.994f);     /* all of it, in some 10 ms */
            c->tail = p_tidy(c->tail * 0.9997f);
        }
        c->duck = p_tidy(c->duck * 0.99984f);
        push = 1.0f - 0.01f * c->val[P_PUSH] * c->duck;
        y[SB_KICK] = kick(c) * c->gate;
        y[SB_BASS] = bass(c) * c->gate;
        y[SB_TICK] = shaker(c) * c->gate * push;
        y[SB_DRIP] = drip(c) * c->gate * push;
        y[SB_KNOCK] = 0.0f;
        y[SB_DRONE] = drone(c) * c->gate * push;
        for (v = 0; v < SB_VOICES; v++) {
            a = size_of(y[v]);
            c->top[v] = a > c->top[v] ? a : c->top[v];
        }
        a = feet(c);
        d = y[SB_KICK] + y[SB_BASS];
        c->e_in += 0.01f * c->val[D_ECHO] * y[SB_DRIP];
        c->rin += 0.05f * d + 0.3f * y[SB_TICK] + 0.45f * y[SB_DRIP] + 0.35f * y[SB_DRONE] + 0.35f * a;
        c->feed = 0.000016f * c->val[M_SHUDDER] * d;
        if (c->odd)
            room(c);
        else
            metal(c), c->air1 = c->air0, c->air0 = air(c);
        m1 = c->odd ? c->ml : 0.5f * (c->ml1 + c->ml);      /* (half the rate, joined by straight lines) */
        m2 = c->odd ? c->mr : 0.5f * (c->mr1 + c->mr);
        wl = c->odd ? c->rl1 : 0.5f * (c->rl1 + c->rl);
        wr = c->odd ? c->rr1 : 0.5f * (c->rr1 + c->rr);
        c->odd ^= 1u;
        c->rin += 0.0032f * c->val[R_METAL] * (m1 + m2);
        d += (c->odd ? 0.5f * (c->air1 + c->air0) : c->air0) + a + y[SB_DRONE] + 0.8f * y[SB_DRIP] + y[SB_TICK] + 0.4f * (c->odd ? 0.5f * (c->e_y1 + c->e_y) : c->e_y1) * c->tail * push;
        a = 0.0034f * c->val[R_LEVEL];
        l = d + m1 + a * wl;
        r = d + m2 + a * wr;
        a = 0.1f * c->val[P_DIRT];
        lr[2u * i] = ceiling(driven(a, l));
        lr[2u * i + 1u] = ceiling(driven(a, r));
    }
}

int sk_step(const sk_core *c) { return (int)c->s; }
