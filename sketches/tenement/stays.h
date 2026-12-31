/* SPDX-License-Identifier: MPL-2.0 */
/* STAY, BACK, AGAIN and KEEP: what a hand does when it likes what it hears. (Included by core.c.)
 *   STAY    nothing changes by itself any more: no sound comes or goes, leans or goes for a walk, nobody else comes to the front. What was half
 *           done is finished. The hits, the LFOs, the habits and the loops go on, and so does every hand. Until it is let go
 *   BACK    to how it was before this. At every 8-bar line, and before a hand changes something, all of it is written down, if it is another
 *           thing than what was written last; eight of those. Going back it STAYs there, or it would be gone again at the next line; and the other
 *           way leads home to where it was, STAY as it was then
 *   AGAIN   the last 8 bars go round, and what changed by itself in them changes again at the same place. What a hand does meanwhile is kept, and
 *           a sound it has touched is not put back. The clock goes on under it, as under the stutter: LFOs and loops are as long as they are
 *   KEEP    the app's: what is heard, all of it, goes in the place of the take (tn_caught)
 * None of it draws from the dice or is heard before it is asked for. */
#ifndef TN_STAYS_H
#define TN_STAYS_H

static void write_down(const sk_core *c, tn_mark *m)
{
    int i;
    tn_copy(&m->hand, &c->hand, sizeof m->hand);
    tn_copy(m->d, c->d, sizeof m->d);
    tn_copy(m->stray, c->stray, sizeof m->stray);
    m->step = c->b.step;
    m->dice = c->dice.s;
    m->turn = c->turn;
    for (i = 0; i < KL_N; i++) { m->flood[i] = c->b.step - c->flood[i]; m->led[i] = c->led[i]; }
    for (i = 0; i < 4; i++) { m->sway[i] = c->sway[i]; m->p[i] = c->p[i]; }
    m->mute = c->mute; m->anchor = c->anchor; m->less = c->less; m->rest = c->rest; m->rounds = c->rounds; m->backs = c->backs;
    m->lead = c->lead; m->stay = c->stay; m->dry = c->dry; m->turns = c->turns; m->loops_of = c->loops_of;
}
static void counts_back(sk_core *c, const tn_mark *m)   /* who is next, and how long that is yet */
{
    int i;
    for (i = 0; i < KL_N; i++) put8(&c->led[i], m->led[i]);   /* (or the compiler calls memmove, and the FM-1 has none) */
    c->anchor = m->anchor; c->less = m->less; c->rest = m->rest; c->rounds = m->rounds; c->backs = m->backs;
    c->lead = m->lead; c->stay = m->stay; c->dry = m->dry; c->turns = m->turns;
    c->turn = m->turn;
    c->last_line = c->b.step / 128u;
    c->stray_bar = c->mix_bar = c->b.step / 16u;
}

static int alike_bytes(const void *a, const void *b, uint32_t n) { const uint8_t *x = a, *y = b; while (n && *x == *y) { x++; y++; n--; } return !n; }
static int mark_plays(const tn_mark *m, int l) { const tn_drift *d = &m->d[l]; return !(m->mute >> l & 1) && (d->dial ? d->dial > 0 : d->on || d->wants); }
static int alike(const tn_mark *a, const tn_mark *b)   /* nobody would hear the difference */
{
    int l, i;
    for (i = 0; i < 4; i++)
        if (a->p[i] - b->p[i] > 5 || b->p[i] - a->p[i] > 5)
            return 0;
    if (a->hand.bpm != b->hand.bpm || a->hand.key != b->hand.key || a->hand.swing != b->hand.swing || a->hand.room != b->hand.room || a->hand.echo != b->hand.echo || a->hand.lid != b->hand.lid
        || a->hand.ring != b->hand.ring || a->hand.name != b->hand.name)
        return 0;
    if ((a->turn.x > 0.5f) != (b->turn.x > 0.5f) || (a->turn.x > 0.5f && a->turn.full != b->turn.full))
        return 0;
    for (l = 0; l < KL_N; l++) {
        const tn_drift *x = &a->d[l], *y = &b->d[l];
        float w = x->lean - y->lean;
        if (mark_plays(a, l) != mark_plays(b, l))
            return 0;
        if (!mark_plays(a, l))
            continue;                    /* (what is out may be what it likes) */
        if (a->stray[l].add != b->stray[l].add || a->stray[l].cut != b->stray[l].cut || w > 0.34f || w < -0.34f)
            return 0;
        if (!alike_bytes(x->has ? &x->got : &a->hand.s[l], y->has ? &y->got : &b->hand.s[l], sizeof x->got))
            return 0;
    }
    return 1;
}

