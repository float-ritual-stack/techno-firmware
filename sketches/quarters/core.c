/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS' core: core.h says what it is. */
#include "core.h"

const char *const SK_KNOB[] = { "LID", "RING", "LOW TONE", "LOW PUSH" };
const float SK_DEF[] = { 0.72f, 0.2f, 0.5f, 0.5f };

const sk_par SK_PAR[SK_DEEP] = {
    { "lid", "%", "A LID OVER ALL BUT THE KICK.  LEFT: SHUT", 0, 100, 72, 0, 0, 0, 0 },
    { "ring", "%", "HOW MUCH THE LID SINGS AT ITS EDGE", 0, 100, 20, 0, 0, 0, 0 },
    { "low.tone", "%", "HOW FAR THE LOW SOUND IS OPEN", 0, 100, 50, 0, 1 + T_LLOW, 0, 70 },
    { "low.push", "%", "HOW HARD THE LOW SOUND IS DRIVEN", 0, 100, 50, 0, 1 + T_LLOW, 0, 70 },
    { "hats.tone", "%", "HOW HIGH THE HATS SIT", 0, 100, 50, 0, 1 + T_LHATS, 0, 70 },
    { "hats.length", "%", "HOW LONG EACH HAT LASTS", 0, 100, 50, 0, 1 + T_LHATS, 0, 70 },
    { "hats.many", "%", "HOW MANY OF THE HATS PLAY", 0, 100, 100, 0, 1 + T_LHATS, 0, 70 },
    { "hats.turn", "", "THEIR PATTERN, STARTED THIS MANY 16THS IN", 0, 15, 0, 0, 1 + T_LHATS, 0, 70 },
    { "voice.note", "", "HOW HIGH THE VOICE PLAYS, IN THE KEY", 0, 100, 50, 0, 1 + T_LVOICE, 0, 70 },
    { "voice.length", "%", "HOW LONG THE VOICE HANGS ON", 0, 100, 50, 0, 1 + T_LVOICE, 0, 70 },
    { "voice.many", "%", "HOW MANY OF ITS NOTES PLAY", 0, 100, 100, 0, 1 + T_LVOICE, 0, 70 },
    { "voice.turn", "", "ITS PATTERN, STARTED THIS MANY 16THS IN", 0, 15, 0, 0, 1 + T_LVOICE, 0, 70 },
    { "metal.tone", "%", "HOW HIGH THE METAL IS, AND HOW HARD WHAT HITS IT", 0, 100, 50, 0, 1 + T_LPIPE, 0, 70 },
    { "metal.ring", "%", "HOW LONG THE METAL RINGS", 0, 100, 50, 0, 1 + T_LPIPE, 0, 70 },
    { "metal.many", "%", "HOW MANY OF ITS HITS PLAY", 0, 100, 100, 0, 1 + T_LPIPE, 0, 70 },
    { "air.tone", "%", "HOW FAR THE LONG SOUND IS OPEN", 0, 100, 50, 0, 1 + T_LAIR, 0, 70 },
    { "kick.length", "%", "HOW LONG THE KICK LASTS", 0, 100, 50, 0, 1 + T_LKICK, 0, 70 },
    { "kick.drive", "%", "HOW HARD THE KICK IS PUSHED", 0, 100, 50, 0, 1 + T_LKICK, 0, 70 },
    { "kick.tune", "%", "THE NOTE THE KICK LANDS ON", 0, 100, 50, 0, 1 + T_LKICK, 0, 70 },
    { "room", "%", "HOW MUCH ROOM AND ECHO IS ROUND IT ALL", 0, 100, 42, 0, 0, 0, 0 },
    { "echo", "%", "HOW MUCH OF THE ECHO COMES ROUND AGAIN", 0, 100, 60, 0, 1 + T_ROOM, 0, 60 },
    { "kick.level", "%", "HOW LOUD THE KICK IS", 0, 100, 70, 0, 0, 0, 0 },
    { "low.level", "%", "HOW LOUD THE LOW SOUND IS", 0, 100, 70, 0, 0, 0, 0 },
    { "hats.level", "%", "HOW LOUD THE HATS ARE", 0, 100, 70, 0, 0, 0, 0 },
    { "voice.level", "%", "HOW LOUD THE VOICE IS", 0, 100, 70, 0, 0, 0, 0 },
    { "metal.level", "%", "HOW LOUD THE METAL IS", 0, 100, 60, 0, 0, 0, 0 },
    { "air.level", "%", "HOW LOUD THE LONG SOUND IS", 0, 100, 60, 0, 0, 0, 0 },
    { "tempo", "BPM", "HOW FAST THE GROOVE IS.  LOOPS KEEP THEIR OWN SPEED", 70, 140, 116, 0, 0, 0, 0 },
    { "key", "ST", "ALL BUT THE KICK, HIGHER OR LOWER", -7, 7, 0, 0, 0, 0, 0 },
    { "groove", "", "WHICH SOUNDS AND PATTERNS PLAY UNDER THE PANES", 1, QT_GROOVES, 1, 0, 0, 0, 0 },
    { "at.once", "", "HOW MANY PLAY OVER THE KICK.  5: ALL, AS IT USED TO BE", 1, 5, 3, 0, 0, 0, 0 },
};

