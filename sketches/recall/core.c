/* SPDX-License-Identifier: MPL-2.0 */
/* RECALL's sound core. See core.h. Rules: no libm, no libc, no double; anything slow is counted in samples; every draw
 * is a stateless hash of the seed, the lane and the sixteenth, so no knob moves another's draws.
 *
 * WANDER is Marbles' DEJA VU, reimplemented from the idea of RandomSequence::NextValue in Mutable Instruments' eurorack
 * repository (marbles/random/random_sequence.h, Copyright 2015 Emilie Gillet, MIT licence: "Permission is hereby
 * granted, free of charge, to any person obtaining a copy of this software ... The above copyright notice and this
 * permission notice shall be included in all copies or substantial portions of the Software."). No code was copied; what
 * is taken is the rule: at each visit a chance p = (distance of the knob from its middle) to a power; under the middle a
 * new value is written, over it the read jumps to another cell of the same loop (here for that sixteenth only). Here the value is rewritten in place
 * (the Turing Machine's way, Music Thing Modular, the idea only), so a cell keeps its place in the loop and on the
 * screen. */
#include "core.h"

const char *const SK_KNOB[] = { "WANDER", "LENGTH", "STRAY", "SPACE" };
const float SK_DEF[] = { 0.50f, 0.82f, 0.35f, 0.35f };   /* locked (a still hand is listening), 16 cells, a little off home, some echo */

static const uint8_t LENS[RC_NLEN] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 24, 32 };

/* ---------------------------------------------------------------- the boot loop ---
 * Sixteen cells a lane, authored, and a second bar of them for LENGTH over 16 (the first with a few changes). The
 * hidden cells are on purpose: some come out only as STRAY rises (a gate a little over the home's threshold), one ping
 * waits behind a knock (the 8th cell) until the knock's cell leaks. */
static const rc_cell BOOT[RC_NL][16] = {
    { /* SUB: the off-beats on E1, E2 on the third, G1 pushed a sixteenth early on the fourth (and the off-beat after it
       * is then skipped: never two sixteenths running). The cells on the kick never sound there; they are notes for
       * the short and odd LENGTHs, where they come round on other sixteenths (the first walks away from E as STRAY
       * rises, so a two-cell loop has somewhere to go) */
      {35, 140, 100, 0}, {230, 0, 90, 0},   {40, 0, 110, 0},  {210, 120, 90, 0},
      {30, 0, 140, 0},  {35, 230, 80, 0},  {40, 0, 100, 0},  {220, 0, 90, 0},
      {45, 200, 90, 0}, {60, 160, 60, 0},  {45, 200, 140, 0}, {130, 0, 90, 0},
      {30, 0, 120, 0},  {15, 252, 70, 0},  {40, 0, 120, 0},  {210, 0, 90, 0} },
    { /* PERC: the off-beats (the last one open), a ghost before the second beat's off-beat... and the sixteenth before
       * the one; a ghost after the kick that STRAY lets out past a third (in a loop of two or four, the only one there) */
      {200, 0, 40, 0},  {35, 0, 40, 0},   {30, 200, 60, 40}, {140, 0, 40, 0},
      {210, 0, 40, 0},  {70, 120, 40, 0},  {30, 190, 50, 90}, {25, 60, 30, 200},
      {220, 0, 40, 0},  {160, 0, 40, 0},   {30, 210, 70, 60}, {60, 120, 40, 150},
      {30, 90, 30, 20}, {190, 0, 40, 0},   {30, 220, 245, 100}, {40, 90, 30, 180} },
    { /* PING: E4 on the first beat's last sixteenth, B4 after the third, a few more hidden */
      {200, 0, 100, 0}, {240, 0, 100, 0},  {250, 0, 100, 0}, {20, 0, 120, 0x14},
      {230, 0, 100, 0}, {90, 90, 140, 0x60}, {255, 0, 100, 0}, {30, 150, 160, 0xC8},
      {230, 0, 100, 0}, {40, 60, 180, 0x9A}, {250, 0, 100, 0}, {70, 40, 100, 0x55},
      {240, 0, 100, 0}, {75, 120, 60, 0x30}, {255, 0, 100, 0}, {100, 0, 100, 0} },
};

