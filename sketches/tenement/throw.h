/* SPDX-License-Identifier: MPL-2.0 */
/* THROW IT on a sound's pattern, its envelope or its LFO: another take of what is there, and never of the take before. (Included by core.c, where
 * there is room for it: K_STEPS. On the FM-1, and on a voice everywhere, a throw is what it always was: another of its kind.)
 * What stands there when it is first thrown is the SEED. Thrown again, it is the seed that is varied again. Whatever a hand changes in between is the
 * next seed; and a step back has the seed as it was, however often it was thrown.
 *   A pattern: what carries the groove stays (th_holds). A few small things happen round it, two to four of them, and which they are likely to be is
 *   the sound's own (TH_ROLE): a kick only gets a ghost or leans on a beat a little less, dust is thrown about, a voice leaves a gap or finds another
 *   note, what is held hardly moves. Notes are only ever ones the pattern's own notes can go to in the scale. The pattern itself, where it starts, how
 *   long it is and THIN stay a hand's; and a row of a length of its own goes on round as it was drawn.
 *   An envelope and an LFO: the same shape, some way longer or shorter, deeper or slower. One that is off comes in, lightly. */
#ifndef TN_THROW_H
#define TN_THROW_H
enum { TH_GHOST, TH_GAP, TH_MOVE, TH_HIT, TH_PITCH, TH_SLIDE, TH_N };
typedef struct { uint8_t least, more, soft, loud, odds[TH_N], most[TH_N]; int8_t to[6]; } th_role;   /* how many changes, and up to so many more; how hard a ghost is, from .. to; how likely each kind is; the most of each; where a note goes, 0: no further */
static const th_role TH_ROLE[KL_N] = {
    { 1, 2, 22, 36, { 4, 1, 1, 4, 0, 0 }, { 1, 1, 1, 2, 0, 0 }, { 0 } },
    { 2, 2, 30, 50, { 2, 1, 2, 3, 3, 1 }, { 1, 1, 1, 2, 2, 1 }, { 3, -2, 5, -5, 0 } },
    { 3, 2, 18, 42, { 4, 2, 3, 4, 1, 0 }, { 3, 2, 2, 3, 1, 0 }, { 12, 3, 7, -5, 0 } },
    { 2, 2, 28, 50, { 1, 3, 3, 2, 4, 1 }, { 1, 1, 1, 2, 2, 1 }, { 3, -2, 5, 7, -5, 12 } },
    { 2, 1, 25, 45, { 1, 2, 3, 3, 3, 0 }, { 1, 1, 1, 2, 1, 0 }, { 3, -5, 7, 5, -2, 0 } },
    { 1, 1, 34, 52, { 3, 0, 0, 3, 2, 0 }, { 1, 0, 0, 2, 1, 0 }, { 3, -2, -5, 5, 0 } },
};

int tn_line_can(int cut)                 /* what of a line its voice can do: 1 a pitch, 2 a slide. Noise has neither, and what is struck rings as it was struck */
{
    const int v = cut < 0 ? KV_HISS : K_CUT[cut].voice;
    return v == KV_GRAIN || v == KV_HISS || v == KV_WALL || v == KV_RUMBLE ? 0 : v == KV_METAL ? 1 : 3;
}

static int th_die(sk_core *c, int n) { const int i = (int)(p_rndf(&c->dice) * (float)n); return i < n ? i : n - 1; }
static float th_by(sk_core *c, float least, float most)   /* so far one way or the other, and never next to nothing */
{
    const float x = least + (most - least) * p_rndf(&c->dice);
    return p_rndf(&c->dice) < 0.5f ? -x : x;
}
static char th_at(const tn_sound *s, int i)
{
    k_how h;
    sk_zero(&h, sizeof h);
    h.add = s->add; h.cut = s->off;
    return k_written(&K_PHRASE[s->phrase], k_length(&K_PHRASE[s->phrase]), &h, i);
}
static int th_loop(const tn_sound *s, int l)
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    return s->loop > 0 && s->loop < 33 ? s->loop : k_is_name(q) && l == KL_LOW ? 16 : k_length(q);
}
static int th_hard(const tn_sound *s, int i) { return !s->line.hit_n && s->line.hit[i] ? s->line.hit[i] : k_hit_of(th_at(s, i)); }
static int th_hits(const tn_sound *s, int loop) { int i, n = 0; for (i = 0; i < loop; i++) n += k_is_hit(th_at(s, i)); return n; }
static void th_flip(tn_sound *s, int i)  /* a step in, or out, as a finger does it */
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    if (i < k_length(q) && k_is_hit(q->grid[i])) s->off ^= 1u << i;
    else s->add ^= 1u << i;
}