const qt_speed QT_SPEED[QT_SPEEDS] = { { 1, 16 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 1, 2 }, { 2, 3 }, { 1, 1 }, { 3, 2 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 8, 1 } };

const qt_thing QT_THING[QT_THINGS] = {
    { "LID", T_LID, T_RING }, { "LOW", T_LTONE, T_LPUSH }, { "HATS", T_HTONE, T_HLEN }, { "HAT PATTERN", T_HTURN, T_HMANY },
    { "VOICE", T_VNOTE, T_VLEN }, { "VOICE PATTERN", T_VTURN, T_VMANY }, { "METAL", T_PTONE, T_PRING }, { "AIR", T_ATONE, T_LAIR },
    { "ROOM", T_ROOM, T_AGAIN }, { "KICK", T_KLEN, T_KDRIVE }, { "LOW, HOW LOUD", T_LTONE, T_LLOW }, { "HATS / VOICE", T_LHATS, T_LVOICE },
    { "METAL, HOW MUCH", T_PMANY, T_LPIPE }, { "METAL / AIR", T_LPIPE, T_LAIR },
};

const qt_groove QT_GROOVE[QT_GROOVES] = {
    { "LOW TIDE", { "RED LINE", "DROWNED", "BRUSH", "DRIP", "MAIN PIPE", "GARBAGE BAGS" },
      { "FOUR", "BY THE BEAT", "GHOSTS", "DRIPPING 11", "KNOCK 14", "SLOW TURN" }, 116 },
    { "ONE LINE", { "WAREHOUSE", "ONE LINE", "SHAKER", "WET DOT", "LOCKER", "THE AC" },
      { "FOUR", "SWEATBOX 2", "OFF BEATS", "THREE NOTES", "THIRTEEN", "ALL OF IT" }, 122 },
    { "LIMPING", { "NIGHT WALK", "THE STONES", "DOT", "LOCKED BELL", "BIG DUCT", "REACH" },
      { "LIMP", "SHADOW", "SEVEN OF 16", "SEVEN ROUND", "KNOCK 14", "ANSWER" }, 104 },
    { "RUBBER", { "SHYPHT", "LATEX", "RIM", "TABLA", "SPRINKLER", "SPECKS" },
      { "DEMBOW", "STRETCHED", "ELEVEN", "SKIN", "SIX", "ALL OF IT" }, 98 },
    { "STRAIGHT", { "HEARTBEAT", "HUM", "SURFACE", "PIP", "BUZZ", "LONG NOTES" },
      { "FOUR", "HELD, MOVING", "EVERY 16TH", "FOUR IN A ROW", "SINE WALL 7", "SLOW TURN" }, 124 },
    { "FAR OFF", { "SIMMER", "UNDERTOW", "INSECTS", "FAR SONG", "MAIN PIPE", "BOWED" },
      { "HALF TIME", "HELD", "FIVE", "CALLING", "ONCE", "SLOW TURN" }, 84 },
};

/* the prop of a voice that is its TONE, its PUSH, its LENGTH (-1: it has none), and how far each goes from where the cut has it, octaves.
 * In the middle a value is the cut's own: every groove comes as its sounds were made. No two of a voice may be the same prop: the one
 * written last is then the only one heard */
static const struct { int8_t tone, push, len; } PROP[KV_N] = {
    [KV_KICK] = { -1, KK_DRIVE, KK_LENGTH }, [KV_BASS] = { KB_TONE, KB_DRIVE, KB_LENGTH }, [KV_RUBBER] = { KR_CUT, KR_OPENS, KR_LENGTH },
    [KV_MURK] = { KM_OPENS, KM_DRIVE, KM_LENGTH }, [KV_RUMBLE] = { KU_TONE, KU_GRIT, KU_BACK }, [KV_GRAIN] = { KG_TONE, KG_NARROW, KG_LENGTH },
    [KV_PING] = { -1, KP_METAL, KP_LENGTH }, [KV_DRIP] = { KD_TONE, KD_RESO, KD_LENGTH }, [KV_METAL] = { KT_WITH, KT_RATTLE, KT_RING },
    [KV_BUZZ] = { KZ_TONE, KZ_HOLD, KZ_LENGTH }, [KV_HUM] = { KH_OCTAVE, KH_DRIVE, KH_LENGTH }, [KV_WALL] = { 0, 6, 3 },
    [KV_STRINGS] = { 2, 3, 7 }, [KV_HISS] = { 0, 5, 1 },
};
static const int8_t SCALE[11] = { -12, -9, -7, -5, -2, 0, 3, 5, 7, 10, 12 };   /* the voice's notes: a minor five, over where it was */

