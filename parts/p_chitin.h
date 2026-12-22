/* SPDX-License-Identifier: MPL-2.0 */
/* parts/p_chitin.h - CHITIN, a voice: something alive in the walls. Self-contained (parts/p_math.h, p_rng.h,
 * p_filter.h), header-only, plain C under the device's rules: no libm, no libc, no malloc, no double, no stack arrays;
 * the same seed and knobs give the same audio at any block size. Its big memory is the caller's (CHITIN_MEM_FLOATS, in
 * the pool).
 *
 * Organic menace through inorganic synthesis (Evan, 2026-12-14: the bugs of Nausicaa singing "here is the song of our
 * people and you're fucked"). What it is, in mechanisms:
 *   LIMBS     up to six, each a pulse-coupled oscillator on an integer phase (Mirollo and Strogatz, 1990: the method is
 *             published, nothing copied). When a limb's phase comes round it walks: a burst of clicks spaced by its own
 *             uneven gait (four ratios drawn once: its legs). A limb that fires pushes the others' phases on by SWARM
 *             times a slow BREATH, so for a while they fall into step and fire together, then the breath lets go and
 *             their own rates and a little jitter scatter them. The breath has its own stream: each cycle its own
 *             length (15 .. 37 s) and depth, never one clock. The groove's 16th lines push them a little (the off-beat
 *             8th harder), and while the breath holds a limb whose cycle came round may wait for the next line: now and
 *             then the creature lands on the beat, then it scatters.
 *   A CLICK   a dry edge (a fraction of a millisecond of noise, low-passed by SHELL), which strikes two narrow resonators
 *             (the wet interior: their centres slide slowly and independently, a second resonator at an inharmonic ratio
 *             of the first) and, under them, an inharmonic FM chirp (the shell: a modulator at 1.41..3.87 of the
 *             carrier, its index falling with its envelope and held where its sidebands stay under 15 kHz, its pitch
 *             gliding down, or a little up when it is threatening).
 *   THE RASP  stridulation: grains of the creature's own interior (a 93 ms history) read back at an irregular rate,
 *             with a little noise, into a comb whose length slides: a creak at a slow CRAWL, a rattle at a fast one,
 *             a grind when THREAT is up. It follows the end of a burst, by chance.
 *   SPEECH    THREAT makes the limbs speak a statement: a short figure of clicks with its own gaps and stresses, its
 *             pitch wandering a few semitones and turning back (never a climbing line), the same one repeated until it
 *             is redrawn a few uses later, when nobody is in the middle of it. Limbs in step speak it together.
 *   DISTANCE  PRESENCE brings it near: louder, the edges open (the low-pass from 0.9 to 16 kHz), wide, the limbs
 *             spread apart; far, it is dark, quiet, narrow and mostly the smear of two all-passes a side.
 *             Always high-passed (12 dB an octave at 180 Hz, and a one-pole at 150): it stays out of the sub.
 *   THE LEASH (Evan, 2026-12-14, of the above: "an angry gnome twisting a balloon animal over a kickdrum with like, no
 *             musical relation to the kick"; measured, its clicks fell on the 16ths by chance, 8 %, its pitches on E's
 *             places by chance, and nothing in it came round on a bar). LEASH 0 is the creature as he heard it, to the
 *             sample. Turned up:
 *             - a FIGURE takes over from the free walks: a cell of two bars of 32nds (swung as the host's 16ths are), never on
 *               a kick or the 32nd after it; each speaking beat has a shape of its own (the off-beat 8th, the 'a' into the
 *               next kick, the 'e' after the recoil, the 32nds between the 16ths), some three clicks at the default, each
 *               with a loudness and a lateness (up to 4 ms behind the line) kept for the figure, the stress on the line. A
 *               statement of a beat or more holds a place and leaps now and then, and comes home (the root or its octave)
 *               on its last click, heard whenever any of it is; the second bar is a variation of the first (a click
 *               dropped, one moved, a place bent). It comes round every two bars and one heard thing changes each time
 *               (a click moved, a place bent, a click dropped, a joint), a stray going home (always when three have
 *               strayed); a new one every 24 to 46 bars, walked to over eight cells, not cut in. THREAT and CRAWL say how
 *               much of it sounds (slots by their thresholds, in one order) and CRAWL its joints (on the 32nds, or a 64th
 *               rattle for more of the slots from 0.3 to 0.7; a rattle stops a 64th clear of the kick);
 *             - the free walks give way (a walk is skipped by LEASH's chance) and a free click waits for the next 32nd line
 *               (by the same chance);
 *             - the PLACES: the interior, the second resonator, the chirp's carrier (an octave under) and the rasp's comb on
 *               E, F, G or A# (the root, the minor second, the minor third, the tritone over the sub's E), pulled by
 *               1 - (1 - LEASH)^3 of the way (three quarters at 0.35, all but 3 % at 0.7); a high register pulled down (above E6, half back at 1). The chirp starts
 *               where the last one went and arrives (a bend between places); the inharmonic FM is grit on it, its index
 *               cut by 0.6; the comb holds its place through a grind and arrives in some 3 ms, where it slid through
 *               every pitch between;
 *             - the KICK: its level dips from each kick (down rdep x LEASH, 0.85 unless the host says, back over 40 ms),
 *               and a grind runs to the next kick and stops there;
 *             - its level up (1 + mkup x LEASH; mkup 1 unless the host says): it is sparser. LOW BLOW sets both to 0;
 *             - a feral limb held for a 16th line lands on the swung one.
 *             Its draws are its own two streams: the per-click chances, drawn only above 0, and the figure's, which turns
 *             at every cell whatever the leash (it never sounds at 0), so the figure is where it would be when it is turned.
 * Feral, not a melody (no scale, the resonators ring for milliseconds), not a drone (nothing sustains between clicks), not a
 * distortion: a leveller that hears 0.7 ms ahead holds its peaks under the ceiling's knee, so its gain moves and its
 * waves are not bent (CHITIN is that 0.7 ms late). Nobody has heard it: what is said here is what the code does.
 *
 * The knobs (chitin_set, 0..1; all heard at once, smoothed where a jump would click):
 *   SHELL     soft tissue -> a hard, brittle exoskeleton: the resonators from 280..740 Hz up some 3.6 octaves, their Q
 *             5 -> 50, the edge's low-pass 1.5 -> 13.7 kHz and shorter, the FM index 0.6 -> 3, the comb shorter and
 *             ringing more
 *   CRAWL     slow, deliberate articulation (a click, a pause, a creak) -> skittering: the limbs' cycle 1.4 s -> 0.2 s,
 *             the gap in a burst 160 ms -> 13 ms, more clicks a burst, the gait more even, the rasp 35 -> some 400
 *             grains a second, fewer creaks
 *   SWARM     one organism -> a collective intelligence: the limbs fade in one by one (one at 0, two from 0.2, three
 *             from 0.4, six at 1), spread apart, and the coupling that pulls them into step (and onto the 16ths) grows
 *   THREAT    indifferent -> hostile, in what it does, not where it is: sparse (a fifth of the bursts rest at 0) ->
 *             dense, falling chirps -> a little rising, a statement spoken and repeated, longer grinding rasps
 *   PRESENCE  0 gone in the dark .. 1 right here (the host moves it)
 *   LEASH     feral (0, as it was, the default if a host never sets it) -> in the groove, on E, repeating (1): above
 *
 * The clock: chitin_render takes the groove's 16th as samples a 16th (len16), how late an odd 16th is (swing, samples;
 * held under half a 16th), how far into the current 16th the buffer's first frame is (pos16, 0..len16-1) and which 16th
 * of a two-bar cell that is (step32, 0..31, or -1; the kick is taken to be on every beat, step32 & 3 == 0). Pass the
 * straight grid, as it stands at that first frame: under a swing, the 16th whose odd ones are delayed is still the one
 * that began on the grid. LOW BLOW, whose clock starts a 16th where c->n is 0 and counts it in c->g after: pos16 c->n,
 * step32 c->n == 0 ? (c->g + 1) & 31 : c->g & 31 (and 0, 0 before its first sample, c->g 0xFFFFFFFF). The bar's parity
 * is the host's (a host that skips rendering while CHITIN is gone keeps it right). A wrong step32 at a block's edge is a
 * different sound at another block size. At LEASH 0 a limb held for the line lands on the straight 16th, some 15 ms
 * ahead of a swung odd one; leashed, every line is swung. len16 0: no clock, the limbs run free and the figure is silent. */