static uint32_t th_holds(const tn_sound *s, int l, int loop)   /* the hits that carry it, a bit each: the first, the loud ones, and all in the place of the beat where most of it is */
{
    int in[4] = { 0 }, i, top = 0, first = 1;
    uint32_t held = 0;
    for (i = 0; i < loop; i++) if (k_is_hit(th_at(s, i))) in[i & 3] += th_hard(s, i);
    for (i = 1; i < 4; i++) if (in[i] > in[top]) top = i;
    for (i = 0; i < loop; i++) {
        const int hard = th_hard(s, i);
        if (!k_is_hit(th_at(s, i))) continue;
        if (first || hard >= 90 || (l == KL_FLOOR && hard >= 60) || (l != KL_VOICE && !(loop & 3) && hard >= 60 && (!(i & 3) || (i & 3) == top))) held |= 1u << i;
        first = 0;
    }
    return held;
}

static int th_fits(const tn_sound *s, int l, int loop, int i, int by)   /* can the hit at i go by so many semitones, whichever of its notes it has when it comes round */
{
    static const uint16_t SCALE = 1u << 0 | 1u << 3 | 1u << 5 | 1u << 7 | 1u << 10;
    const k_phrase *q = &K_PHRASE[s->phrase];
    const int slow = k_spells(q, l);
    k_how h;
    k_read_t r;
    int lap;
    sk_zero(&h, sizeof h);
    h.loop = loop; h.add = s->add; h.cut = s->off; h.line = &s->line;
    for (lap = 0; lap < 8; lap++) {
        int to;
        k_read_in(q, l, &h, (uint32_t)(lap * loop + i) << slow, &r);
        to = r.note + r.pitch + by;
        if (r.c == '.' || to < -12 || to > 19 || !(SCALE >> (to + 24) % 12 & 1u)) return 0;
    }
    return 1;
}

static int th_change(sk_core *c, tn_sound *s, int l, int loop, uint32_t held, uint32_t *had, int what)   /* one of those, somewhere. had: the steps that have had theirs. 0: there was no place for it */
{
    const th_role *R = &TH_ROLE[l];
    const k_phrase *q = &K_PHRASE[s->phrase];
    const int one = q->nn < 2 || k_is_name(q), hits = th_hits(s, loop), can = tn_line_can(s->cut);   /* one: another hit more or less turns no melody round */
    int tries, i, to, v, on = 0;
    for (i = 0; i < loop; i += 4) on |= k_is_hit(th_at(s, i));
    for (tries = 0; tries < 24; tries++) {
        i = th_die(c, loop);
        if (*had >> i & 1u) continue;
        if (what == TH_GHOST) {
            const char is = th_at(s, i);
            if ((!one && l != KL_DUST) || 2 * hits >= loop || (is != '.' && l != KL_AIR) || k_is_hit(is)) continue;
            if (l == KL_AIR ? i < 5 || i & 1 || (!(i & 3) && !on) : !(i & 3)) continue;   /* (nor what lies between the beats) */
            if (l == KL_FLOOR && (i & 15) != 7 && (i & 15) != 10 && (i & 15) < 14) continue;   /* (where a drummer would have it: into a beat) */
            th_flip(s, i);
            s->line.pitch[i] = s->line.pitch_n ? s->line.pitch[i] : 0;
            s->line.slide &= ~(1u << i);
            if (!s->line.hit_n) s->line.hit[i] = (int8_t)(R->soft + th_die(c, R->loud - R->soft + 1));
            *had |= 1u << i;
            return 1;
        }
        if (!k_is_hit(th_at(s, i))) continue;
        if (what == TH_GAP || what == TH_MOVE) {
            if (held >> i & 1u || (i + 1 < loop && th_at(s, i + 1) == '-')) continue;   /* (what is held would leave its tail behind) */
            if (what == TH_GAP) {
                if (hits < 4 || (!one && l == KL_LOW)) continue;
                th_flip(s, i);
                *had |= 1u << i;
                return 1;
            }
            to = i + (p_rndf(&c->dice) < 0.5f ? 1 : -1);
            if (to < 0 || to >= loop || *had >> to & 1u || th_at(s, to) != '.' || (l < KL_DUST && !(to & 3))) continue;   /* (nothing lands on the kick by accident) */
            v = th_hard(s, i);
            { const int slid = th_at(s, i) == '~' || s->line.slide >> i & 1u;
              th_flip(s, i); th_flip(s, to);
              s->line.slide = (s->line.slide & ~(1u << to)) | (uint32_t)(slid && can & 2) << to; }
            if (!s->line.hit_n) s->line.hit[to] = (int8_t)(v == k_hit_of(th_at(s, to)) ? 0 : v);
            if (!s->line.pitch_n) s->line.pitch[to] = s->line.pitch[i];
            *had |= 1u << i | 1u << to;
            return 1;
        }
        if (what == TH_HIT) {
            if (s->line.hit_n) return 0;
            v = th_hard(s, i);
            if (l == KL_FLOOR && !i) continue;
            to = held >> i & 1u && (l == KL_FLOOR || *had) ? v - 6 - th_die(c, 9) : v + (int)th_by(c, 12.0f, 28.0f);
            to = lim(to, l == KL_FLOOR ? 24 : 20, 90);
            if (to - v < 5 && v - to < 5) continue;
            s->line.hit[i] = (int8_t)to;
            *had |= 1u << i;
            return 1;
        }
        if (what == TH_PITCH) {
            if (!(can & 1) || s->line.pitch_n) return 0;
            if (l == KL_LOW && held >> i & 1u && hits > 2 && !(i & 7)) continue;
            v = R->to[th_die(c, 6)];
            if (!v || !th_fits(s, l, loop, i, v)) continue;
            s->line.pitch[i] = (int8_t)(s->line.pitch[i] + v);
            *had |= 1u << i;
            return 1;
        }
        if (what == TH_SLIDE) {
            if (!(can & 2) || hits < 2) return 0;
            if (s->line.slide >> i & 1u || th_at(s, i) == '~') continue;
            s->line.slide |= 1u << i;
            *had |= 1u << i;
            return 1;
        }
    }
    return 0;
}

