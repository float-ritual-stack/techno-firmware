/* SPDX-License-Identifier: MPL-2.0 */
/* studies/whomp/whomp.h - WHOMP, the bass: a slow-rolling, woozy low note (Evan: "the dancing scene from Pulp Fiction
 * through ketamine and nitrous oxide in a Berlin basement"; "swung, not rolling. Woozy, not frantic."). Nobody has
 * heard it.
 *
 * What it is, plainly (a review of 2026-12-14 named it): a sine sub with a pitch envelope (SAG), a rounded
 * attack/hold/release (ROUND, WEIGHT) and a harmonic-content envelope on its 2nd and 3rd partials (SWELL). What is its
 * own is HAZE and where the darkness comes from.
 *
 * One continuous phase (never reset by a strike) carries a sine and its exact second and third partials: nothing above
 * the third is ever made. The level is two asymmetric one-poles in a row after a held gate: a rounded rise, a held body,
 * a long rounded fall; ROUND and WEIGHT alone set how long it holds. The second and third partials have envelopes of
 * their own that rise later than the level and let go sooner, and are read through the level (against the strike's),
 * so they never outlast it and never lengthen it: the third goes first, then the second, and the plain sine is left:
 * the note darkens from inside while it still sounds. The pitch follows the level: it scoops up into the note and sags
 * as the note lets go (SAG); a softer strike into a sagged tail brings it back to pitch over its rise, never in a step.
 * HAZE is a twin of the second partial, up to as loud as it, 0.8 to 5 Hz off it on two smooth random walks: the
 * second's weight differs from note to note (up to some 6 dB at the defaults) and inside a longer note it swells or
 * dips, never at one rate; the twin is a little ahead in the right ear, so the ears differ there while the fundamental
 * stays clean and centred. A third walk, tens of seconds long, leans the swell and the beat's speed from phrase to
 * phrase. The partials alone are driven
 * through an asymmetric soft saturation, DC-blocked, and two one-poles at four times the note (fixed to the note, not
 * to an envelope) take what the drive made above the third partial; the fundamental runs clean beside them.
 *
 * Plain C, single precision, no libm, no libc, no malloc; anything slow on a control tick counted in samples, so any
 * block size gives the same audio. Every rate is computed from s->sr (the lab's 88.2 kHz aliasing render). */
#ifndef WHOMP_H
#define WHOMP_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#define WHOMP_TITLE "WHOMP"
#define WHOMP_WHAT "The bass: a sine sub that leans back and sags, whose 2nd partial is heavier or hollower from " \
                   "note to note and swells or dips inside a long one, differently in each ear, and goes dark from " \
                   "inside while it still sounds. Woozy, not frantic."
#define WHOMP_HOW "A sine and its 2nd and 3rd partials on one continuous phase, each with its own rounded envelope " \
                  "(the 3rd lets go first, then the 2nd); the pitch sags with the level; a twin of the 2nd on random " \
                  "walks beats against it, ahead in the right ear; the partials alone are driven, then two one-poles " \
                  "at four times the note take the drive's products, beside a clean centred fundamental."
#define WHOMP_NP 6
#define WHOMP_MEM(sr) 0
#define WHOMP_HAS_TRIGGER 1
#define WHOMP_HAS_DRY 1
#define WHOMP_HAS_2X 1
#define WHOMP_TOP_HZ 6000.0f             /* the partials stop near 500 Hz, the corner at four times the note: nothing up here */
#define WHOMP_OPS 120
#define WHOMP_OPS_HOW "five sines 45 (fundamental, 2nd, 3rd, the twin in each ear), envelopes 14, pitch and reference " \
                      "glides 5, the partials through the level 4, texture sum 8, two saturations 20 (four divides), DC " \
                      "blockers 6, four one-poles 8, out 5; the control tick every 16 samples some 5 (three walks, the " \
                      "sag, the pitch, the corner: three divides), some 10 more while a knob moves (the times, seven " \
                      "coefficients)"

