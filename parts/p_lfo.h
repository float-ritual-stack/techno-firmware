/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_lfo.h - a slow cycle on an integer phase (tm_lfo, lfo_set). A float phase stalls at LFO rates; 32 bits do not.
 * Tick it every N samples (a control tick) and give the tick rate: P_SR / N. */
#ifndef P_LFO_H
#define P_LFO_H
#include "p_math.h"

typedef struct { uint32_t ph, inc; } p_lfo;

static inline void p_lfo_period(p_lfo *l, float seconds, float tick_rate)
{
    l->inc = seconds > 0.0f ? p_inc(P_TURN / (seconds * tick_rate)) : 0u;
}
static inline void p_lfo_tick(p_lfo *l) { l->ph += l->inc; }
static inline float p_lfo_sin(const p_lfo *l) { return p_sin(l->ph); }                       /* -1 .. 1 */
static inline float p_lfo_ramp(const p_lfo *l) { return (float)(l->ph >> 8) * (1.0f / 16777216.0f); }   /* 0 .. 1 */
static inline float p_lfo_tri(const p_lfo *l)                                                    /* -1 .. 1 */
{
    float r = p_lfo_ramp(l);
    return r < 0.5f ? 4.0f * r - 1.0f : 3.0f - 4.0f * r;
}

#endif
