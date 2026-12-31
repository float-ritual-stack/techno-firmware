/* SPDX-License-Identifier: MPL-2.0 */
/* The small loops GENERATIVE and COFFEE TABLE play by themselves. (Included by hands.h, which plays them as it plays a loop: on top of the take.)
 * lf1m, 2026-12-29, with nine minutes of loops of their own going round over BOILER and no hand on anything: "this is like almost exactly what i had
 * in mind for the automation/genrrstive stuff / the amount it pulls makes such a nice difference and the chance settings stops it from becoming chaos".
 * So: the preset stays home. Every four bars one small loop passes: a short way there and back on a dial or two, not all of it (Amount) and not every time
 * (Chance), and home again before the next.
 *   YOUR LOOPS   it borrows one that is not playing just now, in their order, softer than it was made. What was made is only read
 *   ITS OWN      it makes one up: two of the four big dials, now and then; else a dial or two of one sound that plays. Never the kick, a note or a kind
 * HOW FAR (P_LEAN) is how much of that there is: at 0 nothing, in the middle the walk, further up more of the way, more often, and two at a time.
 * Where the person's own loops go round there is little for it to add, and mostly it doesn't. A hand that turns something has it all home in a beat,
 * but for the dials that say how the small loops go (about_small in core.c): those are heard as they are turned.
 * CHANGE NOW, where no sound may come, asks for one (small_ask): it begins with the next bar, is there all the time, goes further, and is another each time.
 * Nothing is kept of it but which four bars these are, and where the last few that were asked for began: all else is worked out from that, so it draws no dice, and STAY, BACK and AGAIN find it where it was. */
#ifndef TN_NUDGES_H
#define TN_NUDGES_H
#define SMALL 64u                        /* 16ths each has: the same two bars twice */

static float small_way(const sk_core *c, uint32_t s) { return k_hash(c->small.at, (uint32_t)c->hand.name + 64u * s, 907u); }   /* 0..1, for these four bars */
static int small_loop(const sk_core *c, int l)   /* it can be borrowed: it has a dial in it, and is not to be heard anyway */
{
    const hd_state *h = &c->hands;
    int i;
    if (h->s.wait || hd_sounds(c, l)) return 0;
    for (i = 0; i < HD_LAYERS; i++) if (h->s.layer[i].on && h->s.layer[i].loop == l && h->s.layer[i].lane != HD_KEY && !h->s.layer[i].rest) return 1;
    return 0;
}
static int small_there(const sk_core *c, uint32_t s, uint32_t part, float luck) { return k_hash(s / part, (uint32_t)c->hand.name + 64u * c->small.at, 911u) < luck; }

