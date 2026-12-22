/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_filter.h - the first engine's filters: a one-pole (the hats' fizz split), a 20 Hz DC blocker (the pad's), and
 * the zero-delay state-variable filter the re-voiced hats were built on (hband: trapezoidal, stable at any corner under
 * 0.43 of the sample rate and any Q). Coefficients are cheap but not free: set them at a control tick, run per sample. */
#ifndef P_FILTER_H
#define P_FILTER_H
#include "p_math.h"

/* one-pole: c from a corner in Hz (1 - e^(-2 pi f / sr), as tm_core.c writes it) */
typedef struct { float y; } p_op;
static inline float p_op_coef(float hz) { return 1.0f - p_exp2(-9.0647f * p_clamp(hz / P_SR, 0.0f, 0.45f)); }
static inline float p_op_lp(p_op *f, float c, float x) { return f->y = p_tidy(f->y + c * (x - f->y)); }
static inline float p_op_hp(p_op *f, float c, float x) { return x - p_op_lp(f, c, x); }

/* DC blocker, some 20 Hz */
typedef struct { float x1, y1; } p_dc;
static inline float p_dc_run(p_dc *d, float x)
{
    d->y1 = p_tidy(x - d->x1 + 0.99715f * d->y1);
    d->x1 = x;
    return d->y1;
}

/* tan(pi f / sr) for a zero-delay corner, held under 0.43 of the sample rate (zdf_g) */
static inline float p_zdf_g(float hz)
{
    float x = 3.14159265f * hz / P_SR, x2;
    if (x > 1.35f)
        x = 1.35f;
    if (x < 0.0f)
        x = 0.0f;
    x2 = x * x;
    return x * (15.0f - x2) / (15.0f - 6.0f * x2);
}

/* the state-variable filter: its coefficients (corner, Q) and its state (one per channel) */
typedef struct { float a1, a2, a3, k; } p_svf_k;
typedef struct { float s1, s2; } p_svf;
typedef struct { float lp, bp, hp; } p_svf_out;

static inline void p_svf_set(p_svf_k *c, float hz, float q)
{
    float g = p_zdf_g(hz);
    c->k = 1.0f / (q > 0.05f ? q : 0.05f);
    c->a1 = 1.0f / (1.0f + g * (g + c->k));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
}
static inline p_svf_out p_svf_run(p_svf *f, const p_svf_k *c, float x)
{
    p_svf_out o;
    float v3 = x - f->s2, v1 = c->a1 * f->s1 + c->a2 * v3, v2 = f->s2 + c->a2 * f->s1 + c->a3 * v3;
    f->s1 = p_tidy(2.0f * v1 - f->s1);
    f->s2 = p_tidy(2.0f * v2 - f->s2);
    o.lp = v2;
    o.bp = v1;
    o.hp = x - c->k * v1 - v2;
    return o;
}

#endif
