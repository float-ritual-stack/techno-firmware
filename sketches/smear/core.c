/* SPDX-License-Identifier: MPL-2.0 */
#include "core.h"

const char *const SK_KNOB[] = { "GRAIN", "SMEAR", "WET", "SWEAT" };
const float SK_DEF[] = { 0.5f, 0.5f, 0.5f, 0.5f };

#define NEED(p, not, use) (p) + 1, not, use
#define NONE 0, 0, 0
const sk_par SK_PAR[SK_DEEP] = {
    { "grain", "", "LEFT: DARK BREATH AND STEAM.  RIGHT: METAL AND GRIT", -100, 100, 0, 0, NONE },
    { "smear", "", "LEFT: A CRISP TICK.  RIGHT: A BLUR WITH NO FRONT EDGE", -100, 100, 0, 0, NONE },
    { "wet", "", "LEFT: BESIDE YOUR EAR.  RIGHT: ONLY THE WALLS ARE LEFT", -100, 100, 0, 0, NONE },
    { "sweat", "", "LEFT: BIG, DRY AIR.  RIGHT: LOW, DULL, PUSHED BY THE KICK", -100, 100, 0, 0, NONE },
    { "tone", "HZ", "HOW HIGH THE HIT SITS", 300, 9000, 3700, 0, NONE },
    { "length", "MS", "HOW LONG THE HIT ITSELF LASTS, BEFORE THE ROOM", 8, 400, 70, 0, NONE },
    { "soft", "MS", "HOW SLOWLY IT STARTS.  MORE: THE TICK GOES", 0, 60, 6, 0, NONE },
    { "fall", "%", "LEFT: IT RISES, LIKE A DROP.  RIGHT: IT SIGHS DOWN", -100, 100, 0, 0, NONE },
    { "narrow", "%", "LEFT: OPEN AIR.  RIGHT: IT RINGS ON ONE NOTE", 0, 100, 18, 0, NONE },
    { "metal", "%", "FROM NOISE TO A THIN SHEET OF METAL", 0, 100, 25, 0, NONE },
    { "grit", "%", "THE NOISE BREAKS UP INTO GRAINS", 0, 100, 0, 0, NONE },
    { "drop", "%", "FROM NOISE TO A WATER DROP.  LEVEL FOLLOWS IT", 0, 100, 0, 0, NONE },
    { "dry", "%", "THE HIT ITSELF, WITHOUT THE ROOM", 0, 100, 12, 0, NONE },
    { "room", "%", "HOW MUCH OF THE ROOM YOU HEAR", 0, 150, 100, 0, NONE },
    { "blur", "MS", "THE FIRST ECHOES SPREAD OUT OVER THIS LONG", 2, 120, 45, 0, NEED(T_ROOM, 0, 80) },
    { "ring-out", "MS", "HOW LONG THE ROOM RINGS ON.  FAR RIGHT: IT NEVER QUITE STOPS", 100, 24000, 900, 0, NEED(T_ROOM, 0, 80) },
    { "size", "%", "LEFT: A TOILET STALL.  RIGHT: AN EMPTY POOL", 40, 200, 100, 0, NEED(T_ROOM, 0, 80) },
    { "dull", "HZ", "HOW MUCH TOP THE WALLS LEAVE.  LOWER: STEAMED UP", 700, 11000, 3900, 0, NEED(T_ROOM, 0, 80) },
    { "flutter", "%", "TWO BARE WALLS THROW IT BACK AND FORTH", 0, 100, 25, 0, NEED(T_ROOM, 0, 80) },
    { "sway", "%", "THE WALLS MOVE.  OVER 100: IT SWINGS FROM SIDE TO SIDE", 0, 400, 40, 0, NEED(T_ROOM, 0, 80) },
    { "loud-by", "DB", "HOW MUCH LOUDER OR SOFTER EACH HIT IS.  0: ALL AS LOUD", 0, 240, 50, 1, NEED(T_VARY, 0, 100) },
    { "side-by", "%", "HOW FAR LEFT AND RIGHT THE HITS LAND", 0, 100, 60, 0, NEED(T_VARY, 0, 100) },
    { "tone-by", "ST", "HOW MUCH HIGHER OR LOWER EACH HIT IS.  0: ALL ON ONE NOTE", 0, 240, 40, 1, NEED(T_VARY, 0, 100) },
    { "length-by", "%", "HOW MUCH LONGER OR SHORTER EACH HIT IS", 0, 100, 40, 0, NEED(T_VARY, 0, 100) },
    { "wet-by", "%", "SOME HITS CLOSE BY, SOME DEEP IN THE ROOM", 0, 100, 45, 0, NEED(T_VARY, 0, 100) },
    { "far", "%", "LEFT: LOUD HITS SPLASH.  RIGHT: SOFT HITS ARE FAR AWAY", -100, 100, 50, 0, NEED(T_VLOUD, 0, 60) },
    { "late-by", "MS", "HOW LATE A HIT MAY COME.  NEVER EARLY", 0, 25, 4, 0, NEED(T_VARY, 0, 100) },
    { "change", "A BAR", "HOW MANY OF THE 16 HITS GET A NEW TOUCH EACH BAR", 0, 16, 2, 0, NEED(T_VARY, 0, 100) },
    { "wander", "BARS", "ALL HITS LEAN ONE WAY AND BACK IN SO LONG.  0: NEVER", 0, 64, 16, 0, NEED(T_VARY, 0, 100) },
    { "duck", "%", "HOW HARD THE KICK PUSHES THE ROOM DOWN.  OVER 100: AND HOLDS IT", 0, 200, 82, 0, NONE },
    { "back", "MS", "HOW LONG THE ROOM TAKES TO SWELL BACK UP", 40, 1500, 200, 0, NEED(T_DUCK, 0, 80) },
    { "level", "DB", "HOW LOUD THIS SOUND IS", -240, 120, 40, 1, NONE },
    { "vary", "%", "HOW DIFFERENT THE HITS ARE FROM EACH OTHER.  0: ALL THE SAME", 0, 200, 100, 0, NONE },
    { "kick", "", "WHICH KICK IS UNDER IT, OR NONE", 0, SM_KICKS, 1, 0, NONE },
    { "kick-level", "DB", "HOW LOUD THE KICK IS", -240, 60, 0, 1, NEED(T_KICK, 0, 1) },
    { "pattern", "", "WHERE THE HITS FALL.  WHITE KEYS CHANGE IT HERE", 0, SM_PATTERNS - 1, 0, 0, NONE },
    { "tempo", "BPM", "HOW FAST", 60, 170, 126, 0, NONE },
    { "swing", "%", "50 IS STRAIGHT.  MORE: EVERY SECOND 16TH COMES LATER", 50, 70, 54, 0, NONE },
};
const char *const SM_PATTERN[SM_PATTERNS] = { "ALL 16", "ALL, ROLLING", "OFF-BEATS", "8THS", "GALLOP", "GAPS", "LIMP", "SPARSE" };
const uint16_t SM_STEPS[SM_PATTERNS] = { 0xFFFF, 0xFFFF, 0x4444, 0x5555, 0xCCCC, 0xEFBE, 0xB5AD, 0x4A44 };
const uint16_t SM_SOFT[SM_PATTERNS] = { 0xAAAA, 0xBBBB, 0, 0x1111, 0x8888, 0xAAAA, 0xA121, 0x0800 };
const uint16_t SM_HARD[SM_PATTERNS] = { 0x4444, 0x4040, 0, 0, 0, 0x0404, 0x0404, 0 };
const char *const SM_KICK[SM_KICKS + 1] = { "NONE", "SIMMER", "RED LINE", "WAREHOUSE", "FAR BELOW", "DRY WOOD" };

