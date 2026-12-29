/* SPDX-License-Identifier: MPL-2.0 */
/* ROSIN's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "HOLD", "GRIP", "LURCH", "CELLAR" };
const float SK_DEF[] = { 0.0f, 0.45f, 0.35f, 0.45f };

#define NEED(p, not, use) (p) + 1, not, use
#define NONE 0, 0, 0
#define LOUD(n, say) { n, "DB", say, -300, 90, 0, 1, NONE }
const sk_par SK_PAR[SK_DEEP] = {
    { "hold", "%", "HOW FAST IT IS KEPT TURNING.  0: ONLY AS LONG AS YOU CRANK", 0, 100, 0, 0, NONE },
    { "grip", "%", "ROSIN ON THE RIM.  LEFT: IT HUMS.  RIGHT: IT SAWS AND CHOKES", 0, 100, 45, 0, NONE },
    { "lurch", "%", "HOW FAR OFF ITS CENTRE THE WHEEL SITS.  RIGHT: IT LIMPS", 0, 100, 35, 0, NONE },
    { "cellar", "%", "LEFT: CLOSE AND DRY.  RIGHT: DOWN THE STAIRS", 0, 100, 45, 0, NONE },
    { "coast", "S", "HOW LONG IT RUNS ON AFTER YOU LET GO", 3, 120, 24, 0, NONE },
    { "shove", "%", "HOW MUCH ONE SHOVE DOES", 25, 400, 100, 0, NONE },
    { "crawl", "BPM", "HOW SLOW IT GETS WHEN NOBODY CRANKS", 36, 110, 63, 0, NONE },
    { "top", "BPM", "HOW FAST IT CAN GO", 80, 180, 128, 0, NEED(T_HOLD, 0, 100) },
    { "heavy", "", "WHERE ON THE RIM THE HEAVY SIDE IS: WHAT COMES LATE", 0, 15, 10, 0, NONE },
    { "sag", "%", "HOW FAR EVERYTHING SINKS AS IT SLOWS DOWN", 0, 100, 40, 0, NONE },
    { "flutter", "%", "HOW MUCH THE WHEEL BENDS THE STRINGS EACH TIME ROUND", 0, 100, 35, 0, NONE },
    { "someone", "%", "LEFT ALONE, SOMEBODY ELSE COMES AND CRANKS.  0: NOBODY", 0, 100, 45, 0, NONE },
    { "wander", "%", "HOW FAR TONE, RATTLE, LIMP AND ROOM DRIFT OVER MANY TURNS", 0, 100, 50, 0, NONE },
    { "key", "ST", "THE STRINGS AND THE PIPE, HIGHER OR LOWER", -7, 7, 0, 0, NONE },
    { "kick.tune", "HZ", "THE NOTE THE KICK LANDS ON AT FULL SPEED", 300, 700, 410, 1, NONE },
    { "kick.knock", "%", "HOW HIGH IT FALLS FROM, AND ITS CLICK", 0, 100, 45, 0, NONE },
    { "kick.length", "MS", "HOW LONG THE KICK LASTS", 120, 1400, 460, 0, NONE },
    { "kick.rumble", "%", "THE KICK IN A LOW ROOM, UNDER ITSELF", 0, 150, 60, 0, NONE },
    { "kick.dirt", "%", "HOW HARD IT IS DRIVEN.  MORE AS IT SPEEDS UP", 0, 100, 40, 0, NONE },
    { "kick.falls", "", "WHERE ON THE RIM IT FALLS", 0, 3, 0, 0, NONE },
    { "string.tone", "HZ", "HOW MUCH OF THE STRINGS COMES THROUGH", 90, 4000, 420, 0, NONE },
    { "string.beat", "CT", "TWO STRINGS NOT QUITE IN TUNE", 0, 60, 9, 0, NONE },
    { "string.second", "ST", "THE OTHER STRING.  THE WHITE KEYS SET IT TOO", 0, 27, 7, 0, NONE },
    { "string.breath", "%", "HOW FAR THE KICK PUSHES THE STRINGS DOWN", 0, 100, 60, 0, NONE },
    { "dog.loose", "%", "HOW EASILY THE LOOSE BRIDGE RATTLES", 0, 100, 50, 0, NONE },
    { "dog.tone", "HZ", "HOW HIGH THE RATTLE SITS", 250, 5000, 1150, 0, NONE },
    { "dog.length", "MS", "HOW LONG IT GOES ON RATTLING", 15, 700, 95, 0, NONE },
    { "dog.dirt", "%", "FROM WOOD TO TORN METAL", 0, 100, 40, 0, NONE },
    { "pipe.which", "", "WHAT ELSE IS DOWN THERE, SIXTEEN OF THEM", 1, 16, 6, 0, NONE },
    { "pipe.ring", "%", "HOW LONG IT RINGS", 20, 500, 150, 0, NONE },
    { "pipe.often", "%", "HOW OFTEN SOMETHING KNOCKS IT", 0, 100, 40, 0, NONE },
    { "size", "%", "LEFT: A COAL HOLE.  RIGHT: UNDER THE WHOLE STREET", 40, 200, 110, 0, NONE },
    LOUD("kick.level", "HOW LOUD THE KICK IS"), LOUD("string.level", "HOW LOUD THE STRINGS ARE"), LOUD("dog.level", "HOW LOUD THE RATTLE IS"),
    LOUD("pipe.level", "HOW LOUD THE PIPE IS"),
};
const uint8_t RO_TURNS[RO_WALKS] = { 17, 29, 43, 23 };
const uint8_t RO_LEANS[RO_WALKS] = { T_TONE, T_LOOSE, T_HEAVY, T_CELLAR };
static const float REACH[RO_WALKS] = { 1.6f, 34.0f, 3.2f, 26.0f };   /* at the walk's end and WANDER 100: octaves, %, 16ths, % */
const uint8_t RO_RIM[16] = { 1, 2, 1, 4, 0, 1, 3, 1, 0, 2, 4, 2, 1, 1, 3, 2 };
static const float WEIGHT[5] = { 0.0f, 0.36f, 0.56f, 0.76f, 0.96f };   /* how light a place is: 4 goes off at a crawl, 1 flat out */
static const uint16_t FALLS[4] = { 0x1111, 0x0101, 0x1091, 0x5111 };   /* a bit a 16th: four, two, a limp, five */

