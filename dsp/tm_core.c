/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1 - the sound core, one translation unit. See tm_core.h. */
#include "tm_core.h"
#include "tm_defaults.h"

/* ------------------------------------------------------------------ helpers --- */
static inline float tm_clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* a float into a phase. Out of an integer's range the conversion is undefined in C, and the desktop, the browser and the
 * device each do something else with it. tm_pm: an offset, held at half a turn either way (an FM index past pi clips
 * there, as it did on the desktop). tm_inc: a step a sample, held under half the sample rate */
#define TM_PH_MAX 2147483520.0f          /* the largest float under 2^31 */
/* written so that a NaN falls to an end too: every comparison with one is false */
static inline uint32_t tm_pm(float x) { return (uint32_t)(int32_t)(x > -TM_PH_MAX ? (x < TM_PH_MAX ? x : TM_PH_MAX) : -TM_PH_MAX); }
static inline uint32_t tm_inc(float x) { return (uint32_t)(x > 0.0f ? (x < TM_PH_MAX ? x : TM_PH_MAX) : 0.0f); }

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

/* the screen moves only on what sounds: a hat, an unz or a clap whose voice is cast out, muted or turned right down is
 * struck all the same (the pattern does not know), and is not counted. hit_n counts every voice's strikes the same way */
#define TM_HEARD 0.02f
static inline void hit(tm_engine *e, int v) { if (e->vgain[v] > TM_HEARD) e->hit_n[v]++; }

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

/* the corridor's places over A (A B C D E G: it has no F), and where the sub's roots stand among them: the motif moves by
 * these too (A, G a place down, C two up, E two down) */
static const int8_t CORR[6] = { 0, 2, 3, 5, 7, 10 };
static const int8_t ROOT_PLACE[4] = { 0, -1, 2, -2 };
static int root_ix(const tm_engine *e);

/* the corridor's place D (any sign) as a MIDI note: place 0 is A3 */
static int place_note(int d)
{
    d += 60;                             /* ten octaves of places: d stays positive */
    if (d < 0)
        d = 0;
    return 57 - 120 + 12 * (d / 6) + CORR[d % 6];
}

/* a note of the corridor as its place (notes off it: the place under them) */
static int note_place(int n)
{
    int pc = ((n - 57) % 12 + 12) % 12, o = (n - 57 - pc) / 12, i = 5;
    while (i > 0 && CORR[i] > pc)
        i--;
    return 6 * o + i;
}

int tm_key_note(const tm_engine *e, int deg)
{
    return place_note(deg + ROOT_PLACE[root_ix(e)]);
}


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
#define TM_ITCH_FROM 0.88f               /* the itch begins this far into the arc (it was 0.72: a third of an untouched night itched) */
#define TM_ITCH_HOLD 0.0625f             /* and stays whole for this much of the arc, then gives up for a while (it was a quarter) */
/* the hats' level against the rest, and each kind's against the noise's (the same loudness in the band, measured) */
#define HATS_GAIN 0.45f
#define HL_METAL 1.48f
#define HL_DUSTY 0.59f
#define HL_CLICK 1.4f
#define Z_GAIN 0.37f                     /* the unz through its band, as loud as it was through its own two corners */

/* PATIENCE, LOW BLOW's world (Evan, 2026-12-14: "the groove IS the interesting thing ... make less happen, make what
 * happens matter more"): how much of it (the amounts scale by it), and whether the arranger keeps to the groove (over the
 * middle). At 0 every line it touches is the machine as built, to the sample: no draw is added or moved */
static inline float pat_of(const tm_engine *e) { return e->par[TM_P_PATIENCE]; }
#define TM_PATIENT(e) ((e)->pat_on)      /* latched on a bar's line: a crossing flips it on a one, not in the middle of a bar */

/* the groove's own draws (-1..1): a stream of their own, so the machine's are where they were */
static float gv_rnd(tm_engine *e)
{
    e->gv_rng = e->gv_rng * 1664525u + 1013904223u;
    return (float)(int32_t)e->gv_rng * (1.0f / 2147483648.0f);
}

/* a bar's line: each walk goes a quarter of the way to where it is going, and on its own period (5, 7, 11, 13 and 9 bars)
 * it is given somewhere new; on an 8-bar line one off-beat's accent changes. The pocket is latched for the next bar: a
 * swing that changed inside a beat would change the bar's length, and the echo would lose the one */
static void gv_bar(tm_engine *e, uint32_t bar)
{
    static const uint8_t PER[5] = { 5, 7, 11, 13, 9 };
    float a = pat_of(e);
    int i;
    if (a <= 0.0f) {
        e->gv_sw = 0.0f;
        return;
    }
    for (i = 0; i < 5; i++) {
        if (bar % PER[i] == 0u)
            e->gv_to[i] = gv_rnd(e);
        e->gv_w[i] += 0.25f * (e->gv_to[i] - e->gv_w[i]);
    }
    if ((bar & 7u) == 0u) {
        i = (int)(e->gv_rng >> 30);
        e->gv_acc[i] = 0.9f + 0.1f * gv_rnd(e);          /* 0.8 .. 1 */
    }
    e->gv_sw = 0.09f * a * e->gv_w[0];   /* the pocket: the off-beat pushed or pulled by up to 6 ms at 122 */
}
#define GV_SG 0.25f                     /* the sub's level against its swell: octaves of the walk */
static inline float gv_len(const tm_engine *e, int w, float oct)     /* a length's factor from walk w: up to oct octaves each way */
{
    return tm_exp2(oct * pat_of(e) * e->gv_w[w]);
}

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
    hit(e, TM_V_PAD);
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

/* ------------------------------------------------------------------- weather --- */
/* A layer of offsets under the knobs (docs/SWING.md, stage 2). Nothing here writes par[]: what a hand set stays what the
 * hand set. A knob with a row below has a slot, and whoever reads such a knob reads lv(): par and its three shares.
 *   the walks   W17, W29, W43: three bounded walks counted in bars, of periods that share no line. Correlated on purpose:
 *               three sources for twenty-one knobs, never an LFO a knob. SPIN scales their step and their reach
 *   the tension one value the arranger keeps (tens): it rises through a development and a peak's last break spends it
 *   the macros  DEPTH (wash), HEAT (grit and urgency), GRAVITY (tilt): a hand's, bipolar round the middle, steady
 * The edge rule: an offset is scaled by the knob's distance from its nearer end (a quarter of the way is full) and the
 * sum is held inside +-0.25 (+-0.06 on the kick's knobs), so a knob at 0 or at 1 stays exactly there: 0 is a gate in a
 * dozen places (a send at 0 is none), not a small value. Two exceptions, both a macro's: FXDUCK by DEPTH, SCRUNCH by HEAT.
 * Reach: hundredths of the knob, for the walks at SPIN in the middle. */
typedef struct { uint8_t src, p; int8_t r; } wx_row;
#define WX_SENDS(src, base, r) { src, (base) + TM_V_KICK, r }, { src, (base) + TM_V_SUB, r }, { src, (base) + TM_V_PAD, r }, \
    { src, (base) + TM_V_CHORD, r }, { src, (base) + TM_V_BLEEP, r }, { src, (base) + TM_V_HATS, r }, { src, (base) + TM_V_TICK, r }
static const wx_row WX[] = {
    /* never moved by any of them: TEMPO, TIME, SWING, every knob that is a choice or a step (the KINDs, the TUNEs, the
     * hats' TONE and GRIT), the chord's METAL (it detunes), the bleep's NOISE, the pad's ENV (it chops), the sub's TONE
     * and ENV, the modulators, the kick's and the sub's LEVEL (the tick's by GRAVITY alone, the last row), the kick's
     * pattern and its SOUND four, the master FILTER */
    { TM_WX_W17, TM_PV(TM_V_HATS, TM_VP_ENV), 12 }, { TM_WX_W17, TM_DP(TM_V_HATS, 3), -12 },
    { TM_WX_W17, TM_PV(TM_V_TICK, TM_VP_TONE), 12 }, { TM_WX_W17, TM_PV(TM_V_TICK, TM_VP_ENV), 8 },
    { TM_WX_W17, TM_DP(TM_V_BLEEP, 2), 15 }, { TM_WX_W17, TM_P_RETURN, 6 },
    /* and the faders breathe (levels are his word for variety, and nothing else here moves a band far enough to be another
     * place): the two voices of a PEAK trade the front by W17, the off-beat comes forward as it opens by W29, the bed swells
     * with its filter by W43. A level under the middle is a square law: a tenth down is -4 dB, a tenth up under +1 */
    { TM_WX_W17, TM_PV(TM_V_CHORD, TM_VP_LEVEL), 10 }, { TM_WX_W17, TM_PV(TM_V_BLEEP, TM_VP_LEVEL), -10 },
    { TM_WX_W29, TM_PV(TM_V_HATS, TM_VP_LEVEL), 12 }, { TM_WX_W43, TM_PV(TM_V_PAD, TM_VP_LEVEL), 12 },
    { TM_WX_W29, TM_PV(TM_V_CHORD, TM_VP_TONE), 10 }, { TM_WX_W29, TM_DP(TM_V_CHORD, 3), 8 },
    { TM_WX_W29, TM_PV(TM_V_BLEEP, TM_VP_TONE), 12 }, { TM_WX_W29, TM_DP(TM_V_BLEEP, 0), -10 },
    { TM_WX_W29, TM_P_PLUCK, 12 }, { TM_WX_W29, TM_P_DELAY, -6 }, { TM_WX_W29, TM_DP(TM_V_HATS, 2), 10 },
    { TM_WX_W43, TM_P_ECHO + TM_V_CHORD, 10 }, { TM_WX_W43, TM_P_ECHO + TM_V_BLEEP, 10 }, { TM_WX_W43, TM_P_ECHO + TM_V_TICK, 8 },
    { TM_WX_W43, TM_P_CAVE + TM_V_CHORD, -8 }, { TM_WX_W43, TM_P_CAVE + TM_V_BLEEP, -8 },
    { TM_WX_W43, TM_PV(TM_V_PAD, TM_VP_TONE), 10 }, { TM_WX_W43, TM_P_RUMBLE, 8 }, { TM_WX_W43, TM_PV(TM_V_KICK, TM_VP_TONE), 3 },
    /* the tension: shorter, brighter, sharper, more into the echo. Seen in the middle and the space, not the top */
    { TM_WX_TENS, TM_PV(TM_V_HATS, TM_VP_ENV), -10 }, { TM_WX_TENS, TM_PV(TM_V_CHORD, TM_VP_ENV), -10 },
    { TM_WX_TENS, TM_PV(TM_V_BLEEP, TM_VP_ENV), -8 }, { TM_WX_TENS, TM_PV(TM_V_KICK, TM_VP_ENV), -5 },
    { TM_WX_TENS, TM_PV(TM_V_CHORD, TM_VP_TONE), 10 }, { TM_WX_TENS, TM_PV(TM_V_BLEEP, TM_VP_TONE), 10 },
    { TM_WX_TENS, TM_DP(TM_V_CHORD, 3), 10 }, { TM_WX_TENS, TM_DP(TM_V_TICK, 1), 15 },
    { TM_WX_TENS, TM_P_ECHO + TM_V_CHORD, 8 }, { TM_WX_TENS, TM_P_ECHO + TM_V_BLEEP, 8 },
    /* DEPTH, the wash; under the middle the same the other way. The kick pushes it down as it grows (FXDUCK, the top
     * half only: it stands at 0 as built and 0 is no switch there, so the edge rule does not hold it) */
    WX_SENDS(TM_WX_DEPTH, TM_P_ECHO, 15), WX_SENDS(TM_WX_DEPTH, TM_P_CAVE, 10),
    { TM_WX_DEPTH, TM_P_DELAY, 15 }, { TM_WX_DEPTH, TM_P_REVERB, 15 }, { TM_WX_DEPTH, TM_P_RETURN, 8 },
    { TM_WX_DEPTH, TM_DP(TM_V_HATS, 2), 12 }, { TM_WX_DUCK, TM_P_FXDUCK, 30 },     /* OPEN: the washes longer, every hit a little looser */
    /* HEAT, grit and urgency; past three quarters it switches the scrunch on from 0 (the second exception) */
    { TM_WX_HEAT, TM_P_DRIVE, 12 }, { TM_WX_HEAT, TM_DP(TM_V_TICK, 1), 15 }, { TM_WX_HEAT, TM_PV(TM_V_PAD, TM_VP_TONE), 8 },
    { TM_WX_HEAT, TM_PV(TM_V_CHORD, TM_VP_TONE), 10 }, { TM_WX_HEAT, TM_PV(TM_V_BLEEP, TM_VP_TONE), 10 },
    { TM_WX_HEAT, TM_PV(TM_V_HATS, TM_VP_ENV), -10 }, { TM_WX_HEAT, TM_PV(TM_V_CHORD, TM_VP_ENV), -10 },
    { TM_WX_HEAT, TM_PV(TM_V_BLEEP, TM_VP_ENV), -8 }, { TM_WX_HEAT, TM_PV(TM_V_KICK, TM_VP_ENV), -4 },
    { TM_WX_SCR, TM_P_SCRUNCH, 25 },
    /* GRAVITY, the tilt: heavy over the middle (and the master low-pass shuts a little: ctrl_tick), light under it */
    { TM_WX_GRAVITY, TM_P_RUMBLE, 20 }, { TM_WX_GRAVITY, TM_DP(TM_V_SUB, 2), 10 },
    { TM_WX_GRAVITY, TM_PV(TM_V_HATS, TM_VP_LEVEL), -10 }, { TM_WX_GRAVITY, TM_PV(TM_V_TICK, TM_VP_LEVEL), -10 },
};
#define WX_NROW ((int)(sizeof WX / sizeof WX[0]))
typedef char wx_rows_fit[WX_NROW <= TM_WX_NROW ? 1 : -1];     /* TM_WX_NROW is too small for the table */
enum { WX_F_WALK = 1, WX_F_RAW = 2, WX_F_KICK = 4 };     /* a walk reaches it (tm_anchor folds it); no edge rule; the kick's: a smaller cap */
#define WX_SLEW 0.003f                   /* a share reaches its place in about a quarter of a second */

int tm_wx_row(int i, int *src, int *param, float *reach)
{
    if (i < 0 || i >= WX_NROW)
        return 0;
    *src = WX[i].src;
    *param = WX[i].p;
    *reach = 0.01f * (float)WX[i].r;
    return 1;
}

/* a knob as it is read: with its weather, if it has any */
static inline float lv(const tm_engine *e, int p)
{
    int s = e->wx_ix[p];
    return s ? e->wx_lv[s - 1] : e->par[p];
}

float tm_live(const tm_engine *e, int param) { return param >= 0 && param < TM_NPARAM ? lv(e, param) : 0.0f; }

void tm_wx_hold(tm_engine *e, int on) { e->wx_hold = on != 0; }

/* a macro's knob as a lean, -1..1: nothing inside 0.48..0.52 (a knob that left 50 by an odd step cannot come back to it) */
static inline float mac_of(float v) { return v < 0.48f ? (v - 0.48f) * (1.0f / 0.48f) : v > 0.52f ? (v - 0.52f) * (1.0f / 0.48f) : 0.0f; }

static void wx_srcs(const tm_engine *e, float *src)
{
    float sp = 2.0f * e->par[TM_P_SPIN], h = e->par[TM_P_HEAT];
    int k;
    for (k = 0; k < 3; k++)
        src[k] = e->wx_free ? 0.0f : e->wx[k] * sp;
    src[TM_WX_TENS] = e->wx_free ? 0.0f : e->tens;
    src[TM_WX_DEPTH] = mac_of(e->par[TM_P_DEPTH]);
    src[TM_WX_HEAT] = mac_of(h);
    src[TM_WX_GRAVITY] = mac_of(e->par[TM_P_GRAVITY]);
    src[TM_WX_DUCK] = src[TM_WX_DEPTH] > 0.0f ? src[TM_WX_DEPTH] : 0.0f;
    src[TM_WX_SCR] = h > 0.75f ? (h - 0.75f) * 4.0f : 0.0f;
}

/* where a slot's three shares should stand, from the sums of its rows: the walks' and the tension's wait on the elastic,
 * the whole is capped, and the knob's place scales it (the edge rule) */
static void wx_aim(const tm_engine *e, int s, float *w, float *t, float *m)
{
    float par = e->par[e->wx_p[s]], edge, cap, sum, k = 1.0f;
    *w *= e->wx_el[s];
    *t *= e->wx_el[s];
    if (e->wx_f[s] & WX_F_RAW)
        return;
    edge = 4.0f * (par < 0.5f ? par : 1.0f - par);
    if (edge > 1.0f)
        edge = 1.0f;
    cap = e->wx_f[s] & WX_F_KICK ? 0.06f : 0.25f;
    sum = *w + *t + *m;
    if (sum > cap)
        k = cap / sum;
    else if (sum < -cap)
        k = -cap / sum;
    k *= edge;
    *w *= k;
    *t *= k;
    *m *= k;
}

static void wx_live1(tm_engine *e, int s)
{
    float par = e->par[e->wx_p[s]], off = e->wx_sw[s] + e->wx_st[s] + e->wx_sm[s] + e->wx_en[s];
    if (off == 0.0f || (!(e->wx_f[s] & WX_F_RAW) && (par <= 0.0f || par >= 1.0f)))
        e->wx_lv[s] = par;               /* an end is a gate: exactly there, whatever is still slewing */
    else
        e->wx_lv[s] = tm_clamp(par + off, 0.0f, 1.0f);
}

static inline void wx_slew(float *x, float to)
{
    *x += (to - *x) * WX_SLEW;
    if (to == 0.0f && *x < 1e-7f && *x > -1e-7f)     /* home is exactly home, and no denormals on the way */
        *x = 0.0f;
}

/* a slot's rows summed by kind, in the table's order: the walks', the tension's, the macros' */
static void wx_sums(const tm_engine *e, const float *src, int s, float *w, float *t, float *m)
{
    int i;
    *w = *t = *m = 0.0f;
    for (i = e->wx_r0[s]; i; i = e->wx_rn[i - 1]) {
        const wx_row *r = &WX[i - 1];
        float v = src[r->src] * (0.01f * (float)r->r);
        if (r->src < TM_WX_TENS)
            *w += v;
        else if (r->src == TM_WX_TENS)
            *t += v;
        else
            *m += v;
    }
}

/* once a control tick: every slot's shares move toward their places, and its live value is made */
static void wx_tick(tm_engine *e)
{
    float src[TM_WX_NSRC];               /* in the audio interrupt: a slot's three sums at a time, no array a slot */
    int i, s;
    for (i = 0; i < 3; i++)              /* the walks move a step a bar: this rounds the corners */
        e->wx[i] += (e->wx_at[i] - e->wx[i]) * 0.0005f;
    wx_srcs(e, src);
    for (s = 0; s < e->wx_n; s++) {
        float w, t, m;
        wx_sums(e, src, s, &w, &t, &m);
        if (e->wx_el[s] < 1.0f) {
            e->wx_el[s] += e->wx_eld;
            if (e->wx_el[s] > 1.0f)
                e->wx_el[s] = 1.0f;
        }
        wx_aim(e, s, &w, &t, &m);
        wx_slew(&e->wx_sw[s], w);
        wx_slew(&e->wx_st[s], t);
        wx_slew(&e->wx_sm[s], m);
        wx_live1(e, s);
    }
}

/* an entrance's share on a knob: outside the cap, scaled by the knob's place (a send at 0 stays none), and a knob a hand
 * has just set waits for the elastic like any other weather. Not with the weather off */
static void wx_enter(tm_engine *e, int p, float v)
{
    int s = (int)e->wx_ix[p] - 1;
    float par, edge, was;
    if (s < 0)
        return;
    par = e->par[p];
    edge = 4.0f * (par < 0.5f ? par : 1.0f - par);
    if (edge > 1.0f)
        edge = 1.0f;
    v = e->wx_free ? 0.0f : v * edge * e->wx_el[s];
    was = e->wx_en[s];
    wx_slew(&e->wx_en[s], v);            /* slewed as the other shares are: an entrance cut short (a re-aim, a CALL, THE WALL)
                                            lets go of the echo and the air in a quarter of a second, not at once */
    if (e->wx_en[s] != was)
        wx_live1(e, s);                  /* the live value follows in the same tick */
}

/* a knob was written: its live value follows at once (a knob set to 0 is 0 in the same sample).
 * how 0: a crossing moves it, and its weather stays on it. 1: a hand, whose knob is exactly the hand's: the walks' and
 * the tension's shares are gone at once and fade back in over four seconds; the macros' share is steady and stands at
 * the new place's size. 2: a set that lands on the one: all three stand where the new place has them */
static void wx_put(tm_engine *e, int p, int how)
{
    int s = (int)e->wx_ix[p] - 1;
    if (s < 0)
        return;
    if (how) {
        float src[TM_WX_NSRC], w, t, m;
        wx_srcs(e, src);
        wx_sums(e, src, s, &w, &t, &m);
        if (how == 1) {
            e->wx_el[s] = 0.0f;
            e->wx_en[s] = 0.0f;
        }
        wx_aim(e, s, &w, &t, &m);
        e->wx_sw[s] = w;
        e->wx_st[s] = t;
        e->wx_sm[s] = m;
    }
    wx_live1(e, s);
}

/* a new bar: each walk moves its share of the way to where it is going, and at its period's end picks the next place,
 * one step from the last (0.8 at SPIN in the middle, twice that at 1), less a quarter of where it stands (it leans
 * home), held inside -1..1. The periods are fixed: 17 halved is 8 */
static void wx_bar(tm_engine *e)
{
    static const uint8_t PERIOD[3] = { 17, 29, 43 };
    int k;
    if (e->wx_hold || e->wx_free)
        return;
    for (k = 0; k < 3; k++) {
        if (e->wx_left[k] <= 0) {
            float r;
            e->wx_rng = e->wx_rng * 1664525u + 1013904223u;
            r = (float)(int32_t)e->wx_rng * (1.0f / 2147483648.0f);
            e->wx_to[k] = tm_clamp(0.75f * e->wx_to[k] + r * 1.6f * e->par[TM_P_SPIN], -1.0f, 1.0f);
            e->wx_left[k] = PERIOD[k];
        }
        e->wx_at[k] += (e->wx_to[k] - e->wx_at[k]) / (float)e->wx_left[k];
        e->wx_left[k]--;
    }
}

static void wx_seed(tm_engine *e, uint32_t seed)
{
    e->wx_rng = seed * 2246822519u + 3266489917u;
}

/* the slots, from the table; every share at 0 and every live value its knob */
static void wx_reset(tm_engine *e)
{
    int i, s;
    for (i = 0; i < WX_NROW; i++) {
        int p = WX[i].p;
        if (!e->wx_ix[p]) {
            if (e->wx_n >= TM_WX_NSLOT)
                continue;
            e->wx_p[e->wx_n] = (uint8_t)p;
            e->wx_ix[p] = ++e->wx_n;
        }
        s = e->wx_ix[p] - 1;
        {                                /* the row goes at the end of its slot's list: a slot's sum keeps the table's order */
            uint8_t *at = &e->wx_r0[s];
            while (*at)
                at = &e->wx_rn[*at - 1];
            *at = (uint8_t)(i + 1);
        }
        if (WX[i].src < TM_WX_TENS)
            e->wx_f[s] |= WX_F_WALK;
        if (WX[i].src == TM_WX_DUCK || WX[i].src == TM_WX_SCR)
            e->wx_f[s] |= WX_F_RAW;
        if ((p >= TM_PV(TM_V_KICK, 0) && p < TM_PV(TM_V_SUB, 0)) || (p >= TM_DP(TM_V_KICK, 0) && p < TM_DP(TM_V_SUB, 0)))
            e->wx_f[s] |= WX_F_KICK;
    }
    for (s = 0; s < e->wx_n; s++) {
        e->wx_el[s] = 1.0f;
        e->wx_lv[s] = e->par[e->wx_p[s]];
    }
    e->wx_eld = 1.0f / (4.0f * e->ctrl_rate);
}