/* A prop that ends before the octaves do has them squeezed into what there is, so that no part of a pane does nothing. A cut that is at
 * its prop's lowest has nothing under its middle (a drive that is off): in a pane it goes from there up over the whole way */
static float near_cut(const sk_core *c, int lane, int p, int prop, float v, float oct)
{
    int cut = c->b.lane[lane].next;
    const k_prop *q;
    float at, lo, hi, far;
    if (cut < 0 || prop < 0)
        return 0.0f;
    q = &K_VOICE[K_CUT[cut].voice].prop[prop];
    at = (float)K_CUT[cut].v[prop];
    lo = (float)q->lo;
    hi = (float)q->hi;
    if (at <= 0.0f)
        return p_clamp(at, lo, hi);
    far = p_exp2(oct);
    hi = hi < at * far ? hi : at * far;
    lo = lo > at / far ? lo : at / far;
    if (at <= (float)q->lo && c->moved[p])
        return at + (hi - at) * (p_exp2(0.01f * v * oct) - 1.0f) / (far - 1.0f);
    if (v >= 50.0f)
        return at + (hi - at) * (p_exp2(0.02f * (v - 50.0f) * oct) - 1.0f) / (far - 1.0f);
    return at - (at - lo) * (1.0f - p_exp2(0.02f * (v - 50.0f) * oct)) / (1.0f - 1.0f / far);
}

static int note_of(float v) { int i = (int)(0.1f * v + 0.5f); return SCALE[i < 0 ? 0 : i > 10 ? 10 : i]; }
static float metal_of(float v) { return 0.24f * (v - 50.0f); }   /* an octave down, an octave up */
static float level_of(float v) { v *= 1.0f / 70.0f; return v * v; }
static float lid_of(float v) { return 130.0f * p_exp2(0.066f * v); }   /* 130 Hz .. 12.6 kHz */

/* which lane and prop a value is, or -1 */
static int prop_of(const sk_core *c, int p, int *lane, float *oct)
{
    int cut, vo;
    *lane = p <= T_LPUSH ? KL_LOW : p <= T_HTURN ? KL_DUST : p <= T_VTURN ? KL_VOICE : p <= T_PMANY ? KL_METAL : p == T_ATONE ? KL_AIR : KL_FLOOR;
    cut = c->b.lane[*lane].next;
    vo = cut < 0 ? 0 : K_CUT[cut].voice;
    *oct = 2.0f;
    switch (p) {
    case T_LTONE: case T_HTONE: case T_PTONE: return PROP[vo].tone;
    case T_ATONE: *oct = 2.4f; return vo == KV_HUM ? KH_DRIVE : PROP[vo].tone;   /* (the long one has no octave in it to bring out) */
    case T_LPUSH: *oct = 1.8f; return PROP[vo].push;
    case T_KDRIVE: return PROP[vo].push;
    case T_HLEN: case T_VLEN: case T_PRING: return PROP[vo].len;
    case T_KLEN: *oct = 1.6f; return PROP[vo].len;
    case T_KTUNE: *oct = 0.5f; return KK_REST;
    default: return -1;
    }
}

int qt_lane(int p)
{
    if (p >= T_LKICK && p <= T_LAIR)
        return p - T_LKICK;
    return p < T_LTONE || p > T_KTUNE ? -1 : p <= T_LPUSH ? KL_LOW : p <= T_HTURN ? KL_DUST : p <= T_VTURN ? KL_VOICE : p <= T_PMANY ? KL_METAL : p == T_ATONE ? KL_AIR : KL_FLOOR;
}