static void small_aim(sk_core *c, int lane, int f, float to, int old)
{
    hd_state *h = &c->hands;
    int i;
    for (i = 0; i < HD_OUTS && lane == HD_BIG; i++) if (h->out[i].used && h->out[i].lane == lane && h->out[i].f == f && h->out[i].on && !(c->small.big >> f & 1u)) break;
    if (lane == HD_BIG && i == HD_OUTS) c->small.big |= (uint8_t)(1u << f);
    hd_aim(h, lane, f, to, 1, old);
}
static int small_count(const sk_core *c) { int l, n = 0; for (l = 0; l < HD_LOOPS; l++) n += small_loop(c, l); return n; }
static int small_ask(sk_core *c)         /* from the bar that comes now. 0: FROM has no loop to bring, or something holds them off (who.h) */
{
    const int i = c->small.nth & 3u;
    if (!(c->p[P_ROAM] & TN_ITS || (c->p[P_ROAM] & TN_YOURS && small_count(c))) || !tn_lets(c, WM_SMALL)) return 0;
    if (!c->small.nth) c->small.nth = (uint16_t)(4u + (c->b.step / 16u & 0xFFCu));   /* (not the same row of them each evening) */
    c->small.ask[i].step = c->b.step;
    c->small.ask[i].at = (uint16_t)(0x8000u | c->small.nth++);
    enter(c, EV_QUIET);                  /* (a hand was just on a dial: it goes on all the same, until the next turn) */
    return 1;
}
static int small_asked(const sk_core *c, uint32_t s)   /* the newest that was asked for and is there at that 16th: four bars, and on to the line where the others change. -1: none */
{
    int i, is = -1;
    for (i = 0; i < 4; i++)
        if (c->small.ask[i].at && s >= c->small.ask[i].step && s < ((c->small.ask[i].step + 2u * SMALL - 1u) & ~(SMALL - 1u)) && (is < 0 || c->small.ask[i].step > c->small.ask[is].step)) is = i;
    return is;
}
static void small_borrow(sk_core *c, int k, int l, uint32_t s, float in, float much, float luck)
{
    hd_state *h = &c->hands;
    const hd_loop *o = &h->s.loop[l];
    const hd_nudge *g = &h->s.nudge[l];
    const uint32_t round = hd_round(o), at = (c->small.asked ? s & (SMALL - 1u) : s) % round;   /* (asked for: from its beginning) */
    const float p = 2.0f * ((float)at + in) * hd_speed(o);
    int i;
    c->small.of[k] = (uint8_t)(l + 1);
    if (g->miss && !c->small.asked ? !hd_there(h, l, s - h->play[l].begun, hd_step_of(o, at)) : g->hole[hd_step_of(o, at) >> 4 & 15u] >> (hd_step_of(o, at) & 15u) & 1u || !small_there(c, s, 16u, luck)) much = 0.0f;
    much *= 0.01f * (float)(100 - g->less);
    for (i = 0; i < HD_LAYERS; i++) {
        const hd_layer *y = &h->s.layer[i];
        int f;
        if (!y->on || y->loop != l || y->lane == HD_KEY || y->rest || (f = hd_field(c, y)) < 0 || (y->lane < KL_N && hd_choice(tn_heard(c, y->lane), f))) continue;
        c->small.who[k] |= (uint8_t)(1u << y->lane);
        if (much > 0.0f) small_aim(c, y->lane, f, much * hd_read(h, y, p, hd_len(o)), y->on == 1);
    }
}
static float small_shape(const sk_core *c, uint32_t k, float x)   /* how far out it is, 0..1, at the 16th x of its two bars; home at both ends */
{
    static const uint8_t STEPS[4] = { 0x6Eu, 0x36u, 0x5Au, 0x7Cu };   /* beats it is out for */
    const int kind = (int)(4.0f * small_way(c, k + 4u));
    if (kind == 0) return 0.5f - 0.5f * p_sin((uint32_t)(x * 134217728.0f) + 0x40000000u);   /* there and back, all the way through */
    if (kind == 1) return x < 4.0f || x >= 28.0f ? 0.0f : (x - 4.0f) * (1.0f / 24.0f);       /* it climbs, and falls home */
    return STEPS[(int)(4.0f * small_way(c, k + 5u))] >> ((int)x >> 2 & 7) & 1 ? (int)x & 2 && kind == 3 ? 0.55f : 1.0f : 0.0f;
}
static int small_dial(const tn_sound *s, float r, float *way)   /* a dial of a sound that goes gradually; way: how far of its own way, and to which side */
{
    const int v = voice_of(s), at = (int)(5.0f * r);
    int f = at < 3 ? ROLE[v][at] : at == 3 ? F_ECHO : F_LEVEL;
    if (f < 0 || (f < K_PROPS && (hd_choice(s, f) || (v == KV_HUM && f == KH_OCTAVE)))) f = F_LEVEL;
    *way = f == F_LEVEL ? -0.45f : f == F_ECHO ? 0.35f : 0.5f;
    if (f < K_PROPS) {                   /* away from the end it stands near */
        int lo, hi;
        float x;
        tn_ends(s, f, &lo, &hi);
        x = hd_place((float)tn_field(s, f), (float)lo, (float)hi);
        if (x > 0.7f || (x > 0.35f && r * 40.0f - (float)(int)(r * 40.0f) < 0.5f)) *way = -*way;
    }
    return f;
}
static void small_own(sk_core *c, int k, uint32_t s, float in, float much, float luck)
{
    const uint32_t q = 16u * (uint32_t)k;
    const float x = (float)(s % 32u) + in, out = small_there(c, s, small_way(c, q + 3u) < 0.5f ? 4u : 16u, luck) ? much * small_shape(c, q, x) * (c->small.asked ? 0.75f + 0.25f * small_way(c, q + 6u) : 0.35f + 0.5f * small_way(c, q + 6u)) : 0.0f;
    int i, l, n = 0, was = -1;
    float way;
    c->small.of[k] = HD_LOOPS + 1;
    if (c->small.asked ? !((c->small.at + (uint32_t)k) & 1u) : small_way(c, q) < 0.48f) {       /* two of the big ones, one of them half as far */
        const int a = (int)(4.0f * small_way(c, q + 1u)), b = (a + 1 + (int)(3.0f * small_way(c, q + 2u))) & 3;
        c->small.who[k] |= 1u << HD_BIG;
        for (i = 0; i < 2; i++) {
            const int f = i ? b : a, up = c->p[f] < 30 || (c->p[f] < 78 && small_way(c, q + 7u + (uint32_t)i) < 0.65f);
            small_aim(c, HD_BIG, f, out * (i ? 0.25f : 0.4f) * (up ? 1.0f : -1.0f), 1);
        }
        return;
    }
    for (l = KL_LOW; l < KL_N; l++) n += heard(c, l) && !tn_ebbs(c, l);
    if (!n) return;
    i = (int)((c->small.asked ? (uint32_t)c->small.at : c->small.at + (uint32_t)k) % (uint32_t)n);   /* (round, so that it is never the same one twice) */
    for (l = KL_LOW; l < KL_N; l++) if (heard(c, l) && !tn_ebbs(c, l) && !i--) break;
    if (l >= KL_N) return;
    c->small.who[k] |= (uint8_t)(1u << l);
    for (i = 0; i < 2; i++) {
        const int f = small_dial(tn_heard(c, l), small_way(c, q + 9u + (uint32_t)i), &way);
        if (f == was || (i && small_way(c, q + 11u) < 0.4f)) continue;
        small_aim(c, l, f, out * way * (l == KL_METAL ? 0.5f : 1.0f), 1);
        was = f;
    }
}