#define V(p) ((float)c->v[p])
#define PC(p) (0.01f * V(p))
#define PER_S (P_SR / (float)K_TICK)     /* ticks in a second */
#define TICKS(s) ((int32_t)((s) * PER_S))
#define EACH(i) for (i = 0; i < K_TICK; i++)
static float per_tick(float s) { return p_clamp(1.0f / (s * PER_S), 0.0f, 1.0f); }   /* how much of the way in a tick, for 1/e in s seconds */

static float log_2(float x)              /* x 1..8, near enough for a tempo */
{
    float n = 0.0f;
    for (; x >= 2.0f; x *= 0.5f)
        n += 1.0f;
    x = (x - 1.0f) / (x + 1.0f);
    return n + 2.8853901f * x * (1.0f + x * x * (1.0f / 3.0f) + x * x * x * x * 0.2f);
}

/* ------------------------------------------------------------------ the walks --- */
static void walks_new(sk_core *c)
{
    int w, i;
    for (w = 0; w < RO_WALKS; w++) {
        int n = RO_TURNS[w];
        float x = 0.0f, end;
        for (i = 0; i < n; i++) {        /* small steps, never far */
            x = p_clamp(0.94f * x + 0.62f * (p_rndf(&c->dice) - 0.5f) * 2.0f, -1.0f, 1.0f);
            c->ring[w][i] = (int16_t)(32000.0f * x);
        }
        end = (float)c->ring[w][n - 1];
        for (i = 0; i < n; i++)          /* its two ends meet, and it starts from nothing */
            c->ring[w][i] = (int16_t)p_clamp((float)c->ring[w][i] - end * (float)(i + 1) / (float)n, -32000.0f, 32000.0f);
    }
}

static void walks_run(sk_core *c)        /* every 16 ticks */
{
    int w;
    float t = (float)(c->ph >> 8) * (1.0f / 16777216.0f), s = t * t * (3.0f - 2.0f * t), x;
    for (w = 0; w < RO_WALKS; w++) {
        uint32_t n = RO_TURNS[w], i = (c->turn + n - 1u) % n, j = c->turn % n;
        float to = c->hand[w] > 0 ? 0.0f : 1.0f;
        x = k_mix((float)c->ring[w][i], (float)c->ring[w][j], s) * (1.0f / 32000.0f);
        if (c->hand[w] > 0)
            c->hand[w] -= 16;
        c->amt[w] += (to - c->amt[w]) * 16.0f * per_tick(to > c->amt[w] ? 5.0f : 0.15f);
        c->fade[w] += (1.0f - c->fade[w]) * 16.0f * per_tick(12.0f);   /* (after ANCHOR) */
        c->lean[w] = REACH[w] * PC(T_WANDER) * c->amt[w] * c->fade[w] * x;
    }
}

static void walks_turn(sk_core *c)       /* a turn is over: what was just walked is a little different the next time */
{
    int w;
    float x;
    for (w = 0; w < RO_WALKS; w++) {
        int16_t *q = &c->ring[w][(c->turn + RO_TURNS[w] - 2u) % RO_TURNS[w]];   /* (one no longer in use) */
        *q = (int16_t)p_clamp(0.96f * (float)*q + 11000.0f * (p_rndf(&c->dice) - 0.5f), -32000.0f, 32000.0f);
    }
    /* the longest one also moves the second string: a fifth to a fourth or an octave, for a while */
    x = c->lean[2] * (1.0f / 3.2f);
    c->event = x > 0.17f ? 1.0f : x < -0.17f ? -1.0f : c->event != 0.0f && x < 0.07f && x > -0.07f ? 0.0f : c->event;
}