#ifndef CHITIN_H
#define CHITIN_H
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define CHITIN_NL 6                      /* limbs */
#define CHITIN_HIST 4096u                /* the interior's history, for the rasp's grains: 93 ms (a power of two) */
#define CHITIN_COMB 1024u                /* the rasp's comb: up to 23 ms (a power of two) */
#define CHITIN_AP0 347u                  /* the distance's all-passes, two a side */
#define CHITIN_AP1 557u
#define CHITIN_AP2 401u
#define CHITIN_AP3 613u
#define CHITIN_MEM_FLOATS (CHITIN_HIST + CHITIN_COMB + CHITIN_AP0 + CHITIN_AP1 + CHITIN_AP2 + CHITIN_AP3)   /* 7038 */
#define CHITIN_CT 32u                    /* the control tick, samples */
#define CHITIN_OUT 1.1f                  /* its level */
#ifndef CHITIN_CEIL
#define CHITIN_CEIL 0.36f                /* its ceiling: -8.9 dBFS at the most */
#endif
#ifndef CHITIN_LEV
#define CHITIN_LEV (0.65f * CHITIN_CEIL) /* the leveller holds its peaks here, under the knee */
#endif
#define CHITIN_KNEE (0.7f * CHITIN_CEIL)
#define CHITIN_LA 32u                    /* the leveller's look ahead, samples (CHITIN is that much late: 0.7 ms) */
#ifndef CHITIN_RASP
#define CHITIN_RASP 1.5f                 /* the rasp's level (its grains are of the quiet interior; its comb rings: some 30 dB
                                          * from peak to body) */
#endif
#define CHITIN_FM_TOP 15000.0f           /* the shell's FM keeps its sidebands under this (no fold-back over 22 kHz) */
#define CHITIN_IN 1.6f                   /* the wet interior, against the edge */
#define CHITIN_FM 0.4f                   /* the shell's chirp (it was the most of the sound: -8 dB, the interior +4) */
#define CHITIN_EV 64u                    /* the clicks remembered, for a screen or a measure */

#define CHITIN_FS 64                     /* the figure's slots: two bars of 32nds */
#define CHITIN_E1 41.2034f               /* E1, the sub's: every place of the leash is counted in octaves above it */

enum { CHITIN_SHELL, CHITIN_CRAWL, CHITIN_SWARM, CHITIN_THREAT, CHITIN_PRESENCE, CHITIN_LEASH, CHITIN_NK };

typedef struct {
    /* its walk */
    uint32_t ph, inc;                    /* its cycle: a burst begins when ph comes round */
    float rate;                          /* against the others' (0.82 .. 1.22), drawn once */
    float gait[4];                       /* its legs' uneven spacing, drawn once */
    int left, j, speak, hold;            /* clicks left in the burst; the next one's index; the burst is the statement;
                                          * its cycle came round and it waits for the next 16th line */
    uint32_t wait;                       /* samples to the next click */
    float gap;                           /* this burst's mean gap, samples */
    /* the click: the edge */
    float ce, cd, elk;
    p_op elp;
    /* the interior: two narrow resonators */
    p_svf_k rk[2];
    p_svf rs[2];
    float rbase, rrat, hz, pm, rg, rk0, rk1;   /* base Hz at SHELL 0; the second's ratio; the first's Hz now; pitch
                                          * this click; the interior's gain; the two resonators' 1/Q (unity at the peak) */
    uint32_t sph[2], sinc[2];            /* their slides */
    uint32_t live;                       /* samples in which anything of it may still ring */
    /* the shell: an FM chirp */
    uint32_t cph, mph;
    float fhz, fglide, mrat, fe, fe0, fd, fidx;
    /* where it is */
    float home, gl, gr, g, g_t, sg;      /* sg: a hard shell's thinner click given back some level */
    /* the leash (none of it is read at LEASH 0) */
    float ob, orr;                       /* rbase and rrat in octaves (above E1; of a ratio) */
    int fig, facc, fend, qh;             /* this burst is the figure's; its click is stressed; it ends a statement; a
                                          * click held for the next 32nd line */
    float fo;                            /* the figure's place for this burst, in octaves above E1 */
    float ftg, fka, fprev;               /* the chirp's place, how fast it gets there, the place it last went to */
    float fv;                            /* the figure's loudness for this burst */
} chitin_limb;

/* a slot of the figure: its threshold, its joint draw, its place (0..5), its flags (bit 0 stress, bit 1 a statement's
 * end, bits 4..6 the statement: its limb), its loudness (/255) and how late it is (samples) */
typedef struct {
    float th, jn;
    uint8_t pl, fl, ve, of;
} chitin_slot;

typedef struct {
    float knob[CHITIN_NK];
    p_rng d;                             /* decisions: bursts, statements, rasps, grains */
    uint32_t z;                          /* the noise */
    uint32_t t, ct;                      /* samples since init; samples to the next control tick */
    uint32_t pos, len16;                 /* the groove: samples into this 16th, and a 16th */
    int step;
    chitin_limb L[CHITIN_NL];
    uint32_t fire;                       /* limbs whose cycle came round this sample */
    /* the breath: how much the limbs pull each other into step */
    p_rng br;                            /* its own stream */
    uint32_t bph, binc;
    float breath, bdepth, eps;
    /* the statement */
    int st_n, st_uses;
    float st_gap[8], st_pit[8];
    /* the rasp */
    float ra_env, ra_rate, ra_gl, ra_gr;
    uint32_t ra_left, ra_next;
    uint32_t gr_pos, gr_len, gr_i;
    float gr_amp;
    float cdel, cdel_t, cfb;
    p_op cdamp, ralp;                    /* the comb's loop damping; the grains' low-pass, by SHELL */
    float rak;
    /* the memory */
    float *hist, *comb, *ap[4];
    uint32_t hw, cw, apw[4], apn[4];
    /* distance */
    float near, gain, lpk, wet, width;
    float dcomp, dcomp_t, racomp;        /* the limbs' level held as they grow dense; the comb's as it rings more */
    p_op lp[4];
    p_svf_k hpk;
    p_svf hp[2];
    p_op hp1[2];
    float hp1k, lev, lev_a, lev_r;       /* the leveller: its envelope, attack and release */
    float la[2][CHITIN_LA];              /* the sound as the leveller hears it ahead */
    uint32_t law;
    /* the leash: the figure (two bars of 32nds, a threshold, a place and a flag a slot, and the home it strays from),
     * its own streams, the swing, the recoil from the kick */
    p_rng fz, lq;                        /* the figure's draws; the leash's per-click decisions (drawn only above 0) */
    uint32_t swing;
    int qline, fslot;                    /* this sample is a 32nd line the leash lands on; and which slot (or -1) */
    chitin_slot fs[CHITIN_FS], hs[CHITIN_FS];   /* the figure as it plays, and the home it strays from (or walks to) */
    int f_cells, f_new, f_walk;          /* cells since the home was drawn; when it is drawn again; cells left to walk */
    float rc, rcd, rdep, mkup;           /* the recoil after each kick, its fall, how deep at LEASH 1; the level given
                                          * back at LEASH 1 (both a host's to set: 0.85, 1: twice the level) */
    /* what it did */
    uint32_t ev_n, ev_t[CHITIN_EV];
    uint8_t ev_l[CHITIN_EV], ev_j[CHITIN_EV];   /* which limb; which click of its burst (0: the first) */
    uint32_t rasps, clicks[CHITIN_NL];
} chitin;

static inline void chitin_zero(void *p, uint32_t bytes)   /* a volatile store: a plain loop becomes memset */
{
    uint8_t *b = (uint8_t *)p;
    uint32_t i;
    for (i = 0; i < bytes; i++)
        *(volatile uint8_t *)&b[i] = 0;
}

static inline float chitin_r(chitin *c) { return p_rndf(&c->d); }

/* ---------------------------------------------------------------------------------------------------- the leash --- */
/* log2 without libm: the exponent's bits, and the mantissa's natural log by a 4th-order polynomial over ln 2 (some 1e-4 of an
 * octave off), x > 0 */
static inline float chitin_log2(float x)
{
    union { float f; uint32_t u; } v;
    float m;
    int e;
    v.f = x > 1e-30f ? x : 1e-30f;
    e = (int)((v.u >> 23) & 255u) - 127;
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;
    m = v.f;
    return (float)e + 1.4426950f * (-1.7417939f + (2.8212026f + (-1.4699568f + (0.44717955f - 0.056570851f * m) * m) * m) * m);
}

