/* SPDX-License-Identifier: MPL-2.0 */
/* studies/smear/smear.h - SMEAR: a snare's shell rung by noise and smeared across a wet room. Slithery, smeared,
 * sinister; not bright, not plucky. Nobody has heard it: what is said here is what the code does, and the figures in
 * brackets were measured of this code on 2026-12-14 (the lab, and harnesses in the review's manner).
 *
 * The signal, in order:
 *   STRIKE    an envelope: its rise a raised cosine at APPROACH 0 and a gathering cube (u^3: a reverse-like swell) at 1,
 *             3 ms .. 250 ms; its fall a time constant of 110 .. 22 ms as the rise grows (a one-pole knee rounds both
 *             ends). The noise (an LCG) rings the shell only while the strike rises and 8 ms after (the contact), with
 *             the rise itself as a push; both scaled so a slow swell rings the shell about as hard as a hit (rms within
 *             2 dB over APPROACH), and less hard the harder the shell already rings (half at SMEAR_E0): retriggers do
 *             not pile up without end. A 90 Hz high-pass keeps a slow push from being a thump.
 *   SHELL     the sound: six modes of a membrane (Bessel ratios 1, 1.59, 2.14, 2.65, 3.16 and a shell mode at 4.06 over
 *             E3, 164.8 Hz: 165 .. 669 Hz, in LOW BLOW's key), each a rotating complex one-pole (modal synthesis, JOS
 *             PASP), rung through one one-pole (the mallet: DARK, 2.6 kHz .. 460 Hz). Each decays on its own: to 1/e in
 *             140 ms at the lowest, shorter by ratio^(0.4 .. 1.4) as DARK grows (the high modes die first), driven so its
 *             level does not depend on its decay. The shell is the sound: taken out, the whole falls 27 dB. The wires
 *             (the noise through two one-poles and a 160 Hz high-pass, for the fall of the envelope) sit some 27 dB under
 *             it at the defaults and come up as DARK opens [the dry, shell against wires: 10 dB at DARK 0, 27 at the
 *             defaults, 35 at 1].
 *   SLITHER   the modes' pitch: a common walk and each mode's own (smooth random walks, a new aim every 0.1 .. 3 s, two
 *             one-poles; no LFO), up to 150 cents at 1 (by SLITHER^1.5); each strike lands up to 150 cents (by SLITHER)
 *             off, either way, and slides back over 0.25 s as it rings; the kick presses it down up to 40 cents (by
 *             SLITHER) [-17 cents in the 100 ms after a beat at 0.5, against -2 with no kick]. A
 *             rotating resonator keeps its level while its pitch moves. [the lowest mode's pitch, strike by strike:
 *             sd 0 cents at 0, some 20 at 0.5, 57 at 1; the noise re-rolled moves it 0]
 *   SMUDGE    the shell gives way to its smear: the centre's share falls (0.6 .. 0.12) as two chains of four Schroeder
 *             all-passes come up, unequal lengths left and right (4.1 .. 15.3 ms, scaled 0.35 .. 0.6 by SMUDGE, gains
 *             0.4 .. 0.75), fixed (linear reads only so a turned knob glides). [echo density at 20 ms 0.28 .. 0.67;
 *             side against mid -18, -12, -5 dB at 0, 0.5, 1]
 *   ROOM      a four-line feedback delay network (31 .. 54 ms, scaled 0.55 .. 1.4 by ROOM; the loop gain set for a
 *             decay of 0.35 .. 4.2 s where its damping does not reach), mixed by a 4x4 Hadamard, with a one-pole low-pass
 *             in every line (DARK: 4.5 kHz .. 350 Hz, wandering a third of an octave over 20 .. 60 s, raised with the
 *             square root of the decay so a longer room is not a darker one) and a one-pole high-pass at 70 Hz; its
 *             lines' lengths walk 0.5 ms, slowly. [the whole, struck once: T40 x 1.5 some 0.9 s at ROOM 0 and 0.5
 *             (the shell's own ring), 2.7 s at 1, 3.2 s at 1 with DARK 0]
 *   SUCTION   with APPROACH (its cube), once the swell has peaked the shell's sound, the room's return and the room's loop
 *             gain are pulled towards nothing within some 15 ms: the vanish is the voice's own. [APPROACH 1, the whole,
 *             no kick: -6 dB to -20 dB in 22 ms]
 *   DUCK      the kick (smear_kick, or the study's own 122 BPM clock until something calls it) pulls the room's return
 *             down by up to 11 dB and the smudge by 3 (4 ms in, some 160 ms back), closes the room's damping by up to
 *             0.9 of an octave and presses the shell's pitch; the shell's own centre is not ducked, so a strike on a
 *             kick keeps its onset.
 *   OUT       the shell in the centre (mono: a clean low end and a centre to the room); the smudge and the room's lines
 *             taken unequally to each side (L = 0 and 2, R = 1 and minus 3); the side through a second-order (state-
 *             variable) high-pass at 280 Hz. [L/R correlation 0.96 at 63 Hz, 0.98 at 150, 0.53 at 400]
 *   No waveshaping anywhere: the one level-dependent part is the strike's force against the shell's energy, a gain
 *   set once a tick. [a strike's level varies with its noise: sd 2.2 dB over a minute of backbeats, 1.7 dry. 32nd
 *   ratchets at ROOM 1, DARK 0, APPROACH 0 peak -2 dBFS; a retrigger every 128 samples still passes full scale]
 *
 * The study API (studies/README.md); plain C, single precision, no libm, no libc, no malloc; anything slow counted in
 * samples (a control tick every 16), so any block size gives the same audio. Big memory (the lines) from mem. */