static void apply(sk_core *c)            /* the values into the band */
{
    static const float UP[KL_N] = { 0.88f, 0.95f, 2.3f, 1.9f, 2.8f, 1.2f };   /* what the panes move has to be heard to move: the small sounds come forward */
    static const uint8_t MANY[3][3] = { { KL_DUST, T_HMANY, T_HTURN }, { KL_VOICE, T_VMANY, T_VTURN }, { KL_METAL, T_PMANY, 0 } };
    k_band *b = &c->b;
    int p, l, k;
    float oct;
    for (p = T_LTONE; p <= T_KTUNE; p++)
        if ((k = prop_of(c, p, &l, &oct)) >= 0 && b->lane[l].next >= 0)
            b->lane[l].v[k] = near_cut(c, l, p, k, c->v[p], oct);
    l = b->lane[KL_VOICE].next;
    if (l >= 0)                          /* (TUNE is the first prop of both the voices it can be) */
        b->lane[KL_VOICE].v[0] = (float)(K_CUT[l].v[0] + note_of(c->v[T_VNOTE]));
    l = b->lane[KL_METAL].next;
    if (l >= 0 && K_CUT[l].voice == KV_METAL)   /* (what it is hit with is hardly heard alone: it goes up and down too) */
        b->lane[KL_METAL].v[KT_TUNE] = metal_of(c->v[T_PTONE]);
    l = b->lane[KL_DUST].next;
    if (l >= 0 && K_CUT[l].voice == KV_PING)   /* (a struck sine has no filter: its tone is its note) */
        b->lane[KL_DUST].v[0] = (float)K_CUT[l].v[0] + metal_of(c->v[T_HTONE]);
    l = b->lane[KL_LOW].next;
    if (l >= 0 && K_CUT[l].voice == KV_HUM)   /* (sines: open is the fifth and the octave over them, shut is the root alone) */
        b->lane[KL_LOW].v[KH_FIFTH] = near_cut(c, KL_LOW, T_LTONE, KH_FIFTH, c->v[T_LTONE], 2.0f);
    for (p = 0; p < 3; p++) {
        b->lane[MANY[p][0]].how.trim = 1.0f - 0.01f * c->v[MANY[p][1]];
        if (MANY[p][2])
            b->lane[MANY[p][0]].how.turn = (int)(c->v[MANY[p][2]] + 0.5f);
    }
    for (l = 0; l < KL_N; l++)
        b->lane[l].level = UP[l] * level_of(c->v[T_LKICK + l]) * c->rest.g[l];
    b->lid = lid_of(c->v[T_LID]);
    b->lid_q = 0.6f * p_exp2(0.03f * c->v[T_RING]);   /* .. 4.8 */
    b->room = 0.01f * c->v[T_ROOM];
    b->again = (float)(int)(0.85f * c->v[T_AGAIN]) * 0.01f;   /* (in steps: its corner is worked out again at each) */
}

static void wear(sk_core *c, int g)      /* a groove */
{
    int l;
    c->groove = (int8_t)g;
    for (l = 0; l < KL_N; l++)
        k_band_put(&c->b, l, k_cut_at(QT_GROOVE[g].cut[l]), k_phrase_at(QT_GROOVE[g].phrase[l]));
}

/* ------------------------------------------------------------------- takes --- */
static float tape_at(const qt_pt *t, int i, int axis) { return (float)(axis ? t[i].y : t[i].x) * (1.0f / (float)QT_FULL); }

static float raw(const sk_core *c, const qt_pane *q, int pane, uint32_t pos, int axis)   /* the hand, between two points; its end leans into its start */
{
    const qt_pt *t = c->tape[pane][q->side & 1];
    int len = q->len[q->side & 1], i = (int)(pos >> QT_FRAC), j, w = len / 6 > 24 ? 24 : len / 6;
    float f = (float)(pos & ((1u << QT_FRAC) - 1u)) * (1.0f / (float)(1u << QT_FRAC)), y, s;
    i = i >= len ? len - 1 : i;
    j = i + 1 < len ? i + 1 : i;
    y = k_mix(tape_at(t, i, axis), tape_at(t, j, axis), f);
    if (q->way < QT_BOTH && w && i >= len - w) {
        s = ((float)(i - (len - w)) + f) / (float)w;
        s = s > 1.0f ? 1.0f : s;
        y = k_mix(y, tape_at(t, 0, axis), s * s * (3.0f - 2.0f * s));
    }
    return y;
}

void qt_point(const sk_core *c, int pane, uint32_t pos, float *x, float *y)
{
    const qt_pane *q = &c->p[pane & 3];
    int a;
    for (a = 0; a < 2; a++) {
        float m = q->mid[q->side & 1][a], v = m + 0.01f * (float)q->size * (raw(c, q, pane & 3, pos, a) - m) + q->off[a];
        *(a ? y : x) = p_clamp(v, 0.0f, 1.0f);
    }
}

static float bar(const sk_core *c) { return P_SR * 240.0f / c->v[T_TEMPO]; }

static float pass(const sk_core *c, const qt_pane *q)   /* one time round, samples */
{
    const qt_speed *s = &QT_SPEED[q->speed];
    float n = (float)q->len[q->side & 1] * (float)QT_POINT * (float)s->den / (float)s->num * (q->way == QT_BOTH ? 2.0f : 1.0f), b;
    if (c->fit) {
        b = (float)(int)(n / bar(c) + 0.5f);
        n = (b < 1.0f ? 1.0f : b) * bar(c);
    }
    return n;
}