/* a voice's own knob (EDIT's second page), 0..1, as it is now */
static inline float dp(const tm_engine *e, int v, int which) { return lv(e, TM_DP(v, which)); }

/* a fall's time scaled: a per-sample multiplier that reaches 1/e in t seconds, made m times longer */
static inline float fall_by(const tm_engine *e, float d, float m)
{
    float t = 1.0f / ((1.0f - d) * e->sr);
    return 1.0f - 1.0f / (t * m * e->sr);
}

/* a voice's character: one of four, the chord's (MATTER) one of eight. The chord's place is the app's to the hundredth
 * (x * 8 / 100 there): its edges are exact here too */
int tm_kinds(int v) { return v == TM_V_CHORD ? TM_MK_N : 4; }
static inline int vkind(const tm_engine *e, int v)
{
    if (v == TM_V_CHORD) {
        int z = (int)(e->par[TM_PV(v, TM_VP_KIND)] * (float)TM_MK_N);
        return z < 0 ? 0 : z >= TM_MK_N ? TM_MK_N - 1 : z;
    }
    return (int)(e->par[TM_PV(v, TM_VP_KIND)] * 3.999f);
}
int tm_kind(const tm_engine *e, int v) { return v >= 0 && v < TM_NV ? vkind(e, v) : 0; }