/* the places, in semitones over E: the root, the minor second, the minor third, the tritone, and an octave of the first two
 * (E Phrygian's darkest corners against the sub) */
static const float CHITIN_PL[6] = { 0.0f, 1.0f, 3.0f, 6.0f, 12.0f, 13.0f };

/* o octaves above E1 to the nearest place (E, F, G, A#, in any octave) */
static inline float chitin_snap(float o)
{
    static const float S[5] = { 0.0f, 1.0f / 12.0f, 3.0f / 12.0f, 6.0f / 12.0f, 1.0f };
    float f, best = 0.0f, bd = 2.0f;
    int n, i;
    if (o < 0.0f)
        o = 0.0f;
    n = (int)o;
    f = o - (float)n;
    for (i = 0; i < 5; i++) {
        float d = f > S[i] ? f - S[i] : S[i] - f;
        if (d < bd) {
            bd = d;
            best = S[i];
        }
    }
    return (float)n + best;
}

/* how far the leash has pulled a pitch onto its place: 1 - (1 - LEASH)^3 (three quarters at 0.35, 97 % at 0.7), so the
 * upper half of the knob is in the key while its time is still partly free; a straight blend sat between the places */
static inline float chitin_pa(float lk) { float u = 1.0f - lk; return 1.0f - u * u * u; }

/* the leash pulls a high register down: above E6 (5 octaves over E1) half of the way back, at LEASH 1 */
static inline float chitin_pull(float o, float lk) { return o > 5.0f ? o - lk * 0.5f * (o - 5.0f) : o; }

/* the octave whose E the figure stands on for limb l: under its centre (SHELL's), pulled down by the leash */
static inline float chitin_ereg(const chitin *c, const chitin_limb *l, float lk)
{
    float oc = chitin_pull(l->ob + 3.6f * c->knob[CHITIN_SHELL], lk) - 0.3f;
    return (float)(int)(oc > 0.0f ? oc : 0.0f);
}

/* the resonator's Hz under the leash: a figure's click stands on its place (wandering with the slide by what is left of the
 * leash); anything else is pulled from where it was toward the nearest place */
static inline float chitin_lhz(const chitin_limb *l, float hzf, float lk)
{
    float o, a = chitin_pa(lk);
    if (l->fig)
        o = l->fo + (1.0f - a) * 0.45f * p_sin(l->sph[0]);
    else {
        float of = chitin_log2(hzf * (1.0f / CHITIN_E1));
        o = of + a * (chitin_snap(chitin_pull(of, lk)) - of);
    }
    return p_clamp(CHITIN_E1 * p_exp2(o), 120.0f, 12000.0f);
}

/* the second resonator under the leash: from its inharmonic ratio over the first toward the place nearest to it (a place
 * itself, so the pair is two of E, F, G, A#: never the same one) */
static inline float chitin_lh1(const chitin_limb *l, float hz, float lk)
{
    float a = chitin_pa(lk), o1 = chitin_log2(hz * (1.0f / CHITIN_E1)), o = o1 + l->orr + 0.3f * p_sin(l->sph[1]) * (1.0f - a);
    float t = chitin_snap(o);
    if (t < o1 + 0.2f)
        t = chitin_snap(o1 + 0.5f);
    return p_clamp(CHITIN_E1 * p_exp2(o + a * (t - o)), 150.0f, 15000.0f);
}

/* how much of the figure sounds: a slot whose threshold is under this speaks (THREAT, CRAWL, and the leash's lower part) */
static inline float chitin_dens(const chitin *c)
{
    return (0.3f + 0.42f * c->knob[CHITIN_THREAT] + 0.12f * c->knob[CHITIN_CRAWL]) * p_clamp(1.6f * c->knob[CHITIN_LEASH], 0.0f, 1.0f);
}

static inline int chitin_same(const chitin_slot *a, const chitin_slot *b)
{
    return a->th == b->th && a->pl == b->pl && a->fl == b->fl;
}

/* a leap of two to four places: a statement holds a place and jumps, it does not run a scale */
static inline uint8_t chitin_leap(chitin *c, int idx) { return (uint8_t)((idx + 2 + (int)(2.99f * p_rndf(&c->fz))) % 6); }

/* the figure: a cell of two bars of 32nds, drawn into the home (hs); cut, it plays at once, else the cell walks there
 * (chitin_mutate). Each beat's first two 32nds are the kick's and its recoil: never. A bar speaks on two or three of its
 * beats, in statements of consecutive beats; each speaking beat has a shape of its own (the off-beat 8th; the 'a' leaning
 * into the next kick; the 'e' stabbed after the recoil; the 32nds between the 16ths), its slots their own weight, a
 * loudness and a lateness (up to 4 ms behind the line; the stress is on it) kept for the figure. A statement holds a
 * place and leaps now and then, and comes home (the root, or its octave) on its last click, which sounds whenever the
 * statement's stress does. The second bar is a variation of the first: one click dropped, one moved, a place bent. A
 * slot sounds while the live density is over its threshold, so a knob adds or takes clicks in one order */
static inline void chitin_figure(chitin *c, int cut)
{
    static const float W8[4][8] = {
        { 0.0f, 0.0f, 0.5f, 0.1f, 0.95f, 0.2f, 0.7f, 0.3f },     /* the off-beat 8th */
        { 0.0f, 0.0f, 0.2f, 0.05f, 0.45f, 0.1f, 0.95f, 0.6f },   /* the 'a', into the kick */
        { 0.0f, 0.0f, 0.95f, 0.45f, 0.15f, 0.05f, 0.4f, 0.1f },  /* the 'e', after the recoil */
        { 0.0f, 0.0f, 0.1f, 0.9f, 0.1f, 0.65f, 0.05f, 0.3f },    /* the 32nds between: off the 16ths */
    };
    chitin_slot *h = c->hs;
    int b, k, s, st = 0, idx = 0, sp[4], n = 0, prev = 0;
    float sbest = 9.0f;                  /* the statement's likeliest click: its end sounds whenever any of it does */
    for (s = 0; s < CHITIN_FS; s++) {
        h[s].th = 2.0f;
        h[s].jn = p_rndf(&c->fz);
        h[s].pl = h[s].fl = h[s].ve = h[s].of = 0;
    }
    /* bar A: which beats speak (two or three of four) */
    for (b = 0; b < 4; b++) {
        sp[b] = p_rndf(&c->fz) < (b == 0 ? 0.35f : b == 2 ? 0.55f : 0.75f);
        n += sp[b];
    }
    while (n < 2) {                      /* never fewer than two */
        b = 1 + 2 * (int)(2.0f * p_rndf(&c->fz));
        if (b > 3)
            b = 3;
        if (!sp[b]) {
            sp[b] = 1;
            n++;
        } else if (!sp[(b + 1) & 3]) {
            sp[(b + 1) & 3] = 1;
            n++;
        }
    }
    if (n == 4)
        sp[(int)(4.0f * p_rndf(&c->fz)) & 3] = 0;
    for (b = 0; b < 4; b++) {
        const float *w = W8[(int)(4.0f * p_rndf(&c->fz)) & 3];
        int lo = 2 + b * 8, last = -1;
        float best = 9.0f;
        if (!sp[b]) {
            prev = 0;
            continue;
        }
        if (!prev) {                     /* a statement begins, on the root or its octave */
            st++;
            idx = p_rndf(&c->fz) < 0.7f ? 0 : 4;
            sbest = 9.0f;
        }
        prev = 1;
        for (k = 2; k < 8; k++) {
            s = b * 8 + k;
            h[s].th = 0.05f + (1.0f - w[k]) * (0.45f + 0.55f * p_rndf(&c->fz));   /* some three a beat at the default, not
                                          * a ratchet of every 32nd */
            if (h[s].th < best) {
                best = h[s].th;
                lo = s;
            }
            if (h[s].th < 0.6f)
                last = s;
            h[s].pl = (uint8_t)idx;
            h[s].ve = (uint8_t)(90.0f + 130.0f * p_rndf(&c->fz));   /* 0.35 .. 0.86 of the stress */
            {
                float r = p_rndf(&c->fz);
                h[s].of = (uint8_t)(0.004f * P_SR * r * r);   /* behind the line, mostly a little */
            }
            h[s].fl = (uint8_t)((st & 7) << 4);
            if (p_rndf(&c->fz) < 0.3f)
                idx = chitin_leap(c, idx);
        }
        h[lo].fl |= 1u;                  /* the beat's likeliest click is stressed: on the line, at full */
        h[lo].ve = 255u;
        h[lo].of = 0u;
        if (best < sbest)
            sbest = best;
        if (b == 3 || !sp[b + 1]) {      /* the statement's end comes home and sounds whenever any of it does, and
                                          * nothing after it in its beat sounds at any density */
            if (last < 0)
                last = lo;
            h[last].th = sbest;
            h[last].pl = p_rndf(&c->fz) < 0.8f ? 0 : 4;
            h[last].fl |= 2u;
            for (k = last + 1; k < b * 8 + 8; k++)
                if (h[k].th < 0.9f)
                    h[k].th = 0.9f + 0.1f * h[k].th;
        }
    }
    /* bar B: a variation of A */
    for (s = 0; s < 32; s++)
        h[32 + s] = h[s];
    for (k = 0; k < 12; k++) {           /* a click dropped (not a stress, not an end) */
        s = 32 + ((int)(32.0f * p_rndf(&c->fz)) & 31);
        if ((s & 7) >= 2 && h[s].th < 0.6f && !(h[s].fl & 3u)) {
            h[s].th = 2.0f;
            break;
        }
    }
    for (k = 0; k < 12; k++) {           /* a click moved a 32nd, inside its beat, never past its statement's end */
        s = 32 + ((int)(32.0f * p_rndf(&c->fz)) & 31);
        if ((s & 7) >= 2 && (s & 7) < 7 && (h[s].th < 0.6f) != (h[s + 1].th < 0.6f) && !((h[s].fl | h[s + 1].fl) & 2u)) {
            chitin_slot t = h[s];
            h[s] = h[s + 1];
            h[s + 1] = t;
            break;
        }
    }
    if (p_rndf(&c->fz) < 0.6f)
        for (k = 0; k < 12; k++) {       /* a place bent */
            s = 32 + ((int)(32.0f * p_rndf(&c->fz)) & 31);
            if ((s & 7) >= 2 && h[s].th < 0.6f && !(h[s].fl & 2u)) {
                h[s].pl = chitin_leap(c, h[s].pl);
                break;
            }
        }
    c->f_cells = 0;
    c->f_new = 12 + (int)(12.0f * p_rndf(&c->fz));   /* a new home after 24 .. 46 bars */
    if (cut) {
        for (s = 0; s < CHITIN_FS; s++)
            c->fs[s] = h[s];
        c->f_walk = 0;
    } else
        c->f_walk = 8;                   /* walked to over eight cells */
}

