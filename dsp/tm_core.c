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

/* 2^x, x in about -8..8: the whole part by doubling, the rest a 4th-order polynomial */
static float tm_exp2(float x)
{
    float f, y;
    int n = (int)x;
    if (x < (float)n)
        n--;
    f = x - (float)n;
    y = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0096181f)));
    while (n > 0) { y *= 2.0f; n--; }
    while (n < 0) { y *= 0.5f; n++; }
    return y;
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

/* the factor that lets a value fall to 1/e in s seconds, applied every sample */
static inline float tm_fall(const tm_engine *e, float s) { return 1.0f - 1.0f / (s * e->sr); }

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

static inline float ln_read(const tm_line *l) { return l->buf[l->w]; }
static inline void ln_write(tm_line *l, float x)
{
    if (x < 1e-15f && x > -1e-15f)       /* a tail never runs down into denormals */
        x = 0.0f;
    l->buf[l->w] = x;
    if (++l->w >= l->len)
        l->w = 0;
}

/* --------------------------------------------------------------- the corridor --- */
/* A minor, 9th and 11th as colour: A2 E3 G3 A3 B3 C4 D4 E4 G4 A4 B4 C5 E5. Narrow by design. */
static const uint8_t CELL_NOTE[TM_NCELL] = { 45, 52, 55, 57, 59, 60, 62, 64, 67, 69, 71, 72, 76 };
static const float CELL_W[TM_NCELL] = { 0.5f, 1.0f, 1.0f, 1.2f, -1.0f, 1.1f, -1.0f, 1.2f, 0.9f, 0.8f, -0.7f, 0.6f, 0.35f };
/* a negative weight is a colour tone: it scales with tension */

/* the sub's places, as offsets from A1: home most of the time */
static const int8_t SUB_OFS[4] = { 0, -2, 3, -5 };
static const float SUB_W[4] = { 0.58f, 0.16f, 0.16f, 0.10f };

/* the dub chord over each of the sub's places: a ninth without its root, or the nearest thing the corridor has */
static const uint8_t CHORD[4][4] = {
    { 60, 64, 67, 71 },                  /* over A: C E G B  (Am9) */
    { 59, 62, 64, 69 },                  /* over G: B D E A  (G6/9) */
    { 64, 67, 71, 74 },                  /* over C: E G B D  (Cmaj9) */
    { 55, 59, 62, 69 },                  /* over E: G B D A  (Em7add11) */
};

/* TICK TICK TICK (1988): the 16ths the clock falls on */
#define TICK_STEPS 0x2949u               /* 0, 3, 6, 8, 11, 13 */

/* the two phrases among the CALLs, a step an eighth note: MIDI note (0: rest), cutoff in Hz / 10, resonance,
 * decay in ms, accent. As written in grief-tracker's presets. */
typedef struct { uint8_t note, cut, res, dec, acc; } tm_row;
static const tm_row PHRASE_CRYING[16] = {     /* CRYING IN ALGORITHMS (Aug 2022) */
    { 60, 60, 18, 100, 1 }, { 62, 50, 15, 80, 0 }, { 0, 0, 0, 0, 0 }, { 64, 70, 16, 120, 0 },
    { 0, 0, 0, 0, 0 }, { 60, 40, 12, 80, 0 }, { 67, 80, 20, 150, 1 }, { 0, 0, 0, 0, 0 },
    { 64, 65, 14, 100, 0 }, { 0, 0, 0, 0, 0 }, { 62, 55, 13, 90, 0 }, { 0, 0, 0, 0, 0 },
    { 60, 60, 17, 120, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 55, 50, 15, 200, 0 },
};
static const tm_row PHRASE_BBS[16] = {        /* BBS REFUGE (1990) */
    { 43, 120, 15, 150, 0 }, { 0, 0, 0, 0, 0 }, { 45, 100, 12, 100, 0 }, { 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 }, { 43, 90, 12, 120, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 },
    { 47, 110, 14, 150, 1 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 45, 95, 11, 100, 0 },
    { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 43, 80, 10, 120, 0 }, { 0, 0, 0, 0, 0 },
};

/* a key: the bleep plays the note now, and the arp's figure moves to stand on it (A is home) */
void tm_note(tm_engine *e, int note)
{
    int t = ((note - 57) % 12 + 12) % 12;
    e->arp_tr = (int8_t)(t > 6 ? t - 12 : t);
    tm_keep(e, TM_V_BLEEP, 16);          /* a key: the bleep is in for sixteen bars after the last one */
    if (e->mute[TM_V_BLEEP] == 0)
        e->key_note = (uint8_t)note;
}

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

/* --------------------------------------------------------- the voices' knobs --- */
#define TM_ITCH_HOLD 0.25f               /* the itch stays whole for this much of the arc, then gives up for a while */

static inline float vp_lvl(float v, float max)       /* 0: silent, 0.5: as it is, 1: max times */
{
    return v <= 0.5f ? 4.0f * v * v : 1.0f + (max - 1.0f) * (2.0f * v - 1.0f);
}

