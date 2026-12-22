/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "TEMPO", "RUMBLE", "MURK", "KICK-TO-MURK" };
const float SK_DEF[] = { 0.2f, 0.5f, 0.5f, 1.0f };

/* a value that another one silences: which, and what that one is at when it does */
#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define CLK NEEDS(K_CLICK, 0, 60)
#define BED NEEDS(M_BED, 0, 300)
#define KIK NEEDS(GN_LINK, 0, 100)
#define ALN NEEDS(GN_LINK, 100, 0)
const sk_par SK_PAR[SK_DEEP] = {
    { "tempo", "BPM", "HOW FAST IT ALL GOES", 70, 140, 84, 0, FREE },
    { "rumble", "", "HOW MUCH OF THE FLOOR IS DROWNED KICK", 0, 100, 50, 0, FREE },
    { "murk", "", "BURIED AND SHUT, UP TO NEAR AND HALF OPEN", 0, 100, 50, 0, FREE },
    { "kick-to-murk", "", "AT 0 THE MURK SWAYS BY ITSELF. AT 100 EACH KICK OPENS IT UP", 0, 100, 100, 0, FREE },

    { "kick.start", "Hz", "WHERE THE KICK FALLS FROM. HIGHER KNOCKS HARDER", 60, 800, 228, 0, FREE },
    { "kick.rest", "Hz", "THE LOW NOTE THE KICK LANDS ON", 30, 90, 45, 0, FREE },
    { "kick.drop", "ms", "HOW LONG THE PITCH TAKES TO FALL", 5, 150, 35, 0, FREE },
    { "kick.length", "ms", "HOW LONG THE BODY RINGS AFTER THE HIT", 20, 500, 106, 0, FREE },
    { "kick.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 100, 40, 0, FREE },
    { "kick.click-tone", "Hz", "THE CLICK'S COLOUR. LOWER IS A THUD, HIGHER A TICK", 300, 9000, 2200, 0, CLK },
    { "kick.drive", "x", "HOW HARD THE BODY IS PUSHED. MORE IS ROUGHER", 5, 80, 10, 1, FREE },
    { "kick.level", "%", "HOW LOUD THE WHOLE KICK IS", 0, 150, 100, 0, FREE },
    { "kick.attack", "ms", "HOW SOFTLY THE BODY STARTS UNDER THE CLICK", 0, 300, 20, 1, FREE },
    { "kick.hold", "ms", "HOW LONG IT STAYS FULL BEFORE IT FADES", 0, 200, 35, 0, FREE },
    { "kick.click-length", "ms", "HOW LONG THE CLICK LASTS", 2, 400, 20, 1, CLK },
    { "kick.click-late", "ms", "HOW FAR BEHIND THE BODY THE CLICK LANDS", 0, 600, 0, 1, CLK },

    { "rumble.level", "%", "HOW LOUD THE DROWNED KICK COMES BACK", 0, 200, 100, 0, FREE },
    { "rumble.tone", "Hz", "HOW HIGH THE RUMBLE REACHES", 50, 800, 105, 0, FREE },
    { "rumble.drive", "x", "HOW HARD THE ROOM IS PUSHED. MORE IS A WALL", 3, 150, 30, 1, FREE },
    { "rumble.length", "ms", "HOW LONG THE ROOM TAKES TO DIE", 120, 1100, 1100, 0, FREE },
    { "rumble.duck", "%", "HOW FAR EACH KICK PUSHES THE RUMBLE DOWN", 0, 100, 76, 0, NEEDS(R_BACK, -1, 600) },   /* (never silent; quick to come back, it hides under the kick) */
    { "rumble.back", "ms", "HOW LONG RUMBLE AND MURK TAKE TO COME BACK", 20, 700, 200, 0, FREE },
    { "rumble.low-cut", "Hz", "WHAT IS CUT FROM UNDER THE RUMBLE", 20, 100, 34, 0, FREE },
    { "rumble.late", "ms", "HOW LONG BEFORE THE ROOM ANSWERS THE KICK", 0, 200, 0, 0, FREE },

    { "murk.attack", "ms", "HOW SLOWLY EACH NOTE LEANS IN", 5, 600, 160, 0, FREE },
    { "murk.length", "ms", "HOW LONG EACH NOTE RINGS", 40, 1500, 214, 0, FREE },
    { "murk.pluck", "%", "A WUB ON THE FRONT OF EACH NOTE", 0, 200, 0, 0, FREE },
    { "murk.level", "%", "HOW LOUD THE MURK'S NOTES ARE", 0, 200, 100, 0, FREE },
    { "murk.cutoff", "Hz", "HOW BRIGHT A NOTE IS WHEN THE MURK IS SHUT", 30, 800, 80, 0, FREE },
    { "murk.opens", "Hz", "HOW MUCH BRIGHTER IT GETS WHEN IT OPENS", 0, 3000, 390, 0, FREE },
    { "murk.resonance", "", "THE PEAK AT THE FILTER'S EDGE. MORE SINGS", 5, 120, 18, 1, FREE },
    { "murk.drive", "x", "HOW HARD THE NOTES ARE PUSHED. MORE GROWLS", 3, 120, 14, 1, FREE },
    { "murk.drone", "%", "THE LOW DRONE UNDER THE NOTES", 0, 400, 100, 0, FREE },
    { "murk.drone-cutoff", "Hz", "HOW BRIGHT THE DRONE IS WHEN SHUT", 30, 800, 90, 0, BED },
    { "murk.drone-opens", "Hz", "HOW MUCH BRIGHTER THE DRONE GETS WHEN OPEN", 0, 3000, 520, 0, BED },
    { "murk.duck", "%", "HOW FAR EACH KICK PUSHES THE MURK DOWN", 0, 100, 42, 0, FREE },
    { "murk.lid", "Hz", "THE LID: NOTHING OF THE NOTES GETS OVER THIS", 150, 5000, 560, 0, FREE },
    { "murk.low-cut", "Hz", "WHAT IS CUT FROM UNDER THE NOTES", 20, 400, 105, 0, FREE },
    { "murk.detune", "ct", "TWO SOURCES PULLED APART. MORE IS WOOZIER", 0, 60, 7, 0, FREE },
    { "murk.tune", "st", "THE NOTES AND THE DRONE, UP OR DOWN", -12, 12, 0, 0, FREE },

    { "opening.depth", "%", "HOW FAR EACH KICK OPENS THE MURK", 0, 250, 110, 0, KIK },
    { "opening.rise", "ms", "HOW SLOWLY IT OPENS. SHORT WUBS, LONG SWELLS", 5, 600, 150, 0, KIK },
    { "opening.fall", "%", "HOW LONG IT STAYS OPEN, IN PARTS OF A BEAT", 5, 200, 50, 0, KIK },
    { "opening.sway", "bars", "HOW LONG ITS OWN SLOW SWAY TAKES", 1, 32, 13, 0, ALN },

    { "rumble.roll", "%", "THE KICK AGAIN, LATE, INTO THE ROOM", 0, 90, 0, 0, FREE },
    { "rumble.roll-time", "/16", "HOW MANY 16THS LATE THE ROLL COMES", 1, 16, 3, 0, NEEDS(R_ROLL, 0, 60) },
    { "rumble.sweep", "st", "HOW FAR ITS TONE SWINGS UP AND DOWN", 0, 36, 0, 0, FREE },
    { "rumble.sweep-every", "/16", "16THS IN A SWING. 16 IS A BAR", 1, 128, 8, 0, NEEDS(R_SWEEP, 0, 24) },
    { "rumble.sweep-shape", "", "SINE, TRIANGLE, RAMP OR STEP", 0, 3, 0, 0, NEEDS(R_SWEEP, 0, 24) },
    { "murk.bend", "st", "HOW FAR ITS PITCH SLIDES UP AND DOWN", 0, 12, 0, 0, FREE },
    { "murk.bend-every", "/16", "16THS IN A SLIDE. 16 IS A BAR", 1, 128, 32, 0, NEEDS(M_BEND, 0, 6) },
    { "murk.bend-shape", "", "SINE, TRIANGLE, RAMP OR STEP", 0, 3, 0, 0, NEEDS(M_BEND, 0, 6) },
};

/* two patches Evan made in Low End Lab on 2026-12-22, matched by measurement: what each has that is not at its default */
static const struct { uint8_t p; int16_t first, sinister; } LAB[] = {
    { GN_TEMPO, 128, 134 }, { GN_RUMBLE, 56, 41 },
    { K_START, 220, 292 }, { K_REST, 49, 46 }, { K_DROP, 36, 33 }, { K_LENGTH, 45, 58 }, { K_CLICK, 80, 70 },
    { K_TONE, 1800, 1800 }, { K_DRIVE, 40, 66 }, { K_LEVEL, 87, 63 }, { K_ATTACK, 5, 5 }, { K_HOLD, 30, 30 }, { K_CLEN, 28, 28 },
    { R_LEVEL, 109, 177 }, { R_TONE, 480, 123 }, { R_DRIVE, 20, 31 }, { R_LENGTH, 314, 1100 }, { R_DUCK, 90, 42 },
    { R_BACK, 80, 90 }, { R_LOW, 30, 30 }, { R_LATE, 12, 12 }, { R_ROLL, 62, 14 }, { R_RTIME, 3, 1 },
    { R_SWEEP, 24, 24 }, { R_EVERY, 8, 1 }, { R_SHAPE, 2, 3 },
    { M_LEVEL, 0, 0 }, { M_BED, 23, 0 }, { M_BOPENS, 0, 520 }, { M_TUNE, 2, 0 }, { M_DUCK, 80, 42 },
    { M_BEND, 6, 0 }, { M_EVERY, 32, 32 }, { M_SHAPE, 2, 0 },
};

int gn_take(int take, int p)
{
    uint32_t i;
    if (take >= GN_LAB) {
        for (i = 0; i < sizeof LAB / sizeof LAB[0]; i++)
            if (LAB[i].p == p)
                return take == GN_LAB ? LAB[i].first : LAB[i].sinister;
        return SK_PAR[p].def;
    }
    if (take != 1) {                     /* the wub as it first was */
        if (p == M_ATTACK) return 55;
        if (p == M_PLUCK) return 100;
        if (p == L_DEPTH) return 160;
        if (p == L_OPENS) return 57;
    }
    if (take == 2 && p == R_LEVEL) return 50;
    if (take == 3 && p == K_CLICK) return 0;
    if (take == 4 && p == GN_LINK) return 0;
    if (take == 4 && p == M_DUCK) return 76;
    return SK_PAR[p].def;
}

int gn_step(int p, int v, int e)
{
    const sk_par *q = &SK_PAR[p];
    int d = e < 0 ? -1 : 1;
    for (; e; e -= d) {
        int a = d > 0 ? v : v - 1, s = a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        v = s == 1 ? v + d : d > 0 ? (v / s + 1) * s : (v - 1) / s * s;
        if (v <= q->lo || v >= q->hi)
            break;
    }
    return v < q->lo ? q->lo : v > q->hi ? q->hi : v;
}

/* the stones: how hard each is struck, 0 none */
static const float KICK[GN_SLOTS] = {
    [0] = 1.0f, [4] = 1.0f, [8] = 1.0f, [12] = 1.0f, [16] = 1.0f, [20] = 1.0f, [24] = 1.0f, [28] = 1.0f,
};
static const float MURK[GN_SLOTS] = {
    [3] = 0.8f, [6] = 0.5f, [9] = 0.9f, [14] = 0.6f, [19] = 0.8f, [22] = 0.5f, [25] = 0.9f, [30] = 0.4f,
};

#define SLOT 134217728u                  /* a 32nd of a turn */
#define SWING 14763950u                  /* 0.11 of a place: how late the odd ones stand */
#define F1 43.6535f

/* 2^x for the small x of a glide's step. Not p_exp2: just under 0 that is 0.00075 low, which a glide applied every sample
 * multiplies up (the kick fell to 2 Hz in 100 ms instead of resting at 45) */
static float step2(float x) { return 1.0f + x * (0.6931472f + x * 0.2402265f); }

static float log_2(float x)            /* for x over 0: coefficients only */
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}