float ro_second(const sk_core *c)        /* where the other string is just now: never to a note that fights the first */
{
    int s = c->v[T_SECOND];
    if (c->event > 0.0f)
        s = s == 7 ? 12 : s >= 12 ? s - 12 : s + 12;
    else if (c->event < 0.0f)
        s = s == 7 ? 5 : 7;
    return (float)s;
}

float ro_leans(const sk_core *c, int p)
{
    if (p == T_SECOND)
        return ro_second(c) - V(T_SECOND);
    if (p == T_TONE)
        return V(T_TONE) * (p_exp2(c->lean[0]) - 1.0f);
    return p == T_LOOSE ? c->lean[1] : p == T_HEAVY ? c->lean[2] : p == T_CELLAR ? c->lean[3] : 0.0f;
}

/* ------------------------------------------------------------------- the dials --- */
static void walls(sk_core *c)
{
    float room = p_clamp(PC(T_CELLAR) + 0.01f * c->lean[3], 0.0f, 1.0f), size = PC(T_SIZE);
    c->wet = room;
    k_tile_set(&c->tile, 24.0f + 60.0f * room, 500.0f * p_exp2(2.6f * room) * p_sqrt(size), size, 1500.0f + 1900.0f * (1.0f - room), 0.25f, 0.6f);
}

static void dials(sk_core *c)            /* what follows from them, and from the speed: every 16 ticks */
{
    float x = PC(T_KKNOCK), low = k_semis(-(1.0f - c->sp) * 6.5f * PC(T_SAG)), d = PC(T_KDIRT);
    kx_vals *k = &c->kv;
    k->rest = 0.1f * V(T_KTUNE) * low;
    k->top = k->rest * k_semis(6.0f + 27.0f * x);
    k->drop = 84.0f - 22.0f * c->sp;
    k->bend = 0.4f;
    k->click = 90.0f * x * (0.6f + 0.5f * c->sp);
    k->click_at = 1000.0f + 1400.0f * x;
    k->click_ms = 3.0f;
    k->glue = 0.6f;
    k->drive = 1.0f + d * (3.2f + 3.4f * c->sp);
    k->dark = 700.0f + 3600.0f * d + 900.0f * x;
    k->shut = 0.2f;
    k->noise = 0.1f + 0.25f * d * c->sp;
    k->square = 0.0f; k->fold = d > 0.6f ? 0.9f * (d - 0.6f) : 0.0f; k->growl = 0.0f; k->skin = 0.0f;
    k->hold = 40.0f;
    k->length = V(T_KLENGTH) * (1.3f - 0.45f * c->sp);
    k->shape = 0.0f;
    k->drift = 0.04f;
    c->rv[KU_FROM] = 100.0f; c->rv[KU_TONE] = 105.0f + 30.0f * c->sp; c->rv[KU_WIDTH] = 14.0f; c->rv[KU_GRIT] = 30.0f + 40.0f * c->sp;
    c->rv[KU_BACK] = 190.0f; c->rv[KU_DUCK] = 82.0f; c->rv[KU_FLOOR] = 34.0f; c->rv[KU_LENGTH] = 100.0f;
    c->pv[KT_THING] = V(T_PIPE); c->pv[KT_WITH] = 750.0f; c->pv[KT_RING] = V(T_PRING); c->pv[KT_TUNE] = V(T_KEY);
    c->pv[KT_RATTLE] = 8.0f; c->pv[KT_SHAKE] = 0.0f; c->pv[KT_HAND] = 25.0f; c->pv[KT_WIDE] = 70.0f;
}

static void set_dial(sk_core *c, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    int w;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (c->v[p] == v)
        return;
    c->v[p] = (int16_t)v;
    for (w = 0; w < RO_WALKS; w++)
        if (RO_LEANS[w] == p)
            c->hand[w] = TICKS(4.0f);
    if (p == T_SECOND)
        c->event = 0.0f, c->hand[2] = TICKS(4.0f);
    c->stale = 1;
}
void sk_deep(sk_core *c, int p, int v) { set_dial(c, p, v); }
void sk_set(sk_core *c, int k, float v)
{
    const sk_par *q = &SK_PAR[k];
    set_dial(c, k, q->lo + (int)(p_clamp(v, 0.0f, 1.0f) * (float)(q->hi - q->lo) + 0.5f));
}
int sk_step(const sk_core *c) { return c->stopped ? -1 : (int)(c->ph >> 28); }

