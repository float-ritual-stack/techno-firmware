/* SPDX-License-Identifier: MPL-2.0 */
/* TWO MINDS: the whole of it drifts to another state of itself, and home again. (Included by core.c.)
 * lf1m, 2026-12-29, of SWEATBOX as it was and with the pipes shaking: "both versions sound nice - ... would it be possible to have that type of
 * arrangment / density / etc be something it can wander between".
 *   Home is as the dials have it. The other state is that with REACT at its other end, so SWEATBOX's kick sets the pipes going or lets them be,
 *   and with another density: one time thinner, the next time one sound says more. In GENERATIVE and COFFEE TABLE a sound fewer or one more goes
 *   with that. There the thinner one of COFFEE TABLE keeps its low, and two sounds over the kick.
 * It takes eight bars to get there and eight to come back, and between two journeys it stays where it is for as long as LINGER says: 11 bars to
 * 61, 21 as it comes. The dial is how far away the other state is; at 0 there is none, and nothing here is heard. STAY holds it wherever it is. */
#ifndef TN_TURNS_H
#define TN_TURNS_H
#define TN_THIN 0.7f                     /* in the big dials' own hundred: how much of the hits a thin one takes, and a full one gives */
#define TN_FULL 0.45f
static const uint8_t STAYS[13] = { 1, 2, 3, 5, 7, 11, 13, 17, 23, 29, 37, 43, 53 };   /* bars: LINGER, here and in strays.h */

int tn_lingers(int linger, int most) { return STAYS[linger * 10 / 100 + (most ? 2 : 0)]; }   /* (2: the most of PLACES_ON, strays.h) */
int tn_turn_stays(int linger) { return tn_lingers(linger, 1) + 8; }

static float away(const sk_core *c) { return 0.01f * (float)c->p[P_MINDS] * c->turn.x * c->turn.x * (3.0f - 2.0f * c->turn.x); }   /* 0 home .. 1 */
static float reacts(const sk_core *c) { return (float)c->p[P_REACT] + away(c) * (float)(100 - 2 * c->p[P_REACT]); }   /* the dial, as it is just now */
static float crowds(const sk_core *c) { return TN_LED(c) ? 0.0f : away(c) * (c->turn.full ? TN_FULL : -TN_THIN); }
static int one_more(const sk_core *c) { return away(c) > 0.5f ? c->turn.full ? 1 : -1 : 0; }   /* or one fewer: sounds */
static int how_many(const sk_core *c) { return lim(c->p[P_FULL] + one_more(c), SK_PAR[P_FULL].lo, SK_PAR[P_FULL].hi); }
float tn_turned(const sk_core *c) { return c->turn.full ? away(c) : -away(c); }

/* what fewer hits, or more of them, are: over 0 one sound gets more to say and the others say less, under 0 all of them do. The big dials' too */
static int busy_one(const sk_core *c)
{
    static const uint8_t BUSY[4] = { KL_DUST, KL_VOICE, KL_METAL, KL_LOW };
    int i;
    for (i = 0; i < 4 && (speaks(tn_heard(c, BUSY[i])) || !(c->alone ? c->alone == BUSY[i] + 1 : tn_plays(c, BUSY[i]) && !(c->mute >> BUSY[i] & 1))); i++) { }   /* (an announcer is given no more to say) */
    return i < 4 ? BUSY[i] : KL_N;
}
static float fewer(float crowd, int l, int busy) { return crowd < 0.0f ? -crowd * (l == KL_LOW ? 0.55f : l && l < KL_AIR ? 0.8f : 0.0f) : l >= KL_DUST && l < KL_AIR && l != busy ? 0.6f * crowd : 0.0f; }
/* where CROWD puts hits that nobody wrote, the first ones first: off the beat, and not where the others get theirs */
static uint32_t extra(float crowd, int l, int busy)
{
    static const uint8_t MORE[3][6] = { { 7, 14, 3, 9, 1, 13 }, { 10, 5, 13, 2, 15, 7 }, { 6, 11, 15, 3, 9, 1 } };
    const float many = crowd * (l == KL_DUST || l == KL_VOICE ? 6.0f : 4.0f);
    uint32_t add = 0;
    int i;
    for (i = 0; crowd > 0.0f && l == busy && i < 6 && (float)i < many - 0.5f; i++)
        add |= 1u << MORE[l == KL_LOW ? 0 : l - KL_DUST][i];
    return add;
}

static void turn_home(sk_core *c) { c->turn.x = 0.0f; c->turn.bars = c->turn.to = 0; c->turn.full = 1; }   /* (it goes to the thin one first) */

static void turns(sk_core *c, float by)  /* by: bars since the last look. Before strays(), which says that a bar has been seen */
{
    tn_turn *t = &c->turn;
    if (!c->p[P_MINDS]) {
        turn_home(c);
        t->bars = 200;                   /* (turned up, it sets out within a bar) */
        return;
    }
    if (tn_stands(c))
        return;
    t->x = p_clamp(t->x + (t->to ? 0.125f : -0.125f) * by, 0.0f, 1.0f);
    if (c->b.step / 16u == c->stray_bar || t->x != (t->to ? 1.0f : 0.0f))
        return;
    if (++t->bars <= tn_turn_stays(c->p[P_LINGER]))
        return;
    t->bars = 0;
    t->to ^= 1u;
    if (t->to)
        t->full ^= 1u;
}
#endif
