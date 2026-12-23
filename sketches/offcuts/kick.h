/* SPDX-License-Identifier: MPL-2.0 */
/* The kick in OFFCUTS, opened up: THUMP's (sketches/thump, parts/k_kick.h), beside the FLOOR lane. After lf1m, 2026-12-23, playing THUMP:
 * "being able to tweak the kick like this in offcuts would be spiffyo".
 *
 * Four dials (KNOCK, BODY, DIRT, TAIL) each turn several of the kick's own. What each own dial shows is what is heard, those turns
 * counted in: a hand on it sets that, and one of the four back at 0 gives back what was there. For that, oc_state keeps where each
 * stands without them (base[], a place on its dial, 0..1 and past its ends). A kick picked anew comes with the four at 0.
 *
 * With none of it turned the kick is the kit's, sample for sample. */
#ifndef KICK_H
#define KICK_H

#define OCK(p) OC_ID(KL_FLOOR, L_V + (p))
static const uint8_t KB[KB_N] = {        /* the values the four turn */
    OCK(KK_TOP), OCK(KK_REST), OCK(KK_HOLD), OCK(KK_LENGTH), OCK(KK_CLICK), OCK(KK_TONE), OCK(KK_DRIVE),
    X_BEND, X_GLUE, X_SQUARE, X_FOLD, X_GROWL, X_SKIN, X_DARK, X_SHUT, X_NOISE, X_RUMBLE,
};
/* THUMP's table (PUSH[] in its core.c): how far along each one's dial at -100 and at 100. TOP's dial is a shorter one here */
static const struct { uint8_t by, id; int8_t lo, hi; } KPUSH[] = {
    { X_KNOCK, OCK(KK_TOP), -52, 44 }, { X_KNOCK, OCK(KK_CLICK), -35, 40 }, { X_KNOCK, OCK(KK_TONE), -40, 25 }, { X_KNOCK, X_BEND, 20, -30 },
    { X_KNOCK, X_GLUE, 60, 0 },
    { X_BODY, X_SQUARE, 0, 65 }, { X_BODY, X_GROWL, 0, 55 }, { X_BODY, X_SKIN, 90, 0 }, { X_BODY, OCK(KK_REST), 28, 0 }, { X_BODY, OCK(KK_LENGTH), -22, 0 },
    { X_BODY, X_FOLD, 12, 0 },
    { X_DIRT, OCK(KK_DRIVE), -30, 62 }, { X_DIRT, X_NOISE, 0, 55 }, { X_DIRT, X_DARK, -78, -32 }, { X_DIRT, X_GLUE, 100, 80 }, { X_DIRT, X_SHUT, 0, 35 },
    { X_TAIL, OCK(KK_LENGTH), -60, 28 }, { X_TAIL, OCK(KK_HOLD), -30, 22 }, { X_TAIL, X_RUMBLE, -100, 75 },
};
#define NKPUSH ((int)(sizeof KPUSH / sizeof KPUSH[0]))

/* what a kick of the kit has of these, where it is not 0 (or, of DARK and the rumble's, as they start): by its place among the kicks */
static const struct { uint8_t cut, id; int16_t v; } KICK_HAS[] = {
    { 6, X_BEND, 40 }, { 6, X_GLUE, 60 }, { 6, X_DARK, 2600 }, { 6, X_SHUT, 20 }, { 6, X_NOISE, 10 }, { 6, X_RUMBLE, 62 }, { 6, X_RTONE, 110 }, { 6, X_RGRIT, 40 }, { 6, X_RBACK, 170 },
};

static int kb_of(int id)                 /* its place in KB, or -1 */
{
    int i;
    for (i = 0; i < KB_N; i++)
        if (KB[i] == id)
            return i;
    return -1;
}

static float k_log2(float x)             /* x >= 1 */
{
    float y, z = 0.0f;
    int i;
    while (x >= 2.0f)
        x *= 0.5f, z += 1.0f;
    for (y = x - 1.0f, i = 0; i < 3; i++) {
        float e = p_exp2(y);
        y -= (e - x) / (0.693147f * e);
    }
    return z + y;
}