/* each time the cell comes round one thing changes where it is heard (a click moved, a place bent, a click dropped, a
 * joint added), and a stray goes home (always when three have strayed, else half the time): the riff stays near itself,
 * as insects repeat. A new home is walked to some eight slots a cell, nothing cut in */
static inline void chitin_mutate(chitin *c)
{
    float d = chitin_dens(c);
    int s, k, n, strays = 0, s0;
    if (d < 0.3f)
        d = 0.3f;                        /* judged as heard at the least, so the figure is where it would be */
    if (++c->f_cells >= c->f_new)
        chitin_figure(c, 0);
    for (s = 0; s < CHITIN_FS; s++)
        strays += !chitin_same(&c->fs[s], &c->hs[s]);
    if (c->f_walk > 0) {
        c->f_walk--;
        n = 8;
    } else
        n = strays >= 3 ? 1 : strays && p_rndf(&c->fz) < 0.5f ? 1 : 0;
    s0 = (int)(64.0f * p_rndf(&c->fz)) & 63;
    for (k = 0; k < CHITIN_FS && n > 0; k++) {
        s = (s0 + k) & 63;
        if (!chitin_same(&c->fs[s], &c->hs[s])) {
            c->fs[s] = c->hs[s];
            n--;
        }
    }
    if (c->f_walk > 0)
        return;
    for (k = 0; k < 12; k++) {
        float r = p_rndf(&c->fz);
        int on, o;
        s = (int)(64.0f * p_rndf(&c->fz)) & 63;
        if ((s & 7) < 2)
            s += 2;
        on = c->fs[s].th < d;
        if (r < 0.3f) {                  /* a click moved to its neighbour */
            o = (s & 7) < 7 ? s + 1 : s - 1;
            if (on != (c->fs[o].th < d) && !((c->fs[s].fl | c->fs[o].fl) & 2u)) {
                chitin_slot t = c->fs[s];
                c->fs[s] = c->fs[o];
                c->fs[o] = t;
                break;
            }
        } else if (r < 0.55f) {          /* a place bent */
            if (on && !(c->fs[s].fl & 2u)) {
                c->fs[s].pl = chitin_leap(c, c->fs[s].pl);
                break;
            }
        } else if (r < 0.8f) {           /* a click dropped */
            if (on && !(c->fs[s].fl & 3u)) {
                c->fs[s].th = 2.0f;
                break;
            }
        } else if (!on) {                /* a joint: a silent 32nd beside a sounding one takes its place, quieter */
            o = (s & 7) > 2 && c->fs[s - 1].th < d ? s - 1 : (s & 7) < 7 && c->fs[s + 1].th < d ? s + 1 : -1;
            if (o >= 0 && !(c->fs[o].fl & 2u) && !((s & 7) > 2 && (c->fs[s - 1].fl & 2u))) {   /* never after an end */
                c->fs[s] = c->fs[o];
                c->fs[s].fl &= (uint8_t)~3u;
                c->fs[s].ve = (uint8_t)(0.7f * (float)c->fs[o].ve);
                break;
            }
        }
    }
}

/* the ceiling: straight to its knee, then rounded into CHITIN_CEIL (the slope is 1 on both sides of the knee) */
static inline float chitin_knee(float x)
{
    const float k = CHITIN_KNEE, r = CHITIN_CEIL - CHITIN_KNEE;
    if (x > k)
        return k + r * p_soft((x - k) / r);
    if (x < -k)
        return -k - r * p_soft((-x - k) / r);
    return x;
}

/* the statement: 4..7 clicks, its gaps in the burst's mean gap (the rhythm is the words), its contour a wander of a
 * semitone to three each way inside four either side of where it began, turning at least once: never a line that climbs
 * (a scale or an arpeggio), and quieter clicks between the accented ones. The steps are off the semitones (a chromatic
 * motif on ringing resonators would be a tune) */
static inline void chitin_statement(chitin *c)
{
    static const float STEP[6] = { -2.7f, -1.3f, 0.8f, 1.9f, -2.2f, 2.9f };
    int i, up = 0, dn = 0;
    float st = 0.0f;
    c->st_n = 4 + (int)(4.0f * chitin_r(c));
    if (c->st_n > 7)
        c->st_n = 7;
    for (i = 0; i < 8; i++) {
        float r = chitin_r(c), d = STEP[(int)(6.0f * chitin_r(c)) % 6];
        c->st_gap[i] = r < 0.3f ? 0.5f : r < 0.75f ? 1.0f : 2.0f;   /* short-short-long, as speech goes */
        if (i > 0) {
            if (i == c->st_n - 1 && (up == 0 || dn == 0))   /* it has gone one way only: the last turns back */
                d = up ? -2.2f : 1.9f;
            if (st + d > 4.0f || st + d < -4.0f)
                d = -d;
            st += d;
            up += d > 0.0f;
            dn += d < 0.0f;
        }
        c->st_pit[i] = p_exp2((st + 0.5f * (chitin_r(c) - 0.5f)) * (1.0f / 12.0f));
    }
    c->st_uses = 5 + (int)(5.0f * chitin_r(c));
}

/* a new cycle of the breath */
static inline void chitin_breath(chitin *c)
{
    c->binc = p_inc(P_TURN * (float)CHITIN_CT / (P_SR * (15.0f + 22.0f * p_rndf(&c->br))));
    c->bdepth = 0.45f + 0.55f * p_rndf(&c->br);
}