float qt_lasts(const sk_core *c, int pane)
{
    const qt_pane *q = &c->p[pane & 3];
    return q->loop ? pass(c, q) / P_SR : 0.0f;
}

static uint32_t whole(const qt_pane *q) { return (uint32_t)q->len[q->side & 1] << QT_FRAC; }

static void from_top(sk_core *c, qt_pane *q)
{
    q->back = 0;
    q->seg = q->way == QT_JUMPS ? (uint8_t)(p_rnd(&c->dice) >> 13 & 7u) : 0;
    q->pos = q->way == QT_BACK ? whole(q) - 1u : q->way == QT_JUMPS ? whole(q) / 8u * q->seg : 0u;
}

static void go_on(sk_core *c, qt_pane *q)   /* one look further */
{
    uint32_t all = whole(q), by;
    if (!all)
        return;
    by = (uint32_t)((float)all * (q->way == QT_BOTH ? 2.0f : 1.0f) * (float)QT_CTL / pass(c, q));
    by = by >= all ? all - 1u : by;
    if (q->at >= 0) {
        q->pos = all / 16u * (uint32_t)q->at;
        return;
    }
    if (q->held)
        return;
    if (q->way == QT_BACK || (q->way == QT_BOTH && q->back)) {
        if (q->pos >= by)
            q->pos -= by;
        else if (q->way == QT_BOTH) {
            q->pos = by - q->pos;
            q->back = 0;
        } else
            q->pos += all - by;
    } else if (q->way == QT_JUMPS) {
        uint32_t eighth = all / 8u;
        q->pos += by;
        if (q->pos >= eighth * (q->seg + 1u) || q->pos < eighth * q->seg) {
            q->seg = (uint8_t)((q->seg + 1u + (p_rnd(&c->dice) >> 11) % 7u) & 7u);   /* (never the same one twice) */
            q->pos = eighth * q->seg;
        }
    } else {
        q->pos += by;
        if (q->pos >= all) {
            q->back = q->way == QT_BOTH;
            q->pos = q->way == QT_BOTH ? all - 1u - (q->pos - all) : q->pos - all;
        }
    }
}

static void taped(sk_core *c, int pane, int side, int n)   /* what was put on that side is a take: its middle, and it goes round */
{
    qt_pane *q = &c->p[pane];
    int i, a;
    for (a = 0; a < 2; a++) {
        float lo = 1.0f, hi = 0.0f;
        for (i = 0; i < n; i++) {
            float x = tape_at(c->tape[pane][side], i, a);
            lo = x < lo ? x : lo;
            hi = x > hi ? x : hi;
        }
        q->mid[side][a] = 0.5f * (lo + hi);
        q->off[a] = 0.0f;
    }
    q->len[side] = (uint16_t)n;
    q->side = (uint8_t)side;
    q->loop = 1;
    q->held = 0;
    q->at = -1;
    from_top(c, q);
}

static void rec_end(sk_core *c)
{
    int i, n = c->rec_n, was = c->rec;
    c->rec = 0;
    if (was != 2)
        return;
    for (i = 0; i < QT_PANES; i++) {
        qt_pane *q = &c->p[i];
        q->had = 0;                      /* (every pane's other side was recorded over) */
        if (!(c->touched >> i & 1u) || n < QT_LEAST)
            continue;
        q->had = q->len[q->side & 1] ? 3 : 1;   /* 1: it had none before; 3: it had one */
        taped(c, i, !q->side, n);
    }
}

static void let_go(qt_pane *q)           /* the dot stays where it is, and is the hand's */
{
    int a;
    for (a = 0; a < 2; a++)
        q->hand[a] = q->now[a];
    q->loop = 0;
}

static void throw_one(sk_core *c, int pane)   /* a take nobody made: a hand that goes somewhere, waits, goes on */
{
    qt_pane *q = &c->p[pane];
    int side = !q->side, n = 0, max = 110 + (int)(p_rndf(&c->dice) * 130.0f), i;
    float at[2], from[2], to[2];
    at[0] = q->now[0]; at[1] = q->now[1];
    while (n < max) {
        int go = 6 + (int)(p_rndf(&c->dice) * 16.0f), stay = (int)(p_rndf(&c->dice) * 14.0f), both = (int)(p_rndf(&c->dice) * 3.0f);
        for (i = 0; i < 2; i++) {        /* one knob, the other, or the two */
            from[i] = at[i];
            to[i] = both == 2 || both == i ? 0.08f + 0.84f * p_rndf(&c->dice) : at[i];
        }
        for (i = 0; i < go + stay && n < max; i++, n++) {
            float t = i < go ? (float)i / (float)go : 1.0f;
            t = t * t * (3.0f - 2.0f * t);
            at[0] = k_mix(from[0], to[0], t);
            at[1] = k_mix(from[1], to[1], t);
            c->tape[pane][side][n].x = (int16_t)(at[0] * (float)QT_FULL);
            c->tape[pane][side][n].y = (int16_t)(at[1] * (float)QT_FULL);
        }
    }
    q->had = q->loop ? 3 : 1;
    taped(c, pane, side, n);
}

