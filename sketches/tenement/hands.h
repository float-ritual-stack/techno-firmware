/* SPDX-License-Identifier: MPL-2.0 */
/* HANDS: a looper for what a person's hands did. Included by core.c. The FM-1, TENEMENT's phone page and the page
 * pocket/hands all play it (the pages with more room: TN_ROOMY, core.h); README.md there says how it plays.
 *
 *   the room       what GENERATIVE does by itself: TENEMENT's own
 *   the habit      loops of up to 16 bars, eight to a scene. A loop is layers. A layer is one thing a hand moved. A dial's is kept as how far it went from
 *                  where the dial stood, 32 points a bar: so it rides on whatever the room does under it. A held key's is a list of presses
 *   the hand       a finger on a dial or a key. It wins over both, for as long as it is there
 *
 * One loop goes round (NEXT: another may take its place); others go on under it (UNDER), or come once and leave (ONCE).
 * REC on: what a finger moves is written where the open loop is, from the moment it moves until it lets go; the rest of the loop goes on. REC off: a dial
 * with a layer is the hand's until it lets go; one without is simply turned.
 * A loop's speed stretches its dials. A press is not stretched: it is as long as it was, and lets go as near to its beat as it did, wherever that beat is
 * now. Sixteen bars of a door, and the kick is still gone for two beats, and back on the one.
 * What the hands did is written down all the time, REC or not, for hd_grab: the last bars become a loop after the fact.
 * MUTATE only changes how a loop is read, never what is written; KEEP writes it, hd_last writes the time round before this one into a loop of its own.
 * AMOUNT, CHANCE and the holes only change how much of a loop is heard over the preset (hd_room): what is written stays. With REC on the open one is whole.
 * Where a loop is, is worked out from the 16th it began at, never counted up: so it can't drift from the band, whatever the block size.
 * Nothing here draws from the core's dice. */
#ifndef TN_HANDS_H
#define TN_HANDS_H

/* ------------------------------------------------------------ where it is --- */
static uint32_t hd_mod(int32_t a, uint32_t n) { int32_t r = a % (int32_t)n; return (uint32_t)(r < 0 ? r + (int32_t)n : r); }
static float hd_place(float v, float lo, float hi)   /* a dial's number, 0..1 on its way: a wide one by its own size, as the ear does */
{
    if (hi <= lo) return 0.0f;
    if (hi - lo > 400.0f) return lg2(1.0f + (v - lo) * (1.0f / 30.0f)) / lg2(1.0f + (hi - lo) * (1.0f / 30.0f));
    return (v - lo) / (hi - lo);
}
static float hd_value(float x, float lo, float hi)
{
    x = p_clamp(x, 0.0f, 1.0f);
    if (hi - lo > 400.0f) return p_clamp(lo + 30.0f * (p_exp2(x * lg2(1.0f + (hi - lo) * (1.0f / 30.0f))) - 1.0f), lo, hi);
    return lo + x * (hi - lo);
}
static int hd_len(const hd_loop *o) { return o->bars * HD_PT; }                      /* points */
static uint32_t hd_round(const hd_loop *o) { return (uint32_t)o->bars * 64u >> o->speed; }   /* 16ths the dials take to go round */
static float hd_speed(const hd_loop *o) { return o->speed == 0 ? 0.25f : o->speed == 1 ? 0.5f : o->speed == 2 ? 1.0f : 2.0f; }

/* ------------------------------------------------------ room for the preset --- */
/* A loop need not be there all the time, nor all of it. AMOUNT: how far of its way it moves what it moves. CHANCE: is it there for this bar, this beat, this
 * time round? Holes: the steps where it never is. Where it is not, the preset plays, as if there were no loop at all */
static int hd_whole(const hd_state *h, int l) { return (h->rec || h->erase) && l == h->s.cur; }   /* what is written is heard as it is written */
static uint32_t hd_step_of(const hd_loop *o, uint32_t rel)   /* the loop's own 16th, so many of the band's after it began */
{
    return (o->speed >= 2 ? rel << (o->speed - 2) : rel >> (2 - o->speed)) % (16u * o->bars);
}
static int hd_skips(const hd_nudge *g, uint32_t step) { return g->hole[step >> 4 & 15u] >> (step & 15u) & 1u; }
static int hd_there(const hd_state *h, int l, uint32_t rel, uint32_t step)   /* is it to be there: so many 16ths of the band's after it began, at that 16th of its own */
{
    const hd_nudge *g = &h->s.nudge[l];
    const uint32_t size = g->roll == HR_BEAT ? 4u : g->roll == HR_BAR ? 16u : hd_round(&h->s.loop[l]);
    if (hd_whole(h, l)) return 1;
    if (hd_skips(g, step)) return 0;
    return !g->miss || k_hash(h->play[l].begun + rel / size * size, (uint32_t)l, 341u) < 0.01f * (float)(100 - g->miss);
}
static void hd_room(hd_state *h, int l, int on, uint32_t rel, float by)   /* it comes and goes over a moment, longer where it is asked less often. by: 16ths since the last look */
{
    const hd_nudge *g = &h->s.nudge[l];
    const uint32_t step = (uint32_t)h->play[l].at >> 1;
    const float most = by / (!g->miss || g->roll == HR_BEAT ? 0.5f : g->roll == HR_BAR ? 1.0f : 4.0f), is = h->play[l].off;
    float to = hd_whole(h, l) ? 0.0f : hd_there(h, l, rel, step) ? 0.01f * (float)g->less : 1.0f;
#ifdef TN_ROOMY
    { const float gone = !hd_whole(h, l) && hd_skips(g, step) ? 1.0f : 0.0f, more = on && h->play[l].was ? by * 2.0f : 1.0f; h->gone[l] = gone > h->gone[l] ? (gone < h->gone[l] + more ? gone : h->gone[l] + more) : (gone > h->gone[l] - more ? gone : h->gone[l] - more); }
#endif
    if (on && h->play[l].was) to = to > is + most ? is + most : to < is - most ? is - most : to;
    h->play[l].off = to;
    h->play[l].was = (uint8_t)on;
}
#ifdef TN_ROOMY
#define FROM_NONE(h, l) ((h)->s.from[l].on = 0)
#define FROM_COPY(h, to, was) ((h)->s.from[to] = (h)->s.from[was])
#else
#define FROM_NONE(h, l) ((void)0)
#define FROM_COPY(h, to, was) ((void)0)
#endif
static void hd_full(hd_state *h, int l) { static const hd_nudge ALL; h->s.nudge[l] = ALL; FROM_NONE(h, l); }   /* there all the time, all of it */
static void hd_settle(hd_state *h, int l, int to, uint32_t from)   /* what CHANCE left out in the round that began so many 16ths after loop l did: holes in loop to, and it is asked no more */
{
    const hd_loop *o = &h->s.loop[l];
    uint16_t hole[HD_BARS];
    uint32_t i;
    if (hd_whole(h, l)) { if (to != l) hd_full(h, to); return; }   /* (REC was lit: it was all there) */
    if (!h->s.nudge[l].miss) return;
    for (i = 0; i < HD_BARS; i++) hole[i] = h->s.nudge[l].hole[i];
    for (i = 0; i < 16u * o->bars; i++)
        if (!hd_there(h, l, from + (o->speed >= 2 ? i >> (o->speed - 2) : i << (2 - o->speed)), i)) hole[i >> 4] = (uint16_t)(hole[i >> 4] | 1u << (i & 15u));
    for (i = 0; i < HD_BARS; i++) h->s.nudge[to].hole[i] = hole[i];
    h->s.nudge[to].miss = 0;
}
int hd_cell(int bars) { return bars <= 1 ? 1 : bars <= 2 ? 2 : bars <= 4 ? 4 : bars <= 8 ? 8 : 16; }
int hd_holes(const sk_core *c, int k)
{
    const hd_state *h = &c->hands;
    const int bars = h->s.loop[h->s.cur].bars, size = hd_cell(bars);
    int i, n = 0;
    if (k < 0 || k >= 16 * bars / size) return 0;
    for (i = k * size; i < (k + 1) * size; i++) n += h->s.nudge[h->s.cur].hole[i >> 4] >> (i & 15) & 1;
    return n == size ? 1 : n ? 2 : 0;
}
void hd_hole(sk_core *c, int from, int to, int on)
{
    hd_state *h = &c->hands;
    uint16_t *hole = h->s.nudge[h->s.cur].hole;
    for (from = lim(from, 0, 16 * HD_BARS); from < to && from < 16 * h->s.loop[h->s.cur].bars; from++)
        hole[from >> 4] = (uint16_t)(on ? hole[from >> 4] | 1u << (from & 15) : hole[from >> 4] & ~(1u << (from & 15)));
    h->rev++;
}

/* ------------------------------------------------------------- the points --- */
static int hd_page(hd_state *h)          /* a clean bar, + 1, or 0: there is none left */
{
    int i, j;
    for (i = 0; i < HD_PAGES; i++)
        if (!h->used[i]) {
            h->used[i] = 1;
            {
                volatile int8_t *pt = h->s.pt[i];   /* (volatile: no memset, which the device has not) */
                for (j = 0; j < HD_PT; j++) pt[j] = 0;
            }
            return i + 1;
        }
    h->full = 1;
    return 0;
}
static int hd_raw(const hd_state *h, const hd_layer *y, int i) { int g = y->page[i / HD_PT]; return g ? h->s.pt[g - 1][i % HD_PT] : 0; }
static void hd_put(hd_state *h, hd_layer *y, int i, int v)
{
    uint16_t *g = &y->page[i / HD_PT];
    if (!*g && (!v || !(*g = (uint16_t)hd_page(h)))) return;
    h->s.pt[*g - 1][i % HD_PT] = (int8_t)v;
}
static float hd_at(const hd_state *h, const hd_layer *y, float at, int n)   /* between two of them; at: any point, however far round */
{
    int i = (int)at, j;
    float f;
    i -= at < (float)i;
    f = at - (float)i;
    i = (int)hd_mod(i, (uint32_t)n);
    j = i + 1 < n ? i + 1 : 0;
    return (float)hd_raw(h, y, i) + f * (float)(hd_raw(h, y, j) - hd_raw(h, y, i));
}
static float hd_read(const hd_state *h, const hd_layer *y, float at, int n)   /* -1..1, as it was edited: later, rounder, more, less, upside down */
{
    float v;
    at -= (float)y->shift;
    if (y->smooth) {
        const float w = 0.25f * (float)y->smooth;
        int k;
        for (k = -4, v = 0.0f; k <= 4; k++)
            v += (float)(5 - (k < 0 ? -k : k)) * hd_at(h, y, at + w * (float)k, n);
        v *= 1.0f / 25.0f;
    } else
        v = hd_at(h, y, at, n);
    return p_clamp(v * (float)y->amount * (0.01f / 127.0f), -1.0f, 1.0f);
}
static int hd_int(float x) { x *= 127.0f; return lim((int)(x < 0.0f ? x - 0.5f : x + 0.5f), -127, 127); }
static void hd_write_tmp(hd_state *h, hd_layer *y, int n)
{
    int i;
    for (i = 0; i < n; i++) hd_put(h, y, i, h->tmp[i]);
}
static void hd_bake(hd_state *h, hd_layer *y)   /* its edits into its points: before a hand writes in it */
{
    int i, n = hd_len(&h->s.loop[y->loop]);
    if (y->amount == 100 && !y->shift && !y->smooth) return;
    for (i = 0; i < n; i++)
        h->tmp[i] = (int8_t)hd_int(hd_read(h, y, (float)i, n));
    hd_write_tmp(h, y, n);
    y->amount = 100; y->shift = 0; y->smooth = 0;
}

/* ------------------------------------------------------------ the presses --- */
static int hd_long(const hd_loop *o) { return 2 * (int)hd_round(o); }      /* points of the band's time a loop takes */
/* where a press is, now that the loop goes at another speed: its end's beat goes where that beat goes, and how far it was from it stays, and how long it was.
 * 0: the loop is too short for it now */
static int hd_tap_is(const hd_state *h, const hd_tap *q, int *a, int *n)
{
    const hd_layer *y = &h->s.layer[q->layer - 1];
    const hd_loop *o = &h->s.loop[y->loop];
    const int e = q->a + q->n, beat = (e + 4) / 8 * 8, off = e - beat, all = hd_long(o);
    const int to = q->speed >= o->speed ? beat << (q->speed - o->speed) : beat >> (o->speed - q->speed);
    const int from = q->speed >= o->speed ? q->a << (q->speed - o->speed) : q->a >> (o->speed - q->speed);
    if (from >= all) return 0;
    *n = q->n < all ? q->n : all;
    *a = to + off - *n + y->shift;
    return 1;
}
static int hd_tap_new(hd_state *h, int layer, int v, int a, int n)
{
    int i;
    for (i = 0; i < HD_TAPS; i++)
        if (!h->s.tap[i].layer) {
            hd_tap *q = &h->s.tap[i];
            q->layer = (uint8_t)(layer + 1); q->v = (uint8_t)v; q->speed = h->s.loop[h->s.layer[layer].loop].speed; q->spare = 0;
            q->a = (int16_t)a; q->n = (int16_t)n;
            h->heard[i] = 0; h->skip[i] = 0;
            return i;
        }
    h->full = 1;
    return -1;
}
static void hd_tap_clear(hd_state *h, int layer, int from, int to, int but)   /* what is pressed between two points goes, all of it: half a press is another press */
{
    int i, a, n;
    const int all = hd_long(&h->s.loop[h->s.layer[layer].loop]);
    for (i = 0; i < HD_TAPS; i++)
        if (i != but && h->s.tap[i].layer == layer + 1 && hd_tap_is(h, &h->s.tap[i], &a, &n)
            && ((int)hd_mod(from - a, (uint32_t)all) < n || (int)hd_mod(a - from, (uint32_t)all) < to - from))
            h->s.tap[i].layer = 0, h->rev++;
}

/* ------------------------------------------------------------- the layers --- */
/* the dial of the sound that plays there now, which a layer moves: its own; on another kind of voice the one that does the same (its TONE, its PUSH,
 * its LENGTH, its note), or is called the same. -1: it has none, and the layer sleeps until one comes that has */
static int hd_field_on(const hd_layer *y, int v)   /* on that kind of voice */
{
    int r, i;
    if (y->lane >= HD_BIG || y->f >= K_PROPS) return y->f;
    if (v == y->voice) return y->f;
    for (r = 0; r < 3; r++)
        if (ROLE[y->voice][r] == y->f) return ROLE[v][r];
    if (NOTE[y->voice] == y->f) return NOTE[v];
    for (i = 0; i < K_PROPS; i++)
        if (is_prop(v, i) && k_same(tn_prop_of(v, i)->label, tn_prop_of(y->voice, y->f)->label)) return i;
    return -1;
}
static int hd_field(const sk_core *c, const hd_layer *y) { return hd_field_on(y, y->lane < HD_BIG ? voice_of(tn_heard(c, y->lane)) : 0); }
#define HD_KNOB 128                      /* a knob's id, for a finger's: from here on */
static int hd_find(const sk_core *c, int loop, int lane, int f)
{
    int i;
    for (i = 0; i < HD_LAYERS; i++) {
        const hd_layer *y = &c->hands.s.layer[i];
        if (y->on && y->loop == loop && y->lane == lane && hd_field(c, y) == f) return i;
    }
    return -1;
}
static int hd_new(sk_core *c, int loop, int lane, int f)
{
    hd_state *h = &c->hands;
    int i, b;
    for (i = 0; i < HD_LAYERS; i++)
        if (!h->s.layer[i].on) {
            hd_layer *y = &h->s.layer[i];
            y->on = h->old ? 1 : 2; y->loop = (uint8_t)loop;   /* (1: recorded the old way, its dials turn others on: HS_OLD) */
            y->lane = (uint8_t)lane; y->f = (uint8_t)f;
            y->voice = (uint8_t)(lane < HD_BIG ? voice_of(tn_heard(c, lane)) : 0);
            y->lock = y->smooth = y->rest = 0;
            y->amount = 100; y->shift = 0;
            h->young[i] = 0;
            for (b = 0; b < HD_BARS; b++) y->page[b] = 0;
            return i;
        }
    h->full = 1;
    return -1;
}
static void hd_drop(hd_state *h, int i)
{
    int b;
    for (b = 0; b < HD_BARS; b++) {
        if (h->s.layer[i].page[b]) h->used[h->s.layer[i].page[b] - 1] = 0;
        h->s.layer[i].page[b] = 0;
    }
    h->s.layer[i].on = 0;
    for (b = 0; b < HD_TAPS; b++)
        if (h->s.tap[b].layer == i + 1) h->s.tap[b].layer = 0;
    for (b = 0; b < HG_N; b++)
        h->key[b].tap = -1;
    for (b = 0; b < HD_HANDS; b++)
        if (h->hand[b].layer == i) h->hand[b].layer = -1;
    h->full = 0;
}
static int hd_any(const hd_state *h, int loop)
{
    int i, n = 0;
    for (i = 0; i < HD_LAYERS; i++) n += h->s.layer[i].on && h->s.layer[i].loop == loop;
    for (i = 0; i < HD_SIGNS; i++) n += h->s.sign[i].on == loop + 1;
    return n;
}

static int hd_choice(const tn_sound *s, int f)   /* one of a few things, not a way from one end to the other: SHAPE, MOVES, a pattern's name, a habit */
{
    return f == F_SHAPE || f == F_TO || f == F_NAME || f == F_HABIT || (f < K_PROPS && tn_prop(s, f)->hi - tn_prop(s, f)->lo < 8);
}

/* ------------------------------------------------------------ the presets --- */
/* A preset pressed while REC is lit is a sign in the loop: from here on, that part of that sound is this, all of its values, until the next sign of its kind; and the
 * last one goes on over the loop's end until the first comes round. What the loops' dials and the hands do is on top of it. (Before, each value was a layer of its
 * own: rounded, so that no preset was itself any more, and gone at the loop's start) */