#ifndef SMEAR_H
#define SMEAR_H
#include <stdint.h>
#include "p_math.h"
#include "p_rng.h"

#define SMEAR_TITLE "SMEAR"
#define SMEAR_WHAT "A snare's shell rung by noise and smeared across a wet room: its pitch slithers as it rings, it gathers " \
                   "rather than hits, and the room ducks and darkens under the kick."
#define SMEAR_HOW "Six membrane modes in E, rotating resonators rung by struck noise, their pitch on smooth walks; two chains " \
                  "of four all-passes; a four-line feedback network damped inside its loop; the shell in the centre, the room around it."
#define SMEAR_NP 5
#define SMEAR_HAS_TRIGGER 1
#define SMEAR_HAS_DRY 1
#define SMEAR_HAS_2X 1
#define SMEAR_TOP_HZ 9000.0f
#define SMEAR_OPS 270
#define SMEAR_OPS_HOW "strike, contact and suction some 12 (20 while rising), noise 3 + mallet and wires 8 + drive 8, shell " \
                      "6 x 6 (rotation 4, drive 1, sum 1), all-passes 8 x 8 (glide 3, read 3, all-pass 2), room 4 x 12 (glide " \
                      "3, read 3, damping 2, high-pass 2, gains 2) + Hadamard 8 + writes 8, duck and gains 8, out 16 (side " \
                      "high-pass 10), control tick some 750 every 16 samples (the modes' rotations and decays, the room's " \
                      "gains, the walks) = 47 a sample. In instructions, estimated and not counted on the device: the pi32v2 " \
                      "listing (clang -O2 -mcpu=r3) has 1,002 in the per-sample path and 1,776 in the control tick (some 110 a " \
                      "sample), loops among them; with the host's time against the reviewed version's (some 1,100 then) it is " \
                      "some 1,100 .. 1,300 a sample, some 50 M a second. The FM-1's cost is unmeasured"

static const char *const SMEAR_PNAME[SMEAR_NP] = { "smudge", "room", "dark", "slither", "approach" };
static const float SMEAR_PDEF[SMEAR_NP] = { 0.55f, 0.50f, 0.65f, 0.50f, 0.40f };
static const char *const SMEAR_PDOES[SMEAR_NP] = {
    "the shell gives way to its all-passes",
    "the room: tail 0.9 .. 2.7 s",
    "mallet, the modes' decay, wires, loop",
    "the shell's pitch walks and slides",
    "3 ms hit -> 250 ms swell, sucked away",
};