/* ------------------------------------------------------------------- the voices --- */
static void kick(sk_core *c, float vel)
{
    k_env e = { 0, 0, 1.0f, 0.0f, 0 };
    k_hit h = { vel, 43.65f, 30000.0f, 0, 0, 0, 0 };
    kx_strike(&c->k, &c->kv, vel);
    kv_rumble_strike(&c->rum, c->rv, &e, &h);
    c->duck = 1.0f;
    c->struck[L_KICK] = c->now_n | 1u;
}

static void bark(sk_core *c, int at, float vel)   /* the dog. at: which 32nd, for the screen */
{
    c->de = 1.0f;
    c->dv = vel;
    c->dd = 0.0f;
    c->bounce = 0.0f;
    c->struck[L_DOG] = c->now_n | 1u;
    c->bark[at & 31] = c->now_n | 1u;
}

static void knock(sk_core *c, float vel, uint32_t n)
{
    k_env e = { 0, 0, 1.0f, 0.0f, 0 };
    k_hit h = { vel, 43.65f * k_semis(c->wow), 0.0f, (uint8_t)(n & 15u), 0, 0, n };
    kv_metal_strike(&c->pipe, c->pv, &e, &h);
    c->struck[L_PIPE] = c->now_n | 1u;
}

/* ------------------------------------------------------------------- the wheel --- */
static void shove(sk_core *c, float a)   /* a: a detent is 1. Under 0: a drag */
{
    if (a > 0.0f) {
        float was = c->jerk;
        a = (a > 6.0f ? 6.0f : a) * PC(T_SHOVE);
        c->e = p_clamp(c->e + 0.055f * a * (1.0f - 0.45f * c->e), 0.0f, 1.0f);
        c->jerk = p_clamp(c->jerk + 0.45f * a, 0.0f, 1.3f);
        if (was < 0.4f && c->jerk >= 0.4f)   /* the bridge jumps: the player's own rhythm */
            bark(c, (int)(c->ph >> 27), 0.75f + 0.25f * c->jerk);
    } else
        c->e = p_clamp(c->e + 0.09f * a, 0.0f, 1.0f);
}

static void step(sk_core *c, int at)     /* the rim has come to 32nd `at` */
{
    int s = at >> 1;
    float light = p_clamp(PC(T_LOOSE) + 0.01f * c->lean[1], 0.0f, 1.0f), th, w;
    th = 1.36f - 0.88f * light - 0.62f * c->sp;   /* a place lighter than this rattles */
    w = WEIGHT[c->rim[s]];
    if (light < 0.02f)
        w = 0.0f;
    if (at & 1) {                        /* flat out it chatters between them */
        w = w > 0.0f && c->sp > 0.8f ? w - 0.12f : 0.0f;
        if (w > th)
            bark(c, at, 0.35f + 0.3f * p_clamp(2.0f * (w - th), 0.0f, 1.0f));
        return;
    }
    if (w > th)
        bark(c, at, 0.5f + 0.5f * p_clamp(2.0f * (w - th), 0.0f, 1.0f));
    if (FALLS[c->v[T_FALLS] & 3] >> s & 1u)
        kick(c, s == 0 ? 1.0f : s & 3 ? 0.8f : 0.93f);
    if (s == 0) {
        c->turn++;
        walks_turn(c);
        if (c->alone > 0 && !c->pinned && !c->brake)
            c->alone--;
        if (c->alone == 0 && c->v[T_SOMEONE] && c->e < 0.35f) {   /* somebody has come down the stairs */
            c->nudges = 3 + (int)(p_rndf(&c->dice) * (2.0f + 0.05f * V(T_SOMEONE)));
            c->alone = 10 + (int)((0.4f + p_rndf(&c->dice)) * (0.32f * (120.0f - V(T_SOMEONE))));
        }
    }
    if (c->nudges > 0 && (s == 2 || s == 9 || s == 13)) {
        shove(c, 2.0f + 1.6f * p_rndf(&c->dice));
        c->nudges--;
    }
    /* the pipe: the same few places, not every turn */
    if ((s == 5 || s == 14 || s == 7) && k_hash(c->turn, (uint32_t)s, 77u) < 0.75f * PC(T_POFTEN) * (s == 5 ? 1.0f : 0.45f))
        knock(c, 0.6f + 0.4f * k_hash(c->turn, (uint32_t)s, 5u), c->turn * 16u + (uint32_t)s);
}