static int hd_part(int f) { return f < K_PROPS ? SG_VOICE : f <= F_FLOOR ? SG_ENV : f <= F_TO ? SG_LFO : f == F_TURN || f == F_LOOP || f == F_NAME ? SG_PHRASE : SG_N > SG_MIX ? SG_MIX : -1; }
static const uint32_t HD_PART[SG_N] = { 0xFFu, 15u << F_ATTACK, 15u << F_RATE, 1u << F_TURN | 1u << F_LOOP | 1u << F_NAME,
#ifdef TN_ROOMY
    1u << F_LEVEL | 1u << F_TRIM | 1u << F_NEAR | 1u << F_LATE | 1u << F_STUCK | 1u << F_HABIT | 1u << F_ECHO | 1u << F_ROOM
#endif
};
static const tn_sound *hd_sound(const sk_core *c, int l, const tn_sound *s, tn_sound *own);
#ifdef K_STEPS
#define HD_LINE_ON(to, of) tn_copy(&(to)->line, &(of)->line, sizeof (to)->line)
#else
#define HD_LINE_ON(to, of) ((void)0)
#endif
static int16_t *hd_in(hd_sign *q, int f)   /* where a sign has that field */
{
    return &q->v[f < K_PROPS ? f : f <= F_FLOOR ? f - F_ATTACK : f <= F_TO ? f - F_RATE : f == F_NAME ? 0 : f == F_TURN ? 1 : f == F_LOOP ? 2 : f == F_LEVEL ? 0 : f == F_TRIM ? 1 : f == F_NEAR ? 2 : f == F_LATE ? 3 : f == F_STUCK ? 4 : f == F_HABIT ? 5 : f == F_ECHO ? 6 : 7];
}
static void hd_sign_of(hd_sign *q, const tn_sound *t)   /* what that part of it is */
{
    int f;
    q->cut = q->part == SG_MIX ? 1 : t->cut;   /* (that one's: 1 it plays, 0 it does not) */
    for (f = 0; f < K_PROPS; f++) q->v[f] = 0;
    for (f = 0; f < F_N; f++) if (hd_part(f) == q->part) *hd_in(q, f) = *field((tn_sound *)(uintptr_t)t, f);
    if (q->part == SG_PHRASE) {
        q->v[3] = (int16_t)(t->add & 0xFFFFu); q->v[4] = (int16_t)(t->add >> 16);
        q->v[5] = (int16_t)(t->off & 0xFFFFu); q->v[6] = (int16_t)(t->off >> 16);
        HD_LINE_ON(q, t);
    }
}
static void hd_sign_on(const hd_sign *q, tn_sound *t, uint32_t but)   /* and onto it, but for some fields */
{
    int f;
    if (q->part == SG_VOICE && (but & HD_PART[SG_VOICE]) != HD_PART[SG_VOICE]) t->cut = q->cut;
    for (f = 0; f < F_N; f++) if (hd_part(f) == q->part && !(but >> f & 1u)) *field(t, f) = *hd_in((hd_sign *)(uintptr_t)q, f);
    if (q->part == SG_PHRASE && !(but >> F_NAME & 1u)) {
        t->add = (uint32_t)(uint16_t)q->v[3] | (uint32_t)(uint16_t)q->v[4] << 16;
        t->off = (uint32_t)(uint16_t)q->v[5] | (uint32_t)(uint16_t)q->v[6] << 16;
        HD_LINE_ON(t, q);
    }
}
static int hd_sign_next(const hd_state *h, int loop, int l, int part, int at, int way, int round)   /* the sign after that point, or before it, 1 or -1. round: over the loop's end too. -1: none */
{
    const int n = hd_len(&h->s.loop[loop]);
    int i, best = -1, far = n + 1;
    for (i = 0; i < HD_SIGNS; i++) {
        const hd_sign *q = &h->s.sign[i];
        int d = way * (q->at - at);
        if (q->on != loop + 1 || q->lane != l || q->part != part || q->at >= n) continue;
        if (d <= 0 && !round) continue;
        d = d <= 0 ? d + n : d;
        if (d < far) far = d, best = i;
    }
    return best;
}
static int hd_sign_put(sk_core *c, int loop, int l, int part, int at, const tn_sound *t)   /* one pressed a moment after another is in its place. -1: no room */
{
    hd_state *h = &c->hands;
    const int n = hd_len(&h->s.loop[loop]), near = 1 + (int)(4.0f * hd_speed(&h->s.loop[loop]));
    int i, to = -1;
    for (i = 0; i < HD_SIGNS; i++) {
        hd_sign *q = &h->s.sign[i];
        if (q->on == loop + 1 && q->lane == l && q->part == part && (int)hd_mod(at - q->at, (uint32_t)n) < near) {
            if (to >= 0) h->s.sign[to].on = 0;
            to = i;
        }
    }
    for (i = 0; i < HD_SIGNS && to < 0; i++) if (!h->s.sign[i].on) to = i;
    if (to < 0) { h->full = 1; return -1; }
    h->s.sign[to].on = (uint8_t)(loop + 1); h->s.sign[to].lane = (uint8_t)l; h->s.sign[to].part = (uint8_t)part; h->s.sign[to].spare = 0; h->s.sign[to].at = (int16_t)at;
    hd_sign_of(&h->s.sign[to], t);
    h->rev++;
    return to;
}
void hd_sign_off(sk_core *c, int i) { if (i >= 0 && i < HD_SIGNS) c->hands.s.sign[i].on = 0, c->hands.rev++; }
static uint32_t hd_tuned(const hd_state *h, int l, int p, const hd_sign *q, const tn_sound *t)   /* what a hand tuned in a solo, of the part a loop's preset is about to be: that stays. (One dial of a voice only on the same kind of voice) */
{
    const uint32_t k = h->kept[l] & HD_PART[p];
    return p == SG_VOICE && k != HD_PART[p] && K_CUT[q->cut].voice != voice_of(t) ? 0u : k;
}
#ifdef TN_ROOMY
#define HD_EVER(x) (x)
#else
#define HD_EVER(x) ((void)0)
#endif
static void hd_dressed(sk_core *c, int l, int part, int i)   /* in a solo no loop is read: a preset that goes into one is put on here, and stays */
{
    hd_state *h = &c->hands;
    const hd_sign *q = &h->s.sign[i];
    const int had = tn_heard(c, l)->cut;
    if (!h->wears[l]) tn_copy(&h->worn[l], heard_bare(c, l), sizeof h->worn[l]);
    hd_sign_on(q, &h->worn[l], 0);
    h->wears[l] |= (uint8_t)(1u << part);
    h->by[l][part] = (int16_t)i;
    h->since[l][part] = 0.0f;
    if (part == SG_VOICE) c->d[l].lean = 0.0f;
    if (part == SG_LFO && q->v[2] == SH_FLOODS) flood_in(c, l, 2.0f);
    if (h->worn[l].cut != had) c->snap |= (uint8_t)(1u << l);
}
static int hd_stands_at(const sk_core *c, int l, int f) { return l == HD_BIG ? c->p[f] : *field((tn_sound *)(uintptr_t)heard_bare(c, l), f); }
static void hd_taken(sk_core *c, int l, int part, uint32_t fields)   /* a hand sets those in a solo, or all of a part: where the loops had them is over, it is what the hand says */
{
    hd_state *h = &c->hands;
    int i;
    if (!tn_stands_still(c)) return;
    if (part >= 0) fields = HD_PART[part];
    for (i = 0; i < HD_OUTS; i++) {
        if (!h->out[i].used || h->out[i].lane != l || !(fields >> h->out[i].f & 1u)) continue;
        h->out[i].had = h->out[i].to;
        h->out[i].of = (int16_t)hd_stands_at(c, l, h->out[i].f);
        h->out[i].used = 0;
    }
}
static void hd_fresh(sk_core *c)         /* another place: nothing in it is tuned yet, and the loops are read once */
{
    hd_state *h = &c->hands;
    int l;
    for (l = 0; l < KL_N; l++) { h->kept[l] = 0; HD_EVER(h->ever[l] = 0); }
    for (l = 0; l < HD_OUTS; l++) h->out[l].had = 0.0f;
    h->pass = 1;
}
static void hd_stepped(sk_core *c)       /* a step back, or on: what was tuned in a solo is what still differs from before it; where a dial stands as it did, the loops have it as they had */
{
    hd_state *h = &c->hands;
    int l;
#ifdef TN_ROOMY
    int f;
    for (l = 0; l < KL_N; l++) {
        const tn_sound *is = &c->hand.s[l], *was = &h->first[l];
        h->kept[l] = 0;
        for (f = 0; f < F_N && h->ever[l]; f++)
            if (h->ever[l] >> f & 1u && (*field((tn_sound *)(uintptr_t)is, f) != *field((tn_sound *)(uintptr_t)was, f) || (f == F_NAME && !tn_steps_same(is, was)))) h->kept[l] |= 1u << f;
        if (h->ever[l] && is->cut != was->cut) h->kept[l] |= HD_PART[SG_VOICE];
    }
#else
    for (l = 0; l < KL_N; l++) h->kept[l] = 0;
#endif
    for (l = 0; l < HD_OUTS; l++)
        if (!h->out[l].used && h->out[l].had != 0.0f && hd_stands_at(c, h->out[l].lane, h->out[l].f) == h->out[l].of) {
            h->out[l].on = 1; h->out[l].used = h->old ? 3 : 1;
            h->out[l].to = h->out[l].had;
            h->out[l].now = h->out[l].had = 0.0f;
        }
    h->dress = 1;
}
static int hd_worn_still(sk_core *c)     /* a solo: the sounds are as they are. 0: there is none, or one of the presets they are made of is gone, and they are read again */
{
    hd_state *h = &c->hands;
    int l, p;
    if (!tn_stands_still(c)) { h->dress = 0; return 0; }
    for (l = 0; l < KL_N; l++) for (p = 0; p < SG_N; p++) if (h->wears[l] >> p & 1) {
        const hd_sign *q = h->by[l][p] >= 0 ? &h->s.sign[h->by[l][p]] : 0;
        if (!q || !q->on || q->lane != l || q->part != p) { h->dress = 0; return 0; }
    }
    for (l = 0; l < KL_N && h->dress; l++) if (h->wears[l]) {
        const int had = h->worn[l].cut;
        h->bent[l] = 0;
        tn_copy(&h->worn[l], heard_bare(c, l), sizeof h->worn[l]);
        for (p = 0; p < SG_N; p++) if (h->wears[l] >> p & 1) {
            const hd_sign *q = &h->s.sign[h->by[l][p]];
            h->bent[l] |= hd_tuned(h, l, p, q, &h->worn[l]);
            hd_sign_on(q, &h->worn[l], h->bent[l]);
        }
        if (h->worn[l].cut != had) c->snap |= (uint8_t)(1u << l);
    }
    h->dress = 0;
    return 1;
}
#ifdef TN_ROOMY
/* A catch says where each part of a sound is a hand's own by now, not what was caught: a bit a part, in what its SG_MIX signs have to spare */
static int hd_owned(sk_core *c, int loop, int l, int part, int set)   /* 1: it is, 0: it is as it was caught, -1: that is no caught sound. set: now it is */
{
    hd_state *h = &c->hands;
    int i, is = -1;
    for (i = 0; i < HD_SIGNS; i++) {
        hd_sign *q = &h->s.sign[i];
        if (q->on != loop + 1 || q->lane != l || q->part != SG_MIX) continue;
        if (is < 1) is = q->spare >> part & 1;
        if (set) q->spare |= (uint8_t)(1u << part);
    }
    return is;
}
#endif
static void hd_press(sk_core *c, int l, int part, const tn_sound *t)   /* a preset, REC lit: it is so from here on, so what the loop did with those dials from here to the next one is over */
{
    hd_state *h = &c->hands;
    const int cur = h->s.cur, at = (int)h->play[cur].at, n = hd_len(&h->s.loop[cur]);
    int i, j, next, some, is;
#ifdef TN_ROOMY
    const int first = !h->buried && part < SG_MIX && hd_owned(c, cur, l, part, 1) == 0;
    /* The first one over a catch is in the place of what was caught there, all the way round, or that would be back a moment later. (lf1m's session, 2026-12-31:
     * BRUSH pressed, the caught SHARP CLICK there again after a second, BRUSH pressed again) From then on they are a hand's, and each holds until the next */
    if (first)
        for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == cur + 1 && h->s.sign[i].lane == l && h->s.sign[i].part == part) h->s.sign[i].on = 0;