/* the control tick: everything slow, from the knobs */
static inline void chitin_control(chitin *c, int jump)
{
    float sh = c->knob[CHITIN_SHELL], cr = c->knob[CHITIN_CRAWL], sw = c->knob[CHITIN_SWARM];
    float th = c->knob[CHITIN_THREAT], pr = c->knob[CHITIN_PRESENCE], lk = c->knob[CHITIN_LEASH];
    float period = 1.4f * p_exp2(-2.8f * cr - 0.7f * th), near_t, sp, q;
    int i;
    /* the breath: a slow cycle, mostly let go, now and then pulling; each cycle its own length (15 .. 37 s) and depth
     * (0.45 .. 1), from its own stream, so it is never the same clock twice nor the same for two seeds */
    {
        uint32_t was = c->bph;
        c->bph += c->binc;
        if (c->bph < was)
            chitin_breath(c);
    }
    sp = 0.5f + 0.5f * p_sin(c->bph - 0x40000000u);   /* 0 where a cycle begins */
    c->breath = c->bdepth * sp * sp * sp;
    c->eps = sw * (0.008f + 0.5f * c->breath);   /* let go, they scatter even at SWARM 1 */
    near_t = pr;
    c->near = jump ? near_t : c->near + (near_t - c->near) * 0.03f;
    if (near_t <= 0.0f && c->near < 1e-5f)
        c->near = 0.0f;                  /* gone is gone: never parked in subnormals (chitin_gone) */
    c->gain = c->near * (0.5f + 0.5f * c->near);
    c->lpk = p_op_coef(900.0f * p_exp2(4.2f * c->near));
    c->wet = 0.2f + 0.65f * (1.0f - c->near);
    c->width = 0.12f + 0.88f * c->near;
    c->cfb = 0.35f + 0.45f * sh + 0.08f * th;
    c->rak = p_op_coef(1200.0f * p_exp2(3.5f * sh));
    c->cdel += (c->cdel_t - c->cdel) * (lk > 0.0f ? 0.02f + 0.2f * chitin_pa(lk) : 0.02f);   /* leashed, the creak
                                          * arrives at its place in some 3 ms instead of sliding through the others */
    {   /* how dense it is: clicks a second expected from the knobs, against the defaults. Denser than that, the
         * limbs are held down by its square root, so the sum's level stays (every click still heard, more of them,
         * each quieter: without it, at every knob's top the ceiling below took a fifth of the samples) */
        float lim = 0.0f, r;
        for (i = 0; i < CHITIN_NL; i++)
            lim += p_clamp(sw * 5.0f - (float)i + 1.0f, 0.0f, 1.0f);
        r = lim / period * (1.0f - 0.2f * (1.0f - th)) * (3.0f + 0.5f * (2.0f + 5.0f * cr + 3.0f * th)) * (1.0f / 23.5f);
        if (r > 1.0f)
            c->dcomp_t = 1.0f / p_sqrt(r);
        else
            c->dcomp_t = 1.0f;
        c->dcomp = jump ? c->dcomp_t : c->dcomp + (c->dcomp_t - c->dcomp) * 0.02f;
        c->racomp = p_clamp((1.0f - c->cfb) * (1.0f / 0.37f), 0.0f, 1.0f);
    }
    q = 5.0f + 45.0f * sh * sh;
    if (lk > 0.0f)
        q *= 1.0f + 0.8f * lk;           /* leashed, the interior rings a little longer: a place is a pitch */
    for (i = 0; i < CHITIN_NL; i++) {
        chitin_limb *l = &c->L[i];
        float pan, h1, g_t = p_clamp(sw * 5.0f - (float)i + 1.0f, 0.0f, 1.0f);
        l->g_t = g_t;
        l->g = jump ? g_t : l->g + (g_t - l->g) * 0.05f;
        if (l->g - g_t < 1e-3f && g_t - l->g < 1e-3f)
            l->g = g_t;                  /* it arrives: a limb faded out is gone, not walking on at -60 dB */
        l->inc = p_inc(P_TURN / (period * P_SR) * l->rate);
        pan = p_clamp(l->home * (0.3f + 0.7f * sw) * c->width, -1.0f, 1.0f);
        l->gl = p_sqrt(0.5f * (1.0f - pan));
        l->gr = p_sqrt(0.5f * (1.0f + pan));
        if (l->g <= 0.0f && l->live == 0)
            continue;
        l->sph[0] += l->sinc[0];
        l->sph[1] += l->sinc[1];
        l->hz = p_clamp(l->rbase * p_exp2(3.6f * sh + 0.45f * p_sin(l->sph[0])) * l->pm, 120.0f, 12000.0f);
        if (lk > 0.0f) {                 /* the leash: on the places, the second at a dark interval of the first */
            l->hz = chitin_lhz(l, l->hz, lk);
            h1 = chitin_lh1(l, l->hz, lk);
        } else
            h1 = p_clamp(l->hz * l->rrat * p_exp2(0.3f * p_sin(l->sph[1])), 150.0f, 15000.0f);
        p_svf_set(&l->rk[0], l->hz, q);
        p_svf_set(&l->rk[1], h1, q * 0.8f);
        l->rk0 = l->rk[0].k;
        l->rk1 = l->rk[1].k;
        l->rg = 1.2f + 0.16f * q;
        l->sg = 1.0f + 0.6f * sh;        /* a narrower band rings quieter from the same strike: given back */
    }
}

static inline void chitin_set(chitin *c, int which, float v)
{
    if (which < 0 || which >= CHITIN_NK)
        return;
    c->knob[which] = p_clamp(v, 0.0f, 1.0f);   /* read on the next control tick (0.7 ms) or the next click */
}

static inline void chitin_init(chitin *c, uint32_t seed, float *mem)
{
    static const float MRAT[CHITIN_NL] = { 1.414f, 2.76f, 1.73f, 3.31f, 2.13f, 3.87f };
    static const float HOME[CHITIN_NL] = { -0.15f, 0.6f, -0.75f, 0.3f, 0.95f, -0.5f };
    p_rng cr;                            /* the limbs' characters: drawn once, from their own stream */
    uint32_t i;
    int k;
    chitin_zero(c, (uint32_t)sizeof *c);
    p_rng_seed(&c->d, seed * 2654435761u ^ 0x9E3779B9u);
    p_rng_seed(&cr, seed * 2246822519u ^ 0x51ED270Bu);
    c->z = seed ^ 0x2545F491u;
    c->hist = mem;
    c->comb = mem + CHITIN_HIST;
    c->ap[0] = c->comb + CHITIN_COMB;
    c->ap[1] = c->ap[0] + CHITIN_AP0;
    c->ap[2] = c->ap[1] + CHITIN_AP1;
    c->ap[3] = c->ap[2] + CHITIN_AP2;
    c->apn[0] = CHITIN_AP0;
    c->apn[1] = CHITIN_AP1;
    c->apn[2] = CHITIN_AP2;
    c->apn[3] = CHITIN_AP3;
    chitin_zero(mem, (uint32_t)(CHITIN_MEM_FLOATS * sizeof(float)));
    for (k = 0; k < CHITIN_NL; k++) {
        chitin_limb *l = &c->L[k];
        int g;
        l->rate = 0.82f + 0.4f * p_rndf(&cr);
        for (g = 0; g < 4; g++)
            l->gait[g] = 0.35f + 1.5f * p_rndf(&cr);
        l->rbase = 280.0f * p_exp2(1.4f * p_rndf(&cr));
        l->rrat = 1.37f + 0.9f * p_rndf(&cr);
        l->mrat = MRAT[k] * (1.0f + 0.03f * (p_rndf(&cr) - 0.5f));
        l->home = p_clamp(HOME[k] + 0.1f * (p_rndf(&cr) - 0.5f), -1.0f, 1.0f);
        l->sinc[0] = p_inc(P_TURN * (float)CHITIN_CT / (P_SR * (3.0f + 8.0f * p_rndf(&cr))));
        l->sinc[1] = p_inc(P_TURN * (float)CHITIN_CT / (P_SR * (2.5f + 6.0f * p_rndf(&cr))));
        l->sph[0] = p_rnd(&cr);
        l->sph[1] = p_rnd(&cr);
        l->ph = p_rnd(&cr);              /* they begin scattered */
        l->pm = 1.0f;
        l->ob = chitin_log2(l->rbase * (1.0f / CHITIN_E1));   /* the leash's: no draw */
        l->orr = chitin_log2(l->rrat);
    }
    /* the leash's own streams: nothing it draws moves a draw of the feral creature */
    p_rng_seed(&c->fz, seed * 1597334677u ^ 0x6C8E9CF5u);
    p_rng_seed(&c->lq, seed * 3812015801u ^ 0x1B873593u);
    c->swing = 0;
    c->fslot = -1;
    c->rcd = p_fall(0.040f);             /* the recoil comes back to 1/e in 40 ms */
    c->rdep = 0.85f;
    c->mkup = 1.0f;
    chitin_figure(c, 1);
    p_rng_seed(&c->br, seed * 3266489917u ^ 0x2F6B1D35u);
    chitin_breath(c);
    c->bph = p_rnd(&c->br);              /* the breath begins anywhere in its cycle */
    c->step = -1;
    c->cdel = c->cdel_t = 120.0f;
    c->cdamp.y = 0.0f;
    c->ra_rate = 60.0f;
    p_svf_set(&c->hpk, 180.0f, 0.7071f);
    c->hp1k = p_op_coef(150.0f);
    c->lev_a = 1.0f - p_fall((float)CHITIN_LA / (3.0f * P_SR));   /* 95 % there as the peak comes out */
    c->lev_r = p_fall(0.040f);
    c->knob[CHITIN_SHELL] = 0.55f;
    c->knob[CHITIN_CRAWL] = 0.35f;
    c->knob[CHITIN_SWARM] = 0.4f;
    c->knob[CHITIN_THREAT] = 0.35f;
    c->knob[CHITIN_PRESENCE] = 1.0f;
    c->knob[CHITIN_LEASH] = 0.0f;        /* feral, as it was, unless the host leashes it */
    chitin_statement(c);
    for (i = 0; i < CHITIN_EV; i++)
        c->ev_t[i] = 0;
    chitin_control(c, 1);
    c->ct = CHITIN_CT;
}

