/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_room.h - what the voices stand in: an ECHO and a ROOM (SWEATBOX's, at half the rate), and the LOW ROOM a rumble is made of
 * (GNOMON's: a real convolution at a 32nd of the rate). Memory is the caller's: put it in the pool, zeroed. */
#ifndef K_ROOM_H
#define K_ROOM_H
#include "k_voice.h"

#define KR_LINES 8
#define KR_ECHO 14600u                   /* 0.66 s: a dotted 8th at 68 BPM */
#define KR_ROOM (1103u + 1321u + 1543u + 1801u + 2111u + 2423u + 2707u + 3037u + 142u + 379u)
#define KR_SPACE_FLOATS (KR_ECHO + KR_ROOM)
static const uint16_t KR_LEN[KR_LINES] = { 1103, 1321, 1543, 1801, 2111, 2423, 2707, 3037 }, KR_AP[2] = { 142, 379 };

typedef struct {
    float *echo, *line[KR_LINES], *ap[2];
    uint32_t e_w, e_n, lw[KR_LINES], aw[2];
    float e_lp, e_hp, fb, e_c, lg[KR_LINES], ld[KR_LINES], lc, h1, y0[4];
    float lift, early, lift_to, early_to; /* how loud the echo comes back, and its early tap: 1 as it always is. The _to are yours; it is there in some 5 ms */
    float part, part_to, wet;            /* how loud the echo and the room are together: 1 as they always are, less while they make way; how loud they have been lately, as they would be at 1 */
} k_space;

static inline void k_space_init(k_space *s, float *mem)
{
    int i;
    s->echo = mem;
    mem += KR_ECHO;
    for (i = 0; i < 2; i++) { s->ap[i] = mem; mem += KR_AP[i]; }
    for (i = 0; i < KR_LINES; i++) { s->line[i] = mem; mem += KR_LEN[i]; }
    s->e_n = 1000u;
    s->lift = s->early = s->lift_to = s->early_to = s->part = s->part_to = 1.0f;
    s->wet = 0.0f;
}
static inline void k_space_set(k_space *s, float echo_samples, float again, float echo_tone, float room_ms, float room_tone)
{
    int i;
    s->e_n = (uint32_t)p_clamp(0.5f * echo_samples, 64.0f, (float)(KR_ECHO - 2u));
    s->fb = again;
    s->e_c = p_op_coef(2.0f * echo_tone);
    s->lc = p_op_coef(2.0f * room_tone);
    for (i = 0; i < KR_LINES; i++)
        s->lg[i] = p_exp2(-9.9658f * (float)KR_LEN[i] / (0.5f * P_SR * 0.001f * room_ms));
}

/* n (even) samples: ein into the echo, rin into the room (the echo's tail goes there too); adds both to l and r */
static inline void k_space_run(k_space *s, const float *ein, const float *rin, float *l, float *r, float echo_out, float room_out, uint32_t n)
{
    uint32_t j;
    int i;
    float up = s->lift, first = s->early, dup, dfirst, part = s->part, dpart;
    s->lift += 0.13f * (s->lift_to - s->lift);   /* (1 stays 1, to the bit) */
    s->early += 0.13f * (s->early_to - s->early);
    s->part += 0.13f * (s->part_to - s->part);
    dpart = (s->part - part) * 2.0f / (float)n;
    dup = (s->lift - up) * 2.0f / (float)n; dfirst = (s->early - first) * 2.0f / (float)n;
    for (j = 0; j + 1u < n; j += 2u) {
        uint32_t at = s->e_w + (KR_ECHO - s->e_n), at2 = s->e_w + (KR_ECHO - s->e_n * 2u / 3u);
        float x, y[KR_LINES], sum = 0.0f, a, b, e2;
        at = at >= KR_ECHO ? at - KR_ECHO : at;
        at2 = at2 >= KR_ECHO ? at2 - KR_ECHO : at2;
        x = s->echo[at];
        e2 = s->echo[at2];
        s->e_lp = p_tidy(s->e_lp + s->e_c * (x - s->e_lp));      /* each time round darker, and thinner */
        s->e_hp = p_tidy(s->e_hp + 0.03f * (s->e_lp - s->e_hp));
        x = s->e_lp - s->e_hp;
        s->echo[s->e_w] = p_tidy(p_soft(0.5f * (ein[j] + ein[j + 1u]) + s->fb * x));
        s->e_w = s->e_w + 1u < KR_ECHO ? s->e_w + 1u : 0u;
        s->h1 += s->e_c * (e2 - s->h1);
        up += dup; first += dfirst;
        a = echo_out * up * (x + 0.25f * (first * s->h1));
        b = echo_out * up * (0.75f * x + 0.5f * (first * s->h1));
        x = p_tidy(0.5f * (rin[j] + rin[j + 1u]) + 0.35f * echo_out * x);
        for (i = 0; i < 2; i++) {
            float *m = &s->ap[i][s->aw[i]], d = *m;
            x = x - 0.6f * d;
            *m = p_tidy(x);
            x = d + 0.6f * x;
            s->aw[i] = s->aw[i] + 1u < KR_AP[i] ? s->aw[i] + 1u : 0u;
        }
        for (i = 0; i < KR_LINES; i++) {
            s->ld[i] = p_tidy(s->ld[i] + s->lc * (s->line[i][s->lw[i]] - s->ld[i]));
            y[i] = s->ld[i];
            sum += y[i];
        }
        for (i = 0; i < KR_LINES; i++) { /* a Householder mix: each line less a quarter of all */
            s->line[i][s->lw[i]] = p_tidy(x + s->lg[i] * (y[i] - 0.25f * sum));
            s->lw[i] = s->lw[i] + 1u < KR_LEN[i] ? s->lw[i] + 1u : 0u;
        }
        a += room_out * (y[0] - y[2] + y[4] - y[6]);
        b += room_out * (y[1] - y[3] + y[5] - y[7]);
        if (!j) s->wet = p_tidy(s->wet + 0.002f * (k_abs(a) + k_abs(b) - s->wet));
        part += dpart;
        a *= part; b *= part;
        l[j] += 0.5f * (s->y0[0] + a);   /* half the rate, joined by straight lines */
        r[j] += 0.5f * (s->y0[1] + b);
        l[j + 1u] += a;
        r[j + 1u] += b;
        s->y0[0] = a;
        s->y0[1] = b;
    }
}

/* the LOW ROOM: what goes in is dulled to 400 Hz, taken every 32nd sample, and rung through a second of noise that darkens */
#define KR_TAPS 1516u
#define KR_HIST (KR_TAPS + 4u)
#define KR_LOW_FLOATS (KR_TAPS + 2u * KR_HIST)
typedef struct {
    float *ir, *hist, room, g;
    uint32_t w;
    p_svf_k k;
    p_svf a, b;
} k_lowroom;

static inline void k_lowroom_init(k_lowroom *s, float *mem)
{
    uint32_t i, z = 1966u;               /* (this noise was picked out of 2000 for having no hole where a kick lives) */
    float y = 0.0f, e = 0.0f;
    s->ir = mem;
    s->hist = mem + KR_TAPS;
    for (i = 0; i < KR_TAPS; i++) {
        float t = (float)i / (float)KR_TAPS, k = 1.0f - k_mix(0.2f, 0.03f, t), w = 1.0f - t;
        k *= k; k *= k; k *= k; k *= k; k *= k;
        y += (p_noise(&z) - y) * (1.0f - k);
        s->ir[i] = y * w * w * w * p_sqrt(p_sqrt(w));
        e += s->ir[i] * s->ir[i];
    }
    s->g = 0.75f / p_sqrt(e + 1e-9f);
    p_svf_set(&s->k, 400.0f, 0.7f);
}
/* one K_TICK of it */
static inline void k_lowroom_run(k_lowroom *s, const float *in, float *out)
{
    uint32_t i;
    float x = 0.0f, y = 0.0f, step;
    const float *h;
    for (i = 0; i < K_TICK; i++)
        x = p_svf_run(&s->b, &s->k, p_svf_run(&s->a, &s->k, in[i]).lp).lp;
    s->w = s->w ? s->w - 1u : KR_HIST - 1u;
    s->hist[s->w] = s->hist[s->w + KR_HIST] = x;
    h = s->hist + s->w;
    for (i = 0; i < KR_TAPS; i += 4u)
        y += s->ir[i] * h[i] + s->ir[i + 1u] * h[i + 1u] + s->ir[i + 2u] * h[i + 2u] + s->ir[i + 3u] * h[i + 3u];
    step = (s->g * y - s->room) * (1.0f / (float)K_TICK);
    for (i = 0; i < K_TICK; i++)
        out[i] = s->room += step;
    s->room = p_tidy(s->room);
}
#endif