#endif
    is = hd_sign_put(c, cur, l, part, at, t);
    if (is < 0) return;
    next = hd_sign_next(h, cur, l, part, at, 1, 0);
    next = next < 0 ? n : h->s.sign[next].at;
    for (i = 0; i < HD_LAYERS; i++) {
        hd_layer *y = &h->s.layer[i];
        if (!y->on || y->loop != cur || y->lane != l || hd_part(y->f) != part) continue;
        hd_bake(h, y);
#ifdef TN_ROOMY
        if (first) { hd_drop(h, i); continue; }   /* (what moved was the caught one's) */
#endif
        for (j = at; j < next; j++) hd_put(h, y, j, 0);
        for (j = some = 0; j < n && !some; j++) some = hd_raw(h, y, j);
        if (!some) hd_drop(h, i);
    }
    h->bent[l] &= ~HD_PART[part];
    h->kept[l] &= ~HD_PART[part];
    HD_EVER(h->ever[l] &= ~HD_PART[part]);
    if (tn_stands_still(c)) hd_dressed(c, l, part, is);
}
static int hd_int_of(float v) { return (int)(v + (v < 0.0f ? -0.5f : 0.5f)); }
static int hd_moved(const hd_state *h, int lane, int f)   /* a loop has that dial somewhere else just now */
{
    int i;
    for (i = 0; i < HD_OUTS; i++) if (h->out[i].used && h->out[i].lane == lane && h->out[i].f == f) return 1;
    return 0;
}
static int hd_has(const sk_core *c, int l)   /* a loop or a finger moves a dial of that sound */
{
    int i;
    for (i = 0; i < HD_OUTS; i++) if (c->hands.out[i].used && c->hands.out[i].lane == l) return 1;
    return 0;
}
static void hd_put_in(tn_sound *t, const tn_sound *now, int f, int cut)   /* one dial of it, and with a preset its name. (Another kind of voice has other dials) */
{
    if (f < K_PROPS && !cut && voice_of(t) != voice_of(now)) return;
    *field(t, f) = *field((tn_sound *)(uintptr_t)now, f);
    if (f == F_NAME) tn_steps_from(t, now);
    if (f < K_PROPS && cut) t->cut = now->cut;
}
#ifdef TN_ROOMY
static void bk_from(const sk_core *c, hd_sign *q);   /* blocks.h */
#define BK_BENT(c, q) bk_from(c, q)
#else
#define BK_BENT(c, q) ((void)0)
#endif
#ifdef TN_ROOMY
static int led_mine(const sk_core *c, int l, const tn_sound *was, uint8_t *mine)   /* the signs of the catch that has that sound now, wherever in its round this same sound comes (with another pattern: not its pattern's) */
{
    const hd_state *h = &c->hands;
    int i, k, loop;
    for (i = 0; i < HD_SIGNS; i++) mine[i] = 0;
    if (!(TN_LED(c) >> l & 1)) return 0;
    loop = h->s.sign[h->by[l][SG_MIX]].on;
    for (i = 0; i < HD_SIGNS; i++) {
        const hd_sign *q = &h->s.sign[i];
        hd_sign t;
        if (q->on != loop || q->lane != l || (q->part != SG_MIX && q->cut != was->cut)) continue;
        mine[i] = 1;
        if (q->part != SG_PHRASE) continue;
        t = *q;
        hd_sign_of(&t, was);
        if (*hd_in(&t, F_NAME) != *hd_in((hd_sign *)(uintptr_t)q, F_NAME)) mine[i] = 0;
        for (k = 3; k < 7; k++) if (t.v[k] != q->v[k]) mine[i] = 0;
        if (!tn_line_same(&t.line, &q->line)) mine[i] = 0;
    }
    for (k = 0; k < SG_N; k++)           /* (and what plays now is it, whatever it says) */
        if (h->wears[l] >> k & 1 && h->by[l][k] >= 0 && h->s.sign[h->by[l][k]].on == loop) mine[h->by[l][k]] = 1;
    return 1;
}
static void led_put(sk_core *c, const uint8_t *mine, const tn_sound *now, int f, int cut)
{
    hd_state *h = &c->hands;
    int i, k;
    for (i = 0; i < HD_SIGNS; i++) {
        hd_sign *q = &h->s.sign[i], t;
        if (!mine[i] || q->part != hd_part(f) || (q->part == SG_VOICE && !cut && K_CUT[q->cut].voice != voice_of(now))) continue;
        BK_BENT(c, q);
        *hd_in(q, f) = *field((tn_sound *)(uintptr_t)now, f);
        if (f != F_NAME) continue;
        t = *q;
        hd_sign_of(&t, now);
        for (k = 3; k < 7; k++) q->v[k] = t.v[k];
        tn_copy(&q->line, &t.line, sizeof q->line);
    }
}
#endif
static void hd_bend(sk_core *c, int l, const tn_sound *was, const tn_sound *now, int whole)   /* a hand has made this of that: what it changed is written where it belongs. whole: a part, all of it, by a preset */
{
    hd_state *h = &c->hands;
    const int cut = now->cut != was->cut || whole == SG_VOICE, steps = now->phrase != was->phrase || !tn_steps_same(now, was) || whole == SG_PHRASE;
    const int alone = tn_who_is(c, WHO_SOLO);
    int f, p, i;
#ifdef TN_ROOMY
    uint8_t mine[HD_SIGNS];              /* a catch has the whole of it: then the catch is where it belongs, every time round (and REC or not, a step back has it as it was) */
    const int led = led_mine(c, l, was, mine);
    int to_led = 0;
    if (alone && !h->ever[l]) tn_copy(&h->first[l], &c->hand.s[l], sizeof h->first[l]);
#endif
    if (whole >= 0 && !alone) h->kept[l] &= ~HD_PART[whole];
    for (f = 0; f < F_N; f++) {
        if (*field((tn_sound *)(uintptr_t)now, f) == *field((tn_sound *)(uintptr_t)was, f) && !(steps && f == F_NAME) && !(cut && f < K_PROPS) && !(whole >= 0 && hd_part(f) == whole)) continue;
        p = hd_part(f);
        i = p >= 0 && h->wears[l] >> p & 1 ? h->by[l][p] : -1;
        if (i >= 0 && hd_writes(c) && h->s.sign[i].on == h->s.cur + 1) {   /* REC, and it is this loop's own preset: it is that way now, every time */
            hd_mark(c, 1, 0);
            BK_BENT(c, &h->s.sign[i]);
            *hd_in(&h->s.sign[i], f) = *field((tn_sound *)(uintptr_t)now, f);
            if (h->wears[l]) hd_put_in(&h->worn[l], now, f, cut);
            if (f == F_NAME) { hd_sign q = h->s.sign[i]; hd_sign_of(&q, now); h->s.sign[i].v[3] = q.v[3]; h->s.sign[i].v[4] = q.v[4]; h->s.sign[i].v[5] = q.v[5]; h->s.sign[i].v[6] = q.v[6]; HD_LINE_ON(&h->s.sign[i], &q); }
            h->rev++;
            continue;
        }
#ifdef TN_ROOMY
        if (led && p >= 0) {
            if (!to_led++) hd_mark(c, 1, 1);
            led_put(c, mine, now, f, cut);
            hd_put_in(&h->worn[l], now, f, cut);
            continue;
        }
#endif
        if (i >= 0) h->bent[l] |= 1u << f;
        if (alone) h->kept[l] |= 1u << f;
        HD_EVER(h->ever[l] |= alone ? 1u << f : 0u);
        hd_put_in(&c->hand.s[l], now, f, cut);
        if (c->d[l].has) hd_put_in(&c->d[l].got, now, f, cut);
        if (h->wears[l]) hd_put_in(&h->worn[l], now, f, cut);
        if (f < K_PROPS) c->d[l].held |= (uint8_t)(1u << f);
    }
#ifdef TN_ROOMY
    if (to_led) {
        for (i = 0; i < HD_SIGNS && cut; i++) if (mine[i]) h->s.sign[i].cut = now->cut;
        h->rev++;
        return;
    }
#endif
    if (cut) {                           /* another sound: it does not lean yet */
        c->d[l].lean = 0.0f;
        c->d[l].held = 0;
        round_of(c, l);
    }
}
static float hd_way(float a, float b, float x, int wide)   /* from one to the other, a time by its size */
{
    return wide ? hd_value(hd_place(a, 0.0f, 6000.0f) + x * (hd_place(b, 0.0f, 6000.0f) - hd_place(a, 0.0f, 6000.0f)), 0.0f, 6000.0f) : a + x * (b - a);
}
static void hd_partly(tn_sound *t, const tn_sound *from, int p, float x)   /* a part of a sound, only so far of the way from another: what can go part of the way does, the rest (another kind of voice, a pattern, a choice) is there from half on */
{
    const int all = x >= 0.5f, apart = p == SG_PHRASE || (p == SG_VOICE && voice_of(t) != voice_of(from));
    int f;
    if (apart && all) return;
    for (f = 0; f < F_N; f++) {
        float a;
        if (hd_part(f) != p) continue;
        if (apart || x <= 0.0f || f == F_RATE || f == F_STUCK || hd_choice(t, f)) {
            if (!all) *field(t, f) = *field((tn_sound *)(uintptr_t)from, f);
            continue;
        }
        a = hd_way((float)*field((tn_sound *)(uintptr_t)from, f), (float)*field(t, f), x, f < K_PROPS ? tn_prop(t, f)->lo >= 0 && tn_prop(t, f)->hi > 400 : p == SG_ENV && f != F_FLOOR);
        *field(t, f) = (int16_t)hd_int_of(a);
    }
    if (p == SG_VOICE && !all) t->cut = from->cut;
    if (p == SG_PHRASE) tn_steps_from(t, from);
}
#ifdef TN_ROOMY
static void led_by(sk_core *c);
#else
#define led_by(c) ((void)0)
#endif
static void hd_wear(sk_core *c)          /* the sounds with the loops' presets in them, as they are now */
{
    hd_state *h = &c->hands;
    int i, l, p, f, any = 0, by[KL_N][SG_N], under[KL_N][SG_N];   /* under: the last one of another loop, for when that loop isn't all there */
    float ago[KL_N][SG_N], ago2[KL_N][SG_N];
    uint8_t on[HD_LOOPS];
    for (i = 0; i < HD_SIGNS; i++) any |= h->s.sign[i].on;
#ifdef TN_ROOMY
    for (h->catches = 0, i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on && h->s.sign[i].part == SG_MIX) h->catches |= (uint16_t)(1u << (h->s.sign[i].on - 1));
#endif
    for (l = 0; l < KL_N; l++) any |= h->wears[l];
    if (!any) return;
    if (hd_worn_still(c)) return;
    for (l = 0; l < HD_LOOPS; l++) on[l] = (uint8_t)hd_sounds(c, l);
    for (l = 0; l < KL_N; l++) for (p = 0; p < SG_N; p++) by[l][p] = under[l][p] = -1, ago[l][p] = ago2[l][p] = 0.0f;
    for (i = 0; i < HD_SIGNS; i++) {     /* which one it is: what came last; one that came ONCE before the others */
        const hd_sign *q = &h->s.sign[i];
        const int loop = q->on - 1;
        float d;
        if (loop < 0 || !on[loop] || q->at >= hd_len(&h->s.loop[loop])) continue;
        d = h->play[loop].at - (float)q->at;
        if (d < 0.0f && h->s.loop[loop].kind == HL_ONCE) continue;
        d = (d < 0.0f ? d + (float)hd_len(&h->s.loop[loop]) : d) / hd_speed(&h->s.loop[loop]) - (h->s.loop[loop].kind == HL_ONCE ? 100000.0f : 0.0f)
          + (hd_away_by(h, loop) >= 1.0f ? 500000.0f : 0.0f);   /* (one that isn't there at all: only if there is no other, so what plays is what would without it) */
        l = q->lane; p = q->part;
        if (by[l][p] < 0 || d < ago[l][p]) {
            if (by[l][p] >= 0 && h->s.sign[by[l][p]].on != q->on) under[l][p] = by[l][p], ago2[l][p] = ago[l][p];
            by[l][p] = i; ago[l][p] = d;
        } else if (h->s.sign[by[l][p]].on != q->on && (under[l][p] < 0 || d < ago2[l][p])) under[l][p] = i, ago2[l][p] = d;
    }
    for (l = 0; l < KL_N; l++) {
        tn_sound is, *t = &h->worn[l];
        const int had = tn_heard(c, l)->cut;
        uint8_t wears = 0;
        tn_copy(&is, heard_bare(c, l), sizeof is);
        for (p = 0; p < SG_N; p++) {
            const hd_sign *q, *from, *to;
            const hd_loop *o;
            int loop, n, k, once;
            float x = 0.0f, d, g;
            i = by[l][p];
            if (i < 0) { h->by[l][p] = -1; h->since[l][p] = 0; h->bent[l] &= ~HD_PART[p]; continue; }
            q = from = to = &h->s.sign[i];
            loop = q->on - 1; o = &h->s.loop[loop]; n = hd_len(o); once = o->kind == HL_ONCE;
            d = h->play[loop].at - (float)q->at;
            d = d < 0.0f ? d + (float)n : d;
            if (h->by[l][p] != i || d < h->since[l][p] - 1.0f) {   /* it has just come: what a hand did to the one before is over */
                if (h->by[l][p] != i || !(TN_LED(c) >> l & 1)) h->bent[l] = (h->bent[l] & ~HD_PART[p]) | hd_tuned(h, l, p, q, h->wears[l] ? t : &is);   /* (but in a caught loop, which has all of it, a hand's own stays for as long as there is no other) */
                if (p == SG_LFO && q->v[2] == SH_FLOODS && h->by[l][p] != i) flood_in(c, l, 2.0f);
                h->by[l][p] = (int16_t)i;
            }
            h->since[l][p] = d;
            k = hd_sign_next(h, loop, l, p, q->at, 1, !once);
            g = k < 0 || k == i ? (float)n : (float)hd_mod(h->s.sign[k].at - q->at, (uint32_t)n);
            if (h->s.slide[loop] == SL_ALL) { if (k >= 0 && k != i) to = &h->s.sign[k], x = d / g; }
            else if (h->s.slide[loop] != SL_CUT) {
                const float len = (h->s.slide[loop] == SL_BEAT ? 8.0f : 32.0f) * hd_speed(o);
                k = hd_sign_next(h, loop, l, p, q->at, -1, !once);
                g = g < len ? g : len;
                if (k >= 0 && k != i && d < g) from = &h->s.sign[k], x = d / g;
            }
            if (h->wears[l] && h->bent[l] & HD_PART[p]) {   /* what a hand moved stays */
                for (f = 0; f < F_N; f++) if (h->bent[l] >> f & 1u && hd_part(f) == p) *field(&is, f) = *field(t, f);
                if (p == SG_VOICE) is.cut = t->cut;
                if (p == SG_PHRASE && h->bent[l] >> F_NAME & 1u) tn_steps_from(&is, t);
            }
            hd_sign_on(q, &is, h->bent[l]);
            if (from != to && p != SG_PHRASE && (p != SG_VOICE || K_CUT[from->cut].voice == K_CUT[to->cut].voice))
                for (f = 0; f < F_N; f++) {   /* on the way: what can slide does. (An LFO's RATE goes in steps, and would jump at each) */
                    float a, b;
                    if (hd_part(f) != p || h->bent[l] >> f & 1u || f == F_RATE || f == F_STUCK || hd_choice(&is, f)) continue;
                    a = (float)*hd_in((hd_sign *)(uintptr_t)from, f); b = (float)*hd_in((hd_sign *)(uintptr_t)to, f);
                    a = hd_way(a, b, p_clamp(x, 0.0f, 1.0f), f < K_PROPS ? tn_prop(&is, f)->lo >= 0 && tn_prop(&is, f)->hi > 400 : p == SG_ENV && f != F_FLOOR);
                    *field(&is, f) = (int16_t)(a + (a < 0.0f ? -0.5f : 0.5f));
                }
            wears |= (uint8_t)(1u << p);
            if (hd_away_by(h, loop) > 0.0f) {   /* it isn't all there: what is under it comes through */
                tn_sound low;
                tn_copy(&low, heard_bare(c, l), sizeof low);
                if (under[l][p] >= 0) {
                    const float off = hd_away_by(h, h->s.sign[under[l][p]].on - 1);
                    hd_sign_on(&h->s.sign[under[l][p]], &low, 0);
                    if (off > 0.0f) hd_partly(&low, heard_bare(c, l), p, 1.0f - off);
                }
                for (f = 0; f < F_N; f++) if (h->bent[l] >> f & 1u && hd_part(f) == p && (p != SG_VOICE || voice_of(&low) == voice_of(&is))) *field(&low, f) = *field(&is, f);
                if (p == SG_PHRASE && h->bent[l] >> F_NAME & 1u) tn_steps_from(&low, &is);
                hd_partly(&is, &low, p, 1.0f - hd_away_by(h, loop));
            }
        }
        if (wears & 1u << SG_VOICE && !hd_away(h, l)) c->d[l].lean = 0.0f;
        if (wears || h->wears[l]) tn_copy(t, &is, sizeof is);
        h->wears[l] = wears;
        if (tn_heard(c, l)->cut != had) c->snap |= (uint8_t)(1u << l);
    }
    led_by(c);
}
void hd_sign_is(const sk_core *c, int i, tn_sound *own)
{
    const hd_sign *q = &c->hands.s.sign[lim(i, 0, HD_SIGNS - 1)];
    tn_copy(own, tn_heard(c, lim(q->lane, 0, KL_N - 1)), sizeof *own);
    hd_sign_on(q, own, 0);
}
void hd_named(const sk_core *c, int l, int moved, tn_sound *own)
{
    const hd_state *h = &c->hands;
    int p;
    tn_copy(own, tn_heard(c, l), sizeof *own);
    for (p = 0; p < SG_N; p++) if (h->wears[l] >> p & 1 && h->by[l][p] >= 0) {
        const hd_sign *q = &h->s.sign[h->by[l][p]];
        if (hd_away_by(h, (q->on ? q->on : 1) - 1) <= 0.5f) hd_sign_on(q, own, h->bent[l]);
        else hd_partly(own, heard_bare(c, l), p, 0.0f);
    }
    if (moved) {
        tn_sound t;
        if (hd_sound(c, l, own, &t) != own) tn_copy(own, &t, sizeof t);
    }
}

int tn_moves(const sk_core *c)
{
    int l;
    for (l = 0; l < HD_LOOPS; l++) if (hd_sounds(c, l) && hd_any(&c->hands, l)) return own_moves(c) | MV_LOOPS;
    return own_moves(c);
}
int hd_loops_on(const sk_core *c, int lane)
{
    const hd_set *s = &c->hands.s;
    int i, on = 0;
    for (i = 0; i < HD_LAYERS; i++)
        if (s->layer[i].on && s->layer[i].lane == lane && !s->layer[i].rest && hd_sounds(c, s->layer[i].loop)) on |= 1 << s->layer[i].loop;
    for (i = 0; i < HD_SIGNS; i++)
        if (s->sign[i].on && s->sign[i].lane == lane && hd_sounds(c, s->sign[i].on - 1)) on |= 1 << (s->sign[i].on - 1);
    return on;
}
int hd_layer_of(const sk_core *c, int lane, int f) { return hd_find(c, c->hands.s.cur, lane, f); }
int hd_looped(const sk_core *c, int lane, int f)
{
    int l;
    for (l = 0; l < HD_LOOPS; l++) if (hd_sounds(c, l) && hd_find(c, l, lane, f) >= 0) return 1;
    return 0;
}

/* ------------------------------------------------- one step back, on the FM-1 --- */
static void hd_over(hd_set *a, hd_set *b, int swap)   /* b into a, and a into b. (Words, and volatile: the FM-1 has no memcpy. may_alias: they are other things too, or -O2 reads what was there before) */
{
    typedef uint32_t __attribute__((may_alias)) word;
    volatile word *x = (word *)(void *)a, *y = (word *)(void *)b;
    uint32_t i;
    for (i = 0; i < sizeof *a / 4u; i++) { const uint32_t was = x[i]; x[i] = y[i]; if (swap) y[i] = was; }
}
static void hd_mark(sk_core *c, int first, int whole)   /* the loops as they are, before something is done to them. first: only if nothing was for a moment */
{
    hd_state *h = &c->hands;
    if (h->undo && !(first && h->marked && h->idle < 1.5f)) {
        int l;
        hd_over(h->undo, hd_kept(c), 0);
        for (l = 0; l < KL_N; l++) {     /* (and the sounds that stand in the take's places: a hand turns those too) */
            tn_copy(&h->guest[l], &c->d[l].got, sizeof h->guest[l]);
            h->guest_of[l] = (int16_t)(c->d[l].has ? c->d[l].from : -1);
#ifdef TN_ROOMY
            h->guest_down[l] = c->d[l].down;
#endif
        }
        h->marked = 1; h->whole = (uint8_t)whole;
    }
    h->idle = 0.0f;
}
void hd_doze(sk_core *c, int off)        /* the sounds a hand switched on: off again, or on again, as they were when off was so */
{
    c->mute = (uint8_t)((c->mute & ~c->woke) | (off & c->woke));
}
static int hd_undo(sk_core *c, int way)  /* 1: it is taken back; -1: put back */
{
    hd_state *h = &c->hands;
    if (!h->undo || h->marked != (way > 0 ? 1 : 2)) return -1;
    hd_over(&h->s, (hd_kept(c), h->undo), 1);
    h->marked = way > 0 ? 2 : 1;
    for (int l = 0; l < KL_N && h->whole; l++) {
        tn_sound t;
        if (!c->d[l].has || c->d[l].from != h->guest_of[l]) continue;   /* (another one by now) */
        tn_copy(&t, &h->guest[l], sizeof t);
        tn_copy(&h->guest[l], &c->d[l].got, sizeof t);
        tn_copy(&c->d[l].got, &t, sizeof t);
#ifdef TN_ROOMY
        { const uint8_t down = h->guest_down[l]; h->guest_down[l] = c->d[l].down; c->d[l].down = down; }
#endif
    }
    hd_doze(c, h->s.off);
    h->idle = 9.0f;
    if (hd_any(h, h->s.cur)) h->due = 0;  /* a loop that is back goes on as if it had never been away */
    return hd_back(c, h->whole);
}

/* ------------------------------------------------------------- MUTATE --- */
/* slow turns of chance, a new one every two bars and a smooth way between them; each layer has its own */
static float hd_drift(float t, uint32_t who, uint32_t salt)   /* t: 16ths of the band's; -1..1 */
{
    uint32_t k = (uint32_t)(t * (1.0f / 32.0f));
    float f = t * (1.0f / 32.0f) - (float)k, a = k_hash(k, who, salt), b = k_hash(k + 1u, who, salt);
    f = f * f * (3.0f - 2.0f * f);
    return 2.0f * (a + (b - a) * f) - 1.0f;
}
static float hd_strayed(const hd_state *h, const hd_layer *y, float at, int n, float t, float m)   /* the same move, played again: m 1: from none of it to twice as much, a beat early or late, and a little to one side */
{
    const uint32_t who = 16u * y->lane + y->f;
    if (m <= 0.0f || y->lock) return hd_read(h, y, at, n);
    at += 8.0f * m * hd_drift(t, who, 301u) * hd_speed(&h->s.loop[y->loop]);
    return p_clamp(hd_read(h, y, at, n) * (1.0f + m * hd_drift(t, who, 302u)) + 0.05f * m * hd_drift(t, who, 303u), -1.0f, 1.0f);
}
static float hd_much(const hd_state *h, int l, float t)   /* a loop's MUTATE at that time, 0..1; none for the rest of a round that KEEP has just written */
{
    return t < h->play[l].kept_to ? 0.0f : 0.01f * (float)h->s.loop[l].mutate;
}
/* a press, played again: let go where it was let go (the kick comes back on its one), but pressed up to two beats sooner or later, in whole beats */
static int hd_sooner(const hd_state *h, int t, int a, int n, int pass, float m)
{
    int k;
    if (m <= 0.0f || h->s.layer[h->s.tap[t].layer - 1].lock) return 0;
    k = 8 * (int)(2.99f * m * k_hash((uint32_t)(pass * HD_TAPS + t), (uint32_t)t, 311u));
    k = k_hash((uint32_t)(pass * HD_TAPS + t), (uint32_t)t, 312u) < 0.5f ? -k : k;
    while (k > 0 && k > n - 4) k -= 8;
    return k < 0 && a + k < 0 ? 0 : k;
}