const sm_sound SM_SOUND[SM_SOUNDS] = {
#include "sounds.h"
};
/* HAT GREMLIN's bar: the sixteen touches lf1m held with KEEP BAR on 2026-12-23, and where the shared lean stood, exactly as their page had them (the
 * emulator's log, played again). A row: loudness, side, tone, length, wetness, lateness */
const sm_bar SM_GREMLIN_BAR = {
    {
      { 0.815073967f, -0.543053091f, -0.931593359f, 0.0595289879f, -0.0393551774f, 0.794645369f, -0.486796945f, -0.604471624f,
        0.545035124f, -0.0566450283f, 0.0532684214f, 0.177691355f, -0.760379374f, -0.0309952274f, 0.142804012f, -0.673308969f },
      { 0.901575685f, -0.259217441f, 0.565669537f, -0.407590896f, -0.782449841f, -0.869663358f, 0.0917553529f, 0.313688993f,
        0.505549073f, -0.592808604f, -0.130317509f, 0.166094705f, 0.956265867f, 0.900821924f, -0.912918866f, 0.191813052f },
      { 0.0951182917f, -0.751086652f, -0.0703029931f, -0.619711161f, -0.253762126f, -0.937568426f, 0.370575935f, -0.357585281f,
        0.279662132f, -0.223331049f, -0.179423451f, -0.735928833f, 0.422980249f, -0.329792172f, -0.828538895f, 0.775489092f },
      { -0.581318498f, -0.673049212f, -0.737185538f, 0.675273955f, 0.808457255f, -0.209454447f, 0.304040998f, 0.835932493f,
        -0.37429437f, 0.366184443f, -0.717309892f, 0.510427177f, -0.722510397f, -0.135526702f, 0.890359223f, -0.323007196f },
      { 0.8971982f, -0.654102802f, -0.00257457932f, -0.979514301f, 0.449160695f, -0.304065287f, 0.207854912f, 0.980592668f,
        -0.6335361f, -0.356636196f, -0.474659175f, -0.721071064f, -0.996777117f, 0.0650697276f, 0.662018895f, -0.494636476f },
      { -0.317445606f, 0.327145308f, 0.0210116412f, 0.875061154f, -0.378496259f, -0.0335042067f, -0.115949877f, -0.468235731f,
        -0.48582539f, 0.623642206f, 0.835424364f, -0.335253805f, -0.94568783f, -0.527410805f, -0.0464883186f, -0.495593816f },
    },
    { 1599362040u, 1704228962u, 2688752044u, 4181872286u, 3640588248u, 1091452314u },
};

