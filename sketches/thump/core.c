/* SPDX-License-Identifier: MPL-2.0 */
#include "core.h"

const char *const SK_KNOB[] = { "KNOCK", "BODY", "DIRT", "TAIL" };
const float SK_DEF[] = { 0.5f, 0.5f, 0.5f, 0.5f };

#define NEED(p, not, use) (p) + 1, not, use
#define NONE 0, 0, 0
/* the defaults are RED LINE's, which is where it starts */
const sk_par SK_PAR[SK_DEEP] = {
    { "knock", "", "LEFT: SOFT AND ROUND.  RIGHT: A HARD, HIGH KNOCK", -100, 100, 0, 0, NONE },
    { "body", "", "LEFT: A SMALL DRUM SKIN.  RIGHT: A BIG SQUARE GROWL", -100, 100, 0, 0, NONE },
    { "dirt", "", "LEFT: DARK AND CLEAN.  RIGHT: DRIVEN, DUSTY, STILL DARK", -100, 100, 0, 0, NONE },
    { "tail", "", "LEFT: SHORT AND DRY.  RIGHT: LONG, WITH A RUMBLE UNDER IT", -100, 100, 0, 0, NONE },
    { "tune", "HZ", "THE NOTE THE KICK LANDS ON", 300, 900, 460, 1, NONE },
    { "top", "ST", "HOW FAR OVER ITS NOTE THE FALL STARTS", 0, 480, 205, 1, NONE },
    { "drop", "MS", "HOW LONG THE PITCH TAKES TO FALL", 2, 250, 34, 0, NONE },
    { "bend", "%", "LEFT: SNAPS DOWN, THEN TRAILS.  RIGHT: HANGS, THEN SAGS", -100, 100, 0, 0, NONE },
    { "click", "%", "HOW LOUD THE TICK ON THE FRONT IS", 0, 200, 40, 0, NONE },
    { "click-tone", "HZ", "HOW BRIGHT THE CLICK IS", 200, 8000, 3000, 0, NEED(T_CLICK, 0, 60) },
    { "click-length", "MS", "HOW LONG THE CLICK LASTS: A TICK, OR A SPIT", 5, 400, 30, 1, NEED(T_CLICK, 0, 60) },
    { "glue", "%", "THE CLICK GOES THROUGH THE DRIVE AND THE LID TOO", 0, 100, 0, 0, NEED(T_CLICK, 0, 60) },
    { "square", "%", "ROUNDS THE SINE INTO A SQUARE: FATTER, LOUDER", 0, 100, 0, 0, NONE },
    { "fold", "%", "BENDS THE TOPS OF THE WAVE BACK IN: HOLLOW, HONKY", 0, 100, 0, 0, NONE },
    { "growl", "%", "THE WAVE SHAKES ITS OWN PITCH: A SNARL IN THE LOWS", 0, 100, 0, 0, NONE },
    { "skin", "%", "A DRUM HEAD'S SECOND NOTE ON THE FRONT", 0, 100, 0, 0, NONE },
    { "drive", "", "HOW HARD IT IS PUSHED INTO THE CLIP", 10, 80, 14, 1, NONE },
    { "dark", "HZ", "A LID AFTER THE DRIVE: LOWER IS DARKER", 60, 12000, 12000, 0, NONE },
    { "shut", "%", "THE LID FALLS WITH THE PITCH: DIRT ON THE FRONT ONLY", 0, 100, 0, 0, NEED(T_DRIVE, 10, 40) },
    { "noise", "%", "DUST THAT HANGS ON THE KICK AND FADES WITH IT", 0, 100, 0, 0, NONE },
    { "hold", "MS", "HOW LONG IT STAYS FULL BEFORE IT FADES", 0, 250, 11, 0, NONE },
    { "length", "MS", "HOW LONG IT TAKES TO FADE", 40, 2000, 950, 0, NONE },
    { "shape", "%", "LEFT: DROPS, THEN RINGS ON.  RIGHT: STAYS, THEN STOPS", -100, 100, 0, 0, NONE },
    { "drift", "%", "EVERY HIT A LITTLE DIFFERENT", 0, 100, 0, 0, NONE },
    { "rumble", "%", "THE KICK, DROWNED IN A LOW ROOM UNDER ITSELF", 0, 100, 0, 0, NONE },
    { "rumble-tone", "HZ", "HOW DARK THE RUMBLE IS", 50, 600, 105, 0, NEED(T_RUMBLE, 0, 60) },
    { "rumble-grit", "", "HOW HARD THE RUMBLE IS DRIVEN", 5, 200, 30, 1, NEED(T_RUMBLE, 0, 60) },
    { "rumble-back", "MS", "HOW LONG AFTER A KICK THE RUMBLE COMES BACK", 20, 600, 200, 0, NEED(T_RUMBLE, 0, 60) },
    { "level", "DB", "HOW LOUD THIS KICK IS", -240, 60, 0, 1, NONE },
    { "pattern", "", "WHERE THE KICKS FALL.  WHITE KEYS CHANGE IT HERE", 0, TH_PATTERNS - 1, 0, 0, NONE },
    { "tempo", "BPM", "HOW FAST", 60, 170, 126, 0, NONE },
};
const char *const TH_PATTERN[TH_PATTERNS] = { "FOUR", "ONE A BAR", "HALF TIME", "LIMP", "DEMBOW", "ROLLING", "GHOSTS" };
const uint16_t TH_STEPS[TH_PATTERNS] = { 0x1111, 0x0001, 0x0101, 0x1411, 0x4949, 0x5111, 0xD959 };
const uint16_t TH_SOFT[TH_PATTERNS] = { 0, 0, 0, 0x0400, 0x4040, 0x4000, 0xC848 };
const uint16_t TH_HARD[TH_PATTERNS] = { 0, 0, 0, 0, 0, 0, 0x1000 };