static const char *const WHOMP_PNAME[WHOMP_NP] = { "pitch", "round", "sag", "swell", "haze", "weight" };
static const float WHOMP_PDEF[WHOMP_NP] = { 0.21f, 0.45f, 0.35f, 0.60f, 0.65f, 0.35f };
static const char *const WHOMP_PDOES[WHOMP_NP] = {
    "E1 41 Hz .. E3 165 Hz (MIDI 28..52)",
    "the onset: the fundamental at -6 dB in 3 ms (a soft thud) .. 134 ms (it seeps in; under a light WEIGHT it never quite arrives)",
    "the pitch scoops in and sags out, none .. 2 semitones",
    "the 2nd and 3rd partials swell late, inside the note, none .. full",
    "a twin of the 2nd beats with it on random walks (0.8..5 Hz), apart in each ear, still .. seasick",
    "the body, -40 dB at 0.5 s, light .. at 3.9 s, held and worn (its peak later too: 84 .. 466 ms)",
};

#define WHOMP_OUT 0.22f                  /* the output's scale */
#define WHOMP_TICK 16                    /* samples a control tick */
#define WHOMP_DRV 0.5f                   /* the drive's scale: the partials sit in the saturation's knee, not its ceiling (at
                                          * 1 the top of SWELL and WEIGHT clipped the texture flat and the beat with it) */
#define WHOMP_TXG 1.4f                   /* the worn partials' level beside the fundamental */

/* a smooth random walk: a new target every `per` ticks, reached through two one-poles (no corners) */
typedef struct { float t, a, b, k; uint32_t n, per; } whomp_walk;   /* per in ms; k ticks a ms */

/* a held gate into two one-poles in a row, each faster up than down: a rounded rise, an asymmetric fall */
typedef struct { float g, e1, e2, up, dn; uint32_t hold; } whomp_env;

typedef struct {
    float sr, par[WHOMP_NP], tgt[WHOMP_NP];
    uint32_t ph, phz, tick;              /* the fundamental's phase; the twin's */
    float inc, dinc;                     /* the fundamental's step a sample, as a float, and its ramp this tick */
    float zinc, dzinc, roff;             /* the twin's step and ramp; the right ear's twin, ahead (turns) */
    float ref, rt, cref, droop;          /* the sag's reference level, where it glides to (the strike's), its glide; the
                                          * sag, smoothed */
    float irt, irg, dirt;                /* the strike's level inverted (the partials read the level against it): as the
                                          * samples have it, its 10 ms glide, the ramp this tick (a step clicked) */
    float lean;                          /* the slow walk, read at a strike: the swell's depth from phrase to phrase */
    float cg, cwa, cwb, cwc, cdr, cdd, cirt; /* constant coefficients, a tick's: the knobs' glide, three walks, the sag up
                                          * (8 ms) and down (60 ms) */
    whomp_env a, h2, h3;                 /* the level; the 2nd partial; the 3rd */
    whomp_walk wa, wb, wc;
    p_rng rng;
    int dry;
    float drive, bias, off;
    float dcx[2], dcy[2], lp1[2], lp2[2], dcr, lpc;
} whomp_t;

/* a one-pole's coefficient to 1/e in s seconds: 1 - e^-x by its Pade form, x = 1/(s sr). p_exp2 is no good here: its
 * polynomial misses 2 at the top of its range by 0.08%, more than the whole coefficient of a slow fall */
static inline float whomp_c(float s, float sr)
{
    float x = 1.0f / (s * sr + 1e-3f);
    return x > 1.0f ? 1.0f : x / (1.0f + 0.5f * x);
}

static inline void whomp_walk_init(whomp_walk *w, uint32_t per_ms, float sr)
{
    w->t = w->a = w->b = 0.0f;
    w->n = 0;
    w->per = per_ms;
    w->k = sr / (1000.0f * (float)WHOMP_TICK);
}
/* 2^x with p_exp2's top coefficient raised so it meets 2 at the octave (p_exp2 gives 1.99850 there: a pitch that
 * crosses an octave line stepped 1.3 cents); within 0.14 cent of 2^x between (measured) */
static inline float whomp_exp2(float x)
{
    float f, y;
    int n;
    x = p_clamp(x, -30.0f, 30.0f);
    n = (int)x;
    if (x < (float)n)
        n--;
    f = x - (float)n;
    y = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0111222f)));
    while (n > 0) { y *= 2.0f; n--; }
    while (n < 0) { y *= 0.5f; n++; }
    return y;
}

