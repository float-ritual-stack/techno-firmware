/* SPDX-License-Identifier: MPL-2.0 */
/* studies/sine/sine.h - the lab's calibration voice: a sine with a rounded envelope, warmed by an asymmetric soft
 * saturation and darkened by a one-pole low-pass after it (drive before a dark filter). It proves the lab's whole path
 * (trigger, dry stage, 2x rate, every measurement) and its numbers have known answers: a sine's centroid is its
 * frequency, a raised-cosine rise goes from 10% to 90% in 0.59 of its length, an exponential fall reaches -40 dB in 4.6
 * time constants. Nobody has heard it.
 *
 * The study API (studies/README.md), every name prefixed with the study's own so two studies can share a sketch:
 *   sine_t                      the whole state, one struct
 *   SINE_MEM(sr)                floats of big memory it wants at rate sr (the pool); 0 here
 *   sine_init_sr(s, seed, mem, sr)   every field set; mem zeroed by the caller; sr 44100 on the device (88200: the lab's
 *                               aliasing render)
 *   sine_init(s, seed, mem)     the same at 44100
 *   sine_set(s, p, v)           param p (0 .. SINE_NP-1) to v (0..1), smoothed inside
 *   sine_trigger(s, vel)        strike it (SINE_HAS_TRIGGER)
 *   sine_dry(s, on)             on: the excitation alone, before the saturation and the filter (SINE_HAS_DRY)
 *   sine_render(s, lr, n)       ADDS n stereo frames, interleaved
 * Plain C, single precision, no libm, no libc, no malloc; anything slow counted in samples (a control tick every
 * 16 samples), so any block size gives the same audio. */
#ifndef SINE_H
#define SINE_H
#include <stdint.h>
#include "p_math.h"

#define SINE_TITLE "SINE"
#define SINE_WHAT "The lab's calibration voice: a low sine with a rounded envelope, warmed and darkened."
#define SINE_HOW "A sine on a 32-bit phase; a raised-cosine rise and an exponential fall whose knee a one-pole rounds; " \
                 "an asymmetric soft saturation, a DC blocker and a one-pole low-pass after it."
#define SINE_NP 5
#define SINE_MEM(sr) 0
#define SINE_HAS_TRIGGER 1
#define SINE_HAS_DRY 1
#define SINE_HAS_2X 1                    /* runs at any rate: sine_init_sr */
#define SINE_TOP_HZ 10000.0f             /* above this the design makes nothing on purpose: the lab's empty band */
#define SINE_OPS 34                      /* multiply-adds a sample, counted by hand from the source below */
#define SINE_OPS_HOW "sine 9, envelope 6, saturation 10, DC blocker 3, low-pass 2, out 2, smoothing and tick 2"

static const char *const SINE_PNAME[SINE_NP] = { "pitch", "attack", "decay", "drive", "tone" };
static const float SINE_PDEF[SINE_NP] = { 0.33f, 0.45f, 0.55f, 0.30f, 0.35f };
static const char *const SINE_PDOES[SINE_NP] = {
    "E1 41 Hz .. E4 330 Hz (MIDI 28..64)",
    "the raised-cosine rise, 2 ms .. 1 s",
    "the fall to 1/e, 20 ms .. 6 s",
    "asymmetric saturation, clean .. folded warm",
    "the low-pass after it, 120 Hz .. 5 kHz",
};

#define SINE_TICK 16                     /* samples a control tick */

typedef struct {
    float sr, par[SINE_NP];
    uint32_t ph, ph_a, inc_a;            /* the sine's phase; the rise's phase (0 .. half a turn) and its step */
    float inc, inc_to;                   /* the sine's step a sample, as a float (smoothed), and where it goes */
    int stage, dry;                      /* 0 still, 1 rising, 2 falling */
    float vel, from, raw, env, fall, knee;
    float drive, drive_to, gain, bias, off, lp, lp_to, lpc;
    float dc_x, dc_y, dc_r, y;
    uint32_t tick;
} sine_t;

static inline float sine_map(float v, float lo, float oct) { return lo * p_exp2(p_clamp(v, 0.0f, 1.0f) * oct); }