/* nothing of it can sound: PRESENCE 0 reached. A host may skip chitin_render while this holds (its limbs then wait where
 * they are), deciding it only at points counted in samples (LOW BLOW: once every 64), never at each call: near reaches 0
 * inside a render, so a decision at a block's edge skips a different number of samples at another block size */
static inline int chitin_gone(const chitin *c) { return c->knob[CHITIN_PRESENCE] <= 0.0f && c->near <= 0.0f; }

/* the rasp begins, near limb l (the end of its burst) */
static inline void chitin_rasp(chitin *c, const chitin_limb *l)
{
    float th = c->knob[CHITIN_THREAT], cr = c->knob[CHITIN_CRAWL];
    if (c->ra_left)
        return;
    c->ra_left = (uint32_t)((0.06f + 0.25f * chitin_r(c)) * (1.0f + 2.5f * th) * P_SR);
    c->ra_rate = 35.0f * p_exp2(3.2f * cr + 0.6f * chitin_r(c));
    c->ra_next = 0;
    if (c->knob[CHITIN_LEASH] > 0.0f && c->len16 && c->step >= 0 && p_rndf(&c->lq) < c->knob[CHITIN_LEASH]) {
        /* leashed, it grinds to the next kick and stops there (to the one after when that is under an 8th away) */
        uint32_t to = (uint32_t)(4 - (c->step & 3)) * c->len16 - c->pos;
        if (to < c->len16 / 2u)
            to += 4u * c->len16;
        c->ra_left = to;
    }
    c->ra_gl = l->gl;
    c->ra_gr = l->gr;
    c->rasps++;
}

/* a limb's click: its edge, its interior struck, its chirp */
static inline void chitin_click(chitin *c, int i)
{
    chitin_limb *l = &c->L[i];
    float sh = c->knob[CHITIN_SHELL], th = c->knob[CHITIN_THREAT], cr = c->knob[CHITIN_CRAWL], lk = c->knob[CHITIN_LEASH];
    float amp, oct;
    if (l->fig)                          /* the figure's: its loudness is the slot's, the same each time round; a joint softer */
        amp = l->j == 0 ? l->fv : 0.6f * l->fv;
    else
        amp = 0.55f + 0.45f * chitin_r(c);
    if (l->fig)
        l->pm = 1.0f;
    else
        l->pm = l->speak ? c->st_pit[l->j] : 1.0f + 0.06f * (chitin_r(c) - 0.5f);
    l->hz = p_clamp(l->rbase * p_exp2(3.6f * sh + 0.45f * p_sin(l->sph[0])) * l->pm, 120.0f, 12000.0f);
    if (lk > 0.0f)
        l->hz = chitin_lhz(l, l->hz, lk);
    {   /* its resonators at this click's pitch now, not at the next control tick */
        float q = 5.0f + 45.0f * sh * sh;
        if (lk > 0.0f) {
            q *= 1.0f + 0.8f * lk;
            p_svf_set(&l->rk[0], l->hz, q);
            p_svf_set(&l->rk[1], chitin_lh1(l, l->hz, lk), q * 0.8f);
        } else {
            p_svf_set(&l->rk[0], l->hz, q);
            p_svf_set(&l->rk[1], p_clamp(l->hz * l->rrat * p_exp2(0.3f * p_sin(l->sph[1])), 150.0f, 15000.0f), q * 0.8f);
        }
        l->rk0 = l->rk[0].k;
        l->rk1 = l->rk[1].k;
    }
    if (l->speak && (l->j & 1))
        amp *= 0.7f;                     /* speech has its stresses */
    l->ce = amp;
    l->cd = p_fall(0.00015f + 0.0009f * (1.0f - sh));
    l->elk = p_op_coef(1500.0f * p_exp2(3.2f * sh));
    oct = -1.3f * (1.0f - th) + 0.5f * th;   /* a blip falls; a hostile one rises a little */
    l->fhz = l->fig ? 0.5f * l->hz : l->hz * (0.45f + 0.2f * chitin_r(c));
    l->fglide = p_exp2(oct / (0.012f * P_SR));
    l->fe = l->fe0 = amp * (0.35f + 0.35f * sh);
    l->fd = p_fall(0.003f + 0.010f * (1.0f - sh));
    l->fidx = 0.6f + 2.4f * sh;          /* 0.6 .. 3: under pi, where p_pm would hold the phase; and held under the band
                                          * as it plays (below) */
    l->fka = 0.0f;
    if (lk > 0.0f) {                     /* the chirp's pitch is a place an octave under the interior's: it starts where the
                                          * last one went (a bend between places), glides there and arrives; the
                                          * inharmonic FM stays on it as grit */
        float ft = 0.5f * l->hz, of = chitin_log2(l->fhz), op = chitin_log2(l->fprev > 0.0f ? l->fprev : ft), a = chitin_pa(lk);
        l->fhz = p_exp2(of + (l->fig ? 1.0f : a) * (op - of));
        l->fglide = 1.0f + (l->fglide - 1.0f) * (1.0f - a);   /* not p_exp2 of a tiny step: it is some 8e-4 under 1
                                          * just below 0, which a sample at a time is a glide of its own (1 exactly at 1) */
        l->ftg = ft;
        l->fka = a * 0.004f;             /* some 6 ms to get there */
        l->fprev = ft;
        l->fidx *= 1.0f - 0.6f * a;      /* its sidebands under the carrier: grit on the place, not a pitch of their own */
    }
    l->live = 6000u;
    c->clicks[i]++;
    c->ev_t[c->ev_n % CHITIN_EV] = c->t;
    c->ev_l[c->ev_n % CHITIN_EV] = (uint8_t)i;
    c->ev_j[c->ev_n % CHITIN_EV] = (uint8_t)l->j;
    c->ev_n++;
    l->j++;
    l->left--;
    if (l->fig) {                        /* the figure's joints: on the next 32nd line (slow), or a 64th later (a rattle);
                                          * a rattle stops a 64th clear of the kick; a statement's end may grind */
        if (l->left > 0 && l->gap > 0.0f && c->len16 && c->step >= 0
            && (uint32_t)(c->step & 3) * c->len16 + c->pos + 2u * (uint32_t)l->gap >= 4u * c->len16)
            l->left = 0;
        if (l->left > 0) {
            l->wait = l->gap > 0.0f ? (uint32_t)l->gap : 0u;
            l->qh = l->gap <= 0.0f;
        }
        else if (l->fend && p_rndf(&c->lq) < 0.15f + 0.6f * th * th)
            chitin_rasp(c, l);
    } else if (l->left > 0) {
        float w = l->speak ? c->st_gap[l->j] : l->gait[l->j & 3] * (1.0f - 0.6f * cr) + 0.6f * cr;   /* even when skittering */
        w *= l->gap * (0.85f + 0.3f * chitin_r(c));
        l->wait = (uint32_t)(w > 60.0f ? w : 60.0f);
    } else if (chitin_r(c) < (0.12f + 0.4f * (1.0f - cr)) * (0.5f + 0.5f * th) + 0.25f * th * th) {
        chitin_rasp(c, l);               /* a creak after a slow walk; a grind when it means it */
    }
}