static void wheel(sk_core *c)
{
    float hold = c->pinned ? 1.0f : PC(T_HOLD), e, off, th, to;
    int at;
    if (c->e > hold)
        c->e = hold + (c->e - hold) * (1.0f - per_tick((c->brake ? 0.35f : 0.42f * V(T_COAST))));
    else
        c->e += (hold - c->e) * per_tick(c->pinned ? 0.25f : 0.5f);
    e = c->e < 0.004f ? 0.0f : c->e;
    c->sp += (e - c->sp) * per_tick(0.16f);
    c->jerk *= 1.0f - per_tick(0.13f);
    to = c->stopped ? 0.0f : c->brake ? 0.62f : 1.0f;
    c->run += (to - c->run) * per_tick(to > c->run ? 0.3f : 0.45f);
    if (c->stopped && c->run < 0.02f)
        c->run = 0.0f;
    c->bpm = V(T_CRAWL) * p_exp2(c->sp * c->tone);   /* (tone: octaves from the crawl to the top, see dials) */
    /* off its centre: the heavy side is slow to come up and quick to go down. The slower it turns the more that counts */
    off = 0.62f * PC(T_LURCH) * (1.0f - 0.55f * c->sp);
    th = (V(T_HEAVY) + c->lean[2]) * (1.0f / 16.0f);
    {
        uint32_t p = c->ph - (uint32_t)(int32_t)((th - (float)(int)th) * 2147483520.0f) * 2u;
        c->rate = 1.0f + off * (p_sin(p + 0x40000000u) + 0.3f * p_sin(2u * p + 0x40000000u));
    }
    c->rate *= 1.0f + 0.35f * c->jerk;
    /* and the strings hear it */
    c->wow = -(1.0f - c->sp * (c->run < 1.0f ? c->run : 1.0f)) * 6.5f * PC(T_SAG) - 9.0f * (1.0f - (c->run < 1.0f ? c->run : 1.0f))
        + PC(T_FLUTTER) * (0.55f * (c->rate - 1.0f) + (0.14f + 0.12f * c->sp) * (p_sin(c->ph) + 0.3f * p_sin(2u * c->ph)) + (0.03f + 0.10f * c->sp) * p_sin(9u * c->ph))
        + 0.35f * c->jerk;
    if (c->run <= 0.0f)
        return;
    c->ph += p_inc(c->bpm * (1.0f / 240.0f) * c->rate * c->run * ((float)K_TICK * (P_TURN / P_SR)));
    at = (int)(c->ph >> 27);
    if (at != c->last) {
        c->last = at;
        step(c, at);
    }
}

/* ------------------------------------------------------------------ the strings --- */
static void strings(sk_core *c)
{
    float grip = PC(T_GRIP), cut, press, amp = 0.0f, want, sub = grip > 0.55f ? 1.6f * (grip - 0.55f) * (1.15f - 0.6f * c->sp) : 0.0f;
    float duty = 0.44f - 0.40f * grip, rn = 0.45f * grip * grip + 0.03f, jit = 0.022f * grip * grip, base = 87.307f * k_semis(V(T_KEY) + c->wow);
    float run = c->run < 1.0f ? c->run : 1.0f, stick = 2.0f / (1.0f - duty), slip = 2.0f / duty, drv = 1.0f + 2.6f * grip, bump, x, y;
    uint32_t i, j;
    want = ro_second(c);
    c->second += (want - c->second) * per_tick(0.09f);
    c->s[0].hz = base;
    c->s[1].hz = base * k_semis(-0.01f * V(T_BEAT));
    c->s[2].hz = base * k_semis(c->second + 0.004f * V(T_BEAT));
    bump = 1.0f - 0.38f * (1.0f - 0.5f * c->sp) * (0.5f - 0.5f * p_sin(c->ph + 0x20000000u));   /* the rim presses harder on one side */
    press = bump * (0.62f + 0.38f * c->sp + 0.3f * c->jerk) * run;
    cut = p_clamp(V(T_TONE) * p_exp2(c->lean[0] - 0.55f + 2.4f * c->sp + 0.7f * c->jerk + 1.1f * (bump - 0.8f) - 1.2f * PC(T_BREATH) * c->ducked), 60.0f, 9000.0f);
    p_svf_set(&c->fk, cut, 0.95f);
    EACH(i) c->a[i] = c->b[i] = 0.0f;
    for (j = 0; j < 3u; j++) {
        float gl = j == 0u ? 0.8f : j == 1u ? 0.75f : 0.38f, gr = j == 0u ? 0.75f : j == 1u ? 0.42f : 0.82f;
        uint32_t ph = c->s[j].ph, inc = p_hz(c->s[j].hz * (1.0f + jit * c->s[j].jit)), was;
        float lev = c->s[j].sub;
        EACH(i) {
            was = ph;
            ph += inc;
            if (ph < was) {              /* it let go, and was caught again: never quite as long, or as wide, as the last time */
                c->s[j].jit = p_noise(&c->nz);
                c->s[j].noise += 1.0f;
                inc = p_hz(c->s[j].hz * (1.0f + jit * c->s[j].jit));
                c->s[j].noise = c->s[j].noise > 1.5f ? 0.0f : c->s[j].noise;
                lev = 1.0f - (c->s[j].noise > 0.5f ? sub : 0.0f) + 0.25f * grip * grip * p_noise(&c->nz);
            }
            x = (float)(ph >> 8) * (1.0f / 16777216.0f);
            if (x < 1.0f - duty)
                y = -1.0f + stick * x;
            else
                y = 1.0f - slip * (x - 1.0f + duty) + rn * 1.6f * p_noise(&c->nz);
            y *= lev;
            c->a[i] += gl * y;
            c->b[i] += gr * y;
        }
        c->s[j].ph = ph;
        c->s[j].sub = lev;
    }
    /* the box they are on, and how far open it is */
    EACH(i) {
        float l = c->a[i] * press, r = c->b[i] * press;
        l = p_soft(drv * 0.55f * l) + rn * 0.35f * press * p_noise(&c->nz);
        r = p_soft(drv * 0.55f * r) + rn * 0.35f * press * p_noise(&c->nz);
        l = p_svf_run(&c->fl, &c->fk, l).lp + 0.35f * p_svf_run(&c->bl, &c->bk, l).bp;
        r = p_svf_run(&c->fr, &c->fk, r).lp + 0.35f * p_svf_run(&c->br, &c->bk, r).bp;
        c->a[i] = l;
        c->b[i] = r;
        amp += k_abs(l);
    }
    c->loud = c->loud + 0.02f * (amp * (1.0f / (float)K_TICK) - c->loud);
}

