/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_play.h - the kit, playing: six lanes on one clock, a cut and a phrase in each, one echo, one room, out in stereo.
 * What every small thing made from the kit needs and none should write again. sketches/kindling is a whole toy on it and
 * kit/ is the page on it; OFFCUTS cuts between its lanes sample by sample and keeps a deck of its own.
 *
 *   static k_band b;                                       (all zero to begin with)
 *   k_band_init(&b, mem);                                  mem: K_BAND_FLOATS floats, zeroed
 *   k_band_put(&b, KL_LOW, k_cut_at("LUNG"), k_phrase_at("HELD"));     fades over from what was there. A cut of -1: silence
 *   b.lane[KL_LOW].v[3] = 500.0f;                          any prop, at any time; .how turns, shortens and trims the phrase
 *   b.bpm, b.room, b.key, b.again, b.lid, b.lid_q          the rest of it
 *   k_band_run(&b, lr, n);                                 n stereo frames, any n: the same sound
 * and what a bigger toy wants of it (sketches/tenement). Left alone, each is as if it were not there, to the bit:
 *   b.lane[l].env          a second envelope over a sound, struck with it: attack, hold, fade, and what is left (floor 1: none)
 *   b.lane[l].send         how much of it goes to the echo and the room, times what a lane sends anyway
 *   b.lane[l].to_echo, .to_room   times that, for the one and for the other. 1: as it sends
 *   b.lane[l].poke         a hit by hand, on the next tick: how hard; poke_note: semitones over the key
 *   b.lane[l].hold_gain    1: gain is yours to set (the cut's own db is not read), so that one cut can become another
 *   b.tile                 a k_tile of yours: HISS is heard in it, as SMEAR's hats are
 *   b.lane[l].late         its hits come this much of a 16th behind (under 1); twice: each knocks again so many ms after, softer
 *   b.lane[l].stuck        it says the same few 16ths over and over, from its last hit on, and is where it would have been when stuck is 0 again
 *   b.lane[l].shut         a low-pass over it, Hz: how far off it is. 0: none
 *   b.lane[l].when.rule    or 0: which of its hits are played otherwise, and how (k_when.h): thrown at the echo, only in the room, left to the echo
 *   b.loop_n, b.loop_at    the patterns go round these 16ths alone, and are where they would have been when loop_n is 0 again.
 *                          Under a bar that is a stutter, and every hit is as written; from a bar on the hits have their habits (when) as ever
 *   b.swing                every other 16th this much of one late (0.1 leans, 0.33 is a triplet)
 * Hits land on a tick of K_TICK samples, so up to 0.7 ms late, the same for every lane. */
#ifndef K_PLAY_H
#define K_PLAY_H
#include "k_cuts.h"
#include "k_phrase.h"
#include "k_room.h"
#include "k_tile.h"
#include "k_when.h"

#define K_BAND_FLOATS (KR_SPACE_FLOATS + KR_LOW_FLOATS)

typedef struct { float attack, hold, fade, floor, now, left; uint8_t up, dip; } k_shape;   /* ms; floor 0..1; now: where it is; left: ms of the hold to go */

typedef struct {
    k_state s;
    float v[K_PROPS];                    /* its props: k_band_put fills in the cut's */
    float was[K_PROPS];                  /* the props of the one that is fading out */
    float level;                         /* the hand's: 1 as measured, 0 gone */
    float lit;                           /* how loud it is now, 0..1, for the screen */
    float gain, amp, now;                /* the cut's own level; the fade; the level, smoothed */
    k_how how;
    int cut, next, phrase, next_phrase;
    uint32_t hits;
    k_shape env;
    float send, poke, poke_note;
    float to_echo, to_room;              /* times send: a share of its own of the one and of the other */
    float walls;                         /* a hiss has its walls (tile) for a room: times those */
    uint8_t hold_gain;
    const k_voice *as;                   /* or 0: a toy's own voice in the place of the cut's, with the same props; its state is at `at` */
    void *at;
    float late, twice, shut;
    uint32_t stuck, from;                /* from: the 16th of its last hit, where it sticks */
    uint32_t says_for, every, since;     /* somebody who speaks: its phrase once, so many 16ths of it, every so many from `since`. every 0: it goes round and round */
    k_hit wait[2];                       /* hits on their way: the late one, the second knock */
    float togo[2];                       /* samples until each, 0: there is none */
    float far_l, far_r, far_h, far_k, far_was;
    k_when when;
    float peak;                          /* how loud its hits have been lately, while it has a rule */
    uint32_t last;                       /* the 16th of its last hit that was heard (kept while the band has an about()) */
    float say[4], to[4];                 /* this hit's own: heard, to the echo, to the room, open; and where each is on its way to */
    uint8_t says;                        /* they are not all 1 */
#ifdef K_STEPS
    float bend, bend_k, bend_hz;         /* a slide by hand: how many times the note it goes to it is now; how much of the way a tick; the note it was struck at last */
    float ear;                           /* for whoever listens only: times the level where it is heard, and nothing that goes by the level knows of it */
    float tops;                          /* how loud its hits have been lately, without that */
#endif
} k_lane;

typedef struct k_band k_band;
struct k_band {
    k_lane lane[KL_N];
    k_space space;
    k_lowroom low;
    float bpm, room, key;                /* key: semitones over the F everything is tuned to */
    float lid, lid_q;                    /* a low-pass over all but the floor, Hz and Q. lid 0: there is none */
    float again;                         /* how much of the echo comes round again; 0.5 */
    float say, tell;                     /* how much goes into the echo and into the room, times what the lanes send; say 0: as they send it */
    p_svf_k lid_k;
    p_svf lid_l, lid_r;
    float due, duck, bpm_was, again_was;
    float swing;
    k_tile *tile;
    uint32_t loop_at, loop_n;
#ifdef K_AHEAD
    uint32_t ahead;                      /* the patterns are read that many 16ths later (or, as it goes round, earlier) than the count is */
#endif
    uint32_t step, at;                   /* 16ths begun; where we are in the tick */
    float floor[K_TICK], under[K_TICK], wet[K_TICK], out[2 * K_TICK];
    uint8_t ghost;                       /* the low room hears the floor even when its fader is down: a rumble outlives a muted kick. 2: what is hung on the walls feels it too */
    float tl[K_TICK], tr[K_TICK], ml[K_TICK], mr[K_TICK], ein[K_TICK], rin[K_TICK], hin[K_TICK];   /* one tick's work: here, not on the interrupt's stack */
    uint32_t owed;                       /* the 16th an echo plays, + 1; 0: none. The echo is a little louder then, and its early tap out of the way before */
    float owed_lift;
    void (*about)(k_band *b, int lane, k_hit *h, int gap, int since);   /* or 0: a toy's last word on a hit. gap: 16ths until its next one as written; since: since its last one that was heard. Both 1..16 */
    void (*more)(k_band *b, const k_env *e);   /* or 0: what a toy hangs under the floor. It adds to ml and mr, and has the floor drowned in e->wet */
    void *of;                            /* whose it is, for more() */
    const float (*bar)[16];              /* or 0: k_env's */
    uint8_t fades;                       /* a hit that THIN takes goes quieter first */
};

/* by name, so that a toy reads like a list and survives a new line in the tables. -1: no such thing */
static inline int k_same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static inline int k_cut_at(const char *name) { int i; for (i = 0; i < K_CUTS; i++) if (k_same(K_CUT[i].name, name)) return i; return -1; }
static inline int k_phrase_at(const char *name) { int i; for (i = 0; i < K_PHRASES; i++) if (k_same(K_PHRASE[i].name, name)) return i; return -1; }

static inline void k_band_put(k_band *b, int lane, int cut, int phrase)
{
    k_lane *l = &b->lane[lane];
    int i, was = l->next == l->cut;      /* (put twice within the fade: the first one's props were never heard) */
    l->next = cut;
    l->next_phrase = phrase < 0 ? 0 : phrase;
    if (cut == l->cut) {                 /* the same cut: only its pattern changes, on the next 16th */
        l->phrase = l->next_phrase;
        return;
    }
    for (i = 0; i < K_PROPS; i++) {
        if (was) l->was[i] = l->v[i];
        if (cut >= 0) l->v[i] = (float)K_CUT[cut].v[i];
    }
}

static inline void k_band_init(k_band *b, float *mem)
{
    int l;
    k_space_init(&b->space, mem);
    k_lowroom_init(&b->low, mem + KR_SPACE_FLOATS);
    b->bpm = 122.0f; b->room = 0.35f; b->key = 0.0f; b->again = 0.5f;
    b->at = K_TICK;
    for (l = 0; l < KL_N; l++) { b->lane[l].cut = b->lane[l].next = -1; b->lane[l].level = b->lane[l].now = b->lane[l].send = b->lane[l].to_echo = b->lane[l].to_room = b->lane[l].walls = b->lane[l].env.floor = b->lane[l].env.now = 1.0f; }
#ifdef K_STEPS
    for (l = 0; l < KL_N; l++) b->lane[l].ear = 1.0f;
#endif
#ifdef K_STEPS
    for (l = 0; l < KL_N; l++) b->lane[l].bend = 1.0f;
#endif
}

static inline void k_lane_swap(k_lane *l, int floor)   /* the old one has faded out: the new one, from nothing */
{
    volatile uint8_t *m = (volatile uint8_t *)&l->s;   /* (volatile: no memset on the FM-1) */
    uint32_t i;
    for (i = 0; i < sizeof l->s; i++) m[i] = 0;
    l->cut = l->next;
    l->phrase = l->next_phrase;
    l->amp = 1.0f;
    if (l->cut < 0 || l->hold_gain) return;
    l->gain = k_gain(0.1f * (float)K_CUT[l->cut].db) * (floor ? 1.3f : 1.6f);
}

/* dip: with a high floor a hit finds the last one still up, and an attack has nowhere to rise from. So it goes down first, by so many hundredths, in one tick. 0: it rises from where it is */
static inline void k_shape_hit(k_shape *s) { s->up = 1; s->left = s->hold; if (s->attack < 1.0f) s->now = 1.0f; else if (s->dip) s->up = 2; }
static inline float k_shape_tick(k_shape *s)   /* a tick further: where it is at the end of it */
{
    const float ms = 1000.0f * (float)K_TICK / P_SR;
    if (s->up == 2) { s->up = 1; s->now *= 1.0f - 0.01f * (float)s->dip; }
    else if (s->floor >= 1.0f && !(s->dip && s->up)) s->now += 0.1f * (1.0f - s->now);
    else if (s->up && s->now < 1.0f) s->now = s->now + ms / (s->attack + ms) < 1.0f ? s->now + ms / (s->attack + ms) : 1.0f;
    else if (s->left > 0.0f) { s->left -= ms; s->up = 0; }
    else { s->up = 0; s->now += ms / (0.145f * s->fade + ms) * (s->floor - s->now); }
    return s->now;
}

/* four hands: each opens the sound a little more or less. Its note and how hard it is hit are the same */
static const float K_HAND[KW_HANDS] = { 1.0f, 1.3f, 0.8f, 1.12f };

/* what a lane plays at a 16th. 0: it has said it, and leaves room till the next time */
static inline int k_lane_read(const k_lane *l, int n, uint32_t read, k_read_t *o)
{
    uint32_t at = read;
    if (l->every) {
        at = (read - l->since) % l->every;
        if ((int32_t)(read - l->since) < 0 || at >= l->says_for) { o->c = '.'; o->at = 255; o->hold = 0; o->vowel = 0; return 0; }
        if (l->stuck) at = l->from + at % l->stuck;
    } else if (l->stuck)
        at = l->from + (read - l->from) % l->stuck;
    k_read_in(&K_PHRASE[l->phrase], n, &l->how, at, o);
    return 1;
}

/* the last of what it says this time: that one the echo gets */
static __attribute__((noinline)) int k_lane_last(const k_lane *l, int n, uint32_t read)
{
    k_read_t t;
    while (k_lane_read(l, n, ++read, &t))
        if (t.c != '.') return 0;
    return 1;
}

static __attribute__((noinline)) void k_lane_say(k_lane *l, const k_hit *h)   /* a hit with something of its own, or the one after it */
{
    int i;
    if (!l->says) for (i = 0; i < 4; i++) l->say[i] = 1.0f;
    l->to[0] = h->how & KW_GONE ? 0.0f : 1.0f;
    l->to[1] = k_when_x(h->echo);
    l->to[2] = k_when_x(h->room);
    l->to[3] = l->say[3] = h->how & KW_HAND ? K_HAND[((h->how & KW_HAND) - 1u) % KW_HANDS] : 1.0f;
#ifdef K_STEPS
    if (h->drawn) l->to[3] = l->say[3] *= p_exp2(h->force > 0.0f ? 0.7f * h->force : 0.95f * h->force);
#endif
    l->says = 1;
}

/* a tick of such a lane: what it plays, what it sends to the echo and what to the room, each by itself. Joined by straight lines, so nothing jumps;
 * what is sent is held under 1 however much of it there is: the echo and the room get a louder hit, not another setting.
 * hin: what a hat gives the tile, already as loud as it is, or 0 */
static __attribute__((noinline)) float k_lane_own(k_band *b, k_lane *l, float g, float send, float room, int n, float *hin)
{
    const float much = b->say > 0.0f ? b->say : 1.0f;   /* (all that goes into the echo is made so many times louder at the end: held under 1 as it will be) */
    float d[3], x, y, top = 0.0f;
    uint32_t i;
    int k;
    for (k = 0; k < 3; k++) d[k] = (l->to[k] - l->say[k]) * (1.0f / (float)K_TICK);
    for (i = 0; i < K_TICK; i++) {
        for (k = 0; k < 3; k++) l->say[k] += d[k];
        x = b->tl[i] * g; y = b->tr[i] * g;
        b->tl[i] = x * l->say[0]; b->tr[i] = y * l->say[0];
        b->ml[i] += b->tl[i]; b->mr[i] += b->tr[i];
        x = 0.5f * (x + y);
        y = k_abs(b->tl[i]) > k_abs(b->tr[i]) ? k_abs(b->tl[i]) : k_abs(b->tr[i]);
        top = y > top ? y : top;
        if (!n) b->floor[i] = x * l->say[0];
        b->ein[i] += p_soft(much * 0.4f * send * l->say[1] * x) / much; b->rin[i] += p_soft(0.35f * room * l->say[2] * x);
        if (hin) {                       /* (its walls are its room. As a rule none of it goes further: only what this hit has over the others) */
            b->ein[i] += p_soft(much * 0.4f * send * (l->say[1] - 1.0f) * hin[i]) / much; b->rin[i] += p_soft(0.35f * room * (l->say[2] - 1.0f) * hin[i]);
            hin[i] *= l->say[0];
        }
    }
    for (k = 0; k < 3; k++) l->say[k] = l->to[k];
    if (l->say[0] == 1.0f && l->say[1] == 1.0f && l->say[2] == 1.0f && l->say[3] == 1.0f) l->says = 0;
    return top;
}

/* what is written here is about to be hit: is it, and with what of its own. 0: it is not */
static __attribute__((noinline)) int k_lane_ask(k_band *b, k_lane *l, int n, uint32_t read, const k_read_t *o, float send, float len, k_hit *h)
{
    const k_phrase *p = &K_PHRASE[l->phrase];
    k_moment m;
    k_read_t t;
    k_say s;
    float lift = 1.0f;
    if (b->say > 0.0f) send *= b->say;
    int i;
    m.step = b->step; m.lap = o->lap; m.cut = l->cut; m.phrase = l->phrase;
    m.held = (b->loop_n && b->loop_n < 16u) || l->stuck; m.heard = l->level > 0.01f;
    m.len = len; m.room = b->room; m.x = 1.0f; m.back = 0.0f;
    m.next = 0;
    if (l->when.rule && l->when.rule->stands && !m.held && l->late <= 0.0f && send * l->peak > 0.001f && 1.5f * len < (float)(KR_ECHO - 2u) && b->swing * len < 0.012f * P_SR && b->swing * len > -0.012f * P_SR
        && !(b->tile && K_VOICE[K_CUT[l->cut].voice].run == kv_hiss_run)) {   /* (the echo is three 16ths. A swing puts the hit up to so much beside it) */
        for (i = 1; i < 4; i++) {
            k_read_in(p, n, &l->how, read + (uint32_t)i, &t);
            if ((t.c != '.') != (i == 3)) break;
        }
        m.next = i < 4 ? 0 : t.note == o->note && t.vowel == o->vowel ? 2 : 1;
        m.x = p_clamp(1.8f / (0.4f * send * l->peak), 1.0f, KW_MOST);   /* (as much as the way in takes before it folds: k_lane_own) */
        m.back = 0.9f * 0.5f * b->room * p_soft(p_soft(0.4f * send * m.x * l->peak)) / l->peak;   /* (0.9: its filters, measured on a drip) */
        lift = p_clamp(KW_AIM / (m.back + 0.001f), 1.0f, KW_RAISE);
        m.back *= lift;
    }
    s = k_when_ask(&l->when, &m);
#ifdef KW_LAB
    if (kw_lab) lift = 1.0f;
#endif
    if (l->when.owed > 0.0f) { b->owed = l->when.due + 1u; b->owed_lift = lift; }
    h->echo = s.echo; h->room = s.room; h->how = s.how;
    return !s.out;
}

static __attribute__((noinline)) void k_lane_strike(k_band *b, k_lane *l, const k_voice *v, const k_env *e, const k_hit *h, int n)
{
#ifdef K_STEPS
    if (h->glide && l->bend_hz > 0.0f) {
        l->bend = p_clamp(l->bend * l->bend_hz / h->hz, 0.0625f, 16.0f);
        l->bend_k = (float)K_TICK / (p_clamp(0.33f * h->len, 0.02f * P_SR, 0.25f * P_SR) + (float)K_TICK);   /* (a third of the step it lasts) */
    } else l->bend = 1.0f;
    l->bend_hz = h->hz;
    if (h->drawn) k_lane_say(l, h);
    else
#endif
    if (l->says || h->echo || h->room || h->how) k_lane_say(l, h);
    if (l->env.floor < 1.0f || l->env.dip) k_shape_hit(&l->env);
    else l->env.now = 1.0f;              /* switched off while it was down: it shapes nothing */
    if (l->says) {
        k_env own = *e;
        own.open = l->say[3];
        v->strike(l->as ? l->at : &l->s, l->v, &own, h);
    } else v->strike(l->as ? l->at : &l->s, l->v, e, h);
    if (!n && l->level > 0.0f) b->duck = 1.0f;
}

/* a hit, now, or as late as the lane is. (togo 0 is nothing on its way, so the soonest is a sample off) */
static __attribute__((noinline)) void k_lane_hit(k_band *b, k_lane *l, const k_voice *v, const k_env *e, const k_hit *h, int n, float len)
{
    if (l->late > 0.0f) { l->wait[0] = *h; l->togo[0] = l->late * len + 1.0f; }
    else k_lane_strike(b, l, v, e, h, n);
    if (l->twice > 0.0f) { l->wait[1] = *h; l->wait[1].vel *= 0.42f; l->wait[1].n += 7u; l->togo[1] = l->late * len + 0.001f * P_SR * l->twice + 1.0f; }
}

static __attribute__((noinline)) void k_lane_about(k_band *b, k_lane *l, int n, uint32_t read, k_hit *h)
{
    k_read_t t;
    uint32_t gap = 1u, since = b->step - l->last;
    for (; gap < 16u; gap++) {
        k_read_in(&K_PHRASE[l->phrase], n, &l->how, read + gap, &t);
        if (t.c != '.') break;
    }
    if (l->level > 0.01f) l->last = b->step;
    b->about(b, n, h, (int)gap, since < 1u || since > 16u ? 16 : (int)since);
}

static __attribute__((noinline)) void k_lane_far(k_lane *l, float *tl, float *tr)   /* off down the line */
{
    uint32_t i;
    if (l->far_was <= 0.0f) { l->far_l = tl[0]; l->far_r = tr[0]; l->far_h = 0.0f; }   /* (it was here until now) */
    if (l->shut != l->far_was) { l->far_was = l->shut; l->far_k = p_op_coef(l->shut); }
    for (i = 0; i < K_TICK; i++) {
        tl[i] = l->far_l += l->far_k * (tl[i] - l->far_l);
        tr[i] = l->far_r += l->far_k * (tr[i] - l->far_r);
    }
    l->far_l = p_tidy(l->far_l); l->far_r = p_tidy(l->far_r);
}

static __attribute__((noinline)) void k_lane_far_one(k_lane *l, float *x)   /* the same for what goes through the tile */
{
    uint32_t i;
    for (i = 0; i < K_TICK; i++) x[i] = l->far_h += l->far_k * (x[i] - l->far_h);
    l->far_h = p_tidy(l->far_h);
}

static inline uint32_t k_band_read(const k_band *b)   /* the 16th of the patterns that the next one is */
{
    const uint32_t read = b->loop_n ? b->loop_at + (b->step - b->loop_at) % b->loop_n : b->step;
#ifdef K_AHEAD
    return read + b->ahead;
#else
    return read;
#endif
}
static inline void k_band_tick(k_band *b)
{
    static const float SEE[KL_N] = { 1.3f, 1.6f, 6.0f, 4.0f, 4.0f, 4.0f };
    const uint32_t read = k_band_read(b);
    float *const tl = b->tl, *const tr = b->tr, *const ml = b->ml, *const mr = b->mr, *const ein = b->ein, *const rin = b->rin;
    float len = P_SR * 15.0f / b->bpm, top, x;
    uint32_t i;
    int n, hit = 0, hiss;
    k_env e;
    if (b->bpm != b->bpm_was || b->again != b->again_was) {
        b->bpm_was = b->bpm;
        b->again_was = b->again;
        k_space_set(&b->space, 3.0f * len, b->again, 1700.0f, 2600.0f, 1700.0f);
    }
    if (b->due < 1.0f) { hit = 1; b->due += b->step & 1u ? len * (1.0f - b->swing) : len * (1.0f + b->swing); }
    b->due -= (float)K_TICK;
    for (i = 0; i < K_TICK; i++) b->floor[i] = ml[i] = mr[i] = ein[i] = rin[i] = b->hin[i] = b->under[i] = 0.0f;
    e.floor = b->floor; e.wet = b->wet; e.open = 1.0f; e.bright = p_sin(b->step << 23); e.bar = b->bar;
#ifdef K_STEPS
    e.bend = 1.0f;
#endif
    for (n = 0; n < KL_N; n++) {
        k_lane *l = &b->lane[n];
#ifdef K_STEPS
        l->now += 0.03f * (l->level * l->ear - l->now);
#else
        l->now += 0.03f * (l->level - l->now);
#endif
        if (l->next != l->cut) {
            l->amp -= 0.2f;
            if (l->amp <= 0.0f || l->cut < 0) k_lane_swap(l, n == KL_FLOOR);
        }
        top = 0.0f;
        if (l->cut >= 0) {
            const k_voice *v = l->as ? l->as : &K_VOICE[K_CUT[l->cut].voice];
            for (i = 0; i < K_TICK; i++) tl[i] = tr[i] = 0.0f;
            if (hit && l->next == l->cut) {
                k_read_t o;
                k_lane_read(l, n, read, &o);
                if (o.c != '.') {
                    if (!l->stuck) l->from = l->every ? (read - l->since) % l->every : read;
                    k_hit h = { o.c == 'X' ? 1.15f : o.c == 'o' ? 0.5f : 1.0f, 43.6535f * k_semis(n ? (float)o.note + b->key : 0.0f),
                                (float)o.hold * len + 300.0f, (uint8_t)(read & 15u), o.c == '~', o.c == 'X', l->hits++, 43.6535f * k_semis(b->key), o.vowel, 0, 0, 0 K_UNDRAWN };
#ifdef K_STEPS
                    if (o.hit) {         /* as hard as it is drawn */
                        h.vel = k_hard(o.hit);
                        h.accent = o.hit >= 90;
                        h.drawn = 1;
                        h.force = h.vel < 1.0f ? h.vel - 1.0f : 4.0f * (h.vel - 1.0f);
                    }
                    if (o.pitch) { h.hz *= k_semis((float)o.pitch); h.root *= k_semis((float)o.pitch); }   /* (what speaks, too) */
                    if (o.slide) h.slide = h.glide = 1;
#endif
                    if (b->fades || k_is_name(&K_PHRASE[l->phrase])) h.vel *= o.part;
                    if (l->every && !k_lane_last(l, n, read)) h.echo = KW_X(0.125f);
                    if (!l->when.rule || k_lane_ask(b, l, n, read, &o, (n > KL_LOW ? 1.0f : n ? 0.15f : 0.1f) * l->send * l->to_echo, len, &h)) {
                        if (b->about) k_lane_about(b, l, n, read, &h);
                        k_lane_hit(b, l, v, &e, &h, n, len);
                    }
                }
            }
            if (l->poke > 0.0f && l->next == l->cut) {
                k_hit h = { l->poke, 43.6535f * k_semis(n ? l->poke_note + b->key : 0.0f), 2.0f * len + 300.0f, (uint8_t)(read & 15u), 0, 0, l->hits++, 0.0f, 0, 0, 0, 0 K_UNDRAWN };
                k_lane_strike(b, l, v, &e, &h, n);
            }
            l->poke = 0.0f;
            for (i = 0; i < 2u; i++)
                if (l->togo[i] > 0.0f && (l->togo[i] -= (float)K_TICK) <= 0.0f) {
                    l->togo[i] = 0.0f;
                    if (l->next == l->cut) k_lane_strike(b, l, v, &e, &l->wait[i], n);
                }
            if (l->says) e.open = l->say[3];
#ifdef K_STEPS
            e.bend = l->bend;
            if (l->bend != 1.0f) { l->bend += (1.0f - l->bend) * l->bend_k; if (k_abs(l->bend - 1.0f) < 1e-4f) l->bend = 1.0f; }
#endif
            hiss = v->run == kv_hiss_run && b->tile;
            if (hiss ? kv_hiss_in(&l->s, tl, tr, b->hin, K_TICK) : v->run(l->as ? l->at : &l->s, l->next == l->cut ? l->v : l->was, &e, tl, tr, K_TICK)) {
                float g = l->gain * l->amp * l->now * (n ? 1.0f - 0.3f * b->duck : 1.0f), send = (n > KL_LOW ? 1.0f : n ? 0.15f : 0.1f) * l->send, w = l->env.now, dw, room = send * l->to_room;
                send *= l->to_echo;
                /* (before the kick's own envelope, as before its fader: a PLUCK on the kick is the kick's, and shut the rumble behind it with it, 25 dB) */
                if (!n && b->ghost) for (i = 0; i < K_TICK; i++) b->under[i] = 0.5f * (tl[i] + tr[i]) * l->gain * l->amp;
                if (l->env.floor < 1.0f || w < 0.999f || l->env.up == 2) {   /* (joined by straight lines: a tick is 0.7 ms) */
                    dw = (k_shape_tick(&l->env) - w) * (1.0f / (float)K_TICK);
                    for (i = 0; i < K_TICK; i++) { w += dw; tl[i] *= w; tr[i] *= w; if (hiss) b->hin[i] *= w; }   /* (hin: only by the lane that put it there) */
                }
                if (l->shut > 0.0f) {
                    k_lane_far(l, tl, tr);
                    if (hiss) k_lane_far_one(l, b->hin);
                } else l->far_was = 0.0f;
                if (hiss) for (i = 0; i < K_TICK; i++) { b->hin[i] *= g; if (b->fades) ein[i] += 0.2f * send * b->hin[i]; }
                if (l->says) top = k_lane_own(b, l, g, send, room, n, hiss ? b->hin : 0);
                else for (i = 0; i < K_TICK; i++) {
                    tl[i] *= g; tr[i] *= g;
                    x = k_abs(tl[i]) > k_abs(tr[i]) ? k_abs(tl[i]) : k_abs(tr[i]);
                    top = x > top ? x : top;
                    ml[i] += tl[i]; mr[i] += tr[i];
                    x = 0.5f * (tl[i] + tr[i]);
                    if (!n) b->floor[i] = x;
                    ein[i] += 0.4f * send * x; rin[i] += 0.35f * room * x;
                }
                if (hiss && l->walls != 1.0f) for (i = 0; i < K_TICK; i++) b->hin[i] *= l->walls;
            } else if (l->env.floor < 1.0f || (l->env.dip && l->env.up))
                k_shape_tick(&l->env);   /* the sound is over, its envelope is not: or the next hit would find it still up */
        }
        e.open = 1.0f;
        top *= SEE[n];
        if (l->when.rule) { x = top / SEE[n]; l->peak = x > l->peak ? x : l->peak * 0.9998f; }   /* (half of it in 2.5 s) */
#ifdef K_STEPS
        x = top / (SEE[n] * l->ear);
        l->tops = x > l->tops ? l->tops + 0.05f * (x - l->tops) : l->tops * 0.99998f;   /* (half of it in 25 s: a pause isn't quieter) */
#endif
        l->lit = top > l->lit ? (top > 1.0f ? 1.0f : top) : l->lit * 0.985f;
        if (!n && b->ghost == 2) e.floor = b->under;
        if (!n) k_lowroom_run(&b->low, b->ghost ? b->under : b->floor, b->wet);
        if (!n && b->more) b->more(b, &e);
#ifdef K_TAP
        K_TAP(b, n);                     /* a check that listens to each lane by itself (sketches/tenement/tests/odd.c) */
#endif
    }
    if (b->tile) {                       /* (as wide as its walls are; it takes the kick's push as the hits do) */
        k_tile_run(b->tile, b->hin, b->hin, tl, tr, K_TICK);
        for (i = 0; i < K_TICK; i++) { ml[i] += b->space.part * tl[i]; mr[i] += b->space.part * tr[i]; }
    }
    b->duck *= 0.9949f;
    b->step += (uint32_t)hit;
    b->space.lift_to = b->owed && b->step == b->owed ? b->owed_lift : 1.0f;   /* (step is already the next one's) */
    b->space.early_to = b->owed && b->step + 1u == b->owed ? 0.25f : 1.0f;
    if (b->say > 0.0f) for (i = 0; i < K_TICK; i++) { ein[i] *= b->say; rin[i] *= b->tell; }
    k_space_run(&b->space, ein, rin, ml, mr, 0.5f * b->room, 0.9f * b->room, K_TICK);
#ifdef K_TAP
    K_TAP(b, KL_N);                      /* all of them, with the echo and the room */
#endif
    if (b->lid > 0.0f) {                 /* (the floor is in the middle, the same in both) */
        p_svf_set(&b->lid_k, b->lid, b->lid_q);
        for (i = 0; i < K_TICK; i++) {
            ml[i] = b->floor[i] + p_svf_run(&b->lid_l, &b->lid_k, ml[i] - b->floor[i]).lp;
            mr[i] = b->floor[i] + p_svf_run(&b->lid_r, &b->lid_k, mr[i] - b->floor[i]).lp;
        }
    }
    for (i = 0; i < K_TICK; i++) { b->out[2 * i] = p_soft(1.1f * ml[i]); b->out[2 * i + 1] = p_soft(1.1f * mr[i]); }
}

static inline void k_band_run(k_band *b, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (b->at >= K_TICK) { k_band_tick(b); b->at = 0; }
        lr[2 * i] = b->out[2 * b->at];
        lr[2 * i + 1] = b->out[2 * b->at + 1];
        b->at++;
    }
}
static inline int k_band_step(const k_band *b) { return (int)((b->step - 1u) & 15u); }
#endif