#define SMEAR_TICK 16
#define SMEAR_NA 8                       /* all-passes: 0..3 left, 4..7 right */
#define SMEAR_NF 4                       /* the room's lines */
#define SMEAR_NM 6                       /* the shell's modes */
#define SMEAR_NW (SMEAR_NF + SMEAR_NM + 1)   /* the walks: the room's lines, the modes, the modes' common one */
#define SMEAR_AP_S 0.0102f               /* an all-pass line's length in seconds: 15.29 ms x 0.6 and a margin */
#define SMEAR_FD_S 0.0775f               /* a room line's: 53.9 ms x 1.4 + 0.5 ms and a margin */
#define SMEAR_APN(sr) ((int)((float)(sr) * SMEAR_AP_S) + 4)   /* in float, whatever the caller's type: init and the */
#define SMEAR_FDN(sr) ((int)((float)(sr) * SMEAR_FD_S) + 4)   /* caller's mem must floor alike */
#define SMEAR_MEM(sr) (SMEAR_NA * SMEAR_APN(sr) + SMEAR_NF * SMEAR_FDN(sr))
#define SMEAR_SLEW 0.12f                 /* a delay moves 0.12 of a sample a sample at most: a turned knob glides the
                                          * room (some 2 semitones) and never zips through it */
#define SMEAR_BPM 122u                   /* the study's own kick clock, until smear_kick is called */
#define SMEAR_F0 164.81f                 /* E3 */
#define SMEAR_SMG 0.38f                  /* the smudge's level against the room's */
#define SMEAR_CTR 0.6f                   /* the shell in the centre, beside its smudge */
#define SMEAR_KP 0.0006f                /* the push's weight */
#define SMEAR_E0 1.0f                   /* the shell's energy at which a strike lands at half its force */
#define SMEAR_OUT 0.63f                  /* the whole */

static const float SMEAR_AP_MS[SMEAR_NA] = { 4.13f, 6.71f, 10.37f, 15.29f, 4.79f, 7.43f, 11.61f, 13.97f };
static const float SMEAR_FD_MS[SMEAR_NF] = { 31.3f, 37.9f, 45.7f, 53.9f };
static const float SMEAR_MR[SMEAR_NM] = { 1.0f, 1.594f, 2.136f, 2.653f, 3.156f, 4.06f };   /* the modes' ratios */
static const float SMEAR_MA[SMEAR_NM] = { 1.0f, 0.80f, 0.62f, 0.50f, 0.38f, 0.30f };      /* and their levels */
static const float SMEAR_ML2[SMEAR_NM] = { 0.0f, 0.6726f, 1.0949f, 1.4076f, 1.6581f, 2.0215f };  /* log2 of the ratios */
static const float SMEAR_MO[SMEAR_NM] = { 0.30f, -0.20f, 0.45f, -0.35f, 0.25f, -0.40f };  /* each one's own walk's share */

typedef struct {
    float sr, par[SMEAR_NP], to[SMEAR_NP];
    int dry, clock;
    uint32_t z, ck, ck_per, tick;
    p_rng r;
    /* the strike and the noise */
    float e1, e2, hl, cx, ch;
    int stage;
    float u, du, vel, from, raw, env, fall, kn, ap_sh, ap3, tg, tg_up, tg_fall;
    /* the shell: each mode's state, rotation and drive */
    float mr[SMEAR_NM], mi[SMEAR_NM], mc[SMEAR_NM], ms[SMEAR_NM], mg[SMEAR_NM], bg;
    /* the all-passes and the room */
    float *ab[SMEAR_NA], *fb[SMEAR_NF];
    int an, fn, aw, fw;
    float ad[SMEAR_NA], ado[SMEAR_NA], ag;
    float fd[SMEAR_NF], fdo[SMEAR_NF], fg[SMEAR_NF], flp[SMEAR_NF], fhp[SMEAR_NF], cd, chp, ks;
    /* the walks: a target, two one-poles, ticks left */
    float wt[SMEAR_NW], wa[SMEAR_NW], wb[SMEAR_NW];
    int wn[SMEAR_NW];
    float dw_t, dw_a, dw_b;
    int dw_n;
    float kw, kwr, kwd;
    /* the duck */
    float dkx, dk, dk_fall, dk_a, dk_r;
    /* the side's high-pass (a state-variable filter) and the levels */
    float sv1, sv2, sa1, sa2, sa3;
    int gl_new;
    float ng, nx, nacc, nstep, xg, wg, kp, dh, cdh, eg, smg, ctr, gl, gl_k, ce, ce_k;
} smear_t;