static void small_look(sk_core *c, uint32_t step, float in, float by)   /* every look, after the loops' dials are aimed and before the hands' are */
{
    const hd_state *h = &c->hands;
    int far = c->p[P_LEAN], go = small_on(c) && TN_STATE[c->state].moves & MV_NUDGE && tn_lets(c, WM_SMALL);
    float more, much, luck;
    uint32_t s = c->again == 1 && step >= c->again_at ? c->again_at + (step - c->again_at) % TN_AGAIN : step;
    int k, i, l, n = 0, busy = 0;
    i = small_asked(c, s);
    if (i >= 0 && (c->again == 1 || (!c->still && !TN_LED(c)) || step - c->small.ask[i].step < 4u)) {   /* (STAY: the same four bars, over and over; but one that is asked for comes) */
        c->small.at = c->small.ask[i].at; c->small.from = c->small.ask[i].step; c->small.asked = 1;
    } else if (i < 0 && (c->again == 1 || (!c->still && !TN_LED(c) && (s & (SMALL - 1u)) < 4u))) {
        c->small.at = (uint16_t)(s / SMALL); c->small.from = 0; c->small.asked = 0;
    }
    if (c->small.asked) {
        far = far < 20 ? 20 : far;       /* (asked for: something, even at home) */
        go = c->p[P_ROAM] & (TN_YOURS | TN_ITS) && TN_STATE[c->state].moves & MV_NUDGE && tn_mode(c) == M_GEN && tn_lets(c, WM_SMALL);
    }
    more = far > 55 ? (float)(far - 55) * (1.0f / 45.0f) : 0.0f;
    much = c->small.asked ? 0.35f + 0.01f * (float)far : far < 55 ? (float)far * (1.0f / 55.0f) : 1.0f;
    luck = c->small.asked ? 1.1f : 0.66f + 0.3f * more;
    c->small.in = p_clamp(c->small.in + (go ? 4.0f : -4.0f) * by, 0.0f, 1.0f);
    for (k = 0; k < 2; k++) c->small.of[k] = c->small.who[k] = 0;
    for (k = 0; k < 4; k++) {            /* (once it is home, or a loop of theirs has it, it is not this that moves it) */
        int mine = 0;
        for (i = 0; i < HD_OUTS; i++) mine |= h->out[i].used && h->out[i].lane == HD_BIG && h->out[i].f == k && !h->out[i].on;
        if (!mine) c->small.big &= (uint8_t)~(1u << k);
    }
    if (!go && c->small.in <= 0.0f) return;
    s = SMALL * c->small.at + ((s - c->small.from) & (SMALL - 1u));
    for (l = 0; l < HD_LOOPS; l++) { busy |= hd_sounds(c, l) && hd_any(h, l); n += small_loop(c, l); }
    for (k = 0; k < (more > 0.0f || c->small.asked ? 2 : 1); k++) {
        const float r = small_way(c, 40u + (uint32_t)k);
        const int yours = c->p[P_ROAM] & TN_YOURS && n > k && (n > 1 || !(c->small.at & 1u) || !(c->p[P_ROAM] & TN_ITS));
        if (!c->small.asked && r > (k ? more : busy ? 0.34f + 0.5f * more : 0.9f)) continue;
        if (yours && (!(c->p[P_ROAM] & TN_ITS) || small_way(c, 42u + (uint32_t)k) < 0.75f)) {
            i = (int)((c->small.at + (uint32_t)k) % (uint32_t)n);
            for (l = 0; l < HD_LOOPS; l++) if (small_loop(c, l) && !i--) break;
            if (l < HD_LOOPS) small_borrow(c, k, l, s, in, c->small.in * much * (0.6f + 0.4f * more), luck);
        } else if (c->p[P_ROAM] & TN_ITS)
            small_own(c, k, s, in, c->small.in * much * (1.0f + 0.5f * more), luck);
    }
}
int tn_small(const sk_core *c, int lane)   /* what passes there now by itself: 0 nothing, 1 .. 8 that loop of yours, 9 one of its own */
{
    int k;
    for (k = 0; k < 2; k++) if (c->small.who[k] >> lane & 1u) return c->small.of[k];
    return 0;
}
#endif
