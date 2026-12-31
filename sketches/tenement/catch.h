/* TENEMENT: what was just heard, caught after it was, as a loop. (hands.h has the looper; this is a part of it. Only where there is room: a phone's page)
 *
 * lf1m, 2026-12-30: "any way to capture the recent stuff there in a loop? ... especially if it's been running awhile and lands someplace neat being able to
 * grab that in a loop, or even at times i will like finger drum that screen and mute / unmute / solo stuff and being able to capture that would be neat".
 *
 * CATCH HANDS (hd_grab) has what the fingers did, from a diary of them. But in GENERATIVE most of it is nobody's hand: sounds are swapped, lean, stray, come
 * and go. So here everything that is heard is written down, a frame every half 16th, sixteen bars of them, all the time; and a catch makes an ordinary loop of the
 * last few bars of that:
 *   - each sound, all of it, is a sign at the loop's start, and another wherever it turned into something else (a preset in a loop: hd_sign)
 *   - what moved in between is a layer of a dial, from where the sign has it; the big four from where they stand
 *   - keys that were held are presses; and so is being out, whoever did that: a mute, a solo, a tap, the weather. One layer a sound (HG_N + the sound)
 * Such a loop LEADS the sounds it has: nothing else moves by itself, or the loop would be another one each time round. A mute, a solo and a dial go on
 * top of it as ever. When it waits (GO ON), what moved by itself goes on from where it was */