/* ------------------------------------------------------------- the hands --- */
int hd_sounds(const sk_core *c, int l)   /* is it to be heard now */
{
    const hd_state *h = &c->hands;
    if ((h->rec || h->erase) && l == h->s.cur) return 1;
    if (tn_who_is(c, WHO_WAIT)) return 0;
    return h->s.loop[l].kind == HL_NEXT ? l == h->s.main : h->s.loop[l].kind == HL_UNDER ? !h->s.loop[l].rest : h->play[l].on;
}
int hd_period(const sk_core *c, int l) { return hd_long(&c->hands.s.loop[l]); }
int hd_target(const sk_core *c, int layer) { return hd_field(c, &c->hands.s.layer[layer]); }
static void hd_ends(const sk_core *c, int lane, int f, float *lo, float *hi, float *at)   /* a target: its ends, and where it stands without loop or finger */
{
    int a = 0, b = 100;
    if (lane == HD_BIG) *at = p_clamp((float)c->p[f] + c->sway[f], 0.0f, 100.0f);
    else {
        tn_sound s;
        leant(c, lane, &s);
        tn_ends(&s, f, &a, &b);
        *at = (float)tn_field(&s, f);
    }
    *lo = (float)a; *hi = (float)b;
}
static void hd_note(hd_state *h, int lane, int f, int voice, float base, float v)   /* the diary hd_grab reads */
{
    hd_was *w;
    if (h->log_n && lane != HD_KEY) {    /* one a point is enough */
        uint32_t i, n = h->log_n < 6u ? h->log_n : 6u;
        for (i = 1; i <= n; i++) {
            w = &h->log[(h->log_n - i) % HD_LOG];
            if (w->at != h->now) break;
            if (w->lane == lane && w->f == f) { w->v = v; return; }
        }
    }
    w = &h->log[h->log_n++ % HD_LOG];
    w->at = lane == HD_KEY ? (uint32_t)(2.0f * h->in + 0.5f) + 2u * h->was_step : h->now; w->lane = (uint8_t)lane; w->f = (uint8_t)f; w->voice = (uint8_t)voice; w->base = base; w->v = v;
}
#ifdef TN_ROOMY
/* and what the diary can't say as a dial, a key or a preset: a throw (whatever it threw); a sound put out or back. So the bars it was done in are caught as they were heard (hd_take) */
enum { HD_ODD = F_N + SG_N, HD_THROWN };   /* (two kinds: both can be in one point) */
static void hd_odd(sk_core *c, int what, int a)
{
    if (what == O_THROW) hd_note(&c->hands, c->picked, HD_THROWN, 0, 0.0f, 1.0f);
    else if (what == O_MUTE || what == O_ALONE || (what == O_OUT && !c->alone)) hd_note(&c->hands, lim(a, 0, KL_N - 1), HD_ODD, 0, 0.0f, 1.0f);
}
#endif
static void hd_adopt(sk_core *c, int l)  /* a hand is on that sound: it is there to be heard */
{
    if (l && floods(c, l)) flood_in(c, l, 0.5f);
    if (!c->d[l].on) bring(c, l);
    c->mine |= (uint8_t)(1u << l);
}
static void hd_let(sk_core *c, int i)    /* a finger is gone */
{
    hd_state *h = &c->hands;
    if (h->hand[i].on == 2 && h->hand[i].fresh && h->hand[i].layer >= 0) {   /* the first round of a new layer: it stays where the hand left it, to the loop's end or to where the hand began */
        hd_layer *y = &h->s.layer[h->hand[i].layer];
        int n = hd_len(&h->s.loop[y->loop]), p = h->hand[i].gi, to = h->hand[i].round ? h->hand[i].start : n;
        if (h->hand[i].lane < HD_BIG && hd_part(h->hand[i].f) >= 0) {   /* (or to the next preset) */
            const int q = hd_sign_next(h, y->loop, h->hand[i].lane, hd_part(h->hand[i].f), p, 1, 0);
            if (q >= 0 && h->s.sign[q].at < to) to = h->s.sign[q].at;
        }
        if (!h->hand[i].wiped && h->hand[i].wrote < n)
            for (p = p + 1; p < to; p++) hd_put(h, y, p, hd_int(h->hand[i].last));
        h->rev++;
    }
    h->hand[i].on = 0;
}
void hd_touch(sk_core *c, int id, int lane, int f)   /* a finger on a dial: nothing yet */
{
    hd_state *h = &c->hands;
    int i, at = -1;
    if (lane < 0 || lane > HD_BIG || f < 0 || f >= (lane == HD_BIG ? 4 : F_N)) return;
    h->full = 0;                         /* (it is about what a hand does now: that there was no room is said again if there still is none) */
    for (i = 0; i < HD_HANDS; i++) {
        if (h->hand[i].on && (h->hand[i].id == id || (h->hand[i].lane == lane && h->hand[i].f == f))) hd_let(c, i);
        if (!h->hand[i].on && at < 0) at = i;
    }
    if (at < 0) return;
    h->hand[at].on = 1; h->hand[at].id = (uint8_t)id; h->hand[at].lane = (uint8_t)lane; h->hand[at].f = (uint8_t)f;
    h->hand[at].layer = -1; h->hand[at].gi = -1; h->hand[at].wrote = 0; h->hand[at].fresh = h->hand[at].round = h->hand[at].wiped = h->hand[at].knob = 0;
    h->hand[at].last = 0.0f;
    if (lane < HD_BIG) c->picked = (uint8_t)lane;
}
void hd_move(sk_core *c, int id, float v)   /* it moves: now the dial is the hand's */
{
    hd_state *h = &c->hands;
    int i, k;
    float lo, hi, at;
    for (i = 0; i < HD_HANDS; i++)
        if (h->hand[i].on && h->hand[i].id == id) {
            const int l = h->hand[i].lane, f = h->hand[i].f;
            if (h->hand[i].on == 1) {
                for (k = h->rec || h->erase; k < HD_LOOPS && !hd_moved(h, l, f); k++)
                    if (hd_sounds(c, k) && hd_find(c, k, l, f) >= 0) break;
                hd_ends(c, l, f, &lo, &hi, &at);
                if (!h->rec && !h->erase && k == HD_LOOPS && hd_int_of(p_clamp(v, lo, hi)) == hd_int_of(at)) return;   /* put where it is: nobody did a thing */
                enter(c, EV_TURN);
                if (l < HD_BIG) { wake_up(c, l); hd_adopt(c, l); in_front(c, l); }
                hd_ends(c, l, f, &lo, &hi, &at);
                h->hand[i].base = at;
                h->hand[i].over = h->erase || (h->rec && !(l < HD_BIG && hd_choice(tn_heard(c, l), f)));   /* (REC writes ways; a choice stays) */
                for (k = tn_stands_still(c) && !h->rec ? HD_LOOPS : 0; k < HD_LOOPS; k++) h->hand[i].over |= hd_sounds(c, k) && hd_find(c, k, l, f) >= 0;
                h->hand[i].on = 2;
#ifdef TN_ROOMY
                h->hand[i].tug = 0.0f;
                if (h->hand[i].over && !h->rec && !h->erase && l < HD_BIG && TN_LED(c) >> l & 1) {   /* a catch moves it: the whole of that way goes with the hand, and stays there */
                    tn_sound is, own;
                    leant(c, l, &is);
                    h->hand[i].tug = hd_place((float)tn_field(hd_sound(c, l, &is, &own), f), lo, hi) - hd_place(at, lo, hi);
                    h->hand[i].over = 0;
                }
#endif
            }
            c->quiet = 0;
            hd_ends(c, l, f, &lo, &hi, &at);
            h->hand[i].v = v = p_clamp(v, lo, hi);
            hd_note(h, l, f, l < HD_BIG ? voice_of(tn_heard(c, l)) : 0, h->hand[i].base, v);
            if (!h->hand[i].over) {      /* no loop has it: it is turned, as ever */
#ifdef TN_ROOMY
                if (h->hand[i].tug != 0.0f) v = hd_value(hd_place(v, lo, hi) - h->hand[i].tug, lo, hi);
#endif
                if (l == HD_BIG) { c->sway[f] = 0.0f; tn_do(c, O_DIAL, f, (int)(v + 0.5f)); }
                else if (f == F_LEVEL && l != c->picked) tn_do(c, O_DIAL, P_LEVEL + l, (int)(v + 0.5f));   /* (O_FIELD is about the one in hand) */
                else tn_do(c, O_FIELD, f, (int)(v + (v < 0.0f ? -0.5f : 0.5f)));
            }
        }
}
void hd_lift_off(sk_core *c, int id)
{
    int i;
    for (i = 0; i < HD_HANDS; i++)
        if (c->hands.hand[i].on && c->hands.hand[i].id == id) hd_let(c, i);
}
void hd_knob(sk_core *c, int lane, int f, int d)   /* a knob, d detents on: a finger that comes with the first of them, where the dial is heard to be, and goes when none has come for a moment (hd_look) */
{
    hd_state *h = &c->hands;
    int i, k, at = -1, old = -1, id = HD_KNOB;
    float v;
    for (i = 0; i < HD_HANDS; i++) {
        if (h->hand[i].on && h->hand[i].knob && h->hand[i].lane == lane && h->hand[i].f == f) at = i;
        if (h->hand[i].on && h->hand[i].knob && (old < 0 || h->hand[i].still > h->hand[old].still)) old = i;
    }
    if (at < 0) {
        for (k = i = 0; i < HD_HANDS; i++) k += h->hand[i].on != 0;
        if (k == HD_HANDS && old >= 0) hd_let(c, old);
        for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on && h->hand[i].id == id) id++, i = -1;
        hd_touch(c, id, lane, f);
        for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on && h->hand[i].id == id) at = i;
        if (at < 0) return;
        h->hand[at].knob = 1;
    }
    if (h->hand[at].on == 1) {
        float lo, hi;
        hd_ends(c, lane, f, &lo, &hi, &v);
        if (hd_moved(h, lane, f)) {      /* (only where a loop has it: there and back through its place on the dial is not quite where it was) */
            if (lane == HD_BIG) v = p_clamp(v + hd_big(h, f), lo, hi);
            else {
                tn_sound is, own;
                leant(c, lane, &is);
                v = (float)tn_field(hd_sound(c, lane, &is, &own), f);
            }
        }
        v = (float)hd_int_of(p_clamp(v, lo, hi));   /* (written past the end of its dial: down is down from there) */
    } else v = h->hand[at].v;
    h->hand[at].still = 0.0f;
    hd_move(c, h->hand[at].id, v + (float)d);
}
static const uint8_t HD_GROUP[TN_HOLDS] = { HG_FLOOR, HG_FLOOR, HG_LID, HG_WASH, HG_STUT, HG_STUT, HG_BONES, HG_THROW };
static const uint8_t HD_KEYS[HG_N][2] = { { 1u, 2u }, { 16u, 32u }, { 4u, 4u }, { 8u, 8u }, { 64u, 64u }, { 128u, 128u } };
void hd_key(sk_core *c, int k, int down)
{
    hd_state *h = &c->hands;
    int g;
    if (k < 0 || k >= TN_HOLDS) return;
    g = HD_GROUP[k];
    h->by_hand = (uint8_t)(down ? h->by_hand | 1u << k : h->by_hand & ~(1u << k));
    if (down) h->key_last[g] = (uint8_t)k, h->full = 0;
    c->quiet = 0;
    g = h->by_hand & (HD_KEYS[g][0] | HD_KEYS[g][1]) ? HD_GROUP[k] : -1;
    hd_note(h, HD_KEY, HD_GROUP[k], 0, 0.0f, g < 0 ? 0.0f : h->by_hand >> h->key_last[g] & 1 ? (HD_KEYS[g][0] >> h->key_last[g] & 1 ? 1.0f : 2.0f) : HD_KEYS[g][0] & h->by_hand ? 1.0f : 2.0f);
}

/* ----------------------------------------------------- what a loop is told --- */
static uint32_t hd_line(const sk_core *c) { return (c->b.step ? c->b.step - 1u : 0u) & ~15u; }   /* the bar it is in */
static void hd_go(sk_core *c, int to)    /* that is the loop that goes round, from its top, on this bar */
{
    hd_state *h = &c->hands;
    int i;
    if (h->s.cur == h->s.main) h->s.cur = (uint8_t)to;   /* (one that was open to be changed stays open) */
    h->s.main = (int8_t)to;
    h->play[to].begun = hd_line(c);
    h->play[to].kept_to = 0.0f;
    h->queue = -1;
    h->glide = 1.0f;
    h->pass |= !h->rec;                  /* (a hand asked for it: in a solo too, that is how it is from here on) */
    h->turns++;
    for (i = 0; i < HD_HANDS; i++) h->hand[i].layer = h->hand[i].gi = -1;
}
/* A loop with nothing in it isn't going round: it stands at its start. REC has it begin there, on the next bar (or on this one, if it is only just here), so what is
 * put in first is where the loop starts. What a hand does while it waits is heard, and what is still held then is written from the first point on; a preset is
 * there from the start. One that has something in it goes on round, and REC comes in wherever it is */