static void kick_trigger(tm_engine *e, float vel, int step_in_bar)
{
    float en = e->state[TM_ENERGY], te = e->state[TM_TENSION], f0 = 47.0f + 230.0f + 90.0f * te;
    const float *q = e->vp[TM_V_KICK];
    /* its knobs: tune (half an octave each way), env (its length), tone (how far it sweeps, how hard it is driven) */
    float tune = tm_exp2(q[TM_VP_TUNE] - 0.5f), sweep = tm_exp2(2.4f * (q[TM_VP_TONE] - 0.5f));
    e->k_ph = 0;
    e->k_amp = vel;
    hit(e, TM_V_KICK);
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
    if (pat_of(e) > 0.0f) {              /* PATIENCE: the kick's length walks; longer is louder, so the level gives a quarter back */
        e->k_ad = fall_by(e, e->k_ad, gv_len(e, 1, 0.3f));
        e->k_lvl *= gv_len(e, 1, -0.075f);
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
    hit(e, TM_V_BLEEP);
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
        b->inc = tm_inc((float)b->inc * tune);
    if (b->cut + b->cut_env > 0.85f)     /* the filter stays inside what it can do */
        b->cut_env = 0.85f - b->cut;
    b->amp = vp_lvl(q[TM_VP_LEVEL], 3.0f);
    switch (honk ? 0 : vkind(e, TM_V_BLEEP)) {       /* the itch's note stays the squelch */
    case 1:                              /* insect: high, rising, chopped into a trill */
        b->inc = b->inc < 0x20000000u ? b->inc << 2 : 0x7FFFFF80u;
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
        b->inc = b->inc < 0x20000000u ? b->inc << 2 : 0x7FFFFF80u;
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
    p->inc = tm_inc(hz * e->hz2inc);
    p->inc_m = tm_inc(hz * ratio * e->hz2inc);
    p->idx = idx;
    p->idx_d = tm_fall(e, idx_s);
    p->amp = amp;
    p->amp_d = tm_fall(e, dec_s);
    p->bal = 0.6f * tm_rndf(e) - 0.3f;
}

/* a key's note taken by octaves to within half an octave of where a voice already sounds */
static float pc_near(float f, float own)
{
    int n = 0;
    if (!(f > 0.0f) || !(own > 0.0f))
        return own;
    while (f < own * 0.70710678f && n++ < 24)
        f *= 2.0f;
    while (f >= own * 1.41421356f && n++ < 48)
        f *= 0.5f;
    return f;
}

static void tick_strike(tm_engine *e, float key_hz)      /* key_hz: a key's note (tm_play), 0 its own */
{
    /* with its knobs in the middle and the first kind, as the preset: 2 to 2.5 kHz, ratio 5, 200 Hz deep, 20 ms */
    static const float HZ[4] = {1.0f, 0.42f, 0.11f, 1.9f}, RAT[4] = {5.0f, 1.41f, 0.5f, 7.3f}, IX[4] = {0.0f, 1.2f, 2.5f, 4.0f},
                       DEC[4] = {1.0f, 1.6f, 4.0f, 0.5f}, AMP[4] = {1.0f, 1.2f, 1.6f, 0.8f};
    const float *q = e->vp[TM_V_TICK];
    int k = vkind(e, TM_V_TICK);
    float r = tm_rndf(e), ch = dp(e, TM_V_TICK, 3) - 0.5f, ixk = dp(e, TM_V_TICK, 1) - 0.5f;
    float hz = (2000.0f + 500.0f * r) * HZ[k] * tm_exp2(2.0f * (q[TM_VP_TUNE] - 0.5f));
    float t = q[TM_VP_TONE] - 0.5f;          /* right of the middle it grows teeth; left, a hollow knock an octave under */
    if (key_hz > 0.0f)
        hz = pc_near(key_hz, hz);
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
    if (pat_of(e) > 0.0f)                /* PATIENCE: the few things up there land far apart */
        e->tk.bal = tm_clamp(e->tk.bal * (1.0f + 2.5f * pat_of(e)), -0.95f, 0.95f);
    if (e->tk.amp > 0.0f)
        hit(e, TM_V_TICK);
#ifdef TM_HOST_TAPS
    if (e->tk.amp > 0.0f && e->vgain[TM_V_TICK] > TM_HEARD)
        e->ticks++;
#endif
}

static void tick_play(tm_engine *e) { tick_strike(e, 0.0f); }

static void bell_play(tm_engine *e, int note)
{
    ping_start(e, &e->bell, tm_note_hz(note), 3.5f, 1.3f, 0.25f, 0.9f, 0.20f);
}

/* the hats, struck. open: 0 closed, 1 open (the 14th's lid, a key, an agent), 2 an off-beat 8th, as open as OPEN has it.
 * Two envelopes on one band: the closed one (every hit's, ENV: 2.6 ms to 0.24 s, a fortieth of a second in the middle;
 * the click 0.6 ms to 20 ms) and the open one, which the closed hits do not choke. OPEN is the foot: under the middle it
 * presses every hit tighter (a third as long at 0); over it every hit loosens (8 times at the top, to 0.3 s), and it
 * lifts the lid on the off-beats from shut to a wash 64 times as long that rings on under the 16ths, 1.5 s at the most,
 * struck softer the longer it rings. The kinds are level-matched sources into the same band, so every knob colours every
 * kind. One draw, as before: the hit's level and its lean */
static void hat_play(tm_engine *e, int open)
{
    static const float HL[4] = { 1.0f, HL_METAL, HL_DUSTY, HL_CLICK };
    const float *q = e->vp[TM_V_HATS];
    float r = tm_rndf(e), lid = dp(e, TM_V_HATS, 2), t, a, te,
          g = pat_of(e) > 0.0f ? gv_len(e, 3, 0.5f) : 1.0f;    /* PATIENCE: the hats open and shut with the off-beat (the open
                                                                   wash with them). Their lengths only: the level rules below
                                                                   read the length the knobs give */
    e->h_key = 0;                        /* a key's pitch lasts its own strike */
    e->h_kind = vkind(e, TM_V_HATS);
    t = e->h_kind == 3 ? 0.0035f * tm_exp2(5.0f * (q[TM_VP_ENV] - 0.5f)) : 0.026f * tm_exp2(6.5f * (q[TM_VP_ENV] - 0.5f));
    if (lid > 0.5f) {                    /* over the middle the foot comes up: every hit looser, 8 times at the top, to 0.3 s */
        float u = t * tm_exp2(6.0f * (lid - 0.5f));
        t = u > 0.3f ? (t > 0.3f ? t : 0.3f) : u;
    } else
        t *= tm_exp2(3.0f * (lid - 0.5f));    /* under it the foot presses down: every hit tighter, a third as long at 0 */
    a = (open == 1 ? 0.15f : 0.062f + 0.04f * r) * HATS_GAIN * HL[e->h_kind] * vp_lvl(q[TM_VP_LEVEL], 4.0f)
        * (e->h_kind == 1 ? e->h_mg : e->h_kind == 3 ? (1.0f + 0.03f / e->h_k) * (1.0f + 0.4f * e->h_gfb) : 1.0f);
        /* the kinds as loud as the noise wherever the band is: the metal's edges come as often as TUNE has its squares, the
           click is over before AIR's ring or GRIT's comb has risen */
    te = e->h_kind == 3 ? 7.4f * t : t;  /* the click's length as the noise's would be at its place (7.4 times as long) */
    if (te > 0.06f) {                    /* the loud end: a hit longer than 60 ms is struck softer, as the square root of its
                                            length, so ENV and OPEN lengthen it without piling on the level LEVEL already has */
        float x = 0.06f / te, y = 0.5f * (1.0f + x);
        int i;
        for (i = 0; i < 4; i++)
            y = 0.5f * (y + x / y);
        a *= y;
    }
    if (open) {
        float o = t * tm_exp2((e->h_kind == 3 ? 7.0f : 6.0f) * lid);      /* OPEN: shut .. 64 times the closed hit (the click 128) */
        if (open == 1 && o < 0.15f)
            o = 0.15f;                   /* the 14th's lid, a key, an agent: open whatever OPEN says */
        if (o > 1.5f)
            o = 1.5f;                    /* a wash, never a drone: at most what a closed hat had at ENV 1 before */
        e->h_oamp = o > 1.0f ? a * (0.5f + 0.5f / o) : a;     /* and past a second, the longer it rings the softer it is struck (-1.6 dB at 1.5 s) */
        if (o > 0.3f && o * 0.2f > (te > 0.06f ? te : 0.06f)) {    /* and the loud end's rule on the wash, by a fifth of its
                                                                        length: the click's, longest from the shortest hit, too */
            float x = (te > 0.06f ? te : 0.06f) / (o * 0.2f), y = 0.5f * (1.0f + x);
            int i;
            for (i = 0; i < 4; i++)
                y = 0.5f * (y + x / y);
            e->h_oamp *= y;
        }
        o *= g;
        e->h_oad = tm_fall(e, o > 1.5f ? 1.5f : o);
        e->h_amp = 0.0f;
    } else {
        e->h_amp = a;
        e->h_ad = tm_fall(e, t * g);
    }
    e->h_lean = r < 0.5f ? -1.0f : 1.0f;
    if (e->h_kind == 1) {
        e->h_mph[0] = e->h_mph[1] = e->h_mph[2] = e->h_mph[3] = e->h_mph[4] = e->h_mph[5] = 0;
        e->h_msq = -6.0f;
    }
    if (a > 0.0f && e->vgain[TM_V_HATS] > TM_HEARD) {
        e->hat_n++;
        e->hit_n[TM_V_HATS]++;
    }
#ifdef TM_HOST_TAPS
    e->hats++;
    if (e->h_on && e->h_on_n < e->h_on_cap) {
        if (e->h_onk)
            e->h_onk[e->h_on_n] = (uint8_t)open;
        e->h_on[e->h_on_n++] = e->t;
    }
#endif
}

/* this bar's unz, by the knob as it stands now: under 0.6 each off-beat has its own threshold, over it all four. With the
 * arranger the tension fills the figure (it reaches the patterns): outside a PEAK the knob counts for a third of itself and
 * the rest comes with the tension, so a development begins on two of its off-beats, has three after some ten bars and all
 * four after some twenty, and a release thins to two again. The section's own thresholds say which (hats_make). THE WALL,
 * and hats a hand holds, have the knob whole */
static uint32_t unz_bits(const tm_engine *e)
{
    uint32_t m = 0;
    float u = e->par[TM_P_UNZ];
    int i;
    if (e->quiet || e->swap || e->mute[TM_V_HATS] != 0)
        return 0;
    u *= e->z_fill;                      /* by the tension outside a PEAK; held while the fader moves (see top_s) */
    for (i = 0; i < 4; i++)
        if (u > e->z_th[i])
            m |= 1u << (4 * i + 2);
    return m;                            /* the itch takes hats, never the unz: the off-beats keep their voice */
}

/* unz: the off-beat's own voice, loud and open, the second and the fourth a little harder; the kick shuts it */
static void unz_play(tm_engine *e, int s)
{
    const float *q = e->vp[TM_V_HATS];
    e->z_kind = vkind(e, TM_V_HATS);
    e->z_amp = (0.28f + 0.30f * e->par[TM_P_UNZ]) * ((s & 4) ? 1.0f : 0.86f) * vp_lvl(q[TM_VP_LEVEL], 1.5f)
               * (e->call >= 0 ? 0.4f : 1.0f);          /* under a memory it steps back; LEVEL lifts it half again, no more */
    e->z_ad = tm_fall(e, (e->z_kind == 3 ? 0.07f : 0.20f) * tm_exp2(3.0f * (q[TM_VP_ENV] - 0.5f) + 4.0f * (dp(e, TM_V_HATS, 2) - 0.5f)));
    e->z_ph = e->z_phm = 0;
    if (pat_of(e) > 0.0f) {              /* PATIENCE: the off-beat opens and shuts over bars, each has its accent, and each lands
                                            somewhere of its own (it was the same wave on both sides, 2.8 to 2.2: as narrow as the kick) */
        e->z_ad = fall_by(e, e->z_ad, gv_len(e, 3, 0.7f));
        e->z_amp *= 1.0f + pat_of(e) * (e->gv_acc[(s >> 2) & 3] - 1.0f);
        e->z_lean = 0.6f * pat_of(e) * gv_rnd(e);
    } else
        e->z_lean = 0.0f;                /* PATIENCE let go: the unz back in the middle (it kept its last lean, up to +-0.48) */
    if (e->z_amp > 0.0f && e->top_g > TM_HEARD) {      /* its own fader (top_g), not the hats' cast */
        e->hat_n++;
        e->hit_n[TM_V_HATS]++;
    }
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
    if (e->top_g > TM_HEARD)
        e->clap_n++;
}

/* the stab loop: phrygian around the sub's root, the flat second for dread. It keeps three loops, and a wall brings
 * another of them back: a mask of sixteen, and a ring of five or seven cells read by the 16th's count, so the notes walk
 * against the bar. A cell: bits 0..1 its note (0 and 1 the root, 2 the flat second over A, which stays where it is),
 * bits 3..4 up (1 an octave, 2 a fifth), bit 5 it rests every other time round the ring, bit 6 it is the softer one */
#define TM_ST_UP   0x18u
#define TM_ST_HALF 0x20u
#define TM_ST_SOFT 0x40u

/* the root the sub stands on, as a place in SUB_OFS (A, G, C, E). The stab, the motif and a key (tm_play) ask: a CALL's
 * phrase and the arp keep their own notes */
static int root_ix(const tm_engine *e)
{
    int i;
    for (i = 0; i < 4; i++)
        if (e->s_note == 33 + SUB_OFS[i])
            return i;
    return 0;
}

static int stab_note(const tm_engine *e, int c)
{
    int flat = (c & 3) == 2, up = c >> 3 & 3;
    return (flat ? 46 : 45 + SUB_OFS[root_ix(e)]) + (up == 1 || (up == 2 && flat) ? 12 : up == 2 ? 7 : 0);
}

static void stab_make(tm_engine *e, int k)   /* a loop anew: K hits spread over sixteen, turned by a few steps; roots and flat seconds */
{
    int i, n = 5 + (int)(tm_rnd(e) % 4u), rot = (int)(tm_rnd(e) & 15u);
    uint16_t m = 0;
    for (i = 0; i < 16; i++)
        if ((i * n) % 16 < n)
            m |= (uint16_t)(1u << ((i + rot) & 15));
    e->st_loop[k].mask = m;
    e->st_loop[k].len = tm_rnd(e) & 1u ? 5 : 7;
    for (i = 0; i < 7; i++)
        e->st_loop[k].home[i] = e->st_loop[k].cell[i] = (uint8_t)(tm_rnd(e) % 3u);
}

/* this bar of the loop that plays, for the step and the screen: the ring is read by the 16th's count */
static void stab_bar(tm_engine *e, uint32_t bar)
{
    int i, k = e->st_cur;
    uint32_t len = e->st_loop[k].len ? e->st_loop[k].len : 5u;
    e->st_mask = e->st_loop[k].mask;
    e->st_soft = e->st_half = 0;
    for (i = 0; i < 16; i++) {
        uint32_t at = bar * 16u + (uint32_t)i;
        int c = e->st_loop[k].cell[at % len];
        e->st_note[i] = (uint8_t)stab_note(e, c);
        if (c & TM_ST_SOFT)
            e->st_soft |= (uint16_t)(1u << i);
        if ((c & TM_ST_HALF) && (at / len & 1u))
            e->st_half |= (uint16_t)(1u << i);
    }
}

/* an 8-bar line (or a hand): one cell of the ring changes, an octave or a fifth up, resting every other round, softer;
 * a cell that has strayed goes home three times in four, so the loop is never far from itself */
static int stab_vary(tm_engine *e)
{
    int k = e->st_cur, i = (int)(tm_rnd(e) % (uint32_t)(e->st_loop[k].len ? e->st_loop[k].len : 5));
    uint8_t *c = &e->st_loop[k].cell[i], h = e->st_loop[k].home[i];
    uint32_t r = tm_rnd(e);
    if (*c != h && (r & 3u))
        *c = h;
    else
        switch (r >> 2 & 3u) {
        case 0: *c = (uint8_t)((*c & ~TM_ST_UP) | (1u << 3)); break;
        case 1: *c = (uint8_t)((*c & ~TM_ST_UP) | (2u << 3)); break;
        case 2: *c ^= TM_ST_HALF; break;
        default: *c ^= TM_ST_SOFT; break;
        }
    return i;
}

/* a wall: another of the kept loops comes back (mostly the one unheard for longest), and one time in four it is made anew */
static void stab_wall(tm_engine *e)
{
    int k = e->st_cur, a = (k + 1) % 3, b = (k + 2) % 3, i;
    uint32_t r = tm_rnd(e);
    if (e->st_used[b] > e->st_used[a]) { i = a; a = b; b = i; }
    if (r % 3u == 0u)
        a = b;
    if ((r >> 8 & 3u) == 0u)
        stab_make(e, a);
    for (i = 0; i < 3; i++)
        if (e->st_used[i] < 255)
            e->st_used[i]++;
    e->st_used[a] = 0;
    e->st_cur = (uint8_t)a;
}

/* ------------------------------------------------------------------ MATTER --- */
/* The chord voice is MATTER: eight kinds of synthesis for the middle (TM_MK_*), not presets of one synth. The machine's
 * chord (four notes), a key (tm_play) and the stab loop (one note, at STAB's level) strike the kind that is sounding.
 * Its knobs are read live, at every control tick (matter_ctrl): TUNE at the strike, ENV, TONE, LEVEL and its own four
 * (SOUND) while it rings. A turn of KIND empties what the kind before kept (mt_sync). Nothing here draws from the
 * engine's rng (the arrangement stays the machine's): the kinds have their own noise */
#define MT_RAD 683565275.6f              /* radians to 2^32 turns */
static const float MT_GAIN[TM_MK_N] = { 1.04f, 0.55f, 0.50f, 0.70f, 0.85f, 4.0f, 0.44f, 0.0f };   /* each kind's level in the middle */
static const float MT_BAR[4] = { 1.0f, 2.756f, 5.404f, 8.933f };    /* a free bar's modes */
static const float MT_SPREAD[4] = { 0.0f, 0.25f, -0.4f, 0.6f };      /* RESONATOR's TUNING: octaves each mode leaves its note by at an end */
static const float MT_RATIO[10] = { 0.5f, 1.0f, 1.414f, 1.732f, 2.0f, 2.756f, 3.141f, 4.5f, 5.33f, 7.07f };
static const float MT_VOW[5][3] = {      /* u o a e i: the first three formants (Hz), dark to bright */
    { 300.0f, 870.0f, 2240.0f }, { 570.0f, 840.0f, 2410.0f }, { 730.0f, 1090.0f, 2440.0f },
    { 530.0f, 1840.0f, 2480.0f }, { 270.0f, 2290.0f, 3010.0f } };

static inline float mt_noise(tm_matter *m)
{
    m->z = m->z * 1664525u + 1013904223u;
    return (float)(int32_t)m->z * (1.0f / 2147483648.0f);
}
static inline float mt_rndf(tm_matter *m) { return 0.5f + 0.5f * mt_noise(m); }
static inline void mt_fl(float *x) { if (*x < 1e-18f && *x > -1e-18f) *x = 0.0f; }

/* a corner in Hz as a one-pole's step, and as a state-variable filter's (held well under where either goes unstable) */
static inline float mt_k(const tm_engine *e, float hz) { float k = 6.2831853f * hz / e->sr; return k > 0.9f ? 0.9f : k; }
static inline float mt_f(const tm_engine *e, float hz) { float f = 6.2831853f * hz / e->sr; return f > 0.7f ? 0.7f : f; }

/* a layer's envelope: up from where it is to its peak (no click), then falling */
static void mt_rise(tm_matter *m, int i, float peak, float samples)
{
    m->pk[i] = peak;
    if (samples < 1.0f || m->lv[i] >= peak) {
        m->lv[i] = peak;
        m->st[i] = 1;
    } else {
        m->up[i] = (peak - m->lv[i]) / samples;
        m->st[i] = 0;
    }
}
static inline int mt_on(const tm_matter *m, int i) { return m->lv[i] > 1e-5f || m->st[i] == 0; }
static inline void mt_env(tm_matter *m, int i)
{
    if (m->st[i] == 0) {
        m->lv[i] += m->up[i];
        if (m->lv[i] >= m->pk[i]) {
            m->lv[i] = m->pk[i];
            m->st[i] = 1;
        }
    } else
        m->lv[i] *= m->ad[i];
}

/* ENV as seconds: from lo at 0 through mid at the middle to hi at 1, exponential on either side */
static float mt_secs(float v, float lo, float mid, float hi)
{
    return mid * tm_exp2((2.0f * v - 1.0f) * (v < 0.5f ? lo : hi));
}

/* what a kind kept, emptied: the state every kind shares, and the lines of the kind that is named (only STRING writes
 * cb, only GHOST gd and ga, so the others stand at 0 already). Any other kind (-1) empties both: the guard's way */
static void matter_empty(tm_engine *e, int kind)
{
    tm_matter *m = &e->mt;
    uint32_t j;
    int k;
    for (k = 0; k < 4; k++)
        m->y[k] = m->lo[k] = m->band[k] = 0.0f;
    for (k = 0; k < 6; k++)
        m->x[k] = 0.0f;
    m->lv[0] = m->lv[1] = m->ev[0] = m->ev[1] = 0.0f;
    m->st[0] = m->st[1] = 1;
    m->tlp = m->exa = m->gin = m->gout = 0.0f;
    m->exc = 0;
    m->gate = m->gate_to = 1.0f;
    m->gate_n = 0;
    if (kind == TM_MK_STRING || kind < 0)
        for (k = 0; k < 2; k++)
            for (j = 0; e->cb[k].buf && j < e->cb[k].len; j++)
                e->cb[k].buf[j] = 0.0f;
    if (kind == TM_MK_GHOST || kind < 0) {   /* past its length the line is written again before it is read (echo_fit) */
        for (j = 0; e->gd.buf && j < e->gd.len; j++)
            e->gd.buf[j] = 0.0f;
        for (k = 0; k < 2; k++)
            for (j = 0; e->ga[k].buf && j < e->ga[k].len; j++)
                e->ga[k].buf[j] = 0.0f;
    }
    e->st_amp = e->st_lo = e->st_band = e->st_y[0] = e->st_y[1] = 0.0f;
}

/* the kind as KIND has it now: a change empties the one before */
static int mt_sync(tm_engine *e)
{
    int k = vkind(e, TM_V_CHORD);
    if (k != e->mt.kind) {
        matter_empty(e, e->mt.kind);     /* the kind it leaves */
        e->mt.kind = k;
    }
    return k;
}

/* the knobs as the kind reads them, at every control tick (tick 1: time moves on, the walks, the mouth, the tape). A
 * strike reads them again at once (tick 0) and moves nothing: how fast they drift is time's, not how often it is struck */
static void matter_ctrl(tm_engine *e, int tick)
{
    tm_matter *m = &e->mt;
    const float *q = e->vp[TM_V_CHORD];
    float env = q[TM_VP_ENV], tone = q[TM_VP_TONE], cr = e->ctrl_rate;
    int k = mt_sync(e), i;
    m->a = dp(e, TM_V_CHORD, 0);
    m->b = dp(e, TM_V_CHORD, 1);
    m->c = dp(e, TM_V_CHORD, 2);
    m->d = dp(e, TM_V_CHORD, 3);
    m->lvl = vp_lvl(q[TM_VP_LEVEL], 4.0f);
    for (i = 0; tick && i < 3; i++) {    /* three slow walks: a new aim every few seconds, slewed there over seconds */
        if (mt_rndf(m) < 1.0f / (cr * (3.0f + 4.0f * (float)i)))
            m->w_to[i] = 2.0f * mt_rndf(m) - 1.0f;
        m->w[i] += (m->w_to[i] - m->w[i]) * (1.0f / (cr * 2.5f));
    }
    switch (k) {
    case TM_MK_GHOST:                    /* ENV: the impulse, 2 ms .. 25 ms .. 20 s; TONE its colour */
        m->len = mt_secs(env, 3.64f, 0.025f, 9.64f);
        m->ad[0] = tm_fall(e, m->len);
        m->tk = mt_k(e, 120.0f * tm_exp2(5.5f * tone));
        m->fb = 0.25f + 0.70f * m->b;
        m->dg = 0.72f * m->c;
        m->dk = mt_k(e, 0.5f * 6000.0f * tm_exp2(-4.6f * m->d));     /* the loop runs at half the rate */
        break;
    case TM_MK_INTERF: {                 /* the beat: 0.3 .. 15 Hz apart, drifting by up to an octave and a half of itself */
        float dl = 0.3f * tm_exp2(5.7f * m->a) * tm_exp2(1.5f * m->c * m->w[0]), f0 = m->hz[0];
        m->len = mt_secs(env, 5.0f, 1.0f, 5.0f);
        m->ad[0] = tm_fall(e, m->len);
        m->tk = mt_k(e, 120.0f * tm_exp2(6.0f * tone));
        m->inc[0] = tm_inc(f0 * e->hz2inc);
        m->inc[1] = tm_inc((f0 + dl) * e->hz2inc);
        m->inc[2] = tm_inc((f0 - 0.618f * dl) * e->hz2inc);
        m->inc[3] = tm_inc(2.0f * f0 * e->hz2inc);
        m->inc[4] = tm_inc((2.0f * f0 + 2.3f * dl) * e->hz2inc);
        m->x[0] = dl;
        break;
    }
    case TM_MK_RESON: {                  /* ENV: how long the bank rings, 19 ms .. 0.6 s .. 19 s */
        float t = mt_secs(env, 5.0f, 0.6f, 5.0f);
        m->len = t;
        m->tk = mt_k(e, 300.0f * tm_exp2(5.5f * tone));
        for (i = 0; i < 4; i++) {
            float hz = m->hz[i] + m->a * (m->hz[0] * MT_BAR[i] - m->hz[i]), tk, f;
            hz *= tm_exp2(2.0f * (m->d - 0.5f) * MT_SPREAD[i]);      /* TUNING: in tune in the middle, apart at either end */
            if (hz > 0.11f * e->sr)
                hz = 0.11f * e->sr;
            if (hz < 30.0f)
                hz = 30.0f;
            f = mt_f(e, hz);
            tk = t / (1.0f + 6.0f * m->c * (float)i);      /* DAMPING: the higher modes die sooner */
            m->f[i] = f;
            m->q[i] = tm_clamp(2.0f / (f * tk * e->sr), 0.0004f, 1.2f);
            m->g[i] = (i == 0 ? 1.0f : i == 1 ? 0.7f : i == 2 ? 0.5f : 0.35f) / f;
        }
        break;
    }
    case TM_MK_FM: {                     /* RATIO walks a table of near-harmonic and inharmonic ratios, and drifts a little */
        float p = m->a * 8.999f, r;
        int j = (int)p;
        r = MT_RATIO[j] + (p - (float)j) * (MT_RATIO[j + 1] - MT_RATIO[j]);
        r *= 1.0f + 0.035f * m->w[1];
        m->len = mt_secs(env, 5.0f, 0.15f, 5.0f);
        m->ad[0] = tm_fall(e, m->len);
        m->tk = mt_k(e, 400.0f * tm_exp2(5.0f * tone));
        m->x[0] = r;
        m->inc[5] = (uint32_t)(9.0f * m->b * m->b * (256.0f / 6.2831853f));  /* the index, up to 9 rad, in 256ths of a turn: wrapped, never clipped */
        m->x[2] = 1.5f * m->c * MT_RAD;                    /* the modulator's feedback */
        m->x[3] = 5.0f * m->d;                             /* how far over its note it starts */
        m->ed[0] = m->ed[1] = tm_fall(e, 0.008f * tm_exp2(4.0f * m->d));
        break;
    }
    case TM_MK_STRING: {                 /* ENV: how long the string rings (T60), 0.125 .. 2 .. 32 s */
        float t = mt_secs(env, 4.0f, 2.0f, 4.0f), kk = 0.95f - 0.80f * m->b, ld = (1.0f - kk) / kk, root;
        m->len = t;
        m->sk = kk;
        m->exk = mt_k(e, 400.0f * tm_exp2(5.0f * m->a));
        m->tk = mt_k(e, 300.0f * tm_exp2(5.5f * tone));
        root = tm_note_hz(e->s_note + 24) * vp_step(q[TM_VP_TUNE], 0);
        m->sd[1] = tm_clamp(e->sr / root - 0.5f, 4.0f, (float)e->cb[1].len - 4.0f);
        if (m->x[5] > 1.0f)
            m->sd[0] = tm_clamp(e->sr / m->x[5] - ld, 4.0f, (float)e->cb[0].len - 4.0f);
        m->sg[0] = tm_clamp(tm_exp2(-9.966f * m->sd[0] / (t * e->sr)), 0.0f, 0.99995f);
        m->sg[1] = 0.9993f;
        break;
    }
    case TM_MK_FORMANT: {                /* the vowel: VOWEL, TONE, MORPH over the note and ARTICULATION's mouth on the 8ths */
        float pos;
        int j;
        m->len = mt_secs(env, 5.0f, 0.8f, 5.0f);
        m->ad[0] = tm_fall(e, m->len);
        m->ed[0] = tm_fall(e, 0.5f * m->len);
        m->talk_inc = tm_inc(4294967296.0f / (2.0f * e->step_len) * (float)TM_CTRL);
        if (tick)
            m->talk += m->talk_inc;
        pos = 4.0f * m->a + 2.0f * (tone - 0.5f) + 2.0f * m->c * (1.0f - m->ev[0]) + 1.2f * m->d * m->d * tm_sin(m->talk);
        pos = tm_clamp(pos, 0.0f, 3.999f);
        j = (int)pos;
        pos -= (float)j;
        for (i = 0; i < 3; i++) {
            float hz = MT_VOW[j][i] + pos * (MT_VOW[j + 1][i] - MT_VOW[j][i]);
            if (i < 2)                   /* the mouth closes on a consonant and opens after it */
                hz *= 1.0f - 0.55f * m->d * m->x[5];
            m->f[i] = mt_f(e, hz);
            m->q[i] = tm_clamp((i == 0 ? 80.0f : i == 1 ? 100.0f : 140.0f) / hz, 0.03f, 1.0f);
            m->g[i] = (i == 0 ? 1.0f : i == 1 ? 0.7f : 0.25f + 0.4f * tone) * m->q[i];
        }
        if (tick)
            m->x[5] *= 0.97f;
        m->x[1] = (0.3f + 1.3f * m->b) * MT_RAD;           /* THROAT: from a breath to a buzz to a growl */
        m->x[2] = 0.5f * (1.0f - m->b) * (1.0f - m->b);    /* the breath */
        m->x[3] = m->b > 0.6f ? 2.0f * (m->b - 0.6f) : 0.0f;    /* the growl: every other period weaker */
        break;
    }
    case TM_MK_EROSION: {                /* EMERGENCE 0.2 .. 25 s in; ENV 0.25 .. 4 .. 64 s out */
        float att = 0.2f * tm_exp2(7.0f * m->c);
        m->len = mt_secs(env, 4.0f, 4.0f, 4.0f);
        m->ad[0] = tm_fall(e, m->len);
        if (m->st[0] == 0)
            m->up[0] = m->pk[0] / (att * e->sr);
        m->tk = mt_k(e, 3500.0f * tm_exp2(-3.0f * m->a) * tm_exp2(3.0f * (tone - 0.5f)));
        for (i = 0; i < 3; i++) {        /* INSTABILITY: each note wanders by up to a semitone and apart from the others, and the tape wows */
            float c = 100.0f * m->b * m->w[i] + 25.0f * m->b * (float)(i - 1) + 30.0f * m->b * tm_sin(m->talk);
            m->inc[i] = tm_inc(0.5f * m->hz[i == 2 ? 3 : i] * tm_exp2(c * (1.0f / 1200.0f)) * e->hz2inc);
        }
        if (tick)
            m->talk += tm_inc(4294967296.0f * (0.43f + 4.0f * m->b * m->b) / cr);
        m->x[4] = 1.0f - 0.45f * m->b * (0.5f + 0.5f * tm_sin(m->talk * 3u));       /* and its level flutters with it */
        if (tick && m->gate_n > 0) {
            if (--m->gate_n == 0)
                m->gate_to = 1.0f;
        } else if (tick && mt_rndf(m) < m->d * m->d * 0.004f) {    /* EROSION: the tape drops out */
            m->gate_to = 0.08f * mt_rndf(m);
            m->gate_n = 1 + (int)(cr * (0.03f + 0.25f * mt_rndf(m)));
        }
        break;
    }
    default:
        break;
    }
    mt_fl(&m->tlp);
    for (i = 0; i < 4; i++) {
        mt_fl(&m->lo[i]);
        mt_fl(&m->band[i]);
    }
    for (i = 0; i < 6; i++)
        mt_fl(&m->x[i]);
}

/* the chord's four notes (or a key's), struck on the kind that sounds */
static void matter_strike(tm_engine *e, const float *hz)
{
    tm_matter *m = &e->mt;
    int i, k = mt_sync(e);
    for (i = 0; i < 4; i++)
        m->hz[i] = hz[i];
    switch (k) {
    case TM_MK_GHOST:                    /* four sines an octave down for a few ms, and a click as IMPULSE rises */
        for (i = 0; i < 4; i++) {
            m->ph[i] = 0;
            m->inc[i] = tm_inc(0.5f * hz[i] * e->hz2inc);
        }
        m->lv[0] = m->pk[0] = 1.0f;
        m->st[0] = 1;
        m->exa = 0.6f * m->a * m->a;
        m->exd = tm_fall(e, 0.0015f);
        break;
    case TM_MK_INTERF:
        mt_rise(m, 0, 1.0f, 0.006f * e->sr);
        break;
    case TM_MK_RESON:                    /* EXCITATION: a click, or a burst of noise up to 60 ms */
        m->exc = 1 + (int)(e->sr * 0.0005f * tm_exp2(7.0f * m->b));
        m->exa = 1.0f;
        m->exd = tm_fall(e, 0.0004f * (float)m->exc / e->sr * 2500.0f + 0.0002f);
        m->x[4] = 2.0f;                  /* the click on its front */
        break;
    case TM_MK_FM:
        m->ph[0] = m->ph[1] = 0;
        m->y[0] = 0.0f;
        m->fi[0] = 0.5f * hz[0] * e->hz2inc;
        mt_rise(m, 0, 1.0f, 0.0008f * e->sr);
        m->ev[0] = 1.0f;
        break;
    case TM_MK_STRING:                   /* a pluck: a period of noise through PLUCK's low-pass */
        m->x[5] = hz[0];
        m->exc = (int)(e->sr / hz[0]);
        m->exa = 0.9f;
        m->exd = 1.0f;
        break;
    case TM_MK_FORMANT:                  /* two throats: the lowest note and the third, an octave down */
        m->inc[0] = tm_inc(0.5f * hz[0] * e->hz2inc);
        m->inc[1] = tm_inc(0.5f * hz[2] * e->hz2inc);
        mt_rise(m, 0, 1.0f, 0.015f * e->sr);
        mt_rise(m, 1, 0.6f, 0.02f * e->sr);
        m->ad[1] = m->ad[0];
        m->ev[0] = 1.0f;
        m->x[5] = 1.0f;                  /* the consonant's closure */
        m->exa = 0.5f * m->d;
        m->exd = tm_fall(e, 0.02f);
        break;
    case TM_MK_EROSION:
        m->pk[0] = 1.0f;
        if (m->lv[0] < 1.0f)
            m->st[0] = 0;
        m->up[0] = 1.0f / (0.2f * tm_exp2(7.0f * m->c) * e->sr);
        break;
    default:
        break;
    }
    matter_ctrl(e, 0);
}

/* a note of the stab loop on a kind with a body of its own: GHOST's loop, RESONATOR's bank, MUTANT FM's second pair,
 * the string, the second throat. amp has STAB's level in it; len is ENV's for the loop */
static void matter_stab(tm_engine *e, float hz, float amp, float len)
{
    tm_matter *m = &e->mt;
    switch (m->kind) {
    case TM_MK_GHOST:
        m->ph[4] = 0;
        m->inc[4] = tm_inc(0.5f * hz * e->hz2inc);
        m->lv[1] = m->pk[1] = amp;
        m->st[1] = 1;
        m->ad[1] = tm_fall(e, 0.012f * len);
        break;
    case TM_MK_RESON:                    /* the bank's top mode goes to the stab's note, and a click rings them all */
        m->hz[3] = hz;
        m->exc = 1 + (int)(e->sr * 0.0003f * tm_exp2(5.0f * m->b));
        m->exa = 0.6f * amp;
        m->exd = 1.0f;
        m->x[4] = 1.2f * amp;
        break;
    case TM_MK_FM:
        m->ph[2] = m->ph[3] = 0;
        m->y[1] = 0.0f;
        m->fi[1] = 0.5f * hz * e->hz2inc;
        m->lv[1] = m->pk[1] = amp;
        m->st[1] = 1;
        m->ad[1] = tm_fall(e, 0.05f * len);
        m->ev[1] = 1.0f;
        break;
    case TM_MK_STRING:
        m->x[5] = 0.5f * hz;
        m->exc = (int)(e->sr / m->x[5]);
        m->exa = 0.8f * amp;
        break;
    case TM_MK_FORMANT:
        m->inc[1] = tm_inc(0.5f * hz * e->hz2inc);
        mt_rise(m, 1, 0.8f * amp, 0.004f * e->sr);
        m->ad[1] = tm_fall(e, 0.07f * len);
        m->exa = 0.3f * m->d * amp;
        m->exd = tm_fall(e, 0.012f);
        break;
    default:
        break;
    }
    if (m->kind == TM_MK_STRING || m->kind == TM_MK_RESON)
        matter_ctrl(e, 0);
}

/* a delay line read d samples back (d >= 1, less than its length), between two samples */
static inline float mt_rd(const tm_line *l, float d)
{
    int n = (int)d;
    float fr = d - (float)n;
    uint32_t i = (l->w + l->len - (uint32_t)n) % l->len, j = i ? i - 1u : l->len - 1u;
    return l->buf[i] + fr * (l->buf[j] - l->buf[i]);
}

/* a sample of MATTER, before LEVEL and the cast */
static float matter_run(tm_engine *e)
{
    tm_matter *m = &e->mt;
    float x = 0.0f, y;
    int k;
    switch (m->kind) {
    case TM_MK_GHOST:
        if (m->lv[0] > 1e-5f) {
            for (k = 0; k < 4; k++)
                m->ph[k] += m->inc[k];
            x = m->lv[0] * (tm_sin(m->ph[0]) + 0.6f * m->a * (tm_sin(m->ph[1]) + tm_sin(m->ph[2]) + tm_sin(m->ph[3])));
            mt_env(m, 0);
        }
        if (m->lv[1] > 1e-5f) {
            m->ph[4] += m->inc[4];
            x += m->lv[1] * (tm_sin(m->ph[4]) + 0.5f * m->a * tm_sin(m->ph[4] * 3u));
            mt_env(m, 1);
        }
        if (m->exa > 1e-5f) {
            x += m->exa * mt_noise(m);
            m->exa *= m->exd;
        }
        m->tlp += m->tk * (x - m->tlp);
        m->gin += m->tlp;
        m->x[4] += 0.1f * (m->tlp - m->x[4]);  /* what the main echo hears: the impulse without its bottom (its loop has none) */
        m->x[5] = m->tlp - m->x[4];
        if ((e->t & 1u) && e->gd.buf) {  /* the loop, at half the rate: never heard dry, only its repeats */
            float in = 0.5f * m->gin, v;
            y = ln_read(&e->gd);
            m->gin = 0.0f;
            m->x[0] += m->dk * (y - m->x[0]);
            v = m->x[0];
            for (k = 0; k < 2; k++) {
                tm_line *a = &e->ga[k];
                float o = ln_read(a), w = v + m->dg * o;
                ln_write(a, w);
                v = o - m->dg * w;
            }
            ln_write(&e->gd, in + m->fb * tm_soft(v));
            m->gout = y;
        }
        m->x[3] += 0.5f * (m->gout - m->x[3]);
        return m->x[3];
    case TM_MK_INTERF:
        if (!mt_on(m, 0))
            return 0.0f;
        for (k = 0; k < 5; k++)
            m->ph[k] += m->inc[k];
        x = tm_sin(m->ph[0]) + tm_sin(m->ph[1]) + m->b * tm_sin(m->ph[2]) + 0.7f * m->b * m->b * (tm_sin(m->ph[3]) + tm_sin(m->ph[4]));
        x *= 1.0f / (2.0f + m->b + 1.4f * m->b * m->b);
        if (m->d > 0.01f)                /* PRESSURE: the beats squeezed into pulses */
            x = tm_soft(x * (1.0f + 7.0f * m->d)) * (1.0f - 0.25f * m->d);
        m->tlp += m->tk * (x - m->tlp);
        y = m->tlp * m->lv[0];
        mt_env(m, 0);
        return y;
    case TM_MK_RESON:
        if (m->exc > 0) {
            x = m->exa * mt_noise(m) + m->x[4];
            m->x[4] = 0.0f;
            m->exa *= m->exd;
            m->exc--;
        }
        m->tlp += m->tk * (x - m->tlp);
        x = m->tlp;
        y = 0.0f;
        for (k = 0; k < 4; k++) {
            m->lo[k] += m->f[k] * m->band[k];
            m->band[k] += m->f[k] * (x - m->lo[k] - m->q[k] * m->band[k]);
            y += m->g[k] * m->band[k];
        }
        return tm_soft(0.08f * y);
    case TM_MK_FM:
        y = 0.0f;
        for (k = 0; k < 2; k++)
            if (mt_on(m, k)) {
                float pf = 1.0f + m->x[3] * m->ev[k], mo, c;
                m->ph[2 * k + 1] += tm_inc(m->fi[k] * m->x[0] * pf);
                mo = tm_sin(m->ph[2 * k + 1] + tm_pm(m->y[k] * m->x[2]));
                m->y[k] = 0.5f * (m->y[k] + mo);
                m->ph[2 * k] += tm_inc(m->fi[k] * pf);
                c = tm_sin(m->ph[2 * k] + (uint32_t)(int32_t)(mo * (0.3f + 0.7f * m->ev[k]) * 16777216.0f) * m->inc[5]);
                y += c * m->lv[k];
                mt_env(m, k);
                m->ev[k] *= m->ed[k];
            }
        m->tlp += m->tk * (y - m->tlp);
        return m->tlp;
    case TM_MK_STRING: {
        float v, d;
        if (!e->cb[0].buf)
            return 0.0f;
        y = mt_rd(&e->cb[0], m->sd[0]);
        if (m->exc > 0) {
            m->x[4] += m->exk * (mt_noise(m) - m->x[4]);
            x = m->x[4] * m->exa * 3.0f;
            m->exc--;
        }
        m->x[0] += m->sk * (y - m->x[0]);
        v = m->x[0];
        if (m->d > 0.01f) {              /* BUZZ: the bridge the string lies on (jawari): one side of its swing is cut */
            float t = 0.5f - 0.46f * m->d;
            if (v < -t)
                v = -t + 0.12f * (v + t);
        }
        ln_write(&e->cb[0], tm_clamp(m->sg[0] * v + x, -4.0f, 4.0f));
        d = mt_rd(&e->cb[1], m->sd[1]);  /* the drone: a second string on the root, kept alive by a bow of noise */
        m->x[1] += 0.5f * (d - m->x[1]);
        ln_write(&e->cb[1], tm_clamp(m->sg[1] * m->x[1] + 0.004f * m->c * mt_noise(m) + 0.01f * x, -4.0f, 4.0f));
        y = y + 2.5f * m->c * d;
        m->tlp += m->tk * (y - m->tlp);
        return m->tlp;
    }
    case TM_MK_FORMANT:
        for (k = 0; k < 2; k++)
            if (mt_on(m, k)) {
                float s;
                m->ph[k] += m->inc[k];
                m->ph[k + 2] += m->inc[k] >> 1;
                m->y[k] = tm_sin(m->ph[k] + tm_pm(m->y[k] * m->x[1]));
                s = m->y[k] * (m->ph[k + 2] & 0x80000000u ? 1.0f - m->x[3] : 1.0f);
                x += m->lv[k] * (s + m->x[2] * mt_noise(m));
                mt_env(m, k);
            }
        m->ev[0] *= m->ed[0];
        if (m->exa > 1e-5f) {
            x += m->exa * mt_noise(m);
            m->exa *= m->exd;
        }
        y = 0.0f;
        for (k = 0; k < 3; k++) {
            m->lo[k] += m->f[k] * m->band[k];
            m->band[k] += m->f[k] * (x - m->lo[k] - m->q[k] * m->band[k]);
            y += m->g[k] * m->band[k];
        }
        return y;
    case TM_MK_EROSION:
        if (!mt_on(m, 0))
            return 0.0f;
        for (k = 0; k < 3; k++) {
            m->ph[k] += m->inc[k];
            m->y[k] = tm_sin(m->ph[k] + tm_pm(m->y[k] * 0.8f * MT_RAD));
            x += m->y[k];
        }
        m->x[2] += 0.25f * (mt_noise(m) - m->x[2]);
        x = 0.33f * x + (0.08f + 0.6f * m->a) * m->x[2];
        x = tm_soft(x * (1.0f + 6.0f * m->d)) * (1.0f - 0.4f * m->d);
        m->gate += (m->gate_to - m->gate) * 0.002f;
        m->tlp += m->tk * (x - m->tlp);
        y = m->tlp * m->lv[0] * m->gate * m->x[4];
        mt_env(m, 0);
        return y;
    default:
        return 0.0f;
    }
}

static void stab_play(tm_engine *e, int s)
{
    float hz = tm_note_hz(e->st_note[s]) * (e->heat > 0.7f ? 4.0f : 2.0f), te = e->state[TM_TENSION], en = e->state[TM_ENERGY];
    const float *q = e->vp[TM_V_CHORD];
    float len = tm_exp2(2.0f * (q[TM_VP_ENV] - 0.5f)), wide = tm_exp2(2.4f * (q[TM_VP_TONE] - 0.5f));    /* the chord's ENV and TONE are the loop's too */
    float amp = e->st_soft >> s & 1u ? 0.6f : 1.0f;
    int k = mt_sync(e);
    hz *= vp_step(q[TM_VP_TUNE], 0);
    if (k == TM_MK_VOID)                 /* nothing sounds, and nothing is counted */
        return;
    hit(e, TM_V_CHORD);
    if (k != TM_MK_INTERF && k != TM_MK_EROSION) {   /* the kinds with a body of their own ring it */
        matter_stab(e, hz, amp * e->par[TM_P_STAB], len);
        return;
    }
    if (k == TM_MK_INTERF) {             /* two bare sines, the beat wider than the chord's: a rough blip */
        e->st_fb = 0.0f; e->st_res = 0.9f; e->st_drv = 1.0f; e->st_out = 1.1f; wide *= 3.0f; len *= 0.7f;
        e->st_inc[0] = tm_inc(hz * e->hz2inc);
        e->st_inc[1] = tm_inc((hz + 4.0f + 8.0f * e->mt.x[0]) * e->hz2inc);
    } else {                             /* EROSION: a worn grain, an octave down, driven, the filter nearly shut */
        hz *= 0.5f; e->st_fb = 820278331.0f; e->st_res = 0.6f; e->st_drv = 2.5f + 6.0f * e->mt.d; e->st_out = 0.45f; wide *= 0.45f; len *= 1.6f;
        e->st_inc[0] = tm_inc(hz * (0.994f + 0.006f * e->mt.w[0]) * e->hz2inc);
        e->st_inc[1] = tm_inc(hz * 1.004f * e->hz2inc);
    }
    e->st_amp = amp;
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
#ifdef TM_HOST_TAPS
    e->clangs++;
#endif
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
    float p = lv(e, TM_P_PLUCK);
    int own = e->par[TM_P_BASS] * 4.999f < 1.0f;
    e->r_inc = (uint32_t)(e->s_hz * e->s_tune * e->r_ratio * (!own ? 1.0f : e->r_oct >> s & 1u ? 2.0f : e->r_flat >> s & 1u ? 1.0594631f : 1.0f) * e->hz2inc);
    e->r_ph = 0;
    hit(e, TM_V_SUB);
    e->r_amp = (s & 3) == 2 ? 1.0f : 0.8f;   /* the off-beat leads */
    e->r_ad = tm_fall(e, e->r_long);
    if (pat_of(e) > 0.0f)                /* PATIENCE: the low movement between the kicks lengthens and shortens */
        e->r_ad = fall_by(e, e->r_ad, gv_len(e, 4, 0.45f));
    e->r_env = 1.0f;
    e->r_ed = tm_fall(e, 0.022f + 0.03f * p);
    e->r_sweep = 6.2831853f * (250.0f + 1500.0f * p * p) / e->sr;
}

/* the chord's four notes struck: the machine's (chord_play) or a key's (tm_play), on the kind MATTER is */
static void chord_strike(tm_engine *e, const int *nt)
{
    int i;
    const float *q = e->vp[TM_V_CHORD];
    float tune = vp_step(q[TM_VP_TUNE], 0), hz[4];
    for (i = 0; i < 4; i++) {            /* four draws whatever the kind: the machine's other decisions stay where they were */
        float cents = 6.0f * tm_rndf(e) - 3.0f;
        hz[i] = tm_note_hz(nt[i]) * tune * (1.0f + 0.00057779f * cents);
        e->c_inc[i] = tm_inc(hz[i] * e->hz2inc);
    }
    e->chord_root = nt[0];
    if (mt_sync(e) == TM_MK_VOID)
        return;
    hit(e, TM_V_CHORD);
    matter_strike(e, hz);
}

static void chord_play(tm_engine *e)
{
    int i, k = 0, nt[4];
    for (i = 0; i < 4; i++)
        if (e->s_note == 33 + SUB_OFS[i])
            k = i;
    for (i = 0; i < 4; i++)
        nt[i] = CHORD[k][i];
    chord_strike(e, nt);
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

/* the tick's six steps; while it comes in (or leaves) as a shape, so many of them, in one order: the one, the half, then the rest */
static uint32_t tick_steps(const tm_engine *e)
{
    static const uint8_t ORD[6] = { 0, 8, 3, 11, 6, 13 };
    uint32_t m = 0;
    int i, n;
    if (!e->shape[TM_V_TICK])
        return TICK_STEPS;
    n = 1 + (int)(5.999f * (1.0f - e->thin[TM_V_TICK]));
    for (i = 0; i < n && i < 6; i++)
        m |= 1u << ORD[i];
    return m;
}
static uint32_t nth_bit(uint32_t m, int n) { while (n-- > 0) m &= m - 1u; return m & (0u - m); }    /* the n-th set bit, from the lowest */

/* ---- the hats' kept pattern ----
 * A threshold a step: the step sounds while the bar's odds for it are over its threshold, so as the density moves the
 * steps come and go in one order, and a bar is the one before it unless something moved. The thresholds are spread (the
 * four off-beat 8ths take a quarter of the range each, the eight 16ths between an eighth each, in an order of their own),
 * so the count follows the odds and no stretch is empty by bad luck. The 16ths also carry a condition: every bar, the
 * first of two, the second of two, a fourth bar (a fill, likelier then), or only when the step before is silent */
static void hat_draw(tm_engine *e, int i)    /* one step again: anywhere in the range, any condition */
{
    static const uint8_t COND[16] = { 0, 0, 0, 0, 0, 0, 0, 0, TM_HC_FIRST, TM_HC_FIRST, TM_HC_SECOND, TM_HC_SECOND,
                                      TM_HC_FILL, TM_HC_FILL, TM_HC_NOTPREV, TM_HC_NOTPREV };
    uint32_t r = tm_rnd(e);
    e->h_th[i] = (uint8_t)(r >> 8);
    e->h_cond[i] = (i & 3) == 2 ? TM_HC_ALWAYS : COND[r >> 20 & 15u];
}

static void hats_make(tm_engine *e)          /* all of it anew: a section's own, or a phrase's without the arranger */
{
    uint8_t o4[4] = { 0, 1, 2, 3 }, o8[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }, t;
    int i, k;
    for (i = 3; i > 0; i--) { k = (int)(tm_rnd(e) % (uint32_t)(i + 1)); t = o4[i]; o4[i] = o4[k]; o4[k] = t; }
    for (i = 7; i > 0; i--) { k = (int)(tm_rnd(e) % (uint32_t)(i + 1)); t = o8[i]; o8[i] = o8[k]; o8[k] = t; }
    for (i = 0; i < 16; i++) {
        hat_draw(e, i);
        if ((i & 3) == 2)
            e->h_th[i] = (uint8_t)(64u * o4[i >> 2] + (e->h_th[i] & 63u));
        else if (i & 1)
            e->h_th[i] = (uint8_t)(32u * o8[i >> 1] + (e->h_th[i] & 31u));
    }
    for (i = 3; i > 0; i--) { k = (int)(tm_rnd(e) % (uint32_t)(i + 1)); t = o4[i]; o4[i] = o4[k]; o4[k] = t; }
    for (i = 0; i < 4; i++)              /* the unz: the knob is read against these at each off-beat */
        e->z_th[i] = 0.15f * ((float)o4[i] + tm_rndf(e));
    e->h_new = 20;
}

static void hats_one(tm_engine *e)           /* an 8-bar line: one threshold is drawn again (a 16th's, an 8th's or the unz's) */
{
    static const uint8_t ST[12] = { 1, 3, 5, 7, 9, 11, 13, 15, 2, 6, 10, 14 };
    uint32_t k = tm_rnd(e) & 15u;
    if (k < 12u) {
        hat_draw(e, ST[k]);
        e->h_new = ST[k];
    } else {
        e->z_th[k - 12u] = 0.6f * tm_rndf(e);
        e->h_new = (uint8_t)(4u + k);
    }
}

static void hat_sets(tm_engine *e)           /* which steps the pattern has at this bar's odds, and which of them this bar */
{
    uint32_t pat = 0, set = 0;
    int i;
    for (i = 0; i < 16; i++) {
        float p = (i & 3) == 2 ? e->h_odd[0] : (i & 3) == 3 ? e->h_odd[1] : (i & 1) ? e->h_odd[2] : 0.0f;
        int c = e->h_cond[i];
        if (c == TM_HC_FILL && p > 0.0f)
            p += 0.4f;                   /* a fill is rare, and sure of itself when its bar comes */
        if ((float)e->h_th[i] >= 256.0f * p)
            continue;
        pat |= 1u << i;
        if (c == TM_HC_ALWAYS || (c == TM_HC_FIRST && !(e->h_bar & 1)) || (c == TM_HC_SECOND && (e->h_bar & 1))
            || (c == TM_HC_FILL && e->h_bar == 3) || (c == TM_HC_NOTPREV && !(set >> (i - 1) & 1u)))
            set |= 1u << i;
    }
    e->h_pat = (uint16_t)pat;
    e->h_set = (uint16_t)set;
}

/* this bar's hats from what is kept: the pattern, the lid of an entrance, a build, a key's dust, and what the itch took.
 * Nothing is drawn here, so a hand's mutation is heard in the bar it was made in */
static void hat_fill(tm_engine *e)
{
    uint32_t m, set;
    float th = e->shape[TM_V_HATS] ? e->thin[TM_V_HATS] : 0.0f;
    int every = th > 0.667f ? 4 : th > 0.333f ? 2 : 1, i, k;
    hat_sets(e);
    set = e->h_set;
    e->hat_erode &= e->h_pat;            /* a step that left the pattern is given back */
    while (bits(e->hat_erode & set) * 2 > bits(set))     /* the itch never has more than half of a bar's steps */
        e->hat_erode &= ~nth_bit(e->hat_erode & set, 0);
    m = set;
    if (every > 1) {                     /* coming in (or leaving): one step in four, then two, then all */
        for (i = 0, k = 0, m = 0; i < 16; i++)
            if (set >> i & 1u) {
                if (k % every == 0)
                    m |= 1u << i;
                k++;
            }
    }
    if (e->h_flag & 2u)                  /* the last bar of a build: all sixteen */
        m = 0xFFFFu;
    m |= e->h_dust;
    m &= ~e->hat_erode;
    if (!(e->h_flag & 1u))
        m = 0;
    e->hat_mask = m;
    e->hat_open = (e->h_flag & 4u) && (m >> 14 & 1u) ? 1u << 14 : 0;
}

/* with the arranger on, the tick's pattern runs while the tick is in: cast, on its way out, held by a hand, wanted by the
 * itch or dusted by a key. (It was rolled a phrase at a time, apart from the cast: the tick was cast and silent for
 * 56 to 156 bars a run.) Without the arranger the phrase's roll decides, in bar_start */
static void tick_cast(tm_engine *e)
{
    int on = (e->cast >> TM_V_TICK & 1u) || e->cast_g[TM_V_TICK] > 0.001f || e->keep[TM_V_TICK] > 0 || e->itch > 0.05f
             || e->dust[TM_V_TICK] > 0;
    if (e->cast_free || on == e->tk_on)
        return;
    e->tk_on = on;
    tm_emit(e, TM_EV_TICK, on, 0);
}

static void ar_aim(tm_engine *e, int v, float to, int bars)
{
    float ticks = (float)bars * 16.0f * e->step_len / (float)TM_CTRL;
    int was = (int)(e->cast >> v & 1u), in = e->shape[v] > 0;
    e->ar_to[v] = to;
    e->ar_inc[v] = 1.0f / (ticks > 1.0f ? ticks : 1.0f);
    e->pend[v] = 0;
    /* an entrance or an exit of the arranger's own, over bars, is a shape (ctrl_tick, hat_fill, tick_steps): the echo
     * first, the hats thin and airy, the tick a step at a time. What is forced in at once (a hand's hold, the bones) is not */
    e->shape[v] = 0;
    if (bars >= 4 && to > 0.0f && (!was || in))  /* a re-aim of a voice still coming in (a new section, the front) goes on coming in */
        e->shape[v] = 1;
    else if (bars >= 4 && to <= 0.0f && was && e->cast_g[v] > 0.0f) {
        e->shape[v] = -1;
        e->g0[v] = e->cast_g[v];
    }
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
    if (v == TM_V_TICK)
        tick_cast(e);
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
    e->sec_n++;                          /* the hats' pattern is the section's: made again on the next 8-bar line */
    e->sec_brk = 0;
    e->p_bare = 0;
    if (bones)
        e->brk_n = e->brk_pre = 0;       /* to the bones: whatever break stood planned is off */
    n = PH_LO[sec] + (int)(tm_rnd(e) % (uint32_t)(PH_HI[sec] - PH_LO[sec] + 1));
    if (sec == TM_SEC_PEAK)              /* the peak's length is no coin: a long development (the tension at 0.9) earns the longer one */
        n = e->tens >= 0.9f ? PH_HI[sec] : PH_LO[sec];
    if (sec == TM_SEC_PEAK && d > 0.66f) n++;            /* dense: the peak is longer; sparse: the bones are */
    if (sec == TM_SEC_FOUND && d < 0.33f) n++;
    e->sc_bars = 16 * n - (bar & 15);
    if (bones && e->sc_bars < 16)        /* to the bones off a line (a fit, SKELETON): the bones still get sixteen bars and end on a line */
        e->sc_bars += 16;
    e->sec_len = (int16_t)e->sc_bars;
    budget = sec == TM_SEC_DEVEL ? 2 : sec == TM_SEC_PEAK ? 3 : sec == TM_SEC_RELEASE ? 1 : 0;
    if (d < 0.25f && budget > 1) budget--;
    if (e->rage > 0.6f && sec >= TM_SEC_DEVEL) budget++;
    /* first who leaves: everything the new section does not want, over 4 to 8 bars (at once to the bones) */
    {
        uint8_t keepm = 0;
        if (sec == TM_SEC_DEVEL) keepm = (uint8_t)((1u << TM_V_HATS) | (1u << TM_V_TICK) | (1u << TM_V_PAD));
        if (sec == TM_SEC_PEAK) keepm = (uint8_t)((1u << TM_V_HATS) | (1u << TM_V_TICK) | (1u << TM_V_CHORD) | (1u << TM_V_BLEEP));
        if (sec == TM_SEC_RELEASE) keepm = (uint8_t)(1u << TM_V_PAD);
        if (sec == TM_SEC_PEAK && ((e->cast >> TM_V_HATS & 1u) || ar_free(e, TM_V_HATS)))
            keepm &= (uint8_t)~(1u << TM_V_TICK);          /* one percussion voice is enough, and a peak wants the hats when they have rested */
        if (TM_PATIENT(e))               /* PATIENCE: the hats stay through every section; the tick is the development's */
            keepm = (uint8_t)((1u << TM_V_HATS) | (sec == TM_SEC_DEVEL ? 1u << TM_V_TICK : 0u));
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
    if (TM_PATIENT(e)) {                 /* PATIENCE: kick and sub and the hats, and in a development the tick now and then.
                                            No pad, no chord, no bleep: nothing is brought in to make up for the groove */
        if ((e->cast >> TM_V_HATS & 1u) || ar_free(e, TM_V_HATS))
            ar_want(e, TM_V_HATS, 0.75f, 0);
        if (sec == TM_SEC_DEVEL && ((e->cast >> TM_V_TICK & 1u) || ar_free(e, TM_V_TICK)))
            ar_want(e, TM_V_TICK, 0.6f, wait + 8);
        e->fg = -1;
    } else if (sec == TM_SEC_DEVEL && budget > 0) {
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
            ar_want(e, TM_V_PAD, 0.7f, wait);            /* the texture comes after the rhythm, a line of eight later (0.3 was -21 dB: "in" and unheard) */
        e->fg = -1;
    } else if (sec == TM_SEC_PEAK) {
        int p = (e->cast >> TM_V_HATS & 1u) || ar_free(e, TM_V_HATS) ? TM_V_HATS
              : (e->cast >> TM_V_TICK & 1u) || ar_free(e, TM_V_TICK) ? TM_V_TICK : TM_V_HATS;
        int lead = tm_rnd(e) % 3u ? TM_V_BLEEP : TM_V_CHORD;
        if (budget > 0) { ar_want(e, p, 0.8f, (e->cast >> p & 1u) ? 0 : wait); budget--; }
        if (budget > 0) { ar_want(e, lead, 1.0f, wait); budget--; }
        if (budget > 0) ar_want(e, lead == TM_V_BLEEP ? TM_V_CHORD : TM_V_BLEEP, 0.6f, wait + 4);
        e->fg = (int8_t)lead;
        mo_keep(e, (int)(tm_rnd(e) & 1u));               /* a new idea for the peak, or the one from before comes back */
    } else if (sec == TM_SEC_RELEASE) {
        if (budget > 0 && ((e->cast >> TM_V_PAD & 1u) || e->rest[TM_V_PAD] <= 8))
            ar_want(e, TM_V_PAD, 1.0f, wait);            /* the release is the pad's: all of it (0.22 was -26 dB) */
        e->fg = -1;
    } else
        e->fg = -1;
    e->sc_n = bits(e->sec_set);
    tm_emit(e, TM_EV_SEC, sec, e->sc_bars > 255 ? 255 : e->sc_bars);
}

static void ar_scene(tm_engine *e, int bones)    /* the next section; to the bones: FOUNDATION at once */
{
    int nx = bones ? TM_SEC_FOUND : e->sec_next;
    if (TM_PATIENT(e) && (nx == TM_SEC_PEAK || nx == TM_SEC_RELEASE))
        nx = TM_SEC_FOUND;               /* PATIENCE: it never escalates, so there is nothing to release */
    ar_sec(e, nx, bones);
    e->sec_next = nx == TM_SEC_FOUND ? TM_SEC_DEVEL
                : nx == TM_SEC_DEVEL ? (tm_rndf(e) < 0.8f ? TM_SEC_PEAK : TM_SEC_RELEASE)  /* sometimes it builds and gives it back unspent */
                : nx == TM_SEC_PEAK ? TM_SEC_RELEASE
                : (tm_rndf(e) < 0.6f ? TM_SEC_FOUND : TM_SEC_DEVEL);
    if (TM_PATIENT(e))                   /* the groove alone, then the groove with its occasional percussion, and back */
        e->sec_next = nx == TM_SEC_FOUND ? TM_SEC_DEVEL : TM_SEC_FOUND;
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

/* where a section holds the top's own fader (top_s): FOUNDATION, DEVELOPMENT, PEAK, RELEASE */
static const float SEC_TOP[TM_NSEC] = { 0.0f, 0.6f, 1.0f, 0.4f };
static const float SEC_TOP_P[TM_NSEC] = { 0.8f, 0.9f, 1.0f, 0.6f };     /* PATIENCE: the off-beat is the groove's, in every section */
static inline float sec_top(const tm_engine *e) { return TM_PATIENT(e) ? SEC_TOP_P[e->sec] : SEC_TOP[e->sec]; }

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
    if (e->cast_free || e->dark != 0 || e->hush || e->ten > 0)
        e->tens = 0.0f;                  /* a fit and the dark spend the tension; without the arranger there is none */
    if (e->cast_free || e->call >= 0 || e->dark != 0 || e->hush || e->ten > 0)
        return;
    if (TM_PATIENT(e)) {                 /* PATIENCE: what the arranger brought beyond the groove (the pad of the intro, a peak's
                                            voices) leaves over four bars; what a hand holds stays. The hats are always wanted */
        for (v = TM_V_PAD; v <= TM_V_BLEEP; v++)
            if ((e->cast >> v & 1u) && e->keep[v] <= 0 && e->ar_to[v] > 0.0f)
                ar_aim(e, v, 0.0f, 4);
        if (!(e->cast >> TM_V_HATS & 1u) && ar_free(e, TM_V_HATS) && e->pend[TM_V_HATS] == 0)
            ar_want(e, TM_V_HATS, 0.75f, 0);
    }
    for (v = TM_V_PAD; v < TM_NV; v++)   /* who waited for another to leave comes in on a line of four */
        if (e->pend[v] > 1)
            e->pend[v]--;
        else if (e->pend[v] == 1 && (bar & 3u) == 0)
            ar_aim(e, v, e->pend_to[v], 8 + 8 * (int)(tm_rnd(e) % 2u));
    if (TM_PATIENT(e) && (e->sec == TM_SEC_PEAK || e->sec == TM_SEC_RELEASE) && e->sc_bars > 1)
        e->sc_bars = 1;                  /* PATIENCE came in over a peak: it ends on the next line */
    if (--e->sc_bars <= 0 && (bar & 15u) == 0)
        ar_scene(e, 0);
    else if (e->sc_bars <= 0)
        e->sc_bars = 1;                  /* it waits for the line */
    else if ((bar & 7u) == 0 && !TM_PATIENT(e))
        ar_local(e);                     /* PATIENCE: no trading places; a section is the hats, or the hats and the tick */
    {   /* the tension: a development winds it up over forty bars, a peak holds it and a little more, the rest lets it go */
        static const float UP[TM_NSEC] = { -1.0f / 16.0f, 1.0f / 40.0f, 1.0f / 96.0f, -1.0f / 16.0f };
        float up = UP[e->sec];
        if (up > 0.0f && pat_of(e) > 0.0f)
            up *= 1.0f - 0.75f * pat_of(e);      /* PATIENCE: it winds up four times as slowly */
        e->tens = tm_clamp(e->tens + up, 0.0f, 1.0f);
    }
}

void tm_bones(tm_engine *e)
{
    int v;
    for (v = TM_V_PAD; v < TM_NV; v++)
        e->keep[v] = 0;
    ar_scene(e, 1);
    e->p_bare = 1;                       /* a hand asked for kick and sub: no bed of the pad under them, until the next section */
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
    {
        float up = t * (0.004f + 0.0012f * (float)n) * (1.0f + 0.5f * (float)f) * (1.0f + 0.1f * e->grudge);
        if (pat_of(e) > 0.0f)            /* PATIENCE: (1 - it) squared: at 0.8 it takes 25 times as long to lose it, some three
                                            hours of LOW BLOW (the TEMPER is still yours: turned up, it gets there sooner) */
            up *= (1.0f - pat_of(e)) * (1.0f - pat_of(e));
        e->rage += up;
    }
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

#ifdef TM_HOST_TAPS
    e->bar_t = e->t;                     /* for the renderer's bar log: where the bar begins, and what had sounded until then */
    e->bar_c[0] = e->hat_n; e->bar_c[1] = e->clap_n; e->bar_c[2] = e->ticks;
    e->bar_c[3] = e->k_itch[0]; e->bar_c[4] = e->k_itch[1]; e->bar_c[5] = e->clangs;
#endif
    e->pat_on = e->par[TM_P_PATIENCE] >= 0.5f;     /* PATIENCE: the arranger's mode turns on a bar's line */
    gv_bar(e, bar);
    for (i = 0; i < TM_NV; i++) {
        if (e->mute[i] > 0)
            e->mute[i]--;
        if (e->dust[i] > 0)
            e->dust[i]--;
    }
    if (e->phase_hold > 0)
        e->phase_hold--;
    if (e->k_hand > 0)
        e->k_hand--;
    if (e->re_new) {                     /* a new seed is heard on this bar: the hats, the stab's loops and the motif anew */
        e->re_new = 0;
        hats_make(e);
        for (i = 0; i < 3; i++)
            stab_make(e, i);
        mo_new(e);
    }
    {   /* the floor is the player's while a hand is on the kick, or when every voice but the kick is muted (Evan,
           2026-12-14: "mute everything except the kick ... and then its just silence"). Only the player's own mute and
           DROP take it then. The draws below are made all the same, so nothing after moves for it */
        uint32_t all = (1u << TM_NV) - 1u;
        e->k_held = (uint8_t)(e->k_hand > 0 || (e->off & all) == (all & ~(1u << TM_V_KICK)));
    }
    wx_bar(e);                          /* the weather's walks: a generator of their own, so no draw below moves */
    temper_bar(e, bar);
    tender = e->hush || e->ten > 0;
    cast_bar(e, bar);
    /* the unz's figure for the bars to come is read from the tension here, on a bar's line, and only while its fader
       stands where the section holds it. Under a moving fader, and in the bar it arrives in, the figure is the one it
       had: after THE WALL the off-beats leave under the fader and thin on a later line, and they come under it a bar at
       a time (the figure went from four to one as the wall let go, six bars after it: -9 dB in the top on no mark; a
       third off-beat joined under a rising fader, +9; and thinning in the bar the fader arrived in was -9 again) */
    if (!e->cast_free && e->sec != TM_SEC_PEAK && e->wall <= 0.25f && e->keep[TM_V_HATS] <= 0
        && e->top_s == (e->dark != 0 ? 0.0f : sec_top(e)) && !TM_PATIENT(e))
        e->z_fill = 0.35f + 0.65f * e->tens;

    if (pb == 0) {                       /* a new 32-bar phrase: where does the kick step out? */
        int on;
        e->drop_start = -1;
        if (bar == 0) {
            e->drop_start = 0;           /* the first four bars are pad and sub only */
            e->drop_len = 4;
        } else if (e->cast_free && tm_rndf(e) < (0.3f + 0.4f * (1.0f - en)) * 2.0f * e->par[TM_P_DROPS]) {
            /* without the arranger a break is the phrase's; with it, the section's (below) */
            static const uint8_t LEN[4] = { 4, 8, 8, 16 };
            e->drop_len = LEN[tm_rnd(e) & 3u];
            e->drop_start = 8 * (int)(tm_rnd(e) & 3u) + 8 - e->drop_len;   /* it ends on an 8-bar line */
            if (e->drop_start < 4)
                e->drop_start = 32 - e->drop_len;    /* a long break ends the phrase, after a build */
        }
        e->clap_on = tm_rndf(e) < e->par[TM_P_CLAP] * (0.5f + 0.8f * en);
        /* with the arranger on the roll is still drawn, and thrown away: what is drawn after it stays what it was */
        on = e->itch > 0.05f || e->dust[TM_V_TICK] > 0 || tm_rndf(e) < 0.2f + 0.4f * de * (1.0f - 0.5f * e->settle);
        if (e->cast_free && on != e->tk_on) {    /* no arranger: the tick comes and goes by the phrase; the itch keeps it */
            e->tk_on = on;
            tm_emit(e, TM_EV_TICK, on, 0);
        }
    }
    if (e->itch > 0.05f && !e->tk_on) {
        e->tk_on = 1;
        tm_emit(e, TM_EV_TICK, 1, 1);
    }
    tick_cast(e);
    if ((pb == 0 || pb == 16 || e->dust[TM_V_SUB] > 0) && bar > 0
        && (e->dust[TM_V_SUB] > 0 || tm_rndf(e) < (pat_of(e) > 0.0f ? 0.35f * (1.0f - 0.75f * pat_of(e)) : 0.35f))) {
        float r = tm_rndf(e);            /* the sub moves rarely, and holds */
        for (i = 0; i < 3; i++) {
            r -= SUB_W[i];
            if (r < 0.0f)
                break;
        }
        if (TM_PATIENT(e) && i == 3)
            i = 1;                       /* PATIENCE: never a fifth down (E under A): a tone at the most */
        if (33 + SUB_OFS[i] != e->s_note) {
            e->s_note = 33 + SUB_OFS[i];
            e->s_hz_to = tm_note_hz(e->s_note);
            tm_emit(e, TM_EV_SUB, e->s_note, 0);
        }
    }

    /* with the arranger a break is the section's own, planned from its age (they were the 32-bar phrase's, and fell
     * where the section wanted none). DEVELOPMENT: its last four bars before a PEAK break, and build, and the peak lands
     * with THE WALL (on the line's last four bars, not by the count: a CALL, the dark and the tender bars stop the
     * count); and at most one of four bars in its middle, ending on a 16-bar line, never in the eight bars before that.
     * PEAK: its last four bars (eight in a long one with DROPS over the middle) are the break, with no build, and the
     * RELEASE follows with no wall; a long one may have one of four bars ending on its line at 32. A break in the middle
     * is known two bars before: those build toward it */
    if (!e->cast_free && bar >= 4u) {
        float dr = e->par[TM_P_DROPS];
        int at = (int)(bar & 15u), last = e->sec_len >= 48 && dr > 0.5f ? 8 : 4;
        if (tender || e->dark != 0)
            e->brk_n = e->brk_pre = 0;   /* a fit and the dark are their own break */
        else {
            if (e->brk_n > 0)
                e->brk_n--;
            if (e->brk_pre > 0 && --e->brk_pre == 0) {
                e->brk_n = e->brk_len = 4;
                e->brk_kind = TM_BRK_MID;
                e->tens = tm_clamp(e->tens - 0.3f, 0.0f, 1.0f);
                tm_emit(e, TM_EV_DROP, 4, 0);
            }
            if (e->brk_n == 0 && e->brk_pre == 0 && dr > 0.0f) {
                if (e->sec == TM_SEC_DEVEL && e->sec_next == TM_SEC_PEAK && at == 12 && e->sc_bars <= 4) {
                    e->brk_n = e->brk_len = 4;
                    e->brk_kind = TM_BRK_LEAD;
                    if (e->tens < 0.7f)
                        e->tens = 0.7f;  /* it does not spend the tension: it is the tension */
                    tm_emit(e, TM_EV_DROP, 4, 0);
                } else if (e->sec == TM_SEC_PEAK && at == 16 - last && e->sc_bars <= last) {
                    e->brk_n = e->brk_len = (uint8_t)last;
                    e->brk_kind = TM_BRK_LAST;
                    tm_emit(e, TM_EV_DROP, last, 0);
                } else if (!e->sec_brk && at == 10 && e->sc_bars >= 22
                           && (e->sec == TM_SEC_DEVEL || (e->sec == TM_SEC_PEAK && e->sec_age == 26 && e->sec_len >= 48))
                           && tm_rndf(e) < (0.3f + 0.4f * (1.0f - en)) * 2.0f * dr * SEC_DROP[e->sec] * (e->sec == TM_SEC_DEVEL ? 0.75f : 1.0f)) {
                    e->brk_pre = 2;
                    e->sec_brk = 1;
                }
            }
        }
    } else
        e->brk_n = e->brk_pre = 0;
    in_drop = (e->drop_start >= 0 && pb >= e->drop_start && pb < e->drop_start + e->drop_len) || e->brk_n > 0 || tender;     /* it lost it: no floor */
    if (in_drop && pb == e->drop_start)
        tm_emit(e, TM_EV_DROP, e->drop_len, 0);
    /* the break: two bars build toward it, the world swells in it, and the floor comes back with a crash */
    e->brk_to = in_drop && bar >= 4 ? 1.0f : 0.0f;
    e->rise_to = 0.0f;
    if (e->drop_start >= 4 && pb < e->drop_start && pb >= e->drop_start - 2)
        e->rise_to = pb == e->drop_start - 1 ? 1.0f : 0.5f;
    if (in_drop && bar >= 4 && e->drop_start >= 0 && pb >= e->drop_start + e->drop_len - 2)        /* and its last bars build again */
        e->rise_to = pb == e->drop_start + e->drop_len - 1 ? 1.0f : 0.5f;
    if (e->brk_pre > 0)
        e->rise_to = e->brk_pre == 1 ? 1.0f : 0.5f;
    if (e->brk_n > 0 && e->brk_kind == TM_BRK_LAST)
        e->tens -= e->tens / (float)e->brk_n;            /* the peak's last break spends the tension, a bar at a time, and does not build */
    else if (e->brk_n > 0)               /* the others' last two bars build, as any break's, and their first two do not */
        e->rise_to = e->brk_n == 1 ? 1.0f : e->brk_n == 2 ? 0.5f : 0.0f;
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
        stab_wall(e);                    /* and another of its loops comes back */
    } else if ((bar & 7u) == 7u)
        stab_vary(e);
    stab_bar(e, bar);                    /* the ring against this bar, over the root as the sub has it now */
    if ((bar & 7u) == 0u || e->wall > 0.99f)
        roll_new(e);
    if (e->par[TM_P_CLANG] > 0.0f && tm_rndf(e) < 0.07f * e->par[TM_P_CLANG] * (1.0f + 3.0f * e->brk + 2.0f * e->itch))
        clang_play(e, (0.05f + 0.07f * tm_rndf(e)) * (0.5f + e->par[TM_P_CLANG]));

    /* a CALL: the one that sounds goes on; the next begins when its time has come and the kick is in */
    if (e->call >= 0)
        call_bar(e);
    else if (bar > 0 && (!TM_PATIENT(e) || !(bar & 1u)) && --e->call_bars <= 0 && !in_drop) {     /* PATIENCE: half as often */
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
        if ((i == TM_CALL_CRYING || i == TM_CALL_BBS) && !e->cast_free && e->mute[TM_V_BLEEP] == 0 && !(e->off >> TM_V_BLEEP & 1u)) {
            /* a phrase is the memory's voice, not the arranger's: it is there from its first note, whoever is cast.
             * (It came in over two seconds, and the first bar was half lost.) A mute is the player's and holds */
            if (e->vgain[TM_V_BLEEP] < 0.5f)
                e->bl.amp = 0.0f;        /* what rang unheard does not jump in with it */
            e->cast_g[TM_V_BLEEP] = e->vgain[TM_V_BLEEP] = 1.0f;
        }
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
    if ((bar & 7u) == 0u) {              /* the kick's eight bars are decided on their line, from the state as it is then: a
                                            figure that holds, not a coin a bar (the same share of bars as the coin gave) */
        float x = 2.4f * (1.0f - de), r;
        uint32_t k;
        e->k_half = en < 0.3f && tm_rndf(e) < 0.5f;      /* half time when the energy is low */
        r = tm_rndf(e);
        e->k_drop = r < 0.07f * x ? 0xAAu : r < 0.25f * x ? 0x88u : r < 0.61f * x ? 0x80u : 0u;   /* every other bar, the 4th and 8th, the 8th */
        k = tm_rnd(e) % 5u;              /* the beat that falls out: mostly the 4, sometimes the 2, rarely the 3 */
        e->k_beat = k < 2u ? 0x8u : k < 4u ? 0x2u : 0x4u;
        if (TM_PATIENT(e)) {             /* PATIENCE: no half time, and a beat falls out only of the eighth bar, rarely */
            e->k_half = 0;
            e->k_drop = e->k_drop && r < 0.61f * x * (1.0f - pat_of(e)) ? 0x80u : 0u;
        }
    }
    if (((e->k_held && e->call != TM_CALL_WHY && bar >= 4u) || (!in_drop && !quiet)) && e->mute[TM_V_KICK] == 0) {
        e->bar_mask = 0xF;
        if (e->k_held)
            ;                            /* the hand's kick: as BEAT has it, every bar */
        else if (e->k_half)
            e->bar_mask = 0x5;
        else if (e->k_drop >> (bar & 7u) & 1u)
            e->bar_mask &= ~(int)e->k_beat;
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

    /* hats: a kept pattern read against the bar's odds (off-beats by density, thinner once it has settled; the 16ths
     * between by density, the wall, the heat and the tension). It is the section's own (a 32-bar phrase's without the
     * arranger) and is made again only on an 8-bar line; on every other 8-bar line one threshold is drawn again */
    if ((bar & 7u) == 0u) {
        if (e->cast_free ? pb == 0 : e->h_made != e->sec_n) {
            hats_make(e);
            e->h_made = e->sec_n;
        } else
            hats_one(e);
    }
    {
        float p = (0.20f + 0.65f * de) * (1.0f - 0.55f * e->settle) + 0.15f * fresh, a = de > 0.55f ? 0.25f * p : 0.0f;
        float b = tm_clamp(0.55f * de * (1.0f - 0.4f * e->settle) + 0.6f * e->wall + 0.5f * e->heat + 0.3f * e->tens, 0.0f, 1.0f);
        e->h_odd[0] = p;
        e->h_odd[1] = a + b - a * b;     /* the 16th after an off-beat: either reason will do */
        e->h_odd[2] = b;
    }
    e->h_bar = (uint8_t)(bar & 3u);
    e->h_flag = (uint8_t)((!quiet && e->mute[TM_V_HATS] == 0 ? 1u : 0u) | (e->rise_to > 0.9f ? 2u : 0u) | (tm_rndf(e) < 0.15f ? 4u : 0u));
    e->h_dust = e->dust[TM_V_HATS] > 0 ? (uint16_t)(tm_rnd(e) & tm_rnd(e) & 0xFFFFu) : 0;
    hat_sets(e);
    /* the itch takes steps away one by one: only steps the pattern has, never more than half of the bar's, and at that
     * it gives one back (so the holes move, and the hats do not leave) */
    if (e->itch < 0.02f)
        e->hat_erode = 0;
    else if (tm_rndf(e) < 0.35f * e->itch) {
        uint32_t in = e->hat_erode & e->h_set, out = e->h_set & ~e->hat_erode;
        if (out && (bits(in) + 1) * 2 <= bits(e->h_set))
            e->hat_erode |= nth_bit(out, (int)(tm_rnd(e) % (uint32_t)bits(out)));
        else if (in)
            e->hat_erode &= ~nth_bit(in, (int)(tm_rnd(e) % (uint32_t)bits(in)));
    }
    hat_fill(e);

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
            if (e->mo_bar == 1) {
                if (e->vgain[TM_V_BLEEP] > TM_HEARD)     /* it changes only while it is heard: what comes back is what left */
                    mo_vary(e);
            } else if (e->cast_g[TM_V_CHORD] > 0.3f && e->mute[TM_V_CHORD] == 0 && !e->cast_free && e->chord_step < 0)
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
    if (i == 1 || i == 2) {              /* the hats' and the stab's: HEAT makes them likelier, by up to half (never the kick's: a
                                            ratcheted kick feeds the rage; never from 0: none stays none) */
        float h = mac_of(e->par[TM_P_HEAT]);
        if (h != 0.0f || e->tens > 0.0f)     /* and the tension, up to twice */
            v = tm_clamp(v * (1.0f + 0.5f * h) * (1.0f + e->tens), 0.0f, 1.0f);
    }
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
        if (!e->swap && e->hand_drop != 1)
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
    tm_line *ln[3];
    if (!e->dl.buf)
        return;
    if (n > (uint32_t)e->d_max) n = (uint32_t)e->d_max;
    if (n < 2u) n = 2u;
    ln[0] = &e->dl; ln[1] = &e->dr; ln[2] = &e->gd;
    for (k = 0; k < 3u; k++) {
        tm_line *l = ln[k];
        if (k == 2u) {                   /* GHOST's echo: 3/16 whatever TIME says, its two all-passes inside the loop */
            uint32_t t = (uint32_t)(1.5f * e->step_len * (1.0f + 0.04f * e->itch) + 0.5f), g = e->ga[0].len + e->ga[1].len;
            n = t > g + 2u ? t - g : 2u;     /* compared before it is taken away: a 3/16 shorter than the all-passes wrapped */
            if (n > (uint32_t)e->d_max) n = (uint32_t)e->d_max;
            if (!l->buf) break;
        }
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
static void anchor_land(tm_engine *e);
static void par_apply(tm_engine *e, int p);
static void par_put(tm_engine *e, int p, float v, int how);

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
    case TM_P_BEAT: case TM_P_HITS_KICK: case TM_P_RAT_KICK: case TM_P_DRIVE: case TM_P_SWING: case TM_P_DROPS: case TM_P_PATIENCE: return 4;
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
            if (v != e->par[p])
                par_put(e, p, v, 0);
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
            if (e->par[p] != e->x_to[p])
                par_put(e, p, e->x_to[p], 0);
        }
    x_end(e);
}
/* BEAT: where the kick may fall in a bar (0: on the four beats) */
static const uint16_t BEAT[4] = { 0, 0x0101, 0x4949, 0x5555 };       /* FOUR, HALF (1 and 3), DEMBOW (3-3-2 twice), WALL (8ths) */
static void step_tick(tm_engine *e)
{
    int live = !e->quiet && e->call < 0 && e->brk_to < 0.5f;     /* added hits keep out of breaks and memories */
    int s = (int)(e->step % 16u), i, tender, bm;
    float sw, sc = lv(e, TM_P_SCRUNCH), ju = e->par[TM_P_JUICE];
    /* SCRUNCH (Evan, 2026-12-12: "the juiciest scrunchiest track ever"): the knobs as they stand, and the squelch opens */
    e->sq_on = sc > 0.0f || ju > 0.0f;
    if (e->sq_on) {
        /* it grows the whole way (Evan, 2026-12-14: "0-70 on scrunch = no noticable impact, and then suddenly it sounds
         * bad"): the fold began only where its gain drove the middle past full scale, some 0.78 on the knob. Now a drive
         * warms it from the first detent, the fold comes in under it from 0.15 and is all of it at 1, the crush is
         * held to four samples */
        e->sq_g = 1.0f + 22.0f * sc;                     /* the fold: how far over itself the middle is folded */
        e->sq_out = 1.0f / e->sq_g + 0.3f * sc;          /* small, it is the same level; full, the folds come out in front */
        e->sq_dr = 1.0f + 6.0f * sc;                     /* the drive: a soft clip that is there before the fold */
        e->sq_m = sc < 0.15f ? 0.0f : (sc - 0.15f) * (1.0f / 0.85f);
        e->sq_m *= e->sq_m * (3.0f - 2.0f * e->sq_m);    /* in smoothly */
        e->sq_n = 1 + (int)(3.0f * sc * sc);             /* the crush: a sample held for up to four */
        e->sq_gb = 3.14159f * 13000.0f * tm_exp2(-4.6f * ju) / e->sr;   /* the squelch shut: 13 kHz .. 540 Hz */
        e->sq_k = 31.0f * ju;                            /* how far it opens: up to five octaves */
        e->sq_q = 2.0f - 1.72f * ju;                     /* and how hard it rings */
        e->sq_dec = tm_fall(e, 0.03f * tm_exp2(4.0f * (1.0f - e->par[TM_P_SNAP])));      /* half a second .. 30 ms */
        e->sq_env = (s & 3) == 0 ? 1.0f : (s & 1) ? 0.55f : 0.75f;
    }
    if (s == 0 && e->anchor)             /* before the cut: an anchor on the one a set lands on is refused, not folded into it */
        anchor_land(e);
    if (s == 0 && e->swap) {             /* the staged set lands on the one */
        swap_land(e);
        if (e->call != TM_CALL_WHY && e->dark == 0)      /* over the one kick, or in the dark, it lands without THE WALL */
            e->relief = 5;
    }
    if (e->x_on)
        x_walk(e, s);
    e->k_show = BEAT[(int)(e->par[TM_P_BEAT] * 3.999f)];    /* read at every step: a turn lands on the next hit */
    e->k_live = (uint16_t)((e->k_show ? e->k_show : 0x1111) ^ (e->k_held ? 0u : e->rot));
    if (s == 0)
        e->gv_swn = e->gv_sw;            /* PATIENCE's pocket, for the whole of this bar (0 without it) */
    sw = 0.3f * e->par[TM_P_SWING];
    if (e->gv_swn != 0.0f)
        sw = 0.3f * tm_clamp(e->par[TM_P_SWING] + e->gv_swn, -0.15f, 1.0f);
    e->step_now = e->step_len * (s & 2 ? 1.0f - sw : 1.0f + sw);   /* the off-beat 8th comes late; the beat stays */
    e->step_now *= 1.0f + 0.04f * e->itch;      /* the itch drags the whole clock (hands no longer hurry it: the echo lost the beat) */
    if (!(s & 1))
        e->p_gate = 1.0f;                /* the pad's gate opens on every 8th */
    if (s == 0) {
        echo_fit(e);                     /* and the echo is dragged with it, a bar at a time */
        bar_start(e, e->step / 16u);
        e->gate_to = e->hush && !e->k_held ? 0.0f : 1.0f;     /* it lost it: a bar of nothing at all (not under a hand) */
    }
    tender = e->hush || e->ten > 0;
    /* the hole: the last beat of a break is nothing at all */
    if (s == 12 && e->brk_to > 0.5f && e->rise_to > 0.9f && !e->quiet && !e->k_held)
        e->gate_to = 0.0f;
    if (e->relief) {                /* a hand broke the itch: the floor slams back */
        int why = e->relief;
        e->relief = 0;
        e->wall = 1.0f;
        crash(e);
        clang_play(e, 0.12f);
        stab_wall(e);
        stab_bar(e, e->step / 16u);
        tm_emit(e, TM_EV_WALL, why, 0);
    }
    /* a hand holds the kick out (tm_drop, a level): only the kick and what needs it (the clap). The sub, the roll and the
     * unz go on, and it is no break: nothing swells, the tension stands. Sixteen bars at the most, then it is back by
     * itself and the hand must let go before it can take it again */
    bm = e->bar_mask;
    if (e->hand_drop == 1) {
        if (e->drop_steps >= 256u)
            e->hand_drop = 2;
        else {
            if (!e->drop_steps)
                tm_emit(e, TM_EV_DROP, 0, 1);
            e->drop_steps++;
            bm = 0;
        }
    }
    if (e->swap || (e->hand_drop == 1 && e->k_late > 0.0f))      /* no kick of any sort in the fill, or under the hand */
        e->k_late = 0.0f;
    else if (e->k_late > 0.0f) {         /* the kick the itch held back */
        kick_trigger(e, e->k_late, s);
        e->k_late = 0.0f;
    } else if ((e->k_live >> s & 1u) && (bm >> (s >> 2) & 1)) {
        float vel = (s & 3) && e->wall < 0.9f ? 0.72f :     /* off the beat (dembow, the wall) a kick is lighter */
                    e->gate < 0.5f || e->wall > 0.9f ? 1.0f : 0.75f + 0.25f * e->state[TM_ENERGY];
        /* the itch rots the floor too: a kick comes a 16th late. Never not at all: the floor limps, it does not leave */
        if (e->itch > 0.45f && s != 0 && e->wall < 0.45f && tm_rndf(e) < 0.35f * (e->itch - 0.45f)) {
            e->k_late = 0.8f * vel;
#ifdef TM_HOST_TAPS
            e->k_itch[1]++;
#endif
        } else if (s == 0 || e->wall > 0.45f || !hit_less(e, TM_P_HITS_KICK)) {      /* the one always lands */
            if (e->hunger >= 2 && e->wall < 0.5f) {      /* the longer it was gone, the harder it lands, and it is held against you */
                e->wall = e->hunger >= 8 ? 1.0f : 0.125f * (float)e->hunger;
                if (e->hunger >= 4)
                    crash(e);
                e->rage += 0.02f * (float)e->hunger * e->par[TM_P_TEMPER];
            }
            e->hunger = 0;
            if (e->drop_steps) {         /* a hand had held it out: it comes back with the weight of the bars it was gone
                                            (under two it is simply there again; from two the wall rises; from four, THE WALL) */
                int gone = (int)(e->drop_steps >> 4);
                float w = gone >= 4 ? 1.0f : gone >= 2 ? 0.25f * (float)gone : 0.0f;
                e->drop_steps = 0;
                if (w > e->wall)
                    e->wall = w;
                if (gone >= 4) {
                    crash(e);
                    stab_wall(e);
                    stab_bar(e, e->step / 16u);
                }
                tm_emit(e, TM_EV_WALL, 7, gone >= 4 ? 0 : gone >= 2 ? 2 : 1);
            }
            kick_trigger(e, vel, s);
            rat_arm(e, 0, s);
        }
    } else if (s == e->ghost_step && e->hand_drop != 1)
        kick_trigger(e, 0.42f, s);
    else if (e->heat > 0.5f && (s & 3) == 2 && tm_rndf(e) < 0.5f * (e->heat - 0.5f) && bm)
        kick_trigger(e, 0.5f, s);        /* hot: it stumbles over itself */
    else if ((s & 3) && live && bm && e->mute[TM_V_KICK] == 0 && hit_more(e, TM_P_HITS_KICK, s & 1 ? 0.25f : 0.4f))
        kick_trigger(e, 0.6f, s);
    /* the kick's children: ticks first, then small kicks between the kicks, more of them the angrier it is */
    if ((e->eco >> s & 1u) && !(e->k_live >> s & 1u) && live && !tender && !e->swap && tm_rndf(e) < e->rage - 0.15f) {
        if ((s & 1) && e->rage > 0.5f && bm && e->mute[TM_V_KICK] == 0)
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
    if ((s == 4 || s == 12) && (e->clap_on || e->wall > 0.25f) && bm && e->par[TM_P_CLAP] > 0.0f && e->mute[TM_V_KICK] == 0)
        clap_play(e);
    if (e->par[TM_P_STAB] > 0.0f && !e->quiet && !tender && e->mute[TM_V_CHORD] == 0
        && ((e->st_mask >> s & 1u) ? !(e->st_half >> s & 1u) && !hit_less(e, TM_P_HITS_STAB) : live && hit_more(e, TM_P_HITS_STAB, 0.5f))) {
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
    } else if ((e->unz_mask >> s & 1u) && e->top_g > TM_HEARD) {    /* the unz has the off-beat only while its fader is up:
                                                                         shut (a FOUNDATION), the hats play it */
        if (!hit_less(e, TM_P_HITS_HATS))
            unz_play(e, s);
    } else if ((e->hat_mask >> s & 1u) ? !hit_less(e, TM_P_HITS_HATS)
                                : live && e->mute[TM_V_HATS] == 0 && hit_more(e, TM_P_HITS_HATS, 0.7f)) {
        hat_play(e, (e->hat_open >> s & 1u) ? 1 : (s & 3) == 2 ? 2 : 0);
        if (!(e->hat_open >> s & 1u))
            rat_arm(e, 1, s);
    }
    if (e->tk_on && !e->tk_free && e->mute[TM_V_TICK] == 0 && e->call != TM_CALL_WHY
        && ((tick_steps(e) >> s & 1u) || (e->dust[TM_V_TICK] > 0 && !(s & 1))))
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
                /* over G, C and E the motif moves with the sub, by places in the corridor (it has no F, E flat or B flat:
                 * a shift in semitones would put E flat against the chord's E over C). Its cells are 3..9: they stay 1..11 */
                int c = e->mo_note[i] + ROOT_PLACE[root_ix(e)];
                if (e->mo_bar == 1)
                    bleep_play(e, CELL_NOTE[c], 0);
                else if (e->chord_step != e->mo_step[0] && i >= e->mo_n - 2)
                    bleep_play(e, CELL_NOTE[c] - 12, 0);   /* no chord to answer: its own last two notes, an octave down */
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

/* tan(pi f / sr) for a zero-delay filter's corner, f held under 0.43 of the sample rate */
static float zdf_g(const tm_engine *e, float f)
{
    float x = 3.14159265f * f / e->sr, x2;
    if (x > 1.35f)
        x = 1.35f;
    x2 = x * x;
    return x * (15.0f - x2) / (15.0f - 6.0f * x2);
}

/* the hats' knobs as the audio reads them, every control tick.
 *   TUNE  the band's low corner, 2.2 to 11.5 kHz (5 kHz in the middle), and the metal's six squares with it
 *   TONE  a low-pass on the band 3.5 times the corner in the middle, closing under it to just over the corner (dark: a
 *         narrow "tsk") and opening over it; over the middle the low corner climbs an octave and a fifth too (to 13 kHz at
 *         the most); the highs over
 *         1.6 times the corner tilt from 4.5 dB down to 4.5 dB up (fizzing); the whole held near one loudness
 *   AIR   the low corner's resonance: a soft slope (Q 0.11), a peak (1.2 in the middle), a whistling ring (13.6), its
 *         loudness held
 *   GRIT  after the band's high-pass: it is held at a rate that falls the whole way (from 20 kHz just off 0, 12 kHz a
 *         quarter of the way, 9.6 in the middle, 6.7 at the end, a little higher with TUNE up) and crushed in steps the
 *         size of the band's own level (1/32 of it, coarser and coarser to one step at the end); past a third a comb
 *         rings in it, its teeth 2.3 kHz apart in the middle and moved by TUNE, its feedback 0.21 in the middle to 0.92
 *         at the end: lo-fi, then metal. What the hold throws under the band goes through a high-pass of its own, at the
 *         band's corner sinking with GRIT (1.2 octaves at the end, the crunch let in) and resonant as AIR has it; TONE's
 *         low-pass comes after, so TUNE, TONE and AIR still shape a crushed hat
 *   WIDTH the hats 0.66 ms ago in the side, the unz's too (none at 0, -10 dB under the middle in the middle, 5 dB a
 *         quarter, 4.6 dB over the middle at 1: it cancels in mono), and over the middle each hit leans its own way */
static void hats_coef(tm_engine *e)
{
    static const float R808[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };   /* the 808's six squares */
    const float *q = e->vp[TM_V_HATS];
    float m = tm_exp2(2.4f * (q[TM_VP_TUNE] - 0.5f)), t = q[TM_VP_TONE], fc = 5000.0f * m, g, Q, k, f, w, gr, gh, n, r;
    int i;
    Q = 1.2f * tm_exp2(7.0f * (dp(e, TM_V_HATS, 3) - 0.5f));    /* AIR */
    k = 1.0f / Q;
    g = t > 0.5f ? fc * tm_exp2(2.4f * (t - 0.5f)) : fc;
    w = g > 13000.0f && g > fc ? (fc > 13000.0f ? fc : 13000.0f) : g;    /* the climb stops at 13 kHz: a band above it is gone */
    g = zdf_g(e, w);
    e->h_k = k;
    e->h_a1 = 1.0f / (1.0f + g * (g + k));
    e->h_a2 = g * e->h_a1;
    e->h_a3 = g * e->h_a2;
    g = zdf_g(e, w * tm_exp2(-1.2f * dp(e, TM_V_HATS, 0)));
    e->h_c1 = 1.0f / (1.0f + g * (g + k));           /* GRIT's own high-pass: the band's, resonant as AIR has it, sinking with GRIT */
    e->h_c2 = g * e->h_c1;
    e->h_c3 = g * e->h_c2;
    g = zdf_g(e, fc * (t < 0.5f ? tm_exp2(0.1f + 3.4f * t) : tm_exp2(1.8f + 6.0f * (t - 0.5f))));     /* the low-pass, Butterworth */
    e->h_b1 = 1.0f / (1.0f + g * (g + 1.41421356f));
    e->h_b2 = g * e->h_b1;
    e->h_b3 = g * e->h_b2;
    f = 8000.0f * m / e->sr;                                      /* the fizz's split, 1.6 times the corner */
    if (f > 0.45f)
        f = 0.45f;
    e->h_tc = 1.0f - tm_exp2(-9.0647f * f);
    gh = tm_exp2(3.0f * (t - 0.5f));
    n = 0.3f + 0.7f * gh * gh;           /* a band of noise has some 0.3 of its power under the split */
    r = 0.5f * (1.0f + n);
    for (i = 0; i < 6; i++)              /* sqrt(n), by Newton (n is 0.3 .. 6) */
        r = 0.5f * (r + n / r);
    n = 1.0f + 0.35f * Q;                /* and the resonance's: its peak adds some Q times a third of the band's power */
    f = 0.5f * (1.0f + n);
    for (i = 0; i < 5; i++)
        f = 0.5f * (f + n / f);
    e->h_gl = 1.2f / (r * f);            /* 1.2: the middle as loud as without the resonance's share */
    e->h_gh = gh * e->h_gl;
    gr = dp(e, TM_V_HATS, 0);            /* GRIT: the hold falls from 20 kHz to 6.7 (by TUNE too), the crush coarsens, the comb grows over the
                                            last two thirds, and what they throw under the band is let in further down as it grows */
    e->h_gstep = 0.93f * tm_exp2(-1.0f - 2.2f * gr + 0.6f * (q[TM_VP_TUNE] - 0.5f));
    if (e->h_gstep > 1.0f)
        e->h_gstep = 1.0f;
    f = gr > 0.35f ? (gr - 0.35f) * (1.0f / 0.65f) : 0.0f;
    e->h_gfb = 0.92f * f;                /* the comb's feedback: 0.21 in the middle, 0.57 at three quarters, 0.92 at the end */
    n = 1.0f - e->h_gfb * e->h_gfb;      /* and its loudness held: sqrt(1 - fb^2) */
    r = 0.5f * (1.0f + n);
    for (i = 0; i < 6; i++)
        r = 0.5f * (r + n / r);
    e->h_gcn = r;
    e->h_gd = (uint32_t)tm_clamp(19.0f / m + 0.5f, 6.0f, 60.0f);    /* its teeth 2.3 kHz apart in the middle, moved by TUNE */
    e->h_crush = gr < 0.005f ? 0.0f : tm_exp2(-5.0f + 5.0f * gr);     /* a step of the crush against the band's level: 1/32 to 1 */
    w = dp(e, TM_V_HATS, 1);
    e->h_side = w < 0.02f ? 0.0f : 0.3f * tm_exp2(5.0f * (w - 0.5f)) * (w < 0.1f ? (w - 0.02f) * 12.5f : 1.0f);
    if (pat_of(e) > 0.0f && w < 0.5f + 0.4f * pat_of(e))
        w = 0.5f + 0.4f * pat_of(e);     /* PATIENCE: each hat leans its own way (a hand's WIDTH past it is the hand's); the side is WIDTH's alone */
    e->h_pan = w > 0.5f ? 0.5f * (w - 0.5f) : 0.0f;
    for (i = 0; i < 6; i++)
        e->h_minc[i] = tm_inc(R808[i] * m * e->hz2inc);
    e->h_mg = tm_exp2(-1.2f * (q[TM_VP_TUNE] - 0.5f));       /* 1 / sqrt(m) */
    e->gv_hc[0] = 0.58f + 0.4f * (q[TM_VP_TUNE] - 0.5f);     /* PATIENCE's side: the hats' two corners from before their band */
    e->gv_hc[1] = tm_clamp(e->gv_hc[0] * tm_exp2(2.0f * (dp(e, TM_V_HATS, 3) - 0.5f)), 0.05f, 0.95f);
}

/* one sample through a hats band (the hats' or the unz's): the zero-delay high-pass at TUNE, resonant by AIR; GRIT (held at
 * its rate, crushed in steps the size of the band's own level, and over a third of the knob a comb rings in it, its teeth
 * where TUNE puts them); then TONE's low-pass and its fizz, so TONE and TUNE still shape a crushed hat */
static inline float hgrit(tm_engine *e, tm_hband *b, float x)
{
    b->glv += 0.01f * ((x < 0.0f ? -x : x) - b->glv);
    b->gph += e->h_gstep;
    if (b->gph >= 1.0f) {
        float st = 2.5f * e->h_crush * b->glv + 1e-9f, c = tm_clamp(x / st, -30000.0f, 30000.0f);
        b->gph -= 1.0f;
        b->gx = ((float)(int32_t)(c + 30000.0f) - 30000.0f + 0.5f) * st;     /* the steps' middles: no 0 to fall into */
    }
    x = b->gx;
    if (e->h_gfb > 0.0f) {
        float y = x - e->h_gfb * b->cb[(e->t - e->h_gd) & 63u];
        b->cb[e->t & 63u] = y;
        x = y * e->h_gcn;
    }
    {                                    /* and what it threw under the band goes: a high-pass of its own (see hats_coef) */
        float w1, w2, w3 = x - b->q2;
        w1 = e->h_c1 * b->q1 + e->h_c2 * w3;
        w2 = b->q2 + e->h_c2 * b->q1 + e->h_c3 * w3;
        b->q1 = 2.0f * w1 - b->q1;
        b->q2 = 2.0f * w2 - b->q2;
        x -= e->h_k * w1 + w2;
    }
    return x;
}

static inline float hband(tm_engine *e, tm_hband *b, float x)
{
    float v1, v2, v3;
    v3 = x - b->s2;                      /* the band's high-pass at TUNE, resonant by AIR */
    v1 = e->h_a1 * b->s1 + e->h_a2 * v3;
    v2 = b->s2 + e->h_a2 * b->s1 + e->h_a3 * v3;
    b->s1 = 2.0f * v1 - b->s1;
    b->s2 = 2.0f * v2 - b->s2;
    x -= e->h_k * v1 + v2;
    if (e->h_crush > 0.0f)
        x = hgrit(e, b, x);
    v3 = x - b->l2;                      /* TONE's low-pass */
    v1 = e->h_b1 * b->l1 + e->h_b2 * v3;
    v2 = b->l2 + e->h_b2 * b->l1 + e->h_b3 * v3;
    b->l1 = 2.0f * v1 - b->l1;
    b->l2 = 2.0f * v2 - b->l2;
    x = v2;
    b->tl += e->h_tc * (x - b->tl);      /* and its fizz over the split */
    return e->h_gl * b->tl + e->h_gh * (x - b->tl);
}

static void hband_rest(tm_hband *b)      /* a strike has died: the band rests at 0 */
{
    int j;
    b->s1 = b->s2 = b->l1 = b->l2 = b->tl = b->gx = b->glv = b->q1 = b->q2 = 0.0f;
    for (j = 0; j < 32; j++)
        b->dl[j] = 0.0f;
    for (j = 0; j < 64; j++)
        b->cb[j] = 0.0f;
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
        flush(&e->mf_s1[i]); flush(&e->mf_s2[i]);
    }
    for (i = 0; i < 4; i++)
        flush(&e->rv_lp[i]);
    flush(&e->bl.lo); flush(&e->bl.band);
    flush(&e->hb.q1); flush(&e->hb.q2); flush(&e->zb.q1); flush(&e->zb.q2);
    flush(&e->hb.s1); flush(&e->hb.s2); flush(&e->hb.l1); flush(&e->hb.l2); flush(&e->hb.tl);
    flush(&e->zb.s1); flush(&e->zb.s2); flush(&e->zb.l1); flush(&e->zb.l2); flush(&e->zb.tl);

    /* the arc: FIDGET for the first eighth, SETTLE, and THE ITCH over the last eighth; it holds a sixteenth more, or until a touch */
    if (e->since < 0xFFFFFFF0u && e->run)
        e->since++;
    e->run_g += ((e->run ? 1.0f : 0.0f) - e->run_g) * 0.01f;
    base = e->arc_ticks ? (float)e->arc_ticks : 25.0f * 60.0f * e->ctrl_rate;
    a = (float)e->since / base;
    if (e->arc_ticks && a >= 1.0f + TM_ITCH_HOLD) {  /* nobody came: it gives up, and settles all over again */
        e->since = (uint32_t)(0.125f * base);
        a = 0.125f;
        e->gave = TM_PATIENT(e) ? 2 : 1;     /* b of TM_EV_PHASE: 1 it goes dark, 2 (PATIENCE) it only settles */
        if (!TM_PATIENT(e)) {            /* PATIENCE: it settles again without the dark */
            e->dark = 8;                 /* and it goes dark for eight bars first */
            tm_emit(e, TM_EV_DROP, 8, 2);    /* a break like any other to whoever reads the marks (b 2: the dark) */
        }
    }
    itch_to = e->arc_ticks ? tm_clamp((a - TM_ITCH_FROM) * (1.0f / (1.0f - TM_ITCH_FROM)), 0.0f, 1.0f) : 0.0f;
    if (pat_of(e) > 0.0f)
        itch_to *= 1.0f - pat_of(e);     /* PATIENCE: the itch is a fifth of itself at 0.8 (the tempo drags a fifth as far) */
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

    wx_tick(e);                          /* the weather: every knob that has any, as it is read from here on */
    /* the voices' knobs, each with its modulator on the one it points at */
    for (i = 0; i < TM_NV; i++) {
        const float *q = &e->par[TM_PV(i, 0)];
        float m = 0.0f, q4[4];           /* its four as they are now: the knob and its weather */
        int tg = (int)(q[TM_VP_TARGET] * 6.999f);     /* tune, env, tone, level, the master filter, its echo send, its cavern send */
        float ve, vc;
        for (k = 0; k < 4; k++)
            q4[k] = lv(e, TM_PV(i, k));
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
            e->vp[i][k] = k == tg && m != 0.0f ? tm_clamp(q4[k] + m, 0.0f, 1.0f) : q4[k];
        if (tg == 4)
            fmod += m;
        ve = tm_clamp(lv(e, TM_P_ECHO + i) + (tg == 5 ? m : 0.0f), 0.0f, 1.0f);
        vc = tm_clamp(lv(e, TM_P_CAVE + i) + (tg == 6 ? m : 0.0f), 0.0f, 1.0f);
        e->sg_e[i] += (4.0f * ve * ve - e->sg_e[i]) * 0.05f;
        e->sg_c[i] += (4.0f * vc * vc - e->sg_c[i]) * 0.05f;
    }
    {   /* GRAVITY's heavy half shuts the master low-pass a little: from the open middle down (6 kHz at the most), and never
         * while the hand has the knob on its high-pass side, which begins past 0.50 (mf_hp: 51 is a high-pass already).
         * The high-pass half is no macro's: it clicks as it crosses */
        float g = mac_of(e->par[TM_P_GRAVITY]), u = g > 0.0f && e->par[TM_P_FILTER] <= 0.5f ? 0.10f * g : 0.0f;
        if (fmod != 0.0f || u != 0.0f || e->mf_mod) {    /* and the modulators that point at the master filter sweep it */
            float f = e->par[TM_P_FILTER];
            e->mf_mod = fmod != 0.0f || u != 0.0f;
            if (u != 0.0f)
                f = (f < 0.5f ? f : 0.5f) - u;
            e->mf_v = tm_clamp(f + fmod, 0.0f, 1.0f);
            e->mf_g_to = mf_coef(e, e->mf_v);
        }
    }
    e->s_tune += (vp_step(e->vp[TM_V_SUB][TM_VP_TUNE], 1) - e->s_tune) * 0.004f;
    matter_ctrl(e, 1);                   /* MATTER reads its knobs while it rings */
    e->s_harm = tm_exp2(4.0f * (e->vp[TM_V_SUB][TM_VP_TONE] - 0.5f));
    e->s_fold = e->vp[TM_V_SUB][TM_VP_TONE];
    e->s_kind = vkind(e, TM_V_SUB);
    e->s_wob_inc = (uint32_t)(4294967296.0f * 1.5f / (4.0f * e->step_len));       /* three to every two beats */
    e->duck_d = 1.0f - 1.0f / (0.15f * tm_exp2(4.0f * (e->vp[TM_V_SUB][TM_VP_ENV] - 0.5f)) * e->sr);
    e->gv_sg = 1.0f;
    if (pat_of(e) > 0.0f) {              /* PATIENCE: how slowly the sub swells back after the kick walks; the shape moves, and the
                                            level gives back what a slower swell takes, so the bottom stays where it is */
        e->duck_d = fall_by(e, e->duck_d, gv_len(e, 2, 1.0f));
        e->gv_sg = gv_len(e, 2, GV_SG);
    }
    e->p_tune += (vp_step(e->vp[TM_V_PAD][TM_VP_TUNE], 0) - e->p_tune) * 0.004f;
    e->p_tone = tm_exp2(3.0f * (e->vp[TM_V_PAD][TM_VP_TONE] - 0.5f));
    e->p_idx = tm_exp2(4.0f * (e->vp[TM_V_PAD][TM_VP_TONE] - 0.5f));
    e->p_att = tm_exp2(-4.0f * (e->vp[TM_V_PAD][TM_VP_ENV] - 0.5f));
    e->p_kd = vkind(e, TM_V_PAD);
    e->p_gdep = e->run ? tm_clamp(1.0f - 2.0f * e->vp[TM_V_PAD][TM_VP_ENV], 0.0f, 1.0f) : 0.0f;      /* ENV under the middle chops the pad to the 8ths */
    e->p_gd = 1.0f - 1.0f / ((0.05f + 0.5f * e->vp[TM_V_PAD][TM_VP_ENV]) * e->sr);
    hats_coef(e);
    {   /* the voices' own knobs that the audio reads as it goes */
        float at = 0.02f * tm_exp2(12.14f * dp(e, TM_V_PAD, 0)), r = 0.05f * tm_exp2(11.23f * dp(e, TM_V_PAD, 1));
        e->p_up = 1.0f / (at * e->ctrl_rate);     /* ATTACK 20 ms .. 90 s */
        e->p_dn = 1.0f / (r * e->ctrl_rate);     /* RELEASE 50 ms .. two minutes */
        e->p_drift = 4.0f * tm_exp2(4.0f * (dp(e, TM_V_PAD, 2) - 0.5f));
        e->p_spr = tm_exp2(3.0f * (dp(e, TM_V_PAD, 2) - 0.5f));
        e->p_ft = (int)(dp(e, TM_V_PAD, 3) * 3.999f);
        e->s_glide = 0.004f * tm_exp2(6.0f * (0.5f - dp(e, TM_V_SUB, 0)));
        e->s_drv = dp(e, TM_V_SUB, 1);
        e->s_body = 0.5f * tm_clamp(dp(e, TM_V_SUB, 2) - 0.5f, 0.0f, 0.5f);     /* BODY: past the middle a second harmonic of its own */
        e->s_harm *= tm_exp2(3.0f * (dp(e, TM_V_SUB, 2) - 0.5f));
        e->s_duck = tm_clamp(1.8f * dp(e, TM_V_SUB, 3), 0.0f, 1.0f);
        e->bl_nz = e->call >= 0 ? 0.0f : dp(e, TM_V_BLEEP, 3);       /* NOISE plays live, so it reached a CALL's phrase: not while a memory speaks */
    }

    for (i = 0; i < TM_NV; i++) {
        float to, pad_r = 1.0f;
        if (e->off >> i & 1u)            /* a hand holds it out */
            e->mute[i] = 2;
        to = e->mute[i] > 0 ? 0.0f : 1.0f;
        if (i >= TM_V_PAD) {             /* the arranger: in over some four bars, out over two; a memory, the tender bars and a key have it in */
            /* THE WALL has hats whoever is cast: in within a fifth of a second for the wall's bars, with no cast bit, no
             * event and no rest, and out again in the arranger's own time */
            int wallh = i == TM_V_HATS && e->wall > 0.25f && !e->cast_free;
            int all = e->cast_free || e->dust[i] > 0 || wallh
                      || ((e->hush || e->ten > 0) && (i == TM_V_CHORD || i == TM_V_BLEEP)) || (e->call >= 0 && i == TM_V_BLEEP);
            float aim = all ? 1.0f : e->ar_to[i], d = wallh ? 0.004f : all ? 0.0004f : e->ar_inc[i];   /* what the tender bars and a CALL play comes in over two seconds */
            float cg, th = 0.0f;
            if (!e->run && !e->cast_free)
                ;                        /* stopped: the arrangement waits where it is */
            else if (e->cast_free)
                e->cast_g[i] = 1.0f;
            else if (e->cast_g[i] < aim)
                e->cast_g[i] = e->cast_g[i] + d < aim ? e->cast_g[i] + d : aim;
            else if (e->cast_g[i] > aim)
                e->cast_g[i] = e->cast_g[i] - d > aim ? e->cast_g[i] - d : aim;
            /* the shape of an entrance or an exit: how much of it is still to come (1 at an entrance's first bar and at
             * an exit's last). Whatever forces the voice in has none: a CALL's first notes are not thinned, and a voice a hand
             * holds (tm_keep) is not thinned on through an entrance the arranger had begun */
            if (all || e->cast_free || e->keep[i] > 0)
                e->shape[i] = 0;
            else if (e->shape[i] > 0) {
                th = aim > 0.0f ? 1.0f - e->cast_g[i] / aim : 0.0f;
                if (th <= 0.0f)
                    e->shape[i] = 0;
            } else if (e->shape[i] < 0) {
                th = e->g0[i] > 0.0f ? 1.0f - e->cast_g[i] / e->g0[i] : 1.0f;
                if (e->cast_g[i] <= 0.0f || aim > 0.0f)
                    e->shape[i] = 0;
            }
            e->thin[i] = e->shape[i] ? tm_clamp(th, 0.0f, 1.0f) : 0.0f;
            cg = e->cast_g[i] * e->cast_g[i];
            if (i == TM_V_PAD) {         /* the pad stays under every section: out of the cast it is a dark bed (its filter follows the
                                            fader without this floor), and in it opens. On HIGH and NOTCH a lower corner passes more:
                                            there the corner does not follow the cast, and the floor is lower */
                float fl = e->cast_free || e->p_bare || TM_PATIENT(e) ? 0.0f : e->p_ft >= 2 ? 0.2f : 0.35f;     /* PATIENCE: no bed */
                float u = e->p_ft >= 2 && fl > 0.0f ? 1.0f : cg;
                cg = fl + (1.0f - fl) * cg;
                pad_r = cg > 0.0f ? u / cg : 0.0f;       /* the filter's fader against the level's: 1 without the arranger */
            }
            to *= cg;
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
            /* a second follower, in the same time, of the fader without its floor: what the filter opens by. (Without
             * the arranger the two are one and the same number) */
            to *= pad_r;
            sc = lv > e->p_fol ? lv : e->p_fol;
            if (sc < 0.05f)
                sc = 0.05f;
            if (e->p_fol < to)
                e->p_fol = e->p_fol + e->p_up * sc < to ? e->p_fol + e->p_up * sc : to;
            else
                e->p_fol = e->p_fol - e->p_dn * sc > to ? e->p_fol - e->p_dn * sc : to;
            e->p_sw = lv > 0.0f ? tm_clamp(e->p_fol / lv, 0.0f, 1.0f) : 0.0f;
        } else {
            e->vgain[i] += (to - e->vgain[i]) * 0.004f;
            if (to == 0.0f && e->vgain[i] < 1e-20f)       /* out is out: left to itself it sinks into subnormals and stays there */
                e->vgain[i] = 0.0f;
        }
    }
    {   /* the clap and the unz have a fader of their own (they rode the hats' cast: no hats cast, no clap). The section's
           part moves as a hand moves a fader, 6 dB a bar either way, so the top comes and goes with the section over a few
           bars and no bar jumps (it stepped in a fifth of a second: +19 dB in the top on a development's one, and -18 six
           bars after a wall with nothing to mark it; a straight line in gain fell 10 dB in its last bar). Under 0.02 it is
           shut. THE WALL has all of it at once, and the dark none: its last two bars build without the off-beats (they came
           back at full two bars before the wall, +16 dB in the top on no mark). The hats' mute shuts it and a memory halves
           it, quickly, as they do the hats */
        float aim = e->cast_free || e->wall > 0.25f ? 1.0f : e->dark != 0 ? 0.0f : sec_top(e), d = 0.6931f * (float)TM_CTRL / (16.0f * e->step_len), to;
        if (e->cast_free || (e->wall > 0.25f && e->top_s < aim))
            e->top_s += (aim - e->top_s) * 0.004f;
        else if (e->run && e->top_s < aim) {
            e->top_s = e->top_s < 0.02f ? 0.02f : e->top_s * (1.0f + d);
            if (e->top_s > aim)
                e->top_s = aim;
        } else if (e->run && e->top_s > aim) {
            e->top_s *= 1.0f - d;
            if (e->top_s < aim || e->top_s < 0.02f)
                e->top_s = aim;
        }
        if (e->cast_free || e->sec == TM_SEC_PEAK || e->wall > 0.25f || e->keep[TM_V_HATS] > 0 || TM_PATIENT(e))
            e->z_fill = 1.0f;            /* the unz's figure: all of it, at once, in a PEAK, at THE WALL and under a hand; else by
                                            the tension, read on a bar's line (bar_start) */
        to = e->mute[TM_V_HATS] > 0 ? 0.0f : e->top_s;
        if (e->call >= 0 && e->call != TM_CALL_WHY)
            to *= 0.5f;
        e->top_g += (to - e->top_g) * 0.004f;
        if (to == 0.0f && e->top_g < 1e-20f)
            e->top_g = 0.0f;
    }
    /* an entrance is heard in the echo before it is heard dry (the chord with its stab, the bleep, the tick: half the
     * knob more into the echo, falling to nothing as the voice arrives; the send's gain is 4v^2, so up to 12 dB ahead),
     * and the hats come airy and short: soft-edged (AIR down, no ring: AIR is the band's resonance now) and closed. An exit
     * mirrors it */
    wx_enter(e, TM_P_ECHO + TM_V_CHORD, 0.5f * e->thin[TM_V_CHORD]);
    wx_enter(e, TM_P_ECHO + TM_V_BLEEP, 0.5f * e->thin[TM_V_BLEEP]);
    wx_enter(e, TM_P_ECHO + TM_V_TICK, 0.5f * e->thin[TM_V_TICK]);
    wx_enter(e, TM_DP(TM_V_HATS, 3), -0.15f * e->thin[TM_V_HATS]);
    wx_enter(e, TM_PV(TM_V_HATS, TM_VP_ENV), -0.20f * e->thin[TM_V_HATS]);
    /* a CALL's swells: at half, as they were under the chord's level while a memory spoke; only the chord's mute reaches them */
    e->sw_g += ((e->mute[TM_V_CHORD] > 0 ? 0.0f : 0.5f) - e->sw_g) * 0.004f;
    if (e->sw_g < 1e-20f)
        e->sw_g = 0.0f;
    if (e->call == TM_CALL_WHY)          /* the sub steps back from the one kick */
        e->vgain[TM_V_SUB] += (0.25f - e->vgain[TM_V_SUB]) * 0.02f;

    e->s_hz += ((e->s_key_n > 0 ? e->s_key_hz : e->s_hz_to) - e->s_hz) * (e->s_glide > 0.0f ? e->s_glide : 0.004f);    /* GLIDE */
    if (e->s_key_n > 0)                  /* a key's note: held a beat, then home */
        e->s_key_n--;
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
    e->drive = TM_ROOM * (1.0f + 1.3f * lv(e, TM_P_DRIVE));      /* the knob's curve, here and not in par_apply: HEAT leans on it */
    e->drive_now += (e->drive * (1.0f + 0.35f * e->wall + 0.25f * e->heat + 0.6f * e->rage) - e->drive_now) * 0.01f;
    /* the world: louder in a break, in a build, and with the itch */
    e->si_lfo.ph += e->si_lfo.inc;
    e->wn_lfo.ph += e->wn_lfo.inc;
    e->si_hz = 300.0f * tm_exp2(0.5f + 0.5f * tm_sin(e->si_lfo.ph) + 0.35f * e->rise);
    e->si_lvl = e->run_g * e->par[TM_P_SIREN] * (0.5f + 2.0f * e->par[TM_P_SIREN] * e->par[TM_P_SIREN]) * (0.02f + 0.14f * e->brk + 0.05f * e->itch + 0.04f * te * te);
    e->dm_lvl = e->run_g * e->par[TM_P_DOOM] * (0.5f + 2.0f * e->par[TM_P_DOOM] * e->par[TM_P_DOOM]) * (0.025f + 0.10f * e->brk + 0.06f * e->itch + 0.14f * e->wall + 0.12f * e->rage);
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
    e->d_fb = tm_clamp(0.36f + 0.48f * lv(e, TM_P_DELAY) + 0.07f * e->settle + 0.16f * (me - 0.5f) + 0.3f * e->thr2, 0.0f, 0.90f + 0.03f * e->thr2);   /* memory: the tails grow */
    e->d_ret = 0.15f + 1.1f * lv(e, TM_P_RETURN);
    e->rv_g = tm_clamp(0.78f + 0.16f * lv(e, TM_P_REVERB) + 0.10f * (me - 0.5f), 0.5f, 0.96f);
    e->rv_send = 0.10f + 0.90f * lv(e, TM_P_REVERB);
    e->rv_damp = 0.55f - 0.25f * e->settle;
    e->rm_gain = (0.20f + 0.16f * en) * e->vgain[TM_V_KICK] * vp_lvl(lv(e, TM_P_RUMBLE), 4.0f);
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
        float tn = e->par[TM_P_ETONE];
        /* dry .. as it is .. two and a half times: over the middle it begins as the old law did (the vibes at 60 and 65 are
         * where they were, within half a dB) and bends up at the end. Four times drove the master into its ceiling some
         * ninety times as often as stage 2 (stage 3's review) */
        e->fx_wet += ((w <= 0.5f ? 2.0f * w : 1.0f + (w - 0.5f) * (1.0f + 4.0f * (w - 0.5f))) - e->fx_wet) * 0.02f;
        e->fx_dk = lv(e, TM_P_FXDUCK);
        /* dark (a dub loop that sinks into mud) .. bright (thin, a metallic ring): the middle is the machine as it was */
        e->d_damp = tn <= 0.5f ? 0.03f + 0.88f * tn : 0.47f + 0.96f * (tn - 0.5f);
        e->d_hpk = tn <= 0.5f ? 0.01f + 0.06f * tn : 0.04f + 1.04f * (tn - 0.5f) * (tn - 0.5f);
    }
    e->mf_g += (e->mf_g_to - e->mf_g) * 0.03f;       /* it follows the hand in a few hundredths of a second */
    e->mf_d = 1.0f / (1.0f + e->mf_g * (e->mf_g + e->mf_k));
    k = e->par[TM_P_FILTER] > 0.49f && e->par[TM_P_FILTER] < 0.51f && !e->mf_mod && e->mf_k > 1.15f;     /* open: nothing to filter */
    /* open, the low-pass is kept primed (the audio loop writes its input to mf_s2, mf_s1 stays 0: its steady state at a
     * corner that passes everything), so when GRAVITY or a hand closes it the first filtered sample is where the signal
     * is, not 0 (it stepped a fifth of full scale more than the signal did). A high-pass starts from nothing: at a low
     * corner that is the signal */
    if (k && !e->mf_open)
        e->mf_s1[0] = e->mf_s1[1] = 0.0f;
    else if (!k && e->mf_open && e->mf_hp)
        e->mf_s2[0] = e->mf_s2[1] = 0.0f;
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
        v->inc_l = tm_inc(hz * (1.0f - 0.00028889f * spread) * e->hz2inc);
        v->inc_r = tm_inc(hz * (1.0f + 0.00028889f * spread) * e->hz2inc);
        v->inc_m = tm_inc((hz * v->ratio * PRAT[pk] + v->mdet_hz) * e->hz2inc);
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
    default:
        /* inside the voices' block only: with no upper end every ninth knob after it (echo.bleep, cave.tick, BEAT,
         * sub.body, chord.bite, tick.ratio) wrote past vlfo[], the last two onto the kick's live ENV and LEVEL */
        if (p >= TM_P_VOICE && p < TM_P_X && (p - TM_P_VOICE) % TM_VP_N == TM_VP_RATE)   /* 0.03 .. 7.7 Hz */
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
        "tick.ratio", "tick.index", "tick.pan", "tick.chirp", "scrunch", "juice", "snap", "who", "gravity", "patience",
    };
#undef VN
    return param >= 0 && param < TM_NPARAM ? N[param] : 0;
}

/* every write to par[] is this one: what follows from the knob, and its live value in the same sample (wx_put says how) */
static void par_put(tm_engine *e, int p, float v, int how)
{
    e->par[p] = v;
    par_apply(e, p);
    wx_put(e, p, how);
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
    par_put(e, param, v, 1);             /* and so does the weather, for four seconds */
}

/* a hand turned this knob (a detent, or a throw running on): what answers a hand and only a hand. Not tm_set: MOTION
 * sends its knob every frame, and with these in tm_set a slow hand on SPACE 2 held the throw up for as long as it ran and
 * one on the kick held the floor for good (stage 3's review). The knobs set at boot (and by the checks) are no hand: the
 * clock must have moved */
void tm_turned(tm_engine *e, int param)
{
    if (param < 0 || param >= TM_NPARAM || e->step == 0u)
        return;
    /* a hand shaping the kick hears it (Evan, 2026-12-14: the kick went for a break mid-turn, four times in four
     * minutes): for 32 bars after its last turn no break, fit, dark, dropped beat, half time or rot takes it */
    if ((param >= TM_PV(TM_V_KICK, 0) && param < TM_PV(TM_V_KICK, TM_VP_N))
        || (param >= TM_DP(TM_V_KICK, 0) && param < TM_DP(TM_V_KICK, 4)) || param == TM_P_BEAT)
        e->k_hand = 32;
    /* SPACE 2 is heard as it is turned (Evan, 2026-12-14: "no amount of tweaking on this screen has informed me what it
     * does"): a turn throws everything into the echo for a beat and holds its loop up, so the new time and tone ring. It
     * rises from where it stands over some 6 ms (a one-sample step of the return's gain clicked) and falls by itself */
    if (param >= TM_P_TIME && param <= TM_P_WET)
        e->thr_up = 1;
    /* and so is AGENTS: a turn makes the plate move on the next bar, by the knob as it now is */
    if (param == TM_P_WALK || param == TM_P_MUTATE || param == TM_P_SYMMETRY || param == TM_P_DECAY)
        e->bars_to_pad = 1;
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
    for (i = 0; i < TM_NPARAM; i++) {    /* not tm_set: a cut is no hand, and does not flatten the weather */
        e->x_live[i] = 0;
        if (e->stage[i] != e->par[i])
            par_put(e, (int)i, e->stage[i], 2);
    }
    for (i = 0; e->dl.buf && i < (uint32_t)e->d_max; i++)
        e->dl.buf[i] = e->dr.buf[i] = 0.0f;
    for (i = 0; e->gd.buf && i < (uint32_t)e->d_max; i++)    /* and GHOST's: the tempo may jump on this one */
        e->gd.buf[i] = 0.0f;
    e->d_lp[0] = e->d_lp[1] = e->d_hp[0] = e->d_hp[1] = 0.0f;
    e->swap = 0;
    e->x_gen++;
}

/* THIS ONE: every knob a walk reaches takes its walks' share for its own (to the hundredth a knob shows; what is left
 * of it, under half a hundredth, stays as that share and slews home), and the walks start again from 0. Only the walks
 * fold: the tension's and the macros' shares would be added again on every press while they stand. Near an end the new
 * place has another edge scale, and those two shares slew to it: a drift, no step. par and par_apply, not tm_set: no
 * hand is on these knobs. While a set bleeds in or waits for its one it is refused: the crossing rewrites par at its
 * next step, and a cut lands over it */
static void anchor_land(tm_engine *e)
{
    int s, n = 0;
    e->anchor = 0;
    if (e->x_on || e->swap) {
        tm_emit(e, TM_EV_ANCHOR, 0, 0);
        return;
    }
    for (s = 0; s < e->wx_n; s++)
        if (e->wx_f[s] & WX_F_WALK) {
            int p = e->wx_p[s];
            float was = e->par[p] + e->wx_sw[s], v = tm_clamp(0.01f * (float)(int)(was * 100.0f + 0.5f), 0.0f, 1.0f);
            if (e->par[p] > 0.0f && e->par[p] < 1.0f)    /* an end is a gate: never folded onto one it was not at */
                v = tm_clamp(v, 0.01f, 0.99f);
            e->wx_sw[s] = was - v;
            if (v != e->par[p]) {
                par_put(e, p, v, 0);
                n++;
            } else
                wx_live1(e, s);
        }
    for (s = 0; s < 3; s++)
        e->wx[s] = e->wx_at[s] = e->wx_to[s] = 0.0f;     /* each stands at home until its period is over, then walks on */
    e->x_gen++;                          /* the app reads the knobs back, as after a crossing */
    tm_emit(e, TM_EV_ANCHOR, n, 1);
}

int tm_anchor(tm_engine *e)
{
    if (e->x_on || e->swap) {
        tm_emit(e, TM_EV_ANCHOR, 0, 0);
        return 0;
    }
    e->anchor = 1;
    if (!e->run)
        anchor_land(e);                  /* stopped: there is no one to wait for */
    return 1;
}

/* a hand asks for a change, now: one step of that voice's kept pattern. The hats' thresholds (heard in this bar), the
 * stab's ring (the chord), the motif (the bleep); any other voice, or -1, is the voice in front in a PEAK and the hats
 * elsewhere. Never the kick, never the tick's steps. It is not undone: the ring leans home by itself, the hats are made
 * again with the section, the motif goes its own way. TM_EV_MUT says which voice and which step or cell */
void tm_mutate(tm_engine *e, int voice)
{
    int at;
    if (voice != TM_V_HATS && voice != TM_V_CHORD && voice != TM_V_BLEEP)
        voice = e->sec == TM_SEC_PEAK && !e->cast_free && (e->fg == TM_V_CHORD || e->fg == TM_V_BLEEP) ? e->fg : TM_V_HATS;
    if (voice == TM_V_CHORD) {
        at = stab_vary(e);
        stab_bar(e, (e->step ? e->step - 1u : 0u) / 16u);
    } else if (voice == TM_V_BLEEP) {    /* one note of the motif moves to its neighbour in the corridor */
        int c;
        at = (int)(tm_rnd(e) % e->mo_n);
        c = e->mo_note[at] + (tm_rnd(e) & 1u ? 1 : -1);
        e->mo_note[at] = (uint8_t)(c < 3 ? 4 : c > 9 ? 8 : c);
    } else {
        static const uint8_t ST[12] = { 1, 3, 5, 7, 9, 11, 13, 15, 2, 6, 10, 14 };
        uint16_t was = e->h_set;
        int n;
        at = ST[tm_rnd(e) % 12u];
        for (n = 0; n < 8; n++) {        /* drawn until this bar's hats differ, a few times at the most: a mutation is heard */
            hat_draw(e, at);
            hat_sets(e);
            if (e->h_set != was)
                break;
        }
        e->h_new = (uint8_t)at;
        hat_fill(e);
    }
    tm_emit(e, TM_EV_MUT, (uint32_t)voice, (uint32_t)at);
}

/* the kick out, while a hand holds it: a level, sent every block. See step_tick */
void tm_drop(tm_engine *e, int on)
{
    if (!on)
        e->hand_drop = 0;
    else if (!e->hand_drop)
        e->hand_drop = 1;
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
    wx_seed(e, seed);                    /* the walks go another way from here; where they stand, they stand */
    e->bars_to_pad = 1;                  /* the next bar answers the touch with a note */
    e->re_new = 1;                       /* and it is another tune (Evan, 2026-12-14: "dont think once ever i have noticed seed
                                          * do anything at all": it changed only what was drawn later) */
}

/* the chord's and the stab's filters and the combs, emptied: nothing of what rang in them is left */
static void mid_empty(tm_engine *e)
{
    matter_empty(e, e->mt.kind);
}

/* a hand's key asks a voice to speak now: it is at the arranger's aim for it at once (tm_keep has just aimed it in), as a
 * CALL's phrase is, and not after the bar its entrance takes: the note the key struck was lost under a fader still at 0.
 * Stopped, the entrance never came at all (the arrangement waits where it is), and a key on a voice that was cast out
 * made no sound. A mute is the player's and holds. What rang unheard on its fader does not jump in with it */
static void key_in(tm_engine *e, int v)
{
    float g;
    if (e->cast_free || v < TM_V_PAD || e->mute[v] > 0 || (e->off >> v & 1u) || e->cast_g[v] >= e->ar_to[v])
        return;
    e->cast_g[v] = e->ar_to[v];
    if (v == TM_V_PAD)
        return;                          /* the pad's level comes in its own time: ATTACK */
    g = e->cast_g[v] * e->cast_g[v];
    if (e->call >= 0 && e->call != TM_CALL_WHY && (v == TM_V_HATS || v == TM_V_CHORD))
        g *= 0.5f;                       /* a memory speaks: as the levels have it */
    if (e->vgain[v] >= g)
        return;
    if (e->vgain[v] < 0.5f * g) {
        if (v == TM_V_CHORD) {
            mid_empty(e);
        } else if (v == TM_V_BLEEP)
            e->bl.amp = 0.0f;
        else if (v == TM_V_HATS) {
            e->h_amp = e->h_oamp = e->z_amp = e->cl_amp = 0.0f;
            e->cl_n = 0;
        } else
            e->tk.amp = 0.0f;
    }
    e->vgain[v] = g;
}

void tm_agent(tm_engine *e, int agent, int voice)
{
    static const int8_t OWN[TM_NAGENT] = { TM_V_PAD, TM_V_HATS, TM_V_CHORD, TM_V_TICK, TM_V_KICK };
    static const int8_t BELL[TM_NV] = { 69, 72, 74, 76, 79, 81, 84 };     /* A4 C5 D5 E5 G5 A5 C6 */
    int own, mv;
    if (agent < 0 || agent >= TM_NAGENT || voice >= TM_NV)
        return;
    own = voice < 0;
    mv = voice == TM_V_CHORD && vkind(e, TM_V_CHORD) == TM_MK_VOID;   /* MATTER on VOID: a hand on it holds nothing in */
    if (!own && !mv)
        tm_keep(e, voice, 16);           /* a hand asked for it: it is in */
    if (own)
        voice = OWN[agent];
    switch (agent) {
    case TM_A_SEED:                      /* plant: the voice starts something new */
        e->mute[voice] = 0;
        if (!own && !mv)
            key_in(e, voice);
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
            e->brk_n = e->brk_pre = 0;
            e->bar_mask = 0xF;
        } else
            e->dust[TM_V_SUB] = 1;       /* the sub looks for another place at the next bar */
        break;
    case TM_A_DUST:                      /* scatter: the voice is busy for a few bars */
        e->dust[voice] = voice == TM_V_PAD ? 4 : 2;
        break;
    case TM_A_CHORD:                     /* call: the voice speaks once, now */
        e->aud[voice] = (int)(4.0f * e->ctrl_rate);
        if (!own && !mv)
            key_in(e, voice);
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

/* a key anywhere but ARP: the voice the page shows plays the key's place in the corridor, counted from the sub's root, now.
 * It is a hand's: the voice is held in (tm_keep) and at its fader at once (key_in), as an agent's key is. The note goes to the
 * voice's own register: the bleep where it is, the chord the machine's voicing moved along the corridor, the pad the plate's
 * cell of that note, the sub near its root, held a beat; the kick, the hats and the tick strike tuned to it, by octaves to
 * where each already sounds. Nothing a knob holds is written, and a mute holds: TM_EV_KEY says b 0 */
void tm_play(tm_engine *e, int voice, int deg)
{
    int note, i;
    float hz;
    if (voice < 0 || voice >= TM_NV)
        return;
    note = tm_key_note(e, deg);
    hz = tm_note_hz(note);
    if (voice == TM_V_CHORD && vkind(e, TM_V_CHORD) == TM_MK_VOID) {
        tm_emit(e, TM_EV_KEY, voice, 0); /* MATTER on VOID has nothing to strike: it is not held in, and takes no place */
        return;
    }
    tm_keep(e, voice, 16);
    key_in(e, voice);
    if (e->mute[voice] > 0 || (e->off >> voice & 1u)) {
        tm_emit(e, TM_EV_KEY, voice, 0);
        return;
    }
    e->aud[voice] = (int)(4.0f * e->ctrl_rate);     /* stopped: the sub and the pad sound while it rings */
    switch (voice) {
    case TM_V_KICK: {
        float r;
        kick_trigger(e, 0.9f, (int)(e->step % 16u));
        r = pc_near(hz, e->k_f1) / e->k_f1;
        e->k_f1 *= r;
        e->k_f0 *= r;
        break;
    }
    case TM_V_SUB:
        e->s_key_hz = e->s_hz = pc_near(hz, e->s_hz_to);
        e->s_key_n = (int)(4.0f * e->step_len / (float)TM_CTRL) + 1;
        hit(e, TM_V_SUB);
        break;
    case TM_V_PAD: {
        int c, best = -1, bd = 99, w = -1;
        float wl = 9.0f;
        for (c = 0; c < TM_NCELL; c++) {           /* the plate's cell of that note, the nearest */
            int d = CELL_NOTE[c] - note;
            if (((d % 12) + 12) % 12 == 0 && (d < 0 ? -d : d) < bd) {
                bd = d < 0 ? -d : d;
                best = c;
            }
        }
        if (best < 0)
            break;
        if (!cell_wake(e, best)) {                  /* the plate is full: the faintest voice gives way, now */
            for (i = 0; i < TM_NVOICE; i++)
                if (e->v[i].env < wl) {
                    wl = e->v[i].env;
                    w = i;
                }
            if (w < 0)
                break;
            if (e->v[w].cell >= 0)
                e->life[e->v[w].cell] = 0.0f;
            voice_start(e, &e->v[w], best);
            e->life[best] = 1.0f;
        }
        for (i = 0; i < TM_NVOICE; i++)             /* a key's cell comes in at the pad's ATTACK, not the plate's seconds */
            if (e->v[i].cell == best) {
                float at = 0.02f * tm_exp2(12.14f * dp(e, TM_V_PAD, 0)), a = 1.0f / (at * e->ctrl_rate);
                if (a > e->v[i].att)
                    e->v[i].att = a;
            }
        break;
    }
    case TM_V_CHORD: {
        int k = root_ix(e), nt[4], sh = deg % 6, lo;
        for (i = 0; i < 4; i++)
            nt[i] = place_note(note_place(CHORD[k][i]) + sh);
        lo = nt[0];
        for (i = 1; i < 4; i++)
            if (nt[i] < lo)
                lo = nt[i];
        if (lo > CHORD[k][0] + 9)                   /* past a sixth over its own it folds an octave down */
            for (i = 0; i < 4; i++)
                nt[i] -= 12;
        chord_strike(e, nt);
        break;
    }
    case TM_V_BLEEP:
        bleep_play(e, note, 0);
        break;
    case TM_V_HATS:
        hat_play(e, 1);
        hz = pc_near(hz, 5400.0f);
        e->h_key = 1;
        e->h_kinc = tm_inc(hz * e->hz2inc);
        e->h_kincm = tm_inc(hz * 1.4698f * e->hz2inc);   /* the metal's own ratio, 7937 over 5400 */
        e->h_ph = e->h_phm = 0;
        break;
    default:
        tick_strike(e, hz);
        break;
    }
    tm_emit(e, TM_EV_KEY, voice, note);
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
    if (!on && e->run) {                 /* stopped: what rings of the hats and the unz is let go within a tenth of a second (a key
                                            struck after it rings as it always did) */
        float f = tm_fall(e, 0.02f);
        if (e->h_oad > f) e->h_oad = f;
        if (e->h_ad > f) e->h_ad = f;
        if (e->z_ad > f) e->z_ad = f;
    }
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
    uint8_t *p = (uint8_t *)e;
    uint32_t i;
    int k;
    for (i = 0; i < sizeof *e; i++)      /* a volatile store: a plain loop becomes memset past some size, and there is no libc */
        *(volatile uint8_t *)&p[i] = 0;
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
        e->par[k] = (float)tm_par0(k) * 0.01f;           /* tm_defaults.h: the one table, the device's too */
        par_apply(e, k);
    }
    wx_reset(e);
    wx_seed(e, seed);
    e->gv_rng = seed * 2246822519u + 0x27D4EB2Fu;     /* PATIENCE's groove: its own draws */
    e->gv_nz = 0x6C8E9CF5u;
    for (k = 0; k < 4; k++)
        e->gv_acc[k] = 1.0f;
    e->gv_sg = 1.0f;
    e->mf_g = e->mf_g_to;
    e->mf_k = 1.2f;
    for (k = 0; k < TM_NV; k++) {
        e->sg_e[k] = 4.0f * e->par[TM_P_ECHO + k] * e->par[TM_P_ECHO + k];
        e->sg_c[k] = 4.0f * e->par[TM_P_CAVE + k] * e->par[TM_P_CAVE + k];
    }
    e->fx_wet = 1.0f;
    e->sw_g = 0.5f;
    e->d_damp = 0.47f;
    e->d_hpk = 0.04f;
    e->thr_ri = 1.0f / (0.006f * e->sr);
    for (k = 0; k < TM_NV; k++) {
        e->vgain[k] = 1.0f;
        e->cast_g[k] = k == TM_V_PAD ? 1.0f : 0.0f;
    }
    e->mt.z = seed * 747796405u + 2891336453u;   /* MATTER's own noise */
    e->mt.kind = vkind(e, TM_V_CHORD);
    e->mt.gate = e->mt.gate_to = 1.0f;
    e->mt.st[0] = e->mt.st[1] = 1;
    e->mt.lvl = 1.0f;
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
    for (k = 0; k < 3; k++) {            /* the stab's three loops, and the hats' pattern: both are kept from here on */
        stab_make(e, k);
        e->st_used[k] = (uint8_t)k;
    }
    hats_make(e);
    e->z_fill = 1.0f;
    e->p_fol = 1.0f;
    e->r_mask = 0xEEEE;
    e->step_now = e->step_len;
    for (k = 0; k < TM_NV; k++)                          /* a voice a key, a CALL or the tender bars had in before the arranger */
        e->ar_inc[k] = (float)TM_CTRL / (64.0f * e->step_len);       /* ever aimed it goes back out over four bars */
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
    stab_bar(e, 0);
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
    static const uint16_t RV[4] = { 777, 939, 1103, 1309 }, AP[2] = { 71, 190 }, RM[2] = { 819, 1171 }, GA_LEN[2] = { 331, 127 };
    float k = e->sr / 44100.0f;
    uint32_t len[15], need = 0, i;
    tm_line *ln[15];
    ln[0] = &e->dl; ln[1] = &e->dr;
    len[0] = len[1] = (uint32_t)(1.05f * 1.5f * e->sr * 60.0f / 120.0f / 4.0f + 0.5f);   /* 3/16 a side at the slowest tempo */
    for (i = 0; i < 4; i++) { ln[2 + i] = &e->rv[i]; len[2 + i] = (uint32_t)((float)RV[i] * k); }
    for (i = 0; i < 2; i++) { ln[6 + i] = &e->ap[i]; len[6 + i] = (uint32_t)((float)AP[i] * k); }
    for (i = 0; i < 2; i++) { ln[8 + i] = &e->rm[i]; len[8 + i] = (uint32_t)((float)RM[i] * k); }
    for (i = 0; i < 2; i++) { ln[10 + i] = &e->cb[i]; len[10 + i] = (uint32_t)(2048.0f * k); }
    ln[12] = &e->gd; len[12] = len[0];                  /* GHOST's echo: as long as the delay's */
    for (i = 0; i < 2; i++) { ln[13 + i] = &e->ga[i]; len[13 + i] = (uint32_t)((float)GA_LEN[i] * k); }
    for (i = 0; i < 15; i++)
        need += len[i];
    for (i = 0; i < 15; i++) {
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
        float hx = 0.0f, ty = 0.0f, kick, sub, pl = 0.0f, pr = 0.0f, hp, g, sp, mid = 0.0f, top = 0.0f, tl = 0.0f, tr = 0.0f, swl = 0.0f;
        float xl, xr, fxl = 0.0f, fxr = 0.0f, rvin, ping = 0.0f, cx = 0.0f, gs = 0.0f, fo[2] = { 0.0f, 0.0f };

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
        sub = 0.34f * e->vgain[TM_V_SUB] * e->gv_sg * (1.0f - e->s_duck * e->duck)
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
            pm = tm_pm(m * v->idx * 683565275.6f);   /* radians to 2^32 turns */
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
#ifdef TM_HOST_TAPS
            e->bad_n++;                  /* a guard hides the blow-up from the output: the checks count it here */
#endif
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
            swl += s->amp * (tm_sin(s->ph[0]) + tm_sin(s->ph[1]) + tm_sin(s->ph[2]));
        }

        /* MATTER: the kind that sounds (matter_run), at LEVEL */
        if (e->mt.kind != TM_MK_VOID) {
            cx = 1.5f * tm_soft(matter_run(e) * MT_GAIN[e->mt.kind & 7] * (1.0f / 1.5f)) * e->mt.lvl;   /* its peaks held near 1.5 */
            mid += cx;
            if (e->mt.kind == TM_MK_GHOST)   /* the echo hears GHOST's impulse (never heard dry) and less of its own repeats */
                gs = (1.5f * e->mt.x[5] * MT_GAIN[TM_MK_GHOST] * e->mt.lvl - 0.7f * cx) * e->vgain[TM_V_CHORD];
        }

        /* a squelch: a saw-like sine into a resonant low-pass whose cutoff falls with its envelope */
        if (e->bl.amp > 1e-4f) {
            tm_bleep *b = &e->bl;
            float y, f;
            if (e->bl_glide != 1.0f) {
                e->bl_finc *= e->bl_glide;
                if (e->bl_finc > TM_PH_MAX) {    /* the insect has risen out of hearing: it stops there, and is gone in a few ms */
                    e->bl_finc = TM_PH_MAX;
                    e->bl_glide = 1.0f;
                    b->amp_d = 0.995f;
                }
                b->inc = tm_inc(e->bl_finc);
            }
            b->ph += b->inc;
            y = tm_sin(b->ph + tm_pm(b->y1 * e->bl_fb));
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

        /* hats: a source by KIND (noise; the metal's six squares, heard as their edges, over a little noise; dusty, noise cubed into
         * crackle; the click), through the band (hband: TUNE, AIR, GRIT, TONE), the envelope, then WIDTH */
        if (e->h_amp > 1e-5f || e->h_oamp > 1e-5f) {
            float x, xd;
            e->nz = e->nz * 1664525u + 1013904223u;
            e->h_nz = (float)(int32_t)e->nz * (1.0f / 2147483648.0f);
            if (e->h_kind == 2)          /* dusty: cubed, so most of it is quiet and a little of it cracks */
                e->h_nz = 2.5f * e->h_nz * e->h_nz * e->h_nz;
            x = e->h_nz;
            if (e->h_key) {              /* a key: the metal's two oscillators on its note, the noise under them */
                e->h_ph += e->h_kinc;
                e->h_phm += e->h_kincm;
                x = 0.35f * x + 0.8f * tm_sin(e->h_ph + (uint32_t)(int32_t)(tm_sin(e->h_phm) * 1.2e9f));
            } else if (e->h_kind == 1) {
                int j;
                float sq = 0.0f;
                for (j = 0; j < 6; j++) {
                    e->h_mph[j] += e->h_minc[j];
                    sq += (e->h_mph[j] & 0x80000000u) ? 1.0f : -1.0f;
                }
                x = 0.25f * x + 0.5f * (sq - e->h_msq);     /* the squares' edges: as bright as the noise, every partial */
                e->h_msq = sq;
            }
            x = hband(e, &e->hb, x);
            e->h_amp *= e->h_ad;
            e->h_oamp *= e->h_oad;
            x *= (e->h_amp + e->h_oamp) * e->vgain[TM_V_HATS];
            hx = x;
            e->hb.dl[e->t & 31u] = x;   /* WIDTH: the hats 0.66 ms ago are the side; over the middle each hit leans its way */
            xd = e->h_side * e->hb.dl[(e->t - 29u) & 31u];
            tl += 2.5f * (1.0f - e->h_pan * e->h_lean) * (x + xd);
            tr += 2.5f * (1.0f + e->h_pan * e->h_lean) * (x - xd);
#ifdef TM_HOST_TAPS
            if (e->htap[0]) {
                e->htap[0][i] = 2.5f * (1.0f - e->h_pan * e->h_lean) * (x + xd);
                e->htap[1][i] = 2.5f * (1.0f + e->h_pan * e->h_lean) * (x - xd);
            }
#endif
        } else {
            if (e->h_amp != 0.0f || e->h_oamp != 0.0f)      /* a hit has died: the band rests at 0 */
                hband_rest(&e->hb);
            e->h_amp = e->h_oamp = 0.0f;
#ifdef TM_HOST_TAPS
            if (e->htap[0])
                e->htap[0][i] = e->htap[1][i] = 0.0f;
#endif
        }

        /* unz: noise and two oscillators that will not agree, through a band of its own that every hats knob shapes as it shapes
         * the hats (TUNE, AIR, GRIT, TONE, WIDTH), leaning the other way */
        if (e->z_amp > 1e-5f) {
            float x, m, xd;
            if (!(e->t & (e->z_kind == 2 ? 7u : 0u))) {
                e->zz = e->zz * 1664525u + 1013904223u;
                e->z_nz = (float)(int32_t)e->zz * (1.0f / 2147483648.0f);
            }
            e->z_ph += (uint32_t)(6100.0f * e->hz2inc);
            e->z_phm += (uint32_t)(8731.0f * e->hz2inc);
            m = tm_sin(e->z_ph + (uint32_t)(int32_t)(tm_sin(e->z_phm) * 1.9e9f));
            x = e->z_kind == 1 ? 0.35f * e->z_nz + 0.75f * m : 0.8f * e->z_nz + 0.3f * m;
            x = hband(e, &e->zb, x);
            e->z_amp *= e->z_ad;
            x *= e->z_amp * e->top_g * Z_GAIN;
            hx += x;
            e->zb.dl[e->t & 31u] = x;
            xd = e->h_side * e->zb.dl[(e->t - 29u) & 31u];
            tl += 2.5f * (1.12f + e->h_pan * e->h_lean - 0.8f * e->z_lean) * (x + xd);     /* the other way from the last hat (and */
            tr += 2.5f * (0.88f - e->h_pan * e->h_lean + 0.8f * e->z_lean) * (x - xd);     /* under PATIENCE each its own way) */
        } else if (e->z_amp != 0.0f) {
            hband_rest(&e->zb);
            e->z_amp = 0.0f;
        }
        if (pat_of(e) > 0.0f && (e->h_amp > 1e-5f || e->h_oamp > 1e-5f || e->z_amp > 1e-5f)) {
            /* PATIENCE: the top is wide inside each hit, not only from hit to hit. Noise of its own, high-passed where the hats
               were before their band (gv_hc), as loud as the hats are and the unz before its Z_GAIN (some 8.6 dB over the unz as
               heard: scaled down with it the top in 10 ms measured 0.73, at lowblow's 0.75 edge), in on one side and out on the other: it
               cancels in mono */
            float y, sg = 1.8f * pat_of(e) * ((e->h_amp + e->h_oamp) * e->vgain[TM_V_HATS] + e->z_amp * e->top_g);
            e->gv_nz = e->gv_nz * 1664525u + 1013904223u;
            y = (float)(int32_t)e->gv_nz * (1.0f / 2147483648.0f);
            e->gv_slp[0] += e->gv_hc[0] * (y - e->gv_slp[0]);
            y -= e->gv_slp[0];
            e->gv_slp[1] += e->gv_hc[1] * (y - e->gv_slp[1]);
            y -= e->gv_slp[1];
            tl += sg * y;
            tr -= sg * y;
        }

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
                p->ph += tm_inc(e->tk_base * m);
                p->ph_m += tm_inc((float)p->inc_m * m);
            } else {
                p->ph += p->inc;
                p->ph_m += p->inc_m;
            }
            y = tm_sin(p->ph + tm_pm(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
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
            y = tm_sin(p->ph + tm_pm(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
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
            y = tm_sin(p->ph + tm_pm(tm_sin(p->ph_m) * p->idx * 683565275.6f)) * p->amp;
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
            mid += 0.60f * e->par[TM_P_STAB] * tm_soft(e->st_drv * e->st_lo) * e->st_amp * e->st_out * e->mt.lvl;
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
            x = 0.50f * e->cl_band * e->top_g;
            tl += x;
            tr += x;
            ping += 0.8f * x;
        } else
            e->cl_lo = e->cl_band = 0.0f;

        /* the world: siren, wind, the cluster; all of it breathes with the kick */
        {
            /* out of the way of the hits (Evan, 2026-12-14: "the world sounds eat too much into the mix ... I turn all of
             * the world down and the dynamics of other things suddenly appear"): it ducks under the kick almost to nothing,
             * the cluster has no floor of its own outside a break, and the siren feeds the echo less */
            float w = 1.0f - 0.95f * e->duck, y = 0.0f, z;
            e->si_amp += (e->si_lvl - e->si_amp) * 0.0002f;
            e->dm_amp += (e->dm_lvl - e->dm_amp) * 0.0002f;
            e->wn_amp += (e->wn_lvl - e->wn_amp) * 0.0005f;
            if (e->si_amp > 1e-5f) {     /* two voices a fifth of a tone apart, wailing */
                e->si_ph[0] += (uint32_t)(e->si_hz * e->hz2inc);
                e->si_ph[1] += (uint32_t)(e->si_hz * 1.023f * e->hz2inc);
                y = e->si_amp * (tm_sin(e->si_ph[0] + (uint32_t)(int32_t)(tm_sin(e->si_ph[0] * 2u) * 3.0e8f)) + tm_sin(e->si_ph[1]));
                tl += 0.6f * y * w;
                tr += 0.4f * y * w;
                ping += 0.6f * y;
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
        if (!(mid + swl - (mid + swl) == 0.0f)) {    /* NaN or infinity: it would stay in the filters, the combs and the space for good */
#ifdef TM_HOST_TAPS
            e->bad_n++;
#endif
            matter_empty(e, -1);         /* every line MATTER has, whichever kind blew up */
            e->sw[0].amp = e->sw[1].amp = 0.0f;
            e->sw[0].stage = e->sw[1].stage = 0;
            mid = swl = 0.0f;
        }
        /* the swells join the middle after the chord's level (the arranger has the chord out of every section but the
         * peak, and UNCLE HANDSOME and STEREO BAPTISM were silent there); the echo, SCRUNCH and the MID stem hear them */
        mid *= e->vgain[TM_V_CHORD] * (1.0f - 0.5f * e->duck);
        mid += swl * e->sw_g * (1.0f - 0.5f * e->duck);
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
                          + e->sg_e[TM_V_HATS] * 2.0f * hx + (e->sg_e[TM_V_TICK] - 1.0f) * 0.4f * ty
                          + e->sg_e[TM_V_CHORD] * (1.0f - 0.5f * e->duck) * gs;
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
                e->d_hp[0] += e->d_hpk * (e->d_lp[0] - e->d_hp[0]);
                e->d_hp[1] += e->d_hpk * (e->d_lp[1] - e->d_hp[1]);
                ln_write(&e->dl, (e->swap ? 0.0f : (0.5f + 1.5f * e->thr) * e->sp_send) + e->d_fb * tm_soft(e->d_lp[1] - e->d_hp[1]));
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
            /* the duck pumps: deeper than the kick's own envelope, and the throw lifts the return while it rings */
            g = (e->fx_wet + e->thr2 * (e->fx_wet < 1.0f ? e->fx_wet : 1.0f)) * (1.0f - e->fx_dk * tm_clamp(1.6f * e->duck, 0.0f, 1.0f));
            if (e->thr_up) {             /* the throw rises from where it stands, over some 6 ms: a step clicked */
                e->thr = e->thr + e->thr_ri < 1.0f ? e->thr + e->thr_ri : 1.0f;
                e->thr2 = e->thr2 + e->thr_ri < 1.0f ? e->thr2 + e->thr_ri : 1.0f;
                if (e->thr2 >= 1.0f && e->thr >= 1.0f)
                    e->thr_up = 0;
            } else if (e->thr2 > 0.0f) { /* and falls, to exactly nothing: left to itself it stalled in subnormals for good */
                e->thr *= 0.99997f;
                e->thr2 *= 0.999985f;
                if (e->thr < 1e-5f)
                    e->thr = 0.0f;
                if (e->thr2 < 1e-5f)
                    e->thr2 = 0.0f;
            }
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
                float u = e->sq_g * x * 0.25f + 0.25f, w = tm_soft(e->sq_dr * x) * (1.3f / (0.3f + e->sq_dr));
                int fk = (int)(u + 1024.0f) - 1024;
                u -= (float)fk;
                y = (u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u) * e->sq_out;    /* a triangle fold: small, it is x again */
                y = w + e->sq_m * (y - w);       /* the drive, and the fold coming in over it */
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
            e->mf_s2[0] = xl;            /* primed: see ctrl_tick */
            e->mf_s2[1] = xr;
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