void qt_stretch(sk_core *c, int pane, const qt_pt *pt, int m, int n)
{
    int i, j;
    float at, f;
    if (n < QT_LEAST || n > QT_MAX || m < 2)
        return;
    for (i = 0; i < n; i++) {
        at = (float)i * (float)(m - 1) / (float)(n - 1);
        j = (int)at;
        j = j > m - 2 ? m - 2 : j;
        f = at - (float)j;
        c->tape[pane][0][i].x = (int16_t)k_mix((float)pt[j].x, (float)pt[j + 1].x, f);
        c->tape[pane][0][i].y = (int16_t)k_mix((float)pt[j].y, (float)pt[j + 1].y, f);
    }
    taped(c, pane, 0, n);
    c->p[pane].had = 0;
}

/* ------------------------------------------------------------------ panes --- */
static float place(int p, float v) { return p_clamp((v - (float)SK_PAR[p].lo) / (float)(SK_PAR[p].hi - SK_PAR[p].lo), 0.0f, 1.0f); }

static void whose(sk_core *c)            /* which panes have which values */
{
    int i;
    for (i = 0; i < SK_DEEP; i++)
        c->moved[i] = 0;
    for (i = 0; i < 2 * QT_PANES; i++)
        c->moved[c->p[i / 2].what[i & 1]] |= (uint8_t)(1u << (i / 2));
}

static void turn(sk_core *c, int pane, int a, float by)
{
    qt_pane *q = &c->p[pane];
    if (by != 0.0f && qt_lane(q->what[a]) > 0)
        k_rest_touch(&c->rest, qt_lane(q->what[a]));   /* a hand is on it: it is there */
    if (c->rec == 1) {
        c->rec_n = 0;
        c->touched = 0;
        c->rec = 2;
        c->look = 0;
    }
    if (c->rec == 2) {                   /* from here on the hand has it */
        if (q->loop)
            let_go(q);
        c->touched |= (uint8_t)(1u << pane);
    }
    if (q->loop) {                       /* the whole loop goes along, as far as its middle can */
        float m = q->mid[q->side & 1][a];
        q->off[a] = p_clamp(q->off[a] + by, -m, 1.0f - m);
    } else
        q->hand[a] = p_clamp(q->hand[a] + by, 0.0f, 1.0f);
}

static void look(sk_core *c)             /* every QT_CTL samples */
{
    int i, a, p;
    float sum[SK_DEEP], x[2];
    uint8_t n[SK_DEEP];
    for (i = 0; i < SK_DEEP; i++) {
        *(volatile float *)&sum[i] = 0.0f;
        *(volatile uint8_t *)&n[i] = 0;
    }
    for (i = 0; i < QT_PANES; i++) {
        qt_pane *q = &c->p[i];
        float k = 1.0f - p_fall(0.03f * p_exp2(0.065f * (float)q->smooth) / (float)QT_CTL);   /* 30 ms .. 2.7 s */
        if (q->loop) {
            if (!c->stopped)
                go_on(c, q);
            qt_point(c, i, q->pos, &x[0], &x[1]);
        } else {
            x[0] = q->hand[0];
            x[1] = q->hand[1];
            k = 1.0f - p_fall(0.03f / (float)QT_CTL);
        }
        for (a = 0; a < 2; a++) {
            q->now[a] += k * (x[a] - q->now[a]);
            p = q->what[a];
            sum[p] += (float)SK_PAR[p].lo + (float)(SK_PAR[p].hi - SK_PAR[p].lo) * q->now[a];
            n[p]++;
        }
    }
    if (c->rec == 2 && c->look++ % QT_EVERY == 0) {
        for (i = 0; i < QT_PANES; i++) {
            qt_pane *q = &c->p[i];
            qt_pt *t = &c->tape[i][!q->side][c->rec_n];
            t->x = (int16_t)((q->loop ? q->now[0] : q->hand[0]) * (float)QT_FULL);
            t->y = (int16_t)((q->loop ? q->now[1] : q->hand[1]) * (float)QT_FULL);
        }
        if (++c->rec_n >= QT_MAX)
            rec_end(c);                  /* the tape is full: it goes round */
    }
    for (p = 0; p < SK_DEEP; p++) {
        if (n[p])                        /* two panes on one value: halfway */
            c->want[p] = c->v[p] = sum[p] / (float)n[p];
        else
            c->v[p] += (p >= T_TEMPO ? 1.0f : 0.12f) * (c->want[p] - c->v[p]);
    }
    if ((int)c->v[T_GROOVE] - 1 != c->groove)
        wear(c, (int)c->v[T_GROOVE] - 1);
    c->b.bpm = c->v[T_TEMPO];
    c->b.key = c->v[T_KEY];
    apply(c);
}

