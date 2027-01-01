/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's core: core.h says what it is, modes.h what may happen when, scenes.h what there is to play. */
#include "core.h"
#include "scenes.h"
#include "dials.h"
#include "habits.h"
#include "reacts.h"
#ifndef TN_RULE                          /* (tests/echo.c has rules of its own to compare) */
#define TN_RULE(h) ((h) > 0 && (h) < TN_HABITS ? &TN_HABIT[h].r : 0)
#endif

const char *const SK_KNOB[] = { "ONE", "TWO", "THREE", "FOUR" };
const float SK_DEF[] = { 0.5f, 0.5f, 0.5f, 0.5f };
#define LEVEL_(n, s) { n, "%", s, 0, 100, 70, 0, 0, 0, 0 }
const sk_par SK_PAR[SK_DEEP] = {
    { "one", "", "THE SCENE'S FIRST DIAL", 0, 100, 50, 0, 0, 0, 0 },     /* (what they are is the scene's: dials.h) */
    { "two", "", "THE SCENE'S SECOND DIAL", 0, 100, 50, 0, 0, 0, 0 },
    { "three", "", "THE SCENE'S THIRD DIAL", 0, 100, 50, 0, 0, 0, 0 },
    { "four", "", "THE SCENE'S FOURTH DIAL", 0, 100, 50, 0, 0, 0, 0 },
    { "lean", "%", "HOW FAR IT GOES FROM HOME, WHICH IS THE PRESET", 0, 100, 55, 0, 0, 0, 0 },
    { "often", "%", "HOW OFTEN SOMETHING COMES OR GOES", 0, 100, 75, 0, 0, 0, 0 },
    { "full", "", "THE MOST THAT PLAYS OVER THE KICK", 1, 5, 3, 0, 0, 0, 0 },
    { "roam", "", "WHAT COMES: NEW SOUNDS, AND SMALL LOOPS", 0, 15, TN_HERE | TN_YOURS | TN_ITS, 0, 0, 0, 0 },
    { "space", "%", "HOW FAR THE OTHERS STEP BACK FOR THE ONE IN FRONT", 0, 100, 50, 0, 0, 0, 0 },
    { "weight", "%", "LEFT: THE LOW STEPS BACK.  RIGHT: ALL ELSE DOES", 0, 100, 50, 0, 0, 0, 0 },
    { "depth", "%", "HOW FAR INTO THE ROOM THE ONES BEHIND ARE", 0, 100, 50, 0, 0, 0, 0 },
    { "react", "%", "HOW MUCH THE SOUNDS MIND EACH OTHER.  EVERY SCENE HAS ITS OWN WAY", 0, 100, 0, 0, 0, 0, 0 },
    { "wander", "%", "PATTERNS STRAY, THEN COME HOME.  LEFT: OFF", 0, 100, 0, 0, 0, 0, 0 },
    { "linger", "BARS", "HOW LONG EACH CHANGE STAYS BEFORE THE NEXT", 0, 100, 40, 0, 1 + P_WANDER, 0, 100 },
    { "minds", "%", "IT DRIFTS TO ANOTHER STATE AND BACK.  LEFT: OFF", 0, 100, 0, 0, 0, 0, 0 },
    { "tempo", "BPM", "HOW FAST IT GOES", 70, 150, 116, 0, 0, 0, 0 },
    { "key", "ST", "ALL BUT THE KICK, HIGHER OR LOWER", -12, 12, 0, 0, 0, 0, 0 },
    { "swing", "%", "HOW LATE EVERY OTHER 16TH IS", 0, 33, 6, 0, 0, 0, 0 },
    { "room", "%", "HOW MUCH ROOM AND ECHO IS ROUND IT ALL", 0, 100, 25, 0, 0, 0, 0 },
    { "echo", "%", "HOW MUCH GOES INTO THE ECHO, AND ROUND AGAIN", 0, 100, 37, 0, 1 + P_ROOM, 0, 40 },
    { "lid", "%", "A LID OVER ALL BUT THE KICK.  LEFT: SHUT", 0, 100, 72, 0, 0, 0, 0 },
    { "ring", "%", "HOW MUCH THE LID SINGS AT ITS EDGE", 0, 100, 20, 0, 0, 0, 0 },
    LEVEL_("kick.level", "HOW LOUD THE KICK IS"), LEVEL_("low.level", "HOW LOUD THE LOW SOUND IS"), LEVEL_("dust.level", "HOW LOUD THE HATS AND DUST ARE"),
    LEVEL_("voice.level", "HOW LOUD THE VOICE IS"), LEVEL_("metal.level", "HOW LOUD THE METAL IS"), LEVEL_("air.level", "HOW LOUD THE LONG SOUND IS"),
    { "jobs", "%", "HOW MUCH EACH KEEPS TO ITS OWN PLACE.  LEFT: OFF", 0, 100, 50, 0, 0, 0, 0 },
};

const uint16_t TN_RATE[TN_RATES] = { 1, 2, 3, 4, 6, 8, 16, 32, 64, 128, 416, 544, 640, 896 };   /* (the last four are SINE WALL's: 26, 34, 40 and 56 bars) */
const tn_env_preset TN_ENV[TN_ENVS] = {
    { "AS MADE", "THE SOUND'S OWN SHAPE, NOTHING OVER IT", { 0, 0, 20, 100 } }, { "PLUCK", "THE FRONT OF IT, THEN GONE", { 0, 10, 180, 0 } },
    { "CHOP", "A SHORT PIECE, CUT OFF", { 0, 55, 30, 0 } }, { "GATED", "FULL, THEN A DOOR SHUTS", { 2, 120, 20, 0 } },
    { "SWELL", "IT LEANS IN", { 250, 100, 600, 20 } }, { "LONG BREATH", "IN FOR A SECOND, OUT FOR TWO", { 900, 400, 1600, 25 } },
    { "REVERSE", "IT GROWS, AND STOPS DEAD", { 320, 0, 20, 0 } }, { "TAIL ONLY", "THE FRONT IS GONE, THE REST RINGS", { 90, 20, 900, 0 } },
};
const tn_lfo_preset TN_LFO[TN_LFOS] = {
    { "OFF", "IT STANDS STILL", 6, 0, SH_SINE }, { "TIDE", "OUT AND IN AGAIN OVER EIGHT BARS", 9, 45, SH_SINE },
    { "BREATH", "IN AND OUT, TWO BARS LONG", 7, 40, SH_SINE }, { "SHIVER", "QUICK, TWICE A STEP PAIR", 1, 35, SH_SINE },
    { "STAIRS", "ANOTHER PLACE EVERY BEAT", 3, 50, SH_STEPS }, { "PUMP", "FULL ON THE BEAT, THEN IT SAGS", 3, 60, SH_FALLS },
    { "DRUNK", "IT WANDERS, AND NEVER TWICE THE SAME", 5, 45, SH_WANDERS }, { "LIMP", "ON FOR THREE, OFF FOR THREE", 4, 50, SH_SQUARE },
    { "FLOOD", "GONE, THEN ALL OF IT, OVER FORTY BARS", 12, 100, SH_FLOODS },
};
const char *const TN_HOLD[TN_HOLDS] = { "NO KICK", "ONLY KICK", "LID DOWN", "WASH", "STUTTER", "STUTTER 4", "BONES", "THROW" };
const char *const TN_HOLD_SAY[TN_HOLDS] = {
    "THE KICK IS OUT WHILE YOU HOLD IT", "ONLY THE KICK WHILE YOU HOLD IT", "THE LID COMES DOWN OVER ALL BUT THE KICK", "THE ROOM TAKES OVER",
    "THESE TWO STEPS, OVER AND OVER", "THIS BEAT, OVER AND OVER", "ONLY THE LOUDEST HITS ARE LEFT", "EVERYTHING INTO THE ECHO" };

/* the prop that is a voice's TONE, its PUSH, its LENGTH. -1: a struck sine has no filter; its tone is its note. (A kick's tone is how high
 * it falls from: its CLICK AT is 3 ms of noise, and turning that alone is next to nothing) */
static const int8_t ROLE[KV_N][3] = {
    [KV_KICK] = { KK_TOP, KK_DRIVE, KK_LENGTH }, [KV_BASS] = { KB_TONE, KB_DRIVE, KB_LENGTH }, [KV_RUBBER] = { KR_CUT, KR_OPENS, KR_LENGTH },
    [KV_MURK] = { KM_OPENS, KM_DRIVE, KM_LENGTH }, [KV_RUMBLE] = { KU_TONE, KU_GRIT, KU_BACK }, [KV_GRAIN] = { KG_TONE, KG_NARROW, KG_LENGTH },
    [KV_PING] = { -1, KP_METAL, KP_LENGTH }, [KV_DRIP] = { KD_TONE, KD_RESO, KD_LENGTH }, [KV_METAL] = { KT_WITH, KT_RATTLE, KT_RING },
    [KV_BUZZ] = { KZ_TONE, KZ_HOLD, KZ_LENGTH }, [KV_HUM] = { KH_OCTAVE, KH_DRIVE, KH_LENGTH }, [KV_WALL] = { 0, 6, 3 },
    [KV_STRINGS] = { 2, 3, 7 }, [KV_HISS] = { 0, 5, 1 }, [KV_THROAT] = { KQ_SPEAKER, KQ_DRIVE, KQ_LENGTH },
#ifdef K_DRUMS
    [KV_DRUM] = { KN_TONE, KN_DIRT, KN_LENGTH },
#endif
};
/* and the one that is its note, or -1 */
static const int8_t NOTE[KV_N] = { [KV_KICK] = KK_REST, [KV_BASS] = 0, [KV_RUBBER] = 0, [KV_MURK] = 0, [KV_RUMBLE] = -1, [KV_GRAIN] = -1, [KV_PING] = 0,
    [KV_DRIP] = 0, [KV_METAL] = KT_TUNE, [KV_BUZZ] = 0, [KV_HUM] = 0, [KV_WALL] = -1, [KV_STRINGS] = 0, [KV_HISS] = -1, [KV_THROAT] = KQ_TUNE,
#ifdef K_DRUMS
    [KV_DRUM] = KN_TUNE,
#endif
};

/* ----------------------------------------------------------------- takes --- */
static void put8(uint8_t *p, uint8_t v) { *(volatile uint8_t *)&p[0] = v; }   /* a plain copy loop becomes memcpy, and the FM-1 has none */
void tn_copy(void *to, const void *from, uint32_t bytes)
{
    uint8_t *t = to;
    const uint8_t *f = from;
    uint32_t i;
    for (i = 0; i < bytes; i++)
        put8(&t[i], f[i]);
}

static int lim(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
/* an announcer: a throat that speaks, and does not hum */
static int speaks(const tn_sound *s) { return K_CUT[s->cut].voice == KV_THROAT && s->v[KQ_APART] < 50; }
static float mixed(const sk_core *c, int l, int lead, float hush, float *echo);
static int tn_stands(const sk_core *c) { return !tn_lets(c, WM_PLACE); }   /* nothing changes by itself: STAY says so, or a caught loop has it all (who.h) */
#include "turns.h"
const char *tn_take_name(int name) { return ROOM[lim(name / TN_TAKES, 0, TN_SCENES - 1)].take[name & 3].name; }
int tn_scene_bpm(int scene) { return ROOM[lim(scene, 0, TN_SCENES - 1)].bpm; }
static int voice_of(const tn_sound *s) { return K_CUT[s->cut].voice; }

/* ------------------------------------------------------ THUMP and SMEAR --- */
/* the floor is THUMP's kick (parts/k_kick.h): the kit's to the bit, and SIMMER with all lf1m gave it, its own rumble too */
static void simmer(const float *v, kx_vals *o, int is, float ms)
{
    o->top = v[KK_TOP]; o->rest = 0.1f * v[KK_REST]; o->drop = v[KK_DROP]; o->hold = v[KK_HOLD]; o->length = v[KK_LENGTH];
    o->click = v[KK_CLICK]; o->click_at = v[KK_TONE]; o->drive = 0.1f * v[KK_DRIVE];
    o->click_ms = ms;
    o->square = o->fold = o->growl = o->skin = o->shape = o->drift = 0.0f;
    o->bend = is ? 0.4f : 0.0f;
    o->glue = is ? 0.6f : 0.0f;
    o->dark = is ? 2600.0f : KX_OPEN;
    o->shut = is ? 0.2f : 0.0f;
    o->noise = is ? 0.1f : 0.0f;
}
static int is_simmer(int cut) { return cut >= 0 && k_same(K_CUT[cut].name, "SIMMER"); }
static void floor_is(sk_core *c)         /* another kick starts from nothing: before its first hit, not after */
{
    if (c->kick_is != c->b.lane[0].cut) {
        c->kick_is = c->b.lane[0].cut;
        c->kick.on = 0;
        c->kick.last = c->kick.rest = c->kick.c = 0.0f;
    }
}
static float click_ms(const sk_core *c) { return c->hand.name / TN_TAKES == TN_WALL ? 5.0f : 3.0f; }   /* SINE WALL's kick has a longer one: "the clicky kick" */
#ifdef K_STEPS
static float floor_drawn(const sk_core *c, kx_vals *x, float bend)   /* the hit a hand has drawn: harder it knocks and is dirtier, softer it keeps its lows; and all of it is as high as it is drawn */
{
    float much = 1.0f, up = (1.0f + c->kick_pitch) * bend;
    if (c->kick_force != 0.0f) {
        const kx_vals was = *x;
        much = kx_touch(x, &was, c->kick_force);
    }
    if (up > 1.0001f || up < 0.9999f) { x->top *= up; x->rest *= up; }
    return much;
}
#endif
static void floor_strike(void *st, const float *v, const k_env *e, const k_hit *h)
{
    static const float RUM[K_PROPS] = { [KU_LENGTH] = 100.0f };
    sk_core *c = st;
    k_hit far = *h;
    kx_vals x;
    floor_is(c);
    simmer(v, &x, is_simmer(c->b.lane[0].cut), click_ms(c));
#ifdef K_STEPS
    c->kick_force = h->drawn ? h->force : 0.0f;
    c->kick_pitch = h->hz * (1.0f / 43.6535f) - 1.0f;
    kx_strike(&c->kick, &x, h->vel * floor_drawn(c, &x, 1.0f));
#else
    kx_strike(&c->kick, &x, h->vel);
#endif
    far.len = 8.0f * P_SR;
    if (is_simmer(c->b.lane[0].cut))
        kv_rumble_strike(&c->under, RUM, e, &far);
}
static int floor_run(void *st, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    sk_core *c = st;
    kx_vals x;
    uint32_t i;
    int heard;
    (void)e;
    floor_is(c);
    simmer(v, &x, is_simmer(c->kick_is), click_ms(c));
#ifdef K_STEPS
    (void)floor_drawn(c, &x, e->bend);
#endif
    heard = kx_run(&c->kick, &x, l, n, 0u);
    for (i = 0; i < n; i++)
        r[i] = l[i];
    return heard;
}
static const k_voice FLOOR = { "KICK", "", 0, { { 0, 0, 0, 0, 0, 0, 0 } }, floor_strike, floor_run };

static void cards(sk_core *c)            /* DEPARTURES: the board's flaps. Percussion, quiet, from up on the wall */
{
    static const kh_vals CARD = { 2700.0f, 26.0f, 0.3f, 0.3f, 0.35f, 0.25f, 0.0f, 0.0f }, LAST = { 1500.0f, 60.0f, 0.3f, 0.4f, 0.4f, 0.2f, 0.0f, 0.0f };
    k_band *b = &c->b;
    float one[K_TICK], len = P_SR * 15.0f / b->bpm, left = (float)(int32_t)(c->flap_to - b->step) * len + b->due;
    uint32_t i;
    for (i = 0; i < K_TICK; i++)
        one[i] = 0.0f;
    if (c->flaps) {
        float at = left / (0.6667f * len);   /* cards to go */
        if (left < (float)K_TICK) {
            kh_strike(&c->flap, &LAST, 1.0f);
            c->flaps = 0;
        } else if (at < (float)c->flaps && (float)(int)at < c->flap_was) {
            if (c->flap_was < 90.0f)
                kh_strike(&c->flap, &CARD, 0.35f + 0.25f * k_hash((uint32_t)at, c->flap_to, 3u));
            c->flap_was = (float)(int)at;
        }
    }
    if (!c->flap.nz)
        c->flap.nz = 77u;
    kh_run(&c->flap, one, K_TICK);
    for (i = 0; i < K_TICK; i++) {
        one[i] *= 0.11f;
        b->ml[i] += 0.8f * one[i]; b->mr[i] += 1.2f * one[i];
        b->rin[i] += 0.6f * one[i];
    }
}

static float lg2(float x);
static float held_in(const k_prop *q, float v);

/* REACT in SWEATBOX: the pipes in the walls, which only the kick that is heard sets going. Nobody strikes them. Without it they ring out, and it
 * takes the kick some bars to have them all shaking again */
static __attribute__((noinline)) void building(sk_core *c)
{
    k_band *b = &c->b;
    const k_lane *m = &b->lane[KL_METAL];
    const int metal = m->cut >= 0 && K_VOICE[K_CUT[m->cut].voice].run == kv_metal_run;
    float v[K_PROPS] = { 6.0f, 500.0f, 200.0f, 0.0f, 30.0f, 200.0f, 0.0f, 0.0f }, l[K_TICK], r[K_TICK], g, dg, x;
    kv_metal_v *q = &c->pipes.v[0];
    uint32_t i;
    k_env e;
    if (metal) { v[KT_THING] = m->v[KT_THING]; v[KT_TUNE] = m->v[KT_TUNE]; }
    if (c->pipes_of[0] != v[KT_THING] || c->pipes_of[1] != v[KT_TUNE] || c->pipes_of[2] != b->key) {   /* another pipe: its notes, and what rings goes on in them */
        k_hit h = { 0.0f, 43.6535f * k_semis(b->key), 1000.0f, 0, 0, 0, 7u, 43.6535f, 0, 0, 0, 0 K_UNDRAWN };
        float a[2 * KT_MODES];
        for (i = 0; i < KT_MODES; i++) { a[2 * i] = q->x[i]; a[2 * i + 1] = q->y[i]; }
        c->pipes_of[0] = v[KT_THING]; c->pipes_of[1] = v[KT_TUNE]; c->pipes_of[2] = b->key;
        c->pipes.i = 2u;                 /* (the next one struck is v[0]) */
        kv_metal_strike(&c->pipes, v, &(k_env){ .open = 1.0f }, &h);
        for (i = 0; i < KT_MODES; i++) { q->x[i] = a[2 * i]; q->y[i] = a[2 * i + 1]; }
    }
    q->on = 1; q->live = KT_MODES; q->sh = 1.0f;
    q->l = 0.8f; q->r = 0.6f;
    e.floor = b->floor; e.wet = b->wet; e.open = 1.0f; e.bright = 0.0f; e.bar = 0;
    for (i = 0; i < K_TICK; i++) *(volatile float *)&l[i] = *(volatile float *)&r[i] = 0.0f;
    kv_metal_run(&c->pipes, v, &e, l, r, K_TICK);
    g = c->shaken;
    c->shaken += 0.004f * (c->shiver - c->shaken);
    if (c->shaken < 1e-4f && c->shiver <= 0.0f) c->shaken = 0.0f;
    dg = (c->shaken - g) * (1.0f / (float)K_TICK);
    x = 0.0f;
    for (i = 0; i < K_TICK; i += 4) x += (l[i] < 0.0f ? -l[i] : l[i]) + (r[i] < 0.0f ? -r[i] : r[i]);
    x *= 2.0f / (float)K_TICK;           /* some pipes sit right on the kick's note and would roar: all of them stop at the same loudness */
    c->roar += (x > c->roar ? 0.02f : 0.0005f) * (x - c->roar);
    x = c->alone ? 0.0f : c->roar > TN_ROAR ? TN_PIPES * TN_ROAR / c->roar : TN_PIPES;
    for (i = 0; i < K_TICK; i++) {
        g += dg;
        b->ml[i] += x * g * l[i]; b->mr[i] += x * g * r[i];
        b->rin[i] += 0.3f * x * g * (l[i] + r[i]);
    }
}

/* and a hit on its way: what the time before it, or after it, makes of it */
static void about_hit(k_band *b, int l, k_hit *h, int gap, int since)
{
    sk_core *c = b->of;
    k_lane *n = &b->lane[l];
    const int what = TN_REACT[c->hand.name / TN_TAKES].what, voice = K_CUT[n->cut].voice;
    float much = 0.01f * reacts(c), len = 0.0f, push = 0.0f, was;
    int i;
    if (what == RE_GAPS && l >= KL_DUST && l <= KL_METAL)
        len = p_clamp(0.95f * lg2((float)gap / 3.0f), -1.4f, 2.0f);
    else if (what == RE_WAITS && (l == KL_DUST || l == KL_VOICE)) {
        len = p_clamp(0.95f * lg2((float)since / 3.0f), -1.4f, 1.8f);
        push = 0.5f * len;
        h->vel *= p_exp2(0.3f * much * (len > 1.2f ? 1.2f : len));
    } else
        return;
    len *= much; push *= much;
    i = ROLE[voice][TO_LENGTH];
    if (i >= 0) {
        was = n->v[i];
        n->v[i] = held_in(tn_prop_of(voice, i), was * p_exp2(len - c->own_len[l]));
    }
    c->own_len[l] = len;
    i = ROLE[voice][TO_PUSH];
    if (i >= 0)
        n->v[i] = held_in(tn_prop_of(voice, i), n->v[i] * p_exp2(push - c->own_push[l]));
    c->own_push[l] = push;
}

static void under_it(k_band *b, const k_env *e)   /* SIMMER's rumble: a kick that can be left on by itself. With a low sound in, it steps back */
{
    static const float RUM[K_PROPS] = { [KU_FROM] = 100.0f, [KU_TONE] = 110.0f, [KU_WIDTH] = 14.0f, [KU_GRIT] = 40.0f, [KU_BACK] = 170.0f, [KU_DUCK] = 82.0f, [KU_FLOOR] = 34.0f, [KU_LENGTH] = 100.0f };
    sk_core *c = b->of;
    float l[K_TICK], r[K_TICK], to = is_simmer(b->lane[0].cut) && b->lane[0].next == b->lane[0].cut ? 0.38f * b->lane[0].now * (b->lane[KL_LOW].level > 0.02f ? 0.35f : 1.0f) : 0.0f;
    uint32_t i;
    c->drown += 0.01f * (to - c->drown);
    if (c->flaps || c->flap.e > 0.0f)
        cards(c);
    if (c->shaken > 0.0f || c->shiver > 0.0f)
        building(c);
    if (c->drown < 1e-4f)
        return;
    for (i = 0; i < K_TICK; i++)
        l[i] = r[i] = 0.0f;
    kv_rumble_run(&c->under, RUM, e, l, r, K_TICK);
    for (i = 0; i < K_TICK; i++) {
        b->ml[i] += c->drown * l[i];
        b->mr[i] += c->drown * l[i];
        b->floor[i] += c->drown * l[i];  /* (outside the lid, as the kick is) */
    }
}

/* the hats' bar, the same each time round: the sixteen touches lf1m kept in SMEAR on 2026-12-23 (SM_GREMLIN_BAR there, with where its lean stood),
 * and a swell on 2 and 4. How loud, which side, how high, how long, how far away */
static const float BAR[5][16] = {
    { 1.01f, -0.01f, -0.30f, 0.44f, 0.37f, 0.99f, 0.03f, -0.06f, 0.80f, 0.35f, 0.44f, 0.53f, -0.18f, 0.37f, 0.50f, -0.11f },
    { 1.01f, 0.14f, 0.76f, 0.03f, -0.25f, -0.32f, 0.40f, 0.57f, 0.71f, -0.11f, 0.23f, 0.46f, 1.05f, 1.01f, -0.35f, 0.48f },
    { -0.32f, -0.95f, -0.44f, -0.86f, -0.58f, -1.09f, -0.11f, -0.66f, -0.18f, -0.56f, -0.53f, -0.94f, -0.07f, -0.64f, -1.01f, 0.19f },
    { -0.53f, -0.60f, -0.64f, 0.42f, 0.52f, -0.25f, 0.14f, 0.54f, -0.37f, 0.18f, -0.63f, 0.29f, -0.63f, -0.19f, 0.58f, -0.33f },
    { 0.22f, -0.94f, -0.45f, -1.18f, -0.11f, -0.68f, -0.29f, 0.29f, -0.92f, -0.72f, -0.81f, -0.99f, -1.20f, -0.40f, 0.05f, -0.82f },
};
/* the kit's props, but the kick's TUNE goes on up past its 90 Hz to a tom's note: under 90 a small speaker has next to nothing of it */
const k_prop *tn_prop_of(int voice, int i)
{
    static const k_prop TUNE = { "TUNE", "HZ", 300, 1800, 450, 1, "THE NOTE THE KICK LANDS ON" };
    return voice == KV_KICK && (i & 7) == KK_REST ? &TUNE : &K_VOICE[voice].prop[i & 7];
}
const k_prop *tn_prop(const tn_sound *s, int i) { return tn_prop_of(voice_of(s), i); }
int tn_role(int voice, int to) { int r = ROLE[voice][to]; return r < 0 ? -1 - NOTE[voice] : r; }

/* dials that hardly did a thing in the kit's own range: { voice, dial, how much at the dial's end }. Where a preset has it, it is what the preset says,
 * and so it is under that; over it, in a straight line up to that end */
static const int16_t FAR[][3] = {
    { KV_PING, KP_METAL, 500 }, { KV_PING, KP_WIDE, 170 }, { KV_METAL, KT_HAND, 420 }, { KV_METAL, KT_RATTLE, 1200 }, { KV_METAL, KT_WIDE, 170 },
    { KV_BASS, KB_CORNER, 700 }, { KV_BASS, KB_BREATHE, 300 }, { KV_STRINGS, KS_APART, 240 }, { KV_STRINGS, KS_LEAN, 200 },
    { KV_MURK, KM_APART, 150 }, { KV_HUM, KH_FIFTH, 300 }, { KV_HUM, KH_OCTAVE, 300 }, { KV_BUZZ, KZ_WIDE, 170 }, { KV_WALL, KW_WIDE, 170 }, { KV_GRAIN, KG_WIDE, 170 },
    { KV_DRIP, KD_WIDE, 170 }, { KV_DRIP, KD_RESO, 300 }, { KV_RUMBLE, KU_BACK, 1600 },
};
/* the pipes are the one voice that is not as the kit wrote it: lf1m heard them side by side and picked these (2026-12-29: "gets into the
 * plastikman/consumed vibe i was reaching for"). So much of what is written, everywhere on the dial */
static float piped(int i) { return i == KT_HAND ? 2.0f : i == KT_RATTLE ? 1.4f : i == KT_WIDE ? 1.6f : 1.0f; }
/* and ends of dials where nothing more was heard, in any scene, with the sound alone: they are not on the dial. { voice, dial, from, to } (a sound
 * that is out there already keeps what it has) */
static const int16_t ENDS[][4] = {
    { KV_KICK, KK_TONE, 1400, 6000 }, { KV_KICK, KK_DRIVE, 10, 40 }, { KV_KICK, KK_HOLD, 0, 260 }, { KV_KICK, KK_CLICK, 0, 170 },
    { KV_BASS, KB_DRIVE, 5, 60 }, { KV_BASS, KB_TONE, 60, 1400 }, { KV_MURK, KM_DRIVE, 5, 40 },
    { KV_RUMBLE, KU_GRIT, 5, 62 }, { KV_RUMBLE, KU_BACK, 20, 420 }, { KV_RUMBLE, KU_TONE, 50, 260 }, { KV_RUMBLE, KU_WIDTH, 5, 50 },
    { KV_GRAIN, KG_NARROW, 5, 140 }, { KV_DRIP, KD_RESO, 5, 92 }, { KV_DRIP, KD_LENGTH, 20, 1230 }, { KV_DRIP, KD_FALL, 5, 500 }, { KV_PING, KP_METAL, 0, 140 },
    { KV_METAL, KT_WITH, 260, 2400 }, { KV_METAL, KT_RATTLE, 0, 160 }, { KV_HUM, KH_DRIVE, 10, 38 },
    { KV_WALL, KW_RESO, 5, 38 }, { KV_WALL, KW_GRIT, 0, 50 }, { KV_WALL, KW_SOFT, 0, 260 }, { KV_WALL, KW_THIN, 120, 4000 }, { KV_STRINGS, KS_TONE, 80, 3700 },
};
/* of those, the ones that turn METAL to brass and hiss (lf1m, 2026-12-29: "its really easy for metal to end up in some harsh lands"): over where it
 * stands, such a dial goes on in the kit's own steps, and what is left to that end comes late, at the end of its way */
static int brazen(int voice, int i) { return voice == KV_METAL && (i == KT_RATTLE || i == KT_HAND); }
static float reach(int voice, int i, float v, float made)
{
    uint32_t k;
    if (voice == KV_METAL && i == KT_SHAKE) {   /* the kick kept every pipe ringing, 20 dB over the hit itself: nothing else about it was heard */
        float up = v > made ? (v - made) / (201.0f - made) : 0.0f;
        return 0.05f * (v < made ? v : made) + 45.0f * up * up;
    }
    if (voice == KV_METAL && i == KT_WITH && v < made)   /* (softer: only what is lowest in it is left) */
        return p_clamp(v * v / made, 25.0f, 6000.0f);
    for (k = 0; k < sizeof FAR / sizeof FAR[0]; k++)
        if (FAR[k][0] == voice && FAR[k][1] == i) {
            const float hi = (float)tn_prop_of(voice, i)->hi, end = (float)FAR[k][2], as = voice == KV_METAL ? piped(i) : 1.0f, at = as * made;
            const float up = v > made ? (v - made) / (hi - made) : 0.0f;
            if (up > 0.0f && brazen(voice, i))
                return at + v - made + (end - at - (hi - made)) * up * up * up;
            v = v <= made ? as * v : at + (end - at) * up;
            return voice == KV_METAL && i == KT_WIDE ? -v : v;   /* (under 0: nothing in the middle, k_side) */
        }
    return v;
}

static float held_in(const k_prop *q, float v) { return p_clamp(v, (float)q->lo, (float)q->hi); }
static float by_oct(const k_prop *q, float v, float oct)   /* so many octaves on. One that stands at nothing has a scale of its own to climb */
{
    if (v <= 0.0f)
        return oct > 0.0f ? held_in(q, v + 0.22f * oct * (float)(q->hi - q->lo)) : held_in(q, v);
    return held_in(q, v * p_exp2(oct));
}

static void cut_in(tn_sound *s, int cut)
{
    int i;
    s->cut = (int16_t)cut;
    for (i = 0; i < K_PROPS; i++)
        s->v[i] = K_CUT[cut].v[i];
}

/* all of a pattern that is a hand's: what is put in, taken out, and drawn on it */
static void tn_steps_from(tn_sound *s, const tn_sound *from)
{
    s->add = from->add; s->off = from->off;
#ifdef K_STEPS
    tn_copy(&s->line, &from->line, sizeof s->line);
#endif
}
#ifdef K_STEPS
static int tn_line_same(const k_line *a, const k_line *b)
{
    int i;
    for (i = 0; i < 32; i++) if (a->pitch[i] != b->pitch[i] || a->hit[i] != b->hit[i]) return 0;
    return a->slide == b->slide && a->pitch_n == b->pitch_n && a->hit_n == b->hit_n;
}
void tn_line_held(k_line *d)
{
    int i;
    for (i = 0; i < 32; i++) { d->pitch[i] = (int8_t)lim(d->pitch[i], -24, 24); d->hit[i] = (int8_t)lim(d->hit[i], 0, 100); }
    d->pitch_n = (uint8_t)lim(d->pitch_n, 0, 32); d->hit_n = (uint8_t)lim(d->hit_n, 0, 32);
}
#endif
static int tn_steps_same(const tn_sound *a, const tn_sound *b)
{
#ifdef K_STEPS
    if (!tn_line_same(&a->line, &b->line)) return 0;
#endif
    return a->add == b->add && a->off == b->off;
}
static void tn_steps_none(tn_sound *s)
{
    s->add = s->off = 0;
#ifdef K_STEPS
    sk_zero(&s->line, sizeof s->line);
#endif
}

static void line_in(tn_sound *s, const tn_line *q)   /* (its sound is one of the kit's cuts, or one of TENEMENT's own) */
{
    int i = k_cut_at(q->cut), j = k_phrase_at(q->phrase), r;
    cut_in(s, i < 0 ? 0 : i);
    for (r = 0; i < 0 && r < TN_BENDS; r++)
        if (k_same(TN_BEND[r].name, q->cut)) {
            cut_in(s, TN_BEND[r].o.cut);
            for (i = 0; i < K_PROPS; i++)
                s->v[i] = TN_BEND[r].o.v[i];
        }
    s->phrase = (int16_t)(j < 0 ? 0 : j);
    for (i = 0; i < 2; i++) {
        int by = i ? q->len : q->tone;
        r = ROLE[voice_of(s)][i ? TO_LENGTH : TO_TONE];
        if (by && r >= 0)
            s->v[r] = (int16_t)by_oct(tn_prop(s, r), (float)s->v[r], 0.02f * (float)by);
        else if (by)
            s->v[0] = (int16_t)(s->v[0] + by / 5);
    }
    s->env.attack = TN_ENV[q->env].e.attack; s->env.hold = TN_ENV[q->env].e.hold; s->env.fade = TN_ENV[q->env].e.fade; s->env.floor = TN_ENV[q->env].e.floor;
    s->lfo.rate = TN_LFO[q->lfo].rate; s->lfo.depth = TN_LFO[q->lfo].depth; s->lfo.shape = TN_LFO[q->lfo].shape; s->lfo.to = q->to;
    s->level = q->level;
    s->turn = s->loop = s->trim = 0;
    s->near = 100;
    s->late = s->stuck = s->habit = s->echo = s->room = 0;
    tn_steps_none(s);
}

static const tn_flood *flood_of(int name, int lane)
{
    uint32_t i;
    for (i = 0; i < sizeof FLOOD / sizeof FLOOD[0]; i++)
        if (FLOOD[i].name == name && FLOOD[i].lane == lane)
            return &FLOOD[i];
    return 0;
}
/* ROOM's dial, 0..1, and how much there is of it: its first fifth did nothing that was heard, so it goes through that faster. And back */
static float how_far(float x) { float q = p_sqrt(x); return q * p_sqrt(p_sqrt(p_sqrt(x))); }
static float far_off(float x) { float y = p_sqrt(p_sqrt(x)); return x * p_sqrt(x) * p_sqrt(p_sqrt(y)) * p_sqrt(p_sqrt(p_sqrt(y))); }

static void flood_on(tn_sound *s, const tn_flood *f)
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    int i, n = k_length(q);
    if (f->bars) {
        for (i = 0; i < TN_RATES && TN_RATE[i] != 16 * f->bars; i++) { }
        s->lfo.rate = (int16_t)i; s->lfo.depth = f->deep; s->lfo.shape = SH_FLOODS; s->lfo.to = TO_LEVEL;
    }
    s->loop = f->loop;
    for (i = 0; f->cols && i < 16; i++) {
        int has = i < n && k_is_hit(q->grid[i]), is = f->cols >> i & 1;
        s->add |= is && !has ? 1u << i : 0u;
        s->off |= has && !is ? 1u << i : 0u;
    }
}