static inline void smear_zero(void *p, uint32_t bytes)
{
    uint8_t *b = (uint8_t *)p;
    uint32_t i;
    for (i = 0; i < bytes; i++)
        *(volatile uint8_t *)&b[i] = 0;
}

/* a one-pole's coefficient for a corner at hz, at this rate */
static inline float smear_decay(float n);
static inline float smear_op(const smear_t *s, float hz)
{
    float w = 6.2831853f * p_clamp(hz / s->sr, 1e-6f, 0.45f);
    return w < 0.125f ? 1.0f - smear_decay(1.0f / w) : 1.0f - p_exp2(-1.4427f * w);   /* low corners by the series */
}

/* e^(-1/n), a fall to 1/e in n steps, for n of some 4 and over: p_exp2's 4th-order polynomial is some 7e-4 off near
 * whole powers, which under a resonator's pole 1 - 1.6e-4 cut its ring from 140 ms to 21 */
static inline float smear_decay(float n)
{
    float d = 1.0f / (n > 2.0f ? n : 2.0f);
    return 1.0f - d * (1.0f - d * (0.5f - d * (1.0f / 6.0f - d * (1.0f / 24.0f))));
}

static inline float smear_tap(const float *b, int len, int w, float d)
{
    float p = (float)w - d, f;
    int i, j;
    if (p < 0.0f)
        p += (float)len;
    i = (int)p;
    if (i >= len)
        i = len - 1;
    f = p - (float)i;
    j = i + 1 >= len ? 0 : i + 1;
    return b[i] + f * (b[j] - b[i]);
}