static void hd_start(sk_core *c)         /* the bar is here */
{
    hd_state *h = &c->hands;
    const int cur = h->s.cur;
    int i;
    h->due = 0;
    if (h->s.loop[cur].kind == HL_NEXT && h->s.main != cur) hd_go(c, cur);
    h->play[cur].begun = hd_line(c);
    h->play[cur].kept_to = 0.0f;
    for (i = 0; i < HD_HANDS; i++) h->hand[i].layer = h->hand[i].gi = -1;
}
static int hd_top(sk_core *c)            /* the open loop is empty and REC is to begin it: 1, and it waits, or has begun */
{
    hd_state *h = &c->hands;
    h->had = hd_any(h, h->s.cur) != 0;
    h->had_rev = h->rev;
    h->due = h->rec && h->top && !h->had;
    if (!h->due) return 0;
    h->play[h->s.cur].at = 0.0f;
    if (!c->stopped && c->b.step && ((c->b.step - 1u) & 15u) == 0u) hd_start(c);
    return 1;
}
int hd_parked(const sk_core *c) { return c->hands.rec ? c->hands.due : !hd_any(&c->hands, c->hands.s.cur); }   /* for a picture of it */
int hd_wait(const sk_core *c)            /* the beats until it begins, 4..1; 5: when the band plays again; 0: it isn't waiting */
{
    return !c->hands.rec || !c->hands.due ? 0 : c->stopped ? 5 : 4 - (int)((c->b.step ? c->b.step - 1u : 0u) >> 2 & 3u);
}
void hd_pick(sk_core *c, int to)         /* open it. If it is one that goes round, it does from the next bar */
{
    hd_state *h = &c->hands;
    int i;
    to = lim(to, 0, HD_LOOPS - 1);
    h->full = 0;
    for (i = 0; i < HD_HANDS; i++) h->hand[i].layer = h->hand[i].gi = -1;
    for (i = 0; i < HG_N; i++) h->key[i].down = 0;
    h->s.cur = (uint8_t)to;
    h->queue = -1;
    if (hd_top(c)) return;
    if (h->s.loop[to].kind == HL_NEXT && to != h->s.main) {
        if (c->stopped || h->rec) hd_go(c, to);
        else h->queue = (int16_t)to;
    }
}
void hd_fire(sk_core *c, int l)          /* a ONCE, on the next bar; again: not */
{
    hd_state *h = &c->hands;
    if (l < 0 || l >= HD_LOOPS || h->s.loop[l].kind != HL_ONCE) return;
    if (h->play[l].on) h->play[l].on = 0, h->glide = 1.0f;
    else h->play[l].fire = !h->play[l].fire;
}
static int hd_longer(const hd_state *h, const hd_sign *q, int was)   /* there are presets of that kind beyond the loop's end already */
{
    int i;
    for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == q->on && h->s.sign[i].lane == q->lane && h->s.sign[i].part == q->part && h->s.sign[i].at >= was * HD_PT && !(h->s.sign[i].spare & 0x80u)) return 1;
    return 0;
}
void hd_bars(sk_core *c, int bars)       /* longer: what is there goes on into the new bars. Shorter: the rest is kept, and not heard */
{
    hd_state *h = &c->hands;
    hd_loop *o = &h->s.loop[h->s.cur];
    int i, b, k, was = o->bars;
    bars = lim(bars, 1, HD_BARS);
    for (i = 0; i < HD_LAYERS && bars > was; i++) {
        hd_layer *y = &h->s.layer[i];
        if (!y->on || y->loop != h->s.cur) continue;
        for (b = was; b < bars; b++) {
            const int from = y->page[b % was];
            if (y->page[b] || !from || !(k = hd_page(h))) continue;
            y->page[b] = (uint16_t)k;
            tn_copy(h->s.pt[k - 1], h->s.pt[from - 1], HD_PT);
        }
        if (y->lane != HD_KEY) continue;
        for (k = b = 0; b < HD_TAPS; b++) k |= h->s.tap[b].layer == i + 1 && h->s.tap[b].a >= was * HD_PT * 4 >> h->s.tap[b].speed;
        for (b = 0; b < HD_TAPS && !k; b++) {
            const hd_tap q = h->s.tap[b];
            const int one = was * HD_PT * 4 >> q.speed;
            int a, t;
            if (q.layer != i + 1 || q.a >= one) continue;
            for (a = q.a + one; a < bars * HD_PT * 4 >> q.speed; a += one) if ((t = hd_tap_new(h, i, q.v, a, q.n)) >= 0) h->s.tap[t].speed = q.speed;
        }
    }
    for (i = 0; i < HD_SIGNS && bars > was; i++) {   /* (one that is there already, from when it was longer, stays) */
        const hd_sign q = h->s.sign[i];
        if (q.on != h->s.cur + 1 || q.at >= was * HD_PT) continue;
        for (k = b = 0; b < HD_SIGNS; b++) k += h->s.sign[b].on == q.on && h->s.sign[b].lane == q.lane && h->s.sign[b].part == q.part && (b != i || h->s.sign[b].at >= was * HD_PT);
        for (b = was; b < bars && k; b += was) {
            int to = q.at + b * HD_PT, j;
            for (j = 0; j < HD_SIGNS && h->s.sign[j].on; j++) { }
            if (to < bars * HD_PT && j < HD_SIGNS && !hd_longer(h, &q, was)) { h->s.sign[j] = q; h->s.sign[j].at = (int16_t)to; h->s.sign[j].spare |= 0x80u; }
        }
    }
    for (i = 0; i < HD_SIGNS; i++) h->s.sign[i].spare &= 0x7Fu;   /* (the rest of it says what a preset was before it was bent: blocks.h) */
    for (b = was; b < bars; b++) if (!h->s.nudge[h->s.cur].hole[b]) h->s.nudge[h->s.cur].hole[b] = h->s.nudge[h->s.cur].hole[b % was];
    o->bars = (uint8_t)bars;
    h->rev++;
}
void hd_wipe(sk_core *c, int layer, int from, int to)   /* points from..to back home (presses: of the band's time); all of it: the layer is gone. layer -1: the whole loop */
{
    hd_state *h = &c->hands;
    int i;
    if (layer >= HD_LAYERS) return;
    if (layer < 0) {
        for (i = 0; i < HD_LAYERS; i++)
            if (h->s.layer[i].on && h->s.layer[i].loop == h->s.cur) hd_drop(h, i);
        for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == h->s.cur + 1) h->s.sign[i].on = 0;
        hd_full(h, h->s.cur);            /* (what is played into it next is heard as it is played) */
    } else if (h->s.layer[layer].on) {
        hd_layer *y = &h->s.layer[layer];
        const int n = y->lane == HD_KEY ? hd_long(&h->s.loop[y->loop]) : hd_len(&h->s.loop[y->loop]);
        if (from <= 0 && to >= n) hd_drop(h, layer);
        else if (y->lane == HD_KEY) hd_tap_clear(h, layer, from, to, -1);
        else {
            hd_bake(h, y);
            for (i = lim(from, 0, n); i < to && i < n; i++) hd_put(h, y, i, 0);
        }
    }
    h->rev++;
}
void hd_draw(sk_core *c, int layer, int from, int to, float a, float b)   /* a finger in an open ribbon: from a to b, -1..1 */
{
    hd_state *h = &c->hands;
    hd_layer *y;
    int i, n, d;
    if (layer < 0 || layer >= HD_LAYERS || !h->s.layer[layer].on || h->s.layer[layer].lane == HD_KEY) return;
    y = &h->s.layer[layer];
    n = hd_len(&h->s.loop[y->loop]);
    hd_bake(h, y);
    if (to < from) { float t = a; i = from; from = to; to = i; a = b; b = t; }
    d = to > from ? to - from : 1;
    for (i = from < 0 ? 0 : from; i <= to && i < n; i++) {
        const float v = a + (b - a) * (float)(i - from) / (float)d;
        hd_put(h, y, i, hd_int(v));
    }
    h->rev++;
}
int hd_tap_at(const sk_core *c, int t, int *a, int *n) { return c->hands.s.tap[t].layer && hd_tap_is(&c->hands, &c->hands.s.tap[t], a, n); }
void hd_tap_off(sk_core *c, int t) { if (t >= 0 && t < HD_TAPS) c->hands.s.tap[t].layer = 0, c->hands.rev++; }
int hd_tap_add(sk_core *c, int layer, int a, int b, int v)   /* a press drawn in: points of the band's time, as they are seen */
{
    hd_state *h = &c->hands;
    int all;
    if (layer < 0 || layer >= HD_LAYERS || !h->s.layer[layer].on || h->s.layer[layer].lane != HD_KEY || b <= a) return -1;
    all = hd_long(&h->s.loop[h->s.layer[layer].loop]);
    if (b - a > all) b = a + all;
    hd_tap_clear(h, layer, a, b, -1);
    h->rev++;
    return hd_tap_new(h, layer, lim(v, 1, 2), (int)hd_mod(a - h->s.layer[layer].shift, (uint32_t)all), b - a);
}
void hd_edit(sk_core *c, int layer, int what, int v)
{
    hd_layer *y;
    int n;
    if (layer < 0 || layer >= HD_LAYERS || !c->hands.s.layer[layer].on) return;
    y = &c->hands.s.layer[layer];
    n = y->lane == HD_KEY ? hd_long(&c->hands.s.loop[y->loop]) : hd_len(&c->hands.s.loop[y->loop]);
    switch (what) {
    case HE_AMOUNT: y->amount = (int16_t)lim(v, -100, 150); break;
    case HE_SHIFT: y->shift = (int16_t)(lim(v, -n, n) % n); break;
    case HE_SMOOTH: y->smooth = (uint8_t)lim(v, 0, 32); break;
    case HE_LOCK: y->lock = v != 0; break;
    default: y->rest = v != 0; break;
    }
    c->hands.rev++;
}
void hd_set_to(sk_core *c, int what, int v)
{
    hd_state *h = &c->hands;
    hd_loop *o = &h->s.loop[h->s.cur];
    int i;
    switch (what) {
    case HS_SPEED: o->speed = (uint8_t)lim(v, 0, 3); h->glide = 1.0f; break;
    case HS_SPEEDS: for (i = 0; i < HD_LOOPS; i++) h->s.loop[i].speed = (uint8_t)lim(v, 0, 3); h->glide = 1.0f; break;
    case HS_SLIDE: h->s.slide[h->s.cur] = (uint8_t)lim(v, 0, SL_ALL); break;
    case HS_PULL: h->s.nudge[h->s.cur].less = (uint8_t)(100 - lim(v, 0, 100)); break;
    case HS_CHANCE: h->s.nudge[h->s.cur].miss = (uint8_t)(100 - lim(v, 0, 100)); break;
    case HS_ROLL: h->s.nudge[h->s.cur].roll = (uint8_t)lim(v, 0, HR_LOOP); break;
    case HS_MUTATE: o->mutate = (uint8_t)lim(v, 0, 100); break;
    case HS_REC:
        h->rec = v != 0;
        if (v) h->full = 0;
        h->top = v == 2;                 /* (1: it comes in wherever the loop is, empty or not: sessions from before) */
        if (hd_top(c)) { }
        else if (v && o->kind == HL_ONCE && !h->play[h->s.cur].on) h->play[h->s.cur].begun = hd_line(c);
        if (v && !h->due && h->queue >= 0) hd_go(c, h->queue);
        for (i = 0; i < HG_N; i++) h->key[i].down = 0;
        for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on) hd_let(c, i), h->hand[i].on = 1, h->hand[i].layer = h->hand[i].gi = -1, h->hand[i].fresh = h->hand[i].round = h->hand[i].wiped = 0, h->hand[i].wrote = 0;   /* a finger already down begins again with its next move */
        break;
    case HS_CHAIN: h->s.chain = (uint8_t)lim(v, 0, 2); break;
    case HS_ROUNDS: h->s.rounds = (uint8_t)lim(v, 1, 8); break;
    case HS_WAIT: h->s.wait = v != 0; h->glide = 1.0f; break;
    case HS_ERASE: h->erase = v != 0; for (i = 0; i < HD_HANDS; i++) h->hand[i].on = h->hand[i].on ? 1 : 0, h->hand[i].layer = h->hand[i].gi = -1; break;
    case HS_KIND:
        o->kind = (uint8_t)lim(v, 0, 2);
        o->rest = 0;
        h->glide = 1.0f;
        h->play[h->s.cur].on = h->play[h->s.cur].fire = 0;
        if (o->kind != HL_NEXT && h->s.main == h->s.cur) {   /* another one goes round now, if there is one */
            h->s.main = -1;
            for (i = 1; i < HD_LOOPS && h->s.main < 0; i++) if (h->s.loop[(h->s.cur + i) % HD_LOOPS].kind == HL_NEXT && hd_any(h, (h->s.cur + i) % HD_LOOPS)) h->s.main = (int8_t)((h->s.cur + i) % HD_LOOPS);
            if (h->s.main >= 0) h->play[h->s.main].begun = h->play[h->s.cur].begun;
        } else if (o->kind == HL_NEXT && h->s.main < 0) h->s.main = (int8_t)h->s.cur;
        else if (o->kind == HL_NEXT && h->s.main != h->s.cur) h->queue = h->s.cur;
        break;
    case HS_OFTEN: o->often = (uint8_t)lim(v, 0, 16); break;
    case HS_REST: o->rest = v != 0; h->glide = 1.0f; break;
    case HS_PIN: h->pin = v != 0; break;
    case HS_OLD: h->old = v != 0; break;
#ifdef K_STEPS
    case HS_PLAIN: h->plain = v != 0; break;
    case HS_BURIED: h->buried = v != 0; break;
#endif
    default: break;
    }
}
static int hd_off_it(sk_core *c, int f, int own)   /* the loops let go of a big dial: the open one's line goes (own), one of another that is heard now rests */
{
    hd_state *h = &c->hands;
    int i, n = 0;
    for (i = 0; i < HD_LAYERS; i++) {
        hd_layer *y = &h->s.layer[i];
        if (!y->on || y->lane != HD_BIG || y->f != f) continue;
        if (y->loop == h->s.cur ? !own : y->rest || !hd_sounds(c, y->loop)) continue;
        if (y->loop == h->s.cur) hd_drop(h, i);
        else y->rest = 1;
        n++;
    }
    for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on && h->hand[i].lane == HD_BIG && h->hand[i].f == f) h->hand[i].on = 0;
    h->rev++;
    return n;
}
int hd_home(sk_core *c, int f)
{
    int i, n = 0, any = 0;
    for (i = 0; i < HD_LAYERS; i++) any |= c->hands.s.layer[i].on && c->hands.s.layer[i].lane == HD_BIG && (f < 0 || c->hands.s.layer[i].f == f);
    if (any) hd_mark(c, 0, 0);
    for (i = 0; i < 4; i++) if (f < 0 || f == i) n += hd_off_it(c, i, 1), tn_do(c, O_MIDDLE, i, 0);
    return n;
}
#ifdef TN_ROOMY
/* One sound back as its preset made it, in one press. lf1m, 2026-12-31, after every preset of Low's voice and envelope, its LFO and Throw it: "try
 * everything to get it back". Each of those is a quarter of a sound, and with Rec on a loop brought all of it round again */
int hd_reset(sk_core *c, int l)
{
    hd_state *h = &c->hands;
    tn_drift *d;
    tn_sound home, was;
    int i, let, off, differs;
    if (l < 0 || l >= KL_N) return -1;
    d = &c->d[l];
    let = hd_loops_on(c, l);
    leant(c, l, &was);
    one_of(c, &home, d->has ? d->from : c->hand.name, l);
    differs = was.cut != home.cut || !tn_steps_same(&was, &home);
    for (i = 0; i < F_N; i++) differs |= *field(&was, i) != *field(&home, i);
    if (!differs && !let && d->on && !(c->mute >> l & 1)) return -1;
    enter(c, EV_TURN);
    wake_up(c, l); bring(c, l); in_front(c, l);
    for (i = 0; i < HD_LAYERS; i++) {
        hd_layer *y = &h->s.layer[i];
        if (!y->on || y->lane != l || !(let >> y->loop & 1)) continue;
        if (y->loop == h->s.cur) hd_drop(h, i);
        else y->rest = 1;
    }
    for (i = 0; i < HD_SIGNS; i++)
        if (h->s.sign[i].on && h->s.sign[i].lane == l && let >> (h->s.sign[i].on - 1) & 1) h->s.sign[i].on = 0;
    for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on && h->hand[i].lane == l) h->hand[i].on = 0;
    hd_taken(c, l, -1, ~0u);
    off = tn_who_is(c, WHO_SOLO);
    if (off && !h->ever[l]) tn_copy(&h->first[l], &c->hand.s[l], sizeof h->first[l]);
    h->kept[l] = off ? ~0u : 0u;         /* (in a solo it stays that way, as whatever a hand does there) */
    h->ever[l] |= h->kept[l];
    h->bent[l] = 0;
    h->wears[l] = 0;
    for (i = 0; i < SG_N; i++) h->by[l][i] = -1, h->since[l][i] = 0.0f;
    tn_copy(d->has ? &d->got : &c->hand.s[l], &home, sizeof home);
    d->lean = 0.0f;
    d->held = d->down = 0;
    round_of(c, l);
    c->snap |= (uint8_t)(1u << l);
    if (home.lfo.shape == SH_FLOODS) flood_in(c, l, 2.0f);
    remember(c); note_before(c);         /* (what a hand does next has its own step back, and that is to here) */
    h->rev++;
    hd_wear(c);
    return let;
}
void hd_one_is(const sk_core *c, int l, hd_one *o)
{
    const hd_state *h = &c->hands;
    int i;
    sk_zero(o, sizeof *o);
    o->lane = (uint8_t)lim(l, 0, KL_N - 1); l = o->lane;
    tn_copy(&o->before, &c->before, sizeof o->before); tn_copy(&o->d, &c->d[l], sizeof o->d); tn_copy(&o->d_before, &c->d_before[l], sizeof o->d);
    tn_copy(&o->s, &c->hand.s[l], sizeof o->s); tn_copy(&o->worn, &h->worn[l], sizeof o->s); tn_copy(&o->first, &h->first[l], sizeof o->s);
    o->bent = h->bent[l]; o->kept = h->kept[l]; o->ever = h->ever[l]; o->wears = h->wears[l]; o->had = c->had;
    for (i = 0; i < SG_N; i++) o->by[i] = h->by[l][i], o->since[i] = h->since[l][i];
    for (i = 0; i < HD_OUTS && o->outs < F_N; i++)
        if (h->out[i].lane == l && (h->out[i].used || h->out[i].had != 0.0f)) {
            const int k = o->outs++;
            o->out[k].on = (uint8_t)(h->out[i].used ? h->out[i].used : 128u); o->out[k].f = h->out[i].f;
            o->out[k].now = h->out[i].now; o->out[k].to = h->out[i].to; o->out[k].had = h->out[i].had; o->out[k].of = h->out[i].of;
        }
}
void hd_one_was(sk_core *c, const hd_one *o)
{
    hd_state *h = &c->hands;
    const int l = lim(o->lane, 0, KL_N - 1);
    int i, k;
    tn_copy(&c->before, &o->before, sizeof c->before); tn_copy(&c->d[l], &o->d, sizeof o->d); tn_copy(&c->d_before[l], &o->d_before, sizeof o->d);
    tn_copy(&c->hand.s[l], &o->s, sizeof o->s); tn_copy(&h->worn[l], &o->worn, sizeof o->s); tn_copy(&h->first[l], &o->first, sizeof o->s);
    h->bent[l] = o->bent; h->kept[l] = o->kept; h->ever[l] = o->ever; h->wears[l] = o->wears; c->had = o->had;
    for (i = 0; i < SG_N; i++) h->by[l][i] = o->by[i], h->since[l][i] = o->since[i];
    for (i = 0; i < HD_OUTS; i++) if (h->out[i].lane == l) h->out[i].used = 0, h->out[i].had = 0.0f;
    for (i = k = 0; i < HD_OUTS && k < o->outs; i++) {
        if (h->out[i].used || h->out[i].had != 0.0f) continue;
        h->out[i].lane = (uint8_t)l; h->out[i].f = o->out[k].f;
        h->out[i].used = h->out[i].on = (uint8_t)(o->out[k].on & 127u);
        h->out[i].now = o->out[k].now; h->out[i].to = o->out[k].to; h->out[i].had = o->out[k].had; h->out[i].of = o->out[k].of;
        k++;
    }
    c->snap |= (uint8_t)(1u << l);
    h->rev++;
    hd_wear(c);
}
#endif
int hd_here(sk_core *c, int f, float v)
{
    hd_state *h = &c->hands;
    hd_layer *y;
    float lo, hi, base;
    int i, k, b;
    if (f < 0 || f > 3) return -1;
    hd_mark(c, 0, 0);
    for (i = k = 0; i < HD_PAGES && k < h->s.loop[h->s.cur].bars; i++) k += !h->used[i];
    i = hd_find(c, h->s.cur, HD_BIG, f);
    if (i >= 0) for (y = &h->s.layer[i], b = 0; b < h->s.loop[h->s.cur].bars; b++) k += y->page[b] != 0;
    if (k < h->s.loop[h->s.cur].bars) { h->full = 1; return -1; }   /* (no room for all of it: nothing is touched) */
    if ((k = i) < 0 && (k = hd_new(c, h->s.cur, HD_BIG, f)) < 0) return -1;
    hd_off_it(c, f, 0);
    y = &h->s.layer[k];
    y->amount = 100; y->shift = 0; y->smooth = 0; y->rest = 0;
    hd_ends(c, HD_BIG, f, &lo, &hi, &base);
    i = hd_int(hd_place(p_clamp(v, lo, hi), lo, hi) - hd_place(base, lo, hi));
    for (k = 0; k < hd_len(&h->s.loop[h->s.cur]); k++) hd_put(h, y, k, i);
    h->rev++;
    return 0;
}
void hd_ask(sk_core *c, int what, int b)
{
    hd_state *h = &c->hands;
    int is = 0;
    if (what == HO_BARS || what == HO_WIPE || what == HO_KEEP || what == HO_LIFT || what == HO_SIGN || what == HO_HOLE) hd_mark(c, what == HO_BARS, 0);
    switch (what) {
    case HO_PICK: hd_pick(c, b); break;
    case HO_FIRE: hd_fire(c, b); break;
    case HO_BARS: hd_bars(c, b); break;
    case HO_WIPE: hd_wipe(c, b, 0, 32000); break;
    case HO_KEEP: hd_keep(c); break;
    case HO_GRAB: { const int was = h->marked; hd_mark(c, 0, 1); if ((is = hd_grab(c, b)) < 0 && was != 1) h->marked = 0; } break;
    case HO_LIFT: is = hd_lift(c, b); break;
    case HO_BACK: is = hd_undo(c, b); break;
    case HO_SIGN: hd_sign_off(c, b); break;
    case HO_HOLE: { const int n = hd_cell(h->s.loop[h->s.cur].bars); hd_hole(c, b * n, (b + 1) * n, hd_holes(c, b) != 1); } break;
    case HO_HOME: is = hd_home(c, b); break;
    case HO_CATCH: { const int was = h->marked; hd_mark(c, 0, 1); if ((is = hd_catch(c, b)) < 0 && was != 1) h->marked = 0; } break;
    case HO_LET: hd_let_go(c); break;
    case HO_REST: if (b >= 0 && b < HD_LAYERS) hd_edit(c, b, HE_REST, !h->s.layer[b].rest); break;
    default: return;
    }
    h->what = (int8_t)what;
    h->answer = (int8_t)is;
    h->said++;
}
static int hd_undone(sk_core *c, int to)   /* there was no room for all of it: half a loop is none */
{
    hd_state *h = &c->hands;
    int i;
    for (i = 0; i < HD_LAYERS; i++) if (h->s.layer[i].on && h->s.layer[i].loop == to) hd_drop(h, i);
    for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == to + 1) h->s.sign[i].on = 0;
    h->full = 1;
    return -1;
}
static int hd_free(const hd_state *h)    /* the open one, if there is nothing in it; or the next. The second eight only when the first are all in use */
{
    int i;
#ifdef TN_ROOMY
    if (h->into) return h->into - 1;
    if (!hd_any(h, h->s.cur)) return h->s.cur;
#endif
    for (i = 0; i < 8; i++) if (!hd_any(h, (h->s.cur + i) % 8)) return (h->s.cur + i) % 8;
    for (i = 8; i < HD_LOOPS; i++) if (!hd_any(h, i)) return i;
    return -1;
}
#ifdef TN_ROOMY
/* CATCH is pressed for what has just been heard, and that is gone a moment later. So with no loop free (or no room for all of it) what it is to be made of is put
 * aside, and the page asks which loop makes way */