static inline float whomp_walk_run(whomp_walk *w, p_rng *r, float c)   /* once a tick */
{
    if (w->n == 0) {
        w->t = 2.0f * p_rndf(r) - 1.0f;
        /* irregular: half .. one and a half periods, drawn in ms so the 2x render walks the same way (drawn in ticks,
         * the 88.2 kHz render's walks differed and the aliasing measure read the difference as folding) */
        w->n = (uint32_t)((float)(w->per / 2 + (p_rnd(r) % (w->per + 1))) * w->k);
    }
    w->n--;
    w->a += c * (w->t - w->a);
    w->b += c * (w->a - w->b);
    return w->b;
}

static inline void whomp_env_init(whomp_env *e) { e->g = e->e1 = e->e2 = 0.0f; e->up = e->dn = 0.5f; e->hold = 0; }
static inline void whomp_env_strike(whomp_env *e, float vel, uint32_t hold) { e->g = vel; e->hold = hold; }
static inline float whomp_env_run(whomp_env *e)
{
    if (e->hold)
        e->hold--;
    else
        e->g = 0.0f;
    e->e1 = p_tidy(e->e1 + (e->g > e->e1 ? e->up : e->dn) * (e->g - e->e1));
    e->e2 = p_tidy(e->e2 + (e->e1 > e->e2 ? e->up : e->dn) * (e->e1 - e->e2));
    return e->e2;
}

/* the times from the knobs (at a control tick, and at a strike for the holds) */
static inline float whomp_round_s(const whomp_t *s) { return 0.004f * p_exp2(5.3219f * s->par[1]); }       /* 4 .. 160 ms */
static inline float whomp_body_s(const whomp_t *s) { return 0.06f * p_exp2(2.737f * s->par[5]); }          /* held 60 .. 400 ms */
static inline float whomp_fall_s(const whomp_t *s) { return 0.06f * p_exp2(3.32f * s->par[5]); }           /* 60 .. 600 ms to 1/e */
static inline float whomp_late_s(const whomp_t *s) { return whomp_round_s(s) + 0.03f + 0.15f * s->par[3]; } /* the swell's rise */

static inline void whomp_coefs(whomp_t *s)
{
    float r = whomp_round_s(s), late = whomp_late_s(s), b = whomp_body_s(s), f = whomp_fall_s(s), sr = s->sr;
    s->a.up = whomp_c(0.5f * r, sr);
    s->a.dn = whomp_c(f, sr);
    s->h2.up = whomp_c(0.5f * late, sr);
    s->h2.dn = whomp_c(0.3f * b + 0.1f * f, sr);       /* the partials let go sooner than the level: it darkens */
    s->h3.up = whomp_c(0.4f * late, sr);
    s->h3.dn = whomp_c(0.2f * b + 0.05f * f, sr);
    s->cref = whomp_c(r + 0.03f, sr / (float)WHOMP_TICK);   /* a softer strike's reference glides down over its rise */
    s->drive = WHOMP_DRV * (1.0f + 2.5f * s->par[5]);
    s->bias = 0.25f + 0.2f * s->par[5];
    s->off = p_soft(s->bias);
}

static inline void whomp_set(whomp_t *s, int p, float v)
{
    if (p < 0 || p >= WHOMP_NP)
        return;
    s->tgt[p] = p_clamp(v, 0.0f, 1.0f);
}