/* the knobs' meanings, at a control tick, from the smoothed params */
static inline void smear_coefs(smear_t *s)
{
    float smu = s->par[0], room = s->par[1], dark = s->par[2], sl = s->par[3], ap = s->par[4];
    float asc = 0.35f + 0.25f * smu, fsc = 0.55f + 0.85f * room, rt = 0.35f * p_exp2(room * 3.6f);
    float msr = 0.001f * s->sr, fdep = 0.5f * msr, cut, cents, tilt, t0, tr;
    int i;
    s->ag = 0.4f + 0.35f * smu;
    s->kw = 1.0f - smear_decay(0.35f * s->sr / ((float)SMEAR_TICK * (1.0f + 3.0f * sl)));   /* the walks: 0.35 .. 0.09 s */
    for (i = 0; i < SMEAR_NA; i++)
        s->ado[i] = p_clamp(SMEAR_AP_MS[i] * asc * msr, 2.0f, (float)(s->an - 3));
    for (i = 0; i < SMEAR_NF; i++) {
        s->fdo[i] = p_clamp(SMEAR_FD_MS[i] * fsc * msr + fdep * 0.5f * (1.0f + s->wb[i]), 2.0f, (float)(s->fn - 3));
        s->fg[i] = p_exp2(-9.9658f * s->fd[i] / (rt * s->sr));
    }
    /* the loop's damping: DARK's corner, raised with the square root of the decay (a longer room keeps its tilt) */
    cut = 4500.0f * p_exp2(-dark * 3.7f + 0.33f * s->dw_b - 0.9f * s->dk) * p_sqrt(rt * (1.0f / 1.2f));
    s->cd = smear_op(s, cut);
    s->cx = smear_op(s, 2600.0f * p_exp2(-dark * 2.5f));
    /* the shell: each mode's pitch from the walks and the kick, its decay from DARK */
    tilt = 0.4f + 1.0f * dark;
    t0 = 0.14f * s->sr;
    for (i = 0; i < SMEAR_NM; i++) {
        float f, rr, w, w2;
        cents = 150.0f * sl * p_sqrt(sl) * (0.6f * s->wb[SMEAR_NF + SMEAR_NM] + SMEAR_MO[i] * s->wb[SMEAR_NF + i] * 1.4f)
              + 150.0f * sl * s->gl - 40.0f * sl * s->dk;
        f = SMEAR_F0 * SMEAR_MR[i] * p_exp2(cents * (1.0f / 1200.0f));
        /* to 1/e in t0 / ratio^tilt samples: r = 2^(-1.4427 / that) */
        rr = smear_decay(t0 * p_exp2(-tilt * SMEAR_ML2[i]));
        /* the rotation, by series (the angle is under 0.1 of a radian): p_sin's cosine is 1.6e-4 short near a quarter
         * turn, which shortens a long ring as much as its decay does */
        w = 6.2831853f * p_clamp(f / s->sr, 0.0f, 0.03f);
        w2 = w * w;
        s->mc[i] = rr * (1.0f - w2 * (0.5f - w2 * (1.0f / 24.0f - w2 * (1.0f / 720.0f))));
        s->ms[i] = rr * w * (1.0f - w2 * (1.0f / 6.0f - w2 * (1.0f / 120.0f)));
        /* driven by noise its level is (drive)^2 / (1 - r^2): the drive holds it whatever its decay */
        s->mg[i] = SMEAR_MA[i] * p_sqrt((1.0f - rr * rr) * (44100.0f / s->sr));   /* and the same at any rate */
    }
    /* the rise, 3 .. 250 ms; the shell is rung by the noise for as long as it rises (and 8 ms after), so the noise is
     * scaled by the square root of that time: a slow swell rings the shell no harder than a hit */
    tr = 0.003f * p_exp2(ap * 6.38f);
    s->du = 1.0f / (tr * s->sr);
    s->xg = p_sqrt(0.009f / (tr * (0.375f - 0.232f * ap) + 0.004f)) * (1.0f + 0.3f * (2.0f * ap - 1.0f) * (2.0f * ap - 1.0f));
    s->kp = SMEAR_KP * s->sr * (1.0f + 0.3f * (2.0f * ap - 1.0f) * (2.0f * ap - 1.0f));   /* the push: the envelope's slope a second */
    s->fall = 1.0f - 1.0f / (0.110f * p_exp2(-ap * 2.32f) * s->sr);
    s->ap_sh = ap;
    s->ap3 = ap * ap * ap;
    s->wg = 0.05f + 0.35f * (1.0f - dark) * (1.0f - dark);   /* the wires come in as DARK opens */
    s->smg = SMEAR_SMG * (0.5f + 1.4f * smu);   /* SMUDGE: the shell gives way to its smear */
    s->ctr = SMEAR_CTR * (1.0f - 0.8f * smu);
}

static inline void smear_set(smear_t *s, int p, float v)
{
    if (p < 0 || p >= SMEAR_NP)
        return;
    s->to[p] = p_clamp(v, 0.0f, 1.0f);
}

/* a walk's next aim: the room's lines every 2 .. 12 s, the shell's 0.5 .. 3 s at SLITHER 0 and 0.1 .. 0.6 s at 1 */
static inline void smear_walk_new(smear_t *s, int i)
{
    float sp = i < SMEAR_NF ? 0.25f : 1.0f + 4.0f * s->par[3];
    s->wt[i] = 2.0f * p_rndf(&s->r) - 1.0f;
    s->wn[i] = 1 + (int)((0.5f + 2.5f * p_rndf(&s->r)) * s->sr / (sp * (float)SMEAR_TICK));
}

