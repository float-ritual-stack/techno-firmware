/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_smear.h - HISS, the kit's voice made of k_hiss.h: SMEAR's hats, each hit a little different from the others.
 * Every 16th of the bar has a touch of its own (how loud, where, how high, how long, how far away) that comes back bar after bar; two of
 * the sixteen get another each bar, and all of them lean one way and back in sixteen bars. So a line of 16ths stays the same line and
 * is never the same bar for long. Nothing here moves a hit in time.
 * A hit far away is less of the hit and more of the room. Whoever has a room asks for that with kv_hiss_in(): `room` gets what this
 * voice wants to be heard in it. Without one, kv_hiss_run() is the hit alone. */
#ifndef K_SMEAR_H
#define K_SMEAR_H
#include "k_voice.h"
#include "k_hiss.h"

enum { KY_TONE, KY_LENGTH, KY_SOFT, KY_FALL, KY_NARROW, KY_METAL, KY_GRAINS, KY_VARY };
#define KH_DRY 0.35f                     /* with a room: so much of the hit itself, and so much more of it into the room */
#define KH_ROOM 8.0f
#define KH_APART 16000u                  /* samples: more than a 16th at any tempo here, less than a bar */
typedef struct {
    kh_hiss h[2];
    float l[2], r[2], room[2];
    uint32_t i, bar, since;              /* since: samples since the last hit */
    uint8_t touch[16], last;             /* how many times each 16th has got another touch */
} kv_hiss;

/* how a 16th leans in one thing now, about -1..1 */
static inline float kh_lean(const kv_hiss *s, const k_env *e, uint32_t col, uint32_t what)
{
    static const float RATE[5] = { 1.0f, 0.618f, 0.786f, 1.272f, 0.486f };
    float turn = (float)(s->bar & 1023u) * (1.0f / 16.0f) * RATE[what] + (float)what * 0.1667f;
    if (e->bar)                          /* a bar that is kept: the same sixteen each time round */
        return e->bar[what][col];
    return 0.75f * (2.0f * k_hash(col, what, s->touch[col] + 51u) - 1.0f) + 0.55f * p_sin((uint32_t)((turn - (float)(int)turn) * 4294967040.0f));
}

static void kv_hiss_strike(void *st, const float *v, const k_env *e, const k_hit *h)
{
    kv_hiss *s = (kv_hiss *)st;
    uint32_t i = ++s->i & 1u, col = h->col & 15u, j;
    float by = 0.01f * v[KY_VARY], db, far;
    kh_vals k;
    static const float NONE[2] = { 0.0f, 0.0f };
    const float *said = NONE;
    /* another bar: it is further left, or in the same place a good while later (two in one 16th are no bar) */
    if (s->i > 1u && (col < s->last || (col == s->last && s->since > KH_APART))) {
        s->bar++;
        for (j = 0; j < 2u; j++)
            s->touch[(uint32_t)(15.99f * k_hash(s->bar, j, 77u))]++;
    }
    s->last = (uint8_t)col;
    s->since = 0;
    if (!s->h[i].nz)
        s->h[i].nz = 5u + 72u * i;
    db = p_clamp(5.0f * by * kh_lean(s, e, col, 0), -14.0f, 5.0f);
    far = p_clamp(12.0f * (h->vel - 1.0f) + db, -20.0f, 5.0f);   /* a soft one is duller, shorter and further away, as a hand's is */
    if (h->vowel) {                      /* a name: its vowels are how open the hat is. An I ticks, a U is a door */
        static const float SAID[5][2] = { { 0.8f, -0.6f }, { 0.0f, 0.0f }, { 1.4f, -1.2f }, { -0.7f, 0.6f }, { -1.1f, 1.0f } };
        said = SAID[(h->vowel - 1) % 5];
    }
    k.tone = k_open(e, v[KY_TONE] * k_semis(12.0f * said[0] + 4.0f * by * kh_lean(s, e, col, 2) + 0.45f * far));
    k.length = p_clamp(v[KY_LENGTH] * p_exp2(said[1] + 0.6f * by * kh_lean(s, e, col, 3) + 0.045f * far), 5.0f, 700.0f);
    k.soft = v[KY_SOFT];
    k.fall = 0.01f * v[KY_FALL];
    k.narrow = 0.01f * v[KY_NARROW];
    k.metal = 0.01f * v[KY_METAL];
    k.grit = 0.01f * k_abs(v[KY_GRAINS]);   /* a drop has its grains too: lf1m's own has */
    k.ping = v[KY_GRAINS] < 0.0f ? k.grit : 0.0f;
    /* turning a dial is not turning it up: a narrow band rings far louder, a drop and hits that differ a lot are louder too (measured) */
    kh_strike(&s->h[i], &k, h->vel * k_gain(db - 5.0f * by) * (1.0f - 0.5f * k.ping) / (0.55f + 1.5f * k.narrow + 11.0f * k.narrow * k.narrow * k.narrow));
    p_pan(p_clamp(0.65f * by * kh_lean(s, e, col, 1), -1.0f, 1.0f), &s->l[i], &s->r[i]);
    far = p_clamp(0.75f * by * kh_lean(s, e, col, 4) - 0.08f * far, -2.0f, 2.0f);
    s->room[i] = p_exp2(0.6f * far);
    far = p_exp2(-far);
    s->l[i] *= far;
    s->r[i] *= far;
}

/* how much of these values there is to hear, next to others of this voice: what a hit has in it (its noise, and the sine that a drop is), as long as
 * it lasts. Measured through a tiled room against the presets, dial by dial: right to some 2 dB. The levels the presets have already say the
 * rest, so this is only for one made of another by hand: the strike above takes a drop's sine to be louder when it is narrow, and it is not */
static inline float kv_hiss_much(const float *v)
{
    float n = 0.01f * v[KY_NARROW], p = v[KY_GRAINS] < 0.0f ? -0.01f * v[KY_GRAINS] : 0.0f, q = 0.55f + 1.5f * n + 11.0f * n * n * n;
    float hiss = 1.0f - 0.85f * p, drop = 0.8f * p / q, all = 1.0f - 0.5f * p, few = p_exp2(-0.022f * k_abs(v[KY_GRAINS]));
    return p_clamp(v[KY_LENGTH], 5.0f, 700.0f) * (hiss * hiss * few + 20.0f * drop * drop) * all * all * k_gain(-0.1f * v[KY_VARY]);
}
static inline int kv_hiss_in(void *st, float *l, float *r, float *room, uint32_t n)
{
    kv_hiss *s = (kv_hiss *)st;
    float one[K_TICK], dry = room ? KH_DRY : 1.0f;
    uint32_t i, j;
    int heard = 0;
    s->since = s->since < 0x40000000u ? s->since + n : s->since;
    for (j = 0; j < 2u; j++) {
        for (i = 0; i < n; i++)
            *(volatile float *)&one[i] = 0.0f;   /* (a plain loop becomes memset, and the FM-1 has none) */
        if (!kh_run(&s->h[j], one, n))
            continue;
        heard = 1;
        for (i = 0; i < n; i++) {
            l[i] += dry * s->l[j] * one[i];
            r[i] += dry * s->r[j] * one[i];
            if (room)
                room[i] += KH_ROOM * s->room[j] * one[i];
        }
    }
    return heard;
}
static int kv_hiss_run(void *st, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    (void)v;
    (void)e;
    return kv_hiss_in(st, l, r, 0, n);
}
#endif