static float mix(float a, float b, float t) { return a + (b - a) * t; }

/* the room: noise that darkens, always the same, whatever the seed. This noise was picked out of 2000 for having no hole
 * where the kick lives (43 to 60 Hz) and no peak over it (70 to 130 Hz), at the full 1.1 s */
static void room_noise(float *raw)
{
    uint32_t i, z = 1966u;
    float y = 0.0f;
    for (i = 0; i < GN_TAPS; i++) {
        float k = 1.0f - mix(0.2f, 0.03f, (float)i / (float)GN_TAPS);
        k *= k; k *= k; k *= k; k *= k; k *= k;   /* 32 samples' worth of its one-pole */
        y += (p_noise(&z) - y) * (1.0f - k);
        raw[i] = y;
    }
}

/* the next few taps of a room of this length: it dies over c->cut taps. A new length is cut in 70 ms, as it sounds */
static void room_cut(sk_core *c, uint32_t n)
{
    while (n-- && c->cut_at < GN_TAPS) {
        uint32_t i = c->cut_at++;
        float l = 1.0f - (float)i / (float)c->cut;
        l = l > 0.0f ? l * l * l * p_sqrt(p_sqrt(l)) : 0.0f;
        c->ir[i] = c->raw[i] * l;
        c->cut_e += c->ir[i] * c->ir[i];
        if (c->cut_at == GN_TAPS)
            c->room_t = 0.75f / p_sqrt(c->cut_e + 1e-9f);
    }
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    uint32_t i;
    sk_zero(c, sizeof *c);
    c->raw = mem;
    c->ir = mem + GN_TAPS;
    c->hist = mem + 2u * GN_TAPS;
    c->roll = c->hist + 2u * GN_HIST;
    for (i = 0; i < GN_ROLL; i++)
        *(volatile float *)&c->roll[i] = 0.0f;
    room_noise(c->raw);
    for (i = 0; i < 2u * GN_HIST; i++)
        *(volatile float *)&c->hist[i] = 0.0f;
    c->k_nz = seed;
    c->k_n = 1u << 30;
    p_svf_set(&c->dk1, 400.0f, 0.541f);  /* before the room's slow rate: 24 dB an octave */
    p_svf_set(&c->dk2, 400.0f, 1.307f);
    for (i = 0; i < GN_VOICES; i++)
        c->v[i].hz = c->v[i].hz_to = 2.0f * F1;
    for (k = 0; k < SK_DEEP; k++)
        sk_deep(c, k, SK_PAR[k].def);
    room_cut(c, GN_TAPS);
    c->room_g = c->room_t;
    gn_solo(c, 0);
    for (i = 0; i < 3u; i++)
        c->solo[i] = 1.0f;
    c->send = c->send_t;
    c->rum = c->rum_t;
    c->link = c->link_t;
    c->wide = c->wide_t;
    c->lev = c->lev_t;
    c->bed = c->bed_t;
    c->rduck = c->rduck_t;
    c->mduck = c->mduck_t;
}