static inline void whomp_init_sr(whomp_t *s, uint32_t seed, float *mem, float sr)
{
    int i;
    (void)mem;
    s->sr = sr;
    for (i = 0; i < WHOMP_NP; i++)
        s->par[i] = s->tgt[i] = WHOMP_PDEF[i];
    s->ph = s->phz = s->tick = 0;
    s->inc = s->dinc = s->zinc = s->dzinc = s->roff = 0.0f;
    s->ref = s->rt = s->irt = s->irg = 1.0f;
    s->dirt = 0.0f;
    s->droop = 1.0f;
    s->lean = 0.0f;
    s->cg = whomp_c(0.02f, sr / (float)WHOMP_TICK);
    s->cwa = whomp_c(0.6f, sr / (float)WHOMP_TICK);
    s->cwb = whomp_c(1.5f, sr / (float)WHOMP_TICK);
    s->cwc = whomp_c(8.0f, sr / (float)WHOMP_TICK);
    s->cdr = whomp_c(0.008f, sr / (float)WHOMP_TICK);
    s->cdd = whomp_c(0.06f, sr / (float)WHOMP_TICK);
    s->cirt = whomp_c(0.01f, sr / (float)WHOMP_TICK);
    whomp_env_init(&s->a);
    whomp_env_init(&s->h2);
    whomp_env_init(&s->h3);
    whomp_walk_init(&s->wa, 1900u, sr);
    whomp_walk_init(&s->wb, 5300u, sr);
    whomp_walk_init(&s->wc, 37000u, sr);
    p_rng_seed(&s->rng, seed * 2654435761u + 12345u);
    s->dry = 0;
    for (i = 0; i < 2; i++)
        s->dcx[i] = s->dcy[i] = s->lp1[i] = s->lp2[i] = 0.0f;
    s->dcr = 1.0f - 6.2831853f * 20.0f / sr;
    s->lpc = 0.0f;
    whomp_coefs(s);
}

static inline void whomp_init(whomp_t *s, uint32_t seed, float *mem) { whomp_init_sr(s, seed, mem, 44100.0f); }

/* strike: every envelope goes on from where it stands, the phase runs on: a strike into a ringing note has no edge */
static inline void whomp_trigger(whomp_t *s, float vel)
{
    /* the level holds by ROUND and WEIGHT alone; the partials have holds of their own but are read through the level
     * (whomp_render), so they never outlast it and never stretch it */
    float b = whomp_body_s(s) * s->sr, ha = whomp_round_s(s) * s->sr + b, hh = 2.0f * whomp_late_s(s) * s->sr + b, sw;
    vel = p_clamp(vel, 0.0f, 1.0f);
    /* the sag reads the level against the strike's. A louder strike takes its reference at once (the pitch scoops up as
     * the level rises); a softer one glides there over its rise, so a sagged tail comes back to pitch over tens of ms
     * (it jumped back in 8 ms: a chirp up to a semitone) */
    s->rt = vel > 0.05f ? vel : 0.05f;
    if (s->rt >= s->ref)
        s->ref = s->rt;
    sw = s->par[3] * (1.0f + 0.35f * s->lean);
    whomp_env_strike(&s->a, vel, (uint32_t)ha);
    whomp_env_strike(&s->h2, vel * p_clamp(sw, 0.0f, 1.0f), (uint32_t)hh);
    whomp_env_strike(&s->h3, vel * p_clamp(sw * sw, 0.0f, 1.0f), (uint32_t)(0.6f * hh));
}

static inline void whomp_dry(whomp_t *s, int on) { s->dry = on ? 1 : 0; }