/* ---------------------------------------------------------------------- the dog --- */
static int dog(sk_core *c, float *out)   /* the bridge's foot jumps and lands, quicker and lower each time; what it lands with is the string */
{
    float d = PC(T_DDIRT), len, m, hz, y, x, z, g, bounce;
    uint32_t i, inc;
    if (c->de < 1e-4f)
        return 0;
    len = V(T_DLENGTH) * (1.25f - 0.45f * c->sp);
    m = k_fall60(2.2f * len);
    hz = V(T_DTONE) * (0.86f + 0.3f * c->sp + 0.12f * c->dv);
    p_svf_set(&c->dk, p_clamp(hz, 200.0f, 9000.0f), 3.2f - 1.8f * d);
    p_svf_set(&c->dk2, p_clamp(1.83f * hz, 200.0f, 12000.0f), 4.0f - 1.5f * d);
    inc = p_hz(c->s[0].hz * 2.0f);
    g = c->dv * (1.0f + 1.4f * d);
    EACH(i) {
        c->dp += inc;
        c->dn += 1.0f;
        c->bounce += (38.0f + 0.02f * 1000.0f * (1.0f - c->de) * 3.0f) * (1.0f / P_SR);   /* 38 to about 98 a second */
        if (c->bounce >= 1.0f)
            c->bounce -= 1.0f;
        bounce = 1.0f - c->bounce;
        bounce *= bounce * bounce;
        x = (float)(c->dp >> 8) * (1.0f / 16777216.0f);
        x = x < 0.12f ? 1.0f : -0.12f;   /* the string hits the foot once a swing */
        z = p_noise(&c->nz);
        y = (0.25f + 0.75f * bounce) * c->de * (x * (0.9f - 0.3f * d) + z * (0.35f + 0.9f * d));
        c->dd += 0.05f * (1.0f - c->dd); /* half a millisecond in */
        y *= c->dd;
        y = p_svf_run(&c->d1, &c->dk, y).bp + 0.6f * p_svf_run(&c->d2, &c->dk2, y).bp;
        out[i] += g * p_soft((1.0f + 3.0f * d) * y);
        c->de *= m;
    }
    return 1;
}