void gn_solo(sk_core *c, int voice)
{
    int i;
    for (i = 0; i < 3; i++)
        c->solo_t[i] = voice == 0 || voice == i + 1 ? 1.0f : 0.0f;
}

static void rumble_tone(sk_core *c, float st)
{
    float hz = p_clamp(c->val[R_TONE] * p_exp2(st * (1.0f / 12.0f)), 20.0f, 8000.0f);
    p_svf_set(&c->rk1, 1.238f * hz, 1.08f);
    p_svf_set(&c->rk2, hz, 1.10f);
}

/* a swing locked to the blade, -1..1: every so many 16ths; 0 sine, 1 triangle, 2 ramp, 3 step, each starting at its middle */
static float swing(const sk_core *c, int every, int shape)
{
    uint32_t n = (uint32_t)c->val[every], s16 = c->turns * GN_SLOTS + (c->blade >> 27);
    float x = ((float)(s16 % n) + (float)(c->blade & (SLOT - 1u)) * (1.0f / (float)SLOT)) / (float)n;
    switch ((int)c->val[shape]) {
    case 0: return p_sin((uint32_t)(int32_t)((x - 0.5f) * 4294967040.0f) + 0x80000000u);
    case 1: return x < 0.25f ? 4.0f * x : x < 0.75f ? 2.0f - 4.0f * x : 4.0f * x - 4.0f;
    case 2: return x < 0.5f ? 2.0f * x : 2.0f * x - 2.0f;
    default: return x < 0.5f ? 1.0f : -1.0f;
    }
}