void qt_hand(sk_core *c, int pane)
{
    int a, l;
    for (a = 0; a < 2; a++)
        if (c->b.step && (l = qt_lane(c->p[pane & 3].what[a])) > 0)
            k_rest_touch(&c->rest, l);
}

void qt_do(sk_core *c, sk_cmd what, int a, int b)
{
    qt_pane *q = &c->p[a & 3];
    int i;
    if (what == Q_DICE || what == Q_HOLD || (what == Q_AT && b >= 0) || what == Q_WAY || what == Q_SIZE || what == Q_SMOOTH)
        qt_hand(c, a);                   /* (not SPEED: the phone's page turns all four at once) */
    switch (what) {
    case Q_TURN: turn(c, a >> 1 & 3, a & 1, 0.01f * (float)b); break;
    case Q_REC:
        if (!a)
            rec_end(c);
        else if (!c->rec)
            c->rec = 1;
        break;
    case Q_UNDO:                         /* each pane of the last take, to what it did before; again: and back */
        for (i = 0; i < QT_PANES && c->rec != 2; i++) {
            q = &c->p[i];
            if (!q->had)
                continue;
            if (q->had == 3) {
                q->side = !q->side;
                q->loop = 1;
                q->off[0] = q->off[1] = 0.0f;
                from_top(c, q);
            } else if (q->loop)
                let_go(q);
            else {
                q->loop = 1;
                from_top(c, q);
            }
        }
        break;
    case Q_ERASE:
        if (q->loop)
            let_go(q);
        for (i = 0; i < QT_PANES; i++)
            c->p[i].had = &c->p[i] == q;   /* (1: UNDO makes it go round again) */
        break;
    case Q_DICE:
        if (c->rec == 2)
            break;
        for (i = 0; i < QT_PANES; i++)
            c->p[i].had = 0;
        throw_one(c, a & 3);
        break;
    case Q_HOLD: q->held = (uint8_t)(b != 0); break;
    case Q_AT:
        q->at = (int8_t)b;
        if (b >= 0 && q->loop)
            q->seg = (uint8_t)(b / 2);
        break;
    case Q_TOP: c->top = 1; break;
    case Q_SPEED: q->speed = (uint8_t)(b < 0 ? 0 : b >= QT_SPEEDS ? QT_SPEEDS - 1 : b); break;
    case Q_WAY:
        q->way = (uint8_t)(b & 3);
        q->back = 0;
        q->seg = (uint8_t)(whole(q) ? q->pos / (whole(q) / 8u + 1u) : 0u);
        break;
    case Q_SIZE: q->size = (uint8_t)b; break;
    case Q_SMOOTH: q->smooth = (uint8_t)b; break;
    case Q_WHAT:
        q = &c->p[a >> 1 & 3];
        if (b < 0 || b >= QT_PANED)
            break;
        q->what[a & 1] = (uint8_t)b;
        if (!q->loop)                    /* a still dot goes to where that value is: nothing jumps */
            q->hand[a & 1] = q->now[a & 1] = place(b, c->want[b]);
        qt_hand(c, a >> 1);
        whose(c);
        break;
    case Q_FIT: c->fit = (uint8_t)(a != 0); break;
    case Q_STOP: c->stopped = (uint8_t)(a != 0); break;
    case Q_DIAL: sk_deep(c, a, b); break;   /* value a to b, not a turn */
    case Q_CMDS: break;
    }
}

void qt_still(sk_core *c)
{
    int i;
    for (i = 0; i < QT_PANES; i++)
        if (c->p[i].loop) {
            c->p[i].loop = 0;
            c->p[i].hand[0] = c->p[i].now[0] = place(c->p[i].what[0], (float)SK_PAR[c->p[i].what[0]].def);
            c->p[i].hand[1] = c->p[i].now[1] = place(c->p[i].what[1], (float)SK_PAR[c->p[i].what[1]].def);
        }
    c->want[T_MANY] = c->v[T_MANY] = 5.0f;   /* all of them there: each value is heard */
}