/* a value's place on its dial and back. What is wide goes by its ratios, near enough; TOP by its octaves, as an ear has it */
static float kb_taper(int id, float r)
{
    char u = (id < G_N ? &OC_GLOBAL[id] : &K_VOICE[KV_KICK].prop[id - OCK(0)])->unit[0];
    return id == X_DARK ? 0.09f * r : id == OCK(KK_REST) ? 0.0f : u == 'H' || u == 'M' ? 0.22f * r : 0.0f;
}
static const k_prop *kb_prop(int id) { return id < G_N ? &OC_GLOBAL[id] : &K_VOICE[KV_KICK].prop[id - OCK(0)]; }
static float kb_pos(int id, int v)
{
    const k_prop *q = kb_prop(id);
    float r = (float)(q->hi - q->lo), k = kb_taper(id, r), x = (float)(v - q->lo);
    if (id == OCK(KK_TOP))
        return k_log2((float)v / (float)q->lo) / k_log2((float)q->hi / (float)q->lo);
    return k > 0.0f ? x / (x + k) * (r + k) / r : x / r;
}
static int kb_at(int id, float pos)
{
    const k_prop *q = kb_prop(id);
    float r = (float)(q->hi - q->lo), k = kb_taper(id, r), x = p_clamp(pos, 0.0f, 1.0f);
    if (id == OCK(KK_TOP))
        return (int)((float)q->lo * p_exp2(x * k_log2((float)q->hi / (float)q->lo)) + 0.5f);
    if (k > 0.0f) {
        x *= r / (r + k);
        x = k * x / (1.0f - x);
    } else
        x *= r;
    return q->lo + (int)(x + 0.5f);
}
static float kb_pushed(const oc_state *s, int id)
{
    float d = 0.0f;
    int i;
    for (i = 0; i < NKPUSH; i++)
        if (KPUSH[i].id == id) {
            float f = 0.0001f * (float)s->v[KPUSH[i].by];
            d += f < 0.0f ? -f * (float)KPUSH[i].lo : f * (float)KPUSH[i].hi;
        }
    return d;
}

static void kick_base(oc_state *s)       /* the four stand at 0: what is there is its own */
{
    int i;
    for (i = 0; i < KB_N; i++)
        s->base[i] = kb_pos(KB[i], s->v[KB[i]]);
}

static void kick_new(oc_state *s)        /* the kick has just been picked: its own values, the four at 0 */
{
    uint32_t i;
    for (i = X_FIRST; i < G_N; i++)
        *(volatile int16_t *)&s->v[i] = OC_GLOBAL[i].def;
    for (i = 0; i < sizeof KICK_HAS / sizeof KICK_HAS[0]; i++)
        if (KICK_HAS[i].cut == s->v[OC_ID(KL_FLOOR, L_CUT)])
            s->v[KICK_HAS[i].id] = KICK_HAS[i].v;
    kick_base(s);
}

static void kick_set(oc_state *s, int id)   /* id has just been turned, and s->v has it */
{
    int i = kb_of(id);
    if (i >= 0)
        s->base[i] = kb_pos(id, s->v[id]) - kb_pushed(s, id);
    else if (id >= X_KNOCK && id <= X_TAIL)
        for (i = 0; i < NKPUSH; i++)
            if (KPUSH[i].by == id)
                s->v[KPUSH[i].id] = (int16_t)kb_at(KPUSH[i].id, s->base[kb_of(KPUSH[i].id)] + kb_pushed(s, KPUSH[i].id));
}

/* ---------------------------------------------------------------- the sound --- */
static void kick_vals(const float *v, const float *x, kx_vals *o)   /* v: the lane's props as they are now; x: X_FIRST and on */
{
#define X(p) x[(p) - X_FIRST]
    o->top = v[KK_TOP];
    o->rest = 0.1f * v[KK_REST];
    o->drop = v[KK_DROP];
    o->hold = v[KK_HOLD];
    o->length = v[KK_LENGTH];
    o->click = v[KK_CLICK];
    o->click_at = v[KK_TONE];
    o->drive = 0.1f * v[KK_DRIVE];
    o->bend = 0.01f * X(X_BEND);
    o->click_ms = X(X_CLICKMS) == 30.0f ? 3.0f : 0.1f * X(X_CLICKMS);
    o->glue = 0.01f * X(X_GLUE);
    o->square = 0.01f * X(X_SQUARE);
    o->fold = 0.01f * X(X_FOLD);
    o->growl = 0.01f * X(X_GROWL);
    o->skin = 0.01f * X(X_SKIN);
    o->dark = X(X_DARK);
    o->shut = 0.01f * X(X_SHUT);
    o->noise = 0.01f * X(X_NOISE);
    o->shape = 0.01f * X(X_SHAPE);
    o->drift = 0.01f * X(X_VARY);
#undef X
}
#endif
