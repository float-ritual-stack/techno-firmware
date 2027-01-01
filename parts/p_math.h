/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_math.h - the arithmetic every part leans on, from the first engine's dsp/tm_core.c (archive/time-machine-1).
 * No libm, no double, no libc: the same on the desktop, in the browser and on the FM-1. The sample rate is fixed. */
#ifndef P_MATH_H
#define P_MATH_H
#include <stdint.h>

#define P_SR 44100.0f
#define P_TURN 4294967296.0f             /* a full turn of a 32-bit phase */
#define P_PH_MAX 2147483520.0f           /* the largest float under 2^31 */

static inline float p_clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* a float into a phase, never undefined (tm_pm, tm_inc): an offset held at half a turn either way; a step a sample held
 * under half the sample rate. A NaN falls to an end too: every comparison with one is false */
static inline uint32_t p_pm(float x) { return (uint32_t)(int32_t)(x > -P_PH_MAX ? (x < P_PH_MAX ? x : P_PH_MAX) : -P_PH_MAX); }
static inline uint32_t p_inc(float x) { return (uint32_t)(x > 0.0f ? (x < P_PH_MAX ? x : P_PH_MAX) : 0.0f); }
static inline uint32_t p_hz(float hz) { return p_inc(hz * (P_TURN / P_SR)); }   /* a frequency as a step a sample */

/* sine of a 32-bit phase (tm_sin): fold to a quarter turn, 7th-order polynomial */
static inline float p_sin(uint32_t ph)
{
    float t = (float)(int32_t)ph * (1.0f / 4294967296.0f), x, x2;
    if (t > 0.25f)
        t = 0.5f - t;
    else if (t < -0.25f)
        t = -0.5f - t;
    x = t * 6.2831853f;
    x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.0083333310f - x2 * 0.00019840874f)));
}

/* soft clip (tm_soft): a rational tanh, exactly +-1 from |x| = 3 */
static inline float p_soft(float x)
{
    float x2;
    if (x < -3.0f)
        return -1.0f;
    if (x > 3.0f)
        return 1.0f;
    x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* 2^x for x in about -20..20 (tm_exp2): the whole part by doubling, the rest a 4th-order polynomial */
static inline float p_exp2(float x)
{
    float f, y;
    int n;
    x = p_clamp(x, -60.0f, 60.0f);
    n = (int)x;
    if (x < (float)n)
        n--;
    f = x - (float)n;
    y = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0096181f)));
    while (n > 0) { y *= 2.0f; n--; }
    while (n < 0) { y *= 0.5f; n++; }
    return y;
}

/* the factor that lets a value fall to 1/e in s seconds, applied every sample */
static inline float p_fall(float s) { return s * P_SR > 1.0f ? 1.0f - 1.0f / (s * P_SR) : 0.0f; }   /* under a sample: at once */

/* a square root by Newton, for coefficients (not per sample): x > 0 */
static inline float p_sqrt(float x)
{
    float r = 0.5f * (1.0f + x);
    int i;
    if (!(x > 0.0f))
        return 0.0f;
    for (i = 0; i < 8; i++)
        r = 0.5f * (r + x / r);
    return r;
}

/* a MIDI note's frequency (tm_note_hz) */
static inline float p_note_hz(int note)
{
    static const float semi[12] = { 1.0f, 1.0594631f, 1.1224620f, 1.1892071f, 1.2599210f, 1.3348399f,
                                    1.4142136f, 1.4983071f, 1.5874011f, 1.6817928f, 1.7817974f, 1.8877486f };
    int d = note - 69, oct = 0;
    float f;
    while (d < 0) { d += 12; oct--; }
    while (d >= 12) { d -= 12; oct++; }
    f = 440.0f * semi[d];
    while (oct > 0) { f *= 2.0f; oct--; }
    while (oct < 0) { f *= 0.5f; oct++; }
    return f;
}

/* a state that decays never runs down into denormals */
static inline float p_tidy(float x) { return (x < 1e-15f && x > -1e-15f) ? 0.0f : x; }

/* log2 of x, over 0: for coefficients, not for every sample */
static inline float p_log2(float x)
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}

static inline float p_semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }   /* semitones as a ratio */
static inline float p_mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float p_abs(float x) { return x < 0.0f ? -x : x; }

/* 0..1, always the same for the same three */
static inline float p_hash(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t z = (a + 1u) * 2654435761u ^ (b + 1u) * 0x9E3779B1u ^ (c + 1u) * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 16777216.0f);
}

/* a sum's ceiling: straight to 0.8, then a soft knee that never reaches 1 */
static inline float p_ceil(float x)
{
    float a = x < 0.0f ? -x : x, y;
    if (a <= 0.8f)
        return x;
    y = 0.8f + 0.19f * p_soft((a - 0.8f) * (1.0f / 0.19f));
    return x < 0.0f ? -y : y;
}

/* the factor that goes from a to b in n samples. (p_exp2 is a little low just under 0, which would add up) */
static inline float p_ratio(float a, float b, float n)
{
    float x = p_log2(b / a) / n;
    return 1.0f + x * (0.6931472f + x * 0.2402265f);
}

/* a value's place in dial steps: the longer the value, the longer its step, as one line of five slopes */
static inline float p_steps_of(float v)
{
    return v < 100.0f ? v : v < 300.0f ? 100.0f + (v - 100.0f) * 0.5f : v < 1000.0f ? 200.0f + (v - 300.0f) * 0.2f
         : v < 3000.0f ? 340.0f + (v - 1000.0f) * 0.05f : 440.0f + (v - 3000.0f) * 0.02f;
}

/* and back */
static inline float p_of_steps(float s)
{
    return s < 100.0f ? s : s < 200.0f ? 100.0f + (s - 100.0f) * 2.0f : s < 340.0f ? 300.0f + (s - 200.0f) * 5.0f
         : s < 440.0f ? 1000.0f + (s - 340.0f) * 20.0f : 3000.0f + (s - 440.0f) * 50.0f;
}

static inline float p_driven(float d, float x)   /* d 1: as it is; more: into the clip, as loud */
{
    float w = d - 1.0f, y;
    if (w <= 0.0f)
        return x;
    y = p_soft(d * x);
    return w < 1.0f ? x + (y - x) * w : y;
}

/* where a sound sits between the speakers: p -1..1, as much power everywhere (1.41: the middle is as loud as no pan at all) */
static inline void p_pan(float p, float *l, float *r)
{
    uint32_t q = (uint32_t)((p_clamp(p, -1.0f, 1.0f) + 1.0f) * 536870912.0f);
    *l = 1.4142f * p_sin(0x40000000u - q);
    *r = 1.4142f * p_sin(q);
}

#endif