static void one_in(tn_sound *s, int name, int l)   /* one sound of a take, as it came */
{
    const tn_flood *f = flood_of(name, l);
    line_in(s, &ROOM[name / TN_TAKES].take[name & 3].s[l]);
    if (f)
        flood_on(s, f);
    if (name / TN_TAKES == TN_STATION) {
        s->near = TRAIN[name & 3][l][0]; s->late = TRAIN[name & 3][l][1]; s->stuck = TRAIN[name & 3][l][2];
        s->echo = s->room = (int16_t)-TRAIN[name & 3][l][3];
    }
}

#ifdef K_STEPS
static void rows_in(const sk_core *c, tn_sound *s, int name, int l)   /* and what that take has drawn on its steps, if it has */
{
    int i, k;
    if (c && (c->hands.plain || (!c->hands.s.rows && name / TN_TAKES == c->hand.name / TN_TAKES))) return;
    for (k = 0; k < TN_ROWS; k++) {
        const tn_rows *q = &ROWS[k];
        if (q->name != name || q->lane != l) continue;
        for (i = 0; i < 16; i++) { s->line.pitch[i] = q->pitch[i]; s->line.hit[i] = q->hit[i]; }
        s->line.slide = q->slide; s->line.pitch_n = q->pitch_n; s->line.hit_n = q->hit_n;
    }
}
int tn_line_came(const sk_core *c, const tn_sound *own, int l, k_line *d)
{
    static const k_line none;
    tn_sound s;
    int k;
    *d = none;
    for (k = -1; k < TN_ROWS; k++) {                             /* the take in hand; or the one GENERATIVE has this sound from */
        const int name = k < 0 ? c->hand.name : ROWS[k].name;
        if (k >= 0 && ROWS[k].lane != l) continue;
        one_in(&s, name, l);
        if (s.phrase != own->phrase || s.cut != own->cut) continue;
        rows_in(c, &s, name, l); *d = s.line;
        break;
    }
    return !tn_line_same(d, &none);
}
#else
#define rows_in(c, s, name, l) ((void)0)
#endif

void tn_load(const sk_core *c, tn_take *t, int name, int as_it_came)
{
    const tn_room *r = &ROOM[lim(name / TN_TAKES, 0, TN_SCENES - 1)];
    const tn_rom *q = &r->take[name & 3];
    int l;
    if (!as_it_came && c && c->kept[name]) {
        tn_copy(t, c->kept[name], sizeof *t);
        t->name = (int16_t)name;
        return;
    }
    for (l = 0; l < KL_N; l++) {
        one_in(&t->s[l], name, l);
        rows_in(c, &t->s[l], name, l);
    }
    for (l = 0; l < 4; l++)
        t->big[l] = START[name][l];
    t->bpm = r->bpm; t->key = q->key; t->swing = q->swing; t->room = (int16_t)(0.5f + 100.0f * far_off(0.01f * (float)q->room)); t->echo = (int16_t)(0.5f + 0.0104f * (float)(q->echo * q->echo)); t->lid = q->lid; t->ring = q->ring;
    t->name = (int16_t)name;
    t->waits = (int16_t)(63 & ~(1 | OPENS[name / TN_TAKES][name & 3]));
}

static int16_t *field(tn_sound *s, int f)
{
    if (f < K_PROPS)
        return &s->v[f < 0 ? 0 : f];
    switch (f) {
    case F_ATTACK: return &s->env.attack;
    case F_HOLD: return &s->env.hold;
    case F_FADE: return &s->env.fade;
    case F_FLOOR: return &s->env.floor;
    case F_RATE: return &s->lfo.rate;
    case F_DEPTH: return &s->lfo.depth;
    case F_SHAPE: return &s->lfo.shape;
    case F_TO: return &s->lfo.to;
    case F_LEVEL: return &s->level;
    case F_TURN: return &s->turn;
    case F_LOOP: return &s->loop;
    case F_NEAR: return &s->near;
    case F_LATE: return &s->late;
    case F_NAME: return &s->phrase;      /* (tn_field and O_FIELD count its names from 0) */
    case F_STUCK: return &s->stuck;
    case F_HABIT: return &s->habit;
    case F_ECHO: return &s->echo;
    case F_ROOM: return &s->room;
    default: return &s->trim;
    }
}
/* what an LFO moves. A sound keeps it as a role where there is one, so that it finds its like when the voice is changed.
 * A pipe hardly shows what it is hit with once it rings: left on TONE, it is its note that is moved */
static int moves(int voice, int to) { return voice == KV_METAL && to == TO_TONE ? TO_PITCH : to; }
static int to_of(int voice, int i)       /* a prop: as it is kept */
{
    int r;
    if (i == NOTE[voice])
        return TO_PITCH;
    for (r = 0; r < 3; r++)
        if (ROLE[voice][r] == i && moves(voice, r) == r)
            return r;
    return TO_N + i;
}
static int prop_of(int voice, int to)    /* and back; -1: how loud it is */
{
    to = moves(voice, to);
    if (to == TO_LEVEL)
        return -1;
    if (to >= TO_N)
        return (to - TO_N) & (K_PROPS - 1);
    if (to == TO_PITCH)
        return NOTE[voice] >= 0 ? NOTE[voice] : ROLE[voice][TO_TONE];
    return ROLE[voice][to] >= 0 ? ROLE[voice][to] : NOTE[voice];
}
static int is_prop(int voice, int i) { return tn_prop_of(voice, i)->hi > tn_prop_of(voice, i)->lo; }
static int to_prop(int voice, int at)    /* the at-th of the dial; -1: LEVEL */
{
    int i;
    for (i = 0; i < K_PROPS; i++)
        if (is_prop(voice, i) && !at--)
            return i;
    return -1;
}
int tn_tos(int voice)
{
    int i, n = 1;
    for (i = 0; i < K_PROPS; i++)
        n += is_prop(voice, i);
    return n;
}
const char *tn_to_name(int voice, int at) { int i = to_prop(voice, at); return i < 0 ? "LEVEL" : tn_prop_of(voice, i)->label; }
static int to_at(const tn_sound *s)
{
    int i, at = 0, p = prop_of(voice_of(s), s->lfo.to);
    if (p >= 0 && !is_prop(voice_of(s), p))
        p = -1;
    for (i = 0; i < (p < 0 ? K_PROPS : p); i++)
        at += is_prop(voice_of(s), i);
    return at;
}

int tn_field(const tn_sound *s, int f) { return f == F_TO ? to_at(s) : f == F_NAME ? lim(s->phrase - k_phrase_first(KL_N), 0, TN_NAMES - 1) : f == F_TRIM && s->trim < 0 ? 0 : *field((tn_sound *)(uintptr_t)s, f); }
void tn_ends(const tn_sound *s, int f, int *lo, int *hi)
{
    static const int16_t HI[F_N - K_PROPS] = { 2000, 2000, 6000, 100, TN_RATES - 1, 100, SH_N - 1, TO_N - 1, 100, 31, 32, 100, 100, 100, TN_NAMES - 1, 6, TN_HABITS - 1, 100, 100 };
    static const int16_t SHAPE[KL_N][3] = { { 400, 500, 1500 }, { 1000, 500, 2500 }, { 150, 200, 800 }, { 500, 800, 3000 }, { 500, 800, 3000 }, { 2000, 2000, 4000 } };
    int l = K_CUT[s->cut].lane < KL_N ? K_CUT[s->cut].lane : s->v[KQ_APART] ? KL_AIR : KL_VOICE;          /* (an envelope is as long as its sound is: past the next hit, a longer one is the same one) */
    if (f == F_ATTACK || f == F_HOLD || f == F_FADE)
        l = tn_field(s, f) > SHAPE[l][f - F_ATTACK] ? KL_AIR : l;   /* a preset that is longer */
    *lo = f < K_PROPS ? tn_prop(s, f)->lo : f == F_ECHO || f == F_ROOM ? -100 : 0;
    *hi = f < K_PROPS ? tn_prop(s, f)->hi : f <= F_FADE ? SHAPE[l][f - F_ATTACK] : f == F_TO ? tn_tos(voice_of(s)) - 1 : HI[f - K_PROPS];
    if (f < K_PROPS) {
        const int v = s->v[f];
        uint32_t i;
        for (i = 0; i < sizeof ENDS / sizeof ENDS[0]; i++)
            if (ENDS[i][0] == voice_of(s) && ENDS[i][1] == f) { *lo = ENDS[i][2]; *hi = ENDS[i][3]; }
        if (f == (voice_of(s) == KV_RUMBLE ? KU_LENGTH : ROLE[voice_of(s)][TO_LENGTH]) && tn_prop(s, f)->unit[0] == '%' && voice_of(s) != KV_METAL) {   /* longer than its step, where the next one comes at once */
            const char *q = K_PHRASE[s->phrase].grid;
            for (; *q && *q != '-'; q++) { }
            *hi = *q ? 100 : *hi;
        }
        *lo = v < *lo ? v : *lo;
        *hi = v > *hi ? v : *hi;
    }
}

void tn_ends_of(const sk_core *c, int l, const tn_sound *s, int f, int *lo, int *hi)
{
    tn_ends(s, f, lo, hi);
    if (f <= F_FADE && c->past[l].cut == s->cut && c->past[l].has >> f & 1u) {
        const int v = c->past[l].v[f];
        *lo = v < *lo ? v : *lo;
        *hi = v > *hi ? v : *hi;
    }
}
static void past_ends(sk_core *c, int l, const tn_sound *s, int f, int was)   /* s has just been turned: was where it stood past the ends the dial has now? */
{
    int lo, hi;
    tn_ends_of(c, l, s, f, &lo, &hi);
    if (f > F_FADE || (was >= lo && was <= hi))
        return;
    if (c->past[l].cut != s->cut)
        c->past[l].has = 0;
    c->past[l].cut = s->cut;
    c->past[l].has |= (uint16_t)(1u << f);
    c->past[l].v[f] = (int16_t)was;
}

/* every generator has at least four to flip through: the kit's cuts are one or two for some of them. Each is
 * { the cut it bends, the voice's eight props in their order (parts/k_cuts.h) } */
const tn_bend TN_BEND[TN_BENDS] = {
    { "SUB DOWN", { 7, { 0, 220, 90, 12, 10, 0, 8, 0 } } },   /* bends ONE LINE */
    { "KNOTTED", { 7, { 0, 60, 700, 60, 80, 0, 1, 20 } } },   /* bends ONE LINE */
    { "LONG SLIDE", { 7, { 0, 300, 240, 30, 40, 220, 20, 60 } } },   /* bends ONE LINE */
    { "SHUT MOUTH", { 8, { 12, 90, 240, 520, 80, 90, 140, 0 } } },   /* bends LATEX */
    { "CORD", { 8, { 12, 260, 90, 160, 260, 0, 40, 60 } } },   /* bends LATEX */
    { "GULP", { 8, { 0, 110, 200, 900, 60, 180, 160, 40 } } },   /* bends LATEX */
    { "GRAVEL", { 9, { 60, 220, 20, 110, 160, 80, 34, 100 } } },   /* bends DROWNED */
    { "FAR TRAIN", { 9, { 60, 90, 20, 60, 420, 60, 28, 160 } } },   /* bends DROWNED */
    { "TAR", { 11, { 0, 420, 3200, 60, 180, 12, 20, 12 } } },   /* bends THE STONES */
    { "LOW BREATH", { 12, { 12, 240, 900, 110, 380, 20, 10, 18 } } },   /* bends SILT */
    { "TRANSFORMER", { 13, { 0, 60, 10, 12, 40, 20, 200, 120 } } },   /* bends HUM */
    { "BEATING", { 13, { 12, 0, 60, 45, 14, 80, 900, 100 } } },   /* bends HUM */
    { "STEAM PIPE", { 46, { 1700, 16, 480, 120, 40, 10, 4, 40 } } },   /* bends WHITE WALL. (THE AC is made up for being shut at 420 HZ: as a bend of that it had 13 dB more at 2 to 7 KHZ than any other AIR) */
    { "FAR ROAD", { 48, { 240, 9, 40, 140, 1200, 0, 0, 20 } } },   /* bends THE AC */
    { "WASP", { 44, { 24, 333, 30, 3, 400, 5200, 2, 60 } } },   /* bends BUZZ */
    { "BAD LAMP", { 45, { 0, 118, 130, 6, 90, 1800, 60, 30 } } },   /* bends CRUSHED */
    { "LEAK", { 34, { 31, 900, 60, 60, 40, 140, 0, 60 } } },   /* bends DRIP */
    { "SWALLOW", { 36, { 12, 220, 55, 200, 340, 60, 20, 30 } } },   /* bends WET DOT */
    { "FAR SHEET", { 42, { 16, 500, 260, -5, 120, 110, 30, 80 } } },   /* bends BIG DUCT */
    { "COIN", { 43, { 3, 3400, 90, 12, 10, 30, 30, 90 } } },   /* bends SPRINKLER */
    { "FIRST KICK", { 0, { 64, 460, 400, 0, 400, 45, 2000, 10 } } },   /* these three: SINE WALL's, as the toy has them */
    { "BARE BUZZ", { 44, { 12, 271, 90, 1, 150, 9000, 0, 80 } } },
    { "FULL WALL", { 46, { 2800, 11, 20, 100, 0, 0, 0, 30 } } },
    { "COLD ROOM", { 49, { 12, 5, 340, 22, 1800, 2600, 60, 140 } } },   /* bends BOWED */
    /* DEPARTURES' own (web/departures) */
    { "TRACK BED", { 12, { 0, 6, 520, 170, 260, 22, 22, 7 } } },
    { "PUDDLES", { 31, { 1500, 90, 3, 20, 24, 10, 6, 60 } } },
    { "RAILS", { 43, { 10, 380, 70, -5, 0, 10, 110, 60 } } },
    { "STATION BELL", { 38, { 24, 1500, 30, 276, 0, 0, 60, 40 } } },
    { "LAST CALL", { 53, { 0, 900, 700, 66, 118, 160, 60, 0 } } },   /* bends TANNOY: bigger, slower, a worn speaker */
    { "THE CROWD", { 53, { 12, 180, 700, 10, 84, 20, 36, 34 } } },   /* bends TANNOY: three of them, short, from the far end. (It was 1900, 30, 80: 13 DB more hiss than anything else in AIR) */
    { "UNDER THE HALL", { 54, { 12, 1800, 240, 8, 60, 520, 4, 60 } } },   /* bends PLATFORM HUM: an octave down, and the loudspeaker nearly shut */
    { "WET FLOOR", { 31, { 2100, 60, 9, 10, 4, 0, 0, 120 } } },   /* PUDDLES as air: the hall's more than the shoe's. The last one: TN_FLOOR */
};