#ifndef TENEMENT_CATCH_H
#define TENEMENT_CATCH_H
#ifndef TN_ROOMY
#define led_on(c, outs) ((void)(outs))
#define seen(c) ((void)0)
int hd_catch(sk_core *c, int bars) { (void)c; (void)bars; return -1; }
int hd_caught(const sk_core *c, int l) { (void)c; (void)l; return 0; }
void hd_let_go(sk_core *c) { (void)c; }
#else
/* ---------------------------------------------------------- it is played --- */
static void led_by(sk_core *c)           /* which sounds a caught loop has all of now (hd_wear: h->by is what plays) */
{
    hd_state *h = &c->hands;
    int l;
    const uint8_t was = h->led;
    h->led = 0;
    for (l = 0; l < KL_N; l++) {
        const int i = h->by[l][SG_MIX];
        if (h->wears[l] >> SG_MIX & 1 && i >= 0 && hd_away_by(h, h->s.sign[i].on - 1) <= 0.5f) h->led |= (uint8_t)(1u << l);
    }
    if (h->led && !was) {                /* who was in front is in its levels (seen): from here on it is a hand that puts one there */
        float far;
        c->lead = 0;
        c->hush = 0.0f;
        for (l = 0; l < KL_N; l++) c->mix[l] = mixed(c, l, 0, 0.0f, &far);
    }
}
static uint32_t led_read(const sk_core *c, uint32_t step)   /* the 16th of the patterns that one of the band's is: in a caught loop, the one that was heard there */
{
    const hd_state *h = &c->hands;
    int l;
    for (l = 0; l < KL_N; l++)
        if (h->led >> l & 1) {
            const int i = h->s.sign[h->by[l][SG_MIX]].on - 1;
            const hd_from *f = &h->s.from[i];
            const uint32_t at = hd_mod((int32_t)(step - h->play[i].begun), hd_round(&h->s.loop[i])) % (16u * h->s.loop[i].bars);
            if (!f->on) return step;
            return (at >> 4 == (uint32_t)f->cut >> 4 && at >= f->cut ? f->late : f->bar[(at >> 4) % f->on]) + (at & 15u);
        }
    return c->again == 1 ? c->again_at + (step - c->again_at) % TN_AGAIN : step;
}
static void led_on(sk_core *c, uint8_t outs)   /* whether each of them plays */
{
    hd_state *h = &c->hands;
    const uint8_t was = h->outs;
    int l;
    for (l = 0; l < KL_N; l++) {
        const uint8_t bit = (uint8_t)(1u << l);
        int out;
        if (!(h->led & bit)) {
            if (h->was_out & bit) c->d[l].in = c->d[l].on ? 1.0f : 0.0f;   /* it is let go: as it was before */
            h->was_out &= (uint8_t)~bit; h->forced &= (uint8_t)~bit;
            continue;
        }
        out = outs & bit || !h->s.sign[h->by[l][SG_MIX]].cut;
        if (!out || ((outs ^ was) & bit)) h->forced &= (uint8_t)~bit;   /* a hand had it back: until the loop does something with it again */
        c->d[l].in = out && !(h->forced & bit) ? 0.0f : 1.0f;
        h->was_out |= bit;
    }
    h->outs = outs;
    c->b.ahead = h->led ? led_read(c, c->b.step) - c->b.step : 0u;
}
static void led_back(sk_core *c, int l) { if (TN_LED(c) >> l & 1) c->hands.forced |= (uint8_t)(1u << l); }
static void led_in(sk_core *c, int l)    /* a tap on a sound that the catch has out just now: this time out is over, every time round. The others stay */
{
    hd_state *h = &c->hands;
    hd_sign *q;
    int y, i, all, from, to, more;
    if (!(TN_LED(c) >> l & 1) || h->forced >> l & 1) return;
    q = &h->s.sign[h->by[l][SG_MIX]];
    if (q->cut && !(h->outs >> l & 1)) return;
    hd_mark(c, 1, 1);
    h->rev++;
    if (!q->cut) { q->cut = 1; return; }   /* it was out all the way */
    if ((y = hd_find(c, q->on - 1, HD_KEY, HG_N + l)) < 0) return;
    all = hd_long(&h->s.loop[q->on - 1]);
    from = (int)hd_mod((int32_t)(h->now - 2u * h->play[q->on - 1].begun), (uint32_t)all);
    to = from + 1;
    for (more = 1; more && to - from < all;)   /* one that goes over the loop's end can be two presses, end to end: what touches it goes with it */
        for (more = i = 0; i < HD_TAPS; i++) {
            int a, n, back, end;
            if (h->s.tap[i].layer != y + 1 || !hd_tap_is(h, &h->s.tap[i], &a, &n)) continue;
            back = (int)hd_mod(from - a, (uint32_t)all);
            end = (int)hd_mod(a - from, (uint32_t)all);
            if (back > n && end > to - from) continue;
            h->s.tap[i].layer = 0;
            end = back <= n ? from - back + n : from + end + n;
            if (back <= n) from -= back;
            if (end > to) to = end;
            more = 1;
        }
}
static void led_level(sk_core *c, int l, int v)   /* a fader over a caught loop: it is that loud in there now, every time round */
{
    hd_state *h = &c->hands;
    int i, loop;
    if (!(TN_LED(c) >> l & 1)) return;
    loop = h->s.sign[h->by[l][SG_MIX]].on;
    hd_mark(c, 1, 1);
    for (i = 0; i < HD_SIGNS; i++)
        if (h->s.sign[i].on == loop && h->s.sign[i].lane == l && h->s.sign[i].part == SG_MIX) *hd_in(&h->s.sign[i], F_LEVEL) = (int16_t)v;
    h->worn[l].level = (int16_t)v;
    h->rev++;
}
int hd_caught(const sk_core *c, int l)   /* is that loop a catch: it has whole sounds */
{
    const hd_state *h = &c->hands;
    int i;
    for (i = 0; i < HD_SIGNS; i++) if (h->s.sign[i].on == l + 1 && h->s.sign[i].part == SG_MIX) return 1;
    return 0;
}
void hd_let_go(sk_core *c)               /* every catch that goes round, also one that comes at the next bar, or has a turn coming */
{
    hd_state *h = &c->hands;
    int i, n = 0;
    for (i = 0; i < HD_LOOPS; i++) {
        const int soon = h->queue == i || h->play[i].fire;
        if (!hd_caught(c, i) || (!soon && !hd_sounds(c, i))) continue;
        n++;
        if (h->queue == i) h->queue = -1;
        h->play[i].fire = 0;
        if (h->s.loop[i].kind == HL_UNDER) h->s.loop[i].rest = 1;
        else if (h->s.loop[i].kind == HL_ONCE) h->play[i].on = 0;
        else if (h->s.main == i || h->s.main < 0) h->s.wait = 1;
    }
    for (i = 0; i < HD_LOOPS && !n && h->s.chain && !h->s.wait; i++) if (h->s.loop[i].kind == HL_NEXT && hd_caught(c, i)) n = h->s.wait = 1;
    if (!n) return;
    h->rec = h->erase = 0;
    h->glide = 1.0f;
    h->rev++;
}