static void th_steps(sk_core *c, tn_sound *s, int l, const tn_sound *seed, const tn_sound *last)
{
    const th_role *R = &TH_ROLE[l];
    const int loop = th_loop(s, l);
    int16_t *did = c->threw + 2;
    int round, i, n, tries, all;
    for (round = 0; round < 16; round++) {
        uint32_t held, had = 0;
        tn_steps_from(s, seed);
        held = th_holds(s, l, loop);
        for (i = 0; i < TH_N; i++) did[i] = 0;
        n = R->least + th_die(c, R->more + 1);
        for (tries = 0; tries < 30 && n > 0; tries++) {
            for (all = i = 0; i < TH_N; i++) all += did[i] < R->most[i] ? R->odds[i] : 0;
            if (!all) break;
            all = th_die(c, all);            /* (one that is only a little softer would hardly be heard: something else first, if there is a place for it) */
            for (i = 0; i < TH_N; i++) {
                const int odds = did[i] < R->most[i] ? R->odds[i] : 0;
                if (all < odds) break;
                all -= odds;
            }
            if (i == TH_HIT && !had && tries < 16 && round < 4) continue;
            if (i < TH_N && th_change(c, s, l, loop, held, &had, i)) did[i]++, n--;
        }
        if (!tn_steps_same(s, seed) && !tn_steps_same(s, last)) return;
    }
}

static int th_long(sk_core *c, int v, float least, float most, int hi)   /* a time, some way longer or shorter */
{
    return lim((int)(((float)v + 4.0f) * p_exp2(th_by(c, least, most)) - 3.5f), 0, hi);
}
static void th_env(sk_core *c, tn_sound *s, int l)
{
    tn_env *e = &s->env;
    int lo, hi;
    if (e->floor >= 99) {                /* there is none: a light one, that suits it */
        const tn_env *q = &TN_ENV[l == KL_AIR ? 4 + th_die(c, 2) : 1 + th_die(c, 3)].e;
        e->attack = q->attack; e->hold = q->hold; e->fade = q->fade;
        e->floor = (int16_t)(l == KL_FLOOR ? 55 : 35);
    }
    if (e->attack > 4) { tn_ends(s, F_ATTACK, &lo, &hi); e->attack = (int16_t)th_long(c, e->attack, 0.2f, 0.6f, hi); }
    tn_ends(s, F_HOLD, &lo, &hi); e->hold = (int16_t)th_long(c, e->hold, 0.2f, 0.6f, hi);
    tn_ends(s, F_FADE, &lo, &hi); e->fade = (int16_t)th_long(c, e->fade, 0.25f, 0.7f, hi);
    e->floor = (int16_t)lim(e->floor + (int)th_by(c, 4.0f, 14.0f), 0, 85);
}
static void th_lfo(sk_core *c, tn_sound *s, int l)
{
    static const uint8_t KIN[SH_N] = { SH_WANDERS, SH_RISES, SH_FALLS, SH_WANDERS, SH_SINE, SH_STEPS, SH_FLOODS };
    tn_lfo *w = &s->lfo;
    if (w->depth <= 0) {
        w->rate = (int16_t)(5 + th_die(c, 4));
        w->depth = (int16_t)(l == KL_FLOOR ? 14 : 24);
        w->shape = (int16_t)(p_rndf(&c->dice) < 0.5f ? SH_SINE : SH_WANDERS);
    } else if (p_rndf(&c->dice) < 0.3f)
        w->shape = KIN[lim(w->shape, 0, SH_N - 1)];
    if (w->rate > 9) w->rate = (int16_t)lim(w->rate + (p_rndf(&c->dice) < 0.5f ? -1 : 1), 10, TN_RATES - 1);   /* (the long ones stay long) */
    else w->rate = (int16_t)lim(w->rate + (p_rndf(&c->dice) < 0.5f ? -1 : 1), 1, 9);
    w->depth = (int16_t)lim(w->depth + (int)th_by(c, 5.0f, 15.0f), tidal(w) && w->depth >= 50 ? 50 : 8, 100);
}