/* THUMP's (sketches/thump/kicks.h), as it plays them: TUNE TOP DROP BEND, CLICK TONE LENGTH GLUE, SQUARE FOLD GROWL SKIN, DRIVE DARK SHUT
 * NOISE, HOLD LENGTH SHAPE DRIFT, RUMBLE TONE GRIT BACK, LEVEL */
static const int16_t KICK[SM_KICKS][25] = {
    { 375, 195, 74, 40, 50, 1800, 30, 60, 0, 0, 0, 0, 30, 2600, 20, 10, 40, 430, 0, 0, 62, 110, 40, 170, -61 },
    { 460, 205, 34, 0, 40, 3000, 30, 0, 0, 0, 0, 0, 14, 12000, 0, 0, 11, 950, 0, 0, 0, 105, 30, 200, -24 },
    { 460, 226, 20, 0, 55, 1300, 30, 0, 0, 0, 0, 0, 16, 12000, 0, 0, 0, 570, 0, 0, 0, 105, 30, 200, -12 },
    { 350, 180, 60, -40, 12, 600, 60, 100, 0, 0, 10, 20, 18, 420, 60, 20, 10, 700, -20, 12, 80, 75, 35, 260, -16 },
    { 620, 216, 10, -30, 60, 1900, 40, 60, 0, 0, 0, 55, 11, 5000, 0, 0, 0, 150, 0, 8, 0, 105, 30, 200, 47 },
};

/* ------------------------------------------------------------------ dials --- */
/* what is wide goes by its ratios, near enough (sketches/thump/core.c) */
static float taper(int p, float r)
{
    const char u = SK_PAR[p].unit[0];
    return p == T_SOFT || p == T_VLATE ? 0.4f * r : u == 'H' || u == 'M' ? 0.22f * r : 0.0f;
}
/* six dials go further than they did in the first build. Up to where each ended then, the first 0.4 of its travel is its whole old travel, as it
 * was: a push, a mix of two sounds or a cousin (all by sm_part) comes out where it did. The new part has the rest */
#define OLD_PART 0.4f
static float old_hi(int p)               /* 0: it goes as far as it always did */
{
    return p == T_TIME ? 4000.0f : p == T_BACK ? 500.0f : p == T_SWAY || p == T_DUCK ? 100.0f : p == T_VLOUD || p == T_VTONE ? 120.0f : 0.0f;
}
float sm_part(int p) { return old_hi(p) > 0.0f ? OLD_PART : 1.0f; }
static float bend(float x, float r, float k) { return k > 0.0f ? x / (x + k) * (r + k) / r : x / r; }
static float unbend(float q, float r, float k)
{
    if (k <= 0.0f)
        return q * r;
    q *= r / (r + k);
    return k * q / (1.0f - q);
}
float sm_pos(int p, float v)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi, old = old_hi(p);
    if (old > 0.0f && v > old)
        return OLD_PART + (1.0f - OLD_PART) * bend(v - old, hi - old, p == T_TIME ? 0.22f * (hi - old) : 0.0f);
    hi = old > 0.0f ? old : hi;
    return sm_part(p) * bend(v - lo, hi - lo, taper(p, hi - lo));
}
int sm_at(int p, float pos)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi, old = old_hi(p), q = p_clamp(pos, 0.0f, 1.0f);
    if (old > 0.0f && q > OLD_PART)
        return (int)(old + unbend((q - OLD_PART) * (1.0f / (1.0f - OLD_PART)), hi - old, p == T_TIME ? 0.22f * (hi - old) : 0.0f) + 0.5f);
    hi = old > 0.0f ? old : hi;
    return SK_PAR[p].lo + (int)(unbend(q / sm_part(p), hi - lo, taper(p, hi - lo)) + 0.5f);
}