static inline void smear_init_sr(smear_t *s, uint32_t seed, float *mem, float sr)
{
    int i;
    float g;
    uint32_t ph;
    smear_zero(s, (uint32_t)sizeof *s);
    s->sr = sr;
    p_rng_seed(&s->r, seed * 2654435761u + 0x5EA2u);
    s->z = seed * 747796405u + 2891336453u;
    s->an = SMEAR_APN(sr);
    s->fn = SMEAR_FDN(sr);
    for (i = 0; i < SMEAR_NA; i++)
        s->ab[i] = mem + i * s->an;
    for (i = 0; i < SMEAR_NF; i++)
        s->fb[i] = mem + SMEAR_NA * s->an + i * s->fn;
    for (i = 0; i < SMEAR_NP; i++)
        s->par[i] = s->to[i] = SMEAR_PDEF[i];
    for (i = 0; i < SMEAR_NW; i++) {
        smear_walk_new(s, i);
        s->wa[i] = s->wb[i] = s->wt[i];
    }
    s->dw_t = s->dw_a = s->dw_b = 0.0f;
    s->dw_n = 1;
    s->kwr = 1.0f - smear_decay(1.5f * sr / (float)SMEAR_TICK);   /* the room's walks: 1.5 s */
    s->ce_k = smear_decay(0.008f * sr);                           /* the contact lets go in 8 ms */
    s->gl_k = smear_decay(0.25f * sr / (float)SMEAR_TICK);      /* a strike's slide: 0.25 s */
    s->kwd = 1.0f - smear_decay(6.0f * sr / (float)SMEAR_TICK);    /* the damping's: 6 s */
    s->ks = smear_op(s, 300.0f);                          /* a delay's glide between ticks */
    s->ng = 2.2f;
    s->nstep = 44100.0f / sr;
    s->nacc = 1.0f;                       /* a value on the first sample */
    s->ch = smear_op(s, 160.0f);
    s->cdh = smear_op(s, 90.0f);
    s->chp = smear_op(s, 70.0f);
    s->kn = smear_op(s, 110.0f);                                           /* the envelope's knee, some 1.5 ms */
    s->tg_up = 1.0f - smear_decay(0.005f * sr);                   /* suction lets go in 5 ms */
    s->tg_fall = smear_decay(0.015f * sr);                        /* and takes hold in 15 */
    s->dk_fall = 1.0f - 1.0f / (0.160f * sr);
    s->dk_a = smear_op(s, 40.0f);
    s->dk_r = smear_op(s, 8.0f);
    s->bg = 0.8f;
    s->eg = 1.0f;
    /* the side's high-pass: a state-variable filter at 280 Hz, Q 0.707 (g = tan(pi f / sr)) */
    ph = p_inc(280.0f / (2.0f * sr) * P_TURN);
    g = p_sin(ph) / p_sin(ph + 1073741824u);
    s->sa1 = 1.0f / (1.0f + g * (g + 1.4142136f));
    s->sa2 = g * s->sa1;
    s->sa3 = g * s->sa2;
    s->stage = 0;
    s->clock = 1;
    s->ck_per = (uint32_t)(sr + 0.5f) * 60u;
    s->ck = s->ck_per;                   /* the clock's first kick on the first sample, as the lab's */
    s->tick = 0;
    s->dry = 0;
    smear_coefs(s);
    for (i = 0; i < SMEAR_NA; i++)
        s->ad[i] = s->ado[i];
    for (i = 0; i < SMEAR_NF; i++)
        s->fd[i] = s->fdo[i];
    smear_coefs(s);
}

static inline void smear_init(smear_t *s, uint32_t seed, float *mem) { smear_init_sr(s, seed, mem, 44100.0f); }

/* strike: the rise starts from wherever the envelope stands, so a strike into a ringing tail never clicks */
static inline void smear_trigger(smear_t *s, float vel)
{
    s->vel = p_clamp(vel, 0.0f, 1.0f);
    s->from = s->raw;
    s->u = 0.0f;
    s->stage = 1;
    s->gl_new = 1;                       /* its slide is drawn in the render: the rng is the render's alone */
}

/* the kick, from a sketch: the study's own clock stops for good */
static inline void smear_kick(smear_t *s, float vel)
{
    s->clock = 0;
    if (vel > s->dkx)
        s->dkx = p_clamp(vel, 0.0f, 1.0f);
}

static inline void smear_dry(smear_t *s, int on) { s->dry = on ? 1 : 0; }

/* one chain of four all-passes */
static inline float smear_chain(smear_t *s, int o, float x)
{
    int i;
    for (i = o; i < o + 4; i++) {
        float d, v;
        s->ad[i] += p_clamp(s->ks * (s->ado[i] - s->ad[i]), -SMEAR_SLEW, SMEAR_SLEW);
        d = smear_tap(s->ab[i], s->an, s->aw, s->ad[i]);
        v = x + s->ag * d;
        s->ab[i][s->aw] = p_tidy(v);
        x = d - s->ag * v;
    }
    return x;
}