/* ---------------------------------------------------------------- the draws --- */
static uint32_t mix(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

/* the draw for (lane, what) at this sixteenth: the same whatever else was drawn before it */
static uint32_t draw(const sk_core *c, uint32_t lane, uint32_t what)
{
    return mix(mix(c->seed * 0x9E3779B9u + c->gstep) ^ (lane * 0x85EBCA6Bu + what * 0xC2B2AE35u + 1u));
}

static float u8f(uint8_t v) { return (float)v * (1.0f / 255.0f); }

/* ---------------------------------------------------------------- the reading ---
 * A cell sounds when its gate is under the place's threshold: the home's, and STRAY times the place's own. The places
 * are the beat's four sixteenths (0 is the kick's). */
static const float THR_HOME[RC_NL][4] = {
    { 0.0f, 0.0f, 0.55f, 0.0f },         /* SUB: the off-beat, not all of them: which it skips is a find's own; never on the kick */
    { 0.0f, 0.0f, 0.85f, 0.0f },         /* PERC: the off-beat */
    { 0.0f, 0.18f, 0.0f, 0.18f },        /* PING: the sixteenths either side of the off-beat */
};
static const float THR_STRAY[RC_NL][4] = {
    { 0.0f, 0.30f, 0.0f, 0.45f },
    { 0.15f, 0.35f, 0.0f, 0.50f },
    { 0.12f, 0.20f, 0.15f, 0.20f },
};

/* the notes, by their distance from home: E first. The ping is an octave under where it began (E4): low, inside the wall */
static const uint8_t SUB_NOTE[6] = { 28, 40, 35, 31, 33, 38 };   /* E1 E2 B1 G1 A1 D2 */
static const uint8_t PING_NOTE[10] = { 52, 59, 64, 55, 62, 57, 67, 50, 71, 47 };   /* E3 B3 E4 G3 D4 A3 G4 D3 B4 B2: no F */
static const float RING[4] = { 1.0f, 1.4142f, 2.7600f, 0.5f };

static int sub_place(float stray, uint8_t a)    /* the square of a: home is the likeliest */
{
    float u = u8f(a), r = 1.0f + 5.99f * stray;
    int i = (int)(u * u * r);
    return i > 5 ? 5 : i;
}
static int ping_place(float stray, uint8_t a)
{
    int i = (int)(u8f(a) * (1.0f + 9.99f * stray));
    return i > 9 ? 9 : i;
}

/* ---------------------------------------------------------------- the voices --- */
static void sub_strike(rc_sub *s, int note, float len_s)
{
    s->inc = p_hz(p_note_hz(note));
    s->pk = 1.0f;
    s->att = 1;                          /* rises from where it is: a note on a ringing note does not click */
    s->ad = p_fall(len_s);
}

static float sub_run(rc_sub *s)
{
    float y, f;
    if (s->att) {
        s->amp += 0.012f;                /* some 2 ms */
        if (s->amp >= s->pk) {
            s->amp = s->pk;
            s->att = 0;
        }
    } else {
        s->amp *= s->ad;
        if (s->amp < 1e-6f)
            s->amp = 0.0f;
    }
    s->ph += s->inc;
    if (s->amp == 0.0f)
        return 0.0f;
    y = p_sin(s->ph);
    f = p_sin(p_pm(y * 1.45f * 1073741824.0f));   /* folded a little: its harmonics carry it on small speakers */
    return s->amp * (y + 0.3f * (f - y));
}

static void ping_strike(rc_ping *g, int note, rc_cell cl)
{
    float ub = u8f(cl.b);
    g->hz = p_note_hz(note);
    g->pk = 1.0f;
    g->att = 1;
    g->ad = p_fall(0.05f + 0.30f * ub * ub);
    g->pe = 1.0f;
    g->pd = p_fall(0.03f + 0.12f * ub);   /* 30..150 ms: a slow sag onto the note, heard past the swell */
    g->drop = (float)((cl.c * 5u) & 63u) * (1.0f / 63.0f);   /* up to an octave over its note, falling onto it */
    g->ratio = RING[cl.c >> 6];
    g->depth = (float)(cl.c & 63u) * (0.9f / 63.0f) * (cl.c >> 6 ? 1.0f : 0.35f);
    g->pan = ((float)((cl.c * 37u + 11u) & 255u) * (1.0f / 255.0f) - 0.5f) * 0.9f;
}

static float ping_run(rc_ping *g)
{
    float f, y;
    if (g->att) {
        g->amp += 0.0008f;               /* some 28 ms: it swells in, it does not strike */
        if (g->amp >= g->pk) {
            g->amp = g->pk;
            g->att = 0;
        }
    } else {
        g->amp *= g->ad;
        if (g->amp < 1e-6f)
            g->amp = 0.0f;
    }
    if (g->amp == 0.0f)
        return 0.0f;
    g->pe *= g->pd;
    f = g->hz * (1.0f + g->drop * g->pe);
    g->ph += p_hz(f);
    g->rph += p_hz(f * g->ratio);
    y = p_sin(g->ph) * (1.0f - g->depth + g->depth * p_sin(g->rph));
    y = 0.7f * p_soft(3.0f * g->amp * y);   /* driven hard before the wall: it grinds, and the wall takes what it adds above */
    return p_svf_run(&g->ls, &g->lk, y).lp;
}

/* ---------------------------------------------------------------- the step --- */
static void visit(sk_core *c, int l)     /* a lane comes round to its cell: WANDER may write it, or jump */
{
    uint32_t L = (uint32_t)c->len, h;
    int i = (int)((c->gstep + c->off[l]) % L);
    if (!c->held[l] && c->p > 0.0f) {
        h = draw(c, (uint32_t)l, 0u);
        if ((float)(h >> 8) * (1.0f / 16777216.0f) < c->p) {
            if (!c->reshuffle) {         /* a new cell, in its place */
                uint32_t v = draw(c, (uint32_t)l, 1u);
                c->cell[l][i].g = (uint8_t)v;
                c->cell[l][i].a = (uint8_t)(v >> 8);
                c->cell[l][i].b = (uint8_t)(v >> 16);
                c->cell[l][i].c = (uint8_t)(v >> 24);
                c->fresh[l][i] = c->gstep + 1u;
                c->redraws++;
            } else {                     /* this sixteenth reads another cell of the loop; the next goes on in order. The
                                          * cells and the order are not touched: back at the middle is the loop as it was */
                i = (int)(draw(c, (uint32_t)l, 2u) % L);
                c->jumps++;
            }
        }
    }
    c->cur[l] = i;
}

/* what the loop does on the sixteenth g, read without sounding it, from the lane's cells (src 0) or a slot's, at a
 * STRAY: res is 0 silent, else 1 + the note's place (the perc 1); idx the cell each lane reads; *sub_last carries the
 * sub's rule (never two sixteenths running) from the sixteenth before */
static void read_step(const sk_core *c, const uint8_t *src, float stray, uint32_t g, int *sub_last, uint8_t res[RC_NL],
                      int idx[RC_NL])
{
    uint32_t L = (uint32_t)c->len;
    int l, pos = (int)(g & 3u), hit_perc = 0;
    for (l = 0; l < RC_NL; l++) {
        int i = (int)((g + c->off[l]) % L), on;
        rc_cell cl = c->cell[l][i];
        if (src) {
            const uint8_t *b = src + ((uint32_t)l * RC_MAXL + (uint32_t)i) * 4u;
            cl.g = b[0];
            cl.a = b[1];
        }
        on = u8f(cl.g) < THR_HOME[l][pos] + stray * THR_STRAY[l][pos];
        if (l == RC_SUB) {
            on = on && !*sub_last;
            *sub_last = on;
            res[l] = (uint8_t)(on ? 1 + sub_place(stray, cl.a) : 0);
        } else if (l == RC_PERC) {
            hit_perc = on;
            res[l] = (uint8_t)on;
        } else
            res[l] = (uint8_t)(on && !hit_perc ? 1 + ping_place(stray, cl.a) : 0);
        idx[l] = i;
    }
}

/* what each cell will do the next time round: for the screen at the start and after a recall (otherwise a cell shows
 * what it did the last time it was read) */
static void preview(sk_core *c)
{
    uint32_t d;
    int l, sub_last = 0, idx[RC_NL];
    uint8_t res[RC_NL];
    for (d = 0; d < (uint32_t)c->len; d++) {
        read_step(c, 0, c->stray, c->gstep + d, &sub_last, res, idx);
        for (l = 0; l < RC_NL; l++)
            c->out[l][idx[l]] = res[l];
    }
}

static int away_now(const sk_core *c);

static void tick(sk_core *c)
{
    int l, pos = (int)(c->gstep & 3u), hit_perc = 0;
    if ((c->gstep & 15u) == 0 && c->pend >= 0) {   /* a recall lands on the bar line, LENGTH and STRAY with it */
        int s = c->pend, i;
        uint32_t L0 = (uint32_t)c->len, L;
        const uint8_t *src = c->slot + (uint32_t)s * 3u * RC_MAXL * 4u;
        c->len_ix = c->slot_len[s];
        c->len = LENS[c->len_ix];
        c->k[1] = (float)c->len_ix * (1.0f / (float)(RC_NLEN - 1));
        c->k[2] = c->stray = (float)c->slot_stray[s] * 0.01f;
        c->knob_gen++;
        L = (uint32_t)c->len;
        for (l = 0; l < RC_NL; l++) {
            if (c->held[l]) {            /* a held lane stays as it is (a splice): it reads on from the cell it was at */
                c->off[l] = ((c->gstep + c->off[l]) % L0 % L + L - c->gstep % L) % L;
                continue;
            }
            for (i = 0; i < RC_MAXL; i++) {
                const uint8_t *b = src + ((uint32_t)l * RC_MAXL + (uint32_t)i) * 4u;
                c->cell[l][i].g = b[0];
                c->cell[l][i].a = b[1];
                c->cell[l][i].b = b[2];
                c->cell[l][i].c = b[3];
                c->fresh[l][i] = 0;
            }
            c->off[l] = ((uint32_t)c->slot_rot[s][l] + L - c->gstep % L) % L;
        }
        c->from = s;
        c->pend = -1;
        preview(c);
    }
    for (l = 0; l < RC_NL; l++)
        visit(c, l);
    if ((c->gstep & 15u) == 0)
        c->away = away_now(c);
    if (pos == 0) {                      /* the floor */
        p_kick_lowblow(&c->kick, 1.0f);
        c->hits[RV_KICK]++;
    }
    {                                    /* the sub: never on the kick, never two sixteenths running */
        rc_cell cl = c->cell[RC_SUB][c->cur[RC_SUB]];
        float thr = THR_HOME[RC_SUB][pos] + c->stray * THR_STRAY[RC_SUB][pos];
        int on = u8f(cl.g) < thr && !c->sub_last;
        if (on) {
            int pl = sub_place(c->stray, cl.a);
            sub_strike(&c->sub, SUB_NOTE[pl], 0.09f + 0.30f * u8f(cl.b));
            c->hits[RV_SUB]++;
            c->out[RC_SUB][c->cur[RC_SUB]] = (uint8_t)(1 + pl);
        } else
            c->out[RC_SUB][c->cur[RC_SUB]] = 0;
        c->sub_last = on;
    }
    {                                    /* the knock (the PERC lane; its noise is the hat's part, struck dull) */
        rc_cell cl = c->cell[RC_PERC][c->cur[RC_PERC]];
        float thr = THR_HOME[RC_PERC][pos] + c->stray * THR_STRAY[RC_PERC][pos];
        if (u8f(cl.g) < thr) {
            float len = (pos == 2 && cl.b > 230) ? 0.17f : 0.018f + 0.030f * u8f(cl.b);
            p_hat_strike(&c->hat, &c->hk, 0.45f + 0.55f * u8f(cl.a), len, 0);
            p_svf_set(&c->pk_bp, 520.0f * p_exp2(1.2f * u8f(cl.c)), 1.6f);   /* its colour: 520 Hz .. 1.2 kHz, a knock in a box */
            c->pk_att = 0.0f;
            c->hpan = ((float)cl.c * (1.0f / 255.0f) - 0.5f) * 0.5f;
            c->hits[RV_PERC]++;
            hit_perc = 1;
            c->out[RC_PERC][c->cur[RC_PERC]] = 1;
        } else
            c->out[RC_PERC][c->cur[RC_PERC]] = 0;
    }
    {                                    /* the ping: in the sixteenths the knock leaves */
        rc_cell cl = c->cell[RC_PING][c->cur[RC_PING]];
        float thr = THR_HOME[RC_PING][pos] + c->stray * THR_STRAY[RC_PING][pos];
        if (!hit_perc && u8f(cl.g) < thr) {
            int pl = ping_place(c->stray, cl.a);
            ping_strike(&c->ping, PING_NOTE[pl], cl);
            c->hits[RV_PING]++;
            c->out[RC_PING][c->cur[RC_PING]] = (uint8_t)(1 + pl);
        } else
            c->out[RC_PING][c->cur[RC_PING]] = 0;
    }
}

/* ---------------------------------------------------------------- the slots --- */
static void put8(uint8_t *p, uint8_t v) { *(volatile uint8_t *)&p[0] = v; }   /* a plain copy loop becomes memcpy */

void rc_keep(sk_core *c, int s)
{
    int l, i;
    uint8_t *dst;
    if (s < 0 || s >= RC_NSLOT || (s == 0 && c->slot_full[0]))   /* slot 1, the way home, is never kept over */
        return;
    dst = c->slot + (uint32_t)s * 3u * RC_MAXL * 4u;
    for (l = 0; l < RC_NL; l++) {
        for (i = 0; i < RC_MAXL; i++) {
            uint8_t *b = dst + ((uint32_t)l * RC_MAXL + (uint32_t)i) * 4u;
            put8(b, c->cell[l][i].g);
            put8(b + 1, c->cell[l][i].a);
            put8(b + 2, c->cell[l][i].b);
            put8(b + 3, c->cell[l][i].c);
        }
        /* it comes back with the cell the bar began on in the loop's own order (what WANDER over the middle jumped to
         * is not the loop) */
        c->slot_rot[s][l] = (uint8_t)(((c->gstep & ~15u) + c->off[l]) % (uint32_t)c->len);
    }
    c->slot_len[s] = (uint8_t)c->len_ix;
    c->slot_stray[s] = (uint8_t)(c->stray * 100.0f + 0.5f);
    c->slot_full[s] = 1;
    c->from = s;
    c->away = 0;                         /* what was just kept is as kept */
    if (c->pend == s)                    /* kept over while it was coming back: what is kept now comes back */
        c->pend = -1;
}

void rc_recall(sk_core *c, int s)
{
    if (s >= 0 && s < RC_NSLOT && c->slot_full[s])
        c->pend = s;
}

void rc_hold(sk_core *c, int l)
{
    if (l >= 0 && l < RC_NL)
        c->held[l] = (uint8_t)!c->held[l];
}

/* places that sound otherwise than in the slot last kept or recalled. The loop and the slot are read side by side over
 * four times LENGTH sixteenths (every cell on every place of the beat: an odd LENGTH puts a cell on another place each
 * time round) and the lane-steps that differ are counted, a quarter of them: about one a cell. A step that sounds in both
 * with another length or colour counts too. Read on the bar line (and 0 at a keep), not every block */
static int away_now(const sk_core *c)
{
    const uint8_t *src;
    uint32_t d;
    int l, n = 0, sl_now = 0, sl_kept = 0, idx[RC_NL];
    uint8_t now[RC_NL], kept[RC_NL];
    float kst;
    if (c->from < 0)
        return 0;
    src = c->slot + (uint32_t)c->from * 3u * RC_MAXL * 4u;
    kst = (float)c->slot_stray[c->from] * 0.01f;
    for (d = 0; d < 4u * (uint32_t)c->len; d++) {
        read_step(c, src, kst, c->gstep + d, &sl_kept, kept, idx);
        read_step(c, 0, c->stray, c->gstep + d, &sl_now, now, idx);
        for (l = 0; l < RC_NL; l++) {
            const uint8_t *b = src + ((uint32_t)l * RC_MAXL + (uint32_t)idx[l]) * 4u;
            n += now[l] != kept[l] || (now[l] && (b[2] != c->cell[l][idx[l]].b || b[3] != c->cell[l][idx[l]].c));
        }
    }
    n = (n + 3) / 4;
    return n + (n == 0 && c->len_ix != c->slot_len[c->from]);   /* another LENGTH is not as kept */
}

int rc_away(const sk_core *c) { return c->from < 0 ? -1 : c->away; }

/* ---------------------------------------------------------------- the contract --- */
void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k, l, i;
    sk_zero(c, sizeof *c);
    c->seed = seed;
    c->kick.nz = seed * 747796405u + 1u;
    c->hat.nz = seed * 2891336453u + 7u;
    p_hband_set(&c->hk, 0.52f, 0.55f, 0.30f);
    p_svf_set(&c->pk_bp, 800.0f, 1.6f);
    c->pk_lpc = p_op_coef(1400.0f);
    p_svf_set(&c->ping.lk, 700.0f, 0.75f);   /* the wall the ping is heard through */
    p_echo_init(&c->el, mem, RC_DL);
    p_echo_init(&c->er, mem + RC_DL, RC_DR);
    c->el.hpc = c->er.hpc = p_op_coef(200.0f);   /* the repeats keep out of the sub and the kick's body */
    c->shpc = p_op_coef(320.0f);         /* and what goes in begins over them */
    c->duck = 1.0f;
    c->slot = (uint8_t *)(mem + RC_DL + RC_DR);
    sk_zero(c->slot, RC_SLOT_BYTES);
    for (l = 0; l < RC_NL; l++)
        for (i = 0; i < RC_MAXL; i++)
            c->cell[l][i] = BOOT[l][i & 15];
    /* the second bar: a few changes */
    c->cell[RC_SUB][29].g = 230;         /* no push: the off-beat plays */
    c->cell[RC_SUB][30].a = 250;
    c->cell[RC_PING][25].a = 0;          /* E4 where B4 was */
    c->cell[RC_PING][27].g = 30;         /* an answer on the last beat's last sixteenth */
    c->cell[RC_PING][27].a = 100;
    c->cell[RC_PERC][31].g = 255;        /* a breath before the one */
    c->pend = c->from = -1;
    for (k = 0; k < SK_NK; k++) {
        c->k[k] = -1.0f;
        sk_set(c, k, SK_DEF[k]);
    }
    c->snd = c->snd_t;
    c->fbk = c->fbk_t;
    c->el.d = 3u * RC_L16;
    c->er.d = 5u * RC_L16;
    c->el.fb = c->er.fb = c->fbk;
    rc_keep(c, 0);                       /* slot 1: the way home */
    preview(c);
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k < 0 || k >= SK_NK || v == c->k[k])
        return;
    c->k[k] = v;
    switch (k) {
    case 0: {                            /* WANDER: the chance a visit, a square from the edge of the middle: 47..53, what
                                          * the screen calls LOCKED, are locked, and the detent either side of them already
                                          * moves (46 writes some two cells a minute, 40 some twenty-five). Under the middle at
                                          * most 0.6: even at 0 some cells live through a pass, so the loop's LENGTH is
                                          * still heard */
        float x = (v > 0.5f ? v - 0.5f : 0.5f - v) * 2.0f;
        x = x < 0.065f ? 0.0f : (x - 0.035f) * (1.0f / 0.965f);
        c->p = x * x * (v > 0.5f ? 1.0f : 0.6f);
        c->reshuffle = v > 0.5f;
        break;
    }
    case 1:                              /* LENGTH: the next sixteenth reads the new length */
        c->len_ix = (int)(v * (float)(RC_NLEN - 1) + 0.5f);
        c->len = LENS[c->len_ix];
        break;
    case 2:                              /* STRAY: read live */
        c->stray = v;
        break;
    case 3:                              /* SPACE: dry .. a dub echo that keeps going, darker as it grows: its loop shuts
                                          * from 1.6 kHz to 530 Hz, between a 320 Hz two-pole send and a 200 Hz loop high-pass, the repeats fall more slowly (0.3 .. 0.88) */
        c->snd_t = 0.9f * v * (1.3f - 0.3f * v);
        c->fbk_t = 0.3f + 0.58f * v;
        c->el.damp = c->er.damp = p_op_coef(1600.0f * p_exp2(-1.6f * v));
        break;
    }
}