/* what each fat dial pushes, and how far along that value's own dial at -100 and at 100 */
static const struct { uint8_t fat, p; int8_t lo, hi; } PUSH[] = {
    { T_GRAIN, T_METAL, -100, 75 }, { T_GRAIN, T_GRIT, 0, 55 }, { T_GRAIN, T_TONE, -30, 0 }, { T_GRAIN, T_NARROW, 0, 22 }, { T_GRAIN, T_FALL, 18, 0 }, { T_GRAIN, T_LEVEL, -11, -14 },
    { T_SMEAR, T_SOFT, -60, 55 }, { T_SMEAR, T_BLUR, -70, 50 }, { T_SMEAR, T_LENGTH, -40, 25 }, { T_SMEAR, T_TIME, -25, 15 }, { T_SMEAR, T_DRY, 25, -30 },
    { T_WET, T_DRY, 75, -100 }, { T_WET, T_ROOM, -65, 22 }, { T_WET, T_TIME, -15, 14 }, { T_WET, T_LEVEL, -14, 0 },
    { T_SWEAT, T_DULL, 28, -48 }, { T_SWEAT, T_SIZE, 45, -30 }, { T_SWEAT, T_TONE, 8, -20 }, { T_SWEAT, T_DUCK, -40, 18 }, { T_SWEAT, T_TIME, 18, -10 }, { T_SWEAT, T_LEVEL, -6, 8 },
};
#define NPUSH ((int)(sizeof PUSH / sizeof PUSH[0]))
static float pushed(const sm_set *s, int p)
{
    float d = 0.0f;
    int i;
    for (i = 0; i < NPUSH; i++)
        if (PUSH[i].p == p) {
            float f = 0.01f * (float)s->fat[PUSH[i].fat];
            d += 0.01f * (f < 0.0f ? -f * (float)PUSH[i].lo : f * (float)PUSH[i].hi);
        }
    return d * sm_part(p);
}
void sm_load(sm_set *s, const int16_t *own)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        s->pos[i] = sm_pos(T_OWN + i, (float)own[i]);
    for (i = 0; i < 4; i++)
        s->fat[i] = 0;
    s->far = 0;
}
int sm_value(const sm_set *s, int p)
{
    float x;
    if (p < T_OWN)
        return s->fat[p];
    x = s->pos[p - T_OWN];
    if (s->far > 0)
        x = k_mix(x, sm_pos(p, (float)SM_SOUND[s->other].v[p - T_OWN]), 0.01f * (float)s->far);
    return sm_at(p, x + pushed(s, p));
}
static float lg2(float x)                /* log2 to 0.01, x > 0 */
{
    union { float f; uint32_t u; } b;
    float m;
    int e;
    b.f = x;
    e = (int)(b.u >> 23) - 127;
    b.u = (b.u & 0x7FFFFFu) | 0x3F800000u;
    m = b.f;
    return (float)e + (-0.33582878f * m + 2.0f) * m - 1.65871022f;
}
/* how loud a hit is, in dB beside itself without a drop in it. The drop is a clean note: beside open or gritty air it is up to 17 dB
 * louder, beside a narrow band about as loud. (Fitted to 260 sounds as they come out of the room: within 2 dB, mostly) */
static float drop_db(const sm_set *s)
{
    float d = 0.01f * (float)sm_value(s, T_PING), n = 0.01f * (float)sm_value(s, T_NARROW), m = 0.01f * (float)sm_value(s, T_METAL);
    float soft = lg2(1.0f + 5.0f * (float)sm_value(s, T_SOFT) / ((float)sm_value(s, T_LENGTH) + 5.0f));
    float k = 15.7f - (27.0f + 8.5f * n) * n + (10.4f - 8.6f * m) * m + 0.049f * (float)sm_value(s, T_GRIT) - 3.3f * soft + 2.3f * lg2((float)sm_value(s, T_TONE) * (1.0f / 2000.0f));
    float air = 1.0f - 0.85f * d;
    return 3.0103f * lg2(air * air + d * d * k_gain(2.0f * k));   /* (twice: a power) */
}
/* how loud a sound is in the room, in dB, LEVEL left out. Only good for the difference between two that are close, as a cousin is: fitted to
 * 2420 cousins of the 22 sounds (all sixteen steps, K-weighted, 12 s each), it leaves 0.75 dB rms of their 1.9, and 95 of 100 within 1.7 */
float sm_loud(const sm_set *s)
{
#define S(p) ((float)sm_value(s, p))
    float soft = lg2(1.0f + 5.0f * S(T_SOFT) / (S(T_LENGTH) + 5.0f));
    return 0.87f * drop_db(s) + 2.86f * lg2(S(T_LENGTH) * (1.0f / 50.0f)) - 2.8f * soft + 2.1f * lg2(S(T_DULL) * (1.0f / 3000.0f)) +
           4.63f * lg2(0.01f * S(T_ROOM) + 0.05f) - 1.24f * lg2(S(T_BACK) * 0.01f) - 2.5f * lg2(S(T_TONE) * (1.0f / 2000.0f)) * 0.01f * S(T_VTONE) +
           0.01f * (27.25f * S(T_NARROW) - 6.46f * S(T_METAL) - 4.98f * S(T_GRIT) + 1.31f * S(T_PING) + 5.14f * S(T_DRY) + 1.98f * S(T_VLOUD) -
                    1.66f * S(T_VWET) - 1.95f * S(T_DUCK) - 3.01f * S(T_VLENGTH));
#undef S
}
void sm_turn(sm_set *s, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    float was;
    int i;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (p < T_OWN) {
        s->fat[p] = (int16_t)v;
        return;
    }
    if (s->far > 0) {                    /* on the way to another sound: it stops here, and here is a sound of its own */
        for (i = 0; i < T_NOWN; i++)
            s->pos[i] = k_mix(s->pos[i], sm_pos(T_OWN + i, (float)SM_SOUND[s->other].v[i]), 0.01f * (float)s->far);
        s->far = 0;
    }
    was = p == T_PING ? drop_db(s) : 0.0f;
    s->pos[p - T_OWN] = sm_pos(p, (float)v) - pushed(s, p);
    if (p == T_PING)                     /* DROP takes LEVEL along: another sound, not a louder one. (And back again, with what a hand did to LEVEL) */
        s->pos[T_LEVEL - T_OWN] += (was - drop_db(s)) * 10.0f / (float)(SK_PAR[T_LEVEL].hi - SK_PAR[T_LEVEL].lo);
}