/* a limb's cycle came round: it walks, or rests */
static inline void chitin_walk(chitin *c, int i, int line)
{
    chitin_limb *l = &c->L[i];
    float cr = c->knob[CHITIN_CRAWL], th = c->knob[CHITIN_THREAT], sw = c->knob[CHITIN_SWARM], mean;
    if (l->left > 0 || l->g_t <= 0.0f || l->hold)
        return;
    if (c->knob[CHITIN_LEASH] > 0.0f && c->len16 && p_rndf(&c->lq) < c->knob[CHITIN_LEASH])
        return;                          /* leashed: the free walk gives way to the figure */
    if (!line && c->len16 && chitin_r(c) < sw * (0.02f + 0.35f * c->breath)) {
        l->hold = 1;                     /* in step: it waits for the groove's next 16th line */
        return;
    }
    if (chitin_r(c) < 0.2f * (1.0f - th))
        return;                          /* indifferent: it rests */
    mean = 0.16f * P_SR * p_exp2(-3.6f * cr);
    l->speak = th > 0.05f && chitin_r(c) < 0.85f * th * th;
    if (l->speak) {
        if (--c->st_uses <= 0) {         /* redrawn when nobody is in the middle of it (this limb begins it whole) */
            int k, busy = 0;
            for (k = 0; k < CHITIN_NL; k++)
                busy |= k != i && c->L[k].speak && c->L[k].left > 0;
            if (!busy)
                chitin_statement(c);
        }
        l->left = c->st_n;
        l->gap = mean * (0.7f + 0.3f * cr);
    } else {
        l->left = 3 + (int)(chitin_r(c) * (2.0f + 5.0f * cr + 3.0f * th));
        l->gap = mean * (0.8f + 0.4f * chitin_r(c));
    }
    l->j = 0;
    l->fig = 0;
    l->wait = 0;                         /* the first click now */
}

/* push every limb's phase on by e (Mirollo-Strogatz: the further along, the further pushed); a limb pushed past the
 * turn fires now */
static inline void chitin_push(chitin *c, float e, int except)
{
    int k;
    for (k = 0; k < CHITIN_NL; k++) {
        chitin_limb *l = &c->L[k];
        float x;
        if (k == except || l->g <= 0.0f || (c->fire >> k & 1u))
            continue;
        x = (float)l->ph * (1.0f / P_TURN);
        x += e * (0.15f + x);
        if (x >= 1.0f) {
            l->ph = 0;
            c->fire |= 1u << k;
        } else {
            l->ph = x < 0.5f ? p_inc(x * P_TURN) : 0x80000000u + p_inc((x - 0.5f) * P_TURN);   /* p_inc holds
                                          * under half a turn: the upper half by hand */
        }
    }
}

static inline float chitin_ap(chitin *c, int k, float x)   /* an all-pass, gain 0.6 */
{
    float *b = c->ap[k], d = b[c->apw[k]], y = d - 0.6f * x;
    b[c->apw[k]] = p_tidy(x + 0.6f * y);
    if (++c->apw[k] >= c->apn[k])
        c->apw[k] = 0;
    return y;
}