int qt_shows(const sk_core *c, int p, float v, const char **unit, int *dec)
{
    int lane, k;
    float oct;
    *dec = 0;
    *unit = SK_PAR[p].unit;
    if (p == T_LID) {
        *unit = "HZ";
        return (int)lid_of(v);
    }
    if (p == T_VNOTE) {
        *unit = "ST";
        return note_of(v);
    }
    if ((p == T_PTONE && c->b.lane[KL_METAL].next >= 0 && K_CUT[c->b.lane[KL_METAL].next].voice == KV_METAL) ||
        (p == T_HTONE && c->b.lane[KL_DUST].next >= 0 && K_CUT[c->b.lane[KL_DUST].next].voice == KV_PING)) {
        *unit = "ST";
        return (int)metal_of(v);
    }
    if (p >= T_LTONE && p <= T_KTUNE && (k = prop_of(c, p, &lane, &oct)) >= 0 && c->b.lane[lane].next >= 0) {
        const k_prop *q = &K_VOICE[K_CUT[c->b.lane[lane].next].voice].prop[k];
        *unit = q->unit;
        *dec = q->dec;
        return (int)(near_cut(c, lane, p, k, v, oct) + 0.5f);
    }
    return (int)(v + 0.5f);
}

/* -------------------------------------------------------------- the sketch --- */
void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    static const uint8_t FIRST[QT_PANES] = { 0, 1, 2, 4 };
    int i, a;
    sk_zero(c, sizeof *c);
    k_band_init(&c->b, mem);
    k_rest_init(&c->rest, KL_N, KL_LOW, 1u << KL_LOW | 1u << KL_DUST, seed);
    p_rng_seed(&c->dice, seed * 2654435761u);
    for (i = 0; i < 16; i++)
        p_rnd(&c->dice);
    c->gain = 1.0f;
    for (i = 0; i < SK_DEEP; i++)
        c->v[i] = c->want[i] = (float)SK_PAR[i].def;
    wear(c, 0);
    for (i = 0; i < QT_PANES; i++) {
        qt_pane *q = &c->p[i];
        q->what[0] = QT_THING[FIRST[i]].x;
        q->what[1] = QT_THING[FIRST[i]].y;
        q->speed = QT_QUARTER;
        q->size = 100;
        q->smooth = 10;
        q->at = -1;
        for (a = 0; a < 2; a++)
            q->hand[a] = q->now[a] = place(q->what[a], c->v[q->what[a]]);
    }
    whose(c);
    throw_one(c, 2);                     /* the two below go round by themselves from the start, to show what it does */
    throw_one(c, 3);
    c->p[2].had = c->p[3].had = 0;
    apply(c);
}

void sk_set(sk_core *c, int k, float v)
{
    qt_pane *q = &c->p[k >> 1 & 1];
    if (v == q->hand[k & 1] && !q->loop)
        return;
    turn(c, k >> 1 & 1, k & 1, v - (q->loop ? q->mid[q->side & 1][k & 1] + q->off[k & 1] : q->hand[k & 1]));
}

void sk_deep(sk_core *c, int p, int v)
{
    int i;
    if (p < 0 || p >= SK_DEEP)
        return;
    v = v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
    if (c->b.step && qt_lane(p) > 0 && (float)v != c->want[p])
        k_rest_touch(&c->rest, qt_lane(p));
    c->want[p] = (float)v;
    for (i = 0; i < 2 * QT_PANES; i++)
        if (c->p[i / 2].what[i & 1] == p) {
            qt_pane *q = &c->p[i / 2];
            float to = place(p, (float)v);
            if (q->loop)
                q->off[i & 1] = to - q->mid[q->side & 1][i & 1];
            else
                q->hand[i & 1] = to;
        }
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->b.at >= K_TICK) {
            if (c->ctl++ % (QT_CTL / K_TICK) == 0)
                look(c);
            if (!c->stopped || c->gain > 0.001f) {
                uint32_t was = c->b.step;
                if (c->b.due < 1.0f && !(was & 15u)) {   /* a bar starts on this tick: who plays it */
                    unsigned back = k_rest_bar(&c->rest, (int)c->v[T_MANY], 0u);
                    int l;
                    apply(c);
                    for (l = 0; l < KL_N; l++)
                        if (was && back >> l & 1u)
                            c->b.lane[l].now = c->b.lane[l].level;
                }
                k_rest_run(&c->rest, (float)K_TICK * c->b.bpm / (P_SR * 240.0f));
                k_band_tick(&c->b);
                if (c->top && c->b.step != was && !(was & 15u)) {
                    int p;
                    c->top = 0;
                    for (p = 0; p < QT_PANES; p++)
                        from_top(c, &c->p[p]);
                }
            }
            c->b.at = 0;
        }
        c->gain += 0.0006f * ((c->stopped ? 0.0f : 1.0f) - c->gain);
        lr[2 * i] = c->gain * c->b.out[2 * c->b.at];
        lr[2 * i + 1] = c->gain * c->b.out[2 * c->b.at + 1];
        c->b.at++;
    }
}

int sk_step(const sk_core *c) { return c->stopped ? -1 : k_band_step(&c->b); }