/* TUNE TOP DROP BEND, CLICK TONE LENGTH GLUE, SQUARE FOLD GROWL SKIN, DRIVE DARK SHUT NOISE, HOLD LENGTH SHAPE DRIFT,
 * RUMBLE TONE GRIT BACK, LEVEL (tests/level.c measures it). 1-6: the kit's six (k_cuts.h) as they are. 7-12: six old names, from a table
 * lf1m brought (2026-12-23), its times and pitches fitted to these dials and the last ones darkened. 13-16: made with what is new here.
 * 17: where lf1m left RUMBLE after some two minutes with it (2026-12-23), replayed from the session's log; its level as it was heard */
const th_kick TH_KICK[TH_KICKS] = {
#include "kicks.h"
};

/* ------------------------------------------------------------------ dials --- */
/* what is wide goes by its ratios, near enough: a rational taper, since it can be undone without a logarithm */
static float taper(int p)
{
    const char u = SK_PAR[p].unit[0];
    float r = (float)(SK_PAR[p].hi - SK_PAR[p].lo);
    return p == T_DARK ? 0.09f * r : p == T_TUNE ? 0.0f : u == 'H' || u == 'M' ? 0.22f * r : p == T_RGRIT ? 0.3f * r : 0.0f;
}
float th_pos(int p, float v)
{
    float k = taper(p), r = (float)(SK_PAR[p].hi - SK_PAR[p].lo), x = v - (float)SK_PAR[p].lo;
    return k > 0.0f ? x / (x + k) * (r + k) / r : x / r;
}
int th_at(int p, float pos)
{
    float k = taper(p), r = (float)(SK_PAR[p].hi - SK_PAR[p].lo), q = p_clamp(pos, 0.0f, 1.0f);
    if (k > 0.0f) {
        q *= r / (r + k);
        q = k * q / (1.0f - q);
    } else
        q *= r;
    return SK_PAR[p].lo + (int)(q + 0.5f);
}

