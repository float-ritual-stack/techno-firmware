/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1 - the sound core, one translation unit. See tm_core.h. */
#include "tm_core.h"

/* ------------------------------------------------------------------ helpers --- */
static inline float tm_clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* sine of a 32-bit phase (a full turn is 2^32): fold to a quarter turn, 7th-order polynomial */
static inline float tm_sin(uint32_t ph)
{
    float t = (float)(int32_t)ph * (1.0f / 4294967296.0f);   /* [-0.5, 0.5) turns */
    float x, x2;
    if (t > 0.25f)
        t = 0.5f - t;
    else if (t < -0.25f)
        t = -0.5f - t;
    x = t * 6.2831853f;
    x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.0083333310f - x2 * 0.00019840874f)));
}

/* soft saturation: a rational tanh, exactly +-1 from |x| = 3 */
static inline float tm_soft(float x)
{
    float x2;
    if (x < -3.0f)
        return -1.0f;
    if (x > 3.0f)
        return 1.0f;
    x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline uint32_t tm_rnd(tm_engine *e)
{
    uint32_t x = e->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return e->rng = x;
}
static inline float tm_rndf(tm_engine *e) { return (float)(tm_rnd(e) >> 8) * (1.0f / 16777216.0f); }

static float tm_note_hz(int note)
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

static void tm_emit(tm_engine *e, int type, int a, int b)
{
    tm_event *v = &e->ev[e->ev_w % TM_NEV];
    v->t = e->t;
    v->type = (uint8_t)type;
    v->a = (uint8_t)a;
    v->b = (uint8_t)b;
    v->pad = 0;
    e->ev_w++;
    if (e->ev_w - e->ev_r > TM_NEV)      /* nobody listened: the oldest goes */
        e->ev_r = e->ev_w - TM_NEV;
}

int tm_poll(tm_engine *e, tm_event *out)
{
    if (e->ev_r == e->ev_w)
        return 0;
    *out = e->ev[e->ev_r % TM_NEV];
    e->ev_r++;
    return 1;
}

static void lfo_set(tm_engine *e, tm_lfo *l, float period_s)
{
    l->ph = tm_rnd(e);
    l->inc = (uint32_t)(4294967296.0f / (period_s * e->ctrl_rate));
}

/* --------------------------------------------------------------- the corridor --- */
/* A minor, 9th and 11th as colour: A2 E3 G3 A3 B3 C4 D4 E4 G4 A4 B4 C5 E5. Narrow by design. */
static const uint8_t CELL_NOTE[TM_NCELL] = { 45, 52, 55, 57, 59, 60, 62, 64, 67, 69, 71, 72, 76 };
static const float CELL_W[TM_NCELL] = { 0.5f, 1.0f, 1.0f, 1.2f, -1.0f, 1.1f, -1.0f, 1.2f, 0.9f, 0.8f, -0.7f, 0.6f, 0.35f };
/* a negative weight is a colour tone: it scales with tension */

/* the sub's places, as offsets from A1: home most of the time */
static const int8_t SUB_OFS[4] = { 0, -2, 3, -5 };
static const float SUB_W[4] = { 0.58f, 0.16f, 0.16f, 0.10f };

int tm_cell_note(int cell) { return cell >= 0 && cell < TM_NCELL ? CELL_NOTE[cell] : -1; }

uint32_t tm_cells_alive(const tm_engine *e)
{
    uint32_t m = 0;
    int i;
    for (i = 0; i < TM_NCELL; i++)
        if (e->life[i] > 0.0f)
            m |= 1u << i;
    return m;
}

/* ------------------------------------------------------------------- the pad --- */
static void voice_start(tm_engine *e, tm_voice *v, int cell)
{
    float r = tm_rndf(e);
    v->cell = cell;
    v->hz = tm_note_hz(CELL_NOTE[cell]);
    v->ratio = r < 0.55f ? 1.0f : r < 0.85f ? 2.0f : r < 0.95f ? 3.0f : 0.5f;
    v->mdet_hz = (0.05f + 0.30f * tm_rndf(e)) * (tm_rnd(e) & 1u ? 1.0f : -1.0f);
    v->spread = 3.0f + 5.0f * tm_rndf(e);
    v->gain = 0.21f * (1.0f - 0.45f * (float)cell / (float)(TM_NCELL - 1));
    v->bal = 0.5f * tm_rndf(e) - 0.25f;
    v->env = 0.0f;
    v->att = 1.0f / ((2.0f + 3.5f * tm_rndf(e)) * e->ctrl_rate);
    v->lev = v->amp = v->amp_d = 0.0f;
    v->idx = v->idx_d = 0.0f;
    v->ph_m = v->ph_l = 0;
    v->ph_r = tm_rnd(e);
    lfo_set(e, &v->drift, 23.0f + 40.0f * tm_rndf(e));
    lfo_set(e, &v->breathe, 13.0f + 34.0f * tm_rndf(e));
}

/* give a cell life; 1 when it sounds (or already did) */
static int cell_wake(tm_engine *e, int cell)
{
    int i, weakest = -1;
    for (i = 0; i < TM_NVOICE; i++)
        if (e->v[i].cell == cell) {
            e->life[cell] = 1.0f;
            return 1;
        }
    for (i = 0; i < TM_NVOICE; i++)
        if (e->v[i].cell < 0) {
            voice_start(e, &e->v[i], cell);
            e->life[cell] = 1.0f;
            return 1;
        }
    /* the plate is full: the oldest material ages faster, the new note waits for a later bar */
    for (i = 0; i < TM_NVOICE; i++)
        if (weakest < 0 || e->life[e->v[i].cell] < e->life[e->v[weakest].cell])
            weakest = i;
    e->life[e->v[weakest].cell] *= 0.5f;
    return 0;
}

static int pick_alive(tm_engine *e)
{
    int i, n = 0, k;
    for (i = 0; i < TM_NCELL; i++)
        if (e->life[i] > 0.0f)
            n++;
    if (!n)
        return -1;
    k = (int)(tm_rnd(e) % (uint32_t)n);
    for (i = 0; i < TM_NCELL; i++)
        if (e->life[i] > 0.0f && k-- == 0)
            return i;
    return -1;
}

static int pick_seed(tm_engine *e)
{
    float w[TM_NCELL], sum = 0.0f, r, colour = 0.2f + 1.3f * e->state[TM_TENSION];
    int i;
    for (i = 0; i < TM_NCELL; i++) {
        w[i] = CELL_W[i] < 0.0f ? -CELL_W[i] * colour : CELL_W[i];
        sum += w[i];
    }
    r = tm_rndf(e) * sum;
    for (i = 0; i < TM_NCELL - 1; i++) {
        r -= w[i];
        if (r < 0.0f)
            break;
    }
    return i;
}

/* one move on the plate: seed a note, let one echo (octave, fifth, fourth), or let one mutate to its neighbour */
static void pad_event(tm_engine *e)
{
    int src = pick_alive(e), dst, i, n = 0, cand[TM_NCELL];
    float p_seed = 0.2f + 0.6f * (1.0f - e->state[TM_MEMORY]);
    if (src < 0 || tm_rndf(e) < p_seed) {
        dst = pick_seed(e);
        if (cell_wake(e, dst))
            tm_emit(e, TM_EV_SEED, dst, 0);
        return;
    }
    if (tm_rnd(e) & 1u) {
        for (i = 0; i < TM_NCELL; i++) {
            int d = (int)CELL_NOTE[i] - (int)CELL_NOTE[src];
            if (d < 0)
                d = -d;
            if (d == 12 || d == 7 || d == 5 || d == 24)
                cand[n++] = i;
        }
        dst = n ? cand[tm_rnd(e) % (uint32_t)n] : src;
        if (cell_wake(e, dst))
            tm_emit(e, TM_EV_ECHO, dst, src);
    } else {
        dst = src + (tm_rnd(e) & 1u ? 1 : -1);
        if (dst < 0)
            dst = 1;
        if (dst >= TM_NCELL)
            dst = TM_NCELL - 2;
        if (cell_wake(e, dst)) {
            e->life[src] *= 0.6f;        /* the note moved: the old place fades sooner */
            tm_emit(e, TM_EV_MUTATE, dst, src);
        }
    }
}

/* ----------------------------------------------------------------- the clock --- */
static void kick_trigger(tm_engine *e, float vel, int step_in_bar)
{
    float en = e->state[TM_ENERGY], te = e->state[TM_TENSION];
    e->k_ph = 0;
    e->k_amp = vel;
    e->k_pe = 1.0f;
    e->k_att = 0.0f;
    e->k_ad = 1.0f - 1.0f / ((0.15f + 0.09f * en) * e->sr);
    e->k_pd = 1.0f - 1.0f / (0.028f * e->sr);
    e->k_f1 = 50.0f;
    e->k_f0 = 50.0f + 95.0f + 60.0f * te;
    e->duck_t = vel > e->duck_t ? vel : e->duck_t;
    tm_emit(e, TM_EV_KICK, (int)(vel * 127.0f), step_in_bar);
}

static void bar_start(tm_engine *e, uint32_t bar)
{
    int pb = (int)(bar % 32u), in_drop;
    float en = e->state[TM_ENERGY], de = e->state[TM_DENSITY];

    if (pb == 0) {                       /* a new 32-bar phrase: where does the kick step out? */
        e->drop_start = -1;
        if (bar == 0) {
            e->drop_start = 0;           /* the first four bars are pad and sub only */
            e->drop_len = 4;
        } else if (tm_rndf(e) < 0.3f + 0.4f * (1.0f - en)) {
            static const uint8_t LEN[4] = { 2, 4, 4, 8 };
            e->drop_len = LEN[tm_rnd(e) & 3u];
            e->drop_start = 8 * (int)(tm_rnd(e) & 3u) + 8 - e->drop_len;   /* it ends on an 8-bar line */
        }
    }
    if ((pb == 0 || pb == 16) && bar > 0 && tm_rndf(e) < 0.35f) {   /* the sub moves rarely, and holds */
        float r = tm_rndf(e);
        int i;
        for (i = 0; i < 3; i++) {
            r -= SUB_W[i];
            if (r < 0.0f)
                break;
        }
        if (33 + SUB_OFS[i] != e->s_note) {
            e->s_note = 33 + SUB_OFS[i];
            e->s_hz_to = tm_note_hz(e->s_note);
            tm_emit(e, TM_EV_SUB, e->s_note, 0);
        }
    }

    in_drop = e->drop_start >= 0 && pb >= e->drop_start && pb < e->drop_start + e->drop_len;
    if (in_drop && pb == e->drop_start)
        tm_emit(e, TM_EV_DROP, e->drop_len, 0);

    e->bar_mask = 0;
    e->ghost_step = -1;
    if (!in_drop) {
        e->bar_mask = 0xF;
        if (en < 0.3f && tm_rndf(e) < 0.5f)
            e->bar_mask = 0x5;           /* half time when the energy is low */
        else if (tm_rndf(e) < 0.3f * (1.0f - de)) {
            uint32_t r = tm_rnd(e) % 5u; /* a dropped beat: mostly the 4, sometimes the 2, rarely the 3 */
            e->bar_mask &= ~(r < 2u ? 0x8 : r < 4u ? 0x2 : 0x4);
        }
        if (de > 0.6f && tm_rndf(e) < 0.2f * de)
            e->ghost_step = tm_rnd(e) & 1u ? 14 : 11;
    }

    if (--e->bars_to_pad <= 0) {
        pad_event(e);
        e->bars_to_pad = 1 + (int)((1.0f - de) * 5.0f * tm_rndf(e) + 2.0f * tm_rndf(e));
    }
    if (!tm_cells_alive(e)) {            /* never silence: an empty plate gets a seed */
        int c = pick_seed(e);
        if (cell_wake(e, c))
            tm_emit(e, TM_EV_SEED, c, 0);
    }
}

static void step_tick(tm_engine *e)
{
    int s = (int)(e->step % 16u);
    if (s == 0)
        bar_start(e, e->step / 16u);
    if ((s & 3) == 0 && (e->bar_mask >> (s >> 2) & 1))
        kick_trigger(e, 0.75f + 0.25f * e->state[TM_ENERGY], s);
    else if (s == e->ghost_step)
        kick_trigger(e, 0.42f, s);
    e->step++;
}

/* --------------------------------------------------------------- control rate --- */
static void ctrl_tick(tm_engine *e)
{
    static const float MIX[3] = { 0.58f, 0.30f, 0.12f };
    float en, te, me, life_d, cut;
    int i, k;

    /* the pad's filter rings down toward zero when no voice sounds: stop it before it reaches denormals */
    for (i = 0; i < 2; i++) {
        if (e->f_low[i] < 1e-18f && e->f_low[i] > -1e-18f) e->f_low[i] = 0.0f;
        if (e->f_band[i] < 1e-18f && e->f_band[i] > -1e-18f) e->f_band[i] = 0.0f;
        if (e->dc_y[i] < 1e-18f && e->dc_y[i] > -1e-18f) e->dc_y[i] = 0.0f;
    }

    for (i = 0; i < TM_NSTATE; i++) {
        float s = 0.0f;
        for (k = 0; k < 3; k++) {
            e->slow[i][k].ph += (uint32_t)((float)e->slow[i][k].inc * e->spin);
            s += MIX[k] * tm_sin(e->slow[i][k].ph);
        }
        e->bias_s[i] += (e->bias[i] - e->bias_s[i]) * 0.002f;   /* a turned knob arrives in about a second */
        e->state[i] = tm_clamp(0.5f + 0.5f * s + e->bias_s[i], 0.0f, 1.0f);
    }
    en = e->state[TM_ENERGY];
    te = e->state[TM_TENSION];
    me = e->state[TM_MEMORY];
    /* TM_ITCH drifts but maps to nothing yet: the wrongness is M1 */

    e->s_hz += (e->s_hz_to - e->s_hz) * 0.004f;
    e->pump = 0.15f + 0.30f * en;

    cut = 0.25f + 0.75f * en;
    e->f_c = 6.2831853f * (380.0f + 3400.0f * cut * cut) / e->sr;
    e->f_q = 1.25f - 0.6f * te;

    /* the maintenance sweep: every cell loses life, slower when memory is high */
    life_d = 1.0f / ((18.0f + 40.0f * me) * e->ctrl_rate);
    for (i = 0; i < TM_NCELL; i++)
        if (e->life[i] > 0.0f) {
            e->life[i] -= life_d;
            if (e->life[i] < 0.0f)
                e->life[i] = 0.0f;
        }

    for (i = 0; i < TM_NVOICE; i++) {
        tm_voice *v = &e->v[i];
        float life, shape, hz, cents, target, idx_to, hi;
        if (v->cell < 0)
            continue;
        life = e->life[v->cell];
        shape = life * 3.0f;             /* the last third of a life is the fade */
        if (shape > 1.0f)
            shape = 1.0f;
        v->env += (1.0f - v->env) * v->att * 3.0f;
        v->lev += (v->env * shape - v->lev) * 0.0025f;
        if (life <= 0.0f && v->lev < 0.0008f) {
            tm_emit(e, TM_EV_FADE, v->cell, 0);
            v->cell = -1;
            v->amp = v->amp_d = 0.0f;
            continue;
        }
        v->drift.ph += v->drift.inc;
        v->breathe.ph += v->breathe.inc;
        cents = 4.0f * tm_sin(v->drift.ph);
        hz = v->hz * (1.0f + 0.00057779f * cents);
        v->inc_l = (uint32_t)(hz * (1.0f - 0.00028889f * v->spread) * e->hz2inc);
        v->inc_r = (uint32_t)(hz * (1.0f + 0.00028889f * v->spread) * e->hz2inc);
        v->inc_m = (uint32_t)((hz * v->ratio + v->mdet_hz) * e->hz2inc);
        hi = (float)v->cell / (float)(TM_NCELL - 1);
        idx_to = (0.25f + 1.7f * te * (0.5f + 0.5f * tm_sin(v->breathe.ph))) * (1.0f - 0.5f * hi);
        if (v->ratio > 2.5f)
            idx_to *= 0.6f;
        target = v->lev * v->gain;
        v->amp_d = (target - v->amp) * (1.0f / TM_CTRL);
        v->idx_d = (idx_to - v->idx) * (1.0f / TM_CTRL);
    }
}

/* ----------------------------------------------------------------- the engine --- */
void tm_init(tm_engine *e, float sample_rate, uint32_t seed)
{
    /* seconds; chosen so no two share a short common multiple (4:37 / 11:03 / 17:29 are the spec's) */
    static const float PERIOD[TM_NSTATE][3] = {
        { 277.0f, 1049.0f, 97.0f },      /* energy */
        { 663.0f, 149.0f, 1543.0f },     /* density */
        { 431.0f, 1289.0f, 83.0f },      /* tension */
        { 787.0f, 211.0f, 1873.0f },     /* memory */
        { 1723.0f, 389.0f, 61.0f },      /* itch */
    };
    uint8_t *p = (uint8_t *)e;
    uint32_t i;
    int k;
    for (i = 0; i < sizeof *e; i++)
        p[i] = 0;
    e->sr = sample_rate;
    e->ctrl_rate = sample_rate / (float)TM_CTRL;
    e->hz2inc = 4294967296.0f / sample_rate;
    e->rng = seed * 2654435761u + 0x9E3779B9u;
    if (!e->rng)
        e->rng = 1;
    for (i = 0; i < 8; i++)
        tm_rnd(e);
    for (i = 0; i < TM_NSTATE; i++)
        for (k = 0; k < 3; k++)
            lfo_set(e, &e->slow[i][k], PERIOD[i][k]);
    for (k = 0; k < TM_NVOICE; k++)
        e->v[k].cell = -1;
    e->step_len = sample_rate * 60.0f / 120.0f / 4.0f;   /* 120 BPM */
    e->step_acc = e->step_len;                           /* the first step falls on the first sample */
    e->drop_start = -1;
    e->ghost_step = -1;
    e->bars_to_pad = 2;                                  /* the second note answers in bar two */
    e->s_note = 33;                                      /* A1 */
    e->s_hz = e->s_hz_to = tm_note_hz(33);
    e->duck_d = 1.0f - 1.0f / (0.15f * sample_rate);
    e->k_ad = e->k_pd = 1.0f;
    e->dc_r = 1.0f - 6.2831853f * 20.0f / sample_rate;
    e->spin = 1.0f;
    ctrl_tick(e);                                        /* a state before the first bar decides anything */
    cell_wake(e, 3);                                     /* A3 is there from the first second */
    tm_emit(e, TM_EV_SEED, 3, 0);
}

void tm_lean(tm_engine *e, int which, float bias)
{
    if (which >= 0 && which < TM_NSTATE)
        e->bias[which] = tm_clamp(bias, -0.5f, 0.5f);
}

void tm_spin(tm_engine *e, float rate) { e->spin = tm_clamp(rate, 0.25f, 4.0f); }

void tm_reseed(tm_engine *e, uint32_t seed)
{
    int i;
    e->rng = seed * 2654435761u + 0x9E3779B9u;
    if (!e->rng)
        e->rng = 1;
    for (i = 0; i < 8; i++)
        tm_rnd(e);
    e->bars_to_pad = 1;                  /* the next bar answers the touch with a note */
}

void tm_render(tm_engine *e, float *l, float *r, int n)
{
    int i, k;
    for (i = 0; i < n; i++) {
        float kick, sub, pl = 0.0f, pr = 0.0f, hp, g, sp;

        if (e->step_acc >= e->step_len) {
            e->step_acc -= e->step_len;
            step_tick(e);
        }
        e->step_acc += 1.0f;
        if (e->ctrl_n == 0)
            ctrl_tick(e);
        e->ctrl_n = (e->ctrl_n + 1) & (TM_CTRL - 1);

        /* kick: a sine that falls from k_f0 to k_f1 */
        e->k_pe *= e->k_pd;
        e->k_amp *= e->k_ad;
        if (e->k_amp < 1e-6f)            /* no denormals through a long drop */
            e->k_amp = e->k_pe = 0.0f;
        if (e->k_att < 1.0f)
            e->k_att += 1.0f / 48.0f;
        e->k_ph += (uint32_t)((e->k_f1 + (e->k_f0 - e->k_f1) * e->k_pe) * e->hz2inc);
        kick = tm_soft(1.5f * e->k_amp * e->k_att * tm_sin(e->k_ph));

        /* sub: ducks to the kick, a little second harmonic with tension */
        e->duck_t *= e->duck_d;
        if (e->duck_t < 1e-6f)
            e->duck_t = 0.0f;
        e->duck += (e->duck_t - e->duck) * 0.012f;
        if (e->duck < 1e-6f)
            e->duck = 0.0f;
        e->s_ph += (uint32_t)(e->s_hz * e->hz2inc);
        sp = tm_sin(e->s_ph);
        sub = 0.34f * (1.0f - 0.9f * e->duck) * (sp + 0.18f * e->state[TM_TENSION] * tm_sin(e->s_ph * 2u));

        /* pad: per voice one modulator into two detuned carriers, left and right */
        for (k = 0; k < TM_NVOICE; k++) {
            tm_voice *v = &e->v[k];
            float m, a, b;
            uint32_t pm;
            if (v->cell < 0)
                continue;
            v->amp += v->amp_d;
            v->idx += v->idx_d;
            v->ph_m += v->inc_m;
            v->ph_l += v->inc_l;
            v->ph_r += v->inc_r;
            m = tm_sin(v->ph_m);
            pm = (uint32_t)(int32_t)(m * v->idx * 683565275.6f);   /* radians to 2^32 turns */
            a = tm_sin(v->ph_l + pm) * v->amp;
            b = tm_sin(v->ph_r + pm) * v->amp;
            pl += (a * 0.8f + b * 0.3f) * (1.0f - v->bal);
            pr += (b * 0.8f + a * 0.3f) * (1.0f + v->bal);
        }
        /* a state-variable low-pass per side; the cutoff follows energy */
        e->f_low[0] += e->f_c * e->f_band[0];
        hp = pl - e->f_low[0] - e->f_q * e->f_band[0];
        e->f_band[0] += e->f_c * hp;
        e->f_low[1] += e->f_c * e->f_band[1];
        hp = pr - e->f_low[1] - e->f_q * e->f_band[1];
        e->f_band[1] += e->f_c * hp;
        /* a 20 Hz DC blocker: a ratio-1 modulator leaves a sideband at the detune (under 1 Hz), and the
         * pump would turn that into a thump on every kick */
        e->dc_y[0] = e->f_low[0] - e->dc_x[0] + e->dc_r * e->dc_y[0];
        e->dc_x[0] = e->f_low[0];
        e->dc_y[1] = e->f_low[1] - e->dc_x[1] + e->dc_r * e->dc_y[1];
        e->dc_x[1] = e->f_low[1];
        g = 1.0f - e->pump * e->duck;    /* the pad breathes with the kick */
        pl = e->dc_y[0] * g;
        pr = e->dc_y[1] * g;
        if (!(pl - pl == 0.0f) || !(pr - pr == 0.0f)) {   /* NaN or infinity: it would stay in the filter for good */
            e->f_low[0] = e->f_low[1] = e->f_band[0] = e->f_band[1] = 0.0f;
            e->dc_x[0] = e->dc_x[1] = e->dc_y[0] = e->dc_y[1] = 0.0f;
            pl = pr = 0.0f;
        }

#ifdef TM_HOST_TAPS
        if (e->tap_kick) e->tap_kick[i] = kick;
        if (e->tap_sub) e->tap_sub[i] = sub;
        if (e->tap_pad) e->tap_pad[i] = 0.5f * (pl + pr);
#endif
        l[i] = 0.9f * tm_soft(0.62f * kick + sub + pl);
        r[i] = 0.9f * tm_soft(0.62f * kick + sub + pr);
        e->t++;
    }
}