/* --------------------------------------------------------------- the core --- */
#define V(p) ((float)c->v[p])
#define SHARE(p) (0.01f * (float)c->v[p])

/* a big room rings longer than a small one with the same walls: TIME is SIZE 100's. o: a sound's own values */
#define O(p) ((float)o[(p) - T_OWN])
static void walls(sk_core *c, const int16_t *o)
{
    float size = 0.01f * O(T_SIZE);
    k_tile_set(&c->tile, O(T_BLUR), O(T_TIME) * p_sqrt(size), size, O(T_DULL), 0.01f * O(T_RING), 0.01f * O(T_SWAY));
}

static void hear(sk_core *c)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        c->v[T_OWN + i] = (int16_t)sm_value(&c->set, T_OWN + i);
    c->level = 0.84f * k_gain(0.1f * V(T_LEVEL));
    walls(c, c->v + T_OWN);
    c->moved = 0;
}

static void kick_set(sk_core *c)
{
    const int16_t *o = KICK[c->v[T_KICK] ? c->v[T_KICK] - 1 : 0];
    kx_vals *k = &c->kv;
    k->rest = 0.1f * (float)o[0];
    k->top = k->rest * k_semis(0.1f * (float)o[1]);
    k->drop = (float)o[2];
    k->bend = 0.01f * (float)o[3];
    k->click = (float)o[4];
    k->click_at = (float)o[5];
    k->click_ms = 0.1f * (float)o[6];
    k->glue = 0.01f * (float)o[7];
    k->square = 0.01f * (float)o[8];
    k->fold = 0.01f * (float)o[9];
    k->growl = 0.01f * (float)o[10];
    k->skin = 0.01f * (float)o[11];
    k->drive = 0.1f * (float)o[12];
    k->dark = (float)o[13];
    k->shut = 0.01f * (float)o[14];
    k->noise = 0.01f * (float)o[15];
    k->hold = (float)o[16];
    k->length = (float)o[17];
    k->shape = 0.01f * (float)o[18];
    k->drift = 0.01f * (float)o[19];
    c->rumble = 0.01f * (float)o[20];
    c->rv[KU_TONE] = (float)o[21];
    c->rv[KU_GRIT] = (float)o[22];
    c->rv[KU_BACK] = (float)o[23];
    c->k_level = 0.52f * k_gain(0.1f * (float)o[24]);
    c->k_gain = c->v[T_KICK] ? k_gain(0.1f * V(T_KICKLEVEL)) : 0.0f;
}

static float dice(sk_core *c) { return p_noise(&c->wnz); }   /* -1..1 */

void sm_reroll(sk_core *c)
{
    int p, s;
    for (p = 0; p < TW_N; p++)
        for (s = 0; s < 16; s++)
            c->touch[p][s] = dice(c);
}
void sm_touch(sk_core *c, int freeze) { c->frozen = (uint8_t)freeze; }
static void copy_bar(sk_core *c, sm_bar *to, const sm_bar *from)   /* to: what is there now. from: what comes */
{
    int p, s;
    for (p = 0; p < TW_N; p++) {
        for (s = 0; s < 16; s++) {
            if (to)
                to->touch[p][s] = c->touch[p][s];
            if (from)
                c->touch[p][s] = from->touch[p][s];
        }
        if (to)
            to->lean[p] = c->wph[p];
        if (from)
            c->wph[p] = from->lean[p];
    }
}
void sm_bring(sk_core *c, const sm_bar *b)
{
    if (b)
        copy_bar(c, c->brought ? 0 : &c->mine, b);
    else if (c->brought)
        copy_bar(c, 0, &c->mine);
    c->brought = b != 0;
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int i;
    int16_t own[T_NOWN];
    sk_zero(c, sizeof *c);
    c->wnz = seed * 2654435761u + 11u;
    c->k.nz = c->rum.nz = seed;
    c->h[0].nz = seed + 5u;
    c->h[1].nz = seed + 77u;
    k_lowroom_init(&c->low, mem);
    k_tile_init(&c->tile, mem + KR_LOW_FLOATS);
    c->rv[KU_FROM] = 100.0f;
    c->rv[KU_WIDTH] = 14.0f;
    c->rv[KU_DUCK] = 82.0f;
    c->rv[KU_FLOOR] = 34.0f;
    c->rv[KU_LENGTH] = 100.0f;
    for (i = 0; i < 16; i++)
        dice(c);
    sm_reroll(c);
    for (i = 0; i < TW_N; i++)
        c->wph[i] = (uint32_t)i * 0x2AAAAAAAu;
    for (i = 0; i < T_NOWN; i++)
        own[i] = SK_PAR[T_OWN + i].def;
    for (i = T_CLOCK; i < T_ALL; i++)
        c->v[i] = SK_PAR[i].def;
    sm_load(&c->set, own);
    c->steps = SM_STEPS[0];
    c->soft = SM_SOFT[0];
    c->hard = SM_HARD[0];
    c->len = P_SR * 15.0f / V(T_TEMPO);
    c->at = K_TICK;
    c->wait = -1;
    hear(c);
    kick_set(c);
    c->g_kick = c->k_level * c->k_gain;
    c->g_dry = c->g_wet = c->level;
}