static void put(sk_core *c, int p, float v)
{
    float *x = c->val;
    x[p] = v;
    switch (p) {                         /* the kick's own are read when it is struck, and the notes' when they are */
    case GN_TEMPO:
        c->beat_s = 60.0f / v;
        c->inc = p_inc(P_TURN / (8.0f * c->beat_s * P_SR));
        break;
    case GN_RUMBLE:                      /* never none: a floor that is only felt, to one that swallows the bar */
    case R_LEVEL:
        c->send_t = 0.9f * 3.2f * mix(0.3f, 1.45f, 0.01f * x[GN_RUMBLE]);
        c->rum_t = 0.28f * p_exp2(2.4f * (0.01f * x[GN_RUMBLE] - 0.5f)) * 0.01f * x[R_LEVEL];
        break;
    case GN_MURK:                        /* buried and shut, to near and half open */
        c->wide_t = p_exp2(2.0f * (0.01f * v - 0.5f));
        c->lev_t = p_exp2(2.4f * (0.01f * v - 0.5f));
        break;
    case GN_LINK: c->link_t = 0.01f * v; break;
    case R_TONE:
    case R_SWEEP:
        rumble_tone(c, 0.0f);
        break;
    case R_ROLL: c->roll_t = 0.01f * v; break;
    case R_DRIVE: c->rdrive = 0.1f * v; break;
    case R_LENGTH:
        c->cut = (uint32_t)(v * (0.001f * P_SR / (float)GN_CTRL)) + 1u;
        c->cut_at = 0;
        c->cut_e = 0.0f;
        break;
    case R_DUCK: c->rduck_t = 0.01f * v; break;
    case R_BACK: c->duck_i = 1.0f / (0.001f * v * P_SR); break;
    case R_LOW: p_svf_set(&c->rk0, v, 0.71f); break;
    case R_LATE: c->late = (uint32_t)(v * (0.001f * P_SR / (float)GN_CTRL)); break;
    case M_CUT: c->cut1 = v; break;
    case M_RES: c->res = 0.1f * v; break;
    case M_DRIVE: c->drive = 0.1f * v; break;
    case M_BED: c->bed_t = 0.0012f * v; break;
    case M_BCUT: c->cut2 = v; break;
    case M_DUCK: c->mduck_t = 0.01f * v; break;
    case M_CEIL: p_svf_set(&c->top_k, v, 1.07f); break;
    case M_LOW: p_svf_set(&c->low_k, v, 1.08f); break;
    case M_DETUNE: c->det = p_exp2(v * (1.0f / 1200.0f)); break;
    case M_TUNE: c->tune = p_exp2(v * (1.0f / 12.0f)); break;
    case L_OPENS: c->open_k = 1.0f / (0.001f * v * P_SR); break;
    default: break;
    }
    if (p == GN_TEMPO || p == L_SWAY)
        p_lfo_period(&c->sway, 4.0f * x[L_SWAY] * c->beat_s, P_SR / (float)GN_CTRL);
    if (p == GN_TEMPO || p == R_RTIME) {
        float n = x[R_RTIME] * 0.25f * c->beat_s * (P_SR / (float)GN_CTRL) + 0.5f;
        c->roll_n = n < (float)(GN_ROLL - 1u) ? (uint32_t)n : GN_ROLL - 1u;
    }
    if (p == M_TUNE)
        c->bend = c->tune;
    if (p == GN_TEMPO || p == L_FALL)
        c->link_d = p_fall(0.01f * x[L_FALL] * c->beat_s);
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p >= 0 && p < SK_DEEP)
        put(c, p, p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi));
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k >= 0 && k < SK_NK)
        put(c, k, mix((float)SK_PAR[k].lo, (float)SK_PAR[k].hi, v));
}