static inline void whomp_render(whomp_t *s, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float a, h2, h3, f1, f2, f3, z, zr, tl, tr, out_l, out_r;
        int c;
        if (s->tick == 0) {              /* the control tick: knobs, walks, pitch, the corner */
            float wa, wb, note, semi, hz, inc, beat, nrm, corner;
            int moved = 0;
            for (c = 0; c < WHOMP_NP; c++) {
                float d = s->tgt[c] - s->par[c];
                if (d != 0.0f) {
                    moved = 1;
                    s->par[c] = (d < 1e-5f && d > -1e-5f) ? s->tgt[c] : s->par[c] + s->cg * d;
                }
            }
            if (moved)                   /* the times and their coefficients only while a knob moves */
                whomp_coefs(s);
            wa = whomp_walk_run(&s->wa, &s->rng, s->cwa);
            wb = whomp_walk_run(&s->wb, &s->rng, s->cwb);
            s->lean = whomp_walk_run(&s->wc, &s->rng, s->cwc);
            /* the sag: the pitch follows the level against the strike's, smoothed: back up in 8 ms, down in 60 (the
             * level falls slower than that anyway; a louder strike into a held note dips no more than a trace first) */
            s->ref += s->cref * (s->rt - s->ref);
            s->irg += s->cirt * (1.0f / s->rt - s->irg);
            s->dirt = (s->irg - s->irt) * (1.0f / (float)WHOMP_TICK);
            nrm = p_clamp(s->a.e2 / s->ref, 0.0f, 1.0f);
            s->droop += ((1.0f - nrm) > s->droop ? s->cdd : s->cdr) * ((1.0f - nrm) - s->droop);
            note = 28.0f + 24.0f * s->par[0];
            semi = note - 69.0f - 2.0f * s->par[2] * s->droop * (0.6f + 0.4f * s->droop);
            hz = 440.0f * whomp_exp2(semi * (1.0f / 12.0f));
            inc = hz * (P_TURN / s->sr);
            s->dinc = (inc - s->inc) * (1.0f / (float)WHOMP_TICK);
            /* the beat: 0.8 .. 5 Hz off the 2nd partial, by the two fast walks, the slow one leaning it (some 1 .. 3 Hz
             * at the defaults: a swell and a null inside one note, never at one rate) */
            beat = 0.8f + 3.2f * s->par[4] * (0.5f + 0.35f * wa + 0.15f * wb) * (1.0f + 0.3f * s->lean);
            if (beat < 0.2f)
                beat = 0.2f;
            s->dzinc = (2.0f * inc + beat * (P_TURN / s->sr) - s->zinc) * (1.0f / (float)WHOMP_TICK);
            s->roff = s->par[4] * (0.1f + 0.15f * (0.5f + 0.5f * wb));   /* the right ear's twin ahead, up to a quarter */
            /* the corner: four times the note, fixed to it: it takes what the drive made above the 3rd partial */
            corner = 4.0f * hz;
            s->lpc = whomp_c(1.0f / (6.2831853f * corner), s->sr);
        }
        s->tick = s->tick + 1 >= WHOMP_TICK ? 0 : s->tick + 1;
        s->inc += s->dinc;
        s->zinc += s->dzinc;
        s->irt += s->dirt;
        a = whomp_env_run(&s->a);
        h2 = whomp_env_run(&s->h2);
        h3 = whomp_env_run(&s->h3);
        s->ph += p_inc(s->inc);
        s->phz += p_inc(s->zinc);
        f1 = p_sin(s->ph);
        f2 = p_sin(s->ph * 2u);
        f3 = p_sin(s->ph * 3u);
        z = p_sin(s->phz);
        zr = p_sin(s->phz + p_inc(s->roff * P_TURN));   /* the ears differ on the twin alone: the fundamental stays centred */
        {
            float lv = a * s->irt, hb, k3;   /* the partials read through the level: they never outlast the note */
            lv = lv < 1.0f ? lv : 1.0f;
            h2 *= lv;
            hb = h2 * s->par[4];         /* HAZE 1: the twin as loud as the 2nd, nulls to nothing */
            k3 = 0.7f * h3 * lv;
            tl = h2 * f2 + hb * z + k3 * f3;
            tr = h2 * f2 + hb * zr + k3 * f3;
        }
        if (s->dry) {
            out_l = a * f1 + tl;
            out_r = a * f1 + tr;
        } else {                         /* the partials worn: lopsided drive, DC out, its products above the 3rd taken, beside a clean fundamental */
            float x[2], y;
            x[0] = tl;
            x[1] = tr;
            for (c = 0; c < 2; c++) {
                float d = p_soft(s->drive * x[c] + s->bias) - s->off, h;
                h = d - s->dcx[c] + s->dcr * s->dcy[c];
                s->dcx[c] = d;
                s->dcy[c] = p_tidy(h);
                s->lp1[c] = p_tidy(s->lp1[c] + s->lpc * (h - s->lp1[c]));
                s->lp2[c] = p_tidy(s->lp2[c] + s->lpc * (s->lp1[c] - s->lp2[c]));
                x[c] = s->lp2[c];
            }
            y = a * f1;
            out_l = y + WHOMP_TXG * x[0];
            out_r = y + WHOMP_TXG * x[1];
        }
        lr[2 * i] += WHOMP_OUT * out_l;   /* the defaults peak near -10 dBFS: headroom, not a limiter */
        lr[2 * i + 1] += WHOMP_OUT * out_r;
    }
}

#endif
