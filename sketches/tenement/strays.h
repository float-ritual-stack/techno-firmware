/* SPDX-License-Identifier: MPL-2.0 */
/* WANDER and LINGER: a pattern that goes for a walk and comes home. (Included by core.c.)
 * What the take has is never written to. Over it lies a short list of small changes, a sound's own, and the length of that list is how far from
 * home it is: a change is put on it, that idea stays for a while, another is put on it; and from as far as WANDER lets it go it takes them off
 * again, the last one first, until it is home and nothing is left on it. It stays home as long, and goes another way the next time.
 *   A change: a weak hit goes, or moves by a 16th, or there is one more next to one that is there. The loud ones and those on a beat stay
 *   where they are, and the kick and the low sound never go at all.
 *   With it the sound itself leans, one way for a walk: duller or brighter, shorter or longer. It glides there and it glides back, to nothing.
 * LINGER says how many bars each idea stays. The sounds count in lengths that are no multiples of each other, so the walks don't line up;
 * and no two sounds change in the same bar. */
#ifndef TN_STRAYS_H
#define TN_STRAYS_H
static const uint8_t STAYS[13] = { 1, 2, 3, 5, 7, 11, 13, 17, 23, 29, 37, 43, 53 };   /* bars */
static const uint8_t PLACES_ON[KL_N] = { 0, 0, 0, 1, 2, 1 };

static void go_home(tn_stray *t) { int i; t->n = t->back = t->bars = 0; t->add = t->cut = 0; t->x = 0.0f; for (i = 0; i < 3; i++) t->go[i] = 0.0f; }

static void stray_lay(tn_stray *t)       /* the list, as what is put in and taken out */
{
    int i;
    t->add = t->cut = 0;
    for (i = 0; i < t->n; i++) {
        if (t->from[i] < 32) t->cut |= 1u << t->from[i];
        if (t->to[i] < 32) t->add |= 1u << t->to[i];
    }
}

static int stray_on(sk_core *c, int l)   /* one more change; 0: there is none to be had */
{
    tn_stray *t = &c->stray[l];
    const k_phrase *p = &K_PHRASE[c->b.lane[l].phrase];
    const k_how *h = &c->b.lane[l].how;
    const int len = k_length(p), loop = h->loop > 0 && h->loop < 33 ? h->loop : len;
    int i, tries, hits = 0;
    for (i = 0; i < loop; i++)
        hits += k_is_hit(k_written(p, len, h, i));
    for (tries = 0; tries < 12; tries++) {
        const int at = (int)(p_rndf(&c->dice) * (float)loop) % loop, by = p_rndf(&c->dice) < 0.5f ? 1 : loop - 1, to = (at + by) % loop;
        const float what = p_rndf(&c->dice);
        const char d = k_written(p, len, h, at);
        const int weak = d != 'X' && at % 4, room = k_written(p, len, h, to) == '.' && !(t->cut >> to & 1u);
        if (!k_is_hit(d) || (t->add >> at & 1u))
            continue;
        t->from[t->n] = t->to[t->n] = 99;
        if (weak && hits > 2 && what < 0.3f)
            t->from[t->n] = (uint8_t)at;
        else if (weak && room && what < 0.75f) {
            t->from[t->n] = (uint8_t)at;
            t->to[t->n] = (uint8_t)to;
        } else if (room && to % 4 && 2 * hits < loop)
            t->to[t->n] = (uint8_t)to;
        else
            continue;
        return 1;
    }
    return 0;
}

static __attribute__((noinline)) void strays(sk_core *c, float by)   /* by: bars since the last look */
{
    const int w = c->p[P_WANDER], most = 1 + 3 * w / 100, stays = c->p[P_LINGER] * 10 / 100, now = c->b.step / 16u != c->stray_bar;
    int l, i, over, next = 0, most_over = -1;
    tn_stray *t;
    c->stray_bar = c->b.step / 16u;
    for (l = KL_DUST; l < KL_N; l++) {
        t = &c->stray[l];
        const uint32_t is = (uint32_t)(tn_heard(c, l)->phrase * 64 + tn_heard(c, l)->loop) ^ tn_heard(c, l)->add * 31u ^ tn_heard(c, l)->off * 17u;
        if (!w || is != t->is || c->b.lane[l].stuck || c->b.lane[l].every) {   /* another pattern, or a hand in this one: that is home now */
            if (t->n || t->x > 0.0f) go_home(t);
            t->is = is;
            if (!w) t->bars = 200;       /* (turned up, it sets out within a bar) */
            continue;
        }
        if (c->b.lane[l].phrase != tn_heard(c, l)->phrase) continue;   /* (it is only just being put in) */
        t->x += p_clamp((float)t->n / (float)most - t->x, -0.35f * by, 0.35f * by);
        if (!t->n && t->x < 0.0005f) t->x = 0.0f;
        if (!now) continue;
        t->bars += t->bars < 250;
        over = t->bars - STAYS[stays + PLACES_ON[l]];
        if (over > most_over && tn_plays(c, l) && c->b.lane[l].level > 0.01f) { most_over = over; next = l; }
    }
    if (!next || (c->still && !c->again)) return;   /* else: the one that has waited longest. (STAY: nobody sets out, and nobody comes home) */
    t = &c->stray[next];
    if (!t->n) {
        t->back = 0;
        for (i = 0; i < 3; i++) t->go[i] = 2.0f * p_rndf(&c->dice) - 1.0f;
        t->go[0] += t->go[0] < 0.0f ? -0.3f : 0.3f;
    }
    if (t->n && (t->back || t->n >= most || !stray_on(c, next))) {
        t->back = 1;
        t->n--;
    } else if (t->n || stray_on(c, next)) t->n++;
    stray_lay(t);
    t->bars = 0;
}
int tn_astray(const sk_core *c, int l) { return c->stray[l].n; }
#endif