static uint32_t samples(float ms) { return (uint32_t)(0.001f * P_SR * ms + 0.5f); }

static void kick(sk_core *c, float vel)
{
    const float *x = c->val;
    float top = x[K_START], end = x[K_REST], knee = 1.3f * end, d = 0.1f * x[K_DRIVE];
    knee = knee < top ? knee : top;      /* most of the way in K_DROP, the last of it in 165 ms */
    c->k_ph = 0;
    c->k_n = 0;
    c->k_drop = samples(x[K_DROP]);
    c->k_settle = c->k_drop + samples(165.0f);
    c->k_hold = samples(x[K_HOLD]);
    c->k_late = samples(0.1f * x[K_CLATE]) + 1u;
    c->k_f = top;
    c->k_m1 = step2(log_2(knee / top) / (float)c->k_drop);
    c->k_m2 = step2(log_2(end / knee) / (0.165f * P_SR));
    c->k_amp = 0.95f * vel;
    c->k_at = 1.0f / (0.0001f * P_SR * x[K_ATTACK] + 1.0f);
    c->k_e = 1.0f;
    c->k_d = p_fall(0.001f * x[K_LENGTH]);
    c->k_dr = d;
    c->k_out = 0.01f * x[K_LEVEL] * 1.31f * p_soft(0.95f) / p_soft(0.95f * d);   /* as loud, however hard it is pushed */
    c->k_cd = p_fall(0.0001f * x[K_CLEN]);
    c->k_hc = p_op_coef(x[K_TONE]);
    c->duck_to = 1.0f;
    c->link_hit = 1.0f;
}