void sk_deep(sk_core *c, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (p < T_CLOCK) {
        sm_turn(&c->set, p, v);
        hear(c);
    }
    c->v[p] = (int16_t)v;
    if (p == T_PATTERN)
        sm_steps(c, SM_STEPS[v], SM_SOFT[v], SM_HARD[v]);
    if (p == T_TEMPO)
        c->len = P_SR * 15.0f / (float)v;
    if (p == T_KICK || p == T_KICKLEVEL)
        kick_set(c);
}
void sm_own(sk_core *c, const int16_t *own)
{
    sm_load(&c->set, own);
    hear(c);
}
void sk_set(sk_core *c, int k, float v) { sk_deep(c, k, (int)(200.0f * v + 0.5f) - 100); }
int sk_step(const sk_core *c) { return c->stopped ? -1 : (int)((c->step - 1u) & 15u); }
void sm_alone(sk_core *c, int p)
{
    if (p == T_KICK || p == T_KICKLEVEL)
        sk_deep(c, T_KICK, SK_PAR[T_KICK].def);
}

void sm_steps(sk_core *c, uint32_t hits, uint32_t soft, uint32_t hard)
{
    c->steps = (uint16_t)hits;
    c->soft = (uint16_t)soft;
    c->hard = (uint16_t)hard;
}
void sm_hit(sk_core *c, int step)
{
    c->hit = 1;
    c->hit_step = (int8_t)step;
}
void sm_hits(sk_core *c, const int16_t (*own)[T_NOWN], uint32_t owned, int follow)
{
    int s, i;
    for (s = 0; s < 16; s++)
        for (i = 0; i < T_NOWN; i++)
            c->own[s][i] = own[s][i];
    c->owned = (uint16_t)owned;
    c->follow = (uint8_t)follow;
    if (c->moved)
        hear(c);
}
static const int16_t *sound_of(const sk_core *c, uint32_t s) { return c->owned >> s & 1u ? c->own[s] : c->v + T_OWN; }
void sm_only(sk_core *c, int what, int still) { c->only = (uint8_t)what; c->still = (uint8_t)still; }
void sm_stop(sk_core *c, int stop)
{
    if (!stop && c->stopped) {
        c->step = 0;
        c->due = 0.0f;
        c->wait = -1;
    }
    c->stopped = (uint8_t)stop;
}

/* how step s leans in one thing now, about -1..1: its own touch, and the lean they all share */
static float lean(const sk_core *c, int what, uint32_t s)
{
    float w = c->v[T_WANDER] ? 0.55f * p_sin(c->wph[what]) : 0.0f;
    return c->still ? 0.0f : SHARE(T_VARY) * (0.75f * c->touch[what][s] + w);
}