/* the coefficients from the knobs, at a control tick (not per sample) */
static inline void sine_coefs(sine_t *s)
{
    float a = sine_map(s->par[1], 0.002f, 8.9658f), d = sine_map(s->par[2], 0.020f, 8.2288f);
    float note = 28.0f + 36.0f * s->par[0], hz = 440.0f * p_exp2((note - 69.0f) * (1.0f / 12.0f));
    float k = a < d ? a : d;
    s->inc_to = hz * (P_TURN / s->sr);
    s->inc_a = p_inc(2147483648.0f / (a * s->sr));
    s->fall = 1.0f - 1.0f / (d * s->sr);
    s->knee = 1.0f / (0.5f * k * s->sr + 1.0f);
    s->drive_to = p_clamp(s->par[3], 0.0f, 1.0f);
    s->lp_to = sine_map(s->par[4], 120.0f, 5.3808f);
}

static inline void sine_set(sine_t *s, int p, float v)
{
    if (p < 0 || p >= SINE_NP)
        return;
    s->par[p] = p_clamp(v, 0.0f, 1.0f);
    sine_coefs(s);
}

static inline void sine_init_sr(sine_t *s, uint32_t seed, float *mem, float sr)
{
    int i;
    (void)seed;
    (void)mem;
    s->sr = sr;
    for (i = 0; i < SINE_NP; i++)
        s->par[i] = SINE_PDEF[i];
    s->ph = s->ph_a = s->inc_a = 0;
    s->stage = s->dry = 0;
    s->vel = s->from = s->raw = s->env = s->fall = s->knee = 0.0f;
    s->gain = s->bias = s->off = s->lpc = 0.0f;
    s->dc_x = s->dc_y = s->y = 0.0f;
    s->dc_r = 1.0f - 6.2831853f * 20.0f / sr;   /* a 20 Hz DC blocker at this rate */
    s->tick = 0;
    sine_coefs(s);
    s->inc = s->inc_to;
    s->drive = s->drive_to;
    s->lp = s->lp_to;
}

static inline void sine_init(sine_t *s, uint32_t seed, float *mem) { sine_init_sr(s, seed, mem, 44100.0f); }

/* strike: the rise starts from wherever the envelope stands, so a strike into a ringing note never clicks */
static inline void sine_trigger(sine_t *s, float vel)
{
    s->vel = p_clamp(vel, 0.0f, 1.0f);
    s->from = s->env;
    s->ph_a = 0;
    s->stage = 1;
}

static inline void sine_dry(sine_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void sine_render(sine_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x, y;
        if (s->tick == 0) {              /* the control tick: glide the knobs, then their coefficients */
            float g = 1.0f - p_exp2(-9.0647f * 60.0f * SINE_TICK / s->sr);   /* some 2.6 ms a tick: smooth, not slow */
            s->drive += g * (s->drive_to - s->drive);
            s->lp += g * (s->lp_to - s->lp);
            s->gain = 1.0f + 5.0f * s->drive;
            s->bias = 0.35f * s->drive;
            s->off = p_soft(s->bias);
            s->lpc = 1.0f - p_exp2(-9.0647f * p_clamp(s->lp / s->sr, 0.0f, 0.45f));
        }
        s->tick = s->tick + 1 >= SINE_TICK ? 0 : s->tick + 1;
        s->inc += 0.002f * (s->inc_to - s->inc);
        if (s->stage == 1) {             /* a raised cosine from where it was to vel */
            float c = p_sin(s->ph_a + 1073741824u);   /* cos of the rise's phase */
            s->raw = s->from + (s->vel - s->from) * (0.5f - 0.5f * c);
            if (s->ph_a >= 2147483648u - s->inc_a) {
                s->stage = 2;
                s->raw = s->vel;
            } else
                s->ph_a += s->inc_a;
            s->env = s->raw;
        } else if (s->stage == 2) {      /* an exponential fall, its knee rounded by a one-pole */
            s->raw = p_tidy(s->raw * s->fall);
            s->env = p_tidy(s->env + s->knee * (s->raw - s->env));
            if (s->env < 1e-6f && s->raw < 1e-6f)
                s->stage = 0, s->env = s->raw = 0.0f;
        }
        s->ph += p_inc(s->inc);
        x = s->env * p_sin(s->ph);
        if (s->dry)
            y = x;
        else {                           /* drive before a dark filter: lopsided, so even harmonics too, then DC out */
            float d = p_soft(s->gain * x + s->bias) - s->off, h;
            h = d - s->dc_x + s->dc_r * s->dc_y;
            s->dc_x = d;
            s->dc_y = p_tidy(h);
            s->y = p_tidy(s->y + s->lpc * (h / (1.0f + 1.5f * s->drive) - s->y));
            y = s->y;
        }
        lr[2 * i] += 0.5f * y;
        lr[2 * i + 1] += 0.5f * y;
    }
}

#endif
