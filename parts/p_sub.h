/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_sub.h - the first engine's sub as LOW BLOW had it: a sine on E1 (41.2 Hz) that ducks under the kick and swells
 * back (the sub's ENV 55: 0.17 s to 1/e, 0.9 of it ducked), its TONE 30 folding it a little, the fold opening as it
 * comes back from the kick. Rewritten out of tm_engine (the audio loop's sub lines and ctrl_tick's coefficients, with the
 * tension at 0 and PATIENCE's walks left out); not compared sample for sample with the archive. */
#ifndef P_SUB_H
#define P_SUB_H
#include "p_math.h"

typedef struct {
    uint32_t ph;
    float hz, duck_t, duck, duck_d, depth, fold;
} p_sub;

/* hz: its pitch; swell_s: how slowly it comes back after the kick (to 1/e); depth: how far it ducks (0..1);
 * fold: 0 a pure sine .. 1 folded over hard */
static inline void p_sub_set(p_sub *s, float hz, float swell_s, float depth, float fold)
{
    s->hz = hz;
    s->duck_d = p_fall(swell_s);
    s->depth = p_clamp(depth, 0.0f, 1.0f);
    s->fold = p_clamp(fold, 0.0f, 1.0f);
}
static inline void p_sub_lowblow(p_sub *s) { p_sub_set(s, 41.2034f, 0.172f, 0.9f, 0.3f); }

/* the kick struck: the sub gets out of its way */
static inline void p_sub_duck(p_sub *s, float vel) { if (vel > s->duck_t) s->duck_t = vel; }

static inline float p_sub_run(p_sub *s)
{
    float sp, y, open, f;
    s->duck_t *= s->duck_d;
    if (s->duck_t < 1e-6f)
        s->duck_t = 0.0f;
    s->duck += (s->duck_t - s->duck) * 0.012f;
    if (s->duck < 1e-6f)
        s->duck = 0.0f;
    s->ph += p_hz(s->hz);
    sp = p_sin(s->ph);
    if (s->fold > 0.01f) {               /* folded over itself, opening as it comes back from the kick */
        open = 0.25f + 0.75f * (1.0f - s->duck);
        f = 1.0f + 0.95f * s->fold * (2.0f - s->fold) * open;
        y = p_sin(p_pm(sp * f * 1073741824.0f));
        if (s->fold > 0.5f)              /* past the middle a second time: teeth */
            y = p_sin(p_pm(y * (1.0f + 1.9f * (s->fold - 0.5f) * open) * 1073741824.0f));
        sp += p_clamp(3.0f * s->fold, 0.0f, 1.0f) * (y - sp);
    }
    return sp * (1.0f - s->depth * s->duck);
}

#endif