static void strike(sk_core *c, uint32_t s, float force, const int16_t *o)   /* o: the sound it has */
{
    kh_vals v;
    sm_hit_t *u = &c->last[c->struck % SM_HITS];
    uint32_t i = ++c->voice & 1u;
    float db = force < 0.0f ? -5.0f : force > 0.0f ? 2.0f : 0.0f, vel, side, wet, far, dry, l, r;
    /* LOUD +- and TONE +- lower than any of the sounds has them: the pattern's loud and soft go too, and what they do to the tone. So 0 is none */
    float acc = o[T_VLOUD - T_OWN] < 45 ? O(T_VLOUD) * (1.0f / 45.0f) : 1.0f, bright = o[T_VTONE - T_OWN] < 25 ? O(T_VTONE) * (0.45f / 25.0f) : 0.45f;
    db *= acc;
    db += 0.1f * O(T_VLOUD) * lean(c, TW_LOUD, s);
    db = p_clamp(db, -26.0f, 7.0f);
    vel = k_gain(db);
    side = p_clamp(1.15f * (0.01f * O(T_VSIDE)) * lean(c, TW_SIDE, s), -1.0f, 1.0f);
    /* a soft one is duller and shorter too, as a hand's is */
    v.tone = O(T_TONE) * k_semis(0.1f * O(T_VTONE) * lean(c, TW_TONE, s) + bright * db);
    v.length = p_clamp(O(T_LENGTH) * p_exp2(1.5f * (0.01f * O(T_VLENGTH)) * lean(c, TW_LENGTH, s) + 0.045f * db), 5.0f, 600.0f);
    v.soft = O(T_SOFT);
    v.fall = (0.01f * O(T_FALL));
    v.narrow = (0.01f * O(T_NARROW));
    v.metal = (0.01f * O(T_METAL));
    v.grit = (0.01f * O(T_GRIT));
    v.ping = (0.01f * O(T_PING));
    /* further away: less of the hit, and of the room not so much less */
    far = 1.7f * (0.01f * O(T_VWET)) * lean(c, TW_WET, s) - 0.16f * (0.01f * O(T_VFAR)) * db;
    far = p_clamp(far, -2.5f, 2.5f);
    dry = (0.01f * O(T_DRY)) * p_exp2(-far);
    wet = 2.0f * (0.01f * O(T_ROOM)) * p_exp2(0.6f * far);
    if (o != c->v + T_OWN) {             /* as loud beside the bar's own as the two are beside the kick */
        /* (and a dull room takes more from a bright one: 1.5 dB an octave, fitted to all the sounds in each other's rooms. Then within 1.6 dB, mostly) */
        l = k_gain(0.1f * (O(T_LEVEL) - V(T_LEVEL)) + (c->follow ? 0.0f : 1.5f * lg2(O(T_DULL) / V(T_DULL))));
        dry *= l;
        wet *= l;
    }
    if (c->follow ? o != c->v + T_OWN || c->moved : 0) {
        walls(c, o);
        c->moved = o != c->v + T_OWN;
    }
    kh_strike(&c->h[i], &v, vel);
    k_pan(side, &l, &r);
    c->gl[i] = dry * l;
    c->gr[i] = dry * r;
    c->sl[i] = wet * l;
    c->sr[i] = wet * r;
    u->vel = vel;
    u->side = side;
    u->tone = v.tone;
    u->length = v.length;
    u->wet = wet;
    u->dry = dry;
    u->step = (uint8_t)s;
    u->at = c->now;
    c->struck++;
}

static void kick(sk_core *c)
{
    k_hit h = { 1.0f, 43.65f, 8.0f * P_SR, 0, 0, 0, 0 };
    k_env e = { 0, 0, 1.0f, 0.0f, 0 };
    kx_strike(&c->k, &c->kv, 1.0f);
    kv_rumble_strike(&c->rum, c->rv, &e, &h);
    c->duck = 1.0f;
    c->held = c->v[T_DUCK] > 100 ? 0.028f * (V(T_DUCK) - 100.0f) * c->len : 0.0f;   /* 200: shut for 0.7 of the beat */
    c->kicked++;
    c->kick_at = c->now;
}

static void bar(sk_core *c)              /* a few of the sixteen get a new touch, all but the way they hang together */
{
    int i, p;
    uint32_t s;
    if (c->frozen)
        return;
    for (i = 0; i < c->v[T_CHANGE]; i++) {
        s = (uint32_t)(8.0f * (dice(c) + 1.0f)) & 15u;
        for (p = 0; p < TW_N; p++)
            c->touch[p][s] = dice(c);
    }
}

static void clock(sk_core *c)
{
    static const float RATE[TW_N] = { 1.0f, 0.618f, 0.786f, 1.272f, 0.486f, 1.13f };
    uint32_t s;
    int p;
    if (c->stopped)
        return;
    if (c->v[T_WANDER] && !c->frozen)
        for (p = 0; p < TW_N; p++)
            c->wph[p] += (uint32_t)(RATE[p] * P_TURN * (float)K_TICK / (16.0f * c->len * V(T_WANDER)));
    if (c->due < 1.0f) {
        c->due += c->len;
        s = c->step++ & 15u;
        if (!s)
            bar(c);
        if (!(s & 3u))
            kick(c);
        if (c->steps >> s & 1u) {
            float late = (s & 1u ? (0.02f * V(T_SWING) - 1.0f) * c->len : 0.0f) +
                         0.001f * P_SR * (float)sound_of(c, s)[T_VLATE - T_OWN] * p_clamp(0.5f * (lean(c, TW_LATE, s) + (c->still ? 0.0f : 0.75f * p_clamp(SHARE(T_VARY), 0.0f, 1.0f))), 0.0f, 1.0f);
            c->wait = (int32_t)(late * (1.0f / (float)K_TICK));
            c->wait_step = s;
            c->wait_force = c->soft >> s & 1u ? -1.0f : c->hard >> s & 1u ? 1.0f : 0.0f;
        }
    }
    c->due -= (float)K_TICK;
    if (c->wait >= 0 && c->wait-- == 0)
        strike(c, c->wait_step, c->wait_force, sound_of(c, c->wait_step));
}