/* --------------------------------------------------------------------- together --- */
static void tick(sk_core *c)
{
    k_env e = { c->dry, c->wetk, 1.0f, 0.0f, 0 };
    float *const l = c->l, *const r = c->r, *const a = c->a, *const b = c->b;
    float g, x, y, dl, wet;
    uint32_t i;
    int j;
    if (!(c->tick & 15u) || c->stale) {
        if (!(c->tick & 15u))
            walks_run(c);
        c->tone = V(T_TOP) > V(T_CRAWL) ? log_2(V(T_TOP) / V(T_CRAWL)) : 0.0f;
        dials(c);
        c->stale = 0;
    }
    if (!(c->tick & 63u))
        walls(c);
    c->tick++;
    wheel(c);
    for (j = 0; j < RO_LANES; j++) {
        x = c->v[T_LKICK + j] <= SK_PAR[T_LKICK + j].lo || c->mute >> j & 1u ? 0.0f : k_gain(0.1f * V(T_LKICK + j));
        c->g[j] += 0.03f * (x - c->g[j]);
    }
    c->ducked += 0.2f * (c->duck - c->ducked);
    c->duck *= 0.9955f - 0.003f * c->sp;
    wet = c->wet;
    /* the kick, and its rumble */
    EACH(i) c->dry[i] = l[i] = r[i] = c->il[i] = c->ir[i] = 0.0f;
    kx_run(&c->k, &c->kv, c->dry, K_TICK, 0u);
    g = 0.20f * c->g[L_KICK];
    EACH(i) c->dry[i] *= g;
    k_lowroom_run(&c->low, c->dry, c->wetk);
    if (kv_rumble_run(&c->rum, c->rv, &e, l, r, K_TICK)) {
        g = 0.7f * PC(T_RUMBLE);
        EACH(i) l[i] *= g;
    }
    EACH(i) {
        l[i] += c->dry[i];
        r[i] = l[i];
        x = 0.05f * wet * c->dry[i];
        c->il[i] += x; c->ir[i] += x;
    }
    /* the strings */
    strings(c);
    dl = 1.0f - 0.7f * PC(T_BREATH) * c->ducked;
    g = 0.25f * c->g[L_STRING] * dl;
    x = 1.0f - 0.45f * wet;
    y = 0.75f * wet;
    EACH(i) {
        float hl = p_svf_run(&c->h1, &c->hk, a[i]).hp;   /* (the left's lowest octave is the kick's) */
        l[i] += g * x * (0.35f * a[i] + 0.65f * hl); r[i] += g * x * b[i];
        c->il[i] += g * y * a[i]; c->ir[i] += g * y * b[i];
    }
    /* the dog */
    EACH(i) a[i] = b[i] = 0.0f;
    if (dog(c, a)) {
        g = 0.30f * c->g[L_DOG];
        x = 1.0f - 0.75f * wet;
        y = 1.15f * wet;
        EACH(i) {
            float z = g * a[i];
            l[i] += 0.8f * x * z; r[i] += 1.1f * x * z;
            c->il[i] += y * z; c->ir[i] += 0.8f * y * z;
        }
    }
    /* the pipe: further off than the rest */
    EACH(i) a[i] = b[i] = 0.0f;
    if (kv_metal_run(&c->pipe, c->pv, &e, a, b, K_TICK)) {
        g = 0.28f * c->g[L_PIPE];
        x = 0.8f * (1.0f - 0.85f * wet);
        y = 0.25f + 1.1f * wet;
        EACH(i) {
            l[i] += g * x * a[i]; r[i] += g * x * b[i];
            c->il[i] += g * y * a[i]; c->ir[i] += g * y * b[i];
        }
    }
    k_tile_run(&c->tile, c->il, c->ir, c->tl, c->tr, K_TICK);
    g = 1.0f - 0.45f * c->ducked;
    EACH(i) {
        l[i] += g * c->tl[i];
        r[i] += g * c->tr[i];
        c->out[2 * i] = 0.95f * p_soft(1.6f * l[i]);
        c->out[2 * i + 1] = 0.95f * p_soft(1.6f * r[i]);
    }
    c->now_n += K_TICK;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->at_n >= K_TICK) {
            tick(c);
            c->at_n = 0;
        }
        lr[2 * i] = c->out[2 * c->at_n];
        lr[2 * i + 1] = c->out[2 * c->at_n + 1];
        c->at_n++;
    }
}

void ro_do(sk_core *c, int what, int a, int b)
{
    int w;
    if (what == RO_PUSH) {
        shove(c, (float)a);
        c->alone = 18;                   /* they leave you to it */
        c->nudges = 0;
    } else if (what == RO_PIN_IT) {
        c->pinned = (uint8_t)(a != 0);
        c->alone = 18;
        c->nudges = 0;
    } else if (what == RO_BRAKE)
        c->brake = (uint8_t)(a != 0);
    else if (what == RO_STOP)
        c->stopped = (uint8_t)(a != 0);
    else if (what == RO_MUTE)
        c->mute = (uint8_t)a;
    else if (what == RO_WEIGHT)
        c->rim[a & 15] = (uint8_t)(b < 0 ? 0 : b > 4 ? 4 : b);
    else if (what == RO_ANCHOR)
        for (w = 0; w < RO_WALKS; w++)
            c->fade[w] = c->lean[w] = 0.0f, c->hand[w] = 0;
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int i;
    sk_zero(c, sizeof *c);
    p_rng_seed(&c->dice, seed * 2654435761u + 11u);
    c->nz = seed * 40503u + 1u;
    c->rum.nz = seed + 3u;
    c->k.nz = seed + 5u;
    c->pipe.nz = seed + 9u;
    for (i = 0; i < SK_DEEP; i++)
        c->v[i] = SK_PAR[i].def;
    for (i = 0; i < 16; i++)
        c->rim[i] = RO_RIM[i];
    for (i = 0; i < 3; i++)
        c->s[i].sub = 1.0f;
    c->second = 7.0f;
    walks_new(c);
    for (i = 0; i < RO_WALKS; i++)
        c->amt[i] = c->fade[i] = 1.0f;
    c->ph = 0u - 0x04000000u;            /* the first kick comes at once */
    c->last = (int32_t)(c->ph >> 27);
    c->e = c->sp = 0.42f;                /* somebody has just let go of it */
    c->run = 1.0f;
    c->alone = 14;
    c->at_n = K_TICK;
    p_svf_set(&c->hk, 95.0f, 0.7f);
    p_svf_set(&c->bk, 610.0f, 2.2f);
    k_lowroom_init(&c->low, mem);
    k_tile_init(&c->tile, mem + KR_LOW_FLOATS);
}