static float kick_run(sk_core *c)
{
    float y, n;
    if (c->k_n >= 1u << 30)
        return c->click = 0.0f;
    c->k_n++;
    if (c->k_n < c->k_drop)
        c->k_f *= c->k_m1;
    else if (c->k_n < c->k_settle)
        c->k_f *= c->k_m2;
    if (c->k_n >= c->k_hold)
        c->k_e *= c->k_d;
    c->k_ph += p_hz(c->k_f);
    y = p_sin(c->k_ph) * c->k_amp * c->k_e;
    if ((float)c->k_n * c->k_at < 1.0f)
        y *= (float)c->k_n * c->k_at;
    if (c->k_n == c->k_late)
        c->k_c = 0.00526f * c->k_amp * 0.01f * c->val[K_LEVEL] * c->val[K_CLICK];
    n = p_op_hp(&c->k_hp, c->k_hc, p_noise(&c->k_nz)) * c->k_c;
    c->click = n;
    c->k_c *= c->k_cd;
    if (c->k_e < 1e-6f && c->k_n > c->k_late && c->k_c < 1e-6f)
        c->k_n = 1u << 30;
    return c->k_out * p_soft(c->k_dr * y) + n;
}

static void murk(sk_core *c, uint32_t s, float vel)
{
    gn_voice *v = &c->v[c->vi];
    uint32_t s16 = s & 15u;
    float len = (0.545f + 0.455f * vel) * 0.001f * c->val[M_LENGTH], semi = s16 == 14u ? -2.0f : s16 == 9u ? 3.0f : 0.0f, bend = 0.0f;
    c->vi = (c->vi + 1u) % GN_VOICES;
    if ((s & 7u) == 6u)
        bend = s > 16u ? -2.0f : 3.0f;
    v->hz = 2.0f * F1 * p_exp2(semi * (1.0f / 12.0f));
    v->hz_to = v->hz * p_exp2(bend * (1.0f / 12.0f));
    v->hz_k = step2(bend * (1.0f / 12.0f) * (float)GN_CTRL / (0.2f * P_SR));   /* there in 200 ms */
    v->amp = 0.5f * vel + 0.14f;
    v->at = 0.0f;
    v->ak = 1.0f / (0.001f * c->val[M_ATTACK] * P_SR);   /* it leans in */
    v->dk = p_fall(len);
    v->fall = 0.01f * c->val[M_PLUCK];
    v->vel = vel;
}