static void tick(sk_core *c)
{
    k_env e = { c->dry, c->wet, 1.0f, 0.0f, 0 };
    float *const l = c->l, *const r = c->r;
    float dl, dw, x, d0, d1, w0, w1, peak = 0.0f;
    uint32_t i, j;
    clock(c);
    if (c->hit) {
        c->hit = 0;
        strike(c, c->hit_step < 0 ? c->step & 15u : (uint32_t)c->hit_step, 1.0f, c->hit_step < 0 ? c->v + T_OWN : sound_of(c, (uint32_t)c->hit_step));
    }
    for (i = 0; i < K_TICK; i++)
        c->dry[i] = l[i] = r[i] = 0.0f;
    /* the kick, and its rumble */
    if (c->g_kick > 1e-5f || c->k_gain > 0.0f) {
        kx_run(&c->k, &c->kv, c->dry, K_TICK, 0u);
        dl = ((c->only ? 0.0f : c->k_level * c->k_gain) - c->g_kick) * (0.05f / (float)K_TICK);
        for (i = 0; i < K_TICK; i++) {
            c->g_kick += dl;
            c->dry[i] *= c->g_kick;
        }
        k_lowroom_run(&c->low, c->dry, c->wet);
        c->g_room += 0.02f * ((c->only ? 0.0f : c->rumble) - c->g_room);
        if (c->g_room > 1e-4f) {
            kv_rumble_run(&c->rum, c->rv, &e, l, r, K_TICK);
            for (i = 0; i < K_TICK; i++)
                l[i] *= 0.62f * c->g_room;
        }
        for (i = 0; i < K_TICK; i++)
            l[i] += c->dry[i], r[i] = l[i];
    }
    /* the hits: each to its own place, and to the room from there */
    for (i = 0; i < K_TICK; i++)
        c->il[i] = c->ir[i] = c->out[i] = c->out[K_TICK + i] = 0.0f;
    for (j = 0; j < 2u; j++) {
        for (i = 0; i < K_TICK; i++)
            c->one[i] = 0.0f;
        if (!kh_run(&c->h[j], c->one, K_TICK))
            continue;
        for (i = 0; i < K_TICK; i++) {
            x = c->one[i];
            c->out[i] += c->gl[j] * x;
            c->out[K_TICK + i] += c->gr[j] * x;
            c->il[i] += c->sl[j] * x;
            c->ir[i] += c->sr[j] * x;
        }
    }
    k_tile_run(&c->tile, c->il, c->ir, c->tl, c->tr, K_TICK);
    /* the kick leans on the room, and half as hard on the hit: down in some 3 ms, up as it lets go */
    c->ducked += 0.25f * (c->duck - c->ducked);
    if (c->held > 0.0f)
        c->held -= (float)K_TICK;
    else
        c->duck *= 1.0f - (float)K_TICK / (0.45f * 0.001f * P_SR * V(T_BACK));
    x = (c->v[T_DUCK] < 100 ? SHARE(T_DUCK) : 1.0f) * c->ducked;
    d0 = c->g_dry, w0 = c->g_wet;
    d1 = c->only == 2 ? 0.0f : c->level * (1.0f - 0.5f * x);
    w1 = c->only == 1 ? 0.0f : c->level * (1.0f - x) * (1.0f - 0.35f * x);
    d1 = d0 + 0.35f * (d1 - d0);
    w1 = w0 + 0.35f * (w1 - w0);
    c->g_dry = d1, c->g_wet = w1;
    dl = (d1 - d0) * (1.0f / (float)K_TICK);
    dw = (w1 - w0) * (1.0f / (float)K_TICK);
    for (i = 0; i < K_TICK; i++) {
        d0 += dl;
        w0 += dw;
        x = w0 * c->tl[i];
        peak = k_abs(x) > peak ? k_abs(x) : peak;
        l[i] += d0 * c->out[i] + x;
        r[i] += d0 * c->out[K_TICK + i] + w0 * c->tr[i];
    }
    c->wet_now += (peak > c->wet_now ? 0.5f : 0.04f) * (peak - c->wet_now);
    for (i = 0; i < K_TICK; i++) {
        c->out[2 * i] = 0.97f * p_soft(1.1f * l[i]);
        c->out[2 * i + 1] = 0.97f * p_soft(1.1f * r[i]);
    }
    c->now += K_TICK;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->at >= K_TICK) {
            tick(c);
            c->at = 0;
        }
        lr[2 * i] = c->out[2 * c->at];
        lr[2 * i + 1] = c->out[2 * c->at + 1];
        c->at++;
    }
}