static struct hd_aside *hd_mine(const sk_core *c) { return c->hands.shelf ? &c->hands.shelf->of[tn_loops_of(c)] : 0; }   /* this scene's place for it */
static int hd_hold(sk_core *c, int kind, int bars)
{
    hd_state *h = &c->hands;
    struct hd_aside *a = hd_mine(c);
    int i;
    if (h->into || !a || a->kind) return -1;   /* (it is on its way out of there; or one waits already, and that one stays) */
    a->kind = (uint8_t)kind; a->bars = (uint8_t)bars; a->under = h->under;
    a->seen = h->seen; a->newest = h->newest; a->log_n = h->log_n; a->now = h->now;
    if (kind == HA_HEARD) for (i = 0; i < HD_BARS * HD_PT; i++) a->frame[i] = h->frame[i];
    else for (i = 0; i < HD_LOG; i++) a->log[i] = h->log[i];
    h->log_n = 0;                        /* (caught is caught: the same hands aren't there to be caught again) */
    return -1;
}
static void hd_trade(hd_state *h, struct hd_aside *a)   /* what is aside, and what is heard and done now: the one for the other */
{
    uint32_t t;
    int i;
    t = h->seen; h->seen = a->seen; a->seen = t;
    t = h->newest; h->newest = a->newest; a->newest = t;
    t = h->log_n; h->log_n = a->log_n; a->log_n = t;
    if (a->kind == HA_HEARD) {
        for (i = 0; i < HD_BARS * HD_PT; i++) { const struct hd_frame f = h->frame[i]; h->frame[i] = a->frame[i]; a->frame[i] = f; }
        return;
    }
    t = h->now; h->now = a->now; a->now = t;
    for (i = 0; i < HD_LOG; i++) { const hd_was w = h->log[i]; h->log[i] = a->log[i]; a->log[i] = w; }
}
void hd_empty(sk_core *c, int l)
{
    hd_state *h = &c->hands;
    int i;
    if (l < 0 || l >= HD_LOOPS) return;
    hd_undone(c, l);
    hd_full(h, l);
    h->play[l].on = h->play[l].fire = 0;
    for (i = 0; i < HD_HANDS; i++) h->hand[i].layer = h->hand[i].gi = -1;
    h->full = 0;
    h->glide = 1.0f;
    h->rev++;
}
int hd_aside_in(sk_core *c, int l)
{
    hd_state *h = &c->hands;
    hd_shelf *z = h->shelf;
    struct hd_aside *a = hd_mine(c);
    int i, is;
    if (!a || !a->kind || l >= HD_LOOPS || (l < 0 && (l = hd_free(h)) < 0)) return -1;
    z->s = h->s;
    for (i = 0; i < HD_PAGES; i++) z->used[i] = h->used[i];
    for (i = 0; i < HD_LOOPS; i++) z->on[i] = h->play[i].on, z->fire[i] = h->play[i].fire;
    hd_empty(c, l);
    hd_trade(h, a);
    h->into = (uint8_t)(l + 1);
    h->under = a->under;
    is = a->kind == HA_HEARD ? hd_catch(c, a->bars) : hd_grab(c, a->bars);
    h->into = h->under = 0;
    hd_trade(h, a);
    if (is >= 0) { a->kind = HA_NONE; return is; }
    h->s = z->s;
    for (i = 0; i < HD_PAGES; i++) h->used[i] = z->used[i];
    for (i = 0; i < HD_LOOPS; i++) h->play[i].on = z->on[i], h->play[i].fire = z->fire[i];
    h->full = 1;
    h->rev++;
    return -1;
}
void hd_shelve(sk_core *c, hd_shelf *on) { c->hands.shelf = on; }
int hd_waits(const sk_core *c) { const struct hd_aside *a = hd_mine(c); return a ? a->kind : HA_NONE; }
void hd_aside_off(sk_core *c) { struct hd_aside *a = hd_mine(c); if (a) a->kind = HA_NONE; }
int hd_tight(const sk_core *c)
{
    const hd_state *h = &c->hands;
    int i, y = 0, p = 0, g = 0;
    for (i = 0; i < HD_LAYERS; i++) y += !h->s.layer[i].on;
    for (i = 0; i < HD_PAGES; i++) p += !h->used[i];
    for (i = 0; i < HD_SIGNS; i++) g += !h->s.sign[i].on;
    return y < 32 || p < 160 || g < 48;
}
#define HD_HOLD(c, kind, bars) hd_hold(c, kind, bars)
#else
#define HD_HOLD(h, kind, bars) (-1)
#endif
static int hd_layer_to(sk_core *c, int i, int to)   /* a layer again, in another loop. -1: no room */
{
    hd_state *h = &c->hands;
    const hd_layer *y = &h->s.layer[i];
    hd_layer *z;
    int b, j, k = hd_new(c, to, y->lane, y->f);
    if (k < 0) return -1;
    z = &h->s.layer[k];
    z->on = y->on; z->voice = y->voice; z->lock = y->lock; z->smooth = y->smooth; z->rest = y->rest; z->amount = y->amount; z->shift = y->shift;
    for (b = 0; b < HD_BARS; b++)
        if (y->page[b] && (j = hd_page(h))) { z->page[b] = (uint16_t)j; tn_copy(h->s.pt[j - 1], h->s.pt[y->page[b] - 1], HD_PT); }
    for (b = 0; b < HD_TAPS; b++)
        if (h->s.tap[b].layer == i + 1 && (j = hd_tap_new(h, k, h->s.tap[b].v, h->s.tap[b].a, h->s.tap[b].n)) >= 0) {
            h->s.tap[j].speed = h->s.tap[b].speed;
            h->heard[j] = h->heard[b] ? h->heard[b] - (uint32_t)b + (uint32_t)j : 0u; h->skip[j] = h->skip[b];
        }
    return k;
}
int hd_copy(sk_core *c)                  /* the open loop into the next empty place. -1: there is none, or no room */
{
    hd_state *h = &c->hands;
    int i, to = hd_free(h);
    const int from = h->s.cur;
    uint8_t mine[HD_LAYERS];
    if (to < 0 || to == from) return -1;
    h->full = 0;
    h->s.loop[to] = h->s.loop[from];
    h->play[to].begun = h->play[from].begun;
    h->play[to].kept_to = h->play[from].kept_to;
    h->play[to].on = h->play[to].fire = 0;
    for (i = 0; i < HD_LAYERS; i++) mine[i] = h->s.layer[i].on && h->s.layer[i].loop == from;
    for (i = 0; i < HD_LAYERS; i++) if (mine[i] && hd_layer_to(c, i, to) < 0) break;
    h->s.slide[to] = h->s.slide[from];
    for (i = 0; i < HD_SIGNS; i++) {
        int j;
        if (h->s.sign[i].on != from + 1) continue;
        for (j = 0; j < HD_SIGNS && h->s.sign[j].on; j++) { }
        if (j == HD_SIGNS) { h->full = 1; break; }
        h->s.sign[j] = h->s.sign[i]; h->s.sign[j].on = (uint8_t)(to + 1);
    }
    if (h->full) return hd_undone(c, to);
    h->s.nudge[to] = h->s.nudge[from];
    FROM_COPY(h, to, from);
    h->rev++;
    return to;
}
/* one move out of its loop, into one of its own that comes ONCE: the bars it moves in, on the beats it was on */
int hd_lift(sk_core *c, int layer)
{
    hd_state *h = &c->hands;
    hd_layer *y, *z;
    hd_loop *o, *k;
    int i, j, a, n, to, bar, first = HD_BARS, last = -1;
    if (layer < 0 || layer >= HD_LAYERS || !h->s.layer[layer].on || (to = hd_free(h)) < 0) return -1;
    y = &h->s.layer[layer];
    o = &h->s.loop[y->loop];
    k = &h->s.loop[to];
    bar = y->lane == HD_KEY ? hd_long(o) / o->bars : HD_PT;   /* (a bar of the loop's: four of the band's at 1/4) */
    if (y->lane == HD_KEY) {
        for (i = 0; i < HD_TAPS; i++) {
            if (h->s.tap[i].layer != layer + 1 || !hd_tap_is(h, &h->s.tap[i], &a, &n)) continue;
            a = (int)hd_mod(a, (uint32_t)hd_long(o));
            j = (a + n - 1) / bar; j = j >= o->bars ? o->bars - 1 : j;
            if (a / bar < first) first = a / bar;
            if (j > last) last = j;
        }
    } else
        for (i = 0; i < hd_len(o); i++) {
            const float v = hd_read(h, y, (float)i, hd_len(o));
            if (v < 0.008f && v > -0.008f) continue;
            if (i / bar < first) first = i / bar;
            last = i / bar;
        }
    if (last < 0) return -1;
    h->full = 0;
    *k = *o;
    h->s.slide[to] = SL_CUT;
    hd_full(h, to);
    k->kind = HL_ONCE; k->often = 0; k->rest = 0; k->mutate = 0;
    if ((i = hd_layer_to(c, layer, to)) < 0 || h->full) return hd_undone(c, to);
    z = &h->s.layer[i];
    if (z->lane == HD_KEY) {
        for (j = 0; j < HD_TAPS; j++)
            if (h->s.tap[j].layer == i + 1) {
                if (!hd_tap_is(h, &h->s.tap[j], &a, &n)) { h->s.tap[j].layer = 0; continue; }
                a = (int)hd_mod(a, (uint32_t)hd_long(o)) - first * bar;
                h->s.tap[j].a = (int16_t)a; h->s.tap[j].n = (int16_t)n; h->s.tap[j].speed = o->speed;
            }
        z->shift = 0;
    } else {
        hd_bake(h, z);
        for (j = 0; j < HD_BARS; j++)
            if (z->page[j] && (j < first || j > last)) { h->used[z->page[j] - 1] = 0; z->page[j] = 0; }
        for (j = 0; j < HD_BARS; j++) z->page[j] = j + first < HD_BARS ? z->page[j + first] : 0;
    }
    k->bars = (uint8_t)(last - first + 1);
    h->play[to].on = h->play[to].fire = 0;
    h->play[to].kept_to = 0.0f;
    hd_drop(h, layer);
    h->rev++;
    return to;
}
static void hd_as_it_was(hd_state *h, int l, int i, uint32_t from, int pass, float m, int skips)   /* a layer as MUTATE played it in that round, written into it. l: the loop it was played in */
{
    hd_layer *y = &h->s.layer[i];
    const hd_loop *o = &h->s.loop[l];
    const int n = hd_len(o);
    int j, a, len;
    if (y->lane == HD_KEY) {
        for (j = 0; j < HD_TAPS; j++) {
            hd_tap *q = &h->s.tap[j];
            if (q->layer != i + 1 || !hd_tap_is(h, q, &a, &len)) continue;
            if (skips && h->skip[j] && h->heard[j] == (uint32_t)((pass + 1) * HD_TAPS + j)) { q->layer = 0; continue; }
            a = hd_sooner(h, j, a, len, pass, m);
            q->a = (int16_t)(q->a + a); q->n = (int16_t)(q->n - a);
            if (q->a < 0) q->n = (int16_t)(q->n + q->a), q->a = 0;
        }
        return;
    }
    for (j = 0; j < n; j++) h->tmp[j] = (int8_t)hd_int(hd_strayed(h, y, (float)j, n, (float)from + 0.5f / hd_speed(o) * (float)j, m));
    y->amount = 100; y->shift = 0; y->smooth = 0;
    hd_write_tmp(h, y, n);
}
void hd_keep(sk_core *c)                 /* what MUTATE makes of this round is what is written from now on. (Pressed just after a seam, it is the round before that was meant) */
{
    hd_state *h = &c->hands;
    const int l = h->s.cur;
    const uint32_t round = hd_round(&h->s.loop[l]), n16 = c->b.step ? c->b.step - 1u : 0u, been = n16 - h->play[l].begun, in = been % round;
    const int late = in * 8u < round && been >= round;
    const uint32_t from = n16 - in - (late ? round : 0u);
    const float m = hd_much(h, l, (float)from);
    int i;
    hd_settle(h, l, l, (been / round - (uint32_t)late) * round);
    h->rev++;
    if (m <= 0.0f || h->play[l].kept_to > (float)from) return;
    for (i = 0; i < HD_LAYERS; i++)
        if (h->s.layer[i].on && h->s.layer[i].loop == l && !h->s.layer[i].lock) hd_as_it_was(h, l, i, from, (int)(been / round) - late, m, 0);
    if (!late) h->play[l].kept_to = (float)(from + round);
    h->rev++;
}
int hd_last(sk_core *c)                  /* the last whole time round, as it was played, into a loop of its own; the open one is left as it is. -1: there was none, or no room */
{
    hd_state *h = &c->hands;
    const int l = h->s.cur;
    const uint32_t round = hd_round(&h->s.loop[l]), n16 = c->b.step ? c->b.step - 1u : 0u, been = n16 - h->play[l].begun;
    const uint32_t from = n16 - been % round - round;
    int i, to;
    float m;
    if (been < round || !hd_any(h, l) || (to = hd_copy(c)) < 0) return -1;
    m = hd_much(h, l, (float)from);
    for (i = 0; i < HD_LAYERS && m > 0.0f; i++)
        if (h->s.layer[i].on && h->s.layer[i].loop == to) hd_as_it_was(h, l, i, from, (int)(been / round) - 1, m, 1);
    h->s.loop[to].mutate = 0;
    hd_settle(h, l, to, been / round * round - round);
    return to;
}
/* the last so many bars of what the hands did, as a loop that is going round already: into this one if it is empty, or the next that is. The dials go back to
 * where they stood before. Gives which it is; -1: the hands did nothing, or there is no room */