#ifndef RC_TAP                          /* the measure's tap on each voice (a desktop harness defines it); nothing here */
#define RC_TAP(kick, sub, hat, png, el, er, l, r) ((void)0)
#endif

/* the sum's ceiling: straight to 0.8, then a soft knee that never reaches 1 */
static float ceil_(float x)
{
    float a = x < 0.0f ? -x : x, y;
    if (a <= 0.8f)
        return x;
    y = 0.8f + 0.19f * p_soft((a - 0.8f) * (1.0f / 0.19f));
    return x < 0.0f ? -y : y;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float kick, sub, hat, png, send, el, er, l, r;
        if (c->n == 0)
            tick(c);
        c->snd += (c->snd_t - c->snd) * 0.0005f;
        c->fbk += (c->fbk_t - c->fbk) * 0.002f;
        c->el.fb = c->er.fb = c->fbk;
        kick = 0.5f * p_kick_run(&c->kick);
        sub = 0.34f * sub_run(&c->sub) * (1.0f - 0.7f * c->kick.amp);   /* out of the kick's way */
        if (c->pk_att < 1.0f)            /* a 2 ms rise on the noise: a knock, not a tick; the box rings on through a strike */
            c->pk_att += 1.0f / 88.0f;
        hat = p_svf_run(&c->pk_s, &c->pk_bp, c->pk_att * p_hat_src(&c->hat)).bp;
        hat = 0.30f * p_op_lp(&c->pk_lp, c->pk_lpc, hat);
        png = 0.075f * ping_run(&c->ping);   /* it sits back: under the floor in its own register */
        send = p_op_hp(&c->shp, c->shpc, c->snd * (2.6f * png + 1.2f * hat));   /* the knock is almost always there: SPACE never goes dead */
        send = p_op_hp(&c->shp2, c->shpc, send);
        c->duck += (1.0f - 0.8f * c->kick.amp - c->duck) * 0.02f;   /* the ping and the repeats step out of the kick's way, as
                                                                     * the sub does, over a millisecond: a step would click */
        el = 1.3f * c->duck * p_echo_run(&c->el, send);
        er = 1.3f * c->duck * p_echo_run(&c->er, send);
        png *= c->duck;
        l = kick + sub + hat * (1.0f - c->hpan) + png * (1.0f - c->ping.pan) + el;
        r = kick + sub + hat * (1.0f + c->hpan) + png * (1.0f + c->ping.pan) + er;
        lr[2u * i] = ceil_(l);
        lr[2u * i + 1u] = ceil_(r);
        RC_TAP(kick, sub, hat, png, el, er, lr[2u * i], lr[2u * i + 1u]);
        if (++c->n >= RC_L16) {
            c->n = 0;
            c->gstep++;
        }
    }
}

int sk_step(const sk_core *c) { return (int)(c->gstep & 15u); }