/* a note voice is tuned in steps that stay in the corridor: an octave or a fourth down, a fifth or an octave up */
static float vp_step(float v, int sub)
{
    static const float ST[2][5] = { { 0.5f, 0.74915354f, 1.0f, 1.4983071f, 2.0f },
                                    { 0.66741993f, 0.74915354f, 1.0f, 1.4983071f, 2.0f } };   /* the sub: no octave down */
    return ST[sub][(int)(v * 4.999f)];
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

static void pad_seed(tm_engine *e)
{
    int c = pick_seed(e);
    if (cell_wake(e, c))
        tm_emit(e, TM_EV_SEED, c, 0);
}

/* an octave, fifth or fourth answers a living note */
static void pad_echo(tm_engine *e, int src)
{
    int i, n = 0, dst, cand[TM_NCELL];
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
}

/* one move on the plate: seed a note, let one echo, or let one mutate to its neighbour */
static void pad_event(tm_engine *e)
{
    int src = pick_alive(e), dst;
    float p_seed = 0.2f + 0.6f * (1.0f - e->state[TM_MEMORY]);
    if (src < 0 || tm_rndf(e) < p_seed) {
        pad_seed(e);
        return;
    }
    if (tm_rndf(e) >= 0.1f + 0.8f * e->par[TM_P_MUTATE])
        pad_echo(e, src);
    else {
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

/* ------------------------------------------------------------------ triggers --- */
/* a voice's own knob (EDIT's second page), 0..1 */
static inline float dp(const tm_engine *e, int v, int which) { return e->par[TM_DP(v, which)]; }

/* a fall's time scaled: a per-sample multiplier that reaches 1/e in t seconds, made m times longer */
static inline float fall_by(const tm_engine *e, float d, float m)
{
    float t = 1.0f / ((1.0f - d) * e->sr);
    return 1.0f - 1.0f / (t * m * e->sr);
}

/* a voice's character: one of four */
static inline int vkind(const tm_engine *e, int v)
{
    return (int)(e->par[TM_PV(v, TM_VP_KIND)] * 3.999f);
}

static void kick_trigger(tm_engine *e, float vel, int step_in_bar)
{
    float en = e->state[TM_ENERGY], te = e->state[TM_TENSION], f0 = 47.0f + 230.0f + 90.0f * te;
    const float *q = e->vp[TM_V_KICK];
    /* its knobs: tune (half an octave each way), env (its length), tone (how far it sweeps, how hard it is driven) */
    float tune = tm_exp2(q[TM_VP_TUNE] - 0.5f), sweep = tm_exp2(2.4f * (q[TM_VP_TONE] - 0.5f));
    e->k_ph = 0;
    e->k_amp = vel;
    if (vel >= 0.7f)
        e->k_bar++;
    e->k_pe = 1.0f;
    e->k_att = 0.0f;
    e->k_ad = 1.0f - 1.0f / ((0.12f + 0.06f * en) * tm_exp2(2.0f * (q[TM_VP_ENV] - 0.5f)) * e->sr);
    e->k_pd = 1.0f - 1.0f / (0.013f * e->sr);        /* a fast fall: the knock */
    e->k_f1 = 47.0f * tune;
    e->k_f0 = f0 * tune + (f0 - 47.0f) * tune * (sweep - 1.0f);
    e->k_drive = 2.3f * tm_exp2(1.6f * (q[TM_VP_TONE] - 0.5f));
    e->k_click = vel;
    /* longer and harder is louder: the level gives half of that back */
    e->k_lvl = vp_lvl(q[TM_VP_LEVEL], 1.25f) * tm_exp2(-0.5f * (q[TM_VP_ENV] - 0.5f) - 0.6f * (q[TM_VP_TONE] - 0.5f));
    e->k_crush = 0;
    switch (vkind(e, TM_V_KICK)) {
    case 1:                              /* 808: round and long, a short way to fall, no click */
        e->k_f0 = e->k_f1 + 0.35f * (e->k_f0 - e->k_f1);
        e->k_pd = tm_fall(e, 0.045f);
        e->k_ad = 1.0f - (1.0f - e->k_ad) * 0.4f;
        e->k_drive *= 0.5f;
        e->k_click = 0.0f;
        e->k_lvl *= 1.1f;
        break;
    case 2:                              /* zap: a sine that falls from far above in a few milliseconds, clean */
        e->k_f0 = e->k_f1 + 9.0f * (e->k_f0 - e->k_f1);
        e->k_pd = tm_fall(e, 0.006f);
        e->k_ad = 1.0f - (1.0f - e->k_ad) * 1.6f;
        e->k_drive *= 0.5f;
        e->k_click = 0.0f;
        e->k_lvl *= 1.2f;
        break;
    case 3:                              /* dusty: overdriven, short, a longer rasp on the front, few bits */
        e->k_pd = tm_fall(e, 0.02f);
        e->k_ad = 1.0f - (1.0f - e->k_ad) * 1.4f;
        e->k_drive *= 1.7f;
        e->k_crush = 1;
        break;
    }
    {                                    /* its own four: CLICK, SNAP (how short and bright the click), DROP (how far the pitch falls), FALL (how fast) */
        static const float CK[4] = { 1.0f, 0.4f, 0.4f, 1.0f };
        e->k_click = vel * 2.0f * dp(e, TM_V_KICK, 0) * CK[vkind(e, TM_V_KICK)];
        e->k_cd = 1.0f - 0.015f * tm_exp2(4.0f * (dp(e, TM_V_KICK, 1) - 0.5f));
        if (e->k_crush)
            e->k_cd = 1.0f - (1.0f - e->k_cd) * 0.27f;
        e->k_f0 = e->k_f1 + (e->k_f0 - e->k_f1) * tm_exp2(3.0f * (dp(e, TM_V_KICK, 2) - 0.5f));
        e->k_pd = fall_by(e, e->k_pd, tm_exp2(3.0f * (dp(e, TM_V_KICK, 3) - 0.5f)));
    }
    e->duck_t = vel > e->duck_t ? vel : e->duck_t;
    if (vel > 0.5f)
        e->z_ad = e->z_choke;            /* unz: the kick shuts the open hat */
    tm_emit(e, TM_EV_KICK, (int)(vel * 127.0f), step_in_bar);
}

/* WHY STILL HERE (Aug 2022): one kick at 40 Hz, long, alone in its bar */
static void why_kick(tm_engine *e)
{
    e->k_ph = 0;
    e->k_amp = 0.9f;
    e->k_pe = 1.0f;
    e->k_att = 0.0f;
    e->k_ad = tm_fall(e, 0.8f);
    e->k_pd = tm_fall(e, 0.013f);
    e->k_f1 = 40.0f;
    e->k_f0 = 120.0f;
    e->k_drive = 2.2f;
    e->k_crush = 0;
    e->k_click = 0.0f;
    e->k_cd = 0.985f;
    e->k_lvl = 1.0f;                     /* as the preset: the kick's knobs do not reach it */
    e->duck_t = 1.0f;
    e->z_ad = e->z_choke;
}

static void bleep_note(tm_engine *e, int note, float cents, float cut, float cut_env, float res, float dec_s,
                       float gain, int honk)
{
    tm_bleep *b = &e->bl;
    b->inc = (uint32_t)(tm_note_hz(note) * (1.0f + 0.00057779f * cents) * e->hz2inc);
    b->amp = 1.0f;
    b->amp_d = tm_fall(e, dec_s * 1.6f + 0.03f);
    b->env = 1.0f;
    b->env_d = tm_fall(e, dec_s);
    b->cut = 6.2831853f * cut / e->sr;
    b->cut_env = 6.2831853f * cut_env / e->sr;
    b->q = 1.0f / res;
    b->gain = gain * (0.35f + 2.2f * b->q);      /* a sharper peak rings louder: keep the level */
    e->bl_fb = 820278331.0f;             /* 1.2 rad; the CALLs' phrases keep this whatever the bleep's kind */
    e->bl_glide = 1.0f;
    e->bl_trem_inc = 0;
    tm_emit(e, TM_EV_BLEEP, note, honk);
}

/* an ordinary bleep from the corridor; with the itch it is the same note every time, flat, its filter closing */
static void bleep_play(tm_engine *e, int note, int honk)
{
    float te = e->state[TM_TENSION], h = honk ? e->itch : 0.0f;
    const float *q = e->vp[TM_V_BLEEP];
    float tune = vp_step(q[TM_VP_TUNE], 0), tone = tm_exp2(2.4f * (q[TM_VP_TONE] - 0.5f));
    tm_bleep *b = &e->bl;
    bleep_note(e, note, -70.0f * h, (700.0f + 600.0f * te - 420.0f * h) * tone, (2200.0f - 1950.0f * h) * tone,
               6.0f + 6.0f * te + 14.0f * h,
               (0.09f + 0.10f * tm_rndf(e) + 0.08f * h) * tm_exp2(3.0f * (q[TM_VP_ENV] - 0.5f)),
               0.42f * (1.0f - 0.3f * h), honk);
    if (tune != 1.0f)
        b->inc = (uint32_t)((float)b->inc * tune);
    if (b->cut + b->cut_env > 0.85f)     /* the filter stays inside what it can do */
        b->cut_env = 0.85f - b->cut;
    b->amp = vp_lvl(q[TM_VP_LEVEL], 3.0f);
    switch (honk ? 0 : vkind(e, TM_V_BLEEP)) {       /* the itch's note stays the squelch */
    case 1:                              /* insect: high, rising, chopped into a trill */
        b->inc <<= 2;
        e->bl_fb = 0.0f;
        e->bl_glide = 1.0f + 0.693f / (0.09f * e->sr);
        e->bl_trem = 0;
        e->bl_trem_inc = (uint32_t)((28.0f + 22.0f * tm_rndf(e)) * e->hz2inc);
        b->amp_d = tm_fall(e, 0.16f);
        b->cut = 0.8f; b->cut_env = 0.0f; b->q = 1.2f; b->gain = 0.55f;
        break;
    case 2:                              /* blip: a bare sine */
        e->bl_fb = 0.0f;
        b->cut = 0.8f; b->cut_env = 0.0f; b->q = 1.2f; b->gain = 0.8f;
        break;
    case 3:                              /* zap: from two octaves up, falling through the note */
        b->inc <<= 2;
        e->bl_glide = 1.0f - 0.693f * 3.0f / (0.07f * e->sr);
        break;
    }
    {   /* its own four: RES (the peak), GRIT (how hard it feeds on itself), SWEEP (how far the filter is thrown); NOISE plays live */
        float g0 = b->gain / (0.35f + 2.2f * b->q);
        b->q *= tm_exp2(2.0f * (0.5f - dp(e, TM_V_BLEEP, 0)));
        if (b->q < 0.03f)
            b->q = 0.03f;
        if (b->q > 1.6f)                 /* past this the filter blows up at a high cutoff (INSECT and BLIP with RES low: NaN) */
            b->q = 1.6f;
        b->gain = g0 * (0.35f + 2.2f * b->q);
        e->bl_fb = (e->bl_fb > 0.0f ? e->bl_fb : 300000000.0f * (dp(e, TM_V_BLEEP, 1) > 0.5f)) * tm_exp2(3.0f * (dp(e, TM_V_BLEEP, 1) - 0.5f));
        b->cut_env *= tm_exp2(3.0f * (dp(e, TM_V_BLEEP, 2) - 0.5f));
        if (b->cut + b->cut_env > 0.85f)
            b->cut_env = 0.85f - b->cut;
    }
    e->bl_finc = (float)b->inc;
}

static void ping_start(tm_engine *e, tm_ping *p, float hz, float ratio, float idx, float idx_s, float dec_s, float amp)
{
    p->ph = p->ph_m = 0;
    p->inc = (uint32_t)(hz * e->hz2inc);
    p->inc_m = (uint32_t)(hz * ratio * e->hz2inc);
    p->idx = idx;
    p->idx_d = tm_fall(e, idx_s);
    p->amp = amp;
    p->amp_d = tm_fall(e, dec_s);
    p->bal = 0.6f * tm_rndf(e) - 0.3f;
}

static void tick_play(tm_engine *e)
{
    /* with its knobs in the middle and the first kind, as the preset: 2 to 2.5 kHz, ratio 5, 200 Hz deep, 20 ms */
    static const float HZ[4] = {1.0f, 0.42f, 0.11f, 1.9f}, RAT[4] = {5.0f, 1.41f, 0.5f, 7.3f}, IX[4] = {0.0f, 1.2f, 2.5f, 4.0f},
                       DEC[4] = {1.0f, 1.6f, 4.0f, 0.5f}, AMP[4] = {1.0f, 1.2f, 1.6f, 0.8f};
    const float *q = e->vp[TM_V_TICK];
    int k = vkind(e, TM_V_TICK);
    float r = tm_rndf(e), ch = dp(e, TM_V_TICK, 3) - 0.5f, ixk = dp(e, TM_V_TICK, 1) - 0.5f;
    float hz = (2000.0f + 500.0f * r) * HZ[k] * tm_exp2(2.0f * (q[TM_VP_TUNE] - 0.5f));
    float t = q[TM_VP_TONE] - 0.5f;          /* right of the middle it grows teeth; left, a hollow knock an octave under */
    float rat = tm_exp2(2.0f * (dp(e, TM_V_TICK, 0) - 0.5f)), ix = tm_exp2(2.0f * (dp(e, TM_V_TICK, 1) - 0.5f));    /* RATIO, INDEX */
    if (hz < 200.0f)
        hz = 200.0f;
    ping_start(e, &e->tk, hz, (t < 0.0f ? 0.5f : RAT[k]) * rat,
               (200.0f / (hz * 5.0f) + IX[k] + (t < 0.0f ? -5.0f * t : 9.0f * t)) * ix + (ixk > 0.0f ? 14.0f * ixk * ixk : 0.0f), 1.0f,
               0.02f * DEC[k] * tm_exp2(5.0f * (q[TM_VP_ENV] - 0.5f)), 0.085f * AMP[k] * vp_lvl(q[TM_VP_LEVEL], 4.0f));
    e->tk_base = (float)e->tk.inc;       /* CHIRP: right of the middle it falls from up to three octaves above; left, it rises from under */
    e->tk_ex = ch > 0.0f ? 14.0f * ch : 1.5f * ch;
    e->tk_exd = tm_fall(e, 0.012f);
    e->tk.bal *= 2.0f * dp(e, TM_V_TICK, 2) + 2.67f * tm_clamp(dp(e, TM_V_TICK, 2) - 0.5f, 0.0f, 0.5f);     /* PAN: from the middle to far out */
}

static void bell_play(tm_engine *e, int note)
{
    ping_start(e, &e->bell, tm_note_hz(note), 3.5f, 1.3f, 0.25f, 0.9f, 0.20f);
}

static void hat_play(tm_engine *e, int open)
{
    float de = e->state[TM_DENSITY];
    const float *q = e->vp[TM_V_HATS];
    e->h_amp = (open ? 0.15f : 0.062f + 0.04f * tm_rndf(e)) * vp_lvl(q[TM_VP_LEVEL], 4.0f);
    e->h_ad = tm_fall(e, (open ? 0.15f * tm_exp2(3.0f * (dp(e, TM_V_HATS, 2) - 0.5f)) : 0.018f + 0.02f * de) * tm_exp2(3.0f * (q[TM_VP_ENV] - 0.5f)));     /* OPEN */
    e->h_kind = vkind(e, TM_V_HATS);
    if (e->h_kind == 3) {                /* click: a millisecond or two, loud */
        e->h_ad = tm_fall(e, open ? 0.012f : 0.0025f);
        e->h_amp *= 2.6f;
    } else if (e->h_kind == 1) {         /* metal: two oscillators that will not agree */
        e->h_amp *= 0.8f;
        e->h_ph = e->h_phm = 0;
    } else if (e->h_kind == 2)           /* dusty: few samples a second */
        e->h_amp *= 1.4f;
    e->hat_n++;
#ifdef TM_HOST_TAPS
    e->hats++;
#endif
}

/* this bar's unz, by the knob as it stands now: under 0.6 each off-beat has its own threshold, over it all four */
static uint32_t unz_bits(const tm_engine *e)
{
    uint32_t m = 0;
    int i;
    if (e->quiet || e->swap || e->mute[TM_V_HATS] != 0)
        return 0;
    for (i = 0; i < 4; i++)
        if (e->par[TM_P_UNZ] > e->z_th[i])
            m |= 1u << (4 * i + 2);
    return m & ~e->hat_erode;
}

/* unz: the off-beat's own voice, loud and open, the second and the fourth a little harder; the kick shuts it */
static void unz_play(tm_engine *e, int s)
{
    const float *q = e->vp[TM_V_HATS];
    e->z_kind = vkind(e, TM_V_HATS);
    e->z_amp = (0.28f + 0.30f * e->par[TM_P_UNZ]) * ((s & 4) ? 1.0f : 0.86f) * vp_lvl(q[TM_VP_LEVEL], 1.5f)
               * (e->call >= 0 ? 0.4f : 1.0f);          /* under a memory it steps back; LEVEL lifts it half again, no more */
    e->z_ad = tm_fall(e, (e->z_kind == 3 ? 0.07f : 0.20f) * tm_exp2(2.0f * (q[TM_VP_ENV] - 0.5f)) * tm_exp2(2.0f * (dp(e, TM_V_HATS, 2) - 0.5f)));
    e->z_ph = e->z_phm = 0;
    e->hat_n++;
#ifdef TM_HOST_TAPS
    e->hats++;
#endif
}

static void crash(tm_engine *e)
{
    e->cr_amp = 0.11f;
    e->cr_ad = tm_fall(e, 0.9f);
}

/* the clap: three bursts of noise a hundredth apart, then the tail */
static void clap_play(tm_engine *e)
{
    e->cl_amp = 1.0f;
    e->cl_ad = tm_fall(e, 0.008f);
    e->cl_n = 2;
    e->cl_t = (int)(0.011f * e->sr);
    e->clap_n++;
}

/* the stab loop: phrygian around A, the flat second for dread */
static const uint8_t STAB_NOTE[6] = { 45, 45, 46, 52, 48, 57 };

static void stab_new(tm_engine *e, int all)
{
    int i;
    if (all) {                           /* a rhythm of K hits spread over sixteen, turned by a few steps */
        int k = 5 + (int)(tm_rnd(e) % 4u), rot = (int)(tm_rnd(e) & 15u);
        e->st_mask = 0;
        for (i = 0; i < 16; i++)
            if ((i * k) % 16 < k)
                e->st_mask |= (uint16_t)(1u << ((i + rot) & 15));
        for (i = 0; i < 16; i++)
            e->st_note[i] = STAB_NOTE[tm_rnd(e) % 3u];
    } else {                             /* one step changes: the loop is never quite the one before */
        i = (int)(tm_rnd(e) & 15u);
        if (tm_rnd(e) & 1u)
            e->st_mask ^= (uint16_t)(1u << i);
        e->st_note[i] = STAB_NOTE[tm_rnd(e) % 6u];
        if (!e->st_mask)
            e->st_mask = 0x0924;
    }
}

static void stab_play(tm_engine *e, int s)
{
    float hz = tm_note_hz(e->st_note[s]) * (e->heat > 0.7f ? 4.0f : 2.0f), te = e->state[TM_TENSION], en = e->state[TM_ENERGY];
    const float *q = e->vp[TM_V_CHORD];
    float len = tm_exp2(2.0f * (q[TM_VP_ENV] - 0.5f)), wide = tm_exp2(2.4f * (q[TM_VP_TONE] - 0.5f));    /* the chord's ENV and TONE are the loop's too */
    hz *= vp_step(q[TM_VP_TUNE], 0);
    switch (vkind(e, TM_V_CHORD)) {      /* the chord voice's character is the loop's too */
    case 0:                              /* acid: one voice an octave down, a filter that sings */
        hz *= 0.5f; e->st_fb = 820278331.0f; e->st_res = 0.09f; e->st_drv = 2.6f; e->st_out = 0.75f; wide *= 0.8f; len *= 1.3f;
        break;
    case 1:                              /* tone: a bare sine, short */
        e->st_fb = 0.0f; e->st_res = 0.9f; e->st_drv = 1.0f; e->st_out = 1.1f; wide *= 4.0f; len *= 0.6f;
        break;
    case 2:                              /* buzz: down an octave and driven flat, the filter nearly shut */
        hz *= 0.5f; e->st_fb = 820278331.0f; e->st_res = 0.5f; e->st_drv = 11.0f; e->st_out = 0.5f; wide *= 0.55f; len *= 1.2f;
        break;
    default:                             /* bright: two saws a hair apart */
        e->st_fb = 820278331.0f; e->st_res = 0.35f; e->st_drv = 1.5f; e->st_out = 1.0f;
        break;
    }
    e->st_inc[0] = (uint32_t)(hz * 0.997f * e->hz2inc);
    e->st_inc[1] = (uint32_t)(hz * 1.003f * e->hz2inc);
    e->st_amp = 1.0f;
    e->st_ad = tm_fall(e, (0.07f + 0.10f * e->rise + 0.05f * te) * len);
    e->st_env = 1.0f;
    e->st_ed = tm_fall(e, (0.045f + 0.04f * en) * len);
    /* the filter opens with tension and with a build, and closes in a break */
    e->st_cut = 6.2831853f * (350.0f + 2600.0f * e->st_open * (0.25f + 0.75f * te)) / e->sr * wide;
}

static void clang_play(tm_engine *e, float amp)
{
    static const float HZ[4] = { 233.08f, 311.13f, 415.3f, 554.37f };
    float hz = HZ[tm_rnd(e) & 3u];
    if (e->off >> TM_NV & 1u)            /* the world is muted */
        return;
    e->clang.ph = e->clang.ph_m = 0;
    e->clang.inc = (uint32_t)(hz * e->hz2inc);
    e->clang.inc_m = (uint32_t)(hz * 2.7566f * e->hz2inc);
    e->clang.idx = 3.2f;
    e->clang.idx_d = tm_fall(e, 0.5f);
    e->clang.amp = amp;
    e->clang.amp_d = tm_fall(e, 1.6f);
    e->clang.bal = 1.2f * tm_rndf(e) - 0.6f;
}

/* a note of the rolling bass, at the sub's pitch */
/* the roll's shape for the next eight bars: straight, a gallop, the off-beat, or broken */
static void roll_new(tm_engine *e)
{
    static const uint16_t SHAPE[4] = { 0xEEEE, 0xCCCC, 0xC444, 0xEEEE };
    float en = e->state[TM_ENERGY], r = tm_rndf(e);
    int i;
    e->r_shape = e->wall > 0.45f || r < 0.25f + 0.35f * en ? 0 : r < 0.62f + 0.2f * en ? 1 : r < 0.85f ? 2 : 3;
    e->r_mask = SHAPE[e->r_shape];
    e->r_flat = e->r_oct = 0;
    if (e->r_shape == 3)                 /* broken: two notes fall out, and it limps */
        for (i = 0; i < 2; i++)
            e->r_mask &= (uint16_t)~(1u << (1u + (tm_rnd(e) % 15u)));
    if (tm_rndf(e) < 0.45f)              /* a note leans on the flat second, the stab's dread */
        e->r_flat = (uint16_t)(1u << (tm_rnd(e) & 1u ? 11u : 15u));
    if (tm_rndf(e) < 0.3f)               /* and the last 16th of the bar jumps the octave */
        e->r_oct = 0x8000u;
}

/* BASS: the shapes that are not the machine's own roll (from the Low End Lab): a pulse on the off-beat, the bunker's
 * line, and two loops shorter than the bar, which walk against the kick. Returns 1 when step s of the bar has a note */
static int bass_at(tm_engine *e, int s, uint32_t step)
{
    static const struct { uint8_t len; uint16_t mask; int8_t at[2], semi[2]; float ring; } B[4] = {
        { 16, 0x4444, { 14, -1 }, { -2, 0 }, 0.17f },      /* OFFBEAT: 2 6 10 14, the last a tone down, long */
        { 16, 0x4C44, { 11, -1 }, { 3, 0 }, 0.10f },       /* BUNKER: 2 6 10 11 14, the 11th a minor third up */
        { 12, 0x05AD, { 3, 7 }, { -2, 3 }, 0.085f },       /* PHASE 12: 0 2 3 5 7 8 10 */
        { 7, 0x002D, { 5, -1 }, { -2, 0 }, 0.10f },        /* LIMP 7: 0 2 3 5 */
    };
    int z = (int)(e->par[TM_P_BASS] * 4.999f), i, k;
    e->r_ratio = 1.0f;
    e->r_long = 0.075f;
    if (z == 0)
        return (int)(e->r_mask >> s & 1u);
    i = (int)(B[z - 1].len == 16 ? (uint32_t)s : step % B[z - 1].len);
    if (!(B[z - 1].mask >> i & 1u))
        return 0;
    for (k = 0; k < 2; k++)
        if (B[z - 1].at[k] == i)
            e->r_ratio = tm_exp2((float)B[z - 1].semi[k] * (1.0f / 12.0f));
    e->r_long = B[z - 1].ring;
    return 1;
}

static void roll_play(tm_engine *e, int s)
{
    float p = e->par[TM_P_PLUCK];
    int own = e->par[TM_P_BASS] * 4.999f < 1.0f;
    e->r_inc = (uint32_t)(e->s_hz * e->s_tune * e->r_ratio * (!own ? 1.0f : e->r_oct >> s & 1u ? 2.0f : e->r_flat >> s & 1u ? 1.0594631f : 1.0f) * e->hz2inc);
    e->r_ph = 0;
    e->r_amp = (s & 3) == 2 ? 1.0f : 0.8f;   /* the off-beat leads */
    e->r_ad = tm_fall(e, e->r_long);
    e->r_env = 1.0f;
    e->r_ed = tm_fall(e, 0.022f + 0.03f * p);
    e->r_sweep = 6.2831853f * (250.0f + 1500.0f * p * p) / e->sr;
}

static void chord_play(tm_engine *e)
{
    int i, k = 0;
    const float *q = e->vp[TM_V_CHORD];
    float tune = vp_step(q[TM_VP_TUNE], 0), len = tm_exp2(3.0f * (q[TM_VP_ENV] - 0.5f));
    for (i = 0; i < 4; i++)
        if (e->s_note == 33 + SUB_OFS[i])
            k = i;
    for (i = 0; i < 4; i++) {
        float cents = 6.0f * tm_rndf(e) - 3.0f;
        e->c_inc[i] = (uint32_t)(tm_note_hz(CHORD[k][i]) * tune * (1.0f + 0.00057779f * cents) * e->hz2inc);
    }
    e->c_amp = vp_lvl(q[TM_VP_LEVEL], 4.0f);
    e->c_ad = tm_fall(e, 0.50f * len);
    e->c_env = 1.0f;
    e->c_ed = tm_fall(e, 0.14f * len);
    e->c_q = 0.7f; e->c_sweep = 1.0f; e->c_rng = 2.4f;
    switch (vkind(e, TM_V_CHORD)) {
    case 0: e->c_fb = 615208748.0f; e->c_drv = 3.0f; e->c_tk = 0.7f;                 /* acid: the filter rings and the envelope throws it wide */
            e->c_q = 0.14f; e->c_sweep = 2.6f; e->c_rng = 4.4f; break;
    case 1: e->c_fb = 0.0f; e->c_drv = 0.0f; e->c_tk = 3.0f; break;                  /* tone: four sines */
    case 2: e->c_fb = 615208748.0f; e->c_drv = 9.0f; e->c_tk = 0.4f; break;          /* buzz */
    default: e->c_fb = 615208748.0f; e->c_drv = 0.0f; e->c_tk = 1.0f; break;         /* bright: the dub chord */
    }
    e->c_tone = tm_exp2(e->c_rng * (q[TM_VP_TONE] - 0.5f)) * e->c_tk;
    if (e->c_drv > 0.0f)                 /* the dark ones sit an octave down */
        for (i = 0; i < 4; i++)
            e->c_inc[i] >>= 1;
    {   /* its own four. METAL bends the notes off their intervals; SWELL lets it come in over up to six seconds; BITE
         * sharpens the filter; HOLLOW rings it through two combs on the root and the fifth, an octave down */
        static const float MR[4] = { 0.0f, 0.062f, -0.094f, 0.17f };
        float m = dp(e, TM_V_CHORD, 1), sw = dp(e, TM_V_CHORD, 2), hz = tm_note_hz(CHORD[k][0] - 12);
        for (i = 1; i < 4; i++)
            e->c_inc[i] = (uint32_t)((float)e->c_inc[i] * (1.0f + m * MR[i]));
        sw = 6.0f * sw * sw;
        e->c_rise = sw > 0.005f ? 0.0f : 1.0f;
        e->c_ri = sw > 0.005f ? 1.0f / (sw * e->sr) : 0.0f;
        if (sw > 0.005f)
            e->c_ad = tm_fall(e, 0.5f * len + 1.2f * sw);
        e->c_q *= tm_exp2(3.0f * (0.5f - dp(e, TM_V_CHORD, 3)));
        if (e->c_q < 0.04f)
            e->c_q = 0.04f;
        e->cb_d[0] = (int)(e->sr / hz + 0.5f);
        e->cb_d[1] = (int)(e->sr / (hz * 1.4983f) + 0.5f);
        for (i = 0; i < 2; i++)
            if (e->cb_d[i] >= (int)e->cb[i].len)
                e->cb_d[i] = (int)e->cb[i].len - 1;
    }
    e->chord_root = CHORD[k][0];
    tm_emit(e, TM_EV_CHORD, CHORD[k][0], 0);
}

static void swell_play(tm_engine *e, int slot, int note, float att, float dec, float sus, float rel)
{
    tm_swell *s = &e->sw[slot];
    float hz = tm_note_hz(note);
    s->inc[0] = (uint32_t)(hz * e->hz2inc);
    s->inc[1] = (uint32_t)(hz * 1.0046318f * e->hz2inc);     /* 8 cents up and down */
    s->inc[2] = (uint32_t)(hz * 0.9953896f * e->hz2inc);
    s->att = 1.0f / (att * e->ctrl_rate);
    s->dec = (1.0f - sus) / (dec * e->ctrl_rate);
    s->sus = sus;
    s->rel = 1.0f - 4.0f / (rel * e->ctrl_rate);
    s->stage = 1;
}

/* ----------------------------------------------------------------- the CALLs --- */
static void call_bar(tm_engine *e)
{
    int b = e->call_bar++;
    if (b >= 4) {
        tm_emit(e, TM_EV_CALL, e->call, 0);
        e->call = -1;
        e->phase_hold = 2;
        e->call_bars = 165 + (int)(tm_rnd(e) % 100u);    /* the next one in five to eight minutes */
        return;
    }
    switch (e->call) {
    case TM_CALL_UNCLE:                  /* UNCLE HANDSOME (Dec 2025): G2, then A2, slow */
        if (b == 0)
            swell_play(e, 0, 43, 3.0f, 2.0f, 0.30f, 5.0f);
        if (b == 1)
            swell_play(e, 1, 45, 2.5f, 1.5f, 0.25f, 4.0f);
        break;
    case TM_CALL_STEREO:                 /* STEREO BAPTISM (~2003): A2, then E3 */
        if (b == 0)
            swell_play(e, 0, 45, 2.0f, 1.5f, 0.50f, 4.0f);
        if (b == 1)
            swell_play(e, 1, 52, 1.5f, 1.0f, 0.40f, 3.0f);
        break;
    case TM_CALL_WHY:
        if (b == 0 || b == 2)
            why_kick(e);
        break;
    default:
        break;                           /* the phrases play from step_tick */
    }
}

void tm_call(tm_engine *e, int which)
{
    if (which < 0 || which >= TM_NCALL || e->call >= 0)
        return;
    e->call_bars = 0;
    e->call_bag = 1 << which;
}

/* ----------------------------------------------------------------- the clock --- */
/* the arranger: one state for the whole, and the voices decide within it. FOUNDATION is the bones alone; DEVELOPMENT brings
 * one percussion voice (the hats or the tick) and the pad under it; PEAK takes the pad away and brings the chord and the
 * bleep, one of them in front; RELEASE takes it all away but a little of the pad. A section is whole phrases of 16 bars
 * and changes only on a 16-bar line. A voice that leaves rests 16 to 32 bars before it may return; a voice comes in only
 * after another has left (a bar line of four between them), and one that came in stays at least 16 bars. The kick and the
 * sub are never its business; a hand's mute and level are above it (vgain), and a voice a hand holds stays (tm_keep). */
static const char *const SEC_NAME[TM_NSEC] = { "FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE" };
const char *tm_sec_name(int sec) { return sec >= 0 && sec < TM_NSEC ? SEC_NAME[sec] : "?"; }

static const float SEC_DROP[TM_NSEC] = { 0.0f, 0.6f, 1.6f, 0.0f };

static int bits(uint32_t m) { int n = 0; for (; m; m &= m - 1u) n++; return n; }

static void ar_aim(tm_engine *e, int v, float to, int bars)
{
    float ticks = (float)bars * 16.0f * e->step_len / (float)TM_CTRL;
    e->ar_to[v] = to;
    e->ar_inc[v] = 1.0f / (ticks > 1.0f ? ticks : 1.0f);
    e->pend[v] = 0;
    if (to > 0.0f && !(e->cast >> v & 1u)) {
        e->cast |= (uint8_t)(1u << v);
        e->age[v] = 0;
        tm_emit(e, TM_EV_CAST, v, 1);
    } else if (to <= 0.0f && (e->cast >> v & 1u)) {
        e->cast &= (uint8_t)~(1u << v);
        e->rest[v] = (int16_t)(16 + 4 * (int)(tm_rnd(e) % 5u));
        tm_emit(e, TM_EV_CAST, v, 0);
        if (!(e->cast & 0x7cu))
            tm_emit(e, TM_EV_CAST, TM_NV, 0);
    }
}

/* the bleep's motif: three to five notes in the call's bar, each a step or two from the last; it is repeated far more
 * often than it changes */
static void mo_new(tm_engine *e)
{
    int i, c2, c = 3 + (int)(tm_rnd(e) % 4u);
    uint16_t used = 0;
    e->mo_n = (uint8_t)(3 + tm_rnd(e) % 3u);
    for (i = 0; i < e->mo_n; i++) {
        int st;
        do st = (int)(tm_rnd(e) % 14u) + (tm_rnd(e) & 1u ? 0 : (int)(tm_rnd(e) & 1u)); while (used >> st & 1u);
        used |= (uint16_t)(1u << st);
    }
    for (i = 0, c2 = 0; i < 16; i++)
        if (used >> i & 1u)
            e->mo_step[c2++] = (uint8_t)i;
    for (i = 0; i < e->mo_n; i++) {
        e->mo_note[i] = (uint8_t)c;
        c += (int)(tm_rnd(e) % 5u) - 2;
        c = c < 3 ? 4 : c > 9 ? 8 : c;
    }
    e->mo_on = 1;
}

static void mo_vary(tm_engine *e)        /* at the top of each call: mostly nothing */
{
    float r = tm_rndf(e);
    int i = (int)(tm_rnd(e) % e->mo_n);
    if (r < 0.03f)
        mo_new(e);
    else if (r < 0.20f) {                /* one note moves to its neighbour */
        int c = e->mo_note[i] + (tm_rnd(e) & 1u ? 1 : -1);
        e->mo_note[i] = (uint8_t)(c < 3 ? 4 : c > 9 ? 8 : c);
    } else if (r < 0.27f) {              /* one note comes a 16th early or late, if the place is free */
        int st = e->mo_step[i] + (tm_rnd(e) & 1u ? 1 : -1), k, free = st >= 0 && st < 16;
        for (k = 0; k < e->mo_n && free; k++)
            free = e->mo_step[k] != st;
        if (free && (i == 0 || st > e->mo_step[i - 1]) && (i == e->mo_n - 1 || st < e->mo_step[i + 1]))
            e->mo_step[i] = (uint8_t)st;
    }
}

static void mo_keep(tm_engine *e, int restore)   /* a peak: half the time the old motif comes back */
{
    int i;
    if (restore && e->mo_old_n) {
        uint8_t n = e->mo_n, st[6], no[6];
        for (i = 0; i < 6; i++) { st[i] = e->mo_step[i]; no[i] = e->mo_note[i]; e->mo_step[i] = e->mo_old_step[i]; e->mo_note[i] = e->mo_old_note[i]; }
        e->mo_n = e->mo_old_n;
        for (i = 0; i < 6; i++) { e->mo_old_step[i] = st[i]; e->mo_old_note[i] = no[i]; }
        e->mo_old_n = n;
        return;
    }
    for (i = 0; i < 6; i++) { e->mo_old_step[i] = e->mo_step[i]; e->mo_old_note[i] = e->mo_note[i]; }
    e->mo_old_n = e->mo_n;
    mo_new(e);
}

static int ar_free(tm_engine *e, int v) { return e->rest[v] <= 0 && !(e->cast >> v & 1u); }

/* bring a voice in now or after a few bars (once another has had time to leave) */
static void ar_want(tm_engine *e, int v, float to, int wait)
{
    e->sec_set |= (uint8_t)(1u << v);
    if (e->keep[v] > 0)
        return;                          /* it is in a hand already */
    if ((e->cast >> v & 1u) || wait <= 0)
        ar_aim(e, v, to, (e->cast >> v & 1u) ? 8 : 8 + 8 * (int)(tm_rnd(e) % 2u));
    else {
        e->pend[v] = (int8_t)wait;
        e->pend_to[v] = to;
    }
}

static void ar_sec(tm_engine *e, int sec, int bones)
{
    float d = e->par[TM_P_DENSITY];
    int v, n, wait = 0, bar = (int)(e->step / 16u), budget;
    static const uint8_t PH_LO[TM_NSEC] = { 1, 2, 2, 1 }, PH_HI[TM_NSEC] = { 2, 3, 3, 2 };
    uint8_t was = e->cast;
    e->sec = (uint8_t)sec;
    e->sec_set = 0;
    e->sec_age = 0;
    n = PH_LO[sec] + (int)(tm_rnd(e) % (uint32_t)(PH_HI[sec] - PH_LO[sec] + 1));
    if (sec == TM_SEC_PEAK && d > 0.66f) n++;            /* dense: the peak is longer; sparse: the bones are */
    if (sec == TM_SEC_FOUND && d < 0.33f) n++;
    e->sc_bars = 16 * n - (bar & 15);
    budget = sec == TM_SEC_DEVEL ? 2 : sec == TM_SEC_PEAK ? 3 : sec == TM_SEC_RELEASE ? 1 : 0;
    if (d < 0.25f && budget > 1) budget--;
    if (e->rage > 0.6f && sec >= TM_SEC_DEVEL) budget++;
    /* first who leaves: everything the new section does not want, over 4 to 8 bars (at once to the bones) */
    {
        uint8_t keepm = 0;
        if (sec == TM_SEC_DEVEL) keepm = (uint8_t)((1u << TM_V_HATS) | (1u << TM_V_TICK) | (1u << TM_V_PAD));
        if (sec == TM_SEC_PEAK) keepm = (uint8_t)((1u << TM_V_HATS) | (1u << TM_V_TICK) | (1u << TM_V_CHORD) | (1u << TM_V_BLEEP));
        if (sec == TM_SEC_RELEASE) keepm = (uint8_t)(1u << TM_V_PAD);
        if (sec == TM_SEC_PEAK && (e->cast >> TM_V_HATS & 1u) && (e->cast >> TM_V_TICK & 1u))
            keepm &= (uint8_t)~(1u << TM_V_TICK);          /* one percussion voice is enough */
        for (v = TM_V_PAD; v < TM_NV; v++) {
            e->pend[v] = 0;
            if ((was >> v & 1u) && !(keepm >> v & 1u) && e->keep[v] <= 0) {
                ar_aim(e, v, 0.0f, bones ? 1 : 4 + 4 * (int)(tm_rnd(e) % 2u));
                wait = 4;                /* and who comes, comes after */
            }
        }
    }
    for (v = TM_V_PAD; v < TM_NV; v++)
        if (e->keep[v] > 0) budget--;    /* what a hand holds is part of the crowd */
    if (sec == TM_SEC_DEVEL && budget > 0) {
        int p = (e->cast >> TM_V_TICK & 1u) ? TM_V_TICK : (e->cast >> TM_V_HATS & 1u) ? TM_V_HATS
              : tm_rnd(e) % 3u ? TM_V_HATS : TM_V_TICK;
        if (!(e->cast >> p & 1u) && !ar_free(e, p))
            p = p == TM_V_HATS ? TM_V_TICK : TM_V_HATS;
        if ((e->cast >> p & 1u) || ar_free(e, p)) {
            ar_want(e, p, 0.65f + 0.1f * tm_rndf(e), wait);
            budget--;
            wait += 8;
        }
        if (budget > 0 && ((e->cast >> TM_V_PAD & 1u) || ar_free(e, TM_V_PAD)))
            ar_want(e, TM_V_PAD, 0.3f, wait);            /* the texture comes after the rhythm, a line of eight later */
        e->fg = -1;
    } else if (sec == TM_SEC_PEAK) {
        int p = (e->cast >> TM_V_TICK & 1u) && !(e->cast >> TM_V_HATS & 1u) ? TM_V_TICK : TM_V_HATS;
        int lead = tm_rnd(e) % 3u ? TM_V_BLEEP : TM_V_CHORD;
        if (budget > 0) { ar_want(e, p, 0.8f, (e->cast >> p & 1u) ? 0 : wait); budget--; }
        if (budget > 0) { ar_want(e, lead, 1.0f, wait); budget--; }
        if (budget > 0) ar_want(e, lead == TM_V_BLEEP ? TM_V_CHORD : TM_V_BLEEP, 0.6f, wait + 4);
        e->fg = (int8_t)lead;
        mo_keep(e, (int)(tm_rnd(e) & 1u));               /* a new idea for the peak, or the one from before comes back */
    } else if (sec == TM_SEC_RELEASE) {
        if (budget > 0 && ((e->cast >> TM_V_PAD & 1u) || e->rest[TM_V_PAD] <= 8))
            ar_want(e, TM_V_PAD, 0.22f, wait);
        e->fg = -1;
    } else
        e->fg = -1;
    e->sc_n = bits(e->sec_set);
    tm_emit(e, TM_EV_SEC, sec, e->sc_bars > 255 ? 255 : e->sc_bars);
}

static void ar_scene(tm_engine *e, int bones)    /* the next section; to the bones: FOUNDATION at once */
{
    int nx = bones ? TM_SEC_FOUND : e->sec_next;
    ar_sec(e, nx, bones);
    e->sec_next = nx == TM_SEC_FOUND ? TM_SEC_DEVEL
                : nx == TM_SEC_DEVEL ? (tm_rndf(e) < 0.8f ? TM_SEC_PEAK : TM_SEC_RELEASE)  /* sometimes it builds and gives it back unspent */
                : nx == TM_SEC_PEAK ? TM_SEC_RELEASE
                : (tm_rndf(e) < 0.6f ? TM_SEC_FOUND : TM_SEC_DEVEL);
}

/* inside a section, on the 8-bar lines: the percussion voices may trade places, and in a peak the front may pass to the
 * other one (the call answered); the one that leaves goes first */
static void ar_local(tm_engine *e)
{
    int h = TM_V_HATS, t = TM_V_TICK;
    if (e->sec == TM_SEC_DEVEL && tm_rndf(e) < 0.3f) {
        int out = (e->sec_set >> h & 1u) ? h : (e->sec_set >> t & 1u) ? t : -1, in = out == h ? t : h;
        if (out >= 0 && e->age[out] >= 16 && e->keep[out] <= 0 && ar_free(e, in)) {
            ar_aim(e, out, 0.0f, 4);
            e->sec_set = (uint8_t)((e->sec_set & ~(1u << out)) | (1u << in));
            e->pend[in] = 4;
            e->pend_to[in] = 0.65f + 0.1f * tm_rndf(e);
        }
    } else if (e->sec == TM_SEC_PEAK && e->fg >= 0 && tm_rndf(e) < 0.25f) {
        int o = e->fg == TM_V_BLEEP ? TM_V_CHORD : TM_V_BLEEP;
        if ((e->cast >> o & 1u) && e->age[e->fg] >= 16) {
            if (e->keep[e->fg] <= 0) ar_aim(e, e->fg, 0.55f, 8);
            if (e->keep[o] <= 0) ar_aim(e, o, 1.0f, 8);
            e->fg = (int8_t)o;
        }
    }
}

static void cast_bar(tm_engine *e, uint32_t bar)
{
    int v;
    for (v = TM_V_PAD; v < TM_NV; v++) {
        if (e->rest[v] > 0) e->rest[v]--;
        if ((e->cast >> v & 1u) && e->age[v] < 30000) e->age[v]++;
        if (e->keep[v] > 0 && --e->keep[v] == 0 && !(e->sec_set >> v & 1u) && !e->cast_free)
            ar_aim(e, v, 0.0f, 8);       /* the hand let go: the section has it back */
    }
    if (e->sec_age < 30000) e->sec_age++;
    if (e->cast_free || e->call >= 0 || e->dark != 0 || e->hush || e->ten > 0)
        return;
    for (v = TM_V_PAD; v < TM_NV; v++)   /* who waited for another to leave comes in on a line of four */
        if (e->pend[v] > 1)
            e->pend[v]--;
        else if (e->pend[v] == 1 && (bar & 3u) == 0)
            ar_aim(e, v, e->pend_to[v], 8 + 8 * (int)(tm_rnd(e) % 2u));
    if (--e->sc_bars <= 0 && (bar & 15u) == 0)
        ar_scene(e, 0);
    else if (e->sc_bars <= 0)
        e->sc_bars = 1;                  /* it waits for the line */
    else if ((bar & 7u) == 0)
        ar_local(e);
}

void tm_bones(tm_engine *e)
{
    int v;
    for (v = TM_V_PAD; v < TM_NV; v++)
        e->keep[v] = 0;
    ar_scene(e, 1);
}

void tm_keep(tm_engine *e, int voice, int bars)
{
    if (voice < TM_V_PAD || voice >= TM_NV)
        return;
    if (e->keep[voice] < bars)
        e->keep[voice] = bars;
    if (e->ar_to[voice] < 0.6f)
        ar_aim(e, voice, 0.75f, 1);
}

/* the temper, a bar at a time */
static void temper_bar(tm_engine *e, uint32_t bar)
{
    float t = e->par[TM_P_TEMPER];
    int n = e->k_bar, f = e->fits > 3 ? 3 : e->fits;
    e->k_bar = 0;
    e->hush = 0;
    if (t <= 0.0f) {
        e->rage = 0.0f;
        e->eco = e->rot = 0;
        e->ten = e->hunger = 0;
        return;
    }
    if (e->call >= 0 || e->dark != 0 || bar < 4)
        return;                          /* a memory and the dark are not its doing */
    if (e->ten > 0) {
        if (--e->ten == 0) {
            ar_scene(e, 1);              /* to the bones, and the rest one at a time; what a hand holds stays */
            e->back = 1 + (e->fits & 1); /* it comes back: quietly the first time, with THE WALL the second, quietly the third */
            e->rage = 0.12f * (float)f;  /* and angrier than it began the last time */
            if (e->fits >= 3) {          /* three fits and it is spent: a long peace, and it begins again from nothing */
                e->fits = 0;
                e->rage = -0.6f;
            }
            e->hunger = 0;
        }
        return;
    }
    if (n == 0 && e->hunger < 16)
        e->hunger++;                     /* silence is counted, and paid for when the kick returns */
    e->rage += t * (0.004f + 0.0012f * (float)n) * (1.0f + 0.5f * (float)f) * (1.0f + 0.1f * e->grudge);
    e->grudge *= 0.997f;
    if (e->rage < 0.0f)
        e->eco = e->rot = 0;
    if (e->rage > 0.2f) {                /* the kick's children: rule 30 round the bar, sown again from the kick every 8 bars */
        uint16_t o = e->eco;
        if (!o || !(bar & 7u))
            o = e->k_show ? e->k_show : 0x1111;
        e->eco = (uint16_t)((uint16_t)(o << 1 | o >> 15) ^ (o | (uint16_t)(o >> 1 | o << 15)));
    } else
        e->eco = 0;
    if (e->rage <= 0.6f)
        e->rot = 0;
    else if (tm_rndf(e) < 1.5f * (e->rage - 0.6f))
        e->rot ^= (uint16_t)(1u << (1u + tm_rnd(e) % 15u));      /* a step of the kick's bar turns over; never the one */
    if (e->rage >= 1.0f && e->since < (uint32_t)(4.0f * e->ctrl_rate))
        e->rage = 1.0f;                  /* it waits for the hand to let go (Evan's 2026-12-12 session: a fit ate the hats he was turning) */
    else if (e->rage >= 1.0f) {
        e->hush = 1;
        e->ten = 8 + 4 * f;
        e->fits++;
        e->rage = 0.0f;
        e->eco = e->rot = 0;
        tm_emit(e, TM_EV_FIT, e->fits, e->ten);
    }
}

static void bar_start(tm_engine *e, uint32_t bar)
{
    int pb = (int)(bar % 32u), in_drop, i, quiet, tender;
    float en = e->state[TM_ENERGY], de = e->state[TM_DENSITY], te = e->state[TM_TENSION];
    float fresh = e->since < (uint32_t)(180.0f * e->ctrl_rate) ? 1.0f : 0.0f;   /* hands were here lately */

    for (i = 0; i < TM_NV; i++) {
        if (e->mute[i] > 0)
            e->mute[i]--;
        if (e->dust[i] > 0)
            e->dust[i]--;
    }
    if (e->phase_hold > 0)
        e->phase_hold--;
    temper_bar(e, bar);
    tender = e->hush || e->ten > 0;
    cast_bar(e, bar);

    if (pb == 0) {                       /* a new 32-bar phrase: where does the kick step out? */
        int on;
        e->drop_start = -1;
        if (bar == 0) {
            e->drop_start = 0;           /* the first four bars are pad and sub only */
            e->drop_len = 4;
        } else if (tm_rndf(e) < (0.3f + 0.4f * (1.0f - en)) * 2.0f * e->par[TM_P_DROPS]
                                * (e->cast_free ? 1.0f : e->sec == TM_SEC_PEAK && e->sec_age < 8 ? 0.0f : SEC_DROP[e->sec])) {
            /* breaks belong to the peak, once it has been here a while: the bones need none */
            static const uint8_t LEN[4] = { 4, 8, 8, 16 };
            e->drop_len = LEN[tm_rnd(e) & 3u];
            e->drop_start = 8 * (int)(tm_rnd(e) & 3u) + 8 - e->drop_len;   /* it ends on an 8-bar line */
            if (e->drop_start < 4)
                e->drop_start = 32 - e->drop_len;    /* a long break ends the phrase, after a build */
        }
        e->clap_on = tm_rndf(e) < e->par[TM_P_CLAP] * (0.5f + 0.8f * en);
        on = e->itch > 0.05f || e->dust[TM_V_TICK] > 0 || tm_rndf(e) < 0.2f + 0.4f * de * (1.0f - 0.5f * e->settle);
        if (on != e->tk_on) {            /* the tick comes and goes by the phrase; the itch keeps it */
            e->tk_on = on;
            tm_emit(e, TM_EV_TICK, on, 0);
        }
    }
    if (e->itch > 0.05f && !e->tk_on) {
        e->tk_on = 1;
        tm_emit(e, TM_EV_TICK, 1, 1);
    }
    if ((pb == 0 || pb == 16 || e->dust[TM_V_SUB] > 0) && bar > 0 && (e->dust[TM_V_SUB] > 0 || tm_rndf(e) < 0.35f)) {
        float r = tm_rndf(e);            /* the sub moves rarely, and holds */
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

    if (!e->cast_free && pb == e->drop_start && bar >= 4
        && (SEC_DROP[e->sec] == 0.0f || (e->sec == TM_SEC_PEAK && e->sec_age < 8)))
        e->drop_start = -1;              /* a break planned earlier in the phrase falls where the section wants none */
    if (!e->cast_free && e->sec == TM_SEC_DEVEL && e->sec_next == TM_SEC_PEAK && e->sc_bars == 4 && !tender
        && e->par[TM_P_DROPS] > 0.0f && !(e->drop_start >= 0 && pb < e->drop_start + e->drop_len)) {
        e->drop_start = pb;              /* the development's last four bars break, and build, and the peak lands with THE WALL */
        e->drop_len = 4;
    }
    in_drop = (e->drop_start >= 0 && pb >= e->drop_start && pb < e->drop_start + e->drop_len) || tender;     /* it lost it: no floor */
    if (in_drop && pb == e->drop_start)
        tm_emit(e, TM_EV_DROP, e->drop_len, 0);
    /* the break: two bars build toward it, the world swells in it, and the floor comes back with a crash */
    e->brk_to = in_drop && bar >= 4 ? 1.0f : 0.0f;
    e->rise_to = 0.0f;
    if (e->drop_start >= 4 && pb < e->drop_start && pb >= e->drop_start - 2)
        e->rise_to = pb == e->drop_start - 1 ? 1.0f : 0.5f;
    if (in_drop && bar >= 4 && pb >= e->drop_start + e->drop_len - 2)        /* and its last bars build again */
        e->rise_to = pb == e->drop_start + e->drop_len - 1 ? 1.0f : 0.5f;
    if (tender)                          /* the last two tender bars build, when it will come back with THE WALL */
        e->rise_to = e->hush || (e->fits & 1) ? 0.0f : e->ten == 1 ? 1.0f : e->ten == 2 ? 0.5f : 0.0f;
    i = e->was_brk;
    e->was_brk = in_drop && bar >= 4;
    if (i && !e->was_brk && !e->cast_free && e->sec == TM_SEC_RELEASE && e->sec_age <= 1)
        tm_emit(e, TM_EV_WALL, 6, 1);    /* the peak's last break was its release: the kick is simply there again, no wall */
    else if (i && !e->was_brk && e->back == 2) {      /* back from a fit, quietly: the kick is simply there again */
        e->back = 0;
        tm_emit(e, TM_EV_WALL, 6, 1);
    } else if (i && !e->was_brk && e->call != TM_CALL_WHY && e->dark == 0) {
        crash(e);
        e->wall = 1.0f;
        tm_emit(e, TM_EV_WALL, e->back ? 6 : 0, 0);
        e->back = 0;
        if (e->par[TM_P_CLANG] > 0.0f)
            clang_play(e, 0.16f * e->par[TM_P_CLANG]);
        stab_new(e, 1);                  /* and another loop */
    } else if ((bar & 7u) == 7u)
        stab_new(e, 0);
    if ((bar & 7u) == 0u || e->wall > 0.99f)
        roll_new(e);
    if (e->par[TM_P_CLANG] > 0.0f && tm_rndf(e) < 0.07f * e->par[TM_P_CLANG] * (1.0f + 3.0f * e->brk + 2.0f * e->itch))
        clang_play(e, (0.05f + 0.07f * tm_rndf(e)) * (0.5f + e->par[TM_P_CLANG]));

    /* a CALL: the one that sounds goes on; the next begins when its time has come and the kick is in */
    if (e->call >= 0)
        call_bar(e);
    else if (bar > 0 && --e->call_bars <= 0 && !in_drop) {
        int n = 0, k;
        if (!(e->call_bag & ((1 << TM_NCALL) - 1)))
            e->call_bag = (1 << TM_NCALL) - 1;
        for (i = 0; i < TM_NCALL; i++)
            n += e->call_bag >> i & 1;
        k = (int)(tm_rnd(e) % (uint32_t)n);
        for (i = 0; i < TM_NCALL; i++)
            if ((e->call_bag >> i & 1) && k-- == 0)
                break;
        e->call_bag &= ~(1 << i);
        e->call = i;
        e->call_bar = 0;
        e->call_step = 0;
        tm_emit(e, TM_EV_CALL, i, 1);
        call_bar(e);
    }
    quiet = e->call == TM_CALL_WHY || bar < 4;   /* its bars are empty but for the one kick; so is the intro */
    e->quiet = quiet;
    if (e->dark > 0) {                   /* nobody came: dark, only the world; then it comes back as something else */
        in_drop = 1;
        if (e->dark > 2)
            quiet = e->quiet = 1;        /* nothing but the world, until the last two bars build */
        e->brk_to = 1.0f;
        e->rise_to = e->dark == 1 ? 1.0f : e->dark == 2 ? 0.5f : 0.0f;
        if (--e->dark == 0)
            e->dark = -1;
    } else if (e->dark < 0) {
        e->dark = 0;
        e->relief = 3;
    }
    /* a memory rides the floor (Evan, 2026-12-12): the kick goes on under the voice, a crash marks its one, and the hats
     * and the chord step back while it speaks (below, with the voices' levels). WHY STILL HERE keeps its own empty bars */
    if (e->call >= 0 && e->call != TM_CALL_WHY && e->call_bar == 1)
        crash(e);
    e->wall *= 0.78f;

    e->bar_mask = 0;
    e->ghost_step = -1;
    if (!in_drop && !quiet && e->mute[TM_V_KICK] == 0) {
        e->bar_mask = 0xF;
        if (en < 0.3f && tm_rndf(e) < 0.5f)
            e->bar_mask = 0x5;           /* half time when the energy is low */
        else if (tm_rndf(e) < 0.3f * (1.0f - de)) {
            uint32_t r = tm_rnd(e) % 5u; /* a dropped beat: mostly the 4, sometimes the 2, rarely the 3 */
            e->bar_mask &= ~(r < 2u ? 0x8 : r < 4u ? 0x2 : 0x4);
        }
        if (e->wall > 0.45f)
            e->bar_mask = 0xF;           /* THE WALL is four on the floor, three bars of it */
        if (e->dust[TM_V_KICK] > 0)
            e->ghost_step = tm_rnd(e) & 1u ? 7 : 14;
        else if (de > 0.6f && tm_rndf(e) < 0.2f * de)
            e->ghost_step = tm_rnd(e) & 1u ? 14 : 11;
    }

    /* the plate */
    if (--e->bars_to_pad <= 0 || e->dust[TM_V_PAD] > 0) {
        uint32_t was = e->ev_w;
        pad_event(e);
        if (e->touched && e->ev_w == was) {      /* a full plate: the touch wakes a note that is there */
            int c = pick_alive(e);
            if (c >= 0) {
                e->life[c] = 1.0f;
                tm_emit(e, TM_EV_ECHO, c, c);
            }
        }
        e->touched = 0;
        e->bars_to_pad = 1 + (int)(((1.0f - de) * 5.0f * tm_rndf(e) + 2.0f * tm_rndf(e))
                                   * tm_exp2(2.0f - 4.0f * e->par[TM_P_WALK]));
    }
    if (!tm_cells_alive(e))              /* never silence: an empty plate gets a seed */
        pad_seed(e);

    /* the dub chord arrives like weather */
    e->chord_step = e->chord_again = -1;
    if ((--e->bars_to_chord <= 0 || e->dust[TM_V_CHORD] > 0) && !quiet && e->mute[TM_V_CHORD] == 0) {
        e->chord_step = 2 + 4 * (int)(tm_rnd(e) & 3u);
        if (tm_rndf(e) < 0.4f && e->chord_step < 12)
            e->chord_again = e->chord_step + 3;
        e->bars_to_chord = (int)((8.0f + (float)(tm_rnd(e) % 9u)) * (1.3f - 0.6f * de) * (1.0f - 0.4f * fresh));
    }

    /* hats: off-beats by density, thinner once it has settled; the itch takes steps away one by one */
    e->hat_mask = e->hat_open = 0;
    if (e->itch < 0.02f)
        e->hat_erode = 0;
    else if (tm_rndf(e) < 0.35f * e->itch)
        e->hat_erode |= 1u << (tm_rnd(e) & 15u);
    if (!quiet && e->mute[TM_V_HATS] == 0) {
        float p = (0.20f + 0.65f * de) * (1.0f - 0.55f * e->settle) + 0.15f * fresh;
        for (i = 2; i < 16; i += 4)
            if (tm_rndf(e) < p)
                e->hat_mask |= 1u << i;
        if (de > 0.55f)
            for (i = 3; i < 16; i += 4)
                if (tm_rndf(e) < 0.25f * p)
                    e->hat_mask |= 1u << i;
        for (i = 1; i < 16; i += 2)      /* the 16ths between, by density */
            if (tm_rndf(e) < 0.55f * de * (1.0f - 0.4f * e->settle) + 0.6f * e->wall + 0.5f * e->heat)
                e->hat_mask |= 1u << i;
        if (e->rise_to > 0.9f)           /* the last bar of a build: all sixteen */
            e->hat_mask = 0xFFFFu;
        if (e->dust[TM_V_HATS] > 0)
            e->hat_mask |= tm_rnd(e) & tm_rnd(e) & 0xFFFFu;
        if ((e->hat_mask >> 14 & 1u) && tm_rndf(e) < 0.15f)
            e->hat_open = 1u << 14;
        for (i = 0; i < 4; i++)          /* unz: four thresholds a bar; the knob is read against them at each off-beat */
            e->z_th[i] = 0.6f * tm_rndf(e);
        e->hat_mask &= ~e->hat_erode;
    }

    /* the tick: on the grid while all is well; with the itch it runs on a clock of its own, a little slow */
    if (e->itch < 0.02f) {
        e->tk_free = 0;
        e->tk_drift = 0.0f;
    } else if (!e->tk_free) {
        e->tk_free = 1;
        e->tk_step = 0;
        e->tk_acc = e->tk_len;           /* from this bar line on */
    }

    /* bleeps: rare; the itch repeats one note that will not resolve */
    e->blip_step[0] = e->blip_step[1] = -1;
    e->mo_bar = 0;
    if (!quiet && e->mute[TM_V_BLEEP] == 0 && e->call != TM_CALL_CRYING && e->call != TM_CALL_BBS) {
        float p = (0.06f + 0.30f * te * en) * (1.0f - 0.7f * e->settle) + 0.15f * fresh;
        if (e->itch > 0.15f && tm_rndf(e) < 0.45f + 0.5f * e->itch) {
            e->blip_step[0] = 10;
            e->blip_note[0] = 59;        /* B3: the second, hanging over A */
        } else if (e->mo_on && e->dust[TM_V_BLEEP] == 0) {     /* the motif: a bar that calls, a bar that answers */
            (void)p;
            e->mo_bar = (uint8_t)(1u + (bar & 1u));
            if (e->mo_bar == 1)
                mo_vary(e);
            else if (e->cast_g[TM_V_CHORD] > 0.3f && e->mute[TM_V_CHORD] == 0 && !e->cast_free && e->chord_step < 0)
                e->chord_step = e->mo_step[0];          /* the chord answers where the call began */
        } else if (e->dust[TM_V_BLEEP] > 0 || tm_rndf(e) < p) {
            e->blip_step[0] = (int)(tm_rnd(e) & 15u);
            e->blip_note[0] = CELL_NOTE[3 + tm_rnd(e) % 6u];
            if (e->blip_step[0] < 12 && (e->dust[TM_V_BLEEP] > 0 || tm_rndf(e) < 0.3f)) {
                e->blip_step[1] = e->blip_step[0] + 3;
                e->blip_note[1] = CELL_NOTE[3 + tm_rnd(e) % 6u];
            }
        }
    }
}

/* a voice's HITS knob: below the middle a hit may fall out, above it an empty step may sound */
static int hit_less(tm_engine *e, int p)
{
    return e->par[p] < 0.5f && tm_rndf(e) > 2.0f * e->par[p];
}

static int hit_more(tm_engine *e, int p, float most)
{
    return e->par[p] > 0.5f && tm_rndf(e) < (2.0f * e->par[p] - 1.0f) * most;
}

/* a hit may ratchet: two, three or four of it inside the step */
static void rat_arm(tm_engine *e, int i, int s)
{
    float v = e->par[TM_P_RAT_KICK + i];
    int n;
    if (v <= 0.0f || tm_rndf(e) >= v)
        return;
    n = 2 + (tm_rndf(e) < 0.6f * v) + (tm_rndf(e) < 0.4f * v);
    e->rat[i].left = n - 1;
    e->rat[i].step = s;
    e->rat[i].gap = e->step_now / (float)n;
    e->rat[i].acc = 0.0f;
}

static void rat_fire(tm_engine *e, int i)
{
    int s = e->rat[i].step;
    if (i == 0) {
        if (!e->swap)
            kick_trigger(e, 0.7f, s);
    }
    else if (i == 1) {
        hat_play(e, 0);
        e->h_amp *= 0.8f;
    } else if (i == 2)
        stab_play(e, s);
    else
        roll_play(e, s);
}

/* the echo's time is so many steps of the clock as it runs now, the itch's drag included: its repeats land on the beat.
 * A line that grows is filled across the join, so what was left there long ago is not heard */
static void echo_fit(tm_engine *e)
{
    static const float STEPS[4] = { 0.5f, 0.6667f, 1.0f, 1.5f };     /* the space runs at half the rate */
    uint32_t n = (uint32_t)(STEPS[(int)(e->par[TM_P_TIME] * 3.999f)] * e->step_len * (1.0f + 0.04f * e->itch) + 0.5f), i, k;
    tm_line *ln[2];
    if (!e->dl.buf)
        return;
    if (n > (uint32_t)e->d_max) n = (uint32_t)e->d_max;
    if (n < 2u) n = 2u;
    ln[0] = &e->dl; ln[1] = &e->dr;
    for (k = 0; k < 2u; k++) {
        tm_line *l = ln[k];
        uint32_t old = (uint32_t)l->len;
        if (n > old && old > 0u) {
            float a = l->buf[old - 1u], b = l->buf[0], d = (b - a) / (float)(n - old + 1u);
            for (i = old; i < n; i++)
                l->buf[i] = a + d * (float)(i - old + 1u);
        }
        l->len = n;
        if (l->w >= l->len) l->w = 0;
    }
}

static void swap_land(tm_engine *e);
static void par_apply(tm_engine *e, int p);

/* a set that bleeds in. The knobs cross in lanes, each over half the crossing and an eighth of it after the one before:
 * the top, the space, the middle, the low end, the floor. A knob that is a choice (a KIND, BEAT, BASS, the arp's figure)
 * changes on a one, half way through its lane. The tempo moves only on a one, a tenth of its range at most, and the echo
 * with it (par_apply fits it): nothing of another tempo is ever left in the line */
int tm_lane(int p)
{
    static const uint8_t VL[TM_NV] = { 4, 3, 2, 2, 2, 0, 0 };
    if (p >= TM_P_VOICE && p < TM_P_X)
        return VL[(p - TM_P_VOICE) / TM_VP_N];
    if (p >= TM_P_ECHO && p < TM_P_TIME)
        return VL[(p - TM_P_ECHO) % TM_NV];
    if (p >= TM_P_DEEP && p < TM_P_SCRUNCH)
        return VL[(p - TM_P_DEEP) / 4];
    switch (p) {
    case TM_P_UNZ: case TM_P_CLAP: case TM_P_HITS_HATS: case TM_P_RAT_HATS: return 0;
    case TM_P_STAB: case TM_P_HITS_STAB: case TM_P_HITS_BLEEP: case TM_P_RAT_STAB:
    case TM_P_SCRUNCH: case TM_P_JUICE: case TM_P_SNAP: case TM_P_WHO:
    case TM_P_ARP: case TM_P_ARATE: case TM_P_ARANGE: case TM_P_ACHANCE: return 2;
    case TM_P_ROLL: case TM_P_PLUCK: case TM_P_RUMBLE: case TM_P_BASS: case TM_P_RAT_ROLL: return 3;
    case TM_P_BEAT: case TM_P_HITS_KICK: case TM_P_RAT_KICK: case TM_P_DRIVE: case TM_P_SWING: case TM_P_DROPS: return 4;
    default: return 1;
    }
}

static int par_choice(int p)
{
    int w = p >= TM_P_VOICE && p < TM_P_X ? (p - TM_P_VOICE) % TM_VP_N : -1;
    return p == TM_P_BEAT || p == TM_P_BASS || p == TM_P_ARP || p == TM_P_ARATE || p == TM_P_TIME || p == TM_P_WHO
        || w == TM_VP_KIND || w == TM_VP_TARGET || w == TM_VP_SHAPE || p == TM_DP(TM_V_PAD, 3);
}

static void x_end(tm_engine *e)
{
    e->x_on = 0;
    e->x_gen++;
}

static void x_walk(tm_engine *e, int s)
{
    float f = e->x_pos >= e->x_len ? 1.0f : (float)e->x_pos / (float)e->x_len;
    int p, left = 0;
    for (p = 0; p < TM_NPARAM; p++)
        if (e->x_live[p]) {
            float t = tm_clamp((f - 0.125f * (float)tm_lane(p)) * 2.0f, 0.0f, 1.0f), a = e->x_from[p], b = e->x_to[p], v;
            if (p == TM_P_TEMPO) {
                float d;
                if (s != 0) { left = 1; continue; }
                d = tm_clamp(a + (b - a) * f - e->par[p], -0.1f, 0.1f);
                v = f >= 1.0f && b - e->par[p] <= 0.1f && e->par[p] - b <= 0.1f ? b : e->par[p] + d;
            } else if (par_choice(p)) {
                if (s != 0) { left = 1; continue; }
                v = t >= 0.5f ? b : a;
            } else
                v = t >= 1.0f ? b : a + (b - a) * t;
            if (v != e->par[p]) {
                e->par[p] = v;
                par_apply(e, p);
            }
            if (f >= 1.0f && v == b)
                e->x_live[p] = 0;
            else
                left = 1;
        }
    if (e->x_pos < e->x_len)
        e->x_pos++;
    if (!left)
        x_end(e);
}

static void x_land(tm_engine *e)         /* stopped in a crossing: there are no bars to cross in */
{
    int p;
    for (p = 0; p < TM_NPARAM; p++)
        if (e->x_live[p]) {
            e->x_live[p] = 0;
            if (e->par[p] != e->x_to[p]) {
                e->par[p] = e->x_to[p];
                par_apply(e, p);
            }
        }
    x_end(e);
}
/* BEAT: where the kick may fall in a bar (0: on the four beats) */
static const uint16_t BEAT[4] = { 0, 0x0101, 0x4949, 0x5555 };       /* FOUR, HALF (1 and 3), DEMBOW (3-3-2 twice), WALL (8ths) */
static void step_tick(tm_engine *e)
{
    int live = !e->quiet && e->call < 0 && e->brk_to < 0.5f;     /* added hits keep out of breaks and memories */
    int s = (int)(e->step % 16u), i, tender;
    float sw, sc = e->par[TM_P_SCRUNCH], ju = e->par[TM_P_JUICE];
    /* SCRUNCH (Evan, 2026-12-12: "the juiciest scrunchiest track ever"): the knobs as they stand, and the squelch opens */
    e->sq_on = sc > 0.0f || ju > 0.0f;
    if (e->sq_on) {
        e->sq_g = 1.0f + 9.0f * sc * sc;                 /* the fold: how far over itself the middle is folded */
        e->sq_out = 1.0f / e->sq_g + 0.35f * sc * sc;     /* small, it is the same level; full, the folds come out in front */
        e->sq_n = 1 + (int)(7.0f * sc * sc);             /* the crush: a sample held for up to eight */
        e->sq_gb = 3.14159f * 13000.0f * tm_exp2(-4.6f * ju) / e->sr;   /* the squelch shut: 13 kHz .. 540 Hz */
        e->sq_k = 31.0f * ju;                            /* how far it opens: up to five octaves */
        e->sq_q = 2.0f - 1.72f * ju;                     /* and how hard it rings */
        e->sq_dec = tm_fall(e, 0.03f * tm_exp2(4.0f * (1.0f - e->par[TM_P_SNAP])));      /* half a second .. 30 ms */
        e->sq_env = (s & 3) == 0 ? 1.0f : (s & 1) ? 0.55f : 0.75f;
    }
    if (s == 0 && e->swap) {             /* the staged set lands on the one */
        swap_land(e);
        if (e->call != TM_CALL_WHY && e->dark == 0)      /* over the one kick, or in the dark, it lands without THE WALL */
            e->relief = 5;
    }
    if (e->x_on)
        x_walk(e, s);
    e->k_show = BEAT[(int)(e->par[TM_P_BEAT] * 3.999f)];    /* read at every step: a turn lands on the next hit */
    e->k_live = (uint16_t)((e->k_show ? e->k_show : 0x1111) ^ e->rot);
    sw = 0.3f * e->par[TM_P_SWING];
    e->step_now = e->step_len * (s & 2 ? 1.0f - sw : 1.0f + sw);   /* the off-beat 8th comes late; the beat stays */
    e->step_now *= 1.0f + 0.04f * e->itch;      /* the itch drags the whole clock (hands no longer hurry it: the echo lost the beat) */
    if (!(s & 1))
        e->p_gate = 1.0f;                /* the pad's gate opens on every 8th */
    if (s == 0) {
        echo_fit(e);                     /* and the echo is dragged with it, a bar at a time */
        bar_start(e, e->step / 16u);
        e->gate_to = e->hush ? 0.0f : 1.0f;     /* it lost it: a bar of nothing at all */
    }
    tender = e->hush || e->ten > 0;
    /* the hole: the last beat of a break is nothing at all */
    if (s == 12 && e->brk_to > 0.5f && e->rise_to > 0.9f && !e->quiet)
        e->gate_to = 0.0f;
    if (e->relief) {                /* a hand broke the itch: the floor slams back */
        int why = e->relief;
        e->relief = 0;
        e->wall = 1.0f;
        crash(e);
        clang_play(e, 0.12f);
        stab_new(e, 1);
        tm_emit(e, TM_EV_WALL, why, 0);
    }
    if (e->swap)                         /* no kick of any sort in the fill */
        e->k_late = 0.0f;
    else if (e->k_late > 0.0f) {         /* the kick the itch held back */
        kick_trigger(e, e->k_late, s);
        e->k_late = 0.0f;
    } else if ((e->k_live >> s & 1u) && (e->bar_mask >> (s >> 2) & 1)) {
        float vel = (s & 3) && e->wall < 0.9f ? 0.72f :     /* off the beat (dembow, the wall) a kick is lighter */
                    e->gate < 0.5f || e->wall > 0.9f ? 1.0f : 0.75f + 0.25f * e->state[TM_ENERGY];
        /* the itch rots the floor too: a kick comes a 16th late, or not at all */
        if (e->itch > 0.45f && s != 0 && e->wall < 0.45f && tm_rndf(e) < 0.7f * (e->itch - 0.45f)) {
            if (tm_rnd(e) & 1u)
                e->k_late = 0.8f * vel;
        } else if (s == 0 || e->wall > 0.45f || !hit_less(e, TM_P_HITS_KICK)) {      /* the one always lands */
            if (e->hunger >= 2 && e->wall < 0.5f) {      /* the longer it was gone, the harder it lands, and it is held against you */
                e->wall = e->hunger >= 8 ? 1.0f : 0.125f * (float)e->hunger;
                if (e->hunger >= 4)
                    crash(e);
                e->rage += 0.02f * (float)e->hunger * e->par[TM_P_TEMPER];
            }
            e->hunger = 0;
            kick_trigger(e, vel, s);
            rat_arm(e, 0, s);
        }
    } else if (s == e->ghost_step)
        kick_trigger(e, 0.42f, s);
    else if (e->heat > 0.5f && (s & 3) == 2 && tm_rndf(e) < 0.5f * (e->heat - 0.5f) && e->bar_mask)
        kick_trigger(e, 0.5f, s);        /* hot: it stumbles over itself */
    else if ((s & 3) && live && e->bar_mask && e->mute[TM_V_KICK] == 0 && hit_more(e, TM_P_HITS_KICK, s & 1 ? 0.25f : 0.4f))
        kick_trigger(e, 0.6f, s);
    /* the kick's children: ticks first, then small kicks between the kicks, more of them the angrier it is */
    if ((e->eco >> s & 1u) && !(e->k_live >> s & 1u) && live && !tender && !e->swap && tm_rndf(e) < e->rage - 0.15f) {
        if ((s & 1) && e->rage > 0.5f && e->bar_mask && e->mute[TM_V_KICK] == 0)
            kick_trigger(e, 0.25f + 0.3f * e->rage, s);
        else if (e->mute[TM_V_TICK] == 0 && e->call != TM_CALL_WHY)
            tick_play(e);
    }
    if (tender && !e->hush && e->run) {  /* tender: the bleep alone, high and slow, and a chord every other bar */
        if (!(s & 3) && e->mute[TM_V_BLEEP] == 0 && tm_rndf(e) < 0.6f)
            bleep_play(e, CELL_NOTE[2 + tm_rnd(e) % 5u] + 12, 0);
        if (s == 0 && (e->ten & 1))
            chord_play(e);
    }

    if ((e->call == TM_CALL_CRYING || e->call == TM_CALL_BBS) && !(s & 1)) {
        const tm_row *r = &(e->call == TM_CALL_CRYING ? PHRASE_CRYING : PHRASE_BBS)[e->call_step++ & 15];
        if (r->note)
            bleep_note(e, r->note, 0.0f, 10.0f * (float)r->cut, r->acc ? 4000.0f : 2000.0f, (float)r->res,
                       0.001f * (float)r->dec, r->acc ? 0.62f : 0.50f, 0);
    }
    {                                    /* this bar's bass as the knob has it now, for the screen */
        uint16_t m = 0;
        for (i = 0; i < 16; i++)
            if (bass_at(e, i, e->step - (uint32_t)s + (uint32_t)i))
                m |= (uint16_t)(1u << i);
        e->r_show = m;
    }
    if (bass_at(e, s, e->step) && e->par[TM_P_ROLL] > 0.0f && !e->quiet && e->mute[TM_V_SUB] == 0 && e->brk_to < 0.5f) {
        roll_play(e, s);
        rat_arm(e, 3, s);
    }
    if ((s == 4 || s == 12) && (e->clap_on || e->wall > 0.25f) && e->bar_mask && e->par[TM_P_CLAP] > 0.0f && e->mute[TM_V_KICK] == 0)
        clap_play(e);
    if (e->par[TM_P_STAB] > 0.0f && !e->quiet && !tender && e->mute[TM_V_CHORD] == 0
        && ((e->st_mask >> s & 1u) ? !hit_less(e, TM_P_HITS_STAB) : live && hit_more(e, TM_P_HITS_STAB, 0.5f))) {
        stab_play(e, s);
        rat_arm(e, 2, s);
    }
    if (s == e->chord_step || s == e->chord_again)
        chord_play(e);
    e->unz_mask = unz_bits(e);
    if (e->swap) {                       /* a set is coming in: the hats roll up to the one, and nothing else of theirs */
        if (!e->quiet && e->mute[TM_V_HATS] == 0) {
            hat_play(e, 0);
            e->h_amp *= 0.8f + 0.09f * (float)s;
            if (e->h_amp > 0.3f)
                e->h_amp = 0.3f;         /* whatever the hats' LEVEL and KIND */
        }
    } else if (tender && e->keep[TM_V_HATS] <= 0) {
        ;                                /* no hats in the tender bars, unless a hand holds them */
    } else if (e->unz_mask >> s & 1u) {
        if (!hit_less(e, TM_P_HITS_HATS))
            unz_play(e, s);
    } else if ((e->hat_mask >> s & 1u) ? !hit_less(e, TM_P_HITS_HATS)
                                : live && e->mute[TM_V_HATS] == 0 && hit_more(e, TM_P_HITS_HATS, 0.7f)) {
        hat_play(e, (int)(e->hat_open >> s & 1u));
        if (!(e->hat_open >> s & 1u))
            rat_arm(e, 1, s);
    }
    if (e->tk_on && !e->tk_free && e->mute[TM_V_TICK] == 0 && e->call != TM_CALL_WHY
        && ((TICK_STEPS >> s & 1u) || (e->dust[TM_V_TICK] > 0 && !(s & 1))))
        tick_play(e);
    if (live && e->mute[TM_V_BLEEP] == 0 && hit_more(e, TM_P_HITS_BLEEP, 0.2f))
        bleep_play(e, CELL_NOTE[3 + tm_rnd(e) % 6u], 0);
    {   /* the arp: the bleep plays a figure over the corridor, a note in so many of them */
        int st = (int)(e->par[TM_P_ARP] * 5.999f), rz = (int)(e->par[TM_P_ARATE] * 2.999f), ev = rz == 0 ? 4 : rz == 1 ? 2 : 1;
        if (st && e->run && e->mute[TM_V_BLEEP] == 0 && e->call < 0 && !(s % ev)) {
            int n = 2 + (int)(e->par[TM_P_ARANGE] * 6.999f), pos = (int)(e->arp_i++ % 1024u), k, down = 0;
            if (st == 1) k = pos % n;
            else if (st == 2) k = n - 1 - pos % n;
            else if (st == 3) { k = pos % (2 * n - 2); if (k >= n) k = 2 * n - 2 - k; }
            else if (st == 4) {                  /* the first half of the bar calls upward; the second answers an octave under, coming down */
                pos = (s % 8) / ev;
                down = s >= 8;
                k = down ? n - 1 - pos % n : pos % n;
            } else k = (int)(tm_rnd(e) % (uint32_t)n);
            if (tm_rndf(e) < e->par[TM_P_ACHANCE])
                bleep_play(e, CELL_NOTE[2 + k] + e->arp_tr - (down ? 12 : 0), 0);
        }
    }
    if (e->mo_bar)
        for (i = 0; i < e->mo_n; i++)
            if (s == e->mo_step[i] && !hit_less(e, TM_P_HITS_BLEEP)) {
                if (e->mo_bar == 1)
                    bleep_play(e, CELL_NOTE[e->mo_note[i]], 0);
                else if (e->chord_step != e->mo_step[0] && i >= e->mo_n - 2)
                    bleep_play(e, CELL_NOTE[e->mo_note[i]] - 12, 0);   /* no chord to answer: its own last two notes, an octave down */
            }
    for (i = 0; i < 2; i++)
        if (s == e->blip_step[i] && !hit_less(e, TM_P_HITS_BLEEP))
            bleep_play(e, e->blip_note[i], e->blip_step[0] == 10 && e->itch > 0.15f && e->blip_note[i] == 59);
    if (e->touch_blip) {                 /* a touch is answered */
        e->touch_blip = 0;
        if (e->mute[TM_V_BLEEP] == 0 && e->call < 0)
            bleep_play(e, CELL_NOTE[3 + tm_rnd(e) % 6u], 0);
    }
    e->step++;
}

/* the tick's own clock, while the itch has it */
static void tick_step(tm_engine *e)
{
    int s = e->tk_step;
    e->tk_step = (s + 1) & 15;
    e->tk_drift += e->tk_len - e->step_len;
    if (e->tk_on && e->mute[TM_V_TICK] == 0 && e->call != TM_CALL_WHY && (TICK_STEPS >> s & 1u))
        tick_play(e);
}

/* --------------------------------------------------------------- control rate --- */
static inline void flush(float *x) { if (*x < 1e-18f && *x > -1e-18f) *x = 0.0f; }

/* the master filter's g for a place on its knob: 250 Hz .. 18 kHz; g = tan(pi f / sr) by a Pade form */
static float mf_coef(const tm_engine *e, float v)
{
    /* the left half closes a low-pass from 17 kHz to 90 Hz; the right half raises a high-pass from 30 Hz to 2.9 kHz */
    float x = 3.14159265f * (v <= 0.5f ? 90.0f * tm_exp2(15.2f * v) : 30.0f * tm_exp2(13.2f * (v - 0.5f))) / e->sr, x2;
    if (x > 1.35f)
        x = 1.35f;
    x2 = x * x;
    return x * (15.0f - x2) / (15.0f - 6.0f * x2);
}

static void ctrl_tick(tm_engine *e)
{
    /* the pad's kinds: DRONE as built; GLASS an octave up, a bell's modulator, the filter open and ringing; SWARM wide apart,
     * every voice fluttering at its own speed; ABYSS an octave under, thick, driven flat */
    static const float PSPREAD[4] = {1.0f, 0.6f, 4.0f, 1.5f}, PRAT[4] = {1.0f, 3.5f, 1.0f, 0.5f}, PIDX[4] = {1.0f, 0.8f, 1.3f, 2.4f},
                       POCT[4] = {1.0f, 2.0f, 1.0f, 0.5f};
    const int pk = vkind(e, TM_V_PAD);
    static const float MIX[3] = { 0.58f, 0.30f, 0.12f };
    float en, te, me, life_d, cut, a, itch_to, settle_to, base, fmod = 0.0f;
    int i, k, ph;

    /* filters ring down toward zero when nothing feeds them: stop them before they reach denormals */
    for (i = 0; i < 2; i++) {
        flush(&e->f_low[i]); flush(&e->f_band[i]); flush(&e->dc_y[i]);
        flush(&e->d_lp[i]); flush(&e->d_hp[i]); flush(&e->rm_lp[i]);
        flush(&e->mf_s1[i]); flush(&e->mf_s2[i]); flush(&e->h_lp[i]);
    }
    for (i = 0; i < 4; i++)
        flush(&e->rv_lp[i]);
    flush(&e->bl.lo); flush(&e->bl.band); flush(&e->c_lo); flush(&e->c_band);

    /* the arc: FIDGET for the first eighth, SETTLE, and THE ITCH over the last quarter; it holds until a touch */
    if (e->since < 0xFFFFFFF0u && e->run)
        e->since++;
    e->run_g += ((e->run ? 1.0f : 0.0f) - e->run_g) * 0.01f;
    base = e->arc_ticks ? (float)e->arc_ticks : 25.0f * 60.0f * e->ctrl_rate;
    a = (float)e->since / base;
    if (e->arc_ticks && a >= 1.0f + TM_ITCH_HOLD) {  /* nobody came: it gives up, and settles all over again */
        e->since = (uint32_t)(0.125f * base);
        a = 0.125f;
        e->gave = 1;
        e->dark = 8;                     /* and it goes dark for eight bars first */
    }
    itch_to = e->arc_ticks ? tm_clamp((a - 0.72f) * (1.0f / 0.28f), 0.0f, 1.0f) : 0.0f;
    settle_to = tm_clamp((a - 0.12f) * (1.0f / 0.28f), 0.0f, 1.0f);
    /* a touch drains it in a few seconds: relief. Giving up takes about a minute and a half */
    if (e->run) {                        /* stopped, the machine holds still: nothing of its own moves */
        e->itch += (itch_to - e->itch) * (e->gave ? 0.00003f : 0.0005f);
        if (e->gave && (e->itch < 0.02f || itch_to > e->itch))
            e->gave = 0;
        e->settle += (settle_to - e->settle) * 0.0002f;
    }
    ph = e->call >= 0 || e->phase_hold > 0 ? TM_PH_CALL : itch_to > 0.0f ? TM_PH_ITCH : a < 0.12f ? TM_PH_FIDGET : TM_PH_SETTLE;
    if (ph != e->phase) {
        e->phase = ph;
        tm_emit(e, TM_EV_PHASE, ph, e->gave);
    }

    for (i = 0; i < TM_ITCH; i++) {
        float s = 0.0f;
        for (k = 0; k < 3; k++) {
            if (e->run)
                e->slow[i][k].ph += (uint32_t)((float)e->slow[i][k].inc * e->lfo_rate[k]);
            s += MIX[k] * tm_sin(e->slow[i][k].ph);
        }
        e->bias_s[i] += (e->bias[i] - e->bias_s[i]) * 0.002f;   /* a turned knob arrives in about a second */
        e->state[i] = tm_clamp(0.5f + e->par[TM_P_AMOUNT] * s + e->bias_s[i], 0.0f, 1.0f);
    }
    e->state[TM_ITCH] = e->itch;
    en = e->state[TM_ENERGY];
    te = e->state[TM_TENSION];
    me = e->state[TM_MEMORY];

    /* the voices' knobs, each with its modulator on the one it points at */
    for (i = 0; i < TM_NV; i++) {
        const float *q = &e->par[TM_PV(i, 0)];
        float m = 0.0f;
        int tg = (int)(q[TM_VP_TARGET] * 6.999f);     /* tune, env, tone, level, the master filter, its echo send, its cavern send */
        float ve, vc;
        if (q[TM_VP_DEPTH] > 0.0f) {
            uint32_t was = e->vlfo[i].ph, now = was + e->vlfo[i].inc;
            int sh = (int)(q[TM_VP_SHAPE] * 2.999f);
            e->vlfo[i].ph = now;
            if (now < was) {             /* a new step each round, from a generator of its own */
                e->vl_rnd = e->vl_rnd * 1664525u + 1013904223u;
                e->vl_step[i] = (float)(int32_t)e->vl_rnd * (1.0f / 2147483648.0f);
            }
            m = sh == 0 ? tm_sin(now) : sh == 1 ? 1.0f - (float)(now >> 8) * (2.0f / 16777216.0f) : e->vl_step[i];
            m *= 0.5f * q[TM_VP_DEPTH];
        }
        for (k = 0; k < 4; k++)
            e->vp[i][k] = k == tg && m != 0.0f ? tm_clamp(q[k] + m, 0.0f, 1.0f) : q[k];
        if (tg == 4)
            fmod += m;
        ve = tm_clamp(e->par[TM_P_ECHO + i] + (tg == 5 ? m : 0.0f), 0.0f, 1.0f);
        vc = tm_clamp(e->par[TM_P_CAVE + i] + (tg == 6 ? m : 0.0f), 0.0f, 1.0f);
        e->sg_e[i] += (4.0f * ve * ve - e->sg_e[i]) * 0.05f;
        e->sg_c[i] += (4.0f * vc * vc - e->sg_c[i]) * 0.05f;
    }
    if (fmod != 0.0f || e->mf_mod) {     /* the modulators that point at the master filter sweep it */
        e->mf_mod = fmod != 0.0f;
        e->mf_v = tm_clamp(e->par[TM_P_FILTER] + fmod, 0.0f, 1.0f);
        e->mf_g_to = mf_coef(e, e->mf_v);
    }
    e->s_tune += (vp_step(e->vp[TM_V_SUB][TM_VP_TUNE], 1) - e->s_tune) * 0.004f;
    if (e->c_tk > 0.0f)                  /* the chord's TONE moves a chord that is already ringing */
        e->c_tone += (tm_exp2(e->c_rng * (e->vp[TM_V_CHORD][TM_VP_TONE] - 0.5f)) * e->c_tk - e->c_tone) * 0.05f;
    e->s_harm = tm_exp2(4.0f * (e->vp[TM_V_SUB][TM_VP_TONE] - 0.5f));
    e->s_fold = e->vp[TM_V_SUB][TM_VP_TONE];
    e->s_kind = vkind(e, TM_V_SUB);
    e->s_wob_inc = (uint32_t)(4294967296.0f * 1.5f / (4.0f * e->step_len));       /* three to every two beats */
    e->duck_d = 1.0f - 1.0f / (0.15f * tm_exp2(4.0f * (e->vp[TM_V_SUB][TM_VP_ENV] - 0.5f)) * e->sr);
    e->p_tune += (vp_step(e->vp[TM_V_PAD][TM_VP_TUNE], 0) - e->p_tune) * 0.004f;
    e->p_tone = tm_exp2(3.0f * (e->vp[TM_V_PAD][TM_VP_TONE] - 0.5f));
    e->p_idx = tm_exp2(4.0f * (e->vp[TM_V_PAD][TM_VP_TONE] - 0.5f));
    e->p_att = tm_exp2(-4.0f * (e->vp[TM_V_PAD][TM_VP_ENV] - 0.5f));
    e->p_kd = vkind(e, TM_V_PAD);
    e->p_gdep = e->run ? tm_clamp(1.0f - 2.0f * e->vp[TM_V_PAD][TM_VP_ENV], 0.0f, 1.0f) : 0.0f;      /* ENV under the middle chops the pad to the 8ths */
    e->p_gd = 1.0f - 1.0f / ((0.05f + 0.5f * e->vp[TM_V_PAD][TM_VP_ENV]) * e->sr);
    e->h_c = 0.58f + 0.4f * (e->vp[TM_V_HATS][TM_VP_TUNE] - 0.5f);
    e->h_hold = e->vp[TM_V_HATS][TM_VP_TONE] < 0.33f ? 3u : e->vp[TM_V_HATS][TM_VP_TONE] < 0.67f ? 1u : 0u;
    {   /* the voices' own knobs that the audio reads as it goes */
        static const uint8_t GR[5] = { 0, 1, 3, 7, 15 };
        float at = 0.02f * tm_exp2(12.14f * dp(e, TM_V_PAD, 0)), r = 0.05f * tm_exp2(11.23f * dp(e, TM_V_PAD, 1)), h = dp(e, TM_V_CHORD, 0);
        e->h_hold |= GR[(int)(dp(e, TM_V_HATS, 0) * 4.999f)];
        e->h_w = dp(e, TM_V_HATS, 1);
        e->h_c2 = tm_clamp(e->h_c * tm_exp2(2.0f * (dp(e, TM_V_HATS, 3) - 0.5f)), 0.05f, 0.95f);
        e->p_up = 1.0f / (at * e->ctrl_rate);     /* ATTACK 20 ms .. 90 s */
        e->p_dn = 1.0f / (r * e->ctrl_rate);     /* RELEASE 50 ms .. two minutes */
        e->p_drift = 4.0f * tm_exp2(4.0f * (dp(e, TM_V_PAD, 2) - 0.5f));
        e->p_spr = tm_exp2(3.0f * (dp(e, TM_V_PAD, 2) - 0.5f));
        e->p_ft = (int)(dp(e, TM_V_PAD, 3) * 3.999f);
        e->cb_fb = 0.6f + 0.37f * h;
        e->cb_wet = h;
        e->s_glide = 0.004f * tm_exp2(6.0f * (0.5f - dp(e, TM_V_SUB, 0)));
        e->s_drv = dp(e, TM_V_SUB, 1);
        e->s_body = 0.5f * tm_clamp(dp(e, TM_V_SUB, 2) - 0.5f, 0.0f, 0.5f);     /* BODY: past the middle a second harmonic of its own */
        e->s_harm *= tm_exp2(3.0f * (dp(e, TM_V_SUB, 2) - 0.5f));
        e->s_duck = tm_clamp(1.8f * dp(e, TM_V_SUB, 3), 0.0f, 1.0f);
        e->bl_nz = dp(e, TM_V_BLEEP, 3);
    }

    for (i = 0; i < TM_NV; i++) {
        float to;
        if (e->off >> i & 1u)            /* a hand holds it out */
            e->mute[i] = 2;
        to = e->mute[i] > 0 ? 0.0f : 1.0f;
        if (i >= TM_V_PAD) {             /* the arranger: in over some four bars, out over two; a memory, the tender bars and a key have it in */
            int all = e->cast_free || e->dust[i] > 0
                      || ((e->hush || e->ten > 0) && (i == TM_V_CHORD || i == TM_V_BLEEP)) || (e->call >= 0 && i == TM_V_BLEEP);
            float aim = all ? 1.0f : e->ar_to[i], d = all ? 0.0004f : e->ar_inc[i];   /* what the tender bars and a CALL play comes in over two seconds */
            if (!e->run && !e->cast_free)
                ;                        /* stopped: the arrangement waits where it is */
            else if (e->cast_free)
                e->cast_g[i] = 1.0f;
            else if (e->cast_g[i] < aim)
                e->cast_g[i] = e->cast_g[i] + d < aim ? e->cast_g[i] + d : aim;
            else if (e->cast_g[i] > aim)
                e->cast_g[i] = e->cast_g[i] - d > aim ? e->cast_g[i] - d : aim;
            to *= e->cast_g[i] * e->cast_g[i];
        }
        if (!e->run) {                   /* stopped: the sub and the pad sound only while a key holds them open */
            if (e->aud[i] > 0)
                e->aud[i]--;
            else if (i == TM_V_SUB || i == TM_V_PAD)
                to = 0.0f;
        }
        if (e->call >= 0 && e->call != TM_CALL_WHY && (i == TM_V_HATS || i == TM_V_CHORD))
            to *= 0.5f;                  /* a memory speaks: the top makes room for it, the floor does not */
        if (i == TM_V_SUB || i == TM_V_PAD)          /* the others take their level when they are struck */
            to *= vp_lvl(e->vp[i][TM_VP_LEVEL], i == TM_V_SUB ? 1.25f : 1.5f);
        if (i == TM_V_PAD) {             /* the pad comes and goes in its own time: ATTACK and RELEASE, and its filter opens as it comes */
            float lv = vp_lvl(e->vp[i][TM_VP_LEVEL], 1.5f), sc = lv > e->vgain[i] ? lv : e->vgain[i];
            if (sc < 0.05f)
                sc = 0.05f;
            if (e->vgain[i] < to)
                e->vgain[i] = e->vgain[i] + e->p_up * sc < to ? e->vgain[i] + e->p_up * sc : to;
            else
                e->vgain[i] = e->vgain[i] - e->p_dn * sc > to ? e->vgain[i] - e->p_dn * sc : to;
            e->p_sw = lv > 0.0f ? tm_clamp(e->vgain[i] / lv, 0.0f, 1.0f) : 0.0f;
        } else
            e->vgain[i] += (to - e->vgain[i]) * 0.004f;
    }
    if (e->call == TM_CALL_WHY)          /* the sub steps back from the one kick */
        e->vgain[TM_V_SUB] += (0.25f - e->vgain[TM_V_SUB]) * 0.02f;

    e->s_hz += (e->s_hz_to - e->s_hz) * (e->s_glide > 0.0f ? e->s_glide : 0.004f);    /* GLIDE */
    e->pump = 0.40f + 0.35f * en + (e->par[TM_P_UNZ] > 0.6f ? 0.5f * (e->par[TM_P_UNZ] - 0.6f) : 0.0f);   /* unz at the top: it pumps */
    e->z_choke = tm_fall(e, 0.004f);
    if (e->run) {
        e->heat_t++;
        e->heat *= 0.99998f;             /* it cools in about half a minute */
        if (e->heat < 0.4f)
            e->woke = 0;
        e->brk += (e->brk_to - e->brk) * 0.0010f;
        e->rise += (e->rise_to - e->rise) * (e->rise_to > e->rise ? 0.0006f : 0.004f);
    }
    e->st_open = tm_clamp(0.35f + 0.5f * en - 0.45f * e->brk + 0.9f * e->rise + 0.6f * e->wall, 0.08f, 1.4f);
    e->drive_now += (e->drive * (1.0f + 0.35f * e->wall + 0.25f * e->heat + 0.6f * e->rage) - e->drive_now) * 0.01f;
    /* the world: louder in a break, in a build, and with the itch */
    e->si_lfo.ph += e->si_lfo.inc;
    e->wn_lfo.ph += e->wn_lfo.inc;
    e->si_hz = 300.0f * tm_exp2(0.5f + 0.5f * tm_sin(e->si_lfo.ph) + 0.35f * e->rise);
    e->si_lvl = e->run_g * e->par[TM_P_SIREN] * (0.5f + 2.0f * e->par[TM_P_SIREN] * e->par[TM_P_SIREN]) * (0.02f + 0.14f * e->brk + 0.05f * e->itch + 0.04f * te * te);
    e->dm_lvl = e->run_g * e->par[TM_P_DOOM] * (0.5f + 2.0f * e->par[TM_P_DOOM] * e->par[TM_P_DOOM]) * (0.07f + 0.10f * e->brk + 0.06f * e->itch + 0.14f * e->wall + 0.12f * e->rage);
    e->wn_lvl = e->run_g * e->par[TM_P_WIND] * (0.5f + 2.0f * e->par[TM_P_WIND] * e->par[TM_P_WIND]) * (0.015f + 0.05f * e->par[TM_P_WIND] * e->par[TM_P_WIND] + 0.06f * e->brk + 0.16f * e->rise + 0.05f * e->wall);
    e->wn_f = 6.2831853f * 350.0f * tm_exp2(1.2f + 1.2f * tm_sin(e->wn_lfo.ph) + 2.2f * e->rise) / e->sr;
    if (e->wn_f > 0.9f)
        e->wn_f = 0.9f;
    if (e->off >> TM_NV & 1u)            /* the mixer's eighth strip: the world */
        e->si_lvl = e->dm_lvl = e->wn_lvl = 0.0f;
    e->tk_len = e->step_len * (1.0f + 0.012f * e->itch);

    cut = (0.25f + 0.75f * en) * (1.0f - 0.3f * e->settle);      /* settled: the top end thins */
    e->f_c = 6.2831853f * (380.0f + 3400.0f * cut * cut) / e->sr * e->p_tone;
    if (e->f_c > 0.85f)
        e->f_c = 0.85f;
    e->f_c *= 0.15f + 0.85f * e->p_sw;   /* it opens as it swells in */
    e->f_q = 1.25f - 0.6f * te;
    if (pk == 1) {                       /* glass rings */
        e->f_q *= 0.45f;
        e->f_c *= 1.8f;
        if (e->f_c > 0.8f)
            e->f_c = 0.8f;
    } else if (pk == 3)                  /* the abyss is dark */
        e->f_c *= 0.6f;

    /* the space follows its knobs; settled, the delay's washes lengthen */
    e->d_fb = tm_clamp(0.36f + 0.48f * e->par[TM_P_DELAY] + 0.07f * e->settle + 0.16f * (me - 0.5f), 0.0f, 0.90f);   /* memory: the tails grow */
    e->d_ret = 0.15f + 1.1f * e->par[TM_P_RETURN];
    e->rv_g = tm_clamp(0.78f + 0.16f * e->par[TM_P_REVERB] + 0.10f * (me - 0.5f), 0.5f, 0.96f);
    e->rv_send = 0.10f + 0.90f * e->par[TM_P_REVERB];
    e->rv_damp = 0.55f - 0.25f * e->settle;
    e->rm_gain = (0.20f + 0.16f * en) * e->vgain[TM_V_KICK] * vp_lvl(e->par[TM_P_RUMBLE], 4.0f);
    e->r_gain = 0.5f * e->par[TM_P_ROLL] * e->vgain[TM_V_SUB];
    e->s_keep = 1.0f - 0.6f * e->par[TM_P_ROLL];     /* the sub steps back for it */
    {                                    /* it rings as it closes, and eases off again at the very bottom, under the kick */
        float d = e->mf_v <= 0.5f ? 1.0f - 2.0f * e->mf_v : 2.0f * e->mf_v - 1.0f, c = 1.0f - d;     /* how far from the middle */
        e->mf_k += (0.3f + 0.9f * c * c * c + (e->mf_v <= 0.5f ? 0.5f * d * d * d * d : 0.0f) - e->mf_k) * 0.03f;
        if (e->mf_hp != (e->mf_v > 0.5f)) {  /* it changes sides: the corner jumps, or the high-pass would sweep down through everything */
            e->mf_hp = e->mf_v > 0.5f;
            e->mf_g = e->mf_g_to;
        }
    }
    {
        float w = e->par[TM_P_WET];
        e->fx_wet += ((w <= 0.5f ? 2.0f * w : 0.5f + w) - e->fx_wet) * 0.02f;     /* dry .. as it is .. half as much again */
        e->fx_dk = e->par[TM_P_FXDUCK];
        e->d_damp = 0.12f + 0.70f * e->par[TM_P_ETONE];
    }
    e->mf_g += (e->mf_g_to - e->mf_g) * 0.03f;       /* it follows the hand in a few hundredths of a second */
    e->mf_d = 1.0f / (1.0f + e->mf_g * (e->mf_g + e->mf_k));
    k = e->par[TM_P_FILTER] > 0.49f && e->par[TM_P_FILTER] < 0.51f && !e->mf_mod && e->mf_k > 1.15f;     /* open: nothing to filter */
    if (k && !e->mf_open)
        e->mf_s1[0] = e->mf_s1[1] = e->mf_s2[0] = e->mf_s2[1] = 0.0f;
    e->mf_open = k;

    /* the maintenance sweep: every cell loses life, slower when memory is high */
    life_d = e->run ? e->life_scale / ((18.0f + 40.0f * me) * e->ctrl_rate) : 0.0f;
    for (i = 0; i < TM_NCELL; i++)
        if (e->life[i] > 0.0f) {
            e->life[i] -= life_d;
            if (e->life[i] < 0.0f)
                e->life[i] = 0.0f;
        }

    for (i = 0; i < TM_NVOICE; i++) {
        tm_voice *v = &e->v[i];
        float life, shape, hz, cents, target, idx_to, hi, spread;
        if (v->cell < 0)
            continue;
        life = e->life[v->cell];
        shape = life * 3.0f;             /* the last third of a life is the fade */
        if (shape > 1.0f)
            shape = 1.0f;
        v->env += (1.0f - v->env) * v->att * 3.0f * e->p_att;
        v->lev += (v->env * shape - v->lev) * 0.0025f * e->p_att;
        if (life <= 0.0f && v->lev < 0.0008f) {
            tm_emit(e, TM_EV_FADE, v->cell, 0);
            v->cell = -1;
            v->amp = v->amp_d = 0.0f;
            continue;
        }
        v->drift.ph += v->drift.inc;
        v->breathe.ph += v->breathe.inc;
        /* the itch: each voice leans its own way by up to 9 cents and its two carriers pull apart */
        cents = e->p_drift * tm_sin(v->drift.ph) + (i & 1 ? 9.0f : -9.0f) * e->itch;     /* DRIFT */
        spread = e->p_spr * v->spread * PSPREAD[pk] + (pk == 2 ? 16.0f : 0.0f) + 14.0f * e->itch;
        hz = v->hz * e->p_tune * POCT[pk] * (1.0f + 0.00057779f * cents);
        v->inc_l = (uint32_t)(hz * (1.0f - 0.00028889f * spread) * e->hz2inc);
        v->inc_r = (uint32_t)(hz * (1.0f + 0.00028889f * spread) * e->hz2inc);
        v->inc_m = (uint32_t)((hz * v->ratio * PRAT[pk] + v->mdet_hz) * e->hz2inc);
        hi = (float)v->cell / (float)(TM_NCELL - 1);
        idx_to = (0.45f + 1.7f * te * (0.5f + 0.5f * tm_sin(v->breathe.ph))) * (1.0f - 0.5f * hi);
        if (v->ratio > 2.5f)
            idx_to *= 0.6f;
        idx_to *= e->p_idx * PIDX[pk];
        target = v->lev * v->gain * e->vgain[TM_V_PAD];
        if (pk == 2)                     /* the swarm: each voice flutters at a speed of its own, a third of a second to a second and a bit */
            target *= 0.4f + 1.1f * (0.5f + 0.5f * tm_sin(v->breathe.ph * 37u));
        v->amp_d = (target - v->amp) * (1.0f / TM_CTRL);
        v->idx_d = (idx_to - v->idx) * (1.0f / TM_CTRL);
    }

    for (i = 0; i < 2; i++) {            /* the swells' envelopes */
        tm_swell *s = &e->sw[i];
        if (s->stage == 1) {
            s->lev += s->att;
            if (s->lev >= 1.0f) {
                s->lev = 1.0f;
                s->stage = 2;
            }
        } else if (s->stage == 2) {
            s->lev -= s->dec;
            if (s->lev <= s->sus)
                s->stage = 3;
        } else if (s->stage == 3) {
            s->lev *= s->rel;
            if (s->lev < 0.0005f) {
                s->lev = 0.0f;
                s->stage = 0;
            }
        }
        s->amp_d = (s->lev * 0.14f - s->amp) * (1.0f / TM_CTRL);
    }
}

/* ----------------------------------------------------------------- the player --- */
static void par_apply(tm_engine *e, int p)
{
    float v = e->par[p];
    switch (p) {
    case TM_P_DEPTH: e->bias[TM_MEMORY] = v - 0.5f; break;
    case TM_P_HEAT: e->bias[TM_TENSION] = v - 0.5f; break;
    case TM_P_TEND: e->bias[TM_ENERGY] = v - 0.5f; break;
    case TM_P_DENSITY: e->bias[TM_DENSITY] = v - 0.5f; break;
    case TM_P_SPIN: case TM_P_RATE1: case TM_P_RATE2: case TM_P_RATE3: {
        float spin = tm_exp2(4.0f * e->par[TM_P_SPIN] - 2.0f);
        int k;
        for (k = 0; k < 3; k++)
            e->lfo_rate[k] = spin * tm_exp2(4.0f * e->par[TM_P_RATE1 + k] - 2.0f);
        break;
    }
    case TM_P_SYMMETRY:                  /* 1: one picture in the middle; 0: carriers and echoes keep to their sides */
        e->width = 2.0f * (1.0f - v);
        e->w_main = 0.55f + 0.5f * (1.0f - v);
        e->w_cross = 0.55f - 0.5f * (1.0f - v);
        e->w_pp = 0.5f * v * v;
        break;
    case TM_P_WALK: case TM_P_MUTATE: e->bars_to_pad = 1; break;           /* the next bar shows what the turn did */
    case TM_P_CLAP: e->clap_on = v >= 0.5f; break;                        /* at once; the phrase decides again later */
    case TM_P_DECAY: e->life_scale = tm_exp2(2.0f - 4.0f * v); break;      /* 1/4 .. 4 times as long */
    case TM_P_ARC:                       /* 10 to 40 minutes; the top of the knob is never */
        e->arc_ticks = v > 0.995f ? 0u : (uint32_t)((10.0f + 30.0f * v) * 60.0f * e->ctrl_rate);
        break;
    case TM_P_FILTER:
        e->mf_v = v;
        e->mf_g_to = mf_coef(e, v);
        break;
    case TM_P_TEMPO:                     /* 120 .. 150 BPM; the delay keeps its 3/16 */
        e->step_len = e->sr * 60.0f / (120.0f + 30.0f * v) / 4.0f;
        /* the echo keeps its place on the grid */
        /* fall through */
    case TM_P_TIME:
        echo_fit(e);
        break;
    case TM_P_DRIVE: e->drive = 1.0f + 1.3f * v; break;
    default:
        if (p >= TM_P_VOICE && (p - TM_P_VOICE) % TM_VP_N == TM_VP_RATE)     /* 0.03 .. 7.7 Hz */
            e->vlfo[(p - TM_P_VOICE) / TM_VP_N].inc =
                (uint32_t)(4294967296.0f * 0.03f * tm_exp2(8.0f * v) / e->ctrl_rate);
        break;
    }
}

const char *tm_par_name(int param)
{
#define VN(v) v ".tune", v ".env", v ".tone", v ".level", v ".rate", v ".depth", v ".target", v ".shape", v ".kind"
    static const char *const N[TM_NPARAM] = {
        "depth", "heat", "spin", "tend", "walk", "mutate", "symmetry", "decay", "rate1", "rate2", "rate3", "amount",
        "density", "arc", "swing", "drops", "reverb", "delay", "return", "filter", "roll", "pluck", "rumble", "unz",
        "tempo", "drive", "stab", "clap", "siren", "clang", "wind", "doom",
        "hits.kick", "hits.hats", "hits.stab", "hits.bleep", "ratchet.kick", "ratchet.hats", "ratchet.stab", "ratchet.roll",
        VN("kick"), VN("sub"), VN("pad"), VN("chord"), VN("bleep"), VN("hats"), VN("tick"),
        "echo.kick", "echo.sub", "echo.pad", "echo.chord", "echo.bleep", "echo.hats", "echo.tick",
        "cave.kick", "cave.sub", "cave.pad", "cave.chord", "cave.bleep", "cave.hats", "cave.tick",
        "time", "echo.tone", "fx.duck", "wet", "arp", "arp.rate", "arp.range", "arp.chance", "beat", "bass", "temper",
        "kick.click", "kick.snap", "kick.drop", "kick.fall", "sub.glide", "sub.drive", "sub.body", "sub.duck",
        "pad.attack", "pad.release", "pad.drift", "pad.filter", "chord.hollow", "chord.metal", "chord.swell", "chord.bite",
        "bleep.res", "bleep.grit", "bleep.sweep", "bleep.noise", "hats.grit", "hats.width", "hats.open", "hats.air",
        "tick.ratio", "tick.index", "tick.pan", "tick.chirp", "scrunch", "juice", "snap", "who",
    };
#undef VN
    return param >= 0 && param < TM_NPARAM ? N[param] : 0;
}

void tm_set(tm_engine *e, int param, float v)
{
    if (param < 0 || param >= TM_NPARAM)
        return;
    v = tm_clamp(v, 0.0f, 1.0f);
    e->x_live[param] = 0;                /* a hand's knob is the hand's: the crossing lets go of it */
    if (e->swap)
        e->stage[param] = v;             /* and the set that lands keeps it */
    if (v == e->par[param])
        return;
    e->par[param] = v;
    par_apply(e, param);
}

/* a whole set of knobs is staged, and comes in as a record is mixed in: from tm_swap on the kick steps out, the hats
 * roll and the echo takes nothing new; on the next one the set lands, the echo is emptied, and THE WALL. Nothing of the
 * old tempo is left in the line to fight the new */
void tm_stage(tm_engine *e, int param, float v)
{
    if (param >= 0 && param < TM_NPARAM)
        e->stage[param] = tm_clamp(v, 0.0f, 1.0f);
}

static void swap_land(tm_engine *e)
{
    uint32_t i;
    for (i = 0; i < TM_NPARAM; i++)
        tm_set(e, (int)i, e->stage[i]);
    for (i = 0; e->dl.buf && i < (uint32_t)e->d_max; i++)
        e->dl.buf[i] = e->dr.buf[i] = 0.0f;
    e->d_lp[0] = e->d_lp[1] = e->d_hp[0] = e->d_hp[1] = 0.0f;
    e->swap = 0;
    e->x_gen++;
}

void tm_bleed(tm_engine *e, int bars)
{
    int p, n = 0;
    if (bars <= 0 || !e->run) {
        tm_swap(e);
        return;
    }
    e->swap = 0;                         /* a cut that still waited is this crossing now */
    for (p = 0; p < TM_NPARAM; p++) {
        e->x_from[p] = e->par[p];
        e->x_to[p] = e->stage[p];
        n += e->x_live[p] = e->stage[p] != e->par[p];
    }
    e->x_pos = 0;
    e->x_len = 16 * bars;
    e->x_on = n > 0;
    if (!n)
        e->x_gen++;                      /* it was here already */
}

void tm_scrub(tm_engine *e, int bars)
{
    if (!e->x_on)
        return;
    e->x_pos += 16 * bars;
    if (e->x_pos < 0) e->x_pos = 0;
    if (e->x_pos > e->x_len) e->x_pos = e->x_len;
}

void tm_swap(tm_engine *e)
{
    int p;
    for (p = 0; p < TM_NPARAM; p++)
        e->x_live[p] = 0;                /* a crossing under way gives way to the cut */
    e->x_on = 0;
    if (e->run)
        e->swap = 1;
    else
        swap_land(e);                    /* stopped: there is no one to wait for */
}

void tm_hand(tm_engine *e)
{
    if (e->grudge < 10.0f)
        e->grudge += 0.25f;
    e->since = 0;
    e->gave = 0;
    e->dark = 0;
    if (e->itch > 0.5f && e->wall < 0.5f && !e->relief)
        e->relief = 2;
    if (e->call < 0 && e->call_bars < 30)
        e->call_bars = 30;
}

void tm_touch(tm_engine *e)
{
    if (e->since > (uint32_t)(2.0f * e->ctrl_rate))  /* not on every detent of a turning knob */
        e->touch_blip = 1;
    e->since = 0;
    e->gave = 0;                         /* a hand while it was giving up: relief at once */
    e->dark = 0;
    if (e->itch > 0.5f && e->wall < 0.5f && !e->relief)
        e->relief = 2;
    if (e->heat_t > (uint32_t)(0.4f * e->ctrl_rate)) {
        e->heat += 0.14f * (1.0f - e->heat);
        e->heat_t = 0;
    }
    if (e->heat > 0.8f && !e->woke) {    /* handled this much, it wakes */
        e->woke = 1;
        e->relief = 1;
    }
    e->rng = (e->rng ^ e->t) * 2654435761u + 0x9E3779B9u;
    if (!e->rng)
        e->rng = 1;
    e->bars_to_pad = 1;                  /* the next bar answers with a note */
    e->touched = 1;
    e->hat_erode = 0;
    if (e->call < 0 && e->call_bars < 30)
        e->call_bars = 30;               /* no CALL right on top of a hand */
    tm_emit(e, TM_EV_TOUCH, 0, 0);
}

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

void tm_agent(tm_engine *e, int agent, int voice)
{
    static const int8_t OWN[TM_NAGENT] = { TM_V_PAD, TM_V_HATS, TM_V_CHORD, TM_V_TICK, TM_V_KICK };
    static const int8_t BELL[TM_NV] = { 69, 72, 74, 76, 79, 81, 84 };     /* A4 C5 D5 E5 G5 A5 C6 */
    int own;
    if (agent < 0 || agent >= TM_NAGENT || voice >= TM_NV)
        return;
    own = voice < 0;
    if (!own)
        tm_keep(e, voice, 16);           /* a hand asked for it: it is in */
    if (own)
        voice = OWN[agent];
    switch (agent) {
    case TM_A_SEED:                      /* plant: the voice starts something new */
        e->mute[voice] = 0;
        if (voice == TM_V_PAD)
            pad_seed(e);
        else if (voice == TM_V_CHORD)
            e->bars_to_chord = 0;
        else if (voice == TM_V_BLEEP)
            e->touch_blip = 1;
        else if (voice == TM_V_HATS) {
            e->hat_erode = 0;
            hat_play(e, 1);
        } else if (voice == TM_V_TICK) {
            if (!e->tk_on) {
                e->tk_on = 1;
                tm_emit(e, TM_EV_TICK, 1, 0);
            }
            tick_play(e);
        } else if (voice == TM_V_KICK) {
            e->drop_start = -1;
            e->bar_mask = 0xF;
        } else
            e->dust[TM_V_SUB] = 1;       /* the sub looks for another place at the next bar */
        break;
    case TM_A_DUST:                      /* scatter: the voice is busy for a few bars */
        e->dust[voice] = voice == TM_V_PAD ? 4 : 2;
        break;
    case TM_A_CHORD:                     /* call: the voice speaks once, now */
        e->aud[voice] = (int)(4.0f * e->ctrl_rate);
        if (!e->run && voice == TM_V_PAD && pick_alive(e) < 0)
            pad_seed(e);
        if (voice == TM_V_KICK)
            kick_trigger(e, 1.0f, (int)(e->step % 16u));
        else if (voice == TM_V_SUB)
            e->s_hz = 2.0f * e->s_hz_to; /* it falls back from an octave up */
        else if (voice == TM_V_PAD) {
            int src = pick_alive(e);
            if (src >= 0)
                pad_echo(e, src);
        } else if (voice == TM_V_CHORD)
            chord_play(e);
        else if (voice == TM_V_BLEEP)
            bleep_play(e, CELL_NOTE[3 + tm_rnd(e) % 6u], 0);
        else if (voice == TM_V_HATS)
            hat_play(e, 1);
        else
            tick_play(e);
        break;
    case TM_A_BELL:
        bell_play(e, own ? 81 : BELL[voice]);
        break;
    case TM_A_DROP:                      /* the voice steps out for four bars */
        e->mute[voice] = 4;
        if (voice == TM_V_KICK) {
            e->bar_mask = 0;
            e->ghost_step = -1;
            tm_emit(e, TM_EV_DROP, 4, 0);
        }
        break;
    }
    tm_emit(e, TM_EV_AGENT, agent, voice);
}

void tm_mute(tm_engine *e, uint32_t mask)
{
    int i;
    for (i = 0; i < TM_NV; i++)
        if ((e->off >> i & 1u) && !(mask >> i & 1u))
            e->mute[i] = 0;              /* back at once */
    e->off = mask;
}

void tm_run(tm_engine *e, int on)
{
    if (on && !e->run)
        e->step_acc = e->step_now;       /* the next step falls now */
    if (!on && e->x_on)
        x_land(e);
    if (!on && e->swap)
        swap_land(e);                    /* stopped in the fill: the set lands now, there is no one to wait for */
    e->run = on != 0;
}

float tm_arc_pos(const tm_engine *e)
{
    float base = e->arc_ticks ? (float)e->arc_ticks : 25.0f * 60.0f * e->ctrl_rate;
    float a = (float)e->since / base;
    return a > 1.0f ? 1.0f : a;
}

float tm_tick_off(const tm_engine *e)
{
    float x = e->tk_free ? e->tk_drift / e->step_len : 0.0f;
    return x - (float)(int)x;
}

/* ----------------------------------------------------------------- the engine --- */
void tm_init(tm_engine *e, float sample_rate, uint32_t seed)
{
    /* seconds; chosen so no two share a short common multiple (4:37 / 11:03 / 17:29 are the spec's) */
    static const float PERIOD[TM_ITCH][3] = {
        { 277.0f, 1049.0f, 97.0f },      /* energy */
        { 663.0f, 149.0f, 1543.0f },     /* density */
        { 431.0f, 1289.0f, 83.0f },      /* tension */
        { 787.0f, 211.0f, 1873.0f },     /* memory */
    };
    /* sends: the chord, the bleep and the tick already go into the echo, and all but kick and sub into the cavern */
    static const float X0[TM_NPARAM - TM_P_X] = {
        0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.0f, 0.5f,
        0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
        0.875f, 0.5f, 0.0f, 0.5f,        /* echo time 3/16, tone, duck, wet */
        0.0f, 0.5f, 0.5f, 0.8f,          /* arp off; 8ths, five notes, four in five */
        0.0f, 0.0f,                      /* four on the floor; the bass as the machine rolls it */
        0.5f,                            /* a temper: the first fit after some seven minutes */
        0.5f, 0.5f, 0.5f, 0.5f,          /* kick: click, snap, drop, fall as the kinds have them */
        0.5f, 0.0f, 0.5f, 0.5f,          /* sub: glide, no drive, body, it gets out of the kick's way */
        0.5f, 0.5f, 0.5f, 0.0f,          /* pad: a second and a bit in, two and a bit out, its drift, low-pass */
        0.3f, 0.0f, 0.0f, 0.6f,          /* chord: a little hollow, true intervals, struck, a sharper filter */
        0.5f, 0.5f, 0.5f, 0.0f,          /* bleep: res, grit, sweep, no noise */
        0.0f, 0.5f, 0.5f, 0.5f,          /* hats: no grit, width, open, air */
        0.5f, 0.5f, 0.5f, 0.5f,          /* tick: ratio, index, pan, chirp */
        0.0f, 0.0f, 0.5f, 0.5f,          /* no scrunch, no juice; the squelch shuts in a tenth; the middle and the sub */
    };
    static const float VP0[TM_VP_N] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.36f, 0.0f, 0.0f };   /* no modulation; on TONE; the first kind */
    static const float PAR0[TM_P_VOICE] = {
        0.5f, 0.5f, 0.5f, 0.5f,          /* depth, heat, spin, tend */
        0.5f, 0.5f, 0.5f, 0.5f,          /* walk, mutate, symmetry, decay */
        0.5f, 0.5f, 0.5f, 0.5f,          /* rates, amount */
        0.5f, 0.5f, 0.3f, 0.5f,          /* density, arc (25 minutes), swing, drops */
        0.5f, 0.5f, 0.5f, 0.5f,          /* reverb, delay, return, filter (the middle: open) */
        0.7f, 0.5f, 0.5f, 0.85f,         /* roll, pluck, rumble, unz */
        0.4f, 0.5f, 0.6f, 0.5f,          /* tempo (132), drive, stab, clap */
        0.6f, 0.5f, 0.5f, 0.5f,          /* siren, clang, wind, doom */
        0.5f, 0.5f, 0.5f, 0.5f,          /* hits: as the machine decides */
        0.0f, 0.15f, 0.1f, 0.0f,         /* ratchets: a few on the hats and the stab */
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
    e->nz = 0x2545F491u;
    for (i = 0; i < 8; i++)
        tm_rnd(e);
    for (i = 0; i < TM_ITCH; i++)
        for (k = 0; k < 3; k++)
            lfo_set(e, &e->slow[i][k], PERIOD[i][k]);
    for (k = 0; k < TM_NVOICE; k++)
        e->v[k].cell = -1;
    e->vl_rnd = 0x1988u;
    e->k_lvl = e->s_tune = e->p_tune = 1.0f;
    for (k = 0; k < TM_NPARAM; k++) {
        e->par[k] = k < TM_P_VOICE ? PAR0[k] : k < TM_P_X ? VP0[(k - TM_P_VOICE) % TM_VP_N] : X0[k - TM_P_X];
        par_apply(e, k);
    }
    e->mf_g = e->mf_g_to;
    e->mf_k = 1.2f;
    for (k = 0; k < TM_NV; k++) {
        e->sg_e[k] = 4.0f * X0[k] * X0[k];
        e->sg_c[k] = 4.0f * X0[TM_NV + k] * X0[TM_NV + k];
    }
    e->fx_wet = 1.0f;
    e->d_damp = 0.47f;
    for (k = 0; k < TM_NV; k++) {
        e->vgain[k] = 1.0f;
        e->cast_g[k] = k == TM_V_PAD ? 1.0f : 0.0f;
    }
    e->cb_d[0] = e->cb_d[1] = 400;
    e->k_cd = 0.985f;
    e->cast = 1u << TM_V_PAD;            /* it begins with the pad over the bones */
    e->ar_to[TM_V_PAD] = 1.0f;
    e->fg = TM_V_PAD;
    e->sc_n = 1;
    e->sc_bars = 16;                     /* FOUNDATION, with the pad of the intro: DEVELOPMENT keeps it */
    e->sec = TM_SEC_FOUND;
    e->sec_next = TM_SEC_DEVEL;
    e->sec_set = 1u << TM_V_PAD;
    mo_new(e);
    e->kz = 0x51ED270Bu;
    e->gate = e->gate_to = 1.0f;
    e->run = 1;
    e->run_g = 1.0f;
    e->si_lfo.inc = (uint32_t)(4294967296.0f / (37.0f * e->ctrl_rate));
    e->wn_lfo.inc = (uint32_t)(4294967296.0f / (53.0f * e->ctrl_rate));
    stab_new(e, 1);
    e->r_mask = 0xEEEE;
    e->step_now = e->step_len;
    e->step_acc = e->step_len;                           /* the first step falls on the first sample */
    e->tk_len = e->step_len;
    e->drop_start = -1;
    e->ghost_step = -1;
    e->chord_step = e->chord_again = -1;
    e->blip_step[0] = e->blip_step[1] = -1;
    e->mo_bar = 0;
    e->bars_to_pad = 2;                                  /* the second note answers in bar two */
    e->bars_to_chord = 6 + (int)(tm_rnd(e) % 5u);        /* the first chord after the kick has settled in */
    e->call = -1;
    e->call_bars = 165 + (int)(tm_rnd(e) % 100u);        /* the first CALL in five to eight minutes */
    e->s_note = 33;                                      /* A1 */
    e->s_hz = e->s_hz_to = tm_note_hz(33);
    e->k_ad = e->k_pd = 1.0f;
    e->k_drive = 1.5f;
    e->dc_r = 1.0f - 6.2831853f * 20.0f / sample_rate;
    e->phase = -1;
    ctrl_tick(e);                                        /* a state before the first bar decides anything */
    cell_wake(e, 3);                                     /* A3 is there from the first second */
    tm_emit(e, TM_EV_SEED, 3, 0);
}

void tm_space(tm_engine *e, float *mem, uint32_t n)
{
    /* at half the sample rate */
    static const uint16_t RV[4] = { 777, 939, 1103, 1309 }, AP[2] = { 71, 190 }, RM[2] = { 819, 1171 };
    float k = e->sr / 44100.0f;
    uint32_t len[12], need = 0, i;
    tm_line *ln[12];
    ln[0] = &e->dl; ln[1] = &e->dr;
    len[0] = len[1] = (uint32_t)(1.05f * 1.5f * e->sr * 60.0f / 120.0f / 4.0f + 0.5f);   /* 3/16 a side at the slowest tempo */
    for (i = 0; i < 4; i++) { ln[2 + i] = &e->rv[i]; len[2 + i] = (uint32_t)((float)RV[i] * k); }
    for (i = 0; i < 2; i++) { ln[6 + i] = &e->ap[i]; len[6 + i] = (uint32_t)((float)AP[i] * k); }
    for (i = 0; i < 2; i++) { ln[8 + i] = &e->rm[i]; len[8 + i] = (uint32_t)((float)RM[i] * k); }
    for (i = 0; i < 2; i++) { ln[10 + i] = &e->cb[i]; len[10 + i] = (uint32_t)(1024.0f * k); }
    for (i = 0; i < 12; i++)
        need += len[i];
    for (i = 0; i < 12; i++) {
        ln[i]->buf = mem && n >= need ? mem : 0;
        ln[i]->len = len[i];
        ln[i]->w = 0;
        if (mem)
            mem += len[i];
    }
    e->d_max = (float)len[0];
    par_apply(e, TM_P_TEMPO);
}

void tm_render(tm_engine *e, float *l, float *r, int n)
{
    int i, k;
    if (e->key_note) {
        bleep_play(e, e->key_note, 0);
        e->key_note = 0;
    }
    for (i = 0; i < n; i++) {
        float hx = 0.0f, ty = 0.0f, kick, sub, pl = 0.0f, pr = 0.0f, hp, g, sp, mid = 0.0f, top = 0.0f, tl = 0.0f, tr = 0.0f;
        float xl, xr, fxl = 0.0f, fxr = 0.0f, rvin, ping = 0.0f, cx = 0.0f, fo[2] = { 0.0f, 0.0f };

        if (e->run) {
            if (e->step_acc >= e->step_now) {
                e->step_acc -= e->step_now;
                step_tick(e);
            }
            e->step_acc += 1.0f;
            for (k = 0; k < 4; k++)
                if (e->rat[k].left > 0 && (e->rat[k].acc += 1.0f) >= e->rat[k].gap) {
                    e->rat[k].acc -= e->rat[k].gap;
                    e->rat[k].left--;
                    rat_fire(e, k);
                }
        }
        if (e->tk_free && e->run) {
            if (e->tk_acc >= e->tk_len) {
                e->tk_acc -= e->tk_len;
                tick_step(e);
            }
            e->tk_acc += 1.0f;
        }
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
        kick = e->k_drive * e->k_amp * e->k_att * tm_sin(e->k_ph);
        if (e->k_click > 1e-3f) {        /* two milliseconds of noise on the front */
            e->kz = e->kz * 1664525u + 1013904223u;
            kick += 0.9f * e->k_click * (float)(int32_t)e->kz * (1.0f / 2147483648.0f);
            e->k_click *= e->k_cd;
        }
        kick = tm_soft(kick);
        if (e->k_crush)
            kick = (float)(int)(kick * 6.0f) * (1.0f / 6.0f);
        kick *= e->k_lvl;

        /* sub: ducks to the kick, a little second harmonic with tension */
        e->duck_t *= e->duck_d;
        if (e->duck_t < 1e-6f)
            e->duck_t = 0.0f;
        e->duck += (e->duck_t - e->duck) * 0.012f;
        if (e->duck < 1e-6f)
            e->duck = 0.0f;
        e->s_ph += (uint32_t)(e->s_hz * e->s_tune * e->hz2inc);
        sp = tm_sin(e->s_ph);
        if (e->s_kind) {                 /* wobble: an edge that opens and shuts; hollow: squared off; growl: the edge stays */
            float w = 0.5f + 0.5f * tm_sin(e->s_wob);
            e->s_wob += e->s_wob_inc;
            if (e->s_kind == 2)
                sp = 0.7f * tm_soft(3.5f * sp);
            else {
                float fb = e->s_kind == 1 ? w : 0.7f + 0.3f * e->state[TM_TENSION];
                e->s_y = 0.5f * (e->s_y + tm_sin(e->s_ph + (uint32_t)(int32_t)(e->s_y * 1.0e9f * fb)));
                sp = e->s_kind == 1 ? e->s_y * (0.55f + 0.45f * w) : 0.9f * e->s_y;
            }
        }
        if (e->s_fold > 0.01f) {         /* TONE folds it over, and the fold opens as the sub comes back from the kick: ENV is how fast */
            float open = 0.25f + 0.75f * (1.0f - e->duck), fold = 1.0f + 0.95f * e->s_fold * (2.0f - e->s_fold) * open, y;
            y = tm_sin((uint32_t)(int32_t)(sp * fold * 1073741824.0f));
            if (e->s_fold > 0.5f)        /* past the middle it folds a second time: a growl with teeth */
                y = tm_sin((uint32_t)(int32_t)(y * (1.0f + 1.9f * (e->s_fold - 0.5f) * open) * 1073741824.0f));
            sp += tm_clamp(3.0f * e->s_fold, 0.0f, 1.0f) * (y - sp);
        }
        if (e->s_drv > 0.0f)             /* the sub's DRIVE */
            sp = tm_soft(sp * (1.0f + 5.0f * e->s_drv)) * (1.0f - 0.25f * e->s_drv);
        sub = 0.34f * e->vgain[TM_V_SUB] * (1.0f - e->s_duck * e->duck)
              * (sp + (0.18f * e->state[TM_TENSION] + e->s_body) * e->s_harm * tm_sin(e->s_ph * 2u)) * e->s_keep;
        if (e->r_amp > 1e-4f) {          /* the roll */
            float f;
            e->r_ph += e->r_inc;
            e->r_y = tm_sin(e->r_ph + (uint32_t)(int32_t)(e->r_y * 820278331.0f));
            e->r_amp *= e->r_ad;
            e->r_env *= e->r_ed;
            f = 0.02f + e->r_sweep * e->r_env;
            e->r_lo += f * e->r_band;
            e->r_band += f * (e->r_y - e->r_lo - 0.8f * e->r_band);
            sub += e->r_gain * e->r_lo * e->r_amp;
        } else if (e->r_amp > 0.0f)
            e->r_amp = e->r_lo = e->r_band = e->r_y = 0.0f;

        /* the drone: per voice one modulator into two detuned carriers, left and right */
        for (k = 0; k < TM_NVOICE; k++) {
            tm_voice *v = &e->v[k];
            float m, a, b, bal;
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
            bal = v->bal * e->width;
            pl += (a * e->w_main + b * e->w_cross) * (1.0f - bal);
            pr += (b * e->w_main + a * e->w_cross) * (1.0f + bal);
        }
        /* a state-variable low-pass per side; the cutoff follows energy */
        {   /* FILTER: low, band, high or notch out of the same filter */
            float h0, h1;
            e->f_low[0] += e->f_c * e->f_band[0];
            h0 = pl - e->f_low[0] - e->f_q * e->f_band[0];
            e->f_band[0] += e->f_c * h0;
            e->f_low[1] += e->f_c * e->f_band[1];
            h1 = pr - e->f_low[1] - e->f_q * e->f_band[1];
            e->f_band[1] += e->f_c * h1;
            hp = h1;
            fo[0] = e->p_ft == 0 ? e->f_low[0] : e->p_ft == 1 ? 1.4f * e->f_band[0] : e->p_ft == 2 ? h0 : e->f_low[0] + h0;
            fo[1] = e->p_ft == 0 ? e->f_low[1] : e->p_ft == 1 ? 1.4f * e->f_band[1] : e->p_ft == 2 ? h1 : e->f_low[1] + h1;
        }
        /* a 20 Hz DC blocker: a ratio-1 modulator leaves a sideband at the detune (under 1 Hz), and the
         * pump would turn that into a thump on every kick */
        {
            float sl = fo[0], sr2 = fo[1];
            if (e->p_kd == 3) {   /* abyss: driven flat */
                sl = 0.55f * tm_soft(3.2f * sl);
                sr2 = 0.55f * tm_soft(3.2f * sr2);
            }
            e->dc_y[0] = sl - e->dc_x[0] + e->dc_r * e->dc_y[0];
            e->dc_x[0] = sl;
            e->dc_y[1] = sr2 - e->dc_x[1] + e->dc_r * e->dc_y[1];
            e->dc_x[1] = sr2;
        }
        e->p_gate *= e->p_gd;
        g = (1.0f - e->pump * e->duck) * (1.0f - e->p_gdep * (1.0f - e->p_gate)) * (1.0f + 1.2f * e->p_gdep);    /* the pad breathes with the kick, and ENV chops it */
        pl = e->dc_y[0] * g;
        pr = e->dc_y[1] * g;
        if (!(pl - pl == 0.0f) || !(pr - pr == 0.0f)) {   /* NaN or infinity: it would stay in the filter for good */
            e->f_low[0] = e->f_low[1] = e->f_band[0] = e->f_band[1] = 0.0f;
            e->dc_x[0] = e->dc_x[1] = e->dc_y[0] = e->dc_y[1] = 0.0f;
            pl = pr = 0.0f;
        }

        /* the swells of a CALL: three sines a note, low */
        for (k = 0; k < 2; k++) {
            tm_swell *s = &e->sw[k];
            if (s->stage == 0 && s->amp < 1e-6f)
                continue;
            s->amp += s->amp_d;
            s->ph[0] += s->inc[0];
            s->ph[1] += s->inc[1];
            s->ph[2] += s->inc[2];
            mid += s->amp * (tm_sin(s->ph[0]) + tm_sin(s->ph[1]) + tm_sin(s->ph[2]));
        }

        /* the dub chord: four saw-like notes (a sine that feeds its own phase), one low-pass with an envelope */
        if (e->c_amp > 1e-4f) {
            float x = 0.0f, f;
            for (k = 0; k < 4; k++) {
                e->c_ph[k] += e->c_inc[k];
                e->c_y[k] = tm_sin(e->c_ph[k] + (uint32_t)(int32_t)(e->c_y[k] * e->c_fb));         /* 0.9 rad */
                x += e->c_y[k];
            }
            e->c_amp *= e->c_ad;
            e->c_env *= e->c_ed;
            if (e->c_rise < 1.0f)
                e->c_rise += e->c_ri;
            f = 6.2831853f * (300.0f + (700.0f + 1500.0f * e->state[TM_ENERGY]) * e->c_env * e->c_sweep) / e->sr * e->c_tone;
            if (f > 0.9f)
                f = 0.9f;
            e->c_lo += f * e->c_band;
            e->c_band += f * (0.25f * x - e->c_lo - e->c_q * e->c_band);
            cx = 0.36f * (e->c_drv > 0.0f ? 0.8f * tm_soft(e->c_drv * e->c_lo) : e->c_lo) * e->c_amp * (e->c_rise < 1.0f ? e->c_rise : 1.0f);
            mid += cx;
        } else if (e->c_amp > 0.0f)
            e->c_amp = e->c_lo = e->c_band = 0.0f;
        if (e->cb_wet > 0.0f && e->cb[0].buf) {      /* HOLLOW: the combs ring on after the chord has gone */
            float y = 0.0f;
            for (k = 0; k < 2; k++) {
                tm_line *c = &e->cb[k];
                uint32_t rd = (c->w + c->len - (uint32_t)e->cb_d[k]) % c->len;
                float o = cx + e->cb_fb * c->buf[rd];
                flush(&o);
                c->buf[c->w] = o;
                c->w = c->w + 1 >= c->len ? 0 : c->w + 1;
                y += o;
            }
            mid += 0.5f * e->cb_wet * (1.0f - e->cb_fb) * 2.4f * y;
        }

        /* a squelch: a saw-like sine into a resonant low-pass whose cutoff falls with its envelope */
        if (e->bl.amp > 1e-4f) {
            tm_bleep *b = &e->bl;
            float y, f;
            if (e->bl_glide != 1.0f) {
                e->bl_finc *= e->bl_glide;
                b->inc = (uint32_t)e->bl_finc;
            }
            b->ph += b->inc;
            y = tm_sin(b->ph + (uint32_t)(int32_t)(b->y1 * e->bl_fb));
            if (e->bl_nz > 0.0f) {       /* NOISE: grit in the note */
                e->nz = e->nz * 1664525u + 1013904223u;
                y += e->bl_nz * ((float)(int32_t)e->nz * (1.0f / 2147483648.0f) - y);
            }
            if (e->bl_trem_inc && ((e->bl_trem += e->bl_trem_inc) & 0x80000000u))
                y = 0.0f;
            b->y1 = 0.5f * (b->y1 + y);
            b->amp *= b->amp_d;
            b->env *= b->env_d;
            f = b->cut + b->cut_env * b->env;
            b->lo += f * b->band;
            b->band += f * (y - b->lo - b->q * b->band);
            top += tm_soft(b->lo * b->gain) * b->amp * 0.3f;
        } else if (e->bl.amp > 0.0f)
            e->bl.amp = e->bl.lo = e->bl.band = e->bl.y1 = 0.0f;

        /* hats: noise held two samples for grit, high-passed twice */
        if (e->h_amp > 1e-5f) {
            float x;
            if (!(e->t & (e->h_kind == 2 ? 15u : e->h_hold))) {
                e->nz = e->nz * 1664525u + 1013904223u;
                e->h_nz = (float)(int32_t)e->nz * (1.0f / 2147483648.0f);
            }
            x = e->h_nz;
            if (e->h_kind == 1) {
                e->h_ph += (uint32_t)(5400.0f * e->hz2inc);
                e->h_phm += (uint32_t)(7937.0f * e->hz2inc);
                x = tm_sin(e->h_ph + (uint32_t)(int32_t)(tm_sin(e->h_phm) * 1.9e9f));
            }
            e->h_lp[0] += e->h_c * (x - e->h_lp[0]);
            x -= e->h_lp[0];
            e->h_lp[1] += e->h_c2 * (x - e->h_lp[1]);       /* AIR: the second corner */
            x -= e->h_lp[1];
            e->h_amp *= e->h_ad;
            x *= e->h_amp * e->vgain[TM_V_HATS];
            hx = x;
            {
                float wv = e->h_w, wd = (wv < 0.5f ? 0.6f * wv : 0.3f) + (wv > 0.5f ? 4.4f * (wv - 0.5f) : 0.0f) * ((e->nz >> 16 & 1u) ? 1.0f : -1.0f);     /* WIDTH: each hit leans its own way */
                tl += (2.5f - wd) * x;
                tr += (2.5f + wd) * x;
            }
        } else
            e->h_amp = 0.0f;

        /* unz: noise and two oscillators that will not agree, high-passed as the hats are, leaning the other way */
        if (e->z_amp > 1e-5f) {
            float x, m;
            if (!(e->t & (e->z_kind == 2 ? 7u : 0u))) {
                e->zz = e->zz * 1664525u + 1013904223u;
                e->z_nz = (float)(int32_t)e->zz * (1.0f / 2147483648.0f);
            }
            e->z_ph += (uint32_t)(6100.0f * e->hz2inc);
            e->z_phm += (uint32_t)(8731.0f * e->hz2inc);
            m = tm_sin(e->z_ph + (uint32_t)(int32_t)(tm_sin(e->z_phm) * 1.9e9f));
            x = e->z_kind == 1 ? 0.35f * e->z_nz + 0.75f * m : 0.8f * e->z_nz + 0.3f * m;
            e->z_lp[0] += 0.5f * e->h_c * (x - e->z_lp[0]);     /* the first corner an octave under the hats': it has a body */
            x -= e->z_lp[0];
            e->z_lp[1] += e->h_c * (x - e->z_lp[1]);
            x -= e->z_lp[1];
            e->z_amp *= e->z_ad;
            x *= e->z_amp * e->vgain[TM_V_HATS];
            hx += x;
            tl += 2.8f * x;
            tr += 2.2f * x;
        } else
            e->z_amp = 0.0f;

        if (e->cr_amp > 1e-5f) {         /* the crash: bright noise, a second long, half of it into the space */
            float x;
            e->kz = e->kz * 1664525u + 1013904223u;
            x = (float)(int32_t)e->kz * (1.0f / 2147483648.0f);
            e->cr_lp += 0.3f * (x - e->cr_lp);
            x = (x - e->cr_lp) * e->cr_amp;
            e->cr_amp *= e->cr_ad;
            tl += 1.1f * x;
            tr += 0.9f * x;
            ping += x;
        } else
            e->cr_amp = 0.0f;

        /* the tick and the bell */
        if (e->tk.amp > 1e-5f) {
            tm_ping *p = &e->tk;
            float y;
            if (e->tk_ex != 0.0f) {
                float m = 1.0f + e->tk_ex;
                e->tk_ex *= e->tk_exd;
                if (e->tk_ex < 1e-4f && e->tk_ex > -1e-4f)
                    e->tk_ex = 0.0f;
                p->ph += (uint32_t)(e->tk_base * m);
                p->ph_m += (uint32_t)((float)p->inc_m * m);
            } else {
                p->ph += p->inc;
                p->ph_m += p->inc_m;
            }
            y = tm_sin(p->ph + (uint32_t)(int32_t)(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
            p->amp *= p->amp_d;
            y *= e->vgain[TM_V_TICK];
            ty = y;
            tl += y * (1.0f - p->bal);
            tr += y * (1.0f + p->bal);
            ping += y;
        } else
            e->tk.amp = 0.0f;
        if (e->bell.amp > 1e-5f) {
            tm_ping *p = &e->bell;
            float y;
            p->ph += p->inc;
            p->ph_m += p->inc_m;
            y = tm_sin(p->ph + (uint32_t)(int32_t)(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
            p->amp *= p->amp_d;
            p->idx *= p->idx_d;
            tl += y * (1.0f - p->bal);
            tr += y * (1.0f + p->bal);
            ping += y;
        } else
            e->bell.amp = 0.0f;
        if (e->clang.amp > 1e-5f) {      /* metal, far away: all of it goes to the space */
            tm_ping *p = &e->clang;
            float y;
            p->ph += p->inc;
            p->ph_m += p->inc_m;
            y = tm_sin(p->ph + (uint32_t)(int32_t)(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
            p->amp *= p->amp_d;
            p->idx *= p->idx_d;
            tl += 0.5f * y * (1.0f - p->bal);
            tr += 0.5f * y * (1.0f + p->bal);
            ping += 2.5f * y;
        } else
            e->clang.amp = 0.0f;

        /* the stab loop: two saw-like notes a hair apart into a low-pass that snaps shut */
        if (e->st_amp > 1e-4f) {
            float x, f;
            e->st_ph[0] += e->st_inc[0];
            e->st_ph[1] += e->st_inc[1];
            e->st_y[0] = tm_sin(e->st_ph[0] + (uint32_t)(int32_t)(e->st_y[0] * e->st_fb));
            e->st_y[1] = tm_sin(e->st_ph[1] + (uint32_t)(int32_t)(e->st_y[1] * e->st_fb));
            x = 0.5f * (e->st_y[0] + e->st_y[1]);
            e->st_amp *= e->st_ad;
            e->st_env *= e->st_ed;
            f = 0.03f + e->st_cut * (0.25f + 0.75f * e->st_env);
            if (f > 0.9f)
                f = 0.9f;
            e->st_lo += f * e->st_band;
            e->st_band += f * (x - e->st_lo - e->st_res * e->st_band);
            mid += 0.60f * e->par[TM_P_STAB] * tm_soft(e->st_drv * e->st_lo) * e->st_amp * e->st_out;
        } else if (e->st_amp > 0.0f)
            e->st_amp = e->st_lo = e->st_band = e->st_y[0] = e->st_y[1] = 0.0f;

        /* the clap */
        if (e->cl_amp > 1e-4f || e->cl_n > 0) {
            float x;
            e->kz = e->kz * 1664525u + 1013904223u;
            x = (float)(int32_t)e->kz * (1.0f / 2147483648.0f) * e->cl_amp;
            e->cl_amp *= e->cl_ad;
            if (e->cl_n > 0 && --e->cl_t <= 0) {
                e->cl_amp = 1.0f;
                e->cl_t = (int)(0.011f * e->sr);
                if (--e->cl_n == 0)
                    e->cl_ad = tm_fall(e, 0.09f);    /* the last burst rings */
            }
            e->cl_lo += 0.17f * e->cl_band;          /* a band around 1.2 kHz */
            e->cl_band += 0.17f * (x - e->cl_lo - 0.9f * e->cl_band);
            x = 0.50f * e->cl_band * e->vgain[TM_V_HATS];
            tl += x;
            tr += x;
            ping += 0.8f * x;
        } else
            e->cl_lo = e->cl_band = 0.0f;

        /* the world: siren, wind, the cluster; all of it breathes with the kick */
        {
            float w = 1.0f - 0.7f * e->duck, y = 0.0f, z;
            e->si_amp += (e->si_lvl - e->si_amp) * 0.0002f;
            e->dm_amp += (e->dm_lvl - e->dm_amp) * 0.0002f;
            e->wn_amp += (e->wn_lvl - e->wn_amp) * 0.0005f;
            if (e->si_amp > 1e-5f) {     /* two voices a fifth of a tone apart, wailing */
                e->si_ph[0] += (uint32_t)(e->si_hz * e->hz2inc);
                e->si_ph[1] += (uint32_t)(e->si_hz * 1.023f * e->hz2inc);
                y = e->si_amp * (tm_sin(e->si_ph[0] + (uint32_t)(int32_t)(tm_sin(e->si_ph[0] * 2u) * 3.0e8f)) + tm_sin(e->si_ph[1]));
                tl += 0.6f * y * w;
                tr += 0.4f * y * w;
                ping += 1.5f * y;
            }
            if (e->dm_amp > 1e-5f) {     /* A2 and B flat 2, saw-like, kept dark */
                e->dm_ph[0] += (uint32_t)(110.0f * e->hz2inc);
                e->dm_ph[1] += (uint32_t)(116.54f * e->hz2inc);
                e->dm_y[0] = tm_sin(e->dm_ph[0] + (uint32_t)(int32_t)(e->dm_y[0] * 820278331.0f));
                e->dm_y[1] = tm_sin(e->dm_ph[1] + (uint32_t)(int32_t)(e->dm_y[1] * 820278331.0f));
                e->dm_lp += 0.05f * (e->dm_y[0] + e->dm_y[1] - e->dm_lp);
                e->dm_dc += 0.002f * (e->dm_lp - e->dm_dc);
                z = e->dm_amp * (e->dm_lp - e->dm_dc) * w;
                pl += z;
                pr += z;
            }
            if (e->wn_amp > 1e-5f) {
                e->kz = e->kz * 1664525u + 1013904223u;
                z = (float)(int32_t)e->kz * (1.0f / 2147483648.0f);
                e->wn_lo += e->wn_f * e->wn_band;
                e->wn_band += e->wn_f * (z - e->wn_lo - 0.5f * e->wn_band);
                z = e->wn_amp * e->wn_band * w;
                tl += z;
                tr += z;
                ping += z;
            }
        }
        mid *= e->vgain[TM_V_CHORD] * (1.0f - 0.5f * e->duck);
        top *= e->vgain[TM_V_BLEEP];

        /* the space, when its memory is there. It runs at half the sample rate: every second sample takes the
         * mean of two inputs and its output is held. What it holds is dark (the loops are low-passed) */
        if (e->dl.buf) {
            /* each voice's own way in: what a send adds to (or takes from) what the machine already sends.
             * Kick and sub go in without their bottom, or the loop would only boom */
            float lo = e->sg_e[TM_V_KICK] * 0.5f * kick + e->sg_e[TM_V_SUB] * 1.2f * sub;
            float lc = e->sg_c[TM_V_KICK] * 0.5f * kick + e->sg_c[TM_V_SUB] * 1.2f * sub;
            e->se_lp += 0.04f * (lo - e->se_lp);
            e->sc_lp += 0.04f * (lc - e->sc_lp);
            e->sp_send += mid + 0.7f * top + 0.4f * ping + (lo - e->se_lp) + e->sg_e[TM_V_PAD] * 0.3f * (pl + pr)
                          + (e->sg_e[TM_V_CHORD] - 1.0f) * mid + (e->sg_e[TM_V_BLEEP] - 1.0f) * 0.7f * top
                          + e->sg_e[TM_V_HATS] * 2.0f * hx + (e->sg_e[TM_V_TICK] - 1.0f) * 0.4f * ty;
            e->sp_dry += 0.5f * mid + 0.6f * top + 0.30f * (tl + tr) + 0.22f * (pl + pr) + (lc - e->sc_lp)
                         + (e->sg_c[TM_V_PAD] - 1.0f) * 0.22f * (pl + pr) + (e->sg_c[TM_V_CHORD] - 1.0f) * 0.5f * mid
                         + (e->sg_c[TM_V_BLEEP] - 1.0f) * 0.6f * top + (e->sg_c[TM_V_HATS] - 1.0f) * 1.5f * hx
                         + (e->sg_c[TM_V_TICK] - 1.0f) * 0.6f * ty;
            e->sp_kick += kick;
            if (e->t & 1u) {
                float a, b, c, d, s, y, rm;
                /* ping-pong: what leaves the left line enters the right one, and back; the loop darkens and thins */
                xl = ln_read(&e->dl);
                xr = ln_read(&e->dr);
                e->d_lp[0] += e->d_damp * (xl - e->d_lp[0]);
                e->d_lp[1] += e->d_damp * (xr - e->d_lp[1]);
                e->d_hp[0] += 0.04f * (e->d_lp[0] - e->d_hp[0]);
                e->d_hp[1] += 0.04f * (e->d_lp[1] - e->d_hp[1]);
                ln_write(&e->dl, (e->swap ? 0.0f : 0.5f * e->sp_send) + e->d_fb * tm_soft(e->d_lp[1] - e->d_hp[1]));
                ln_write(&e->dr, e->d_fb * tm_soft(e->d_lp[0] - e->d_hp[0]));
                e->sp_l = e->d_ret * (xl + e->w_pp * (xr - xl));
                e->sp_r = e->d_ret * (xr + e->w_pp * (xl - xr));
                e->sp_dl = 0.5f * (e->sp_l + e->sp_r);

                /* the cavern: two all-passes, then four lines that feed each other */
                rvin = e->rv_send * (0.5f * e->sp_dry + 0.45f * e->d_ret * (xl + xr));
                for (k = 0; k < 2; k++) {
                    y = ln_read(&e->ap[k]);
                    s = rvin + 0.6f * y;
                    ln_write(&e->ap[k], s);
                    rvin = y - 0.6f * s;
                }
                a = ln_read(&e->rv[0]);
                b = ln_read(&e->rv[1]);
                c = ln_read(&e->rv[2]);
                d = ln_read(&e->rv[3]);
                e->rv_lp[0] += e->rv_damp * (a - e->rv_lp[0]);
                e->rv_lp[1] += e->rv_damp * (b - e->rv_lp[1]);
                e->rv_lp[2] += e->rv_damp * (c - e->rv_lp[2]);
                e->rv_lp[3] += e->rv_damp * (d - e->rv_lp[3]);
                s = 0.5f * (e->rv_lp[0] + e->rv_lp[1] + e->rv_lp[2] + e->rv_lp[3]);
                ln_write(&e->rv[0], rvin + e->rv_g * (e->rv_lp[0] - s));
                ln_write(&e->rv[1], rvin + e->rv_g * (e->rv_lp[1] - s));
                ln_write(&e->rv[2], rvin + e->rv_g * (e->rv_lp[2] - s));
                ln_write(&e->rv[3], rvin + e->rv_g * (e->rv_lp[3] - s));
                e->sp_l += 0.6f * (a - c);
                e->sp_r += 0.6f * (b - d);

                /* the rumble: the kick into two short lines, clipped, nothing left above 92 Hz */
                a = ln_read(&e->rm[0]);
                b = ln_read(&e->rm[1]);
                ln_write(&e->rm[0], 0.30f * e->sp_kick + 0.74f * b);
                ln_write(&e->rm[1], 0.30f * e->sp_kick + 0.74f * a);
                rm = tm_soft(2.0f * (a + b));
                e->rm_lp[0] += 0.026f * (rm - e->rm_lp[0]);
                e->rm_lp[1] += 0.026f * (e->rm_lp[0] - e->rm_lp[1]);
                e->sp_send = e->sp_dry = e->sp_kick = 0.0f;
            }
            g = e->fx_wet * (1.0f - e->fx_dk * e->duck);
            fxl = g * e->sp_l;
            fxr = g * e->sp_r;
            g = e->rm_lp[1] * e->rm_gain * (1.0f - 0.92f * e->duck);    /* ducked by the kick, it sits with the sub */
            sub += g;
#ifdef TM_HOST_TAPS
            if (e->tap[TM_TAP_DELAY]) e->tap[TM_TAP_DELAY][i] = e->fx_wet * (1.0f - e->fx_dk * e->duck) * e->sp_dl;   /* as it is heard */
            if (e->tap[TM_TAP_RUMBLE]) e->tap[TM_TAP_RUMBLE][i] = g;
#endif
        }

        if (e->sq_on) {                  /* SCRUNCH: the middle (and what WHO adds) crumpled, crushed and squelched */
            float x = mid + (e->par[TM_P_WHO] > 0.34f ? sub : 0.0f) + (e->par[TM_P_WHO] > 0.67f ? top : 0.0f), y = x, gc, hp2;
            if (e->sq_g > 1.0f) {
                float u = e->sq_g * x * 0.25f + 0.25f;
                int fk = (int)(u + 1024.0f) - 1024;
                u -= (float)fk;
                y = (u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u) * e->sq_out;    /* a triangle fold: small, it is x again */
                if (++e->sq_cnt >= e->sq_n) {
                    e->sq_cnt = 0;
                    e->sq_hold = y;
                }
                y = e->sq_hold;
            }
            if (e->sq_k > 0.0f) {
                gc = e->sq_gb * (1.0f + e->sq_k * e->sq_env * e->sq_env);
                if (gc > 0.7f)
                    gc = 0.7f;
                e->sq_lp += gc * e->sq_bp;
                hp2 = y - e->sq_lp - e->sq_q * e->sq_bp;
                e->sq_bp = tm_soft(e->sq_bp + gc * hp2);
                y = e->sq_lp;
                e->sq_env *= e->sq_dec;
            }
            mid = y;                     /* what went in comes out changed, all of it in the middle now */
            if (e->par[TM_P_WHO] > 0.34f)
                sub = 0.0f;
            if (e->par[TM_P_WHO] > 0.67f)
                top = 0.0f;
        }
#ifdef TM_HOST_TAPS
        if (e->tap[TM_TAP_KICK]) e->tap[TM_TAP_KICK][i] = kick;
        if (e->tap[TM_TAP_SUB]) e->tap[TM_TAP_SUB][i] = sub;
        if (e->tap[TM_TAP_PAD]) e->tap[TM_TAP_PAD][i] = 0.5f * (pl + pr);
        if (e->tap[TM_TAP_MID]) e->tap[TM_TAP_MID][i] = mid;
        if (e->tap[TM_TAP_TOP]) e->tap[TM_TAP_TOP][i] = top + 0.5f * (tl + tr);
        if (e->tap[TM_TAP_CAVERN]) e->tap[TM_TAP_CAVERN][i] = e->dl.buf ? 0.5f * (fxl + fxr) - e->tap[TM_TAP_DELAY][i] : 0.0f;
#endif
        /* the sum through the master low-pass (unless it is open), then the soft ceiling */
        xl = e->drive_now * (0.56f * kick + sub + pl + mid + top + tl + fxl);
        xr = e->drive_now * (0.56f * kick + sub + pr + mid + top + tr + fxr);
        if (e->mf_open) {
            e->gate += (e->gate_to - e->gate) * 0.003f;
            l[i] = 0.9f * tm_soft(xl) * e->gate;
            r[i] = 0.9f * tm_soft(xr) * e->gate;
            e->t++;
            continue;
        }
        hp = (xl - (e->mf_k + e->mf_g) * e->mf_s1[0] - e->mf_s2[0]) * e->mf_d;
        g = e->mf_g * hp;
        sp = g + e->mf_s1[0];
        e->mf_s1[0] = g + sp;
        g = e->mf_g * sp;
        xl = g + e->mf_s2[0];
        e->mf_s2[0] = g + xl;
        if (e->mf_hp)
            xl = hp;
        hp = (xr - (e->mf_k + e->mf_g) * e->mf_s1[1] - e->mf_s2[1]) * e->mf_d;
        g = e->mf_g * hp;
        sp = g + e->mf_s1[1];
        e->mf_s1[1] = g + sp;
        g = e->mf_g * sp;
        xr = g + e->mf_s2[1];
        e->mf_s2[1] = g + xr;
        if (e->mf_hp)
            xr = hp;
        e->gate += (e->gate_to - e->gate) * 0.003f;
        l[i] = 0.9f * tm_soft(xl) * e->gate;
        r[i] = 0.9f * tm_soft(xr) * e->gate;
        e->t++;
    }
}
