/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/pcm.h - a voice for the kit that plays a recording: the sampled kits (samples/), which the page brings when one is wanted.
 * It sits in a lane in the place of the cut's own voice (k_play.h, as/at). Its dials: how fast it is played, how long, how much brighter. */
#ifndef PCM_H
#define PCM_H
#include "k_voice.h"
#include "sounds.h"
typedef struct { const char *name; sk_kind kind; uint8_t kit, choke, noted; float db; uint32_t from, n; } pcm_sound;   /* choke: those with the same one cut each other off. noted: it follows the tiles' notes */
#include "samples.h"
enum { PV_RATE, PV_LENGTH, PV_BRIGHT };
typedef struct {
    const pcm_sound *is;                 /* or 0 */
    float at, rate, vel, last, rest, low, cut;   /* rest: where the last hit was broken off, on its way to 0. cut: 1, and falling when another one chokes it */
    uint8_t on, choked;
} pcm_voice;
static int16_t pcm_data[PCM_FRAMES + 1];
static uint32_t pcm_have;                /* bit a kit: it is here */
static pcm_voice pcm_voices[7];

static void pcm_strike(void *s, const float *v, const k_env *e, const k_hit *h)
{
    pcm_voice *p = (pcm_voice *)s;
    int i;
    (void)e;
    if (!p->is || !(pcm_have >> p->is->kit & 1u)) return;
    for (i = 0; i < 7; i++) if (p->is->choke && pcm_voices[i].is && pcm_voices[i].is->choke == p->is->choke) pcm_voices[i].choked = 1;
    p->rest += p->last; p->last = p->at = p->low = 0.0f;
    p->rate = v[PV_RATE] * (p->is->noted ? h->hz * (1.0f / 43.6535f) : 1.0f);
    p->vel = h->vel; p->cut = 1.0f; p->on = 1; p->choked = 0;
}
static int pcm_run(void *s, const float *v, const k_env *e, float *l, float *r, uint32_t n)
{
    pcm_voice *p = (pcm_voice *)s;
    const float len = p->is ? (float)p->is->n : 1.0f, shorter = v[PV_LENGTH] < 1.0f ? v[PV_LENGTH] : 1.0f, end = len * shorter;
    const float swell = v[PV_LENGTH] > 1.0f ? 2.2f * (v[PV_LENGTH] - 1.0f) / len : 0.0f;   /* there is no more of it than there is: longer is a tail that falls later */
    float up = p_exp2(swell * p->at);
    const float more = p_exp2(swell * p->rate);
    uint32_t i;
    (void)e;
    if (!p->on && k_abs(p->rest) < 1e-5f) return 0;
    for (i = 0; i < n; i++) {
        float x = 0.0f;
        if (p->on) {
            const uint32_t k = (uint32_t)p->at;
            const int16_t *d = pcm_data + p->is->from + k;
            const float f = p->at - (float)k, y = ((float)d[0] + f * (float)((k + 1u < p->is->n ? d[1] : 0) - d[0])) * (1.0f / 32768.0f), left = (end - p->at) / (0.45f * end);
            p->low += 0.35f * (y - p->low);
            x = (y + v[PV_BRIGHT] * (y - p->low)) * p->vel * p->cut * up * (swell + 1.0f - shorter > 0.0f && left < 1.0f ? left : 1.0f);
            if (p->choked) p->cut -= 0.004f;   /* (6 ms) */
            p->at += p->rate; up *= more;
            if (p->at >= end || p->cut <= 0.0f) { p->on = 0; p->rest += x; x = 0.0f; }
        }
        p->last = x;
        p->rest *= 0.97f;
        l[i] += x + p->rest; r[i] += x + p->rest;
    }
    return 1;
}
static const k_voice PCM_VOICE = { .name = "RECORDED", .about = "", .size = sizeof(pcm_voice), .strike = pcm_strike, .run = pcm_run };
#endif
