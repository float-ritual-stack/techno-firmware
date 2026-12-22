/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_echo.h - a mono delay line with feedback, on a buffer the caller owns: the first engine's echo loop (tm_core.c's
 * audio loop, "ping-pong"): a one-pole low-pass (the damping), a one-pole high-pass after it, and the soft clip inside the
 * feedback, so the repeats darken, thin and never run away. The archive ran it at half the sample rate, in stereo
 * ping-pong, with its coefficients in per-sample steps; this one is mono, at the full rate, its corners in Hz.
 * Big buffers go in the pool on the device: the core takes its delay line from sk_init's mem (SK_MEM_FLOATS), which the
 * app keeps in the pool and the renderer in a static array.
 * The time is whole samples, read on the write position: change it at a bar line, or it jumps. */
#ifndef P_ECHO_H
#define P_ECHO_H
#include "p_filter.h"

typedef struct {
    float *buf;
    uint32_t len, w, d;
    float fb, damp, hpc;
    p_op lp, hp;
} p_echo;

static inline void p_echo_init(p_echo *e, float *buf, uint32_t len)
{
    uint32_t i;
    e->buf = buf;
    e->len = len;
    e->w = 0;
    e->d = len > 1u ? len - 1u : 1u;
    e->fb = 0.4f;
    e->damp = p_op_coef(3000.0f);
    e->hpc = p_op_coef(120.0f);
    e->lp.y = e->hp.y = 0.0f;
    for (i = 0; i < len; i++)            /* a volatile store: a plain loop becomes memset, and the FM-1 has no libc */
        *(volatile float *)&buf[i] = 0.0f;
}

/* time in samples (1 .. len-1); feedback 0..0.95; tone_hz: the loop's low-pass corner */
static inline void p_echo_set(p_echo *e, uint32_t samples, float feedback, float tone_hz)
{
    e->d = samples < 1u ? 1u : samples >= e->len ? e->len - 1u : samples;
    e->fb = p_clamp(feedback, 0.0f, 0.95f);
    e->damp = p_op_coef(tone_hz);
}

/* in: what goes into the echo; returns the repeats alone (mix them in yourself) */
static inline float p_echo_run(p_echo *e, float in)
{
    uint32_t r = e->w >= e->d ? e->w - e->d : e->w + e->len - e->d;
    float y = e->buf[r], loop = p_op_lp(&e->lp, e->damp, y);
    loop = p_op_hp(&e->hp, e->hpc, loop);
    e->buf[e->w] = p_tidy(in + e->fb * p_soft(loop));
    if (++e->w >= e->len)
        e->w = 0;
    return y;
}

#endif