int hd_grab(sk_core *c, int bars)
{
    hd_state *h = &c->hands;
    int i, to, at = 0;
    uint32_t j, first, n, end = h->now, line = 2u * hd_line(c);
    bars = lim(bars, 1, HD_BARS);
    n = (uint32_t)bars * HD_PT;
    if (!h->log_n) return -1;
    first = h->log_n > HD_LOG ? h->log_n - HD_LOG : 0u;
    while (first < h->log_n && end - h->log[first % HD_LOG].at >= n) first++;   /* (it began longer ago) */
    if (first == h->log_n) return -1;
    if ((to = hd_free(h)) < 0) return HD_HOLD(c, HA_HANDS, bars);
    h->full = 0;
    { const hd_loop o = { (uint8_t)bars, 2, 0, HL_NEXT, 0, 0 }; h->s.loop[to] = o; h->s.slide[to] = SL_CUT; hd_full(h, to); }
    for (j = first; j < h->log_n; j++) {
        const hd_was *w = &h->log[j % HD_LOG];
        hd_layer *y;
        float lo = 0.0f, hi = 100.0f, x;
        uint32_t t, k, till = end, base = j, after = first;
#ifdef TN_ROOMY
        if (w->f >= HD_ODD) continue;
#endif
        if (w->lane < HD_BIG && w->f >= F_N) {   /* a preset */
            tn_sound s;
            tn_copy(&s, tn_heard(c, w->lane), sizeof s);
            preset_in(c, &s, w->f - F_N, (int)w->v);
            if (hd_sign_put(c, to, w->lane, w->f - F_N, (int)hd_mod((int32_t)(w->at - line), n), &s) < 0) break;
            at++;
            continue;
        }
        for (k = first; k < j && w->lane < HD_BIG && hd_part(w->f) >= 0; k++)   /* (since the last preset of its kind: it is on top of that one) */
            if (h->log[k % HD_LOG].lane == w->lane && h->log[k % HD_LOG].f == F_N + hd_part(w->f)) after = k + 1u;
        for (k = after; k < j; k++)      /* where it stood before the first of them */
            if (h->log[k % HD_LOG].lane == w->lane && h->log[k % HD_LOG].f == w->f && h->log[k % HD_LOG].voice == w->voice) { base = k; break; }
        if (w->lane == HD_KEY && w->v == 0.0f) continue;
        for (k = j + 1u; k < h->log_n; k++)
            if (h->log[k % HD_LOG].lane == w->lane && (h->log[k % HD_LOG].f == w->f || (w->lane < HD_BIG && hd_part(w->f) >= 0 && h->log[k % HD_LOG].f == F_N + hd_part(w->f)))) { till = h->log[k % HD_LOG].at; break; }
        for (i = 0; i < HD_LAYERS; i++)
            if (h->s.layer[i].on && h->s.layer[i].loop == to && h->s.layer[i].lane == w->lane && h->s.layer[i].f == w->f && h->s.layer[i].voice == w->voice) break;
        if (i == HD_LAYERS && (i = hd_new(c, to, w->lane, w->f)) < 0) break;
        y = &h->s.layer[i];
        y->voice = w->voice;
        if (w->lane < HD_BIG) {
            int a, b;
            tn_ends(tn_heard(c, w->lane), w->f, &a, &b);
            if (w->f < K_PROPS && voice_of(tn_heard(c, w->lane)) != w->voice) { a = tn_prop_of(w->voice, w->f)->lo; b = tn_prop_of(w->voice, w->f)->hi; }
            lo = (float)a; hi = (float)b;
        }
        at++;
        if (w->lane == HD_KEY) {
            t = till > w->at ? till - w->at : 1u;
            hd_tap_new(h, i, (int)w->v, (int)hd_mod((int32_t)(w->at - line), n), (int)(t < n ? t : n));
            continue;
        }
        x = hd_place(w->v, lo, hi) - hd_place(h->log[base % HD_LOG].base, lo, hi);
        for (t = w->at; t != till && t - w->at < n; t++)
            hd_put(h, y, (int)hd_mod((int32_t)(t - line), n), hd_int(x));
        if (base == j) {   /* and back there with the dial itself, unless a loop had it */
            if (w->lane == HD_BIG) c->p[w->f] = (int16_t)(w->base + 0.5f), c->sway[w->f] = 0.0f;
            else if (w->f >= K_PROPS || voice_of(tn_heard(c, w->lane)) == w->voice) {
                tn_sound now, *q = &now;
                int v = (int)(w->base + (w->base < 0.0f ? -0.5f : 0.5f));
                tn_copy(q, tn_heard(c, w->lane), sizeof now);
                if (w->f == F_TO) { const int r = to_prop(voice_of(q), v); v = r < 0 ? TO_LEVEL : to_of(voice_of(q), r); }
                if (w->f == F_NAME) v += k_phrase_first(KL_N);
                *field(q, w->f) = (int16_t)v;
                hd_put_in(&c->hand.s[w->lane], q, w->f, 0);
                if (c->d[w->lane].has) hd_put_in(&c->d[w->lane].got, q, w->f, 0);
            }
        }
    }
    if (h->full || !at) {
        const uint8_t none = h->full;    /* (for the very first of them, perhaps) */
        for (i = 0; i < HD_LAYERS; i++) if (h->s.layer[i].on && h->s.layer[i].loop == to) hd_drop(h, i);
        for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == to + 1) h->s.sign[i].on = 0;
        h->full = none;
        return none ? HD_HOLD(c, HA_HANDS, bars) : -1;
    }
    if (h->s.main >= 0 && h->s.main != to && hd_any(h, h->s.main)) {   /* the hands were on top of a loop that goes round: so is this */
        h->s.loop[to].kind = HL_UNDER;
        h->s.cur = (uint8_t)to;
        h->play[to].begun = hd_line(c);
        h->glide = 1.0f;
    } else {
        h->s.cur = (uint8_t)(h->s.main < 0 ? 0 : h->s.main);
        hd_go(c, to);
        h->s.cur = (uint8_t)to;
    }
    h->due = 0; h->had = 1;              /* (whatever waited for its bar: this one is there now) */
    h->log_n = 0;                        /* (once is enough: the same hands again would be a loop of this loop) */
    h->rev++;
    return to;
}

#ifdef TN_ROOMY
/* CATCH, on every page but GENERATIVE's (there it is hd_catch). lf1m, 2026-12-31, after THROW IT: "told 'nothing your hands to catch'"; "random things moved the hands for me
 * not my own hands, but still a good thing to be able to catch". So it never says no to that: dials, keys and presets become a loop of just those, that others go on
 * beside (hd_grab). With a throw in those bars, sounds put out and back, or hands that did nothing, it is all of what was heard (hd_catch), and a solo stays a solo.
 * One mute alone is no reason: it is how it is now, in either */
int hd_take(sk_core *c, int bars)
{
    hd_state *h = &c->hands;
    const uint32_t n = (uint32_t)lim(bars, 1, HD_BARS) * HD_PT;
    uint32_t j, hands = 0, odd = 0;
    int is;
    for (j = h->log_n > HD_LOG ? h->log_n - HD_LOG : 0u; j < h->log_n; j++) {
        const hd_was *w = &h->log[j % HD_LOG];
        if ((int32_t)(h->now - w->at) >= (int32_t)n) continue;
        if (w->f >= HD_ODD) odd += w->f == HD_THROWN ? 2u : 1u; else hands++;
    }
    if (hands && odd < 2u && ((is = hd_grab(c, bars)) >= 0 || h->full)) return is;
    h->under = (uint8_t)(1 + c->alone);
    is = hd_catch(c, bars);
    h->under = 0;
    return is;
}
#endif

float hd_line_at(const sk_core *c, int layer, int i)   /* a layer as it is written and edited, without MUTATE: for a picture of it */
{
    const hd_layer *y = &c->hands.s.layer[layer];
    const int n = hd_len(&c->hands.s.loop[y->loop]);
    return y->lane == HD_KEY ? 0.0f : hd_read(&c->hands, y, (float)i, n);
}

/* ------------------------------------------------------------ as it plays --- */
static void hd_aim(hd_state *h, int lane, int f, float to, int rank, int old)   /* what a loop, one that came ONCE or a hand has a dial do (HW_, who.h). Loops add up; the others take it over. old: it turns on what it waits for */
{
    int i, at = -1;
    for (i = 0; i < HD_OUTS; i++) {
        if (h->out[i].used && h->out[i].lane == lane && h->out[i].f == f) { at = i; break; }
        if (!h->out[i].used && at < 0) at = i;
    }
    if (at < 0) return;
    if (!h->out[at].used) h->out[at].now = h->out[at].had = 0.0f;
    h->out[at].used |= old ? 3 : 1;
    if (rank < h->out[at].on) return;
    h->out[at].to = rank == h->out[at].on && rank < HW_HAND ? p_clamp(h->out[at].to + to, -1.0f, 1.0f) : to;
    h->out[at].on = (uint8_t)rank;
    h->out[at].lane = (uint8_t)lane; h->out[at].f = (uint8_t)f;
}
static float hd_big(const hd_state *h, int f)   /* how far a big dial is moved, in its own numbers */
{
    int i;
    for (i = 0; i < HD_OUTS; i++) if (h->out[i].used && h->out[i].lane == HD_BIG && h->out[i].f == f) return 100.0f * h->out[i].now;
    return 0.0f;
}
static const tn_sound *hd_sound(const sk_core *c, int l, const tn_sound *s, tn_sound *own)   /* the sound as the hands have it; own: room for that */
{
    const hd_state *h = &c->hands;
    const tn_sound *is = s;
    int i;
    for (i = 0; i < HD_OUTS; i++) {
        int lo, hi, v, f = h->out[i].f;
        float x;
        if (!h->out[i].used || h->out[i].lane != l) continue;
        if (is == s) { tn_copy(own, s, sizeof *own); is = own; }
        tn_ends(s, f, &lo, &hi);
        x = hd_value(hd_place((float)tn_field(s, f), (float)lo, (float)hi) + h->out[i].now, (float)lo, (float)hi);
        v = lim((int)(x + (x < 0.0f ? -0.5f : 0.5f)), lo, hi);
        if (h->out[i].used & 2 && h->out[i].on && !(TN_LED(c) >> l & 1 && h->out[i].on < 3)) wake(own, f, v);   /* (a caught loop is what was heard, dials that wait for others and all) */
        if (f == F_TO) { v = to_prop(voice_of(s), v); v = v < 0 ? TO_LEVEL : to_of(voice_of(s), v); }
        if (f == F_NAME) v += k_phrase_first(KL_N);
        *field(own, f) = (int16_t)v;
    }
    return is;
}
static void hd_bar(sk_core *c)           /* at a bar line: which loops */
{
    hd_state *h = &c->hands;
    const uint32_t line = hd_line(c);
    if (h->rec && h->due) hd_start(c);
    const int main = h->s.main;
    const uint32_t round = main >= 0 ? hd_round(&h->s.loop[main]) : 64u, been = main >= 0 ? line - h->play[main].begun : line, in = been % round;
    int i, to = -1, n = 0, busy = !tn_lets(c, WM_TURN);   /* (who.h) */
    if (h->queue >= 0) hd_go(c, h->queue);
    else if (!in && been) {
        h->turns++;
        if (!busy && h->s.chain && been >= round * h->s.rounds) {
            for (i = 1; i < HD_LOOPS; i++) {
                const int j = (lim(main, 0, HD_LOOPS - 1) + i) % HD_LOOPS;
                if (!hd_any(h, j) || h->s.loop[j].kind != HL_NEXT) continue;
                n++;
                if (h->s.chain == HC_ORDER) { to = to < 0 ? j : to; continue; }
                if (n == 1 || k_hash(line, (uint32_t)j, 321u) * (float)n < 1.0f) to = j;
            }
            if (to >= 0) hd_go(c, to);
        }
    }
    for (i = 0; i < HD_LOOPS; i++) {     /* what comes ONCE ends where the one that goes round does */
        const hd_loop *o = &h->s.loop[i];
        const uint32_t mine = (hd_round(o) + 15u) & ~15u;
        if (o->kind != HL_ONCE || h->play[i].on || tn_who_is(c, WHO_WAIT) || (h->rec && i == h->s.cur)) continue;
        if (!h->play[i].fire && !(o->often && tn_lets(c, WM_ONCE) && (h->turns + 1u) % o->often == 0u && (mine >= round ? !in : round - in == mine) && hd_any(h, i))) continue;
        h->play[i].fire = 0;
        h->play[i].on = 1;
        h->play[i].begun = line;
    }
}
#include "nudges.h"
#include "catch.h"
#ifdef TN_ROOMY
static void preset_in(const sk_core *c, tn_sound *s, int part, int a);
#include "blocks.h"
#endif