static inline void smear_render(smear_t *s, float *lr, uint32_t n)
{
    uint32_t k;
    int i;
    for (k = 0; k < n; k++) {
        float x, ex, body, wires, drive, pe, l, r, q, gr, gs, h[SMEAR_NF], a0, a1, c0, c1;
        if (s->tick == 0) {
            float gp = 1.0f - p_exp2(-9.0647f * 60.0f * SMEAR_TICK / s->sr);
            for (i = 0; i < SMEAR_NP; i++)
                s->par[i] += gp * (s->to[i] - s->par[i]);
            for (i = 0; i < SMEAR_NW; i++) {
                float kw = i < SMEAR_NF ? s->kwr : s->kw;
                if (--s->wn[i] <= 0)
                    smear_walk_new(s, i);
                s->wa[i] += kw * (s->wt[i] - s->wa[i]);
                s->wb[i] += kw * (s->wa[i] - s->wb[i]);
            }
            if (--s->dw_n <= 0) {
                s->dw_t = 2.0f * p_rndf(&s->r) - 1.0f;
                s->dw_n = 1 + (int)((20.0f + 40.0f * p_rndf(&s->r)) * s->sr / (float)SMEAR_TICK);
            }
            s->gl = p_tidy(s->gl * s->gl_k);
            s->dw_a += s->kwd * (s->dw_t - s->dw_a);
            s->dw_b += s->kwd * (s->dw_a - s->dw_b);
            smear_coefs(s);
            {                            /* a shell already ringing hard takes a strike less well: a struck membrane, not a
                                          * sum that grows with every retrigger */
                float em = 0.0f;
                for (i = 0; i < SMEAR_NM; i++)
                    em += s->mr[i] * s->mr[i] + s->mi[i] * s->mi[i];
                s->eg = 1.0f / (1.0f + em * (1.0f / SMEAR_E0));
            }
        }
        s->tick = s->tick + 1 >= SMEAR_TICK ? 0 : s->tick + 1;
        if (s->clock) {                  /* the lab's kick, counted: every beat at 122 */
            if (s->ck >= s->ck_per) {
                s->ck -= s->ck_per;
                s->dkx = 1.0f;
            }
            s->ck += SMEAR_BPM;
        }
        if (s->gl_new) {                 /* each strike lands off its pitch, either way, and slides back as it rings */
            s->gl = 2.0f * p_rndf(&s->r) - 1.0f;
            s->gl_new = 0;
        }
        /* the strike's envelope, and the suction's hold on what rings after it */
        if (s->stage == 1) {
            float u = s->u, c = p_sin(p_inc(u * 2147483648.0f) + 1073741824u), sh;
            sh = (1.0f - s->ap_sh) * (0.5f - 0.5f * c) + s->ap_sh * u * u * u;
            s->raw = s->from + (s->vel - s->from) * sh;
            s->u += s->du;
            if (s->u >= 1.0f)
                s->stage = 2, s->raw = s->vel;
            s->tg += s->tg_up * (1.0f - s->tg);
        } else {
            if (s->stage == 2) {
                s->raw = p_tidy(s->raw * s->fall);
                if (s->raw < 1e-6f)
                    s->stage = 0, s->raw = 0.0f;
            }
            s->tg = p_tidy(s->tg * s->tg_fall);
        }
        pe = s->env;
        s->env = p_tidy(s->env + s->kn * (s->raw - s->env));
        s->ce = s->stage == 1 ? s->env : p_tidy(s->ce * s->ce_k);   /* the contact: the noise rings the shell while it rises, then lets it ring free */
        q = 1.0f - s->ap3 * (1.0f - s->tg);
        /* the noise: through one one-pole (the mallet's) into the shell; through two and a high-pass (the wires') beside it */
        s->nacc += s->nstep;             /* the noise steps 44100 times a second at any rate: the 2x render hears the */
        if (s->nacc >= 1.0f) {           /* same noise, so the shell it rings is the same (held between, at 88.2 kHz) */
            s->nacc -= 1.0f;
            s->nx = s->ng * p_noise(&s->z);
        }
        x = s->nx;
        s->e1 += s->cx * (x - s->e1);
        s->e2 += s->cx * (s->e1 - s->e2);
        s->hl += s->ch * (s->e2 - s->hl);
        wires = s->env * (s->e2 - s->hl);
        drive = s->eg * (s->xg * s->ce * s->e1 + s->kp * (s->env - pe));   /* the noise, and the rise itself: a mallet's push */
        s->dh = p_tidy(s->dh + s->cdh * (drive - s->dh));         /* high-passed at 90 Hz: a slow push is no thump */
        drive -= s->dh;
        /* the shell: rotating resonators */
        body = 0.0f;
        for (i = 0; i < SMEAR_NM; i++) {
            float mr = s->mr[i], mi = s->mi[i];
            s->mr[i] = p_tidy(s->mc[i] * mr - s->ms[i] * mi + s->mg[i] * drive);
            s->mi[i] = p_tidy(s->ms[i] * mr + s->mc[i] * mi);
            body += s->mi[i];
        }
        ex = q * s->bg * body + s->wg * wires;
        if (s->dry) {
            lr[2 * k] += 0.3f * ex;      /* the shell and the wires alone, centred: under full scale at every knob */
            lr[2 * k + 1] += 0.3f * ex;
            continue;
        }
        /* the smudge: two chains of all-passes, unequal */
        l = smear_chain(s, 0, ex);
        r = smear_chain(s, 4, ex);
        s->aw = s->aw + 1 >= s->an ? 0 : s->aw + 1;
        /* the room: four damped lines, a Hadamard; suction pulls its loop down too */
        for (i = 0; i < SMEAR_NF; i++) {
            float y;
            s->fd[i] += p_clamp(s->ks * (s->fdo[i] - s->fd[i]), -SMEAR_SLEW, SMEAR_SLEW);
            y = smear_tap(s->fb[i], s->fn, s->fw, s->fd[i]);
            s->flp[i] = p_tidy(s->flp[i] + s->cd * (y - s->flp[i]));
            s->fhp[i] = p_tidy(s->fhp[i] + s->chp * (s->flp[i] - s->fhp[i]));
            h[i] = q * s->fg[i] * (s->flp[i] - s->fhp[i]);
        }
        a0 = h[0] + h[1];
        a1 = h[0] - h[1];
        c0 = h[2] + h[3];
        c1 = h[2] - h[3];
        s->fb[0][s->fw] = p_tidy(0.5f * (a0 + c0) + 0.5f * l);
        s->fb[1][s->fw] = p_tidy(0.5f * (a1 + c1) + 0.5f * r);
        s->fb[2][s->fw] = p_tidy(0.5f * (a0 - c0) - 0.5f * l);
        s->fb[3][s->fw] = p_tidy(0.5f * (a1 - c1) + 0.5f * r);
        s->fw = s->fw + 1 >= s->fn ? 0 : s->fw + 1;
        /* the duck: the kick pulls the room down (the smudge a little), and (at the tick) the room darker */
        s->dkx = p_tidy(s->dkx * s->dk_fall);
        s->dk = p_tidy(s->dk + (s->dkx > s->dk ? s->dk_a : s->dk_r) * (s->dkx - s->dk));
        gr = 0.55f * q * (1.0f - 0.72f * s->dk);
        gs = s->smg * (1.0f - 0.3f * s->dk);
        l = gs * l + gr * (h[0] + 0.62f * h[2]);
        r = gs * r + gr * (h[1] - 0.62f * h[3]);
        {                                /* the side through a second-order high-pass at 280 Hz: the low end is the centre */
            float m = 0.5f * (l + r), sd = 0.5f * (l - r), v1, v2, v3;
            v3 = sd - s->sv2;
            v1 = s->sa1 * s->sv1 + s->sa2 * v3;
            v2 = s->sv2 + s->sa2 * s->sv1 + s->sa3 * v3;
            s->sv1 = p_tidy(2.0f * v1 - s->sv1);
            s->sv2 = p_tidy(2.0f * v2 - s->sv2);
            sd = sd - 1.4142136f * v1 - v2;
            m += s->ctr * ex;
            lr[2 * k] += SMEAR_OUT * (m + sd);
            lr[2 * k + 1] += SMEAR_OUT * (m - sd);
        }
    }
}

#endif