/* what each fat dial pushes, and how far along that value's own dial at -100 and at 100 */
static const struct { uint8_t fat, p; int8_t lo, hi; } PUSH[] = {
    { T_KNOCK, T_TOP, -40, 34 }, { T_KNOCK, T_CLICK, -35, 40 }, { T_KNOCK, T_CLICKAT, -40, 25 }, { T_KNOCK, T_BEND, 20, -30 },
    { T_KNOCK, T_GLUE, 60, 0 },
    { T_BODY, T_SQUARE, 0, 65 }, { T_BODY, T_GROWL, 0, 55 }, { T_BODY, T_SKIN, 90, 0 }, { T_BODY, T_TUNE, 28, 0 }, { T_BODY, T_LENGTH, -22, 0 },
    { T_BODY, T_FOLD, 12, 0 },
    { T_DIRT, T_DRIVE, -30, 62 }, { T_DIRT, T_NOISE, 0, 55 }, { T_DIRT, T_DARK, -78, -32 }, { T_DIRT, T_GLUE, 100, 80 }, { T_DIRT, T_SHUT, 0, 35 }, { T_DIRT, T_LEVEL, 0, -12 },
    { T_TAIL, T_LENGTH, -60, 28 }, { T_TAIL, T_HOLD, -30, 22 }, { T_TAIL, T_RUMBLE, -100, 75 },
};
#define NPUSH ((int)(sizeof PUSH / sizeof PUSH[0]))
static float pushed(const th_set *s, int p)
{
    float d = 0.0f;
    int i;
    for (i = 0; i < NPUSH; i++)
        if (PUSH[i].p == p) {
            float f = 0.01f * (float)s->fat[PUSH[i].fat];
            d += 0.01f * (f < 0.0f ? -f * (float)PUSH[i].lo : f * (float)PUSH[i].hi);
        }
    return d;
}
void th_load(th_set *s, const int16_t *own)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        s->pos[i] = th_pos(T_OWN + i, (float)own[i]);
    for (i = 0; i < 4; i++)
        s->fat[i] = 0;
    s->far = 0;
}
int th_value(const th_set *s, int p)
{
    float x;
    if (p < T_OWN)
        return s->fat[p];
    x = s->pos[p - T_OWN];
    if (s->far > 0)
        x = k_mix(x, th_pos(p, (float)TH_KICK[s->other].v[p - T_OWN]), 0.01f * (float)s->far);
    return th_at(p, x + pushed(s, p));
}
void th_turn(th_set *s, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    int i;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (p < T_OWN) {
        s->fat[p] = (int16_t)v;
        return;
    }
    if (s->far > 0) {                    /* on the way to another kick: it stops here, and here is a kick of its own */
        for (i = 0; i < T_NOWN; i++)
            s->pos[i] = k_mix(s->pos[i], th_pos(T_OWN + i, (float)TH_KICK[s->other].v[i]), 0.01f * (float)s->far);
        s->far = 0;
    }
    s->pos[p - T_OWN] = th_pos(p, (float)v) - pushed(s, p);
}

void th_vals(const int16_t *own, kx_vals *k)
{
#define V(p) ((float)own[(p) - T_OWN])
    k->rest = 0.1f * V(T_TUNE);
    k->top = k->rest * k_semis(0.1f * V(T_TOP));
    k->drop = V(T_DROP);
    k->bend = 0.01f * V(T_BEND);
    k->click = V(T_CLICK);
    k->click_at = V(T_CLICKAT);
    k->click_ms = 0.1f * V(T_CLICKMS);
    k->glue = 0.01f * V(T_GLUE);
    k->square = 0.01f * V(T_SQUARE);
    k->fold = 0.01f * V(T_FOLD);
    k->growl = 0.01f * V(T_GROWL);
    k->skin = 0.01f * V(T_SKIN);
    k->drive = 0.1f * V(T_DRIVE);
    k->dark = V(T_DARK);
    k->shut = 0.01f * V(T_SHUT);
    k->noise = 0.01f * V(T_NOISE);
    k->hold = V(T_HOLD);
    k->length = V(T_LENGTH);
    k->shape = 0.01f * V(T_SHAPE);
    k->drift = 0.01f * V(T_DRIFT);
#undef V
}