const ro_skin RO_SKIN[RO_SKINS] = {
    { "CELLAR", { { 0, 0 } } },
    { "BARREL", { { T_CRAWL, 50 }, { T_TOP, 104 }, { T_GRIP, 16 }, { T_LURCH, 62 }, { T_CELLAR, 66 }, { T_COAST, 40 }, { T_SAG, 75 }, { T_TONE, 260 }, { T_KTUNE, 360 }, { T_KLENGTH, 700 }, { T_LOOSE, 43 }, { T_DTONE, 620 }, { T_DLENGTH, 170 }, { T_PIPE, 2 }, { T_LSTRING, 20 }, { 0, 0 } } },
    { "CHAIN", { { T_CRAWL, 72 }, { T_TOP, 136 }, { T_GRIP, 30 }, { T_LURCH, 22 }, { T_CELLAR, 34 }, { T_LOOSE, 74 }, { T_DTONE, 1900 }, { T_DDIRT, 72 }, { T_DLENGTH, 42 }, { T_TONE, 300 }, { T_KDIRT, 62 }, { T_KKNOCK, 60 }, { T_LSTRING, -50 }, { T_PIPE, 13 }, { T_POFTEN, 60 }, { 0, 0 } } },
    { "CHOKE", { { T_GRIP, 88 }, { T_CRAWL, 58 }, { T_LURCH, 48 }, { T_TONE, 760 }, { T_BEAT, 24 }, { T_SECOND, 12 }, { T_KEY, -2 }, { T_CELLAR, 28 }, { T_LOOSE, 40 }, { T_DTONE, 800 }, { T_BREATH, 85 }, { T_KDIRT, 58 }, { T_LSTRING, -20 }, { T_POFTEN, 15 }, { 0, 0 } } },
    { "UNDERTAKER", { { T_CRAWL, 44 }, { T_TOP, 88 }, { T_FALLS, 1 }, { T_KLENGTH, 950 }, { T_KTUNE, 380 }, { T_RUMBLE, 120 }, { T_CELLAR, 82 }, { T_SIZE, 180 }, { T_GRIP, 38 }, { T_SECOND, 15 }, { T_COAST, 60 }, { T_PIPE, 1 }, { T_PRING, 320 }, { T_POFTEN, 70 }, { T_DTONE, 700 }, { 0, 0 } } },
};
void ro_wear(int16_t *v, int k)
{
    int i;
    for (i = 0; i < SK_DEEP; i++)
        if (i != T_HOLD && i != T_SOMEONE && i != T_WANDER && i != T_SHOVE)   /* those are yours */
            v[i] = SK_PAR[i].def;
    for (i = 0; i < 16 && RO_SKIN[k].d[i].v; i++)
        v[RO_SKIN[k].d[i].p] = RO_SKIN[k].d[i].v;
}

/* the slow ones are about what happens over minutes, or after a shove: put them where a quarter of a minute shows it */
void ro_start(sk_core *c, int p)
{
    if (p < 0) {
        c->e = c->sp = 0.6f;
        c->alone = 3;
        return;
    }
    if (p == T_SOMEONE)
        c->alone = 0, c->e = c->sp = 0.0f;
    else if (p == T_SHOVE)
        c->alone = 200, c->nudges = 30, c->e = c->sp = 0.0f;
    else if (p == T_WANDER) {
        int w, i;
        for (w = 0; w < RO_WALKS; w++)
            for (i = 0; i < RO_LONGEST; i++)
                c->ring[w][i] = (int16_t)(i < 8 ? 4000 * i : 32000);
    }
    c->mute = (uint8_t)(p >= T_KTUNE && p <= T_FALLS ? 0x0E : p >= T_TONE && p <= T_BREATH ? 0x0C : p >= T_LOOSE && p <= T_DDIRT ? 0x0B : p >= T_PIPE && p <= T_POFTEN ? 0x07 : p >= T_LKICK ? 0x0F ^ 1 << (p - T_LKICK) : 0);
}