/* what moves slowly, and the room's next sample */
static void tick(sk_core *c)
{
    uint32_t i;
    float sway, open2, late, y = 0.0f;
    const float *h;
    p_lfo_tick(&c->sway);
    sway = 0.5f + 0.5f * p_lfo_sin(&c->sway);
    c->open = mix(sway, 0.01f * c->val[L_DEPTH] * c->link_env, c->link);
    open2 = c->open * c->open;
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float fc = (c->cut1 + c->val[M_OPENS] * open2 + 90.0f * v->vel) * c->wide;
        if (v->hz_k > 1.0f ? v->hz < v->hz_to : v->hz > v->hz_to)
            v->hz *= v->hz_k;
        v->fall *= 0.9836f;              /* some 45 ms */
        p_svf_set(&v->k, fc * (0.75f + 0.95f * v->fall), c->res);
    }
    p_svf_set(&c->bed_k, (c->cut2 + c->val[M_BOPENS] * open2) * c->wide, 1.33f);
    /* the room: newest first, in one run */
    if (c->val[R_SWEEP] > 0.0f)
        rumble_tone(c, c->val[R_SWEEP] * swing(c, R_EVERY, R_SHAPE));
    c->bend = c->val[M_BEND] > 0.0f ? c->tune * p_exp2(c->val[M_BEND] * (1.0f / 12.0f) * swing(c, M_EVERY, M_SHAPE)) : c->tune;
    room_cut(c, 16u);
    c->room_g += (c->room_t - c->room_g) * 0.02f;
    c->w = c->w ? c->w - 1u : GN_HIST - 1u;
    late = c->roll[(c->roll_w + GN_ROLL - c->roll_n) % GN_ROLL];
    c->roll_g += (c->roll_t - c->roll_g) * 0.02f;
    c->roll[c->roll_w] = p_tidy(c->dry + 0.55f * c->roll_g * late);
    c->roll_w = c->roll_w + 1u < GN_ROLL ? c->roll_w + 1u : 0u;
    c->hist[c->w] = c->hist[c->w + GN_HIST] = c->dry + c->roll_g * late;
    h = c->hist + c->w + c->late;
    for (i = 0; i < GN_TAPS; i += 4u)
        y += c->ir[i] * h[i] + c->ir[i + 1u] * h[i + 1u] + c->ir[i + 2u] * h[i + 2u] + c->ir[i + 3u] * h[i + 3u];
    c->room_i = (c->room_g * y - c->room) * (1.0f / (float)GN_CTRL);
}

static float saw(uint32_t ph) { return (float)(int32_t)ph * (1.0f / 2147483648.0f); }

static float murk_run(sk_core *c)
{
    uint32_t i;
    float y = 0.0f, bed;
    for (i = 0; i < GN_VOICES; i++) {
        gn_voice *v = &c->v[i];
        float t, x;
        if (v->amp < 1e-6f)
            continue;
        v->ph += p_hz(v->hz * c->bend);
        v->ph2 += p_hz(v->hz * c->bend * c->det);
        t = saw(v->ph2);
        t = t < 0.0f ? -2.0f * t - 1.0f : 2.0f * t - 1.0f;
        x = p_svf_run(&v->f, &v->k, saw(v->ph) + t).lp;
        x = 1.13f * p_soft(c->drive * x);
        if (v->at < 1.0f)
            v->at += v->ak;
        else
            v->amp *= v->dk;
        y += x * v->amp * (v->at < 1.0f ? v->at : 1.0f);
    }
    y = p_svf_run(&c->low_f, &c->low_k, p_svf_run(&c->top_f, &c->top_k, y).lp).hp * 0.01f * c->val[M_LEVEL];
    c->bed_ph[0] += p_hz(F1 * c->bend);
    c->bed_ph[1] += p_hz(F1 * c->bend + 0.25f);
    c->bed_ph[2] += p_hz(65.5f * c->bend);
    bed = saw(c->bed_ph[0]) + saw(c->bed_ph[1]) + saw(c->bed_ph[2]);
    bed = p_svf_run(&c->bed_f, &c->bed_k, bed).lp;
    return y + c->bed * bed;
}

/* the blade has just crossed a stone of this ring: which one, or -1 */
static int struck(uint32_t rel, uint32_t inc)
{
    uint32_t s = rel / SLOT, at = s * SLOT + (s & 1u ? SWING : 0u);
    return rel - at < inc ? (int)s : -1;
}