/* --------------------------------------------------------------- the core --- */
static void hear(sk_core *c)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        c->v[T_OWN + i] = (int16_t)th_value(&c->set, T_OWN + i);
    th_vals(c->v + T_OWN, &c->kv);
    kx_touch(&c->now, &c->kv, c->force);
    c->level = 0.52f * k_gain(0.1f * (float)c->v[T_LEVEL]);
    c->room = 0.01f * (float)c->v[T_RUMBLE];
    c->rv[KU_TONE] = (float)c->v[T_RTONE];
    c->rv[KU_GRIT] = (float)c->v[T_RGRIT];
    c->rv[KU_BACK] = (float)c->v[T_RBACK];
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int i;
    int16_t own[T_NOWN];
    sk_zero(c, sizeof *c);
    c->k.nz = c->rum.nz = seed;
    k_lowroom_init(&c->low, mem);
    c->rv[KU_FROM] = 100.0f;
    c->rv[KU_WIDTH] = 14.0f;
    c->rv[KU_DUCK] = 82.0f;
    c->rv[KU_FLOOR] = 34.0f;
    c->rv[KU_LENGTH] = 100.0f;
    for (i = 0; i < K_PROPS; i++) {
        c->hv[i] = (float)K_CUT[k_cut_first(KL_DUST) + 1].v[i];   /* SHAKER, and ONE LINE: company, to hear it among others */
        c->bv[i] = (float)K_CUT[k_cut_first(KL_LOW)].v[i];
    }
    for (i = 0; i < T_NOWN; i++)
        own[i] = SK_PAR[T_OWN + i].def;
    th_load(&c->set, own);
    c->v[T_PATTERN] = SK_PAR[T_PATTERN].def;
    c->v[T_TEMPO] = SK_PAR[T_TEMPO].def;
    c->steps = TH_STEPS[0];
    c->len = P_SR * 15.0f / (float)c->v[T_TEMPO];
    c->at = K_TICK;
    c->age = 1u << 30;
    hear(c);
    c->g_level = c->level;
    c->g_dry = 1.0f;
}

void sk_deep(sk_core *c, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (p == T_PATTERN)
        th_steps(c, TH_STEPS[v], TH_SOFT[v], TH_HARD[v]);
    if (p == T_TEMPO)
        c->len = P_SR * 15.0f / (float)v;
    if (p < T_PATTERN) {
        th_turn(&c->set, p, v);
        hear(c);
    }
    c->v[p] = (int16_t)v;
}
void th_own(sk_core *c, const int16_t *own)
{
    th_load(&c->set, own);
    hear(c);
}
void sk_set(sk_core *c, int k, float v) { sk_deep(c, k, (int)(200.0f * v + 0.5f) - 100); }
int sk_step(const sk_core *c) { return c->stopped ? -1 : (int)((c->step - 1u) & 15u); }

void th_steps(sk_core *c, uint32_t hits, uint32_t soft, uint32_t hard)
{
    c->steps = (uint16_t)hits;
    c->soft = (uint16_t)soft;
    c->hard = (uint16_t)hard;
}
void th_hit(sk_core *c) { c->hit = 1; }
void th_only(sk_core *c, int what) { c->only = (uint8_t)what; }
void th_with(sk_core *c, int hats, int bass) { c->hats = (uint8_t)hats; c->bassline = (uint8_t)bass; }
void th_stop(sk_core *c, int stop)
{
    if (!stop && c->stopped) {
        c->step = 0;
        c->due = 0.0f;
    }
    c->stopped = (uint8_t)stop;
}

static void strike(sk_core *c, float force)
{
    float vel = kx_touch(&c->now, &c->kv, force);
    k_hit h = { vel, 43.65f, 8.0f * P_SR, 0, 0, 0, 0 };
    k_env e = { 0, 0, 1.0f, 0.0f, 0 };
    c->force = force;
    kx_strike(&c->k, &c->now, vel);
    kv_rumble_strike(&c->rum, c->rv, &e, &h);
    c->duck = 1.0f;
    c->struck++;
    c->age = 0;
}