static tn_mark *mark_of(sk_core *c, int n) { return &c->marks[(c->mark_at + TN_MARKS + 1 - n) % (TN_MARKS + 1)]; }   /* 1: the newest */
static void remember(sk_core *c)
{
    tn_mark *m = &c->marks[c->mark_at];
    if (c->back_to)
        return;
    write_down(c, m);
    if ((c->went && alike(m, mark_of(c, c->went))) || (!c->went && c->mark_n && alike(m, mark_of(c, 1))))
        return;
    c->went = 0;
    c->mark_at = (uint8_t)((c->mark_at + 1) % (TN_MARKS + 1));
    c->mark_n += c->mark_n < TN_MARKS;
    if (c->left == TN_MARKS)             /* home has moved on since a hand was here: how the hand left it stays the furthest BACK goes, and it's the one after that which goes */
        tn_copy(mark_of(c, TN_MARKS), &c->marks[c->mark_at], sizeof *m);
    c->left += c->left && c->left < TN_MARKS;
}

static void anew(sk_core *c) { c->again = c->laps = 0; }   /* another place: these 8 bars count from here */
static void elsewhere(sk_core *c) { if (c->went) c->still = c->still_was; c->went = c->back_to = 0; }   /* (the STAY that came with BACK goes with it) */

static void hold_still(sk_core *c, int on)
{
    int l;
    if (on && !c->still && tn_mode(c) == M_GEN)
        for (l = 0; l < KL_N; l++) {     /* what is on its way gets there, or goes back to where it came from: the nearer one */
            tn_drift *d = &c->d[l];
            if (d->wants)
                d->on = 1;
            else if (d->in > 0.0f && d->in < 1.0f)
                d->on = d->in >= 0.5f;
            d->wants = 0;
        }
    c->still = (uint8_t)(on != 0);
}