/* ------------------------------------------------------ it is written down --- */
static void seen(sk_core *c)             /* every look: the point nearest to now. The last look that is nearest to it is what stands */
{
    hd_state *h = &c->hands;
    const uint32_t at = 2u * h->was_step + (uint32_t)(2.0f * h->in + 0.5f);
    const int busy = busy_one(c);
    float pull, crowd, *big;
    uint8_t in = 0, kit = 0;
    int l, i;
    if (c->stopped || !c->b.step) return;
    if (at != h->newest || !h->seen) {
        h->seen = h->seen && at == h->newest + 1u ? h->seen + (h->seen < HD_BARS * HD_PT) : 1u;
        h->newest = at;
    }
    big = h->frame[at % (HD_BARS * HD_PT)].big;
    for (i = 0; i < 4; i++) big[i] = p_clamp((float)c->p[i] + c->sway[i] + hd_big(h, i), 0.0f, 100.0f);
    pull = pulled(c, big);
    crowd = p_clamp(pull + crowds(c), -1.1f, 1.1f);
    pull = p_clamp(pull, -1.1f, 1.1f);
    for (l = 0; l < KL_N; l++) {
        tn_sound t, *s = &h->frame[at % (HD_BARS * HD_PT)].s[l];
        const tn_drift *d = &c->d[l];
        const int one = c->alone == l + 1, there = one || (!(c->mute >> l & 1) && d->in >= 0.5f && !(tn_station(c) && c->away[l] >= 0.5f));   /* (there: or it would be, but for the solo) */
        int is = c->alone ? one : there, gone = 0;
        as_heard(c, l, &t);
        if (hd_sound(c, l, &t, s) == &t) tn_copy(s, &t, sizeof t);
        caught_one(c, l, s, pull, crowd, busy);
        if (d->kin < 0 && d->lean > 0.0f && !(TN_LED(c) >> l & 1))   /* no relative: it leans on its own tone and length (hear) */
            for (i = TO_TONE; i <= TO_LENGTH; i += TO_LENGTH - TO_TONE) {
                const int r = ROLE[voice_of(s)][i];
                if (r >= 0 && !(d->held >> r & 1)) s->v[r] = (int16_t)(held_in(tn_prop(s, r), by_oct(tn_prop(s, r), (float)s->v[r], (i == TO_TONE ? 1.1f : -0.8f) * d->lean)) + 0.5f);
            }
        if (floods(c, l)) {              /* how far in it is, not that it floods: that has its own time, and the loop another */
            const float sea = c->alone == l + 1 ? 1.0f : c->sea[l];
            if (sea < 0.04f) is = 0, gone = 1;
            if (moves(voice_of(s), s->lfo.to) == TO_LEVEL) s->level = (int16_t)lim((int)((float)s->level * p_sqrt(2.0f * sea) + 0.5f), SK_PAR[P_LEVEL].lo, SK_PAR[P_LEVEL].hi);
            if (l == KL_DUST || l == KL_METAL) s->trim = (int16_t)((int)(500.5f - sea * (100.0f - (float)s->trim)) - 400);
            s->lfo.depth = 0;
        }
        {                                /* and how far in front, or how far back, it was */
            float far;
            const float db = c->mix[l] - mixed(c, l, 0, 0.0f, &far);
            if (db > 0.1f || db < -0.1f) s->level = (int16_t)lim((int)((float)s->level * k_gain(0.5f * db) + 0.5f), SK_PAR[P_LEVEL + l].lo, SK_PAR[P_LEVEL + l].hi);
        }
        in |= (uint8_t)(is << l);
        kit |= (uint8_t)((there && !gone) << l);
    }
    h->frame[at % (HD_BARS * HD_PT)].in = in;
    h->frame[at % (HD_BARS * HD_PT)].kit = kit;
    h->frame[at % (HD_BARS * HD_PT)].alone = c->alone;
    h->frame[at % (HD_BARS * HD_PT)].held = TN_HELD(c);
    h->frame[at % (HD_BARS * HD_PT)].read = led_read(c, at >> 1);
}