static void tick(sk_core *c)
{
    k_env e = { c->dry, c->wet, 1.0f, 0.0f, 0 };
    float *const l = c->l, *const r = c->r;
    float gd, gh, gb, dl, x;
    uint32_t i, s;
    float force = 0.0f;
    int hit = c->hit;
    c->hit = 0;
    c->age += K_TICK;
    if (!c->stopped) {
        if (c->due < 1.0f) {
            c->due += c->len;
            s = c->step++ & 15u;
            if (!hit && c->steps >> s & 1u) {   /* (a hit by hand is always a plain one) */
                hit = 1;
                force = c->soft >> s & 1u ? -1.0f : c->hard >> s & 1u ? 1.0f : 0.0f;
            }
            if (c->hats && s & 1u ? (0x2002u >> s & 1u) : c->hats && (s & 3u) == 2u) {   /* the off-beats, and two soft ones */
                k_hit h = { s & 1u ? 0.45f : 1.0f, 0.0f, c->len, (uint8_t)s, 0, 0, c->hits++ };
                kv_grain_strike(&c->hat, c->hv, &e, &h);
            }
            if (c->bassline && (s & 3u) == 2u) {   /* on the kick's own note */
                k_hit h = { 1.0f, c->kv.rest, 0.9f * c->len, (uint8_t)s, 0, 0, 0 };
                kv_bass_strike(&c->bass, c->bv, &e, &h);
            }
        }
        c->due -= (float)K_TICK;
    }
    if (hit)
        strike(c, force);
    for (i = 0; i < K_TICK; i++)
        c->dry[i] = l[i] = r[i] = 0.0f;
    kx_run(&c->k, &c->now, c->dry, K_TICK, c->only == 1 ? KX_NOCLICK : c->only == 2 ? KX_NOBODY : 0u);
    dl = (c->level - c->g_level) * (0.05f / (float)K_TICK);
    for (i = 0; i < K_TICK; i++) {
        c->g_level += dl;
        c->dry[i] *= c->g_level;
    }
    k_lowroom_run(&c->low, c->dry, c->wet);
    c->g_room += 0.02f * ((c->only == 1 || c->only == 2 ? 0.0f : c->room) - c->g_room);
    if (c->g_room > 1e-4f) {
        kv_rumble_run(&c->rum, c->rv, &e, l, r, K_TICK);
        for (i = 0; i < K_TICK; i++)
            l[i] *= 0.62f * c->g_room;   /* (the rumble is one voice in the middle: l is r) */
    } else
        for (i = 0; i < K_TICK; i++)
            l[i] = 0.0f;
    for (i = 0; i < K_TICK; i++)
        r[i] = l[i];
    c->g_dry += 0.05f * ((c->only == 3 ? 0.0f : 1.0f) - c->g_dry);
    gd = c->g_dry;
    for (i = 0; i < K_TICK; i++) {
        l[i] += gd * c->dry[i];
        r[i] = l[i];
        c->out[2 * i] = c->out[2 * i + 1] = 0.0f;
    }
    c->g_hat += 0.02f * ((c->hats && !c->only ? 1.0f : 0.0f) - c->g_hat);
    c->g_bass += 0.02f * ((c->bassline && !c->only ? 1.0f : 0.0f) - c->g_bass);
    gh = c->g_hat * 1.6f * k_gain(0.1f * (float)K_CUT[k_cut_first(KL_DUST) + 1].db);
    gb = c->g_bass * 1.6f * k_gain(0.1f * (float)K_CUT[k_cut_first(KL_LOW)].db) * (1.0f - 0.5f * c->duck);
    c->duck *= 0.9949f;
    {
        float *a = c->out;               /* (their buffers: the out one, by halves) */
        for (i = 0; i < K_TICK; i++)
            a[i] = a[K_TICK + i] = 0.0f;
        if (gh > 1e-5f && kv_grain_run(&c->hat, c->hv, &e, a, a + K_TICK, K_TICK))
            for (i = 0; i < K_TICK; i++) {
                l[i] += gh * a[i];
                r[i] += gh * a[K_TICK + i];
            }
        for (i = 0; i < K_TICK; i++)
            a[i] = a[K_TICK + i] = 0.0f;
        if (gb > 1e-5f && kv_bass_run(&c->bass, c->bv, &e, a, a + K_TICK, K_TICK))
            for (i = 0; i < K_TICK; i++) {
                l[i] += gb * a[i];
                r[i] += gb * a[K_TICK + i];
            }
    }
    for (i = 0; i < K_TICK; i++) {
        x = 1.1f * l[i];
        c->out[2 * i] = 0.97f * p_soft(x);
        x = 1.1f * r[i];
        c->out[2 * i + 1] = 0.97f * p_soft(x);
    }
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