static void go_back(sk_core *c)          /* it is the beat */
{
    const tn_mark *m = mark_of(c, c->back_to);
    int i;
    tn_copy(&c->hand, &m->hand, sizeof c->hand);
    tn_copy(c->d, m->d, sizeof c->d);
    tn_copy(c->stray, m->stray, sizeof c->stray);
    for (i = 0; i < KL_N; i++) {
        c->flood[i] = c->b.step - m->flood[i];
        if (tn_mode(c) == M_GEN && c->d[i].dial) {   /* (there no dial brings anybody in: it is in, or it is not) */
            c->d[i].on = c->d[i].dial > 0;
            c->d[i].dial = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        c->p[i] = m->p[i];
        c->sway[i] = m->sway[i];
    }
    c->mute = m->mute;
    counts_back(c, m);
    if (tn_mode(c) != M_GEN)
        arrive(c);
    else if (!c->d[c->anchor].on)
        hold_on(c);
    c->small.at = (uint16_t)(m->step / 64u); c->small.from = 0; c->small.asked = 0;   /* (and the small loop that passed there) */
    for (i = 0; i < 4; i++) c->small.ask[i].at = 0;     /* (one that was asked for since is not in it) */
    c->still = c->back_to > 1 ? 1 : c->still_was;
    c->went = (uint8_t)(c->back_to > 1 ? c->back_to : 0);
    c->land = -1; c->way = c->leg = 0; c->loops_of = m->loops_of;
    c->count = c->soon = 0;
    c->bpm_to = (float)c->hand.bpm;
    c->snap = 63u;
    c->back_to = 0;
    anew(c);
}
static int back_from(const sk_core *c) { return c->back_to ? c->back_to : c->went ? c->went : 1; }
int tn_can_back(const sk_core *c)
{
    static tn_mark now;                  /* (only the app asks, from one place) */
    if (c->back_to || c->went)
        return back_from(c) < c->mark_n;
    if (!c->mark_n)
        return 0;
    write_down(c, &now);
    return c->mark_n > 1 || !alike(&now, mark_of((sk_core *)c, 1));
}
static void back(sk_core *c, int by)
{
    int at, to;
    remember(c);
    at = back_from(c);
    to = at + by;
    if (to < 1 || to > c->mark_n)
        return;
    if (at == 1)
        c->still_was = c->still;
    c->back_to = (uint8_t)to;
    if (c->stopped)
        go_back(c);
}

/* ---- AGAIN. lap[0] is how the 8 bars that go round began, a moment after what changed there had changed */
static uint32_t again_from(const sk_core *c) { return c->again == 1 ? c->again_at + (c->b.step - c->again_at) % TN_AGAIN : c->b.step; }   /* the 16th that is read */
static void again(sk_core *c, int on)
{
    const uint32_t line = c->b.step & ~127u;
    if (on == (c->again != 0))
        return;
    if (!on) {
        anew(c);
        p_rng_seed(&c->dice, c->dice.s ^ (c->b.step * 2654435761u));   /* (or it would now do what it did after them) */
        c->last_line = c->b.step / 128u;
        return;
    }
    c->mine = 0;
    if (c->b.step - line < 64u && c->laps > 1) {   /* hardly begun: the ones before, from the next bar on */
        c->again_at = line - TN_AGAIN;
        c->again = 2;
    } else {                             /* to their end, and round */
        c->again_at = line;
        c->again_lap = 0;
        c->again = 1;
    }
}
static void lap_back(sk_core *c)         /* round: what changed by itself is as it was here */
{
    const tn_mark *m = &c->lap[0];
    int l;
    for (l = 0; l < KL_N; l++) {
        int cut = tn_heard(c, l)->cut;
        if (c->mine >> l & 1)
            continue;
        tn_copy(&c->d[l], &m->d[l], sizeof c->d[l]);
        tn_copy(&c->stray[l], &m->stray[l], sizeof c->stray[l]);
        c->flood[l] = c->b.step - m->flood[l];
        if (tn_heard(c, l)->cut != cut)
            c->snap |= (uint8_t)(1u << l);
    }
    counts_back(c, m);
    c->dice.s = m->dice;
}
static int lines(sk_core *c)             /* before anything moves: is this an 8-bar line? 1: how it begins is to be written down, once what changes here has changed */
{
    const uint32_t at = c->b.step / TN_AGAIN;
    if (c->again == 2 && c->b.step % 16u == 0) {
        tn_copy(&c->lap[0], &c->lap[1], sizeof c->lap[0]);
        c->again = 1;
        c->laps = 1;
        c->again_lap = (c->b.step - c->again_at) / TN_AGAIN;
        lap_back(c);
    } else if (c->again == 1 && c->laps && (c->b.step - c->again_at) / TN_AGAIN != c->again_lap) {
        c->again_lap = (c->b.step - c->again_at) / TN_AGAIN;
        lap_back(c);
    }
    if (at == c->lined)
        return !c->laps;
    c->lined = at;
    if (!c->again && !c->still && !TN_LED(c))          /* (AGAIN and STAY: there is nothing new) */
        remember(c);
    return !c->again || !c->laps;
}
static void lap_begins(sk_core *c)
{
    if (c->laps)
        tn_copy(&c->lap[1], &c->lap[0], sizeof c->lap[0]);
    c->laps = (uint8_t)(c->laps ? 2 : 1);
    write_down(c, &c->lap[0]);
}

static void caught_one(const sk_core *c, int l, tn_sound *s, float pull, float crowd, int busy)   /* a sound, with what TWO MINDS and WANDER do to it put into it */
{
    const tn_stray *w = &c->stray[l];
    int i;
    if (!(TN_LED(c) >> l & 1)) s->add |= w->add, s->off |= w->cut;
    /* as thin, or as full, as TWO MINDS has it: only what that does to it, for the dials do their part again */
    s->trim = (int16_t)((int)p_clamp(100.5f - (1.0f - fewer(crowd, l, busy)) / (1.0f - fewer(pull, l, busy)) * (100.0f - (float)s->trim) + 400.0f, 0.0f, 500.0f) - 400);   /* (400: cut downwards, also under 0) */
    s->add |= extra(crowd, l, busy) & ~extra(pull, l, busy) & ~s->off;
    for (i = 0; i < 16; i++)
        if (extra(pull, l, busy) & ~extra(crowd, l, busy) & ~s->add & 1u << i && !(i < k_length(&K_PHRASE[s->phrase]) && k_is_hit(K_PHRASE[s->phrase].grid[i])))
            s->off |= 1u << i;
    for (i = 0; i < 3 && w->x > 0.0f && !(TN_LED(c) >> l & 1); i++) {   /* and the way it leaned on its walk (hear) */
        static const float OCTS[3] = { 1.1f, 0.6f, 1.2f };
        const float o = 0.01f * (float)c->p[P_WANDER] * w->x * w->go[i] * OCTS[i];
        const int r = ROLE[voice_of(s)][i], n = NOTE[voice_of(s)];
        if (r >= 0)
            s->v[r] = (int16_t)(held_in(tn_prop(s, r), by_oct(tn_prop(s, r), (float)s->v[r], o)) + 0.5f);
        else if (!i && n >= 0)
            s->v[n] = (int16_t)held_in(tn_prop(s, n), (float)s->v[n] + (o > 0.9f ? 12.0f : o > 0.4f ? 7.0f : o < -0.9f ? -12.0f : o < -0.4f ? -5.0f : 0.0f));
    }
}
static float pulled(const sk_core *c, const float *big)   /* how many hits, as the big dials have it */
{
    float pull = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        const float x = 0.0002f * (big[i] - 50.0f);
        pull += (x < 0.0f ? -x : x) * (float)TN_BIG[c->hand.name / TN_TAKES][i].to[x > 0.0f][A_CROWD];
    }
    return pull;
}
void tn_caught(const sk_core *c, tn_take *t)
{
    const int busy = busy_one(c);
    float pull, crowd, big[4];           /* how many hits: as the big dials alone have it, which stay where they are; and as it is heard, with TWO MINDS */
    int l, i;
    tn_copy(t, &c->hand, sizeof *t);
    for (i = 0; i < 4; i++) {
        t->big[i] = (int16_t)(p_clamp((float)c->p[i] + c->sway[i], 0.0f, 100.0f) + 0.5f);
        big[i] = (float)t->big[i];
    }
    pull = pulled(c, big);
    crowd = p_clamp(pull + crowds(c), -1.1f, 1.1f);
    pull = p_clamp(pull, -1.1f, 1.1f);
    for (l = 0; l < KL_N; l++) {
        const int in = (tn_plays(c, l) || c->d[l].in >= 0.5f) && !(c->mute >> l & 1);
        as_heard(c, l, &t->s[l]);
        caught_one(c, l, &t->s[l], pull, crowd, busy);
        t->waits = (int16_t)(in || !l ? t->waits & ~(1 << l) : t->waits | 1 << l);
    }
}
#endif