static int same_v(const int16_t *a, const int16_t *b)
{
    int i;
    for (i = 0; i < K_PROPS; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
#ifdef K_DRUMS
int tn_kind(int engine) { return engine == KV_DRUM ? KV_METAL : engine; }
#endif
int tn_presets(const sk_core *c, int engine, uint8_t *list)
{
    int i, n = 0;
    engine = tn_kind(engine);
    for (i = 0; i < K_CUTS; i++)
        if (K_CUT[i].voice == engine)
            list[n++] = (uint8_t)i;
    for (i = 0; i < TN_BENDS; i++)
        if (K_CUT[TN_BEND[i].o.cut].voice == engine)
            list[n++] = (uint8_t)(200 + i);
#ifdef K_DRUMS
    for (i = 0; i < K_CUTS; i++)
        if (K_CUT[i].voice != engine && tn_kind(K_CUT[i].voice) == engine)
            list[n++] = (uint8_t)i;
#endif
    for (i = 0; i < c->owns; i++)
        if (tn_kind(K_CUT[c->own[i].cut].voice) == engine)
            list[n++] = (uint8_t)(100 + i);
    return n;
}
int tn_preset_is(const sk_core *c, const tn_sound *s)
{
    int i;
    if (tn_cut_is(s) >= 0)
        return s->cut;
    for (i = 0; i < TN_BENDS; i++)
        if (TN_BEND[i].o.cut == s->cut && same_v(TN_BEND[i].o.v, s->v))
            return 200 + i;
    for (i = 0; i < c->owns; i++)
        if (c->own[i].cut == s->cut && same_v(c->own[i].v, s->v))
            return 100 + i;
    return -1;
}

int tn_cut_is(const tn_sound *s)
{
    int i;
    for (i = 0; i < K_PROPS; i++)
        if (s->v[i] != K_CUT[s->cut].v[i])
            return -1;
    return s->cut;
}
int tn_env_is(const tn_sound *s)
{
    int i;
    for (i = 0; i < TN_ENVS; i++)
        if (s->env.floor == TN_ENV[i].e.floor && s->env.hold == TN_ENV[i].e.hold && s->env.fade == TN_ENV[i].e.fade && s->env.attack == TN_ENV[i].e.attack)
            return i;
    return -1;
}
int tn_lfo_is(const tn_sound *s)
{
    int i;
    for (i = 0; i < TN_LFOS; i++)
        if (s->lfo.depth == TN_LFO[i].depth && (!i || (s->lfo.rate == TN_LFO[i].rate && s->lfo.shape == TN_LFO[i].shape)))
            return i;
    return -1;
}

/* the props a voice reads only as it is struck (a bit each, from the first): tests/picture_test.c turns each one while it rings, and listens */
static const uint8_t STRUCK[KV_N] = {
    [KV_KICK] = 0x7D, [KV_BASS] = 0xA3, [KV_RUBBER] = 0x7F, [KV_MURK] = 0x07, [KV_RUMBLE] = 0x80, [KV_GRAIN] = 0x8B, [KV_PING] = 0xB3,
    [KV_DRIP] = 0x89, [KV_METAL] = 0xEF, [KV_BUZZ] = 0x87, [KV_HUM] = 0x81, [KV_WALL] = 0x88, [KV_STRINGS] = 0xC1, [KV_HISS] = 0xFF, [KV_THROAT] = 0x11,
#ifdef K_DRUMS
    [KV_DRUM] = 0xFF,
#endif
};
int tn_by_hits(const tn_sound *s)        /* (the voices of dust, pings and drops are over before an LFO gets anywhere: theirs all go by hits, LEVEL too) */
{
    int v = voice_of(s), p = prop_of(v, s->lfo.to);
    return v == KV_GRAIN || v == KV_PING || v == KV_DRIP || (p >= 0 && (STRUCK[v] >> p & 1));
}

/* how much of a loop's sounds isn't there now, by its AMOUNT, its CHANCE and its steps, 0..1. A catch is a whole kit, and who is in and who is out with it:
 * there only the steps skipped by hand take it away. By the beat, CHANCE swapped all six sounds and back (lf1m, 2026-12-30: "without touching anything in the ui this flipped
 * between roams / in a loop several times"). So of a catch AMOUNT and CHANCE are about what moves: dials and held keys come and go, and the sounds stay */
#ifdef TN_ROOMY
#define hd_kit(h, loop) ((h)->catches >> (loop) & 1)
static float hd_away_by(const hd_state *h, int loop) { return h->catches >> loop & 1 ? h->gone[loop] : h->play[loop].off; }
#else
#define hd_kit(h, loop) 0
#define hd_away_by(h, loop) ((h)->play[loop].off)
#endif
static int hd_away(const hd_state *h, int l)   /* the loop whose voice this sound has isn't there now: the sound is as it is without */
{
    return h->by[l][SG_VOICE] >= 0 && h->s.sign[h->by[l][SG_VOICE]].on && hd_away_by(h, h->s.sign[h->by[l][SG_VOICE]].on - 1) >= 1.0f;
}
static const tn_sound *heard_bare(const sk_core *c, int lane) { return c->d[lane].has ? &c->d[lane].got : &c->hand.s[lane]; }   /* without what the loops' presets do */
const tn_sound *tn_heard(const sk_core *c, int lane) { return c->hands.wears[lane] ? &c->hands.worn[lane] : heard_bare(c, lane); }

/* -------------------------------------------------------------- weather --- */
static float lg2(float x)                /* x > 0; close enough to morph by: within 0.01 */
{
    union { float f; uint32_t u; } z;
    float m;
    z.f = x;
    m = (float)((int)(z.u >> 23) - 127);
    z.u = (z.u & 0x7FFFFFu) | 0x3F800000u;
    return m + (-0.34484843f * z.f + 2.02466578f) * z.f - 1.67487759f;
}

static float between(const k_prop *q, float a, float b, float w)   /* one prop of a sound on its way to being another */
{
    float d = b - a;
    if (w <= 0.0f || d == 0.0f)
        return a;
    if (w >= 1.0f)
        return b;
    if (q->unit[0] == 'S' && q->unit[1] == 'T') {   /* a note goes by octaves and fifths: in between it would only be wrong */
        float x = d * w, s = d < 0.0f ? -1.0f : 1.0f, o;
        x *= s;
        o = 12.0f * (float)(int)(x * (1.0f / 12.0f));
        o += x - o >= 9.5f ? 12.0f : x - o >= 3.5f ? 7.0f : 0.0f;
        o = o > s * d ? s * d : o;
        return a + s * o;
    }
    if (q->hi - q->lo < 20 || (q->hi <= 40 && q->lo >= 1))   /* a thing, a chord, samples held: there is nothing in between, and halfway it was suddenly another pipe */
        return a;
    if (a > 0.0f && b > 0.0f && q->hi - q->lo >= 300)
        return a * p_exp2(w * (lg2(b) - lg2(a)));
    return a + d * w;
}

static int kin_of(sk_core *c, int cut)   /* another cut of the same voice, or -1 */
{
    int i, n = 0, pick;
    for (i = 0; i < K_CUTS; i++)
        n += i != cut && K_CUT[i].voice == K_CUT[cut].voice;
    if (!n)
        return -1;
    pick = (int)(p_rndf(&c->dice) * (float)n);
    for (i = 0; i < K_CUTS; i++)
        if (i != cut && K_CUT[i].voice == K_CUT[cut].voice && !pick--)
            return i;
    return -1;
}

static void round_of(sk_core *c, int l)  /* a new round of leaning */
{
    tn_drift *d = &c->d[l];
    d->kin = (int16_t)kin_of(c, tn_heard(c, l)->cut);
    d->turn = 0.0f;
    d->len = (float)(8 + 4 * (int)(p_rndf(&c->dice) * 7.0f));   /* 8 .. 32 bars */
}

static const uint8_t PAIR[KL_N] = { 0, 0, KL_AIR, KL_METAL, KL_VOICE, KL_DUST };   /* who sits in the same part of the spectrum: 0 nobody */
static const uint8_t TWO_TONES[KL_N] = { 0, 0, KL_METAL, KL_AIR, KL_DUST, KL_VOICE };   /* the same on DEPARTURES' platforms, where the voice or bell and the hum are the two that sing */
/* a sound that FLOODS comes and goes by itself, all the way: the weather leaves it alone. That is a round of many bars (26 and up). At the quicker
 * RATEs FLOODS is a shape like the others, and goes by their clock (lf1m, 2026-12-31: "why does 1/16th go flat line?" It was read once a 16th,
 * from the 16th it began at: with a round of one 16th, always at its very start) */
static int tidal(const tn_lfo *w) { return w->shape == SH_FLOODS && TN_RATE[w->rate] > 128; }
static int floods(const sk_core *c, int l) { const tn_sound *s = tn_heard(c, l); return tidal(&s->lfo) && s->lfo.depth >= 50 && prop_of(voice_of(s), s->lfo.to) < 0; }
int tn_ebbs(const sk_core *c, int l) { return floods(c, l) && c->alone != l + 1 && c->sea[l] < 0.06f; }   /* and is out just now */
static void flood_in(sk_core *c, int l, float under)   /* a hand wants it: it is on its way in, and nearly there */
{
    if (c->sea[l] < under)
        c->flood[l] = c->b.step - (uint32_t)(0.35f * (float)TN_RATE[tn_heard(c, l)->lfo.rate]);
}
/* FROM, as bits (core.h). An old one that was kept says only where new sounds came from: it goes on doing that, with the small loops beside it */
int tn_from_kept(int v) { return v & TN_FROM_KEPT ? v & 15 : (v <= 0 ? 0 : v == 1 ? TN_HERE : TN_HERE | TN_ELSEWHERE) | TN_YOURS | TN_ITS; }
static int sounds_from(const sk_core *c) { return c->p[P_ROAM] & (TN_HERE | TN_ELSEWHERE); }   /* where another sound may come from: 0 nowhere, 3 anywhere */
static int leans(const sk_core *c) { return sounds_from(c) && c->p[P_ROAM] < TN_YOURS; }   /* GENERATIVE as it was before the small loops: sounds lean toward their relatives, and the dials sway */
static int small_on(const sk_core *c) { return c->p[P_ROAM] & (TN_YOURS | TN_ITS) && c->p[P_LEAN]; }
static int about_small(const sk_core *c, int p, int v)   /* a dial that says how the small loops go, or how many play beside them: they go on under it, so it is heard as it is turned */
{
    if (tn_mode(c) > M_TAB || (p != P_LEAN && p != P_OFTEN && p != P_FULL && p != P_ROAM))
        return 0;
    return (p == P_ROAM ? v : c->p[P_ROAM]) & (TN_YOURS | TN_ITS) && (p == P_LEAN || c->p[P_LEAN]);
}
#ifdef TN_ROOMY
static void led_level(sk_core *c, int l, int v);
static void led_back(sk_core *c, int l);
static void led_in(sk_core *c, int l);
#else
#define led_level(c, l, v) ((void)0)
#define led_back(c, l) ((void)0)
#define led_in(c, l) ((void)0)
#endif
/* lf1m, 2026-12-31, after half an hour alone with it, small loops and every sound lit and OFTEN at 22: "it ... hasnt moved on from it tho". One sound of six
 * had changed. So there every other change is another sound, and none is let pass: left alone it ends up somewhere else, as slowly as OFTEN says */
static int roves(const sk_core *c) { return sounds_from(c) && !leans(c); }
static int own_moves(const sk_core *c)   /* what the state lets move by itself, and FROM too */
{
    return TN_STATE[c->state].moves & ~((leans(c) ? 0 : MV_SWAY) | (c->p[P_ROAM] ? 0 : MV_WEATHER) | (small_on(c) ? 0 : MV_NUDGE));
}
const char *tn_says(const sk_core *c)
{
    const int may = TN_STATE[c->state].moves;
    return may & MV_NUDGE && small_on(c) ? "SMALL LOOPS PASS, AND IT COMES HOME AGAIN" : may & MV_WEATHER && !c->p[P_ROAM] ? "THE PRESET, AND NOTHING ELSE" : may & MV_SWAY && !leans(c) ? "IT STAYS AS YOU LEFT IT" : TN_STATE[c->state].say;
}
static int heard(const sk_core *c, int l) { return (TN_LED(c) >> l & 1 ? c->d[l].in >= 0.5f : c->d[l].on || c->d[l].wants) && !(c->mute >> l & 1); }
static void hold_on(sk_core *c)          /* GENERATIVE: one sound that stays while the others move over it. The low one, if it plays */
{
    static const uint8_t FIRST[5] = { KL_LOW, KL_VOICE, KL_AIR, KL_DUST, KL_METAL };
    int i;
    for (i = 0; i < 4 && (!c->d[FIRST[i]].on || floods(c, FIRST[i])); i++) { }
    c->anchor = c->lead > 1 && c->hush > 0.0f ? (uint8_t)(c->lead - 1) : FIRST[i];   /* (or the one a hand was just on: it goes on as the hand left it) */
    c->less = c->rest = c->rounds = c->backs = 0;
}
static void play(sk_core *c, int l, int on)   /* a sound comes in or goes out; outside GENERATIVE that is the take's */
{
    tn_drift *d = &c->d[l];
    d->on = (uint8_t)on;
    d->wants = 0;
    d->since = 0;
    d->rests = 0;
    if (tn_mode(c) != M_GEN)
        c->hand.waits = (int16_t)(on ? c->hand.waits & ~(1 << l) : c->hand.waits | 1 << l);
}

int tn_plays(const sk_core *c, int l) { return TN_LED(c) >> l & 1 ? c->d[l].in >= 0.5f : tn_mode(c) == M_GEN || !c->d[l].dial ? c->d[l].on || c->d[l].wants : c->d[l].dial > 0; }
static void land(sk_core *c, int name);
void tn_try(sk_core *c, int p)
{
    if (p == P_ROAM)
        c->backs = c->soon = 1;
    if (p == P_LEAN)
        c->p[P_ROAM] = TN_ITS;           /* (what it is about, and nothing that comes or goes beside it) */
    if (p == P_OFTEN || p == P_WANDER || p == P_JOBS)
        c->p[P_ROAM] = TN_HERE;          /* (who comes and goes is minutes under the small loops: longer than the check listens) */
    if (p >= P_REACT && p <= P_MINDS)
        land(c, 4 * TN_TAKES + 2);
    if (p == P_MINDS)
        c->turn.bars = 200;              /* (it sets out within a bar, as when a hand turns it up: at rest it would sit out half the check) */
    if ((p >= P_SPACE && p <= P_DEPTH) || p == P_JOBS)
        land(c, 4 * TN_TAKES + 2);       /* a take with enough in it to mix: LOW TIDE opens nearly empty */
}

static void bare(sk_core *c, int l)      /* that sound as the take has it: nothing on top */
{
    tn_drift *d = &c->d[l];
    d->has = d->same = d->held = 0;
    d->on = !(c->hand.waits >> l & 1);
    d->wants = d->since = d->kept = 0;
#ifdef TN_ROOMY
    d->down = 0;
#endif
    d->rests = !l && !d->on;             /* (the kick is in nobody's turn: out, it has its own way back) */
    d->dial = 0;
    d->lean = 0.0f;
}
static void calm(sk_core *c, int now)    /* no weather: the take, and nothing else. now: what waits is out already, the rest is in */
{
    int l;
    for (l = 0; l < KL_N; l++) {
        tn_drift *d = &c->d[l];
        if (d->has)
            c->snap |= (uint8_t)(1u << l);
        bare(c, l);
        d->in = now ? (float)d->on : d->in;
        round_of(c, l);
    }
    if (!(TN_STATE[c->state].moves & MV_SWAY))
        for (l = 0; l < 4; l++)
            c->sway[l] = 0.0f;
    hold_on(c);
}

/* THE TAKE IS THE HAND'S. What moves by itself (another sound in a place, leaning, the big dials' sway) is on top of it, and never written into it:
 * when a person takes over it stands still where it is, so nothing jumps, and the take is still under it. KEEP is how what is heard becomes a take */
#ifdef TN_ROOMY
static float down_by(const sk_core *c, int l)   /* dB: how far the sound that came in there is held down (a loop with a sound of its own there has it as loud as it was caught) */
{
    return TN_LED(c) >> l & 1 || (c->hands.wears[l] & 1u && !hd_away(&c->hands, l)) ? 0.0f : 0.5f * (float)c->d[l].down;
}
#endif
static void leant(const sk_core *c, int l, tn_sound *s)   /* the sound that plays there, as far as it leans: what its dials say */
{
    const tn_drift *d = &c->d[l];
    int i;
    tn_copy(s, tn_heard(c, l), sizeof *s);
    if (d->lean > 0.0f && d->kin >= 0 && !(TN_LED(c) >> l & 1) && (!(c->hands.wears[l] & 1u) || hd_away(&c->hands, l)))
        for (i = 0; i < K_PROPS; i++)
            if (!(d->held >> i & 1)) {
                float v = between(tn_prop(s, i), (float)s->v[i], (float)K_CUT[d->kin].v[i], d->lean);
                s->v[i] = (int16_t)(v + (v < 0.0f ? -0.5f : 0.5f));
            }
}
void tn_now(const sk_core *c, int l, tn_sound *s) { leant(c, l, s); }
static void as_heard(const sk_core *c, int l, tn_sound *s)   /* the same to KEEP: as loud as it is too (the one it leans on may be made louder, or softer) */
{
    const tn_drift *d = &c->d[l];
    leant(c, l, s);
    if (d->lean > 0.0f && d->kin >= 0 && !(TN_LED(c) >> l & 1) && (!(c->hands.wears[l] & 1u) || hd_away(&c->hands, l)))
        s->level = (int16_t)lim((int)((float)s->level * p_exp2(0.0083048f * d->lean * (float)(K_CUT[d->kin].db - K_CUT[s->cut].db)) + 0.5f), SK_PAR[P_LEVEL].lo, SK_PAR[P_LEVEL].hi);
#ifdef TN_ROOMY
    if (down_by(c, l) > 0.0f)            /* (LEVEL goes by its square) */
        s->level = (int16_t)lim((int)((float)s->level * k_gain(-0.5f * down_by(c, l)) + 0.5f), SK_PAR[P_LEVEL].lo, SK_PAR[P_LEVEL].hi);
#endif
}
static void arrive(sk_core *c)           /* a person has taken over: all of it stands still. What is on its way in goes on there, what is out waits for a tap */
{
    int l;
    for (l = 0; l < KL_N; l++) {
        tn_drift *d = &c->d[l];
        d->on = d->on || (d->wants && d->in > 0.0f);
        d->wants = 0;
        if (d->on)
            d->rests = 0;
    }
}

#include "jobs.h"

static void one_of(const sk_core *c, tn_sound *s, int from, int l)   /* that place's sound in another take: as a person kept it, or as it came */
{
    if (c->kept[from])
        tn_copy(s, &c->kept[from]->s[l], sizeof *s);
    else {
        one_in(s, from, l);
        rows_in(c, s, from, l);
    }
}
#define LISTENS 6                        /* how many it listens to before it brings one in (JOBS) */
static int some_take(sk_core *c)         /* one of those FROM lets a sound come from */
{
    const int where = sounds_from(c), here = c->hand.name & ~3;
    int from;
    if (where == TN_HERE)
        return here + (int)(p_rndf(&c->dice) * 4.0f);
    if (where != TN_ELSEWHERE)
        return (int)(p_rndf(&c->dice) * (float)(TN_SCENES * TN_TAKES));
    from = (int)(p_rndf(&c->dice) * (float)((TN_SCENES - 1) * TN_TAKES));
    return from + (from >= here ? TN_TAKES : 0);
}
static void fetch(sk_core *c, int l)     /* another sound for that place, from where ROAM lets it look */
{
    tn_drift *d = &c->d[l];
    const int where = sounds_from(c);
    int from = c->hand.name, tries, i, best = -1;
    float least = 0.0f, w;
    tn_sound s;
#ifdef TN_ROOMY
    const float was = stood(c, l);
#endif
    for (i = 0; i < (c->p[P_JOBS] && where ? LISTENS : 1); i++) {
        from = c->hand.name;
        if (where)
            from = some_take(c);
        for (tries = 0; tries < 2 && from == d->from; tries++)
            from = (from & ~3) + ((from + 1) & 3);
        if (!c->p[P_JOBS])
            continue;
        if (from == c->hand.name)
            tn_copy(&s, &c->hand.s[l], sizeof s);
        else
            one_of(c, &s, from, l);
        w = clash(c, l, &s, s.turn);
        if (best < 0 || w < least) { best = from; least = w; }
    }
    if (best >= 0)
        from = best;
    if (!where || from == c->hand.name)
        d->has = 0;
    else {
        one_of(c, &d->got, from, l);
        sits(c, l, &d->got);
        d->has = 1;
    }
    d->from = (int16_t)from;
#ifdef TN_ROOMY
    comes_in(c, l, was);
#endif
    d->since = d->same = d->held = 0;
    c->snap |= (uint8_t)(1u << l);
    round_of(c, l);
}
/* lf1m, 2026-12-31, with only ITS OWN LOOPS lit: "low from platter - even though source sare this scene / my loops -- mind you this groove sounds kinda
 * good, but if it had landed there because i had 'from other scenes' selected --- would be better". What a source brought stays when its light goes
 * out, and is the first to go: at the next change, asked for or not */
static int left_over(const sk_core *c, int l)
{
    const tn_drift *d = &c->d[l];
    return d->has && d->from != c->hand.name && !(sounds_from(c) & (d->from / TN_TAKES == c->hand.name / TN_TAKES ? TN_HERE : TN_ELSEWHERE));
}
static void goes_home(sk_core *c, int l) /* the take's own sound is in its place again, at once */
{
    tn_drift *d = &c->d[l];
#ifdef TN_ROOMY
    const float was = stood(c, l);
#endif
    d->has = 0;
    d->from = c->hand.name;
#ifdef TN_ROOMY
    comes_in(c, l, was);
#endif
    d->since = d->same = d->held = 0;
    c->snap |= (uint8_t)(1u << l);
    round_of(c, l);
}

static int playing(const sk_core *c)     /* (two that flood count as one: they are hardly ever both there) */
{
    int l, n = 0;
    for (l = 1; l < KL_N; l++)
        n += heard(c, l) ? floods(c, l) ? 1 : 2 : 0;
    return (n + 1) / 2;
}

/* who goes: whoever has been here longest, sooner one that shares its place; not the one that holds still, unless it is the last. 0: nobody */
static int goes(sk_core *c)
{
    const uint8_t *pair = tn_station(c) ? TWO_TONES : PAIR;
    int l, who = 0, n = playing(c);
    float most = -9.0f, w;
    for (l = 1; l < KL_N; l++) {
        if (!heard(c, l) || floods(c, l) || (l == c->anchor && n > 1))
            continue;
        w = 2.0f * (float)c->d[l].since + (pair[l] && heard(c, pair[l]) ? 5.0f : 0.0f) + 2.0f * p_rndf(&c->dice);
        if (c->p[P_JOBS])
            w += 3.0f * jobs(c) * clash(c, l, tn_heard(c, l), tn_heard(c, l)->turn);
        if (w > most) { most = w; who = l; }
    }
    return who;
}
static int dry_for(const sk_core *c) { return is_simmer(tn_heard(c, 0)->cut) ? 40 : 24; }   /* bars the tones may go on with no low under them (SIMMER has some of its own) */
#define REST_LEAST 8                     /* bars a sound that a hand put out for now is out, whoever's turn it is; */
#define REST_MOST 32                     /* and after these it is its turn */
static int naps(const sk_core *c, int l) { return c->d[l].rests && c->d[l].rests <= REST_LEAST; }
static int low_due(const sk_core *c, int asked) { return c->dry >= dry_for(c) && !c->d[KL_LOW].on && !c->d[KL_LOW].wants && !(c->mute >> KL_LOW & 1) && (asked || !naps(c, KL_LOW)); }
static int comes(sk_core *c, int asked)  /* who comes: whoever has been away longest, sooner into an empty place. One that a hand put out stays out; for now: a while. asked: that one too */
{
    const uint8_t *pair = tn_station(c) ? TWO_TONES : PAIR;
    int l, who = 0;
    float most = -99.0f, w;
    if (low_due(c, asked))
        return KL_LOW;
    for (l = 1; l < KL_N; l++) {
        if (c->d[l].on || c->d[l].wants || c->mute >> l & 1 || floods(c, l) || (!asked && naps(c, l)))
            continue;
        w = 2.0f * (float)c->d[l].since - (pair[l] && heard(c, pair[l]) ? tn_station(c) && (l == KL_VOICE || l == KL_AIR) ? 60.0f : 7.0f : 0.0f) + 2.0f * p_rndf(&c->dice);
        if (c->p[P_JOBS])
            w -= 3.0f * jobs(c) * clash(c, l, tn_heard(c, l), tn_heard(c, l)->turn);
        if (w > most) { most = w; who = l; }
    }
    return who;
}

/* another sound for that place from where ROAM lets it look, by another name than the one that is there, and at once: it plays on. The kick keeps its
 * pattern, so the beat goes on under it. 0: there is none */
static int heads_for(sk_core *c);
static int renew(sk_core *c, int l, int way)   /* way: the take it is on its way to, + 1 (heads_for); of that scene, then, and a kick with its own beat. 0: anywhere FROM looks */
{
    tn_drift *d = &c->d[l];
    tn_sound s;
    float least = 0.0f, w;
    int from, tries, is = tn_heard(c, l)->cut, n = 0, best = -1;
#ifdef TN_ROOMY
    const float before = stood(c, l);
#endif
    for (tries = 0; tries < 16; tries++) {
        from = way && tries < TN_TAKES ? ((way - 1) & ~3) + ((way - 1 + tries) & 3) : some_take(c);
        if (way && from == c->hand.name)
            continue;
        one_of(c, &s, from, l);
        if (s.cut == is || s.level < 20 || (tidal(&s.lfo) && s.lfo.depth >= 50))   /* (one that floods might not be there for minutes) */
            continue;
        if ((!l && !way) || tn_station(c)) {   /* (and a train its name) */
            const tn_sound *was = tn_heard(c, l);
            s.phrase = was->phrase; s.turn = was->turn; s.loop = was->loop; s.trim = was->trim; s.habit = was->habit;
            tn_steps_from(&s, was); s.near = was->near; s.late = was->late; s.stuck = was->stuck;
        }
        w = c->p[P_JOBS] ? clash(c, l, &s, s.turn) : 0.0f;
        if (best < 0 || w < least) {     /* (the first one there is, or of a few the one that lies over the others least) */
            best = from; least = w;
            tn_copy(&d->got, &s, sizeof s);
        }
        if (++n >= (c->p[P_JOBS] && l ? LISTENS : 1) || (way && (!l || tries >= TN_TAKES - 1)))
            break;
    }
    if (best < 0)
        return 0;
    if (l)
        sits(c, l, &d->got);
    d->has = 1;
    d->from = (int16_t)best;
#ifdef TN_ROOMY
    comes_in(c, l, before);
#endif
    d->since = d->same = d->held = 0;
    d->wants = 0;
    c->snap |= (uint8_t)(1u << l);
    round_of(c, l);
    return 1;
}

/* lf1m, 2026-12-29: "sounds from anywhere, and hitting change a few times, i would expect red line to change to bunker or something eventually".
 * One sound becomes another: the one that has been the same for longest, the kick and the low like the rest; or, where there is room, one more
 * comes in as something new. floor: 1 only the kick or the low, -1 not them */
static int trade(sk_core *c, int floor, int way)
{
    int l, who = -1;
    float most = -1.0f, w;
    c->turns += !floor;
    if (!floor && playing(c) < how_many(c) && c->turns & 1u && (l = comes(c, 0)) && renew(c, l, way)) {
        play(c, l, 1);
        who = l;
    } else {
        for (l = floor < 0 ? KL_DUST : 0; l < (floor > 0 ? KL_DUST : KL_N); l++) {
            if (c->mute >> l & 1 || !c->d[l].on || (floods(c, l) && (floor || c->sea[l] < 0.3f)))
                continue;
            w = 2.0f * (float)c->d[l].same + 2.0f * p_rndf(&c->dice);
            if (w > most) { most = w; who = l; }
        }
        if (who < 0 || !renew(c, who, way))
            return 0;
    }
    if (who >= KL_DUST && c->hand.name / TN_TAKES != TN_WALL) {   /* and it is heard: for a while it is the one in front */
        c->lead = (uint8_t)(who + 1);
        c->stay = 8;
    }
    return 1;
}

/* lf1m, 2026-12-31, an hour in: "why this wander has been stuck in the same area". Every sound was another by then, each from somewhere else, over the one
 * beat: a handful of everything is the same place all along. So left alone it is on its way somewhere: to one take of another scene (or of this one, where
 * FROM looks no further), a sound at a time, the kick with its beat. When two to four of them have come the take itself lands, with its dials, its tempo and its
 * picture, and it is on its way to the next; every scene once before any comes round again */
#define LEG(c) (2 + (c)->p[P_OFTEN] / 40)   /* (two where OFTEN is low: minutes, not an hour) */
static int own_scene(const sk_core *c) { return c->hand.name / TN_TAKES; }
static int near_only(const sk_core *c) { return sounds_from(c) == TN_HERE; }
static int heads_for(sk_core *c)         /* that take, + 1 */
{
    const int here = own_scene(c), near = near_only(c), was = c->way - 1;
    int i, at;
    if (!c->way || was == c->hand.name || c->leg >= LEG(c) || (was / TN_TAKES == here) != near) {
        const int n = near ? TN_TAKES : TN_SCENES, is = near ? c->hand.name % TN_TAKES : here, from = near ? TN_SCENES : 0;   /* (where it has been: the scenes, and after them the takes of this one) */
        const uint32_t all = (1u << n) - 1u;
        uint32_t been = (uint32_t)c->been >> from & all;
        been |= 1u << is;
        if (been == all) been = 1u << is;
        c->been = (uint16_t)((c->been & ~(all << from)) | been << from);
        at = (int)(p_rndf(&c->dice) * (float)n) % n;
        for (i = 0; i < n && been >> at & 1; i++) at = (at + 1) % n;
        at = near ? here * TN_TAKES + at : at * TN_TAKES + (int)(p_rndf(&c->dice) * (float)TN_TAKES) % TN_TAKES;
        c->way = (uint8_t)(at + 1);
        c->leg = 0;
    }
    c->leg++;
    return c->way;
}
static void remember(sk_core *c);
static int hd_writes(const sk_core *c);
static int moves_on(sk_core *c)          /* there: on the next beat home is that take. Whose loops these are stays as it was: they come along (tn_loops_of) */
{
    if (c->leg < LEG(c) || !c->way || c->way == c->hand.name + 1 || c->alone || c->land >= 0 || c->back_to || hd_writes(c))
        return 0;
    if (!c->left) {
        remember(c);                     /* (all the way BACK is where a hand last had it, however many places ago that is) */
        c->left = 1;
    }
    c->land = (int16_t)(c->way - 1);
    c->by_itself = 1;
    return 1;
}

static int clears(sk_core *c, int asked) /* what is left over: of those that play the one that has been here longest, for one from where FROM looks now, or the take's own; the silent ones go unheard. 0: nobody */
{
    int l, who = -1, most = -1, w;
    for (l = 0; l < KL_N; l++) {
        tn_drift *d = &c->d[l];
        if (!left_over(c, l) || c->mute >> l & 1)   /* (one that a hand put out is the hand's, until it is back) */
            continue;
        if (!d->on && !d->wants && d->in <= 0.0f)
            goes_home(c, l);
        else if (d->on && (w = d->same + (floods(c, l) && c->sea[l] < 0.3f ? 0 : 100)) > most) { most = w; who = l; }
    }
    if (who < 0)
        return 0;
    if (!sounds_from(c) || (!asked && who < KL_DUST && c->hand.name / TN_TAKES == TN_WALL) || !renew(c, who, 0))
        goes_home(c, who);
    if (asked && who >= KL_DUST && c->hand.name / TN_TAKES != TN_WALL) {
        c->lead = (uint8_t)(who + 1);
        c->stay = 8;
    }
    return 1;
}

/* at an 8-bar line, if it is time: one thing, and only one. It takes sounds away one by one, leaves what is left alone for a while, brings them
 * back one by one, and leaves that alone. What comes back is what went; every other time, if ROAM lets it, something in its place. The floor never
 * goes; but if ROAM lets it, every fourth change is another kick or another low in its place. Asked for, it is always something from what FROM has
 * lit: another sound (trade), or where only loops are, a small loop at once (small_ask); and what is left over from before goes first */
static int small_ask(sk_core *c);
static void line(sk_core *c, int asked)
{
    int l, n = playing(c), most = how_many(c), least = most > 2 ? most - 2 : most - 1;
    for (l = 1; l < KL_N; l++)
        c->d[l].since += c->d[l].since < 50;
    for (l = 0; l < KL_N; l++)
        c->d[l].same += c->d[l].same < 50;
    if (asked) {
        int did;
        remember(c);                     /* (BACK: to before it) */
        did = clears(c, 1) || (sounds_from(c) && trade(c, 0, 0));
        if ((!did || !sounds_from(c)) && small_ask(c))
            did = 1;
        if (did) {
            c->rest = 1;
            return;
        }
    }
    /* lf1m, 2026-12-26: "just meandering with dissonant tones and no low end". The low can be out, and not for long: it comes back by itself, and
     * the one that has been here longest makes room for it */
    if (!asked && low_due(c, 0)) {
        c->anchor = KL_LOW;
        l = n >= most ? goes(c) : 0;
        if (l)
            play(c, l, 0);
        play(c, KL_LOW, 1);
        c->rest = 1;
        return;
    }
    if (!asked && clears(c, 0)) {
        c->rest = 1;
        return;
    }
    if (!asked && roves(c)) {
        if (!c->rest && moves_on(c)) {
            c->rest = 1;
            return;
        }
        if (!c->rest && trade(c, c->hand.name / TN_TAKES == TN_WALL ? -1 : 0, heads_for(c))) {
            c->rest = 1;
            return;
        }
        c->rest = 0;                     /* (and the next one is a sound again) */
    } else if (c->rest && !asked && n >= least && n <= most) {
        c->rest--;
        return;
    }
    if (!asked && leans(c) && c->hand.name / TN_TAKES != TN_WALL && ++c->turns % 4u == 0 && trade(c, 1, 0))   /* (SINE WALL's kick and hum stay, as the toy's did) */
        return;
    c->less = n >= most ? 1 : n <= least ? 0 : c->less;
    l = c->less ? goes(c) : comes(c, 0);
    if (!l && n > 0 && n < most) {       /* nobody can go (one that holds still, one that floods): the other way, or it waits here for ever. lf1m's hour of 2026-12-31 did, with three places out and the kick and the low in turn */
        c->less = !c->less;
        l = c->less ? goes(c) : comes(c, 0);
    }
    if (!l)
        return;
    if (c->less) {
        if (n >= most && ++c->rounds % 2u == 0) {   /* now and then another one holds still */
            c->anchor = (uint8_t)l;
            l = goes(c);
        }
        play(c, l, 0);
        n--;
    } else {
        const int by_hand = c->d[l].rests, new = roves(c) && !by_hand && renew(c, l, heads_for(c));   /* (what a hand put out for now is what comes back) */
        play(c, l, 0);
        c->backs++;
        if (sounds_from(c) && !(c->backs & 1u) && !by_hand && !new)
            c->d[l].wants = 1;
        else
            c->d[l].on = 1;
        n++;
    }
    c->rest = !roves(c) && (n <= least || n >= most);
}

/* lf1m, 2026-12-29: "is it possible to set 'off for now' myself?" A sound that a hand put out for now is out as if the weather had taken it, and comes
 * back in its turn (comes), but not at once. Its turn may never come, with CHANGES at nothing, or for one that floods, which has none: so after
 * REST_MOST bars it is back at the next 8-bar line, and where that is one too many, the one that has been here longest makes room. The kick is back at
 * the first such line after REST_LEAST, on the one. STAY and AGAIN hold all of it where it is */
static void put_out(sk_core *c, int l, int good)   /* good: until a hand has it back */
{
    c->mine |= (uint8_t)(1u << l);
    c->leg = c->left = 0;
    c->woke &= (uint8_t)~(1u << l);
    if (good || tn_mode(c) != M_GEN || TN_LED(c) >> l & 1) {   /* (over a caught loop too: there its turn would not come) */
        if (c->d[l].rests)
            play(c, l, 1);               /* (as one that was switched off while it played) */
        c->mute |= (uint8_t)(1u << l);
        return;
    }
    play(c, l, 0);
    c->d[l].rests = 1;
    c->d[l].dial = 0;
    if (!tn_station(c) || !l)            /* a hand is answered now; only a train leaves slowly */
        c->d[l].in = 0.0f;
    if (c->lead == l + 1)
        c->lead = 0;
    if (c->anchor == l)
        hold_on(c);
}
static void rested(sk_core *c)           /* a bar has gone by */
{
    int l;
    for (l = 0; l < KL_N; l++)
        c->d[l].rests += c->d[l].rests && c->d[l].rests < 250;
}
static int is_due(sk_core *c)            /* at an 8-bar line: one of them, the longest first. 0: nobody */
{
    int l, who = 0;
    for (l = 1; l < KL_N; l++)
        if (c->d[l].rests > REST_MOST && !(c->mute >> l & 1) && (!who || c->d[l].rests > c->d[who].rests))
            who = l;
    if (!who)
        return 0;
    l = !floods(c, who) && playing(c) >= how_many(c) ? goes(c) : 0;
    if (l)
        play(c, l, 0);
    play(c, who, 1);
    if (floods(c, who))
        flood_in(c, who, 0.5f);
    c->rest = 1;
    return 1;
}

/* ---------------------------------------------------------------- modes --- */
static void note_before(sk_core *c)
{
    int i;
    tn_copy(&c->before, &c->hand, sizeof c->hand);
    for (i = 0; i < KL_N; i++)
        tn_copy(&c->d_before[i], &c->d[i], sizeof c->d[i]);
    for (i = 0; i < 4; i++) {
        c->p_before[i] = c->p[i];
        c->sway_before[i] = c->sway[i];
    }
    c->woke = 0;
    c->had = 1;
    c->loops_were = c->loops_of;
}
static void in_front(sk_core *c, int l);
static void anew(sk_core *c);
static void elsewhere(sk_core *c);
static float bar(const sk_core *c) { return P_SR * 240.0f / c->b.bpm; }

static float hd_big(const hd_state *h, int f);   /* (hands.h) */
static int hd_writes(const sk_core *c);
static void hd_mark(sk_core *c, int first, int whole);
static void hd_stamp(sk_core *c, int l, int f, float v);
static int hd_find(const sk_core *c, int loop, int lane, int f);
static int hd_choice(const tn_sound *s, int f);
static void hd_note(hd_state *h, int lane, int f, int voice, float base, float v);
#ifdef TN_ROOMY
static void hd_odd(sk_core *c, int what, int a);
#endif
static void hd_adopt(sk_core *c, int l);
static void hd_wear(sk_core *c);
static void hd_taken(sk_core *c, int l, int part, uint32_t fields);
static void hd_fresh(sk_core *c);
static void hd_stepped(sk_core *c);
static void hd_press(sk_core *c, int l, int part, const tn_sound *t);
static void hd_bend(sk_core *c, int l, const tn_sound *was, const tn_sound *now, int whole);
static void enter(sk_core *c, int event)
{
    int from = c->state, to = tn_next(from, event), was = TN_STATE[from].mode, is = TN_STATE[to].mode;
    if (event != EV_QUIET)
        c->quiet = c->leg = c->left = 0; /* (a hand: what it does has a whole leg before home moves on by itself) */
    if (to == from)
        return;
    c->was[c->was_n % TN_WAS].step = c->b.step;
    c->was[c->was_n % TN_WAS].from = (uint8_t)from;
    c->was[c->was_n % TN_WAS].event = (uint8_t)event;
    c->was[c->was_n % TN_WAS].to = (uint8_t)to;
    c->was_n++;
    c->state = (uint8_t)to;
    c->quiet = 0;
    if (was == M_GEN && is != M_GEN) {   /* caught: it stands still, on top of the take. A step back is the take alone, and another one what was caught */
        int i;
        note_before(c);
        arrive(c);
        for (i = 0; i < KL_N; i++) {
            tn_drift *d = &c->d_before[i];
            d->has = d->held = d->wants = d->dial = 0;
            d->lean = 0.0f;
            d->on = !(c->hand.waits >> i & 1);
            d->rests = !i && !d->on;
        }
        for (i = 0; i < 4; i++)
            c->sway_before[i] = 0.0f;
        c->laps = 0;                     /* (what goes round goes on: as it is now) */
    }
    if (is == M_GEN && was != M_GEN) {
        int i;
        for (i = 0; i < KL_N; i++) {     /* it goes on from where it stood still (with what the dials had brought in, or sent out) */
            tn_drift *d = &c->d[i];
            d->on = (uint8_t)(d->dial ? d->dial > 0 : d->on);
            d->rests = (uint8_t)(d->on ? 0 : d->rests ? d->rests : !i);
            d->wants = d->since = d->kept = 0;
            d->dial = 0;
        }
        hold_on(c);
        c->last_line = c->b.step / 128u;
        c->laps = 0;
    }
    if ((to == ST_TWEAKS && from == ST_LISTENS) || (to == ST_NUDGED && from != ST_NUDGED))
        remember(c);
    if (to == ST_TWEAKS && from == ST_LISTENS)
        note_before(c);                  /* one undo a fiddle, not one a detent */
}

/* --------------------------------------------------------------- orders --- */
/* where a dial is now, with everything that moves it besides the hand: LFOs, loops, the wandering, the four big dials, the held keys */
float tn_live(const sk_core *c, int p)
{
    if (p >= 0 && p < 4)
        return c->dial[p];
    if (p == P_TEMPO)
        return c->b.bpm;
    if (p == P_KEY)
        return c->b.key;
    if (p == P_SWING)
        return 100.0f * c->b.swing;
    if (p >= P_ROOM && p <= P_RING)
        return c->walls[p - P_ROOM];
    if (p == P_REACT)
        return reacts(c);
    if (p == P_MINDS)
        return 100.0f * away(c);
    if (p == P_FULL)
        return (float)(tn_mode(c) == M_GEN ? how_many(c) : c->p[p]);
    return P_IS_LEVEL(p) ? c->loud[p - P_LEVEL] : (float)tn_dial(c, p);
}
float tn_field_live(const sk_core *c, int f)   /* (of the sound in hand) */
{
    return c->live[f];
}

int tn_dial(const sk_core *c, int p)
{
    const tn_take *t = &c->hand;
    if (P_IS_LEVEL(p))
        return tn_heard(c, p - P_LEVEL)->level;
    switch (p) {
    case P_TEMPO: return t->bpm;
    case P_KEY: return t->key;
    case P_SWING: return t->swing;
    case P_ROOM: return t->room;
    case P_ECHO: return t->echo;
    case P_LID: return t->lid;
    case P_RING: return t->ring;
    default: p = p < 0 ? 0 : p; return p < 4 ? (int)(p_clamp((float)c->p[p] + c->sway[p], 0.0f, 100.0f) + 0.5f) : c->p[p];   /* (with what has drifted: a hand goes on from there) */
    }
}

static void bring(sk_core *c, int l)     /* a hand wants it: now */
{
    if (!c->d[l].on)                     /* (one that was still leaving, to come back as another, stays) */
        play(c, l, 1);
    if (floods(c, l))
        flood_in(c, l, 0.5f);
    c->d[l].dial = 0;
    c->d[l].kept = 1;
    c->d[l].in = 1.0f;
    led_back(c, l);
    c->mine |= (uint8_t)(1u << l);
}

static void wake_up(sk_core *c, int l)  /* a hand on a dial of a sound that is switched off: it is on again, or nobody would hear what the hand does */
{
    if (!(c->mute >> l & 1))
        return;
    hd_mark(c, 1, !hd_writes(c));        /* (while it records, a step back is about the loop, and the dials stand) */
    c->mute &= (uint8_t)~(1u << l);
    c->woke |= (uint8_t)(1u << l);
    bring(c, l);
}

static void put_dial(sk_core *c, int p, int v)
{
    tn_take *t = &c->hand;
    v = lim(v, SK_PAR[p].lo, SK_PAR[p].hi);
    if (P_IS_LEVEL(p)) {
        bring(c, p - P_LEVEL);
        t->s[p - P_LEVEL].level = (int16_t)v;
        led_level(c, p - P_LEVEL, v);
        if (c->d[p - P_LEVEL].has)
            c->d[p - P_LEVEL].got.level = (int16_t)v;
        return;
    }
    switch (p) {
    case P_TEMPO: t->bpm = (int16_t)v; c->bpm_to = 0.0f; c->b.bpm = (float)v; break;
    case P_KEY: t->key = (int16_t)v; break;
    case P_SWING: t->swing = (int16_t)v; break;
    case P_ROOM: t->room = (int16_t)v; break;
    case P_ECHO: t->echo = (int16_t)v; break;
    case P_LID: t->lid = (int16_t)v; break;
    case P_RING: t->ring = (int16_t)v; break;
    default: c->p[p] = (int16_t)v; if (p < 4) c->sway[p] = 0.0f; break;
    }
}

static void flaps(sk_core *c, int n);
static void land(sk_core *c, int name)   /* a take, now */
{
    int i, fresh = 0;
    const int whose = tn_loops_of(c);
    for (i = 0; i < KL_N; i++)           /* (put out for now while the take was on its way: it is about this one) */
        fresh |= (c->d[i].rests == 1) << i;
    tn_load(c, &c->hand, name & 63, name >> 6 & 1);
    c->snap = 63u;
    c->bpm_to = (float)c->hand.bpm;
    c->land = -1;
    hd_fresh(c);
    c->lead = 0;                         /* a new place: nobody is in front yet */
    c->way = c->leg = 0;
    c->loops_of = (uint8_t)(c->by_itself && whose != name / TN_TAKES ? whose + 1 : 0);
    if (!c->by_itself) c->left = 0;
    c->by_itself = 0;
    c->stay = 2;
    for (i = 0; i < 4; i++)              /* its dials are where it has them. (What a loop or a finger does to one is as far from there) */
        c->p[i] = c->hand.big[i];
    for (i = 0; i < KL_N; i++)           /* and its habits count from here */
        k_when_reset(&c->b.lane[i].when);
    for (i = 0; i < KL_N; i++) {
        c->stray[i].n = c->stray[i].back = c->stray[i].bars = 0;
        c->stray[i].add = c->stray[i].cut = 0;
        c->stray[i].x = 0.0f;
    }
    for (i = 0; i < KL_N; i++) {         /* each flood from its own start: out, and in after so many bars. (The hum: nearly in already) */
        const tn_flood *f = flood_of(name & 63, i);
        c->flood[i] = c->b.step + (f ? 16u * f->after : 0u) - (uint32_t)((i == KL_LOW ? 0.4f : 0.1125f) * (float)TN_RATE[c->hand.s[i].lfo.rate]);
        c->sea[i] = 1.0f;
    }
    turn_home(c);
    calm(c, 1);
    for (i = 0; i < KL_N; i++)
        if (fresh >> i & 1 && tn_mode(c) == M_GEN)
            put_out(c, i, 0);
    for (i = 0; i < KL_N; i++)
        c->away[i] = c->mute >> i & 1 ? 1.0f : 0.0f;
    anew(c);
    elsewhere(c);
    flaps(c, 9);
}

/* a dial that needs another one to be heard. It says so (tn_waits) and leaves that one alone: a hand moves the dial it is on, and no other.
 * lf1m, 2026-12-31: "i touch attack, and put it back to 0 --- to me, the settings in both the screenshots are the same" */
const tn_wait TN_WAIT[TN_WAITS] = {
    /* `says`: from where on it is silent, measured on every sound of the 36 takes. (`at`: when the old way turned it on. That was a guess, and it had dials gray that were heard) */
    { KV_GRAIN, KG_AT, KG_BODY, 0, 90, 130, 10 },     /* where the body is: there is none */
    { KV_PING, KP_RATIO, KP_METAL, 0, 40, 80, 6 },   /* which bell: it is no bell */
    { KV_RUMBLE, KU_WIDTH, KU_FROM, 1, 40, 10, 65 },  /* the noise's width: there is no noise */
    { KV_KICK, KK_TONE, KK_CLICK, 0, -1, 0, 10 },     /* where the click is: there is none */
    { KV_METAL, KT_WITH, KT_HAND, 0, -1, 0, 62 },     /* what it is hit with: too deep a duct to ring any other way (only THING 1), so only the hand itself tells */
    /* how a note comes and goes: it is still there when the next one comes */
    { KV_BASS, KB_SOFT, KB_LENGTH, 1, 100, 60, TN_TOUCH },
    { KV_HUM, KH_SWELL, KH_LENGTH, 1, 70, 50, TN_TOUCH }, { KV_HUM, KH_FADE, KH_LENGTH, 1, 70, 50, TN_TOUCH },
    { KV_STRINGS, KS_SWELL, KS_LENGTH, 1, 70, 50, TN_TOUCH }, { KV_STRINGS, KS_FADE, KS_LENGTH, 1, 70, 50, TN_TOUCH },
    { KV_WALL, KW_SOFT, KW_LENGTH, 1, 70, 50, TN_TOUCH }, { KV_WALL, KW_SOFT, KW_SPECKS, 1, 70, 40, 100 },   /* (specks: it is heard all the way) */
    { -1, F_HOLD, F_FLOOR, 1, 99, 0, 99 }, { -1, F_FADE, F_FLOOR, 1, 99, 0, 99 },   /* nothing to fall to */
    { -1, F_RATE, F_DEPTH, 0, 1, 70, 1 }, { -1, F_SHAPE, F_DEPTH, 0, 1, 70, 1 }, { -1, F_TO, F_DEPTH, 0, 1, 70, 1 },
    { -1, F_ECHO, TN_PLACE + P_ECHO, 0, -1, 0, 1 }, { -1, F_ROOM, TN_PLACE + P_ROOM, 0, -1, 0, 1 },   /* its share of what the scene has next to none of */
};
/* the note of a voice that is held open, is it over? (Any other: always) */
static int let_go(const k_lane *n)
{
    switch (n->cut < 0 || n->next != n->cut ? -1 : (int)K_CUT[n->cut].voice) {
    case KV_BASS: return n->s.b.left <= 0.0f;
    case KV_HUM: return n->s.k.left <= 0.0f;
    case KV_WALL: return n->s.l.left <= 0.0f;
    case KV_STRINGS: return n->s.m.left <= 0.0f;
    default: return 1;
    }
}
#define TN_SIMMER 6                      /* in K_CUT (picture_test sees that it is) */
/* the low ones send little and lie over what comes back, and SIMMER is all skin: more is needed before there is a thing to hear. So many times what it says */
static float hides(const tn_sound *s, const tn_wait *w)
{
    const int v = voice_of(s), away = w->on >= TN_PLACE;
    if (v == KV_KICK && s->cut == TN_SIMMER) return away ? 45.0f : 7.0f;
    return !away || v != KV_RUMBLE ? 1.0f : w->f == F_ECHO ? 36.0f : 6.0f;
}
/* as a sound is written, or with c as it is heard there: s is what is heard */
const tn_wait *tn_waits(const sk_core *c, int l, const tn_sound *s, int f)
{
    int i;
    for (i = 0; i < TN_WAITS; i++) {
        const tn_wait *w = &TN_WAIT[i];
        float is;
        if (f != w->f || (w->voice >= 0 && w->voice != voice_of(s)) || (w->voice == KV_METAL && s->v[KT_THING] != 1)) continue;
        if (w->on >= TN_PLACE) {
            if (!c || tn_station(c) || (f == F_ROOM && voice_of(s) == KV_HISS)) continue;   /* (a hall is another room, and a hiss brings its own) */
            is = c->walls[w->on == TN_PLACE + P_ECHO];
        } else if (w->says == TN_TOUCH) {
            if (c && (int32_t)(c->b.step - c->let[l]) >= 64) return w;   /* four bars without a gap */
            continue;
        } else {
            is = (float)tn_field(s, w->on);
            if (c && !w->less && w->voice >= 0 && c->b.lane[l].v[w->on] > 3.5f * (float)w->says * hides(s, w)) continue;   /* (its dial is down, but something else is pushing it) */
        }
        if (w->voice >= 0 && s->lfo.depth && tn_role(w->voice, s->lfo.to) == w->on) continue;   /* its LFO goes there and back */
        if (w->less ? is > (float)w->says : is < (float)w->says * hides(s, w)) return w;
    }
    return 0;
}
/* The dials of the whole, the same way. Measured in every mode, soloed, with only the kick and the low, with STAY on (2026-12-31) */
static int only_small(const sk_core *c, int k)   /* a big dial that has nothing for the kick, and never moves it either */
{
    static const uint8_t SMALL[] = { A_CROWD, A_DUST, A_AIR, A_VOICE, A_METAL, A_TRAINS, A_RING, A_WARP };
    const int16_t (*to)[A_N] = TN_BIG[c->hand.name / TN_TAKES][k].to;
    int a, i;
    for (a = 0; a < A_N; a++) {
        for (i = 0; i < (int)sizeof SMALL && SMALL[i] != a; i++) ;
        if (i == (int)sizeof SMALL && (to[0][a] || to[1][a]) && !(a == A_ECHO && tn_station(c))) return 0;
    }
    return 1;
}
static int sounds(const sk_core *c, int l) { return c->alone ? c->alone == l + 1 : heard(c, l); }
static int notes(const sk_core *c)        /* does anything play that has a note? */
{
    int l;
    for (l = KL_LOW; l < KL_N; l++) {
        const int v = voice_of(tn_heard(c, l));
        if (sounds(c, l) && v != KV_KICK && v != KV_RUMBLE && v != KV_GRAIN && v != KV_WALL && v != KV_HISS) return 1;
    }
    return 0;
}
static int swings(const sk_core *c)       /* does anything that is heard have a hit between the eighths? */
{
    const uint32_t read = k_band_read(&c->b);
    k_read_t o;
    uint32_t k;
    int l;
    for (l = 0; l < KL_N; l++)
        if (sounds(c, l))
            for (k = 0; k < 64u; k++)
                if ((c->b.lane[l].when.rule && c->b.lane[l].when.rule->stands) ||   /* (an echo that is struck, and not with much of a swing) */
                    ((c->b.step + k) & 1u && (k_lane_read(&c->b.lane[l], l, read + k, &o), o.c != '.'))) return 1;
    return 0;
}
int tn_quiet(const sk_core *c, int p)
{
    const int one = c->alone, few = !(one ? one > KL_DUST : heard(c, KL_DUST) || heard(c, KL_VOICE) || heard(c, KL_METAL) || heard(c, KL_AIR)), why = one ? QT_SOLO : QT_FEW;
    int l;
    if (p <= P_BIG4) return one == 1 && only_small(c, p) ? QT_SOLO : 0;
    if (P_IS_LEVEL(p)) return one && one != p - P_LEVEL + 1 ? QT_SOLO : 0;   /* (a hand on the level of one that is off brings it back) */
    switch (p) {
    case P_LEAN: case P_OFTEN: case P_FULL:
        return one ? QT_SOLO : !c->p[P_ROAM] && p != P_FULL ? QT_FROM : p == P_OFTEN && !tn_lets(c, WM_PLACE) ? QT_STAY : 0;
    case P_LINGER:
        if (!c->p[P_WANDER] && !c->p[P_MINDS]) return QT_HOME;   /* fall through */
    case P_WANDER: case P_MINDS:
        if (one || few) return why;
        if (!c->still) return 0;
        for (l = 0; l < KL_N; l++) if (p != P_MINDS && c->stray[l].x > 0.05f) return 0;
        return p != P_WANDER && c->turn.x > 0.05f ? 0 : QT_STAY;
    case P_JOBS:
        return one || few ? why : tn_mode(c) != M_GEN && c->throng < 0.05f && !heard(c, KL_VOICE) && !heard(c, KL_METAL) ? QT_ALONE : 0;
    case P_REACT:
        return few || one > KL_AIR || (one && c->hand.name / TN_TAKES == TN_SWEATS) ? why : 0;
    case P_LID: case P_RING:             /* (the low is under it, but has nothing up there to ring) */
        return !few || (sounds(c, KL_LOW) && (p == P_LID || c->walls[2] < 50.0f)) || (tn_heard(c, 0)->room > -100 && c->walls[0] > 14.0f) ? 0 : why;
    case P_DEPTH:
        return few && !one ? QT_FEW : 0;
    case P_KEY:
        return notes(c) ? 0 : one ? QT_SOLO : QT_NOTE;
    case P_ECHO:
        return c->walls[0] < 1.0f ? QT_ROOM : 0;
    case P_SWING:
        return swings(c) ? 0 : QT_EVEN;
    default: return 0;
    }
}
static void wake(tn_sound *s, int f, int to)   /* the old way (HS_OLD, and layers recorded then): a hand on a dial of something that is off turns it on */
{
    uint32_t i;
    for (i = 0; i < TN_WAITS; i++) {
        const tn_wait *w = &TN_WAIT[i];
        if (voice_of(s) == w->voice && f == w->f && (w->less ? s->v[w->on] > w->at : s->v[w->on] < w->at))
            s->v[w->on] = w->to;
    }
    if (f >= F_ATTACK && f <= F_FADE && s->env.floor == 100) {
        if (!tn_env_is(s)) {             /* AS MADE: nothing in it yet, so room for the one that is turned to be heard in */
            s->env.hold = f == F_ATTACK ? 60 : 0;
            s->env.fade = f == F_FADE ? 20 : f == F_HOLD ? 10 : 300;
        }
        s->env.floor = 0;
    }
    if (f >= F_ATTACK && f <= F_FADE) {  /* a shape longer than its sound shapes nothing: the sound gets as long */
        const int j = ROLE[voice_of(s)][TO_LENGTH];
        const k_prop *q = tn_prop(s, j < 0 ? 0 : j);
        const int ms = (f == F_ATTACK ? 2 * to : s->env.attack) + (f == F_HOLD ? 2 * to : s->env.hold) + (f == F_FADE ? to : s->env.fade);
        if (j >= 0 && q->unit[0] == 'M' && s->v[j] < ms)
            s->v[j] = (int16_t)lim(ms, q->lo, q->hi);
    }
    if ((f == F_RATE || f == F_SHAPE || f == F_TO) && !s->lfo.depth)
        s->lfo.depth = 70;
}

static void flaps(sk_core *c, int n)     /* the board turns: so many cards in triplets, the last of them on a beat */
{
    if (!n || !tn_station(c) || c->stopped)
        return;
    c->flap_to = (c->b.step + 9u) & ~3u;
    c->flaps = (uint8_t)n;
    c->flap_was = 99.0f;
}

#include "strays.h"
#include "stays.h"

static void preset_in(const sk_core *c, tn_sound *s, int part, int a)   /* a preset's values, and nothing else */
{
    int i;
    if (part == SG_VOICE) {
        if (a >= 200 ? a - 200 < TN_BENDS : a >= 100 && a - 100 < c->owns) {
            const tn_voice *o = a >= 200 ? &TN_BEND[a - 200].o : &c->own[a - 100];
            cut_in(s, o->cut);
            for (i = 0; i < K_PROPS; i++)
                s->v[i] = o->v[i];
        } else if (a >= 0 && a < K_CUTS)
            cut_in(s, a);
    } else if (part == SG_ENV) {
        const tn_env *e = a >= 100 ? &c->own_env[lim(a - 100, 0, TN_OWN - 1)] : &TN_ENV[lim(a, 0, TN_ENVS - 1)].e;
        s->env.attack = e->attack; s->env.hold = e->hold; s->env.fade = e->fade; s->env.floor = e->floor;
    } else if (part == SG_LFO && a >= 100) {
        const tn_lfo *w = &c->own_lfo[lim(a - 100, 0, TN_OWN - 1)];
        s->lfo.rate = w->rate; s->lfo.depth = w->depth; s->lfo.shape = w->shape;
    } else if (part == SG_LFO) {
        const tn_lfo_preset *w = &TN_LFO[lim(a, 0, TN_LFOS - 1)];
        s->lfo.rate = w->rate; s->lfo.depth = w->depth; s->lfo.shape = w->shape;
    } else {
        s->phrase = (int16_t)lim(a, 0, K_PHRASES - 1);
        tn_steps_none(s);
        s->turn = s->loop = 0;
    }
}

#ifdef K_STEPS
static void draw(const sk_core *c, const tn_sound *s, k_line *d, int what, int a, int b)
{
    if (what == O_ROW && b == -2) {                              /* as the preset had it: most have nothing there */
        k_line was;
        tn_line_came(c, s, c->picked, &was);
        if (a == ROW_GLIDE) d->slide = was.slide;
        if (a == ROW_PITCH) { tn_copy(d->pitch, was.pitch, sizeof d->pitch); d->pitch_n = was.pitch_n; }
        if (a == ROW_HIT) { tn_copy(d->hit, was.hit, sizeof d->hit); d->hit_n = was.hit_n; }
        return;
    }
    if (what == O_ROW) {
        if (b < 0 && a == ROW_GLIDE) d->slide = 0;
        if (b < 0 && a != ROW_GLIDE) sk_zero(a == ROW_PITCH ? d->pitch : d->hit, sizeof d->hit);
        if (a == ROW_PITCH) d->pitch_n = (uint8_t)lim(b, 0, 32);
        if (a == ROW_HIT) d->hit_n = (uint8_t)lim(b, 0, 32);
        return;
    }
    if (a < 0 || a > 31) return;
    if (what == O_PITCH) d->pitch[a] = (int8_t)lim(b, -24, 24);
    else if (what == O_HIT) d->hit[a] = (int8_t)lim(b, 0, 100);
    else d->slide = (d->slide & ~(1u << a)) | (uint32_t)(b != 0) << a;
}
#define IS_DRAWN(what) ((what) >= O_PITCH && (what) <= O_ROW)
#else
#define IS_DRAWN(what) 0
#endif

#ifdef K_STEPS
static void th_do(sk_core *c, tn_sound *s, int part);   /* (throw.h) */
#endif
static void do_it(sk_core *c, tn_sound *s, sk_cmd what, int a, int b)   /* s: the sound in hand */
{
    int i, lo, hi, same = 0;
    if (what == O_FIELD && a >= 0 && a < F_N && !hd_writes(c)) {   /* a dial put where it is: nobody did a thing */
        tn_ends_of(c, c->picked, s, a, &lo, &hi);
        same = lim(b, lo, hi) == tn_field(s, a);
    }
    if (what == O_DIAL && a >= 0 && a < P_ALL)
        same = lim(b, SK_PAR[a].lo, SK_PAR[a].hi) == tn_dial(c, a);
    if (same) {
        c->quiet = 0;
        return;
    }
    if ((what == O_FIELD || (what >= O_CUT && what <= O_NOTE) || what == O_THROW || IS_DRAWN(what)) && !(what == O_NOTE && c->mute >> c->picked & 1))   /* (a note is no wish to have it back: it stays off) */
        wake_up(c, c->picked), bring(c, c->picked);   /* a hand on a sound that waits, or is off: it would hear nothing of what it does */
    if (what == O_DIAL && P_IS_LEVEL(a))
        wake_up(c, a - P_LEVEL);
    if ((what >= O_FIELD && what <= O_STEP) || what == O_THROW || IS_DRAWN(what))
        in_front(c, c->picked);
    if (what == O_DIAL && P_IS_LEVEL(a))
        in_front(c, a - P_LEVEL);
    switch (what) {
    case O_EVENT:
        if (a >= 0 && a < EV_N && a != EV_QUIET)
            enter(c, a);
        break;
    case O_DIAL:
        if (a < 0 || a >= P_ALL)
            break;
        if (!about_small(c, a, b))
            enter(c, EV_TURN);
        if (a == P_SPACE && b != c->p[a])   /* it is about the one in front: there has to be one */
            in_front(c, c->lead ? c->lead - 1 : c->picked);
        put_dial(c, a, b);
        if (a == P_FULL)
            c->count = 1;
        break;
    case O_TAKE:
        if (a < 0 || a >= TN_SCENES * TN_TAKES)
            break;
        hd_let_go(c);
        if (c->land < 0)
            remember(c), note_before(c); /* (several on the way: back to where it was before the first) */
        c->land = (int16_t)(a + (b ? 64 : 0));
        c->by_itself = 0;
        if (c->stopped || tn_mode(c) == M_NOO)
            land(c, c->land);
        break;
    case O_PICK:
        c->picked = (uint8_t)lim(a, 0, KL_N - 1);
        if (c->alone) {
            c->alone = (uint8_t)(c->picked + 1);
            in_front(c, c->picked);
        }
        break;
    case O_FIELD:
        if (a < 0 || a >= F_N)
            break;
        enter(c, EV_TURN);
        tn_ends_of(c, c->picked, s, a, &lo, &hi);
        b = lim(b, lo, hi);
        if (hd_writes(c) && a != F_STUCK && (!hd_choice(s, a) || hd_find(c, c->hands.s.cur, c->picked, a) >= 0)) {   /* (a choice stays where it is put, unless this loop has it already) */
            hd_stamp(c, c->picked, a, (float)b);
            break;
        }
        if (b == tn_field(s, a))
            break;
        if (hd_choice(s, a))
            hd_note(&c->hands, c->picked, a, voice_of(s), (float)tn_field(s, a), (float)b);
        if (c->hands.old) wake(s, a, b);
        if (a == F_TO) {
            i = to_prop(voice_of(s), b);
            b = i < 0 ? TO_LEVEL : to_of(voice_of(s), i);
        }
        if (a == F_NAME) {               /* another name on the board: as it is spelled */
            b += k_phrase_first(KL_N);
            tn_steps_none(s);
            s->turn = s->loop = 0;
        }
        if (a >= F_NEAR && a <= F_STUCK)
            flaps(c, a == F_NAME ? 9 : 0);
        i = tn_field(s, a);
        *field(s, a) = (int16_t)b;
        if (!c->hands.old)
            past_ends(c, c->picked, s, a, i);
        if (a >= F_RATE && a <= F_TO)
            flood_in(c, c->picked, 2.0f);
        break;
    case O_CUT:
        enter(c, EV_TURN);
        preset_in(c, s, SG_VOICE, a);
#ifdef TN_ROOMY
        if (!hd_writes(c))
            c->d[c->picked].down = 0;    /* picked by hand: as it is written */
#endif
        c->snap |= (uint8_t)(1u << c->picked);
        break;
    case O_ENV: enter(c, EV_TURN); preset_in(c, s, SG_ENV, a); break;
    case O_LFO:
        enter(c, EV_TURN);
        preset_in(c, s, SG_LFO, a);
        flood_in(c, c->picked, 2.0f);
        break;
    case O_PHRASE: enter(c, EV_TURN); preset_in(c, s, SG_PHRASE, a); break;
    case O_STEP:
        if (a < 0 || a > 31)
            break;
        enter(c, EV_TURN);
        {
            const k_phrase *q = &K_PHRASE[s->phrase];
            int len = k_length(q), written = a < len && k_is_hit(q->grid[a]);
            uint32_t bit = 1u << a;
            if (written)
                s->off ^= bit;
            else
                s->add ^= bit;
        }
        break;
#ifdef K_STEPS
    case O_PITCH: case O_HIT: case O_GLIDE: case O_ROW:
        enter(c, EV_TURN);
        draw(c, s, &s->line, what, a, b);
        break;
#endif
    case O_NOTE:
        c->b.lane[c->picked].poke = 1.0f;
        c->b.lane[c->picked].poke_note = (float)a;
        break;
    case O_MUTE:
        a = lim(a, 0, KL_N - 1);
        c->woke &= (uint8_t)~(1u << a);
        if (!c->alone) {
            if (c->mute >> a & 1 || !tn_plays(c, a) || tn_ebbs(c, a)) {   /* it was off, or it waits: here it is */
                c->mute &= (uint8_t)~(1u << a);
                led_in(c, a);
                bring(c, a);
            } else
                c->mute |= (uint8_t)(1u << a);
        }
        c->alone = 0;
        flaps(c, 9);
        break;
    case O_ALONE:
        a = lim(a, 0, KL_N - 1) + 1;
        if (!c->alone) c->goes_on = 0;      /* (a solo holds, until it is told otherwise) */
        c->alone = (uint8_t)(b == 2 || (!b && c->alone == a) ? 0 : a);
        if (b != 2) in_front(c, a - 1);
        break;
    case O_LIVE: c->goes_on = (uint8_t)(a == 2 ? !c->goes_on : a != 0); break;
    case O_OUT:
        if (!c->alone && (b == 1 || b == 2)) {
            put_out(c, lim(a, 0, KL_N - 1), b == 2);
            flaps(c, 9);
        }
        break;
    case O_TRIM:                         /* (the FM-1 has no such dial) */
#ifdef TN_ROOMY
        c->trim[lim(a, 0, KL_N - 1)] = (int8_t)lim(b, TN_TRIM_LO, TN_TRIM_HI);
#endif
        break;
    case O_ALL:
        for (lo = i = 0; i < KL_N; i++)
            lo |= c->d[i].rests;
        for (i = 0; i < KL_N; i++)
            if (c->d[i].rests || (i && !lo && !c->mute && !c->alone))
                bring(c, i);
        c->mute = c->woke = c->alone = 0;
        break;
    case O_HOLD:
        if (a < 0 || a >= TN_HOLDS)
            break;
        hd_key(c, a, b);
        enter(c, c->hands.by_hand ? EV_HOLD : EV_FREE);
        break;
    case O_UNDO: {
        tn_take t;
        c->mute ^= c->woke;              /* (and again: put back) */
        if (!c->had)
            break;
        tn_copy(&t, &c->hand, sizeof t);
        tn_copy(&c->hand, &c->before, sizeof t);
        tn_copy(&c->before, &t, sizeof t);
        i = c->loops_of; c->loops_of = c->loops_were; c->loops_were = (uint8_t)i;
        for (i = 0; i < 4; i++) {        /* another scene's dials say another thing: they go back with it. What had drifted goes with what it had drifted from */
            const float x = c->sway[i];
            if (t.name == c->hand.name && c->p[i] != c->p_before[i])
                continue;
            lo = c->p[i];
            c->p[i] = c->p_before[i];
            c->p_before[i] = (int16_t)lo;
            c->sway[i] = c->sway_before[i];
            c->sway_before[i] = x;
        }
        c->land = -1;
        c->bpm_to = (float)c->hand.bpm;
        c->snap = 63u;
        for (i = 0; i < KL_N; i++)
            c->hands.bent[i] = 0;
        hd_stepped(c);
        for (i = 0; i < KL_N; i++) {     /* and what was on top of it then */
            tn_drift d, *q = &c->d[i];
            tn_copy(&d, q, sizeof d);
            tn_copy(q, &c->d_before[i], sizeof d);
            tn_copy(&c->d_before[i], &d, sizeof d);
            q->wants = q->dial = 0;
            q->in = (float)q->on;
        }
        hold_on(c);
        anew(c);
        elsewhere(c);
        break;
    }
    case O_STOP:
        if (c->stopped && !b) {          /* it starts at the top of a bar */
            c->b.step = (c->b.step + 15u) & ~15u;
            c->b.due = 0.0f;
            for (i = 0; i < KL_N; i++)
                k_when_reset(&c->b.lane[i].when);
        }
        c->stopped = (uint8_t)(b != 0);
        break;
    case O_MIDDLE:
        if (a < 0 || a > 3)
            break;
        enter(c, EV_TURN);
        c->p[a] = c->hand.big[a];
        c->sway[a] = 0.0f;
        break;
    case O_CALM: hd_let_go(c); remember(c); turn_home(c); calm(c, 1); anew(c); break;
    case O_NOW: hd_let_go(c); again(c, 0); c->soon = 1; break;
    case O_STAY: hold_still(c, a == 2 ? !c->still : a != 0); break;
    case O_BACK: hd_let_go(c); if (a) back(c, a < 0 ? -1 : 1); break;
    case O_AGAIN: hd_let_go(c); again(c, a == 2 ? !c->again : a != 0); break;
    case O_HAND: hd_knob(c, a >> 6, a & 63, b); break;
    case O_LOOP: hd_ask(c, a, b); break;
    case O_LOOP_SET: hd_set_to(c, a, b); break;
    case O_LOOP_EDIT:
        hd_mark(c, 1, 0);
        hd_edit(c, a >> 3, a & 7, b);
        break;
    case O_THROW:
        enter(c, EV_TURN);
#ifdef K_STEPS
        if (a >= SG_ENV && a <= SG_PHRASE) {
            th_do(c, s, a);
            if (a == SG_LFO) flood_in(c, c->picked, 2.0f);
            break;
        }
#endif
        i = kin_of(c, s->cut);
        cut_in(s, i < 0 ? s->cut : i);
        for (i = 0; i < 3; i++) {
            int r = ROLE[voice_of(s)][i];
            if (r >= 0)
                s->v[r] = (int16_t)by_oct(tn_prop(s, r), (float)s->v[r], 1.6f * (p_rndf(&c->dice) - 0.5f));
        }
        c->snap |= (uint8_t)(1u << c->picked);
        break;
    case O_N: break;
    }
}
#ifdef K_STEPS
#include "throw.h"
#define IS_THROW(what, a) ((what) == O_THROW && (a) >= SG_ENV && (a) <= SG_PHRASE)   /* of another part than its voice */
#else
#define IS_THROW(what, a) 0
#endif
/* a hand on a sound: it is done to a copy of what is heard, and only what that changed is written: into the take, into the sound that has the take's place
 * just now, and into the one a loop's preset is in (hd_bend). The rest goes on as it did. A preset while REC is lit goes into the loop */
void tn_do(sk_core *c, sk_cmd what, int a, int b)
{
    const int l = c->picked, part = IS_THROW(what, a) ? a : what == O_CUT || what == O_THROW ? SG_VOICE : what == O_ENV ? SG_ENV : what == O_LFO ? SG_LFO : what == O_PHRASE ? SG_PHRASE : -1;
    tn_sound was, now;
#ifdef TN_ROOMY
    hd_odd(c, what, a);
#endif
    if (part >= 0 || what == O_FIELD || what == O_STEP || IS_DRAWN(what)) {
        if (part >= 0)
            enter(c, EV_TURN);
#ifdef K_STEPS
        if (IS_THROW(what, a))
            th_begin(c, l, part);
#endif
        if (part >= 0)
            hd_adopt(c, l);
        if (part >= 0 && what != O_THROW)
            hd_note(&c->hands, l, F_N + part, 0, 0.0f, (float)a);   /* (CATCH HANDS knows of it) */
        leant(c, l, &was);
        tn_copy(&now, &was, sizeof now);
#ifdef K_STEPS
        if (IS_THROW(what, a) && !hd_writes(c)) {   /* (only what it moved is a hand's: START, THIN and the rest go on as they did) */
            hd_taken(c, l, -1, th_fields(part));
            do_it(c, &now, what, a, b);
            hd_bend(c, l, &was, &now, -1);
        } else
#endif
        {
        if (part >= 0) hd_taken(c, l, part, 0);
        if (part >= 0 && hd_writes(c)) {
            hd_mark(c, 1, 0);
            do_it(c, &now, what, a, b);
            hd_press(c, l, part, &now);
        } else {
            do_it(c, &now, what, a, b);
            if (what == O_FIELD && a >= 0 && a < F_N && !hd_writes(c)) hd_taken(c, l, -1, 1u << a);
            hd_bend(c, l, &was, &now, part);
        }
        }
    } else {
        if (what == O_DIAL && a >= 0 && a < 4) hd_taken(c, HD_BIG, -1, 1u << a);
        do_it(c, &c->hand.s[l], what, a, b);
    }
    hd_wear(c);
}

/* --------------------------------------------------------- what is heard --- */
static float wave(int shape, float at, uint32_t lap, int l)   /* -1 .. 1; at: where in its lap, 0..1 */
{
    float a, b;
    switch (shape) {
    case SH_FALLS: return 1.0f - 2.0f * at;
    case SH_RISES: return 2.0f * at - 1.0f;
    case SH_STEPS: return 2.0f * k_hash(lap, (uint32_t)l, 71u) - 1.0f;
    case SH_SQUARE: return at < 0.5f ? 1.0f : -1.0f;
    case SH_WANDERS:
        a = 2.0f * k_hash(lap, (uint32_t)l, 71u) - 1.0f;
        b = 2.0f * k_hash(lap + 1u, (uint32_t)l, 71u) - 1.0f;
        return a + (b - a) * at * at * (3.0f - 2.0f * at);
    case SH_FLOODS: return 2.0f * p_clamp((0.38f - 0.5f * p_sin((uint32_t)(at * 4294900000.0f) + 0x40000000u)) * 1.25f, 0.0f, 1.0f) - 1.0f;   /* SINE WALL's: gone a fifth of the time, all there another fifth */
    default: return p_sin((uint32_t)(at * 4294900000.0f));
    }
}

/* where the LFO is now. A dial that is read only as a hit begins (the kick's TOP, DROP and HOLD) never hears what it does in between, and a
 * lap no longer than the way from hit to hit finds every one of them in the same place: a kick on each beat stood still under every RATE up
 * to half a bar. So there it is where it will be for the next hit; and where a lap has fewer than three hits in it, it counts hits, not 16ths */
#ifdef K_AHEAD
#define TN_READ(b) ((b)->step + (b)->ahead)   /* (in a caught loop: where it was then) */
#else
#define TN_READ(b) ((b)->step)
#endif
static float lfo_now(sk_core *c, const tn_sound *s, int l)   /* as deep as its DEPTH */
{
    static const float LAP[TN_RATES] = { 2.2f, 2.6f, 3.1f, 3.6f, 4.3f, 5.2f, 6.4f, 8.3f, 11.4f, 15.7f, 26.3f, 34.6f, 40.7f, 56.4f };   /* hits; (none a whole number: no hit is twice in one place) */
    const tn_lfo *w = &s->lfo;
    uint32_t n = TN_RATE[w->rate], step = c->b.step, hits = c->b.lane[l].hits, lap;
    float len = P_SR * 15.0f / c->b.bpm, deep = 0.01f * (float)w->depth, at;
    int i, many = 0;
    if (tidal(w) && prop_of(voice_of(s), w->to) < 0) {   /* a sound that comes and goes: from its own start: how far off that is says where it is */
        uint32_t on = step - c->flood[l];
        on = on >> 31 ? 0u : on;
        c->lfo_at[l] = c->due_at[l] = at = (float)(on % n) / (float)n;
        c->lfo_lap[l] = c->due_lap[l] = on / n;
        c->lfo_hits[l] = hits;
        return c->lfo[l] = c->due_lfo[l] = deep * wave(w->shape, at, on / n, l);
    }
    if (!tn_by_hits(s)) {
        step = step ? step - 1u : 0u;
        if (w->shape == SH_FLOODS)       /* (without a step where a swung 16th is short or long. The other shapes have always had one: what was made with them stays as it is) */
            len *= step & 1u ? 1.0f - c->b.swing : 1.0f + c->b.swing;
        step += TN_READ(&c->b) - c->b.step;
        at = c->stopped ? 0.0f : ((float)(step % n) + p_clamp(1.0f - c->b.due / len, 0.0f, 1.0f)) / (float)n;
        c->lfo_at[l] = c->due_at[l] = at;
        c->lfo_lap[l] = c->due_lap[l] = step / n;
        c->lfo_hits[l] = hits;
        return c->lfo[l] = c->due_lfo[l] = deep * wave(w->shape, at, step / n, l);
    }
    if (c->lfo_hits[l] != hits) {        /* struck: what was due is what it got */
        c->lfo_hits[l] = hits;
        c->lfo[l] = c->due_lfo[l];
        c->lfo_at[l] = c->due_at[l];
        c->lfo_lap[l] = c->due_lap[l];
    }
    for (i = 0; i < 16; i++)
        many += c->struck[l] >> i & 1;
    if (!c->stopped && n * (uint32_t)many >= 48u) {
        at = (float)(step % n) / (float)n;
        lap = step / n;
    } else {
        at = (float)(hits & 0xFFFFu) / LAP[w->rate];
        lap = (uint32_t)at;
        at -= (float)lap;
        if (w->shape == SH_STEPS)
            lap = hits;
    }
    c->due_at[l] = at;
    c->due_lap[l] = lap;
    return c->due_lfo[l] = deep * wave(w->shape, at, lap, l);
}

#include "hands.h"

static float level_of(float v) { v *= 1.0f / 70.0f; return v * v; }
static float lid_of(float v) { return 130.0f * p_exp2(0.066f * v); }   /* 130 Hz .. 12.6 kHz */

/* how much of the DELAYS each takes: the low keeps to the bar, nearly */
static const float LATER[KL_N] = { 0.0f, 0.35f, 0.7f, 1.0f, 0.85f, 1.0f };
static const float TOP[KL_N] = { 9000.0f, 2400.0f, 9000.0f, 4200.0f, 5000.0f, 2600.0f };   /* where each has its brightest, and the way down the line begins to take it, Hz */
static int letters(const tn_sound *s)    /* STUCK: on how many. (Never as many as it has: that would be nothing new) */
{
    static const uint8_t L[7] = { 0, 7, 5, 4, 3, 2, 1 };
    int n = L[lim(s->stuck, 0, 6)];
    return n == k_length(&K_PHRASE[s->phrase]) ? n + 1 : n;
}

static float further(const sk_core *c, int a);

/* it says its name once and then leaves the hall to the rest, in whole bars from the one it came in on: every four, every eight with little of
 * TANNOY, every two with all of it or with a hand on it; and never for more than half the time. lf1m, 2026-12-29: "its possible to get to a spot
 * where the voice sounds like its trying top fill in as a 1/16th high-hat and its a lil much". (It went round without a stop, and the echo, three
 * 16ths off, filled in between its letters, which are two: so the echo has only the last thing it says.) */
static void announce(sk_core *c, int l, const tn_sound *s, float in)
{
    k_lane *n = &c->b.lane[l];
    const k_phrase *p = &K_PHRASE[s->phrase];
    const uint32_t step = c->b.step, loop = (uint32_t)(s->loop ? s->loop : l == KL_LOW && k_is_name(p) ? 16 : k_length(p)) << k_spells(p, l);
    const int hand = c->alone == l + 1 || (c->lead == l + 1 && c->hush > 0.0f);
    uint32_t every = hand ? 32u : !tn_station(c) ? 64u : c->dial[3] < 25.0f ? 128u : c->dial[3] < 85.0f ? 64u : 32u;
    if (!speaks(s)) {
        n->every = 0;
        return;
    }
    while (every < 2u * loop)
        every *= 2u;
    if (!n->every || in < 0.25f)         /* it comes in: on the next bar once it can be heard, and not a word before */
        n->since = (step | 15u) + 1u, n->every = every, n->says_for = loop;
    else if ((int32_t)(step - n->since) >= 0 && (step - n->since) % n->every >= n->says_for)   /* (never in the middle of a word) */
        n->every = every, n->says_for = loop;
}

/* A low RUMBLE that a hand has thinned keeps its weight. Three things take it away, each a little, and together all of it: FROM (towards 0 there is
 * only its noise, 20 dB under the drowned floor), a short LENGTH, and an envelope: after each hit it stands aside for BACK, and that is just when a
 * PLUCK or a TAIL ONLY is open. lf1m, 2026-12-31: "low kinda vanished and i couldnt get it back", "flipping through the presets and its like hey low
 * where'd you go". So what is left of its power is worked out, and most of what is gone is given back, 15 dB at most for the envelope and LENGTH, whose
 * front is as high as ever, and as much again for FROM, which takes the front too (less with GRIT, which lifts the noise). Every preset as it is written
 * (LENGTH 100 or more, no envelope, FROM 60 and up or the cut's own) is exactly 1: DROWNED is not to change */
static float much_from(float from)       /* its power by FROM, measured, against FROM 100: how many times it doubles */
{
    static const float AT[6] = { 0.0f, 10.0f, 30.0f, 50.0f, 75.0f, 100.0f }, IS[6] = { -6.51f, -4.80f, -2.18f, -1.09f, -0.40f, 0.0f };
    int i = 1;
    while (i < 5 && from > AT[i]) i++;
    return IS[i - 1] + (IS[i] - IS[i - 1]) * p_clamp((from - AT[i - 1]) / (AT[i] - AT[i - 1]), 0.0f, 1.0f);
}
static uint32_t weighed(const sk_core *c, const tn_sound *s)   /* never 0, which is: not yet */
{
    const int32_t of[11] = { s->v[KU_GRIT], s->cut, s->phrase, s->v[KU_FROM], s->v[KU_BACK], s->v[KU_DUCK], s->v[KU_LENGTH], s->env.attack, s->env.hold, s->env.fade, s->env.floor };
    uint32_t h = (uint32_t)c->b.bpm;
    int i;
    for (i = 0; i < 11; i++) h = (h ^ (uint32_t)of[i]) * 16777619u;
    return h | 1u;
}
static float weight(sk_core *c, int l, const tn_sound *s)
{
    const k_cut *k = &K_CUT[s->cut];
    const float own = (float)k->v[KU_FROM] < 60.0f ? (float)k->v[KU_FROM] : 60.0f, from = (float)s->v[KU_FROM];
    const float gate = 0.01f * (float)s->v[KU_LENGTH];
    float is = 0.0f, was = 0.0f, env = 0.0f, hold = 0.0f, down = 1.0f, open = 1.0f, left, slot, ms, back, fade, shut, y;
    const char *q = K_PHRASE[s->phrase].grid;
    int i, hits = 0, held = 0, up = 0;
    uint32_t key;
    if (l != KL_LOW || k->voice != KV_RUMBLE || (from >= own && gate >= 1.0f && s->env.floor >= 100))
        return 1.0f;
    key = weighed(c, s);
    if (c->weight_of == key)
        return c->weight_is;
    c->weight_of = key;
    for (i = 0; i < 32 && q[i]; i++) {   /* how long its hits are, in 16ths */
        hits += k_is_hit(q[i]);
        held += k_is_hit(q[i]) || q[i] == '-';
    }
    slot = 15000.0f / c->b.bpm * (hits ? (float)held / (float)hits : 1.0f);
    ms = slot * (1.0f / 24.0f);
    back = 1.0f - p_exp2(-1.4427f * ms * 2.0f / (float)(s->v[KU_BACK] > 1 ? s->v[KU_BACK] : 1));
    fade = ms / (0.145f * (float)s->env.fade + ms);
    shut = p_exp2(-1.4427f * ms * (1.0f / 15.0f));   /* (its own gate closes in some 15 ms) */
    for (i = 0; i < 10 * 24; i++) {      /* ten hits, from the front of one to the next: an attack longer than that goes on from where it is. The last one counts */
        const int at = i % 24;
        if (!at) { down = 1.0f; open = 1.0f; up = 1; hold = (float)s->env.hold; if (s->env.attack < 1) env = 1.0f; }
        if (up && env < 1.0f) env = p_clamp(env + ms / ((float)s->env.attack + ms), 0.0f, 1.0f);
        else if (hold > 0.0f) { hold -= ms; up = 0; }
        else { up = 0; env += fade * (0.01f * (float)s->env.floor - env); }
        if (((float)at + 0.5f) * ms > gate * slot) open *= shut;
        y = 1.0f - 0.01f * (float)s->v[KU_DUCK] * down;
        down -= back * down;
        if (i >= 9 * 24) {
            was += y * y;
            is += y * y * env * env * open * open;
        }
    }
    left = from < own ? p_exp2((much_from(from) - much_from(own)) * p_clamp(1.0f - 0.0073f * (float)(s->v[KU_GRIT] - 14), 0.3f, 1.0f)) : 1.0f;
    return c->weight_is = 1.0f / p_sqrt((0.03f + 0.97f * p_clamp(is / was, 0.0f, 1.0f)) * (0.03f + 0.97f * left));
}

/* SMEAR's hats as a hand, a loop or a lean has them now: what to turn them down by to be no louder than anything here is written with that cut (the
 * kit's, a bend of it, this take's own): those play as they are, to the bit. The big dials and the LFO are not in it */
static float no_louder(sk_core *c, int l, const k_cut *k, const k_cut *kin, float w)
{
    float x[K_PROPS], is, was;
    int i, r;
    const int cut = (int)(k - K_CUT), who = 1 + c->hand.name * K_CUTS + cut;
    if (c->dust_of != who) {             /* (looked up once: the kit's cuts are found by name) */
        tn_sound own;
        c->dust_of = who;
        for (i = 0; i < K_PROPS; i++) x[i] = (float)k->v[i];
        c->dust_was = kv_hiss_much(x);
        for (r = 0; r <= TN_BENDS; r++) {
            const int16_t *v = own.v;
            if (r < TN_BENDS) {
                if (TN_BEND[r].o.cut != cut || r == TN_FLOOR) continue;   /* (that one is louder than WET CLOTH is let be elsewhere; where it is written, one_in has it) */
                v = TN_BEND[r].o.v;
            } else {
                one_in(&own, c->hand.name, l);
                if (own.cut != cut) continue;
            }
            for (i = 0; i < K_PROPS; i++) x[i] = (float)v[i];
            is = kv_hiss_much(x);
            c->dust_was = is > c->dust_was ? is : c->dust_was;
        }
    }
    was = c->dust_was;
    if (w > 0.0f && kin != k) {
        for (i = 0; i < K_PROPS; i++) x[i] = between(tn_prop_of(k->voice, i), (float)k->v[i], (float)kin->v[i], w);
        is = kv_hiss_much(x);
        was = is > was ? is : was;
    }
    is = kv_hiss_much(c->shown[l]);
    return is > was ? p_sqrt(was / is) : 1.0f;
}

/* A small loop of its own (nudges.h) that makes a sound longer, or its noise narrower, changes what it is and not how loud: over a preset of 60 ms it
 * went to 200, and DUST came up 10 to 14 dB for a bar with no hand on anything (tests/odd.c). By energy: 3 dB for twice as long, some 5 for twice as narrow */
static float by_itself(const sk_core *c, int l, const tn_sound *is)
{
    const tn_sound *was = tn_heard(c, l);
    const int v = voice_of(is), f = ROLE[v][TO_LENGTH];
    float g = 1.0f, x;
    if (tn_small(c, l) != HD_LOOPS + 1 || was->cut != is->cut)
        return 1.0f;
    if (f >= 0 && was->v[f] > 0 && is->v[f] > was->v[f])
        g = p_sqrt((float)was->v[f] / (float)is->v[f]);
    if (v == KV_GRAIN && is->v[KG_NARROW] > was->v[KG_NARROW]) {
        x = (float)(was->v[KG_NARROW] < 1 ? 1 : was->v[KG_NARROW]) / (float)is->v[KG_NARROW];
        g *= p_sqrt(x) * p_sqrt(p_sqrt(x));
    }
    return g;
}

/* hit WITH something harder, a pipe's blow (3 ms of noise) opens and gets louder at once, and the two multiply: with BURY at DUG UP, a loop on it, LOCKER
 * spat clicks over the whole mix, eight times over what it is written to (lf1m, 2026-12-30: "glitch overload crunchy not just oh this sound is crunchy").
 * Its top stays what the take itself has there (its own sway and LFO and lean in it): it opens no further and is struck no harder.
 * Under that it is all there: held back as a whole, the pipe lost its body and the room was left standing ("washed out", "soggy", the same evening).
 * A softer pipe than LOCKER may open some 4 dB more, up to where LOCKER is as written, or digging BOILER's up did next to nothing.
 * As written: nothing, to the bit */
static void spat(const sk_core *c, int l, const tn_sound *home, float w, float oct, float hand, int rises, kv_metal *t)
{
    const k_cut *k = &K_CUT[home->cut], *kin = c->d[l].kin >= 0 ? &K_CUT[c->d[l].kin] : k;
    const k_prop *q = tn_prop_of(KV_METAL, KT_WITH);
    const float as = (float)k->v[KT_WITH], now = by_oct(q, c->shown[l][KT_WITH], oct);
    float made = as, was, less, more;
    int r;
    for (r = 0; r < TN_BENDS; r++)       /* (a bend of the kit's is written too) */
        if (TN_BEND[r].o.cut == home->cut && TN_BEND[r].o.v[KT_WITH] == home->v[KT_WITH])
            made = (float)home->v[KT_WITH];
    was = by_oct(q, w > 0.0f ? between(q, made, (float)kin->v[KT_WITH], w) : made, oct + 1.5f * further(c, A_SINK) + 0.4f * further(c, A_FAR));
    was = was > as ? was : as;
    if (now <= 1.001f * was)             /* (what further() cannot tell from nothing) */
        { t->hush = t->dull = 0.0f; return; }
    less = rises ? hand - 90.0f * as * (1.0f / was - 1.0f / now) : hand;
    t->hush = 1.0f - less * kv_metal_over(less) / (hand * kv_metal_over(hand) + 1e-9f);
    more = p_clamp(4.6f / (0.008f * less * kv_metal_over(less) * kv_metal_thud(was) + 1e-9f), 1.0f, 1.6f) * kv_metal_thud(was) / kv_metal_thud(now);
    t->dull = more < 1.0f ? 1.0f - more : 0.0f;
}

static void hear(sk_core *c)             /* every TN_CTL samples: the layers, one on the other, into the band */
{
    static const float UP[KL_N] = { 0.95f, 1.0f, 1.45f, 1.9f, 3.0f, 0.85f };
    static const float DUCK[KL_N][2] = { { 0.0f, 0.0f }, { 0.35f, 0.4f }, { 0.5f, 0.45f }, { 0.25f, 0.6f }, { 0.3f, 0.6f }, { 0.6f, 0.38f } };   /* how the kick pushes each down: by itself, and with a dial */
    k_band *b = &c->b;
    float aim[A_N], crowd, melt, sink, far, heavy, push;
    float *h = c->hold, past, room, lid, plain, sea, fall;
    int l, i, busy, mine = c->picked;
    const float much = reacts(c);
    const int react = much > 0.0f ? (int)TN_REACT[c->hand.name / TN_TAKES].what : -1;
    float v0, minds;
    for (l = 0; l < A_N; l++)            /* the four dials: each pulls its own way at what all six have */
        for (i = 0, aim[l] = 0.0f; i < 4; i++) {
            float x = 0.0002f * (c->dial[i] - 50.0f);
            aim[l] += (x < 0.0f ? -x : x) * (float)TN_BIG[c->hand.name / TN_TAKES][i].to[x > 0.0f][l];
        }
    crowd = p_clamp(aim[A_CROWD] + crowds(c), -1.1f, 1.1f);
    melt = p_clamp(aim[A_MELT], -1.1f, 1.1f);
    sink = p_clamp(aim[A_SINK], -1.1f, 1.2f);
    far = p_clamp(aim[A_FAR], -1.1f, 1.1f);
    push = aim[A_PUSH] > 0.0f ? aim[A_PUSH] * (0.4f + 0.6f * p_clamp(0.9f * aim[A_PUSH], 0.0f, 1.0f)) : aim[A_PUSH];   /* (METAL's: most of it comes late, or HEAT alone turns it to brass) */
    heavy = p_clamp(aim[A_HEAVY] + (sink > 0.0f ? 0.5f * sink : 0.0f), -1.2f, 1.5f);   /* (what goes under gets heavier, not only duller) */
    for (l = 0; l < KL_N; l++) if (let_go(&b->lane[l])) c->let[l] = b->step;
    if (c->lfo_step != b->step) {
        c->lfo_step = b->step;
        for (l = 0; l < KL_N; l++) {
            c->struck[l] = (uint16_t)(c->struck[l] << 1 | (b->lane[l].hits != c->was_hits[l]));
            c->was_hits[l] = b->lane[l].hits;
        }
        if (c->struck[0] & 1u && b->lane[0].level > 0.05f)
            c->kicked = b->step;
        if (c->struck[KL_VOICE] & 1u && b->lane[KL_VOICE].level > 0.02f)
            c->spoke = b->step;
        if (react != RE_SHAKES || c->mute >> KL_METAL & 1)
            c->shiver = 0.0f;
        else if (b->step - c->kicked < 9u)
            c->shiver += 0.016f * (0.0001f * (much * much) - c->shiver);
        else
            c->shiver *= 0.96f;
    }
    b->about = react == RE_GAPS || react == RE_WAITS ? about_hit : 0;
    v0 = b->step - c->spoke < 7u && b->step >= c->spoke ? 1.0f : 0.0f;
    c->talk += (v0 > c->talk ? 0.02f : 0.0014f) * (v0 - c->talk);
    minds = react == RE_YIELDS ? 0.01f * much * (2.0f * c->talk - 1.0f) : 0.0f;   /* over 0: the dust holds back; under: it has the place to itself */
    busy = busy_one(c);
    jobs_look(c);
    b->space.part_to = parts(c);
    for (l = 0; l < KL_N; l++) {
        tn_drift *d = &c->d[l];
        tn_sound own, at;
        const tn_sound *home = tn_heard(c, l), *s = home;
        uint8_t held = d->held;          /* the dials that do not lean: a hand has put them there, or a loop has them */
        const k_cut *k = &K_CUT[s->cut], *kin = d->kin >= 0 ? &K_CUT[d->kin] : k;
        k_lane *n = &b->lane[l];
        const int8_t *role = ROLE[k->voice];
        float oct[3], st = 0.0f, lev, w = TN_LED(c) >> l & 1 ? 0.0f : d->lean, lfo, db, v, more, less;
        int fresh, to, by_hits, anew;
        if (w > 0.0f && hd_has(c, l)) {   /* a loop on top of one that leans: it moves the dial from where that has it */
            leant(c, l, &at);
            s = hd_sound(c, l, &at, &own);
            for (i = 0; i < K_PROPS; i++)
                held |= (uint8_t)((s->v[i] != at.v[i]) << i);
        } else
            home = s = hd_sound(c, l, home, &own);
        fresh = c->snap >> l & 1;
        to = moves(k->voice, s->lfo.to);
        by_hits = s->lfo.depth && tn_by_hits(s) ? prop_of(k->voice, to) : -1;
        anew = fresh;                /* (another sound in hand, or another dial of it: what was due to the last one is not this one's) */
        if (l == mine) {
            i = 1 + l * (K_PROPS + 1) + by_hits + 1;
            anew |= i != c->live_of;
            c->live_of = (uint8_t)i;
        }
        if (n->next != s->cut || n->next_phrase != s->phrase)
            k_band_put(b, l, s->cut, s->phrase);
        lfo = lfo_now(c, s, l);
        sea = 1.0f;
        if (floods(c, l)) {              /* how far in it is: a dial about it, and HOW MANY, bring it in before its time, or keep it out. Alone, it is all there */
            const tn_flood *f = d->has ? 0 : flood_of(c->hand.name, l);
            sea = 0.5f + 0.5f * lfo + (l >= KL_DUST ? 1.4f * further(c, A_DUST + l - KL_DUST) : 0.0f) + (tn_mode(c) == M_GEN && l > KL_LOW ? 0.2f * (float)(c->p[P_FULL] - SK_PAR[P_FULL].def) : 0.0f);
            sea = c->alone == l + 1 ? 1.0f : p_clamp(sea, 0.0f, 1.0f);
            fall = f && f->fall && TN_READ(b) >> 6 & 1u ? -5.0f : 0.0f;   /* (the buzz: four bars here, four a fourth down) */
            lfo = 2.0f * sea - 1.0f;
        } else
            fall = 0.0f;
        c->sea[l] = sea;
        /* the four dials, on what every voice has: a tone, a push, a length. (The kick keeps most of its edge: under water its DROP was not heard) */
        oct[TO_TONE] = -1.5f * sink * (!l ? 0.3f : k->voice == KV_WALL && sink < 0.0f ? 0.3f : 1.0f) - 0.4f * (far > 0.0f ? far : 0.0f) + (to == TO_TONE ? (!l ? 1.6f : k->voice == KV_WALL && lfo > 0.0f ? 1.0f : 2.2f) * lfo : 0.0f);   /* (noise: an octave up at most. Two put WHITE WALL's ring at 5 KHZ) */
        oct[TO_PUSH] = (k->voice == KV_METAL ? 0.8f * push : 0.5f * sink + 1.3f * aim[A_PUSH]) + (to == TO_PUSH ? 1.8f * lfo : 0.0f);
        oct[TO_LENGTH] = (l ? 1.7f : 0.9f) * melt + (l == KL_VOICE || l == KL_METAL ? 1.3f * aim[A_RING] : 0.0f) + (to == TO_LENGTH ? 1.8f * lfo : 0.0f);
        if (react != RE_GAPS && react != RE_WAITS)
            c->own_len[l] = c->own_push[l] = 0.0f;
        oct[TO_LENGTH] += c->own_len[l];
        oct[TO_PUSH] += c->own_push[l];
        if (c->stray[l].x > 0.0f && !(TN_LED(c) >> l & 1)) {   /* (a caught loop has that in it already) */
            v0 = 0.01f * (float)c->p[P_WANDER] * c->stray[l].x;
            oct[TO_TONE] += 1.1f * v0 * (k->voice == KV_WALL && c->stray[l].go[0] > 0.0f ? -c->stray[l].go[0] : c->stray[l].go[0]);   /* (noise that strays shuts, it does not open: that is where it gets harsh) */
            oct[TO_PUSH] += 0.6f * v0 * c->stray[l].go[1];
            oct[TO_LENGTH] += 1.2f * v0 * c->stray[l].go[2];
        }
        if (l == KL_DUST && minds != 0.0f) {
            oct[TO_LENGTH] -= (minds > 0.0f ? 1.3f : 1.4f) * minds;
            oct[TO_TONE] -= 0.5f * minds;
            if (minds < 0.0f && s->lfo.depth) lfo *= 1.0f - 0.8f * minds;
        }
        if (tn_station(c) && (l == KL_VOICE || l == KL_METAL))
            oct[TO_LENGTH] += 0.018f * ((float)c->hand.ring - 18.0f);
        if (k->voice == KV_WALL)         /* noise that floods opens as it comes, 600 HZ and up */
            oct[TO_TONE] -= 2.2f * (1.0f - sea);
        st = fall;
        if (to == TO_PITCH)
            st = 12.0f * lfo;
        if (l && aim[A_WARP] > 0.0f)     /* each at its own pace, some two seconds round */
            st += 1.1f * aim[A_WARP] * p_sin(c->ctl * (1500000u + 190000u * (uint32_t)l) + ((uint32_t)l << 29));
        if (d->kin < 0 && w > 0.0f) {    /* no relative: it leans on its own tone and length */
            oct[TO_TONE] += role[TO_TONE] >= 0 && held >> role[TO_TONE] & 1 ? 0.0f : 1.1f * w;
            oct[TO_LENGTH] -= role[TO_LENGTH] >= 0 && held >> role[TO_LENGTH] & 1 ? 0.0f : 0.8f * w;
        }
        for (i = 0; i < K_PROPS; i++) {
            const k_prop *q = tn_prop_of(k->voice, i);
            v = held >> i & 1 ? (float)s->v[i] : between(q, (float)home->v[i], (float)(d->kin >= 0 ? kin->v[i] : home->v[i]), w);
            if (k->voice == KV_WALL && i == KW_TONE && !(held >> i & 1) && v > (float)home->v[i])
                v = (float)home->v[i];   /* (as with a stray: noise leans on a darker one, never on a brighter) */
            c->shown[l][i] = v;
            if (i == role[TO_TONE]) v = by_oct(q, v, oct[TO_TONE]);
            if (i == role[TO_PUSH]) v = by_oct(q, v, oct[TO_PUSH]);
            if (i == role[TO_LENGTH]) v = by_oct(q, v, oct[TO_LENGTH]);
            if (to == TO_N + i && lfo != 0.0f)   /* one of its own: a time or a height by octaves, the rest across their range */
                v = q->lo >= 0 && (q->unit[0] == 'H' || q->unit[0] == 'M') ? held_in(q, by_oct(q, v, 2.4f * lfo) + 0.12f * (lfo > 0.0f ? lfo : 0.0f) * (float)(q->hi - q->lo)) : held_in(q, v + 0.6f * lfo * (float)(q->hi - q->lo));
            if (i == NOTE[k->voice]) {
                if (role[TO_TONE] < 0)   /* a struck sine: its tone is its note, by octaves and fifths */
                    v += oct[TO_TONE] > 0.9f ? 12.0f : oct[TO_TONE] > 0.4f ? 7.0f : oct[TO_TONE] < -0.9f ? -12.0f : oct[TO_TONE] < -0.4f ? -5.0f : 0.0f;
                v = l ? v + st : v * k_semis(0.8f * st);
                v = held_in(q, v);
            } else if (NOTE[k->voice] < 0 && i == role[TO_TONE] && st != 0.0f)
                v = held_in(q, v * k_semis(st));   /* (noise has no note: where it sits is its pitch) */
            if (l == mine) {             /* (a dial read only at a hit: what this hit got, not what is due the next) */
                if (i != by_hits)
                    c->live[i] = v;
                else {
                    if (anew || c->live_hits != n->hits)
                        c->live[i] = anew ? v : c->due_live;
                    c->live_hits = n->hits;
                    c->due_live = v;
                }
            }
            if (!l && i == KK_DRIVE)     /* the floor is never a bare sine: a few overtones, so that a small speaker has its note too */
                v = 18.0f + (v - 10.0f) * (62.0f / 70.0f) + 8.0f * (heavy > 0.0f ? heavy : 0.0f);
            if (l == KL_DUST && minds != 0.0f && k_same(q->label, "WIDE"))
                v = minds > 0.0f ? v * (1.0f - 0.8f * minds) : v - minds * (100.0f - v);
            v = reach(k->voice, i, v, (float)k->v[i]);
            n->v[i] = fresh || i == by_hits ? v : n->v[i] + 0.12f * (v - n->v[i]);
        }
        /* a sine has nothing over it for a TONE to open on: opened further than its preset has it, it is given some */
        if (k->voice == KV_BASS || k->voice == KV_DRIP) {
            int t = role[TO_TONE];
            v = n->v[t] > (float)k->v[t] ? 1.0f - (float)k->v[t] / n->v[t] : 0.0f;
            if (k->voice == KV_BASS) {
                n->v[KB_CORNER] += 0.12f * 250.0f * v;   /* (0.12: what is smoothed above takes as much away) */
                n->v[KB_DRIVE] += 0.12f * 30.0f * v;
            } else
                n->v[KD_BRIGHT] += (by_hits == KD_BRIGHT ? 1.0f : 0.12f) * 300.0f * v;   /* (by hits, nothing above was smoothed) */
        }
        /* the screws are as loud as what rings: the more the floor keeps it ringing, the less of them. (Said to the pipe itself, not on the RATTLE dial:
         * an LFO on SHAKE would move two dials) */
        if (k->voice == KV_METAL && n->next == n->cut && !n->as)
            ((kv_metal *)(void *)&n->s)->held = 0.8f * p_clamp((n->v[KT_SHAKE] - 0.05f * (float)k->v[KT_SHAKE]) * (1.0f / 45.0f), 0.0f, 1.0f);
        if (k->voice == KV_METAL && to != TO_TONE && to != TO_N + KT_WITH && n->v[KT_WITH] > (float)k->v[KT_WITH])   /* harder than it was made: all of it rings already, so it is the blow that is heard */
            n->v[KT_HAND] += (by_hits == KT_HAND ? 1.0f : 0.12f) * 90.0f * (1.0f - (float)k->v[KT_WITH] / n->v[KT_WITH]);
        if (k->voice == KV_METAL && n->next == n->cut)
            spat(c, l, home, w, oct[TO_TONE], n->v[KT_HAND], to != TO_TONE && to != TO_N + KT_WITH, (kv_metal *)(void *)&n->s);
        /* its pattern */
        less = fewer(crowd, l, busy);
        less = 1.0f - (1.0f - less) * (1.0f - 0.01f * (float)s->trim) * (1.0f - (l ? 0.72f : 0.5f) * (h[6] > 0.5f ? 1.0f : 0.0f));
        less = less < 0.0f ? 0.0f : less;    /* (a kept one can have some to give back: tn_caught) */
        if (sea < 1.0f && (l == KL_DUST || l == KL_METAL))   /* column by column: the ones that come first are the last to go */
            less = 1.0f - (1.0f - less) * sea;
        n->how.trim = less;
        n->late = 0.95f * p_clamp(0.01f * (float)s->late + aim[A_LATE] * LATER[l], 0.0f, 1.0f);
        n->stuck = s->stuck ? (uint32_t)letters(s) << k_spells(&K_PHRASE[s->phrase], l) : 0u;
        announce(c, l, s, c->alone == l + 1 ? 1.0f : d->in * (1.0f - c->away[l]));
        n->twice = tn_station(c) && k->voice == KV_METAL && s->near < 100 ? 7500.0f / b->bpm : 0.0f;   /* a train goes over a joint with both its wheels; one that is right here is one blow */
        v = p_clamp(0.01f * (float)s->near + aim[A_NEAR], 0.0f, 1.0f);
        if (tn_station(c))               /* gone, or not there yet: off down the line */
            v = l ? (0.12f + 0.88f * v) * (1.0f - 0.9f * (1.0f - d->in > c->away[l] && c->alone != l + 1 ? 1.0f - d->in : c->away[l])) : 1.0f;
        c->near[l] = fresh ? v : c->near[l] + 0.12f * (v - c->near[l]);
        n->shut = c->near[l] < 0.99f ? TOP[l] * p_exp2(-5.0f * (1.0f - c->near[l])) : 0.0f;
        n->when.rule = TN_RULE(s->habit);
        n->how.turn = s->turn;
        n->how.loop = s->loop;
        n->how.cut = s->off | (TN_LED(c) >> l & 1 ? 0u : c->stray[l].cut);
        n->how.add = s->add | (TN_LED(c) >> l & 1 ? 0u : c->stray[l].add);
        n->how.add |= extra(crowd, l, busy) & ~(uint32_t)s->off;
#ifdef K_STEPS
        tn_copy(&c->drawn[l], &s->line, sizeof c->drawn[l]);
        n->how.line = &c->drawn[l];
#endif
        /* its envelope */
        n->env.attack = (float)s->env.attack;
        n->env.hold = (float)s->env.hold;
        n->env.fade = (float)s->env.fade * p_exp2(1.5f * melt);
        n->env.floor = 0.01f * (float)s->env.floor;
        n->env.dip = (uint8_t)(c->hands.old || s->env.attack < 1 || s->env.floor <= 25 ? 0 : (s->env.floor - 25) * 100 / 75);   /* (none for the presets: 25 and under) */
        if (l == mine) {
            for (i = F_ATTACK; i < F_N; i++)
                c->live[i] = (float)tn_field(s, i);
            if (s->env.floor < 100)
                c->live[F_FADE] = n->env.fade;
            c->live[F_TRIM] = 100.0f * less;
            c->live[F_NEAR] = p_clamp((float)s->near + 100.0f * aim[A_NEAR], 0.0f, 100.0f);
            c->live[F_LATE] = 105.263f * n->late;
        }
        /* how loud */
        db = (float)k->db + w * (float)(kin->db - k->db);
        if (n->next == n->cut)
            n->gain = k_gain(0.1f * db) * (l ? 1.6f : 1.3f);
        if (n->next == n->cut && k->voice == KV_HISS)   /* longer, or turned to drops, or all hits alike: another sound, not a louder one */
            n->gain *= no_louder(c, l, k, kin, w);
        if (n->next == n->cut && (l == KL_DUST || l == KL_VOICE))
            n->gain *= by_itself(c, l, home);
        lev = UP[l] * level_of((float)s->level) * (c->alone == l + 1 ? 1.0f : p_sqrt(d->in));   /* (alone, it is there even if the weather had it out) */
        if (to == TO_LEVEL && tn_by_hits(s) && !tidal(&s->lfo))
            lfo = c->lfo[l];             /* (heard all through the hit: what this one got, not what is due the next) */
        if (to == TO_LEVEL)
            lev *= l ? p_clamp(1.0f + lfo, 0.0f, 2.0f) : p_clamp(1.0f + 0.8f * lfo, 0.0f, 1.8f);
        more = crowd < 0.0f && l >= KL_METAL ? 1.0f + 0.8f * crowd : 1.0f;
        lev *= (l > KL_LOW ? more : 1.0f) * (k->voice == KV_METAL ? 1.6f : 1.0f);   /* (the pipes: the hit, now that it is what is heard) */
        if (l <= KL_LOW)
            lev *= p_exp2((l ? 0.4f : 0.3f) * heavy);
        else
            lev *= p_exp2(1.5f * aim[A_DUST + l - KL_DUST] - (melt > 0.0f && l != KL_VOICE ? 0.6f * melt : 0.0f));   /* (what gets longer gets no louder) */
        lev *= far > 0.0f ? 1.0f - (l > KL_LOW ? 0.45f : l ? 0.15f : 0.08f) * far : 1.0f - (l > KL_LOW ? 0.55f : 0.1f) * far;   /* near: the small sounds come up */
        if (l == KL_DUST && minds != 0.0f)
            lev *= p_exp2((minds > 0.0f ? -0.9f : -0.25f) * minds);
        lev *= k_gain(c->mix[l]);
#ifdef TN_ROOMY
        if (down_by(c, l) > 0.0f)
            lev *= k_gain(-down_by(c, l));
#endif
        plain = UP[l] * (k->voice == KV_METAL ? 1.6f : 1.0f);
        c->loud[l] = p_clamp(70.0f * p_sqrt(lev / plain), (float)SK_PAR[P_LEVEL + l].lo, (float)SK_PAR[P_LEVEL + l].hi);
        if (l == mine)
            c->live[F_LEVEL] = c->loud[l];
        n->send = p_exp2(1.8f * far + 0.9f * melt + 1.2f * aim[A_ECHO] + c->far[l] + (l <= KL_LOW && c->hand.echo > 40 ? 0.035f * (float)(c->hand.echo - 40) : 0.0f)) * (1.0f + 2.2f * h[3] + 2.5f * h[7]);
        shares(c, l, s, &more, &less);
        n->to_echo = fresh ? more : n->to_echo + 0.12f * (more - n->to_echo);
        n->to_room = fresh ? less : n->to_room + 0.12f * (less - n->to_room);
        less = 1.0f + 0.01f * (float)s->room;   /* (ROOM did nothing on a hiss: it brings its own) */
        if (tn_station(c) && l == KL_DUST)
            less *= 1.6f;                /* wet shoes in a tiled hall: more hall than shoe */
        n->walls = fresh ? less * less : n->walls + 0.12f * (less * less - n->walls);
        lev *= gives(c, l, s->cut);
        lev *= weight(c, l, s);          /* (after LEVEL's own number too: a catch doesn't write it down, and it is worked out again) */
        if (l == KL_DUST && minds != 0.0f)
            n->send *= p_exp2(-1.2f * minds);
        if (c->near[l] < 0.99f) {        /* further off: fainter, and more of what is left is the station's */
            lev *= p_exp2(-2.6f * (1.0f - c->near[l]));
            n->send *= p_exp2(2.0f * (1.0f - c->near[l]));
        }
        if (tn_station(c) && l == KL_AIR)
            lev *= 1.6f;                 /* the hall is what the station is: it is not a carpet here */
        if (tn_station(c) && l == KL_VOICE)   /* TANNOY, all the way back: not a word */
            lev *= p_clamp(0.08f * c->dial[3], 0.0f, 1.0f);
        if (tn_station(c) && l && !c->alone)
            lev *= 1.0f - c->away[l] * c->away[l];
        else
        if (c->alone ? c->alone != l + 1 : c->mute >> l & 1)
            lev = 0.0f;
        if (!c->alone)
            lev *= 1.0f - p_clamp(DUCK[l][0] + DUCK[l][1] * aim[A_PUMP], 0.0f, 0.97f) * b->duck;
        lev *= l ? (1.0f - h[1]) * (1.0f - 0.45f * h[3]) : 1.0f - h[0];
#ifdef TN_ROOMY
        if (c->trim[l])                  /* (after LEVEL's own number, c->loud, and what a catch writes down: it is on top of both) */
            lev *= k_gain((float)c->trim[l]);
#endif
        n->level = lev;
#ifdef TN_ROOMY
        more = hd_ear(c, l);
        n->ear += 0.12f * (more - n->ear);
        if (fresh || (n->ear - more < 0.002f && more - n->ear < 0.002f)) n->ear = more;
#endif
    }
    c->snap = 0;
    b->ghost = c->alone > 1 || c->mute & 1u || (!c->alone && !tn_plays(c, 0)) ? 2 : 1;   /* the kick is off or somebody else is alone: what lives by it lives on */
    lid = (float)c->hand.lid - 34.0f * sink - 12.0f * (far > 0.0f ? far : 0.0f);
    lid -= (c->p[P_DEPTH] > 50 ? 0.4f : 0.3f) * (float)(c->p[P_DEPTH] - 50);   /* DEPTH: what is further off is duller, */
    lid = p_clamp(lid, 4.0f, 100.0f);
    lid += h[2] * (8.0f - lid);
    c->walls[2] = lid;
    c->walls[3] = p_clamp((float)c->hand.ring + 23.0f * aim[A_RING] + 30.0f * h[2], 0.0f, 100.0f);
    b->lid = lid_of(lid);
    b->lid_q = 0.6f * p_exp2(0.03f * (float)c->hand.ring + 0.7f * aim[A_RING] + 0.9f * h[2]);
    room = 100.0f * how_far(0.01f * (float)c->hand.room) * p_exp2(0.8f * melt) + 34.0f * far;
    const float deep = 0.02f * (float)c->p[P_DEPTH] - 1.0f;
    room = deep < 0.0f ? room * (1.0f + 0.8f * deep) : room + 40.0f * deep;   /* and there is more of the room */
    past = c->hand.room > 60 ? 0.025f * (float)(c->hand.room - 60) : 0.0f;
    room = p_clamp(room, 0.0f, 100.0f) + 50.0f * past * past;   /* (its last stretch goes on past what a full room was) */
    room += (h[3] > h[7] ? h[3] : h[7]) * (room < 100.0f ? 100.0f - room : 0.0f);
    b->room += 0.05f * (0.01f * room - b->room);
    c->walls[0] = p_clamp(100.0f * far_off(0.01f * room), 0.0f, 100.0f);
    room = p_clamp(98.0f * p_sqrt(0.01f * (float)c->hand.echo) + 14.0f * melt + 34.0f * aim[A_ECHO], 0.0f, 98.0f);
    fall = 0.000104f * room * room;      /* ECHO is how much goes into it, and with that how long it goes round */
    b->say = 16.0f * fall / (1.0f + 0.2f * fall);
    b->tell = 1.0f;
    room += h[7] * (100.0f - room);
    c->walls[1] = 0.0104f * room * room;
    b->again = (float)(int)(0.85f * room) * 0.01f;   /* (in steps: its corner is worked out again at each) */
    b->fades = 1;
    if (tn_station(c)) {                 /* a hall: ROOM and ECHO are also how much goes out into it, not only how long it stays */
        b->say = 4.5f * p_exp2((room < 50.0f ? 0.08f : 0.04f) * (room - 50.0f)) / (0.6f + b->room);
        b->tell = 1.7f * p_exp2(0.02f * (100.0f * b->room - 40.0f));
    }
    b->swing = 0.01f * p_clamp((float)c->hand.swing + 20.0f * aim[A_SWING], 0.0f, 45.0f);
    b->key = (float)(c->hand.key + (int)(100.0f * aim[A_KEY] + (aim[A_KEY] < 0.0f ? -0.5f : 0.5f)));   /* (whole semitones) */
    if (c->again == 1 && !(TN_HELD(c) & 48u))
        b->loop_at = c->again_at;
    b->loop_n = TN_HELD(c) & 16u ? 2u : TN_HELD(c) & 32u ? 4u : c->again == 1 ? TN_AGAIN : 0u;
    room = melt + 0.6f * far;            /* the tiles, only when they have moved: it is a dear sum */
    if (room - c->walls_was > 0.02f || room - c->walls_was < -0.02f) {
        c->walls_was = room;
        k_tile_set(&c->tile, 46.0f + 22.0f * room, 900.0f * p_exp2(1.5f * room), 1.0f, 2600.0f, 0.18f, 0.6f);
    }
    by_turns(c);
}

#ifdef TN_ROOMY
void tn_why(const sk_core *c, sk_core *spare, int f, float *is)
{
    tn_sound own;
    int k, i;
    is[WHY_SET] = (float)tn_field(&c->hand.s[c->picked], f);
    is[WHY_LOOPS] = (float)tn_field(hd_sound(c, c->picked, tn_heard(c, c->picked), &own), f);
    for (k = 0; k <= 4; k++) {           /* the big dials in the middle, where they pull at nothing, and then one after the other as they are */
        tn_copy(spare, c, sizeof *c);
        for (i = k; i < 4; i++) spare->dial[i] = 50.0f;
        spare->live_of = 255;            /* (what is due, not what the last hit got) */
        hear(spare);
        is[WHY_ITSELF + k] = spare->live[f];
    }
    is[WHY_PLAYS] = c->live[f];
}
#endif

/* how much further a hand, or its loop, has the scene's dials pull at one thing than they did when the take opened (what sways or passes by itself brings nobody in) */
static float further(const sk_core *c, int a)
{
    float is = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        const int16_t (*to)[A_N] = TN_BIG[c->hand.name / TN_TAKES][i].to;
        float x = 0.0002f * ((c->small.big >> i & 1u ? (float)c->p[i] : c->dial[i] - c->sway[i]) - 50.0f), y = 0.0002f * ((float)c->hand.big[i] - 50.0f);
        is += (x < 0.0f ? -x : x) * (float)to[x > 0.0f][a] - (y < 0.0f ? -y : y) * (float)to[y > 0.0f][a];
    }
    return is;
}

/* outside GENERATIVE: a dial that is about a sound which waits (PIPES, and nobody is hitting them) brings it in, once it is turned well past where
 * it stood, and who sits in the same place steps out. One about how much there is brings one more in, or sends one out. Turned back, all is as it was */
static void swaps(sk_core *c)
{
    static const uint8_t NEXT[5] = { KL_DUST, KL_VOICE, KL_AIR, KL_METAL, KL_LOW };
    int8_t to[KL_N] = { 0 };
    float x = further(c, A_CROWD);
    int l, i, n = 0, m, turned = 0;       /* turned: it is not a dial that wants it, but TWO MINDS */
    for (l = KL_DUST; l < KL_N; l++)
        if (!c->d[l].on && further(c, A_DUST + l - KL_DUST) > (c->d[l].dial > 0 ? 0.15f : 0.29f)) {
            to[l] = 1;
            if (c->d[PAIR[l]].on && !c->d[PAIR[l]].kept)
                to[PAIR[l]] = -1;
        }
    c->many = x > (c->many > 0 ? 0.35f : 0.5f) ? 1 : x < (c->many < 0 ? -0.35f : -0.5f) ? -1 : 0;
    if (tn_station(c)) {                 /* TRAFFIC: as many trains as it says, not one more or one fewer */
        x = 4.0f * further(c, A_TRAINS);
        if (x - (float)c->many > 0.6f || x - (float)c->many < -0.6f || !c->many)
            c->many = (int8_t)(x < 0.0f ? x - 0.5f : x + 0.5f);
        for (l = 1; l < KL_N; l++)
            n += to[l] ? to[l] > 0 : c->d[l].on;
        m = c->many;
        if (!m && tn_mode(c) == M_TAB)
            turned = 1, m = one_more(c), n -= m < 0;   /* (as below: never down to one sound) */
        for (i = 0; m > 0 && i < 5; i++)
            if (!c->d[NEXT[i]].on && !to[NEXT[i]]) { to[NEXT[i]] = 1; m--; }
        for (i = 4 - turned; m < 0 && n > 1 && i >= 0; i--)
            if (c->d[NEXT[i]].on && !to[NEXT[i]] && !c->d[NEXT[i]].kept) { to[NEXT[i]] = -1; m++; n--; }
        for (l = 0; l < KL_N; l++)
            c->d[l].dial = to[l];
        return;
    }
    for (l = 1; l < KL_N; l++)
        n += to[l] ? to[l] > 0 : c->d[l].on;
    m = c->many;
    if (!m && tn_mode(c) == M_TAB) {   /* (NOODLE and PERFORMANCE keep who a person has there) */
        turned = 1;
        m = one_more(c);
        n -= m < 0;                      /* it stands there a while: never without the low, nor down to one sound */
    }
    for (i = 0; m > 0 && i < 5; i++) {
        l = NEXT[i];
        if (!c->d[l].on && !to[l] && !(PAIR[l] && (to[PAIR[l]] ? to[PAIR[l]] > 0 : c->d[PAIR[l]].on))) {
            to[l] = 1;
            break;
        }
    }
    for (i = 4 - turned; m < 0 && n > 1 && i >= 0; i--) {
        l = NEXT[i];
        if (c->d[l].on && !to[l] && !c->d[l].kept) {
            to[l] = -1;
            break;
        }
    }
    for (l = 0; l < KL_N; l++)
        c->d[l].dial = to[l];
}

/* ----------------------------------------------------------------- the mixer ---
 * One sound is in front at a time, or none, and the others step back for it; the kick and the low are the floor, and stay. It changes every six to
 * ten bars where things move by themselves (GENERATIVE, COFFEE TABLE), over three bars, one move at a time. A sound a hand turns, or has alone, is in
 * front within a beat, and it is still there when the rest comes back. lf1m, 2026-12-26: "nothing seems to be changing until i solo it / but lots of
 * times it can get washed out again when other stuff returns". It says who is heard, never who plays: that is the arrangement's.
 * SINE WALL has its own way to put one in front of the others (FLOODS), which lf1m wanted as the toy had it: there only a hand puts one forward, and
 * with the dials in the middle and no hand on anything the wall is mixed as it was written. */
static int tones(const sk_core *c)
{
    int l, n = 0;
    for (l = KL_VOICE; l < KL_N; l++)
        n += c->d[l].in > 0.3f && !(c->mute >> l & 1) && c->sea[l] > 0.3f;
    return n;
}
static void in_front(sk_core *c, int l)  /* a hand is on it */
{
    if (c->alone && c->alone != l + 1)   /* one that is alone stays in front: a hand on another's LEVEL is not heard, and took 15 dB off the one that was (lf1m, 2026-12-31: "there shouldnt be anything setting the low level to 0?") */
        return;
    c->lead = (uint8_t)(l + 1);
    c->stay = 10;
    c->quick = 2;
    c->hush = 8.0f;
    if (l && tn_mode(c) == M_GEN && !floods(c, l))   /* the weather takes nothing back: it does not lean, and others go first */
        c->anchor = (uint8_t)l;
}
static void next_front(sk_core *c)
{
    int l, who = 0, was = c->lead;
    float most = 5.0f + 5.0f * p_rndf(&c->dice), w;   /* (what they have to beat, or nobody is) */
    for (l = KL_DUST; l < KL_N; l++) {
        if (!heard(c, l) || c->d[l].in < 0.3f || c->sea[l] < 0.3f || l + 1 == was || (l >= KL_VOICE && c->dry > 12))
            continue;                    /* (tones with nothing under them are not put further forward) */
        w = 0.6f * (float)c->led[l] + 4.0f * p_rndf(&c->dice);
        if (w > most) { most = w; who = l + 1; }
    }
    c->lead = (uint8_t)who;
    c->stay = (uint8_t)(who ? 6.0f + 4.99f * p_rndf(&c->dice) : 4.0f);
}
static float mixed(const sk_core *c, int l, int lead, float hush, float *echo)   /* dB: where a sound stands with that one in front (+ 1, or nobody: 0), and how much more of it goes out into the echo */
{
    const float space = 0.02f * (float)c->p[P_SPACE], weight = 0.02f * (float)c->p[P_WEIGHT] - 1.0f, depth = 0.02f * (float)c->p[P_DEPTH];
    const int wall = c->hand.name / TN_TAKES == TN_WALL, sinks = c->dry > 12 && !wall;
    float to = 0.0f, far = 0.0f;
    if (l <= KL_LOW)
        to = 2.5f * weight + (tn_station(c) && l && l + 1 == lead ? 2.0f * space : 0.0f);
    else {
        to = l + 1 == lead ? (c->b.lane[l].every ? 0.8f : 2.0f) * space : (lead ? -4.0f : tn_station(c) ? -3.0f : -1.5f) * space * (0.4f + 0.6f * space) + (wall && !lead ? 1.5f : 0.0f);
        to -= 4.0f * weight + (sinks && l >= KL_VOICE ? 1.5f : 0.0f);
        far = l + 1 == lead ? -0.5f : lead ? 0.8f : wall ? 0.0f : 0.4f;
        far += (depth < 1.0f ? 1.5f : l + 1 == lead ? 0.8f : 1.7f) * (depth - 1.0f);
        to -= depth > 1.0f && l + 1 != lead ? 3.0f * (depth - 1.0f) : 0.0f;   /* further off is also fainter */
        far += sinks && l >= KL_VOICE ? 0.6f : 0.0f;
    }
    to -= l + 1 == lead ? -0.6f * hush : l ? hush : (lead == KL_LOW + 1 ? 0.75f : 0.5f) * hush;
    *echo = far;
    return to;
}
static void mixer(sk_core *c, float by)  /* by: bars since the last look */
{
    const float step = by * (c->quick ? 24.0f : 2.2f);
    const int wall = c->hand.name / TN_TAKES == TN_WALL;
    const float hush = c->alone || c->lead ? 7.0f * (0.02f * (float)c->p[P_SPACE]) * p_clamp(0.25f * c->hush, 0.0f, 1.0f) : 0.0f;   /* a sound under the hand: the rest makes way for four bars, and takes four to come back */
    int l;
    if (c->b.step / 16u != c->mix_bar) {
        c->mix_bar = c->b.step / 16u;
        for (l = 0; l < KL_N; l++)
            c->led[l] = (uint8_t)(l + 1 == c->lead ? 0 : c->led[l] + (c->led[l] < 40));
        c->dry = (uint8_t)(tones(c) && c->d[KL_LOW].in < 0.3f && !(c->mute >> KL_LOW & 1) ? c->dry + (c->dry < 250) : 0);
        c->stay -= c->stay > 0 && !c->alone;
        c->quick -= c->quick > 0;
        if (tn_mode(c) <= M_TAB && !c->alone && !wall && !c->still && !TN_LED(c) && (!c->stay || (c->lead > KL_DUST && !heard(c, c->lead - 1))))
            next_front(c);
        if (wall && !c->stay)
            c->lead = 0;
    }
    if (!c->alone)                       /* (one that is alone stands as it stood when it was put there: it does not sink back) */
        c->hush = c->hush > by ? c->hush - by : 0.0f;
    if (tn_mode(c) > M_TAB && !c->stay && !c->alone)   /* where only a hand moves the front: after ten bars it is mixed as it was written */
        c->lead = 0;
    for (l = 0; l < KL_N; l++) {   /* (one that is alone is in front, whatever a loop, the weather or a new take says) */
        float far, to = mixed(c, l, c->alone ? c->alone : c->lead, hush, &far);
        to -= c->mix[l];
        c->mix[l] += p_clamp(to, -step, step);
        c->far[l] += p_clamp(far - c->far[l], -0.3f * step, 0.3f * step);
    }
}

static void look(sk_core *c)             /* every TN_CTL samples: what moves by itself, a bit further */
{
    const tn_state *q = &TN_STATE[c->state];
    float by = c->stopped ? 0.0f : (float)TN_CTL / bar(c), x;
    int moves = own_moves(c);
    const int stands = tn_stands(c);   /* (AGAIN: what changed in those bars does, whatever STAY says) */
    int l, i, anew_line = 0;
    if (q->quiet && ++c->quiet >= (uint32_t)q->quiet * ((uint32_t)P_SR / TN_CTL))
        enter(c, EV_QUIET);
    q = &TN_STATE[c->state];
    moves = own_moves(c);
    if (q->mode != M_GEN)
        swaps(c);
    if (!c->stopped)
        anew_line = lines(c);
    /* sounds that come and go: over four bars, in any mode, so that nothing is cut off when the mode changes */
    for (l = 0; l < KL_N; l++) {
        tn_drift *d = &c->d[l];
        if (TN_LED(c) >> l & 1) { }      /* (a caught loop says so: led_on) */
        else if (q->mode != M_GEN)       /* what was on its way when a person took over gets there, in a bar */
            d->in = p_clamp(d->in + (tn_plays(c, l) ? by : -by), 0.0f, 1.0f);
        else {                           /* (a hand on HOW MANY is answered within a bar, the weather's own over four) */
            x = (d->on ? by : -by) * (moves & MV_WEATHER && !(c->count && small_on(c)) ? 0.25f : 1.0f);
            d->in = p_clamp(d->in + x, 0.0f, 1.0f);
            if (d->wants && d->in <= 0.0f) {
                fetch(c, l);
                d->wants = 0;
                d->on = 1;
            }
        }
        x = c->mute >> l & 1 ? 0.25f * by : -2.0f * by;   /* a train that is sent off takes four bars to go, and half a one to come back */
        c->away[l] = p_clamp(c->away[l] + x, 0.0f, 1.0f);
        if (q->mode == M_GEN && moves & MV_WEATHER && !stands) {
            d->turn += by / d->len;
            if (d->turn >= 1.0f)
                round_of(c, l);
        }
        if (q->mode == M_GEN && !stands) {
            x = 0.5f - 0.5f * p_sin((uint32_t)(d->turn * 4294900000.0f) + 0x40000000u);   /* out, and back */
            x *= 0.01f * (float)c->p[P_LEAN] * (l && l != c->anchor && !(floods(c, l) && l != KL_METAL && l != KL_VOICE) ? 1.0f : 0.0f);   /* (the floor and the one that holds still are as they were written) */
            if (!leans(c))
                x = 0.0f;                /* (the preset stays home: the small loops do the walking) */
            else if (l == c->anchor && c->lead == l + 1)
                x = d->lean;             /* a hand was just on it: it stands as the hand left it, lean and all */
            d->lean += p_clamp(0.02f * (x - d->lean), -0.5f * by, 0.5f * by);   /* (and whatever it is told, it takes its time) */
        }
    }
    if (c->count == 2) {                 /* (that many, and the last of them is there: the weather's own pace again) */
        for (l = 0; l < KL_N && !c->d[l].wants && c->d[l].in == (c->d[l].on ? 1.0f : 0.0f); l++) { }
        if (l == KL_N || q->mode != M_GEN)
            c->count = 0;
    }
    if (q->mode == M_GEN && c->count == 1 && !c->stopped && c->b.step % 4u == 1u) {   /* HOW MANY was turned: on the next beat */
        int n = playing(c);
        l = n > c->p[P_FULL] ? goes(c) : n < c->p[P_FULL] ? comes(c, 0) : 0;
        if (!l && n < c->p[P_FULL])
            l = comes(c, 1);
        if (l)
            play(c, l, n < c->p[P_FULL]);
        else
            c->count = moves & MV_WEATHER && small_on(c) ? 2 : 0;
        c->rest = 1;
    }
    if (q->mode == M_GEN && !stands && !c->again) {
        if (c->b.step / 16u != c->mix_bar)
            rested(c);
        if (c->d[0].rests > REST_LEAST && !c->stopped && c->b.step % 128u == 0u) {
            play(c, 0, 1);
            c->d[0].in = 1.0f;           /* on the one, all of it */
        }
    }
    turns(c, by);
    strays(c, by);
    mixer(c, c->stopped ? (float)TN_CTL / bar(c) : by);
    if ((moves & MV_WEATHER || (q->mode == M_GEN && c->soon)) && !c->stopped) {   /* (asked for just after a dial was turned: all the same) */
        uint32_t at = c->b.step / 128u;
        if (at != c->last_line && moves & MV_WEATHER) {
            const int every = c->p[P_OFTEN] ? 1 + (100 - c->p[P_OFTEN]) / (leans(c) ? 15 : roves(c) ? 8 : 4) : 0;   /* (under the small loops who plays is the slow part: from two minutes and a half down to 8 bars) */
            c->last_line = at;
            if (TN_LED(c) || (!c->soon && !c->still && !c->again && is_due(c))) { }   /* (one thing at a line) */
            else if (c->soon || (every && !c->still && !c->again && (at % (uint32_t)every == 0u || (!leans(c) && low_due(c, 0)))))   /* (the low is not away that long) */
                line(c, c->soon);
            c->soon = 0;
        } else if (c->soon && c->b.step % 16u == 0u) {   /* asked for: from the next one on */
            line(c, 1);
            c->soon = 0;
        }
    }
    if (anew_line)
        lap_begins(c);
    hd_look(c, by);
    /* the dials */
    for (i = 0; i < 4; i++) {
        float to = 0.0f, v = (float)c->p[i];
        c->push[i] += 0.0009f * by * 400.0f;
        if (c->push[i] >= 1.0f)
            c->push[i] -= 1.0f;
        if (moves & MV_SWAY)             /* two slow waves that never fall together, some 40 and 90 bars long */
            to = (q->mode == M_GEN ? 14.0f : 18.0f) * (0.6f * p_sin((uint32_t)i * 0x31000000u + (c->b.step << 21) / (uint32_t)(5 + i)) + 0.4f * p_sin((uint32_t)i * 0x57000000u + c->b.step * (1234567u + 211111u * (uint32_t)i)));
        if ((moves & MV_SWAY || q->mode == M_GEN || !leans(c)) && tn_lets(c, WM_SWAY))
            c->sway[i] += (moves & MV_SWAY || (!leans(c) && TN_STATE[c->state].moves & MV_SWAY) ? 0.0006f : 0.0f) * (to - c->sway[i]);
        v += c->sway[i] + hd_big(&c->hands, i);
        c->dial[i] += 0.12f * (p_clamp(v, 0.0f, 100.0f) - c->dial[i]);
    }
    for (i = 0; i < TN_HOLDS; i++) {     /* the lid takes its time, the rest is as quick as it can be without a click */
        x = TN_HELD(c) >> i & 1u ? 1.0f : 0.0f;
        c->hold[i] += (i == 2 ? 0.02f : 0.2f) * (x - c->hold[i]);
        c->hold[i] = p_tidy(c->hold[i]);
    }
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int i;
    sk_zero(c, sizeof *c);
    p_rng_seed(&c->dice, seed);
    k_band_init(&c->b, mem);
    k_tile_init(&c->tile, mem + K_BAND_FLOATS);
    c->b.tile = &c->tile;
    c->b.ghost = 1;
    c->b.lane[0].as = &FLOOR;
    c->b.lane[0].at = c;
    c->b.more = under_it;
    c->b.of = c;
    c->b.bar = BAR;
    c->kick_is = -1;
    c->walls_was = 9.0f;
    for (i = 0; i < KL_N; i++)
        c->b.lane[i].hold_gain = 1;
    for (i = 0; i < SK_DEEP; i++)
        c->p[i] = SK_PAR[i].def;
    c->state = ST_ROAMS;
    land(c, 0);
    for (i = 0; i < 4; i++)
        c->dial[i] = (float)c->p[i];
    c->b.bpm = (float)c->hand.bpm;
    c->bpm_to = 0.0f;
    hd_init(c);
    hear(c);
}

void sk_set(sk_core *c, int k, float v) { sk_deep(c, k, (int)(100.0f * v + 0.5f)); }

void sk_deep(sk_core *c, int p, int v)
{
    if (p < 0 || p >= SK_DEEP || tn_dial(c, p) == lim(v, SK_PAR[p].lo, SK_PAR[p].hi))
        return;
    tn_do(c, O_DIAL, p, v);
}

/* SLIDE needs a note before that was another one, and ACCENT a hit that is written louder. Where a pattern has neither, what a hand has turned up
 * past the preset's own is heard all the same: every note slides up into place, and every second one is loud */
static void tick(sk_core *c)
{
    k_lane *n = &c->b.lane[KL_LOW];
    uint32_t hits = n->hits, i;
    const k_cut *k;
    float up;
    k_band_tick(&c->b);
    if (n->hits == hits || n->cut < 0)
        return;
    k = &K_CUT[n->cut];                  /* (the tick may just have changed it) */
    if (k->voice == KV_BASS && (up = n->v[KB_SLIDE] - (float)k->v[KB_SLIDE]) > 1.0f)
        n->s.b.f = n->s.b.to * k_semis(-0.1f * p_clamp(up, 0.0f, 70.0f));
    if (k->voice == KV_RUBBER) {
        if ((up = n->v[KR_SLIDE] - (float)k->v[KR_SLIDE]) > 1.0f)
            n->s.c.hz = n->s.c.to * k_semis(-0.1f * p_clamp(up, 0.0f, 70.0f));
        for (i = 0; i < 64u && K_PHRASE[n->phrase].grid[i] && K_PHRASE[n->phrase].grid[i] != 'X'; i++) { }
        if (!K_PHRASE[n->phrase].grid[i] && (hits & 1u) && (up = 0.01f * (n->v[KR_ACCENT] - (float)k->v[KR_ACCENT])) > 0.01f) {
            n->s.c.fc = p_clamp(n->s.c.fc * (1.0f + 1.2f * up), 60.0f, 12000.0f);
            n->s.c.q *= k_gain(6.0f * up);
            n->s.c.a *= 1.0f + 0.7f * up;
        }
    }
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->b.at >= K_TICK) {
            /* a take lands a moment before the beat, so that its own first hits are there on it; a tempo only on the one */
            if (c->land >= 0 && (c->b.step & 3u) == 0u && c->b.due < 7.0f * (float)K_TICK)
                land(c, c->land);
            if (c->back_to && (c->b.step & 3u) == 0u && c->b.due < 7.0f * (float)K_TICK)
                go_back(c);
            if (c->bpm_to > 0.0f && (c->stopped || ((c->b.step & 15u) == 0u && c->b.due < 1.5f * (float)K_TICK))) {
                c->b.bpm = c->bpm_to;
                c->bpm_to = 0.0f;
            }
            if (c->ctl++ % (TN_CTL / K_TICK) == 0 || c->snap) {
                if ((c->ctl - 1u) % (TN_CTL / K_TICK) == 0)
                    look(c);
                hear(c);
            }
            if (c->stopped)
                c->b.due = 4096.0f;      /* no more steps; what rings rings out, and a key still plays */
            tick(c);
            c->b.at = 0;
        }
        lr[2 * i] = 0.98f * c->b.out[2 * c->b.at];
        lr[2 * i + 1] = 0.98f * c->b.out[2 * c->b.at + 1];
        c->b.at++;
    }
}

int sk_step(const sk_core *c) { return c->stopped ? -1 : k_band_step(&c->b); }
