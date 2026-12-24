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
 * Hits land on a tick of K_TICK samples, so up to 0.7 ms late, the same for every lane. */
#ifndef K_PLAY_H
#define K_PLAY_H
#include "k_cuts.h"
#include "k_phrase.h"
#include "k_room.h"

#define K_BAND_FLOATS (KR_SPACE_FLOATS + KR_LOW_FLOATS)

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
} k_lane;

typedef struct {
    k_lane lane[KL_N];
    k_space space;
    k_lowroom low;
    float bpm, room, key;                /* key: semitones over the F everything is tuned to */
    float lid, lid_q;                    /* a low-pass over all but the floor, Hz and Q. lid 0: there is none */
    float again;                         /* how much of the echo comes round again; 0.5 */
    p_svf_k lid_k;
    p_svf lid_l, lid_r;
    float due, duck, bpm_was, again_was;
    uint32_t step, at;                   /* 16ths begun; where we are in the tick */
    float floor[K_TICK], wet[K_TICK], out[2 * K_TICK];
    float tl[K_TICK], tr[K_TICK], ml[K_TICK], mr[K_TICK], ein[K_TICK], rin[K_TICK];   /* one tick's work: here, not on the interrupt's stack */
} k_band;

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
    for (l = 0; l < KL_N; l++) { b->lane[l].cut = b->lane[l].next = -1; b->lane[l].level = b->lane[l].now = 1.0f; }
}

static inline void k_lane_swap(k_lane *l, int floor)   /* the old one has faded out: the new one, from nothing */
{
    volatile uint8_t *m = (volatile uint8_t *)&l->s;   /* (volatile: no memset on the FM-1) */
    uint32_t i;
    for (i = 0; i < sizeof l->s; i++) m[i] = 0;
    l->cut = l->next;
    l->phrase = l->next_phrase;
    l->amp = 1.0f;
    if (l->cut < 0) return;
    l->gain = k_gain(0.1f * (float)K_CUT[l->cut].db) * (floor ? 1.3f : 1.6f);
}

static inline void k_band_tick(k_band *b)
{
    static const float SEE[KL_N] = { 1.3f, 1.6f, 6.0f, 4.0f, 4.0f, 4.0f };
    float *const tl = b->tl, *const tr = b->tr, *const ml = b->ml, *const mr = b->mr, *const ein = b->ein, *const rin = b->rin;
    float len = P_SR * 15.0f / b->bpm, top, x;
    uint32_t i;
    int n, hit = 0;
    k_env e;
    if (b->bpm != b->bpm_was || b->again != b->again_was) {
        b->bpm_was = b->bpm;
        b->again_was = b->again;
        k_space_set(&b->space, 3.0f * len, b->again, 1700.0f, 2600.0f, 1700.0f);
    }
    if (b->due < 1.0f) { hit = 1; b->due += len; }
    b->due -= (float)K_TICK;
    for (i = 0; i < K_TICK; i++) b->floor[i] = ml[i] = mr[i] = ein[i] = rin[i] = 0.0f;
    e.floor = b->floor; e.wet = b->wet; e.open = 1.0f; e.bright = p_sin(b->step << 23);
    for (n = 0; n < KL_N; n++) {
        k_lane *l = &b->lane[n];
        l->now += 0.03f * (l->level - l->now);
        if (l->next != l->cut) {
            l->amp -= 0.2f;
            if (l->amp <= 0.0f || l->cut < 0) k_lane_swap(l, n == KL_FLOOR);
        }
        top = 0.0f;
        if (l->cut >= 0) {
            const k_voice *v = &K_VOICE[K_CUT[l->cut].voice];
            for (i = 0; i < K_TICK; i++) tl[i] = tr[i] = 0.0f;
            if (hit && l->next == l->cut) {
                k_read_t o;
                k_read(&K_PHRASE[l->phrase], &l->how, b->step, &o);
                if (o.c != '.') {
                    k_hit h = { o.c == 'X' ? 1.15f : o.c == 'o' ? 0.5f : 1.0f, 43.6535f * k_semis(n ? (float)o.note + b->key : 0.0f),
                                (float)o.hold * len + 300.0f, (uint8_t)(b->step & 15u), o.c == '~', o.c == 'X', l->hits++ };
                    v->strike(&l->s, l->v, &e, &h);
                    if (!n && l->level > 0.0f) b->duck = 1.0f;
                }
            }
            if (v->run(&l->s, l->next == l->cut ? l->v : l->was, &e, tl, tr, K_TICK)) {
                float g = l->gain * l->amp * l->now * (n ? 1.0f - 0.3f * b->duck : 1.0f), send = n > KL_LOW ? 1.0f : n ? 0.15f : 0.1f;
                for (i = 0; i < K_TICK; i++) {
                    tl[i] *= g; tr[i] *= g;
                    x = k_abs(tl[i]) > k_abs(tr[i]) ? k_abs(tl[i]) : k_abs(tr[i]);
                    top = x > top ? x : top;
                    ml[i] += tl[i]; mr[i] += tr[i];
                    x = 0.5f * (tl[i] + tr[i]);
                    if (!n) b->floor[i] = x;
                    ein[i] += 0.4f * send * x; rin[i] += 0.35f * send * x;
                }
            }
        }
        top *= SEE[n];
        l->lit = top > l->lit ? (top > 1.0f ? 1.0f : top) : l->lit * 0.985f;
        if (!n) k_lowroom_run(&b->low, b->floor, b->wet);
    }
    b->duck *= 0.9949f;
    b->step += (uint32_t)hit;
    k_space_run(&b->space, ein, rin, ml, mr, 0.5f * b->room, 0.9f * b->room, K_TICK);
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