/* ------------------------------------------------------------ it is caught --- */
typedef struct { sk_core *c; int to, n, under; uint32_t end, line; } hd_net;   /* under: the kit under a solo that was there all the time */
static uint32_t net_slot(const hd_net *q, int i)   /* the frame of the loop's i-th point, in the order they were heard; before the first one, the first */
{
    const uint32_t ago = (uint32_t)(q->n - 1 - i), seen = q->c->hands.seen;
    return (q->end - (ago < seen ? ago : seen - 1u)) % (HD_BARS * HD_PT);
}
static const tn_sound *net_sound(const hd_net *q, int i, int l) { return &q->c->hands.frame[net_slot(q, i)].s[l]; }
static int net_point(const hd_net *q, int i) { return (int)hd_mod((int32_t)(q->end - (uint32_t)(q->n - 1 - i) - q->line), (uint32_t)q->n); }   /* and where in the loop that is */
static int net_other(const tn_sound *a, const tn_sound *b, int part)   /* it turned into something else: no dial goes from the one to the other */
{
    int f;
    if (part == SG_VOICE && a->cut != b->cut) return 1;
    if (part == SG_PHRASE && (a->phrase != b->phrase || !tn_steps_same(a, b) || a->turn != b->turn || a->loop != b->loop)) return 1;
    for (f = 0; f < F_N; f++)
        if (hd_part(f) == part && (f == F_RATE || f == F_STUCK || f == F_TRIM || hd_choice(a, f)) && tn_field(a, f) != tn_field(b, f)
            && (f != F_TRIM || tn_field(a, f) - tn_field(b, f) > 6 || tn_field(b, f) - tn_field(a, f) > 6)) return 1;
    return 0;
}
static int net_sign(const hd_net *q, int i, int l, int part, const tn_sound *s)
{
    hd_state *h = &q->c->hands;
    int k;
    for (k = 0; k < HD_SIGNS && h->s.sign[k].on; k++) { }
    if (k == HD_SIGNS) { h->full = 1; return -1; }
    h->s.sign[k].on = (uint8_t)(q->to + 1); h->s.sign[k].lane = (uint8_t)l; h->s.sign[k].part = (uint8_t)part; h->s.sign[k].spare = 0; h->s.sign[k].at = (int16_t)net_point(q, i);
    hd_sign_of(&h->s.sign[k], s);
    return k;
}
static float net_off(const tn_sound *s, const tn_sound *from, int f)
{
    int lo, hi;
    tn_ends(from, f, &lo, &hi);
    return hd_place((float)lim(tn_field(s, f), lo, hi), (float)lo, (float)hi) - hd_place((float)lim(tn_field(from, f), lo, hi), (float)lo, (float)hi);
}
#define NET_SAME 0.012f                  /* less than that of its way, and a dial stood still */
static void net_part(const hd_net *q, int l, int part)
{
    sk_core *c = q->c;
    hd_state *h = &c->hands;
    int i, a, b, f;
    for (a = 0; a < q->n && !h->full; a = b) {   /* a stretch in which it is one thing */
        const tn_sound *from = net_sound(q, a, l);
        for (b = a + 1; b < q->n && !net_other(from, net_sound(q, b, l), part); b++) { }
        if (net_sign(q, a, l, part, from) < 0) return;
        for (f = 0; f < F_N; f++) {
            float most = 0.0f;
            int y;
            if (hd_part(f) != part || part == SG_PHRASE || f == F_RATE || f == F_STUCK || f == F_TRIM || hd_choice(from, f)) continue;
            for (i = a + 1; i < b; i++) { const float x = net_off(net_sound(q, i, l), from, f); most = x > most ? x : -x > most ? -x : most; }
            if (most < NET_SAME) continue;
            for (y = 0; y < HD_LAYERS; y++)
                if (h->s.layer[y].on && h->s.layer[y].loop == q->to && h->s.layer[y].lane == l && h->s.layer[y].f == f && (f >= K_PROPS || h->s.layer[y].voice == voice_of(from))) break;
            if (y == HD_LAYERS) {
                if ((y = hd_new(c, q->to, l, f)) < 0) return;
                h->s.layer[y].voice = (uint8_t)voice_of(from);
            }
            for (i = a; i < b; i++) hd_put(h, &h->s.layer[y], net_point(q, i), hd_int(net_off(net_sound(q, i, l), from, f)));
        }
    }
}
static int net_down(const hd_net *q, int i, int g)   /* is it held then, and which of the two */
{
    const uint32_t s = net_slot(q, i);
    const uint8_t held = q->c->hands.frame[s].held;
    if (g >= HG_N) return !((q->under ? q->c->hands.frame[s].kit : q->c->hands.frame[s].in) >> (g - HG_N) & 1);
    return held & HD_KEYS[g][0] ? 1 : held & HD_KEYS[g][1] ? 2 : 0;
}
static void net_keys(const hd_net *q, int g)
{
    hd_state *h = &q->c->hands;
    int i, k, y = -1;
    for (i = 0; i < q->n && !h->full; i = k) {
        const int v = net_down(q, i, g);
        for (k = i + 1; k < q->n && net_down(q, k, g) == v; k++) { }
        if (!v) continue;
        if (y < 0 && (y = hd_new(q->c, q->to, HD_KEY, g)) < 0) return;
        if (hd_tap_new(h, y, v, net_point(q, i), k - i) < 0) { h->full = 1; return; }
    }
}
int hd_catch(sk_core *c, int bars)
{
    hd_state *h = &c->hands;
    hd_net q;
    int i, l, g;
    bars = lim(bars, 1, HD_BARS);
    if (h->seen < HD_PT / 2) return -1;
    while (bars > 1 && h->seen + HD_PT / 2 < (uint32_t)bars * HD_PT) bars--;
    if ((q.to = hd_free(h)) < 0) { h->full = 1; return hd_hold(c, HA_HEARD, bars); }
    q.c = c; q.n = bars * HD_PT; q.end = h->newest; q.line = 2u * hd_line(c);
    q.under = h->under > 1 ? h->under - 1 : 0;   /* (the solo of when it was asked for: it may have ended while the catch waited) */
    for (i = 0; i < q.n && q.under; i++) if (h->frame[net_slot(&q, i)].alone != q.under) q.under = 0;
    h->full = 0;
    { const hd_loop o = { (uint8_t)bars, 2, 0, HL_NEXT, 0, 0 }; h->s.loop[q.to] = o; h->s.slide[q.to] = SL_CUT; hd_full(h, q.to); }
    for (l = 0; l < KL_N && !h->full; l++) {
        int plays = 0, k;
        for (i = 0; i < q.n; i++) plays |= !net_down(&q, i, HG_N + l);
        if (!plays) {                    /* it was out all the time: that is all there is to say of it */
            if ((k = net_sign(&q, 0, l, SG_MIX, net_sound(&q, q.n - 1, l))) >= 0) h->s.sign[k].cut = 0;
            continue;
        }
        for (g = 0; g < SG_N; g++) net_part(&q, l, g);
        net_keys(&q, HG_N + l);
    }
    for (g = 0; g < HG_N; g++) net_keys(&q, g);
    for (l = 0; l < 4 && !h->full; l++) {
        float most = 0.0f;
        int y;
        for (i = 0; i < q.n; i++) { const float x = 0.01f * (h->frame[net_slot(&q, i)].big[l] - (float)c->p[l]); most = x > most ? x : -x > most ? -x : most; }
        if (most < 0.005f || (y = hd_new(c, q.to, HD_BIG, l)) < 0) continue;
        for (i = 0; i < q.n; i++) hd_put(h, &h->s.layer[y], net_point(&q, i), hd_int(0.01f * (h->frame[net_slot(&q, i)].big[l] - (float)c->p[l])));
    }
    {                                    /* where the patterns were: from the last 16th that was heard back */
        hd_from *f = &h->s.from[q.to];
        const int now = net_point(&q, q.n - 1) >> 1;
        f->on = (uint16_t)bars;
        f->cut = (uint16_t)((now + 1) & 15 ? now + 1 : 0xFFFF);
        for (i = 0; i < bars; i++) f->bar[i] = 0;
        for (i = 0; i < q.n; i++) {      /* (the oldest first, so the newest stands) */
            const int at = net_point(&q, i) >> 1;
            const uint32_t from = h->frame[net_slot(&q, i)].read - (uint32_t)(at & 15);
            if (at >= f->cut && at >> 4 == f->cut >> 4) f->late = from; else f->bar[at >> 4] = from;
        }
    }
    if (h->full) {
        hd_undone(c, q.to);
        return hd_hold(c, HA_HEARD, bars);
    }
    /* and from here on it is this that plays */
    for (i = 0; i < HD_LOOPS; i++) if (i != q.to && h->s.loop[i].kind == HL_UNDER) h->s.loop[i].rest = 1;   /* (what they did is in it) */
    if (c->again) again(c, 0);
    for (l = 0; l < 4; l++) c->sway[l] = 0.0f;
    for (l = 0; l < KL_N; l++) h->bent[l] = h->kept[l] = h->ever[l] = 0;
    c->mute = c->woke = 0;
    if (!q.under) c->alone = 0;
    else if (c->alone && !c->goes_on) c->goes_on = 2;   /* (or the loop would stand still under it. 2: UNDO has it hold again) */
    h->forced = 0;
    h->rec = h->erase = h->s.wait = 0;
    h->s.cur = (uint8_t)(h->s.main < 0 ? 0 : h->s.main);
    hd_go(c, q.to);
    h->s.cur = (uint8_t)q.to;
    h->log_n = 0;
    h->rev++;
    return q.to;
}
#endif
#endif