static uint8_t byte_of(float x) { return (uint8_t)(255.0f * p_clamp(x, 0.0f, 1.0f)); }

/* what the screen draws: nothing here is heard */
static void scope(sk_core *c)
{
    const float x[4] = { c->t_kick, c->click, c->t_rum, c->t_murk };
    uint32_t i, at = (uint32_t)((uint64_t)(c->blade << 3) * GN_BINS >> 32);   /* eight beats a turn */
    for (i = 0; i < 4u; i++) {
        float a = x[i] < 0.0f ? -x[i] : x[i], e = c->sc_env[i] * (i < 2u ? 0.9985f : 0.9993f);   /* 15 and 32 ms: over the humps of a low note */
        c->sc_env[i] = e = p_tidy(a > e ? a : e);
        c->sc_max[i] = e > c->sc_max[i] ? e : c->sc_max[i];
    }
    if (at == c->sc_at)
        return;
    for (i = 0; i < 4u; i++) {
        c->sc[i][c->sc_at] = byte_of(p_sqrt(0.8f * c->sc_max[i]));
        c->sc_max[i] = 0.0f;
    }
    c->sc[SC_OPEN][c->sc_at] = byte_of(c->open * (1.0f / 1.6f));
    c->sc_at = at;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float k, r, m, y;
        int s;
        if ((s = struck(c->blade - c->a_kick, c->inc)) >= 0 && KICK[s] > 0.0f)
            kick(c, KICK[s]);
        if ((s = struck(c->blade - c->a_murk, c->inc)) >= 0 && MURK[s] > 0.0f)
            murk(c, (uint32_t)s, MURK[s]);
        c->blade += c->inc;
        c->turns += c->blade < c->inc;
        c->send += (c->send_t - c->send) * 0.001f;
        c->rum += (c->rum_t - c->rum) * 0.001f;
        c->link += (c->link_t - c->link) * 0.001f;
        c->wide += (c->wide_t - c->wide) * 0.001f;
        c->lev += (c->lev_t - c->lev) * 0.001f;
        c->bed += (c->bed_t - c->bed) * 0.001f;
        c->rduck += (c->rduck_t - c->rduck) * 0.001f;
        c->mduck += (c->mduck_t - c->mduck) * 0.001f;
        c->link_hit *= c->link_d;
        c->link_env += (c->link_hit - c->link_env) * c->open_k;
        c->duck_to = c->duck_to > c->duck_i ? c->duck_to - c->duck_i : 0.0f;
        c->duck += (c->duck_to - c->duck) * 0.015f;   /* 1.5 ms: no click of its own under the kick's */

        k = kick_run(c);
        c->dry = p_svf_run(&c->d2, &c->dk2, p_svf_run(&c->d1, &c->dk1, k).lp).lp;
        if (c->ct == 0)
            tick(c);
        if (++c->ct >= GN_CTRL)
            c->ct = 0;
        c->room = p_tidy(c->room + c->room_i);
        r = p_svf_run(&c->r0, &c->rk0, c->room * c->send).hp;   /* nothing under the kick's floor to drive */
        r = p_svf_run(&c->r1, &c->rk1, r).lp;
        r = p_svf_run(&c->r2, &c->rk2, p_soft(c->rdrive * r)).lp;
        m = murk_run(c);

        c->t_kick = 0.95f * k;
        c->t_rum = (1.0f - c->rduck * c->duck) * c->rum * r;
        c->t_murk = (1.0f - c->mduck * c->duck) * c->lev * m;
        scope(c);
        for (s = 0; s < 3; s++)
            c->solo[s] += (c->solo_t[s] - c->solo[s]) * 0.002f;
        y = p_dc_run(&c->dc, c->solo[0] * c->t_kick + c->solo[1] * c->t_rum + c->solo[2] * c->t_murk);
        lr[2u * i] = lr[2u * i + 1u] = 0.72f * p_soft(1.247f * y);
    }
}

int sk_step(const sk_core *c) { return (int)(c->blade / SLOT & 15u); }