/* n stereo frames, added into lr. len16, swing, pos16, step32: the groove's clock at lr's first frame (see the top) */
static inline void chitin_render(chitin *c, float *lr, uint32_t n, uint32_t len16, uint32_t swing, uint32_t pos16, int step32)
{
    uint32_t i;
    int k;
    c->len16 = len16;
    c->swing = swing < len16 / 2u ? swing : len16 / 2u;
    c->pos = len16 ? pos16 % len16 : 0;
    if (!len16)                          /* no clock: nobody waits for a line that will not come */
        for (k = 0; k < CHITIN_NL; k++)
            if (c->L[k].hold || c->L[k].qh) {   /* nor a click for a 32nd line */
                c->L[k].qh = 0;
                if (c->L[k].hold) {
                    c->L[k].hold = 0;
                    chitin_walk(c, k, 1);
                }
            }
    if (step32 >= 0)
        c->step = step32 & 31;
    for (i = 0; i < n; i++) {
        float L = 0.0f, R = 0.0f, inner = 0.0f, ra = 0.0f, dl, dr, wl, wr, m, lk, rg;
        if (--c->ct == 0) {
            c->ct = CHITIN_CT;
            chitin_control(c, 0);
        }
        lk = c->knob[CHITIN_LEASH];
        /* the 32nd lines, swung as the groove is (an odd 16th and its second 32nd wait for the swing), and the kick's */
        c->qline = 0;
        c->fslot = -1;
        if (c->len16 && c->step >= 0) {
            uint32_t so = (c->step & 1) ? c->swing : 0u, mid = so + ((c->len16 - so) >> 1);
            if (c->pos == so || c->pos == mid) {
                c->fslot = (c->step * 2 + (c->pos == mid)) & (CHITIN_FS - 1);
                c->qline = (c->fslot & 7) >= 2;   /* never on a kick or the 32nd after it */
            }
            if (c->pos == 0 && (c->step & 3) == 0)
                c->rc = 1.0f;
        }
        /* the cycles: each limb's own, then the pushes */
        c->fire = 0;
        for (k = 0; k < CHITIN_NL; k++) {
            chitin_limb *l = &c->L[k];
            uint32_t was = l->ph;
            l->ph += l->inc;
            if (l->ph < was && l->g > 0.0f)
                c->fire |= 1u << k;
        }
        if (c->len16 && c->pos == (lk > 0.0f && c->step >= 0 && (c->step & 1) ? c->swing : 0u)) {   /* a 16th line (leashed,
                                          * the swung one): who waited for it walks now; the off-beat 8th pushes harder */
            for (k = 0; k < CHITIN_NL; k++)
                if (c->L[k].hold) {
                    c->L[k].hold = 0;
                    chitin_walk(c, k, 1);
                }
            chitin_push(c, c->eps * ((c->step & 3) == 2 ? 0.4f : 0.2f), -1);
        }
        {
            uint32_t done = 0;
            int pass;
            for (pass = 0; pass < CHITIN_NL && (c->fire & ~done); pass++) {
                uint32_t now = c->fire & ~done;
                for (k = 0; k < CHITIN_NL; k++)
                    if (now >> k & 1u) {
                        float jit = 0.32f * (1.0f - c->breath * c->knob[CHITIN_SWARM]);
                        done |= 1u << k;
                        c->L[k].ph = p_inc(jit * chitin_r(c) * 0.5f * P_TURN);   /* a little ahead or not */
                        chitin_walk(c, k, 0);
                        chitin_push(c, c->eps, k);
                    }
            }
        }
        /* the figure: the cell comes round (a little changes), and a slot whose threshold the density is over speaks */
        if (c->fslot == 0)
            chitin_mutate(c);
        if (lk > 0.0f && c->fslot >= 0) {
            const chitin_slot *f = &c->fs[c->fslot];
            float cr = c->knob[CHITIN_CRAWL];
            if (f->th < chitin_dens(c)) {
                int nact = 0, nj = 0;
                float u = 17.0f * f->jn;
                chitin_limb *l;
                while (nact < CHITIN_NL && c->L[nact].g_t >= 1.0f)
                    nact++;
                l = &c->L[(f->fl >> 4 & 7) % (nact ? nact : 1)];
                if (f->jn < 0.15f + 0.6f * cr)   /* a joint: one to three more clicks, on the 32nds, or a 64th apart */
                    nj = 1 + (int)(2.99f * cr);
                u -= (float)(int)u;      /* a second draw from the slot's own: a rattle, the same each time round, for
                                          * none of the slots at CRAWL 0.3 and all of them from 0.7 */
                l->fig = 1;
                l->facc = f->fl & 1;
                l->fend = f->fl >> 1 & 1;
                l->fv = (float)f->ve * (1.0f / 255.0f);
                l->fo = chitin_ereg(c, l, lk) + CHITIN_PL[f->pl] * (1.0f / 12.0f);
                l->left = 1 + nj;
                l->gap = u < 2.5f * (cr - 0.3f) ? (float)(c->len16 / 4u) : 0.0f;
                l->j = 0;
                l->wait = f->of;         /* its lateness, kept for the figure */
                l->speak = 0;
                l->qh = 0;
            }
        }
        /* the limbs */
        for (k = 0; k < CHITIN_NL; k++) {
            chitin_limb *l = &c->L[k];
            float e, edge, in, fm, s;
            if (l->left > 0) {
                if (l->wait == 0) {
                    if (l->qh) {                 /* held for a line: it lands on it */
                        if (c->qline) {
                            l->qh = 0;
                            chitin_click(c, k);
                        }
                    } else if (lk > 0.0f && !l->fig && c->len16 && !c->qline && p_rndf(&c->lq) < lk)
                        l->qh = 1;               /* leashed: a free click waits for the next 32nd line */
                    else
                        chitin_click(c, k);
                } else
                    l->wait--;
            }
            if (l->live == 0)
                continue;
            l->live--;
            e = 0.0f;
            if (l->ce > 1e-4f) {
                e = l->ce * p_noise(&c->z);
                l->ce *= l->cd;
            } else
                l->ce = 0.0f;
            edge = p_op_lp(&l->elp, l->elk, e);
            in = l->rg * (l->rk0 * p_svf_run(&l->rs[0], &l->rk[0], e).bp + 0.7f * l->rk1 * p_svf_run(&l->rs[1], &l->rk[1], e).bp);
            fm = 0.0f;
            if (l->fe > 1e-4f) {
                float ie = l->fidx * l->fe / l->fe0, mf = l->fhz * l->mrat,
                      im = (CHITIN_FM_TOP - l->fhz) / mf - 1.0f;   /* Carson: the sidebands that count under the top */
                ie = im > 0.0f ? (ie < im ? ie : im) : 0.0f;   /* no room under the top: a plain sine */
                l->mph += p_hz(mf);
                l->cph += p_hz(l->fhz);
                fm = l->fe * p_sin(l->cph + p_pm(ie * 683565275.6f * p_sin(l->mph)));
                l->fhz = p_clamp(l->fhz * l->fglide, 60.0f, 15000.0f);
                if (l->fka > 0.0f)
                    l->fhz += l->fka * (l->ftg - l->fhz);   /* it arrives */
                l->fe *= l->fd;
            } else
                l->fe = 0.0f;
            inner += c->dcomp * l->g * in;
            s = c->dcomp * l->g * l->sg * (0.5f * edge + CHITIN_IN * in + CHITIN_FM * fm);
            L += l->gl * s;
            R += l->gr * s;
        }
        /* the rasp: grains of the interior's history into a sliding comb */
        c->hist[c->hw] = inner;
        if (c->ra_left) {
            c->ra_left--;
            c->ra_env += (1.0f - c->ra_env) * 0.01f;
            if (c->ra_next == 0) {
                float sh = c->knob[CHITIN_SHELL];
                c->gr_pos = (c->hw - 200u - (uint32_t)(3800.0f * chitin_r(c))) & (CHITIN_HIST - 1u);
                c->gr_len = 30u + (uint32_t)(chitin_r(c) * (40.0f + 120.0f * (1.0f - sh)));
                c->gr_i = 0;
                c->gr_amp = 0.6f + 0.4f * chitin_r(c);
                c->ra_rate = p_clamp(c->ra_rate * p_exp2(0.25f * (chitin_r(c) - 0.5f)), 20.0f, 600.0f);
                c->ra_next = (uint32_t)(P_SR / c->ra_rate * (0.6f + 0.8f * chitin_r(c)));
                {
                    float prev = c->cdel_t;
                    c->cdel_t = (14.0f + 60.0f * chitin_r(c)) * p_exp2(2.4f * (1.0f - sh));
                    if (lk > 0.0f && c->len16) {   /* leashed: the grains on the groove's divisions; the comb holds a
                                          * place (three grains in four at LEASH 1), and a new one is a place too */
                        float per = (float)c->len16, want = P_SR / c->ra_rate, oc, a = chitin_pa(lk);
                        while (per > 1.5f * want && per > 300.0f)
                            per *= 0.5f;
                        c->ra_next = (uint32_t)((float)c->ra_next + lk * (per - (float)c->ra_next));
                        if (p_rndf(&c->lq) < 0.75f * a)
                            c->cdel_t = prev;
                        else {
                            oc = chitin_log2(P_SR / (c->cdel_t * CHITIN_E1));
                            c->cdel_t *= p_exp2(a * (oc - chitin_snap(oc)));
                        }
                    }
                }
            } else
                c->ra_next--;
        } else {
            c->ra_env *= 0.9985f;
            if (c->ra_env < 1e-5f)
                c->ra_env = 0.0f;
        }
        {
            float x = 0.0f, rd, fr, y;
            uint32_t di, r0;
            if (c->gr_i < c->gr_len) {
                float u = (float)c->gr_i / (float)c->gr_len, w = u < 0.5f ? 2.0f * u : 2.0f - 2.0f * u;
                x = w * c->gr_amp * (2.0f * c->hist[(c->gr_pos + c->gr_i) & (CHITIN_HIST - 1u)] + 0.35f * p_noise(&c->z));
                c->gr_i++;
            }
            x = p_op_lp(&c->ralp, c->rak, x);   /* soft tissue rasps dull, a shell rasps bright */
            rd = p_clamp(c->cdel, 2.0f, (float)(CHITIN_COMB - 2u));
            di = (uint32_t)rd;
            fr = rd - (float)di;
            r0 = (c->cw - di) & (CHITIN_COMB - 1u);
            y = c->comb[r0] + fr * (c->comb[(r0 - 1u) & (CHITIN_COMB - 1u)] - c->comb[r0]);
            c->comb[c->cw] = p_tidy(x + c->cfb * p_op_lp(&c->cdamp, 0.6f, y));
            c->cw = (c->cw + 1u) & (CHITIN_COMB - 1u);
            ra = CHITIN_RASP * c->racomp * c->ra_env * y;
            L += c->ra_gl * ra;
            R += c->ra_gr * ra;
        }
        c->hw = (c->hw + 1u) & (CHITIN_HIST - 1u);
        /* distance: the edges closed, the smear, the level */
        dl = p_op_lp(&c->lp[1], c->lpk, p_op_lp(&c->lp[0], c->lpk, L));
        dr = p_op_lp(&c->lp[3], c->lpk, p_op_lp(&c->lp[2], c->lpk, R));
        m = 0.5f * (dl + dr);
        wl = chitin_ap(c, 1, chitin_ap(c, 0, m + 0.3f * dl));
        wr = chitin_ap(c, 3, chitin_ap(c, 2, m + 0.3f * dr));
        {   /* the smear as narrow as the rest: two all-passes a side decorrelate, so far it was the wider */
            float ws = 0.5f * (wl + wr), wd = 0.5f * c->width * (wl - wr);
            wl = ws + wd;
            wr = ws - wd;
        }
        dl = c->gain * (dl * (1.0f - 0.6f * c->wet) + c->wet * wl);
        dr = c->gain * (dr * (1.0f - 0.6f * c->wet) + c->wet * wr);
        /* out of the sub's way */
        dl = p_svf_run(&c->hp[0], &c->hpk, dl).hp;
        dr = p_svf_run(&c->hp[1], &c->hpk, dr).hp;
        /* its level, under a ceiling well below the kick's knock (LOW BLOW's kick peaks near 0.6). A click's peak is
         * far over its body (an edge and a high-Q ring struck at once), so a leveller holds the peaks under the ceiling's
         * knee: it hears the sound CHITIN_LA samples (0.7 ms) before it is let out and its gain is down by the time a
         * peak arrives, back over 40 ms: the gain moves, the wave is not bent. Straight to 0.7 of the ceiling, then the
         * knee: only what the leveller misses is rounded */
        m = CHITIN_OUT * (1.0f + c->mkup * lk);   /* leashed it is sparser: a host may give it some level back
                                          * (exactly CHITIN_OUT at 0) */
        dl = m * p_op_hp(&c->hp1[0], c->hp1k, dl);
        dr = m * p_op_hp(&c->hp1[1], c->hp1k, dr);
        {
            float a = dl > 0.0f ? dl : -dl, b = dr > 0.0f ? dr : -dr, g, ol = c->la[0][c->law], or_ = c->la[1][c->law];
            if (b > a)
                a = b;
            c->la[0][c->law] = dl;
            c->la[1][c->law] = dr;
            c->law = (c->law + 1u) % CHITIN_LA;
            c->lev = a > c->lev ? c->lev + (a - c->lev) * c->lev_a : p_tidy(c->lev * c->lev_r);
            g = c->lev > CHITIN_LEV ? CHITIN_LEV / c->lev : 1.0f;
            rg = 1.0f - lk * c->rdep * c->rc;  /* the recoil: leashed, it shrinks from each kick (1 exactly at LEASH 0) */
            lr[2u * i] += rg * chitin_knee(g * ol);
            lr[2u * i + 1u] += rg * chitin_knee(g * or_);
        }
        c->rc = p_tidy(c->rc * c->rcd);
        c->t++;
        if (c->len16 && ++c->pos >= c->len16) {
            c->pos = 0;
            c->step = (c->step + 1) & 31;
        }
    }
}

#endif