static int th_same(const tn_sound *a, const tn_sound *b, int part)
{
    if (part == SG_PHRASE) return a->phrase == b->phrase && tn_steps_same(a, b);
    if (part == SG_ENV) return a->env.attack == b->env.attack && a->env.hold == b->env.hold && a->env.fade == b->env.fade && a->env.floor == b->env.floor;
    return a->lfo.rate == b->lfo.rate && a->lfo.depth == b->lfo.depth && a->lfo.shape == b->lfo.shape;
}
static void th_part(tn_sound *s, const tn_sound *from, int part)   /* (an LFO goes on moving what it moves) */
{
    if (part == SG_PHRASE) tn_steps_from(s, from);
    else if (part == SG_ENV) s->env = from->env;
    else { s->lfo.rate = from->lfo.rate; s->lfo.depth = from->lfo.depth; s->lfo.shape = from->lfo.shape; }
}
static uint32_t th_fields(int part) { return part == SG_PHRASE ? 1u << F_NAME : part == SG_ENV ? 1u << F_ATTACK | 1u << F_HOLD | 1u << F_FADE | 1u << F_FLOOR : 1u << F_RATE | 1u << F_DEPTH | 1u << F_SHAPE; }

/* before it is done: is what stands there what the last throw made of it? Then the seed stands. If not, this is the seed. Either way that is what a step back goes to */
static void th_begin(sk_core *c, int l, int part)
{
    tn_thrown *t = &c->thrown[l][part - SG_ENV];
    const int loops = hd_writes(c) || TN_LED(c) >> l & 1;   /* (it goes into a loop: they have steps back of their own) */
    tn_sound is;
    leant(c, l, &is);
    c->threw[0] = (int16_t)part;
    c->threw[1] = t->on && th_same(&is, &t->last, part);
    if (!c->threw[1]) {
        tn_copy(&t->seed, &is, sizeof is);
        tn_copy(&t->last, &is, sizeof is);
        t->on = 1;
        if (!loops) note_before(c);
    } else if (!loops) {
        if (c->before.s[l].phrase == is.phrase || part != SG_PHRASE) th_part(&c->before.s[l], &t->seed, part);
        if (c->d_before[l].has && (c->d_before[l].got.phrase == is.phrase || part != SG_PHRASE)) th_part(&c->d_before[l].got, &t->seed, part);
    }
}
static void th_do(sk_core *c, tn_sound *s, int part)   /* s: the sound in hand */
{
    const int l = c->picked;
    tn_thrown *t = &c->thrown[l][part - SG_ENV];
    int i;
    for (i = 2; i < TN_THREW; i++) c->threw[i] = 0;
    if (part == SG_PHRASE) th_steps(c, s, l, &t->seed, &t->last);
    else for (i = 0; i < 8; i++) {
        th_part(s, &t->seed, part);
        if (part == SG_ENV) th_env(c, s, l); else th_lfo(c, s, l);
        if (!th_same(s, &t->seed, part) && !th_same(s, &t->last, part)) break;
    }
    if (part != SG_PHRASE) {             /* what is said of it: the dial that went furthest, in its own steps */
        const int to = part == SG_ENV ? F_FLOOR : F_DEPTH;
        float far = 0.0f;
        c->threw[2] = part == SG_ENV ? t->seed.env.floor >= 99 : t->seed.lfo.depth <= 0;
        for (i = part == SG_ENV ? F_ATTACK : F_RATE; i <= to; i++) {
            const int was = tn_field(&t->seed, i), is = tn_field(s, i), all = i == F_FLOOR || i == F_DEPTH ? 40 : i == F_RATE ? 3 : (was > is ? was : is) + 40;
            const float by = (float)(is > was ? is - was : was - is) / (float)all;
            if (by > far) far = by, c->threw[3] = (int16_t)i, c->threw[4] = (int16_t)was, c->threw[5] = (int16_t)is;
        }
    }
    tn_copy(&t->last, s, sizeof t->last);
}
#endif
