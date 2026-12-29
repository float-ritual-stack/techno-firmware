/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_throat.h - a throat: something that opens and shuts, through two vowels' worth of filters, and then a small loudspeaker on a
 * pillar. From DEPARTURES (web/departures), where the station announces its trains and nobody makes out a word. Each hit says one
 * vowel (k_hit.vowel, from a name: k_phrase.h); struck while it still sounds it glides there, so a long one hums the whole name.
 * APART is what makes it a hum: at 0 one throat whose note falls as speech does, further up three of them that hold it. */
#ifndef K_THROAT_H
#define K_THROAT_H
#include "k_voice.h"

enum { KQ_TUNE, KQ_LENGTH, KQ_SPEAKER, KQ_DRIVE, KQ_SIZE, KQ_GLIDE, KQ_BREATH, KQ_APART };
typedef struct {
    uint32_t p[3], nz;
    float hz, to, e, d, at, t, amp, f[2], ft[2], left, last, size;
    p_svf a, b, c, o;
    p_svf_k ka, kb, kc, ko;
    uint8_t on;
} kv_throat;

/* A E I O U: where the mouth is, the first two of what makes a vowel */
static const uint16_t KQ_VOWEL[5][2] = { { 700, 1150 }, { 470, 1750 }, { 300, 2150 }, { 450, 830 }, { 330, 700 } };

static void kv_throat_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    kv_throat *q = (kv_throat *)s;
    int w = h->vowel ? (h->vowel - 1) % 5 : (int)(k_hash(h->n, 29u, 7u) * 4.99f);
    (void)e;
    q->ft[0] = (float)KQ_VOWEL[w][0] * 0.01f * v[KQ_SIZE];
    q->ft[1] = (float)KQ_VOWEL[w][1] * 0.01f * v[KQ_SIZE];
    q->size = v[KQ_SIZE];                /* (a head does not grow in the middle of a word) */
    q->to = (h->vowel && v[KQ_APART] <= 0.0f ? h->root : h->hz) * k_semis(v[KQ_TUNE] + (w == 2 ? 2.0f * (1.0f - 0.01f * v[KQ_APART]) : 0.0f));   /* (an I is said a little higher) */
    if (!q->on || q->e < 0.02f) {        /* from silence: the mouth opens to it, and the note comes down to it (GLIDE: how slowly) */
        q->f[0] = 0.5f * q->ft[0]; q->f[1] = 0.55f * q->ft[1];
        q->hz = 1.2f * q->to;
        q->at = 0.0f;
    }
    q->e = 1.0f;
    q->t = 0.0f;
    q->amp = h->vel;
    q->left = v[KQ_APART] > 0.0f ? h->len : 0.0f;   /* a hum holds for as long as its note does */
    q->on = 1;
}

static int kv_throat_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    kv_throat *q = (kv_throat *)s;
    float apart = 0.01f * v[KQ_APART], air = v[KQ_BREATH] * (0.01f + 0.00007f * v[KQ_BREATH]), g, up, x, y, z, drive = 0.8f * p_exp2(0.047f * v[KQ_DRIVE]), bend, tick = (float)n / P_SR;
    float three = p_clamp(2.0f * apart, 0.0f, 1.0f), lev;
    uint32_t i, j, inc[3], many = apart > 0.0f ? 3u : 1u;
    if (!q->on)
        return 0;
    g = 1.0f - p_exp2(-1.4427f * tick * 1000.0f / (0.4f * v[KQ_GLIDE] + 1.0f));
    q->f[0] += g * (q->ft[0] - q->f[0]);
    q->f[1] += g * (q->ft[1] - q->f[1]);
    q->hz += g * (q->to - q->hz);
    q->t += tick;
    bend = 1.0f + (1.0f - three) * (0.06f - 0.22f * (q->t < 0.8f ? q->t : 0.8f)) + 0.012f * p_sin((uint32_t)(q->t * 5.3f * 65536.0f) << 16);
    inc[0] = p_hz(q->hz * bend);
    inc[1] = p_hz(q->hz * bend * (1.0f + 0.002f * apart));   /* (a breath apart. At six times this their overtones beat four to fourteen times a second, a flutter somewhere near the 16ths) */
    inc[2] = p_hz(q->hz * bend * 1.4983f);
    p_svf_set(&q->ka, p_clamp(q->f[0], 80.0f, 6000.0f), 6.0f);
    p_svf_set(&q->kb, p_clamp(q->f[1], 80.0f, 8000.0f), 9.0f);
    p_svf_set(&q->kc, p_clamp(27.0f * q->size, 300.0f, 9000.0f), 8.0f);
    p_svf_set(&q->ko, k_open(e, v[KQ_SPEAKER]), 0.6f);
    up = 1.0f - p_fall(0.012f);
    if (q->left > 0.0f) { q->left -= (float)n; q->d = 1.0f; }
    else q->d = k_fall60(v[KQ_LENGTH]);
    lev = 1.0f / (1.0f + 0.22f * (drive - 1.0f));
    for (i = 0; i < n; i++) {
        x = 0.0f;
        for (j = 0; j < many; j++) {     /* a throat's pulse: it snaps shut and leaks open. (1 - p)^8, near enough an exponential */
            q->p[j] += inc[j];
            y = 1.0f - (float)(q->p[j] >> 8) * (1.0f / 16777216.0f);
            y *= y; y *= y; y *= y;
            x += (2.0f * y - 0.25f) * (j ? three * 0.7f : 1.0f);
        }
        z = air * p_noise(&q->nz);
        x += z;
        y = p_svf_run(&q->a, &q->ka, x).bp + 0.7f * p_svf_run(&q->b, &q->kb, x).bp + 0.22f * p_svf_run(&q->c, &q->kc, x).bp;
        q->at += up * (1.0f - q->at);
        y = p_soft(drive * p_svf_run(&q->o, &q->ko, y).bp * q->e * q->at * q->amp) * lev + 0.1f * (z - q->last) * q->e * q->at * q->amp;   /* (some of the breath is heard past the loudspeaker) */
        q->last = z;
        q->e *= q->d;
        l[i] += y;
        r[i] += y;
    }
    if (q->e < 1e-4f) { q->e = 0.0f; q->on = 0; }
    return 1;
}
#endif