static void hd_look(sk_core *c, float by)   /* every TN_CTL samples, before the dials are looked at. by: bars since the last */
{
    hd_state *h = &c->hands;
    const float len = P_SR * 15.0f / c->b.bpm, k = by > 0.0f ? by : (float)TN_CTL / bar(c);
    const uint32_t step = c->b.step ? c->b.step - 1u : 0u;
    const int cur = h->s.cur;
    float in, q;
    int i, g, l, still;
    if (h->rec && h->top && !h->due && h->rev != h->had_rev) {   /* emptied while REC is lit (CLEAR, UNDO, its last row): it is a new loop again */
        const int had = h->had;
        h->had = hd_any(h, cur) != 0;
        h->had_rev = h->rev;
        if (had && !h->had) hd_top(c);
    }
    uint8_t held = 0, outs = 0, on[HD_LOOPS];
    if (h->was_step != step || !h->ran) {
        if (h->ran && step - h->was_step > 64u) {   /* the band's own count was moved: the loops go along, and the diary begins again */
            for (i = 0; i < HD_LOOPS; i++) h->play[i].begun += (step - h->was_step) & ~15u;
            h->log_n = 0;
            h->dropped = step;
            for (g = 0; g < HG_N; g++) h->key[g].down = 0;
        }
        for (i = 0; i < HD_LOOPS; i++)
            if (h->play[i].on && step - h->play[i].begun >= hd_round(&h->s.loop[i])) h->play[i].on = 0, h->glide = 1.0f;
        if (!c->stopped && (step & 15u) == 0u && h->ran) hd_bar(c);
        h->was_step = step;
        h->ran = 1;
    }
    in = c->stopped ? h->in : p_clamp(1.0f - c->b.due / len, 0.0f, 0.999f);
    h->in = in;
    h->t = (float)step + in;
    h->now = 2u * step + (in >= 0.5f);
    h->glide = h->glide > 4.0f * k ? h->glide - 4.0f * k : 0.0f;   /* a beat */
    for (l = 0; l < HD_LOOPS; l++) {
        const hd_loop *o = &h->s.loop[l];
        on[l] = (uint8_t)hd_sounds(c, l);
        q = 2.0f * ((float)hd_mod((int32_t)(step - h->play[l].begun), hd_round(o)) + in) * hd_speed(o);
        h->play[l].at = q < (float)hd_len(o) - 0.001f ? q : (float)hd_len(o) - 0.001f;
        if (l == cur && h->rec && h->due) h->play[l].at = 0.0f;
        hd_room(h, l, on[l], step - h->play[l].begun, 16.0f * k);
    }
    hd_wear(c);
    still = tn_stands_still(c);          /* (what the loops did last stays, and only a hand is asked) */
    if (h->stood && !still) {            /* it is let go: over a beat */
        h->glide = 1.0f;
        for (i = 0; i < HD_OUTS; i++) h->out[i].had = 0.0f;
    }
    h->stood = (uint8_t)still;
    for (i = 0; i < HD_OUTS && !still; i++) h->out[i].on = 0, h->out[i].used &= 1, h->out[i].to = 0.0f;
    h->idle += (float)TN_CTL / P_SR;
    for (i = 0; i < HD_HANDS; i++)
        if (h->hand[i].on && h->hand[i].knob && (h->hand[i].still += (float)TN_CTL / P_SR) > 0.35f) hd_let(c, i);
    /* the loops' dials */
    for (i = 0; i < HD_LAYERS; i++) {
        const hd_layer *y = &h->s.layer[i];
        int f;
        if (!y->on || y->lane == HD_KEY) continue;
        l = y->loop;
        h->is[i] = hd_strayed(h, y, h->play[l].at, hd_len(&h->s.loop[l]), h->t, hd_much(h, l, h->t));
        if (h->play[l].off > 0.0f) h->is[i] *= 1.0f - h->play[l].off;
        f = hd_field(c, y);
        h->asleep[i] = f < 0;
        if (f >= 0 && on[l] && !y->rest && h->play[l].off < 1.0f && !still) hd_aim(h, y->lane, f, h->is[i], h->s.loop[l].kind == HL_ONCE ? HW_ONCE : HW_LOOP, y->on == 1);
    }
    if (!still) small_look(c, step, in, by);
    h->pass = 0;
    /* the hands: heard, and written into the open loop */
    for (i = 0; i < HD_HANDS; i++) {
        float lo, hi, base, x, w;
        const int lane = h->hand[i].lane, f = h->hand[i].f, n = hd_len(&h->s.loop[cur]), gi = (int)h->play[cur].at;
        int j, p;
        if (h->hand[i].on != 2 || !h->hand[i].over) continue;
        hd_ends(c, lane, f, &lo, &hi, &base);
        x = hd_place(h->hand[i].v, lo, hi) - hd_place(base, lo, hi);
        if (h->erase) x = 0.0f, h->hand[i].wiped = 1;
        hd_aim(h, lane, f, x, HW_HAND, h->old);
        if (!(h->rec || h->erase) || h->due || h->hand[i].gi == gi) continue;
        w = x;                           /* what is written is what the other loops don't do already */
        for (j = 0; j < HD_LAYERS && !h->erase && h->s.loop[cur].kind != HL_ONCE; j++) {
            const hd_layer *y = &h->s.layer[j];
            if (y->on && y->lane == lane && y->loop != cur && on[y->loop] && !y->rest && h->s.loop[y->loop].kind != HL_ONCE && hd_field(c, y) == f) w -= h->is[j];
        }
        if (h->hand[i].layer < 0) {
            const uint32_t now = h->now;
            int is = hd_find(c, cur, lane, f);
            if (is >= 0 || !h->erase) hd_mark(c, 1, 0);
            h->hand[i].start = (int16_t)gi;
            if (is < 0 && !h->erase) {
                h->hand[i].fresh = 1;
                if ((is = hd_new(c, cur, lane, f)) >= 0) h->young[is] = now + (uint32_t)hd_long(&h->s.loop[cur]), h->born[is] = (int16_t)gi;
            } else if (is >= 0 && h->hand[i].knob && (int32_t)(h->young[is] - now) > 0) {   /* a knob that stood still for a moment: it is the same first round yet */
                h->hand[i].fresh = 1;
                h->hand[i].start = h->born[is];
                h->hand[i].round = gi < h->born[is];
            }
            h->hand[i].layer = (int16_t)is;
            if (is >= 0) hd_bake(h, &h->s.layer[is]);
            h->hand[i].last = w;
        }
        if (h->hand[i].layer >= 0) {
            hd_layer *y = &h->s.layer[h->hand[i].layer];
            h->idle = 0.0f;
            p = h->hand[i].gi < 0 ? gi : h->hand[i].gi;
            j = (int)hd_mod(gi - p, (uint32_t)n);
            if (j > n / 2) j = 0, p = gi;              /* (the loop was changed under it) */
            if (gi < p) h->hand[i].round = 1;
            for (g = j ? 1 : 0; g <= j; g++)
                hd_put(h, y, (p + g) % n, hd_int(j ? h->hand[i].last + (w - h->hand[i].last) * (float)g / (float)j : w));
            h->hand[i].wrote = (int16_t)(h->hand[i].wrote + (h->hand[i].wrote < 20000 ? j : 0));
            h->hand[i].last = w;
            h->rev++;
        }
        h->hand[i].gi = (int16_t)gi;
    }
    q = h->glide > 0.0f ? 5.0f * k : 24.0f * k;     /* 60 ms or so, or over a beat from one loop to another */
    for (i = 0; i < HD_OUTS; i++) {
        if (!h->out[i].used) continue;
        h->out[i].now += p_clamp(h->out[i].on == 3 ? 80.0f * k : q, 0.0f, 1.0f) * (h->out[i].to - h->out[i].now);
        if (!h->out[i].on && h->out[i].now < 0.004f && h->out[i].now > -0.004f) h->out[i].used = 0;
    }
    /* the keys: a hand's press, written */
    for (g = 0; g < HG_N; g++) {
        const int hand = h->by_hand & (HD_KEYS[g][0] | HD_KEYS[g][1]), all = hd_long(&h->s.loop[cur]);
        const int is = hand ? (hand >> h->key_last[g] & 1 ? (HD_KEYS[g][0] >> h->key_last[g] & 1 ? 1 : 2) : hand & HD_KEYS[g][0] ? 1 : 2) : 0;
        const uint32_t near = 2u * step + (uint32_t)(2.0f * in + 0.5f);
        const int here = (int)hd_mod((int32_t)(near - 2u * h->play[cur].begun), (uint32_t)all);
        int y = hd_find(c, cur, HD_KEY, g);
        if (h->erase) {
            if (hand && y >= 0) hd_mark(c, 1, 0), hd_tap_clear(h, y, here, here + 1, -1);
            h->key[g].down = 0;
            continue;
        }
        if (h->key[g].down && h->key[g].tap >= 0 && h->s.tap[h->key[g].tap].layer) {   /* it goes on, or has just ended */
            hd_tap *z = &h->s.tap[h->key[g].tap];
            h->idle = 0.0f;
            int n = (int)(near - h->key[g].from);
            n = n < 1 ? 1 : n > all ? all : n;
            if (n != z->n) { z->n = (int16_t)n; hd_tap_clear(h, z->layer - 1, z->a + h->s.layer[z->layer - 1].shift, z->a + h->s.layer[z->layer - 1].shift + n, h->key[g].tap); h->rev++; }
        }
        if (is != h->key[g].down) {
            h->key[g].down = 0;
            h->key[g].tap = -1;
            if (is && h->rec && !h->due) {
                hd_mark(c, 1, 0);
                if (y < 0) y = hd_new(c, cur, HD_KEY, g);
                if (y >= 0) {
                    h->key[g].down = (uint8_t)is;
                    h->key[g].from = near;
                    h->key[g].tap = (int16_t)hd_tap_new(h, y, is, (int)hd_mod(here - h->s.layer[y].shift, (uint32_t)all), 1);
                    h->rev++;
                }
            }
        }
    }
    /* and the loops'. One that takes the kick away waits its turn when MUTATE is up: a drop so soon after the last one is no drop */
    for (i = 0; i < HD_LAYERS; i++) if (h->s.layer[i].on && h->s.layer[i].lane == HD_KEY) h->is[i] = 0.0f, h->asleep[i] = 0;
    for (i = 0; i < HD_TAPS; i++) {
        const hd_tap *t = &h->s.tap[i];
        const hd_layer *y;
        int a, n, all, rel, pass, was;
        float m;
        if (!t->layer) continue;
        y = &h->s.layer[t->layer - 1];
        l = y->loop;
        g = y->f;
        if (!on[l] || still || y->rest || (g < HG_N && h->key[g].tap == i) || !hd_tap_is(h, t, &a, &n)) continue;
        all = hd_long(&h->s.loop[l]);
        rel = (int)(h->now - 2u * h->play[l].begun);
        was = rel - a >= 0 ? (rel - a) / all : -((a - rel + all - 1) / all);
        m = y->lock ? 0.0f : hd_much(h, l, h->t);
        for (pass = was; pass <= was + 1; pass++) {
            const int from = a + pass * all + (pass < 0 ? 0 : hd_sooner(h, i, a, n, pass, m));
            const uint32_t id = (uint32_t)((pass + 1) * HD_TAPS + i);
            if (pass < 0 || rel < from || rel >= a + pass * all + n || (h->s.loop[l].kind == HL_ONCE && h->play[l].on && pass > 0)) continue;
            if (h->heard[i] != id) {
                h->heard[i] = id;
                h->skip[i] = (uint8_t)(m > 0.0f && (g == HG_FLOOR || g == HG_STUT || g == HG_BONES ? (float)(step - h->dropped) < 128.0f * m : k_hash(id, (uint32_t)g, 331u) < 0.5f * m));
                if (!hd_whole(h, l)) {   /* a press is there or it is not: where it begins says so, and from half of AMOUNT on it is */
                    const uint32_t from16 = (uint32_t)(a + pass * all < 0 ? 0 : a + pass * all + 1) / 2u;
                    const uint32_t at16 = h->s.loop[l].speed > 2 && a + pass * all > 0 ? (uint32_t)(a + pass * all) % (16u * h->s.loop[l].bars) : hd_step_of(&h->s.loop[l], from16);
                    h->skip[i] |= (uint8_t)(g >= HG_N && hd_kit(h, l) ? hd_skips(&h->s.nudge[l], at16) : h->s.nudge[l].less > 50 || !hd_there(h, l, from16, at16));   /* (who is out in a catch: part of its kit) */
                }
            }
            if (h->skip[i]) continue;
            h->is[t->layer - 1] = (float)t->v;
            if (g >= HG_N) { outs |= (uint8_t)(1u << (g - HG_N)); continue; }
            if (g == HG_FLOOR || g == HG_STUT || g == HG_BONES) h->dropped = step;
            if (!(h->by_hand & (HD_KEYS[g][0] | HD_KEYS[g][1]))) held = (uint8_t)((held & ~(HD_KEYS[g][0] | HD_KEYS[g][1])) | HD_KEYS[g][t->v - 1]);
        }
    }
    if (!h->erase) held |= h->by_hand;
    if (held & 48u && !(h->held & 48u))
        c->b.loop_at = again_from(c) & (held & 16u ? ~1u : ~3u);
    h->held = held;
#ifdef TN_ROOMY
    if (still) outs = h->outs;
#endif
    led_on(c, outs);
    seen(c);
}

/* a choice that is put elsewhere while REC is lit, and the open loop has it already (CATCH HANDS put it there): from here to the loop's end it stands there,
 * over what the loop did with it until now. The dial itself stays where it stood, as it does under a hand. Any other choice, and a preset, just stays */
static void hd_stamp(sk_core *c, int l, int f, float v)
{
    hd_state *h = &c->hands;
    const int cur = h->s.cur, n = hd_len(&h->s.loop[cur]);
    float lo, hi, at, x;
    int i, p, y;
    hd_adopt(c, l);
    hd_ends(c, l, f, &lo, &hi, &at);
    x = hd_place(v, lo, hi) - hd_place(at, lo, hi);
    if (tn_stands_still(c)) hd_aim(h, l, f, x, HW_HAND, h->old);
    for (i = 0; i < HD_LAYERS && h->s.loop[cur].kind != HL_ONCE; i++) {   /* (less what the other loops do already) */
        const hd_layer *o = &h->s.layer[i];
        if (o->on && o->lane == l && o->loop != cur && hd_sounds(c, o->loop) && !o->rest && h->s.loop[o->loop].kind != HL_ONCE && hd_field(c, o) == f) x -= h->is[i];
    }
    y = hd_find(c, cur, l, f);
    if (y < 0 && (!hd_int(x) || (y = hd_new(c, cur, l, f)) < 0)) return;
    hd_bake(h, &h->s.layer[y]);
    for (p = (int)h->play[cur].at; p < n; p++) hd_put(h, &h->s.layer[y], p, hd_int(x));
    h->rev++;
}
static int hd_writes(const sk_core *c) { return c->hands.rec && !c->hands.erase; }
void hd_heard(const sk_core *c, int l, tn_sound *own)   /* a sound with what loops and hands do to it */
{
    tn_sound s;
    leant(c, l, &s);
    if (hd_sound(c, l, &s, own) == &s) tn_copy(own, &s, sizeof *own);
}
/* lf1m, 2026-12-31, with a loop holding DEPTH at 85: "moves also stays grayed out". Where the hand left it says nothing about what is heard */
const tn_wait *tn_waits_now(const sk_core *c, int l, int f)
{
    tn_sound heard;
    hd_heard(c, l, &heard);
    return f < K_PROPS && voice_of(&heard) != voice_of(tn_heard(c, l)) ? 0 : tn_waits(c, l, &heard, f);   /* (a loop has another voice there: these aren't its dials) */
}
float hd_off_by(const tn_sound *own, const tn_sound *heard, int f)   /* (more than the loops' own way there: one that turns a dial can wake another, as a hand does) */
{
    int lo, hi;
    tn_ends(own, f, &lo, &hi);
    return hd_place((float)tn_field(heard, f), (float)lo, (float)hi) - hd_place((float)tn_field(own, f), (float)lo, (float)hi);
}

/* ---------------------------------------------------------------- kept --- */
static void hd_init(sk_core *c)
{
    int i;
    c->hands.queue = -1;
    c->hands.s.magic = HD_MAGIC;
    c->hands.s.rounds = 2;
#ifdef K_STEPS
    c->hands.s.rows = 1;
#endif
    for (i = 0; i < HD_LOOPS; i++) { c->hands.s.loop[i].bars = 4; c->hands.s.loop[i].speed = 2; }
    for (i = 0; i < HG_N; i++) c->hands.key[i].tap = -1;
    for (i = 0; i < HD_HANDS; i++) c->hands.hand[i].layer = -1;
}
hd_set *hd_kept(sk_core *c)              /* all that is worth keeping, as it is now */
{
    int i;
    tn_copy(&c->hands.s.hand, &c->hand, sizeof c->hand);
    for (i = 0; i < P_REACT; i++) c->hands.s.p[i] = (int16_t)(c->p[i] | (i == P_ROAM ? TN_FROM_KEPT : 0));
    c->hands.s.still = c->still;
    c->hands.s.off = c->mute;
    return &c->hands.s;
}
int hd_back(sk_core *c, int all)         /* what was put in hands.s is what is so now. all: the take and its dials too. 0: it was nothing of ours, and there are no loops */
{
    hd_state *h = &c->hands;
    int i, b, ok = h->s.magic == HD_MAGIC;
    for (i = 0; i < HD_PAGES; i++) h->used[i] = 0;
    for (i = 0; i < HD_HANDS; i++) h->hand[i].on = 0, h->hand[i].layer = -1;
    if (!ok) { sk_zero(&h->s, sizeof h->s); hd_init(c); h->pass = 1; return 0; }
    h->s.cur = (uint8_t)lim(h->s.cur, 0, HD_LOOPS - 1);
    h->s.chain = (uint8_t)lim(h->s.chain, 0, 2);
    h->s.rounds = (uint8_t)lim(h->s.rounds, 1, 8);
    h->s.wait = h->s.wait != 0;
    h->queue = -1;
    h->glide = 1.0f;
    for (i = 0; i < HG_N; i++) h->key[i].down = 0, h->key[i].tap = -1;
    for (i = 0; i < HD_LOOPS; i++) {
        h->s.loop[i].bars = (uint8_t)lim(h->s.loop[i].bars, 1, HD_BARS);
        h->s.loop[i].speed = (uint8_t)lim(h->s.loop[i].speed, 0, 3);
        h->s.loop[i].mutate = (uint8_t)lim(h->s.loop[i].mutate, 0, 100);
        h->s.loop[i].kind = (uint8_t)lim(h->s.loop[i].kind, 0, 2);
        h->s.loop[i].often = (uint8_t)lim(h->s.loop[i].often, 0, 16);
        h->play[i].kept_to = 0.0f;
        if (h->s.loop[i].kind != HL_ONCE) h->play[i].on = 0;
    }
    if (h->s.main < -1 || h->s.main >= HD_LOOPS || (h->s.main >= 0 && h->s.loop[h->s.main].kind != HL_NEXT)) h->s.main = -1;
    for (i = 0; i < HD_LAYERS; i++) {
        hd_layer *y = &h->s.layer[i];
        if (!y->on) continue;
        y->on = y->on == 2 ? 2 : 1;
        if (y->loop >= HD_LOOPS || y->lane > HD_KEY || y->voice >= KV_N || y->f >= (y->lane == HD_KEY ? HG_MANY : y->lane == HD_BIG ? 4 : F_N)) y->on = 0;
        for (b = 0; b < HD_BARS; b++) {
            const int g = y->page[b];
            if (!y->on || g > HD_PAGES || (g && h->used[g - 1])) y->page[b] = 0;
            else if (g) h->used[g - 1] = 1;
        }
        y->smooth = (uint8_t)lim(y->smooth, 0, 32); y->amount = (int16_t)lim(y->amount, -100, 150);
        y->shift = (int16_t)(y->loop < HD_LOOPS ? y->shift % (y->lane == HD_KEY ? hd_long(&h->s.loop[y->loop]) : hd_len(&h->s.loop[y->loop])) : 0);
    }
    for (i = 0; i < HD_TAPS; i++) {
        hd_tap *q = &h->s.tap[i];
        if (q->layer && (q->layer > HD_LAYERS || !h->s.layer[q->layer - 1].on || h->s.layer[q->layer - 1].lane != HD_KEY || q->v < 1 || q->v > 2 || q->speed > 3 || q->a < 0 || q->n < 1 || q->a > 4096 || q->n > 4096)) q->layer = 0;
        h->heard[i] = 0;
    }
    for (i = 0; i < HD_LOOPS; i++) h->s.slide[i] = (uint8_t)lim(h->s.slide[i], 0, SL_ALL);
    for (i = 0; i < HD_LOOPS; i++) {
        hd_nudge *g = &h->s.nudge[i];
        g->less = (uint8_t)lim(g->less, 0, 100); g->miss = (uint8_t)lim(g->miss, 0, 100); g->roll = (uint8_t)lim(g->roll, 0, HR_LOOP);
        h->play[i].was = 0;
    }
    for (i = 0; i < HD_SIGNS; i++) {
        hd_sign *q = &h->s.sign[i];
        if (q->on > HD_LOOPS || q->lane >= KL_N || q->part >= SG_N || q->at < 0 || q->at >= HD_BARS * HD_PT || q->cut < 0 || q->cut >= K_CUTS) q->on = 0;
        if (q->part == SG_PHRASE && (q->v[0] < 0 || q->v[0] >= K_PHRASES || q->v[1] < 0 || q->v[1] > 31 || q->v[2] < 0 || q->v[2] > 32)) q->on = 0;
#ifdef K_STEPS
        tn_line_held(&q->line);
#endif
        if (q->part == SG_ENV) for (b = 0; b < 4; b++) q->v[b] = (int16_t)lim(q->v[b], 0, b < 3 ? 6000 : 100);
        if (q->part == SG_LFO) { q->v[0] = (int16_t)lim(q->v[0], 0, TN_RATES - 1); q->v[1] = (int16_t)lim(q->v[1], 0, 100); q->v[2] = (int16_t)lim(q->v[2], 0, SH_N - 1); q->v[3] = (int16_t)lim(q->v[3], 0, TO_N + K_PROPS - 1); }
        if (q->part == SG_VOICE && q->on) for (b = 0; b < K_PROPS; b++) q->v[b] = (int16_t)lim(q->v[b], tn_prop_of(K_CUT[q->cut].voice, b)->lo, tn_prop_of(K_CUT[q->cut].voice, b)->hi);
    }
    if (!tn_who_is(c, WHO_SOLO)) for (i = 0; i < KL_N; i++) for (b = 0, h->bent[i] = 0; b < SG_N; b++) h->since[i][b] = 0, h->by[i][b] = -1;
#ifdef K_STEPS
    if (!h->s.rows) {                    /* from before some takes had rows. Its loops were made over the plain ones, and go on over them; without a loop it is as good as new */
        h->s.rows = 1;
        for (i = b = 0; i < HD_LOOPS; i++) b |= hd_any(h, i);
        for (i = 0; b && i < KL_N; i++) {
            static const k_line none;
            k_line was;
            if (tn_line_came(c, &c->hand.s[i], i, &was) && tn_line_same(&was, &c->hand.s[i].line)) c->hand.s[i].line = none;
        }
        h->s.rows = !b;
    }
#endif
    if (all && h->s.hand.name >= 0 && h->s.hand.name < TN_SCENES * TN_TAKES) {
        for (i = 0; i < KL_N; i++) if (h->s.hand.s[i].cut < 0 || h->s.hand.s[i].cut >= K_CUTS || h->s.hand.s[i].phrase < 0 || h->s.hand.s[i].phrase >= K_PHRASES) return 1;
        if (c->hand.name != h->s.hand.name) land(c, h->s.hand.name);
        tn_copy(&c->hand, &h->s.hand, sizeof c->hand);
#ifdef K_STEPS
        for (i = 0; i < KL_N; i++) tn_line_held(&c->hand.s[i].line);
#endif
        for (i = 0; i < P_REACT; i++) c->p[i] = (int16_t)lim(i == P_ROAM ? tn_from_kept(h->s.p[i]) : h->s.p[i], SK_PAR[i].lo, SK_PAR[i].hi);
        c->bpm_to = (float)c->hand.bpm;
        c->still = h->s.still != 0;
    }
    hd_stepped(c);
    h->full = 0;
    h->rev++;
    return 1;
}
#endif
