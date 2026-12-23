/* SPDX-License-Identifier: MPL-2.0 */
/* PLATTER's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "RUMBLE", "MURK", "TICK", "PING" };
const float SK_DEF[] = { 0.5f, 0.5f, 0.5f, 0.5f };

#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
#define LEVEL(n) { n, "%", "HOW DEEP IT IS CUT", 0, 200, 100, 0, FREE }
#define HITS(n, d) { n, "", "HOW MANY OF THE 16 SLICES IT HITS", 0, 16, (d), 0, FREE }
#define TURN(n, d) { n, "", "THE SAME HITS, STARTING ELSEWHERE", 0, 15, (d), 0, FREE }
#define TIDE(n, d) { n, "bars", "HOW LONG IT TAKES TO COME, GO AND COME AGAIN. 0: IT STAYS", 0, 128, (d), 0, FREE }
const sk_par SK_PAR[SK_DEEP] = {
    LEVEL("rumble.level"), LEVEL("murk.level"), LEVEL("tick.level"), LEVEL("ping.level"),
    LEVEL("kick.level"), LEVEL("dust.level"),

    { "kick.top", "Hz", "WHERE THE KICK FALLS FROM", 50, 600, 150, 0, FREE },
    { "kick.rest", "Hz", "WHERE IT LANDS: THE RED LINE'S OWN PITCH", 28, 90, 46, 0, FREE },
    { "kick.drop", "ms", "HOW LONG IT TAKES TO FALL", 5, 300, 34, 0, FREE },
    { "kick.length", "ms", "HOW LONG UNTIL IT IS GONE", 40, 900, 330, 0, FREE },
    { "kick.click", "%", "HOW LOUD THE CLICK ON THE FRONT IS", 0, 200, 60, 0, FREE },
    { "kick.drive", "x", "HOW HARD IT IS PUSHED. THE LINE GOES SQUARE", 10, 90, 14, 1, FREE },
    HITS("kick.hits", 4), TURN("kick.turn", 0),

    { "rumble.tone", "Hz", "WHERE THE RUMBLE SITS", 30, 160, 54, 0, FREE },
    { "rumble.swell", "ms", "HOW SLOWLY IT COMES BACK AFTER A KICK", 10, 900, 90, 0, FREE },
    { "rumble.grit", "x", "HOW HARD IT IS PUSHED", 10, 120, 26, 1, FREE },
    { "rumble.width", "", "A NOTE, OR A WHOLE ROOM OF IT", 3, 60, 14, 1, FREE },

    { "murk.tune", "st", "THE LOW NOTE, AND THE PING WITH IT", -12, 12, 0, 0, FREE },
    { "murk.tone", "Hz", "HOW FAR IT OPENS", 60, 3000, 260, 0, FREE },
    { "murk.resonance", "", "THE PEAK AT ITS EDGE", 5, 120, 32, 1, FREE },
    { "murk.length", "%", "HOW MUCH OF A 16TH IT LASTS", 20, 800, 220, 0, FREE },
    HITS("murk.hits", 3), TURN("murk.turn", 13),
    { "murk.moves", "%", "HOW OFTEN IT IS ANOTHER NOTE", 0, 100, 22, 0, FREE },
    TIDE("murk.tide", 34),

    { "tick.tone", "Hz", "NOTHING OF THE TICK UNDER THIS", 300, 7000, 2600, 0, FREE },
    { "tick.length", "ms", "A TICK, OR A HISS", 2, 400, 20, 0, FREE },
    HITS("tick.hits", 7), TURN("tick.turn", 3),
    { "tick.accent", "%", "HOW MUCH THE ONES BETWEEN ARE HELD BACK", 0, 100, 55, 0, FREE },
    TIDE("tick.tide", 46),

    { "ping.tune", "st", "HOW FAR OVER THE LOW NOTE IT IS", 0, 60, 41, 0, FREE },
    { "ping.metal", "%", "A PIPE, OR A SINE", 0, 200, 60, 0, FREE },
    { "ping.length", "ms", "HOW LONG IT RINGS", 10, 1500, 140, 0, FREE },
    HITS("ping.hits", 3), TURN("ping.turn", 6), TIDE("ping.tide", 27),

    { "dust.hiss", "%", "THE SURFACE UNDER IT ALL", 0, 200, 40, 0, FREE },
    { "dust.count", "", "HOW MANY SPECKS IN A BAR", 0, 120, 9, 0, FREE },

    { "needle.tone", "Hz", "HOW WORN THE NEEDLE IS", 150, 9000, 5200, 0, FREE },
    { "needle.second", "%", "ANOTHER NEEDLE IN THE SAME RING, OFF TO ONE SIDE", 0, 150, 30, 0, FREE },
    { "needle.behind", "/16", "HOW FAR BEHIND THE FIRST IT IS", 1, 15, 3, 0, NEEDS(N_SECOND, 0, 120) },
    { "needle.warp", "%", "THE HOLE IS OFF CENTRE: THE PITCH SWIMS ONCE A TURN", 0, 100, 14, 0, FREE },

    { "echo.level", "%", "HOW MUCH GOES INTO THE ROOM. IT GOES ON WHEN THE RECORD STOPS", 0, 200, 70, 0, FREE },
    { "echo.time", "/16", "HOW LATE IT COMES BACK", 1, 5, 3, 0, NEEDS(E_LEVEL, 0, 150) },
    { "echo.feedback", "%", "HOW OFTEN IT COMES BACK", 0, 98, 58, 0, NEEDS(E_LEVEL, 0, 150) },
    { "echo.tone", "Hz", "EACH ONE DARKER THAN THE LAST", 200, 8000, 1500, 0, NEEDS(E_LEVEL, 0, 150) },

    { "cut.plays", "", "WHAT A HELD WHITE KEY DOES", 0, CUTS - 1, CUT_ON, 0, FREE },
    { "cut.floor", "%", "THE LOW END STAYS WHERE IT WAS, WHATEVER YOU CUT", 0, 100, 100, 0, FREE },
    { "cut.swing", "%", "EVERY SECOND 16TH COMES LATE", 0, 100, 24, 0, FREE },
    { "cut.drift", "%", "HOW MUCH A NEW BAR IS NOT THE LAST ONE", 0, 100, 25, 0, FREE },

    { "deck.speed", "", "TURNS A MINUTE", 0, 2, 1, 0, FREE },
    { "deck.pitch", "%", "THE PITCH FADER. FASTER IS HIGHER, AS ON A DECK", -300, 200, 0, 1, FREE },
    { "deck.drag", "ms", "HOW SOON THE RECORD GIVES IN TO A HAND", 20, 3000, 380, 0, FREE },
    { "deck.run-up", "%", "THE SHORTEST WAY BACK TO THE ONE, IN BARS", 10, 400, 45, 0, FREE },
    { "deck.shove", "x", "HOW HARD A HAND SPINS IT, BACK OR ON", 2, 25, 10, 1, FREE },

    { "side", "", "ANOTHER SIDE: THE SAME SOUNDS, OTHER BARS", 0, 99, 0, 0, FREE },
    { "squeeze", "x", "HOW HARD IT ALL LEANS ON THE CEILING", 5, 60, 15, 1, FREE },
};
_Static_assert(PL_NVAL == SK_DEEP, "a value each");

/* the records in the crate: what each has that is not as the first has it. All Claude's */
const char *const PL_SOUND[PL_SOUNDS] = { "FIRST PRESSING", "RUN-OUT", "DUBPLATE", "TEST TONE", "WARPED" };
static const struct { uint8_t k, p; int16_t v; } SOUND[] = {
    /* the end of a side: slow, mostly surface and rumble */
    { 1, S_RPM, 0 }, { 1, S_PITCH, 200 }, { 1, K_TOP, 190 }, { 1, K_REST, 62 }, { 1, K_HITS, 4 }, { 1, K_LENGTH, 420 }, { 1, K_CLICK, 40 }, { 1, P_DUST, 170 }, { 1, D_COUNT, 21 }, { 1, D_HISS, 90 },
    { 1, R_TONE, 74 }, { 1, P_RUMBLE, 120 }, { 1, M_TUNE, 5 }, { 1, M_HITS, 5 }, { 1, M_LENGTH, 420 }, { 1, M_TONE, 420 }, { 1, T_HITS, 11 }, { 1, T_TONE, 3400 },
    { 1, I_LENGTH, 320 }, { 1, I_HITS, 5 }, { 1, C_SWING, 38 }, { 1, E_BACK, 72 }, { 1, N_WARP, 24 }, { 1, C_DRIFT, 40 },
    /* two kicks, a long murk, the room */
    { 2, S_PITCH, -120 }, { 2, K_REST, 50 }, { 2, K_LENGTH, 480 }, { 2, K_CLICK, 30 }, { 2, R_SWELL, 160 }, { 2, M_HITS, 2 }, { 2, M_TURN, 5 }, { 2, M_LENGTH, 560 }, { 2, M_TONE, 340 },
    { 2, P_MURK, 130 }, { 2, T_HITS, 5 }, { 2, T_LENGTH, 45 }, { 2, T_TONE, 1500 }, { 2, I_TUNE, 29 }, { 2, I_LENGTH, 90 }, { 2, I_METAL, 120 }, { 2, E_LEVEL, 130 }, { 2, E_BACK, 78 },
    { 2, E_TONE, 900 }, { 2, C_SWING, 45 }, { 2, N_SECOND, 55 },
    /* kick, rumble, tick, a sine. Nothing drifts */
    { 3, P_MURK, 0 }, { 3, K_TOP, 90 }, { 3, K_DROP, 60 }, { 3, K_CLICK, 110 }, { 3, P_RUMBLE, 135 }, { 3, R_GRIT, 50 }, { 3, T_HITS, 4 }, { 3, T_TURN, 2 }, { 3, T_TIDE, 0 },
    { 3, T_LENGTH, 9 }, { 3, I_METAL, 0 }, { 3, I_TUNE, 48 }, { 3, I_HITS, 5 }, { 3, I_LENGTH, 60 }, { 3, I_TIDE, 40 }, { 3, C_DRIFT, 6 }, { 3, C_SWING, 0 }, { 3, N_WARP, 0 }, { 3, P_DUST, 40 },
    { 3, N_BEHIND, 5 }, { 3, N_SECOND, 60 },
    /* left in the sun */
    { 4, S_PITCH, -60 }, { 4, N_WARP, 88 }, { 4, N_TONE, 2600 }, { 4, C_SWING, 62 }, { 4, M_HITS, 5 }, { 4, M_MOVES, 55 }, { 4, M_RESO, 60 }, { 4, T_HITS, 9 }, { 4, T_TONE, 1100 }, { 4, T_LENGTH, 34 },
    { 4, I_HITS, 4 }, { 4, I_LENGTH, 420 }, { 4, I_METAL, 25 }, { 4, I_TUNE, 34 }, { 4, C_DRIFT, 60 }, { 4, K_DRIVE, 24 }, { 4, N_BEHIND, 2 }, { 4, N_SECOND, 70 },
};
int pl_sound(int k, int p)
{
    uint32_t i;
    for (i = 0; i < sizeof SOUND / sizeof SOUND[0]; i++)
        if (SOUND[i].k == k && SOUND[i].p == p)
            return SOUND[i].v;
    return SK_PAR[p].def;
}

/* ----------------------------------------------------------------- numbers --- */
#define L_SCALE (P_SR / PL_HZ)           /* the parts count in 44.1 kHz samples; the lathe's are longer */
static uint32_t l_hz(float hz) { return p_hz(hz * L_SCALE); }
static float l_fall(float s) { return p_fall(s / L_SCALE); }
static float semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static float size_of(float x) { return x < 0.0f ? -x : x; }
static float hash(uint32_t a, uint32_t b, uint32_t c)   /* 0..1, always the same for the same three */
{
    uint32_t z = (a + 1u) * 2654435761u ^ (b + 1u) * 0x9E3779B1u ^ (c + 1u) * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 12; z *= 0x297A2D39u; z ^= z >> 15;
    return (float)(z >> 8) * (1.0f / 16777216.0f);
}
/* a square root near enough (the rounding's error is carried on, so what it gets wrong is not lost) */
static float root(float x)
{
    union { float f; uint32_t i; } u;
    u.f = x + 1e-12f;
    u.i = 0x1FBD1DF5u + (u.i >> 1);
    return 0.5f * (u.f + x / u.f);
}

int pl_step(int p, int v, int e)
{
    int d = e < 0 ? -1 : 1, n = e * d, wide = SK_PAR[p].hi - SK_PAR[p].lo > 220 && SK_PAR[p].lo >= 0 && !SK_PAR[p].dec;
    while (n-- > 0) {
        int a = v + (d < 0 ? -1 : 0), w = p == S_PITCH ? 5 : !wide ? 1 : a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
        v += d * w;
        if (w > 1 && p != S_PITCH)
            v = d > 0 ? v / w * w : (v + w - 1) / w * w;
    }
    return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
}

int pl_voice_of(int p)
{
    static const uint8_t FIRST[4] = { PL_RUMBLE, PL_MURK, PL_TICK, PL_PING };
    return p < SK_NK ? FIRST[p] : p == P_KICK || (p >= K_TOP && p <= K_TURN) ? PL_KICK : p == P_DUST || p == D_HISS || p == D_COUNT ? PL_DUST
         : p >= R_TONE && p <= R_WIDTH ? PL_RUMBLE : p >= M_TUNE && p <= M_TIDE ? PL_MURK : p >= T_TONE && p <= T_TIDE ? PL_TICK
         : p >= I_TUNE && p <= I_TIDE ? PL_PING : -1;
}

/* ------------------------------------------------------------- the pattern --- */
static float turns(const sk_core *c, int voice, float bar)
{
    int p = voice == PL_MURK ? M_TIDE : voice == PL_TICK ? T_TIDE : voice == PL_PING ? I_TIDE : -1;
    float at = voice == PL_MURK ? 0.02f : voice == PL_TICK ? 0.17f : 0.75f;
    return p < 0 || c->val[p] < 1.0f ? 0.5f : at + bar / c->val[p];
}

float pl_level(const sk_core *c, int voice, float bar)
{
    float x = turns(c, voice, bar);
    x -= (float)(int)x;
    return p_clamp((0.42f - 0.5f * p_sin((uint32_t)(x * 4294967040.0f) + 0x40000000u)) * 1.25f, 0.0f, 1.0f);
}

static int hits(const sk_core *c, int voice, int32_t bar, int s)
{
    static const uint8_t H[PL_VOICES] = { K_HITS, 0, M_HITS, T_HITS, I_HITS, 0 }, T[PL_VOICES] = { K_TURN, 0, M_TURN, T_TURN, I_TURN, 0 };
    int k = (int)c->val[H[voice]], turn = (int)c->val[T[voice]], on;
    uint32_t side = (uint32_t)c->val[S_SIDE];
    if (voice != PL_KICK) {              /* while it is away it turns: what comes back is not quite what left */
        int32_t gone = (int32_t)turns(c, voice, (float)bar);
        if (gone || side)
            turn += (int)(8.0f * hash((uint32_t)gone, (uint32_t)voice, side)) * (voice == PL_TICK ? 2 : 1);
    }
    on = (s + turn) * k % 16 < k;
    if (voice != PL_KICK && k && hash((uint32_t)(bar * 16 + s), (uint32_t)voice + 8u, side) < 0.0016f * c->val[C_DRIFT])
        on = !on;
    return on;
}

static void strike(sk_core *c, int voice, int32_t bar, int s)
{
    float a;
    uint32_t side = (uint32_t)c->val[S_SIDE];
    switch (voice) {
    case PL_KICK:
        c->k_rest += c->k_last;
        c->k_ph = 0;
        c->k_f = c->val[K_TOP] - c->val[K_REST];
        c->k_m = l_fall(0.001f * c->val[K_DROP]);
        c->k_d = l_fall(0.00042f * c->val[K_LENGTH]);
        c->k_n = 0;
        c->k_e = 1.0f;
        c->k_c = 0.004f * c->val[K_CLICK];
        c->k_dr = 0.1f * c->val[K_DRIVE];
        c->k_a = 0.0066f * c->val[P_KICK] / p_soft(c->k_dr);
        c->r_down = 110;
        break;
    case PL_MURK: {
        static const int8_t NOTE[8] = { 0, 3, -2, 5, 0, -5, 7, 1 };
        int st = hash((uint32_t)(bar >> 2) * 16u + (uint32_t)s, 31u, side) < 0.01f * c->val[M_MOVES] ?
                 NOTE[(int)(8.0f * hash((uint32_t)(bar >> 2) * 16u + (uint32_t)s, 32u, side))] : 0;
        c->m_inc = l_hz(49.0f * semis(c->val[M_TUNE] + (float)st));
        c->m_n = 0;
        c->m_len = (uint32_t)(20.48f * c->val[M_LENGTH]);
        c->m_v = c->due_v[voice];
        c->m_open = 1.0f;
        c->m_wide = 0.55f + 0.9f * hash((uint32_t)bar, (uint32_t)s, 33u);
        c->m_ct = 0;
        break;
    }
    case PL_TICK:
        a = s & 1 ? 1.0f - 0.0075f * c->val[T_ACCENT] : (s & 3) == 2 ? 1.0f : 1.0f - 0.005f * c->val[T_ACCENT];
        c->t_e = a * c->due_v[voice];
        c->t_d = l_fall(0.0004f * c->val[T_LENGTH]);
        p_svf_set(&c->t_k, c->val[T_TONE] * L_SCALE, 1.4f);
        break;
    case PL_PING:
        a = 49.0f * semis(c->val[M_TUNE] + c->val[I_TUNE]);
        a = a > 7000.0f ? 7000.0f : a;
        c->i_inc = l_hz(a);
        c->i_inc2 = l_hz(a * 1.4142f > 8500.0f ? 8500.0f : a * 1.4142f);
        c->i_e = c->due_v[voice] * (s & 1 ? 0.7f : 1.0f);
        c->i_d = l_fall(0.0004f * c->val[I_LENGTH]);
        c->i_at = 0.0f;
        c->i_m = c->val[I_METAL] * 0.006f * (P_TURN / 6.2831853f);
        break;
    default: break;
    }
}

/* ---------------------------------------------------------------- the lathe --- */
static void l_bar(sk_core *c)            /* it comes to a new bar */
{
    if (c->l_write && c->l_ring == c->head)
        c->full |= (uint8_t)(1u << c->head);
    if (c->cutting) {
        int i;
        c->last = c->full ? c->head : (uint8_t)(PL_RINGS - 1);
        c->head = (uint8_t)((c->head + 1u) & (PL_RINGS - 1u));
        for (i = 0; i < 16; i++)         /* what a hand has cut goes along */
            *(volatile uint8_t *)&c->cut[c->head][i] = c->cut[c->last][i];
        c->full &= (uint8_t)~(1u << c->head);
        c->score[c->head] = c->count++;
        c->l_ring = c->head;
        c->l_write = 1;
        c->seq[c->l_pos >> PL_BITS & 15] = c->head;
    } else {
        c->l_ring = (uint8_t)c->lock;
        c->l_write = c->redo > 0;
        c->seq[c->l_pos >> PL_BITS & 15] = (uint8_t)c->lock;
    }
}

static void l_step(sk_core *c, int s)
{
    int32_t bar = c->score[c->l_ring];
    int v;
    for (v = 0; v < PL_VOICES; v++) {
        float a;
        if (v == PL_RUMBLE || v == PL_DUST || !hits(c, v, bar, s))
            continue;
        a = pl_level(c, v, (float)bar + (float)s * 0.0625f);
        if (v != PL_KICK && a <= 0.0f)
            continue;
        c->due[v] = 1 + (v != PL_KICK && (s & 1) ? (int32_t)(13.6f * c->val[C_SWING]) : 0);
        c->due_v[v] = a;
        c->due_s[v] = s;
    }
    c->r_lv = 0.01f * c->val[P_RUMBLE];
    c->r_up = 1.0f - l_fall(0.001f * c->val[R_SWELL]);
    p_svf_set(&c->r_lpk, c->val[R_TONE] * (3.0f + 0.05f * c->val[R_GRIT]) * L_SCALE, 0.7f);
    p_svf_set(&c->r_k, c->val[R_TONE] * L_SCALE, 0.1f * 28.0f / (0.1f * c->val[R_WIDTH] + 0.5f));
}

static float l_sound(sk_core *c)
{
    float y[PL_VOICES], x = 0.0f, a;
    int v;
    for (v = 0; v < PL_VOICES; v++)
        if (c->due[v] && !--c->due[v])
            strike(c, v, c->score[c->l_ring], c->due_s[v]);

    /* the kick: a sine that falls, and a grain of noise */
    c->k_f *= c->k_m;
    c->k_ph += l_hz(c->val[K_REST] + c->k_f);
    a = c->k_n < 20u ? (float)c->k_n * 0.05f : 1.0f;
    c->k_n += c->k_n < 1000000u;
    c->k_e *= c->k_n > 500u ? c->k_d : 1.0f;
    c->k_e = p_tidy(c->k_e);
    y[PL_KICK] = c->k_a * p_soft(c->k_dr * a * c->k_e * p_sin(c->k_ph));
    c->k_last = y[PL_KICK] + c->k_rest;
    c->k_rest = p_tidy(c->k_rest * 0.96f);
    y[PL_KICK] = c->k_last + p_svf_run(&c->k_hp, &c->k_hpk, p_noise(&c->nz)).hp * c->k_c;
    c->k_c = p_tidy(c->k_c * 0.982f);

    /* the rumble: noise round one low note, out of the kick's way */
    if (c->r_down) {
        c->r_down--;
        c->r_e *= 0.95f;
    } else
        c->r_e += c->r_up * (1.0f - c->r_e);
    a = p_svf_run(&c->r_bp, &c->r_k, p_noise(&c->nz) * 0.5f).bp * c->r_k.k;
    a = p_svf_run(&c->r_lp, &c->r_lpk, p_soft(a * c->val[R_GRIT])).lp * c->r_e;
    y[PL_RUMBLE] = c->r_lv * (0.24f / (0.55f + 0.009f * c->val[R_GRIT])) * a;

    /* the murk: a low saw and its sine, shut in */
    if (!(c->m_ct++ & 31u)) {
        float open = c->m_wide * (0.35f + 0.65f * c->m_open);
        c->m_open *= 0.988f;
        p_svf_set(&c->m_k, p_clamp(c->val[M_TONE] * open, 40.0f, 7000.0f) * L_SCALE, 0.1f * c->val[M_RESO]);
    }
    c->m_ph += c->m_inc;
    a = c->m_n < c->m_len ? c->m_v : 0.0f;
    c->m_n += c->m_n < 1000000u;
    c->m_a = p_tidy(c->m_a + (a - c->m_a) * (a > c->m_a ? 0.012f : 0.003f));
    a = (float)(int32_t)(2u * c->m_ph) * (1.0f / 2147483648.0f);
    a = 0.6f * p_svf_run(&c->m_f, &c->m_k, a).lp + 0.35f * p_sin(2u * c->m_ph);
    y[PL_MURK] = 0.0031f * c->val[P_MURK] * c->m_a * p_soft(a);

    /* the tick, the ping */
    y[PL_TICK] = 0.0021f * c->val[P_TICK] * c->t_e * p_svf_run(&c->t_f, &c->t_k, p_noise(&c->nz)).hp;
    c->t_e = p_tidy(c->t_e * c->t_d);
    c->i_ph += c->i_inc;
    c->i_ph2 += c->i_inc2;
    c->i_at += c->i_at < 1.0f ? 1.0f / 24.0f : 0.0f;
    y[PL_PING] = 0.0017f * c->val[P_PING] * c->i_at * c->i_e * p_sin(c->i_ph + p_pm(c->i_m * c->i_e * p_sin(c->i_ph2)));
    c->i_e = p_tidy(c->i_e * c->i_d);

    /* the dust: specks, and the surface */
    a = p_noise(&c->nz);
    y[PL_DUST] = 0.00006f * c->val[D_HISS] * a;
    if ((float)(c->nz >> 8) * (32768.0f / 16777216.0f) < c->val[D_COUNT])
        y[PL_DUST] += p_noise(&c->nz) * 0.22f;
    y[PL_DUST] *= 0.01f * c->val[P_DUST];
    for (v = 0; v < PL_VOICES; v++)
        if (!(c->mute >> v & 1u))
            x += y[v];
    return x;
}

static void l_run(sk_core *c)            /* one sample of groove */
{
    int32_t i = c->l_pos & PL_MASK, q;
    float x, w;
    if (!i)
        l_bar(c);
    if (!(i & (PL_STEP - 1)))
        l_step(c, i >> PL_SBITS);
    x = l_sound(c);
    if (c->l_write) {
        c->shelf = p_tidy(c->shelf + c->shelf_c * (x - c->shelf));
        x = 5.0f * x - 4.0f * c->shelf;  /* the highs are cut five times as deep */
        x = p_clamp(x, -0.99f, 0.99f);
        w = p_clamp(x + 0.9f * c->err, -1.0f, 1.0f);
        q = (int32_t)(127.0f * root(size_of(w)) + 0.5f);
        q = q > 127 ? 127 : q;
        q = w < 0.0f ? -q : q;
        c->err = w - c->dec[q + 128];
        *(volatile int8_t *)&c->groove[c->l_ring * PL_RING + i] = (int8_t)q;
    }
    if (c->redo > 0)
        c->redo--;
    c->l_pos++;
}

/* --------------------------------------------------------------- the needle --- */
static int same(const pl_map *a, const pl_map *b) { return a->ring == b->ring && a->off == b->off && a->back == b->back; }

static float read_at(const sk_core *c, const pl_map *m, int32_t i, float f)
{
    const int8_t *g = c->groove + m->ring * PL_RING;
    float a, b, d, e, k1, k2, k3;
    if (m->back) {
        i = m->off - i - 1;
        f = 1.0f - f;
    } else
        i += m->off;
    a = c->dec[128 + g[(i - 1) & PL_MASK]];
    b = c->dec[128 + g[i & PL_MASK]];
    d = c->dec[128 + g[(i + 1) & PL_MASK]];
    e = c->dec[128 + g[(i + 2) & PL_MASK]];
    k1 = 0.5f * (d - a);
    k2 = a - 2.5f * b + 2.0f * d - 0.5f * e;
    k3 = 0.5f * (e - a) + 1.5f * (b - d);
    return ((k3 * f + k2) * f + k1) * f + b;
}

static float needle(sk_core *c, pl_needle *n, int32_t i, float f)
{
    float y = read_at(c, &n->now, i, f);
    if (n->fade > 0.0f) {
        y += n->fade * (read_at(c, &n->was, i, f) - y);
        n->fade -= 1.0f / 90.0f;
    }
    return y;
}

static void put_on(pl_needle *n, const pl_map *m, int smooth)
{
    if (same(&n->now, m))
        return;
    n->was.ring = n->now.ring;
    n->was.off = n->now.off;
    n->was.back = n->now.back;
    n->now.ring = m->ring;
    n->now.off = m->off;
    n->now.back = m->back;
    n->fade = smooth ? 1.0f : 0.0f;
}

/* the needle has come to another 16th (st, counted from the start), or a hand has moved it: where does it read now? */
static void remap(sk_core *c, int32_t st, int smooth)
{
    int s = st & 15, e;
    pl_map m;
    m.ring = c->ring;
    m.off = 0;
    m.back = 0;
    if (c->key >= 0 && c->key_up && st != c->key_from && (st - c->key_from > 0 || c->rate < 0.0f))
        c->key = -1;
    if (c->key >= 0 && st >= c->key_from) {
        int mode = (int)c->val[C_MODE], d = (int)(st - c->key_from), k;
        k = (mode == CUT_ON ? c->key + d : mode == CUT_AGAIN ? c->key : c->key - d) & 15;
        c->cut[c->ring][s] = (uint8_t)(k == s && mode != CUT_BACK ? 0 : 128 | k | (mode == CUT_BACK ? 16 : 0));
    }
    put_on(&c->n_low, &m, smooth);
    e = c->cut[c->ring][s];
    if (e) {
        int k = e & 15;
        /* what the lathe has not come to in this ring is taken from the one before */
        if (c->l_ring == c->ring && c->cutting && c->l_write && c->l_pos >> PL_BITS == st >> 4 && (c->l_pos & PL_MASK) < (k + 1) * PL_STEP) {
            if (c->full >> c->last & 1u)
                m.ring = c->last;
            else
                e = 0;
        }
        if (e & 16) {
            m.back = 1;
            m.off = (st + k + 1) * PL_STEP;
        } else if (e)
            m.off = (k - s) * PL_STEP;
    }
    put_on(&c->n_top, &m, smooth || c->n_top.now.off || c->n_top.now.back || m.off || m.back);
    c->map_step = st;
}

/* ---------------------------------------------------------------- the hand --- */
/* let go: the record comes up so that a one of its own falls on a one of the clock's. The way there is a cubic: it starts at the
 * speed the hand left it at, ends at the clock's, and is as long as it has to be */
static void land(sk_core *c)
{
    int32_t p = c->at & PL_MASK, left = PL_RING - (c->clock & PL_MASK), t, d;
    float r = c->drag, r1 = p_clamp(r, 0.0f, 1.0f), lo = 0.22f + 0.33f * r1, hi = 0.8f + 0.22f * p_clamp(r, 0.0f, 1.6f), least = 327.68f * c->val[S_UP];
    int i, k;
    for (i = 0; i < 9; i++) {
        t = left + i * PL_RING;
        if ((float)t < least)
            continue;
        for (k = 0; k < 9; k++) {
            float q;
            d = PL_RING - p + k * PL_RING;
            q = (float)d / (float)t;
            if (q >= lo && q <= hi) {
                c->landing = 1;
                c->l_from = c->clock;
                c->l_len = t;
                c->l_at = c->at;
                c->l_dist = d;
                c->l_slope = r;
                return;
            }
        }
    }
}

void pl_drag(sk_core *c, int how)
{
    if (how < 0 || how >= DRAGS || how == c->hand)
        return;
    c->hand = how;
    if (how)
        c->landing = 0;
    else if (c->motor)
        land(c);
}

void pl_motor(sk_core *c, int on)
{
    if (on == c->motor)
        return;
    c->motor = on;
    if (!on)
        c->landing = 0;
    else if (!c->hand)
        land(c);
}

void pl_key(sk_core *c, int k, int down)
{
    if (!down) {
        if (k == c->key)
            c->key_up = 1;
        return;
    }
    c->key = k & 15;
    c->key_up = 0;
    c->key_from = c->map_step;
    if ((c->at & (PL_STEP - 1)) >= PL_STEP / 2 && size_of(c->drag) > 0.4f)
        c->key_from++;                   /* nearly the next one: that is the one the hand meant */
    else
        remap(c, c->map_step, 1);
}

int pl_age(const sk_core *c, int ring) { return (c->head - ring) & (PL_RINGS - 1); }
int pl_ring_of(const sk_core *c, int age)
{
    int r = (c->head - age) & (PL_RINGS - 1);
    return age < 0 || age >= PL_RINGS || (age && !(c->full >> r & 1u)) ? -1 : r;
}

static void to_ring(sk_core *c, int r)
{
    c->lock = r;
    c->ring = (uint8_t)r;
    c->seq[c->at >> PL_BITS & 15] = (uint8_t)r;
    remap(c, c->map_step, 1);
}

void pl_ring(sk_core *c, int d)
{
    int r = pl_ring_of(c, pl_age(c, c->ring) - d);
    c->cutting = 0;
    c->lock = c->ring;
    if (r >= 0)
        to_ring(c, r);
}

void pl_lathe(sk_core *c, int on)
{
    if (!on && c->cutting)
        c->lock = c->ring;
    c->cutting = (uint8_t)(on != 0);
}

void pl_heal(sk_core *c)
{
    int i;
    for (i = 0; i < 16; i++)
        *(volatile uint8_t *)&c->cut[c->ring][i] = 0;
    if (c->cutting)
        for (i = 0; i < 16; i++)
            *(volatile uint8_t *)&c->cut[c->head][i] = 0;
    c->key = -1;
    remap(c, c->map_step, 1);
}

void pl_start(sk_core *c, int bar)
{
    c->count = bar;
    c->score[c->head] = bar;
}

void pl_check(sk_core *c, int p)
{
    int v = pl_voice_of(p);
    if (v >= 0)
        c->mute = (uint8_t)~(1u << v);
    if (p == S_DOWN || p == S_PUSH || p == S_UP || p == C_MODE || p == C_FLOOR)
        c->demo = 1 + p;
}

/* ------------------------------------------------------------------ values --- */
static void put(sk_core *c, int p, float v)
{
    c->val[p] = v;
    if (p == N_TONE)
        p_svf_set(&c->tone_k, v, 0.7f);
    if (p == E_TONE)
        c->e_c = p_op_coef(2.0f * v);    /* (at half the rate) */
    if (p == E_BACK)
        c->e_back = 0.01f * v;
    if (p == E_LEVEL)
        c->e_send = 0.022f * v;
    if (p == N_SECOND)
        c->second = 0.013f * v;
    if (p == S_SQUEEZE) {
        c->dr = 0.1f * v;
        c->dr_out = 0.32f / p_soft(0.55f * c->dr);   /* harder, not louder: a middling sound comes out as it went in */
        c->dr_out = c->dr_out > 0.98f ? 0.98f : c->dr_out;
    }
    if (pl_voice_of(p) >= 0 || p == C_SWING || p == C_DRIFT || p == S_SIDE) {
        if (!c->cutting) {               /* a ring that only goes round is cut again, once round, with what was turned */
            c->redo = PL_RING;
            c->l_ring = c->ring;
            c->l_write = 1;
        }
    }
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p >= 0 && p < SK_DEEP)
        put(c, p, p_clamp((float)v, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi));
}

void sk_set(sk_core *c, int k, float v)
{
    if (k >= 0 && k < SK_NK)
        put(c, k, 200.0f * p_clamp(v, 0.0f, 1.0f));
}

static float speed(const sk_core *c)
{
    static const float RPM[3] = { 0.5f, 1.0f, 1.35f };   /* 16 2/3, 33 1/3, 45 */
    return RPM[(int)c->val[S_RPM]] * (1.0f + 0.001f * c->val[S_PITCH]);
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int32_t i;
    sk_zero(c, sizeof *c);
    c->groove = (int8_t *)mem;
    sk_zero(mem, PL_RINGS * PL_RING);
    c->nz = seed * 77u + 1u;
    for (i = -128; i < 128; i++)
        c->dec[i + 128] = (float)(i < 0 ? -i * i : i * i) * (1.0f / 16129.0f);
    c->cutting = 1;
    c->motor = 1;
    c->key = -1;
    c->head = c->ring = PL_RINGS - 1;
    c->last = PL_RINGS - 1;
    for (i = 0; i < 16; i++)
        *(volatile uint8_t *)&c->seq[i] = PL_RINGS - 1;
    c->clock = c->at = c->l_pos = PL_ZERO;
    c->bar = (PL_ZERO >> PL_BITS) - 1;
    c->map_step = -1;
    c->shelf_c = p_op_coef(3000.0f * L_SCALE);
    c->de_c = p_op_coef(600.0f);
    c->lo_c = p_op_coef(170.0f);
    c->s_c = p_op_coef(260.0f);
    p_svf_set(&c->k_hpk, 1500.0f * L_SCALE, 0.8f);
    p_svf_set(&c->t_k, 3000.0f * L_SCALE, 1.2f);
    p_svf_set(&c->m_k, 200.0f, 1.0f);
    p_svf_set(&c->r_lpk, 200.0f * L_SCALE, 0.7f);
    p_svf_set(&c->r_k, 54.0f * L_SCALE, 1.0f);
    p_svf_set(&c->hp_k, 21.0f, 0.7f);
    for (i = 0; i < SK_DEEP; i++)
        put(c, (int)i, (float)SK_PAR[i].def);
    c->base = speed(c);
    c->drag = 1.0f;
    c->e_t = 0.0f;
}

/* ------------------------------------------------------------------- render --- */
static void tick(sk_core *c)
{
    static const float SPEED[DRAGS] = { 1.0f, 0.5f, 0.25f, 0.0625f, 0.015625f, 0.0f, 0.0f };
    float to;
    if (c->demo) {                       /* the check's hand: a bar in every four */
        int p = c->demo - 1, on = (c->clock >> PL_BITS & 3) == 1;
        if (p == C_MODE || p == C_FLOOR) {
            if (on != (c->key >= 0))
                pl_key(c, on ? 6 : c->key, on);
        } else
            pl_drag(c, on ? p == S_PUSH ? DRAG_BACK : DRAG_LINE : DRAG_NONE);
    }
    c->base += (speed(c) - c->base) * 0.0032f;   /* a heavy platter: a quarter of a second */
    c->inc = c->base * (PL_HZ / P_SR);
    if (c->landing) {
        int32_t gone = c->clock - c->l_from;
        if (gone >= c->l_len) {          /* there: at one with the clock */
            c->landing = 0;
            c->landed++;
            c->at = (c->at & ~PL_MASK) + (c->clock & PL_MASK);
            c->at_f = c->clock_f;
            c->drag = 1.0f;
            c->rate = c->inc;
        } else {
            float t = (float)c->l_len, u = ((float)gone + (float)c->clock_f * (1.0f / P_TURN) + (float)PL_CTRL * c->inc) / t, q = (float)c->l_dist / t, f;
            f = u >= 1.0f ? q + (u - 1.0f) : u * ((u * u - 2.0f * u + 1.0f) * c->l_slope + u * (3.0f - 2.0f * u) * q + (u * u - u));
            c->rate = (f * t - (float)(c->at - c->l_at) - (float)c->at_f * (1.0f / P_TURN)) * (1.0f / (float)PL_CTRL);
            c->drag = c->rate / c->inc;
        }
    } else if (c->hand || !c->motor) {
        to = !c->hand ? 0.0f : c->hand == DRAG_BACK ? -0.1f * c->val[S_PUSH] : c->hand == DRAG_PUSH ? 1.0f + 0.04f * c->val[S_PUSH] : SPEED[c->hand];
        c->drag += (to - c->drag) * (32000.0f / P_SR) / (c->val[S_DOWN] + 1.0f);
        if (size_of(c->drag) < 0.0004f && to == 0.0f)
            c->drag = 0.0f;
        c->rate = c->inc * c->drag;
    } else {
        c->drag = 1.0f;
        c->rate = c->inc;
    }
    c->lead = PL_LEAD + (c->drag < 1.0f ? (int32_t)(560.0f * (1.0f - size_of(c->drag > -1.0f ? c->drag : 1.0f))) : 0);
    c->e_to = c->val[E_TIME] * 0.1125f * 0.5f * P_SR / (c->base > 0.2f ? c->base : 0.2f);
    while (c->e_to * 1.34f > (float)(PL_ECHO - 8u))
        c->e_to *= 0.5f;
    if (c->e_t == 0.0f)
        c->e_t = c->e_to;
}

static void go_on(int32_t *at, uint32_t *f, float by)   /* a place, moved */
{
    int32_t w = (int32_t)by;
    uint32_t d;
    if (by < (float)w)
        w--;
    d = (uint32_t)((by - (float)w) * 4294967040.0f);
    *at += w;
    *f += d;
    if (*f < d)
        ++*at;
}

static float tap(const sk_core *c, float t)
{
    uint32_t n = (uint32_t)t;
    float f = t - (float)n, a = (float)c->echo[(c->e_w - n) & (PL_ECHO - 1u)], b = (float)c->echo[(c->e_w - n - 1u) & (PL_ECHO - 1u)];
    return (a + f * (b - a)) * (1.0f / 16384.0f);
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x, xc, f, w, l, r, y2, a, b;
        int32_t bar, p, st;
        int k;
        if (!c->ct)
            tick(c);
        c->ct = c->ct + 1u < PL_CTRL ? c->ct + 1u : 0u;

        go_on(&c->clock, &c->clock_f, c->inc);
        go_on(&c->at, &c->at_f, c->rate);
        /* dragged, it cuts further ahead: the red line is there right across the screen */
        while (c->l_pos < c->at + c->lead)
            l_run(c);
        bar = c->at >> PL_BITS;

        /* where the needle is: the hole is off centre, so it falls behind and catches up, once a turn */
        w = 1.9f * c->val[N_WARP] * (1.0f - p_sin(((uint32_t)c->at << (32 - PL_BITS)) + 0x40000000u));
        f = (float)(c->at_f >> 8) * (1.0f / 16777216.0f) - w;
        k = (int)f;
        k -= f < (float)k;
        f -= (float)k;
        p = c->at + k;
        if (bar != c->bar) {
            int32_t was = c->score[c->ring];
            int next;
            c->bar = bar;
            c->ring = c->seq[bar & 15];
            next = (int)(c->score[c->ring] - was);
            st = p >> PL_SBITS;
            remap(c, st, !(next == 1 || next == -1));
        }
        st = p >> PL_SBITS;
        if (st != c->map_step)
            remap(c, st, 1);

        x = needle(c, &c->n_low, p, f);
        xc = same(&c->n_low.now, &c->n_top.now) && c->n_top.fade <= 0.0f && c->n_low.fade <= 0.0f ? x : needle(c, &c->n_top, p, f);
        c->heard = xc;
        /* cut again: the low end from where it was, the rest from the slice */
        c->lo[0] += c->lo_c * (x - c->lo[0]);
        c->lo[1] += c->lo_c * (c->lo[0] - c->lo[1]);
        c->lo[2] += c->lo_c * (xc - c->lo[2]);
        c->lo[3] += c->lo_c * (c->lo[2] - c->lo[3]);
        x = xc + 0.01f * c->val[C_FLOOR] * (c->lo[1] - c->lo[3]);
        c->de = p_tidy(c->de + c->de_c * (x - c->de));
        x = 0.2f * x + 0.8f * c->de;
        x = p_svf_run(&c->tone, &c->tone_k, x).lp;

        /* the second needle: the same ring, some 16ths behind, without the bass */
        y2 = 0.0f;
        if (c->second > 0.0f) {
            pl_map m;
            int32_t q = p - (int32_t)c->val[N_BEHIND] * PL_STEP;
            m.ring = q >> PL_BITS == p >> PL_BITS ? c->ring : c->seq[q >> PL_BITS & 15];
            m.off = 0;
            m.back = 0;
            y2 = read_at(c, &m, q, f);
            c->s_de = p_tidy(c->s_de + c->de_c * (y2 - c->s_de));
            y2 = 0.2f * y2 + 0.8f * c->s_de;
            c->s_lo = p_tidy(c->s_lo + c->s_c * (y2 - c->s_lo));
            y2 = c->second * (y2 - c->s_lo);
        }

        /* the room, at half the rate: each time round a little darker */
        c->e_hp = p_tidy(c->e_hp + c->s_c * (x - c->e_hp));
        c->e_in += 0.5f * (x - c->e_hp + 0.4f * y2);
        if (c->odd ^= 1u) {
            c->el1 = c->el;
            c->er1 = c->er;
            c->e_t += p_clamp((c->e_to - c->e_t) * 0.0006f, -0.3f, 0.3f);
            c->el = tap(c, c->e_t);
            c->er = 0.8f * tap(c, c->e_t * 1.3333f);
            c->e_lp = p_tidy(c->e_lp + c->e_c * (c->el - c->e_lp));
            a = p_soft(c->e_send * c->e_in + c->e_back * c->e_lp) * 16384.0f;
            c->e_in = 0.0f;
            c->e_w++;
            c->echo[c->e_w & (PL_ECHO - 1u)] = (int16_t)a;
            a = 0.5f * (c->el + c->el1);
            b = 0.5f * (c->er + c->er1);
        } else {
            a = c->el;
            b = c->er;
        }
        x = p_svf_run(&c->hp, &c->hp_k, x).hp;   /* what is too slow to hear is only for the eye */
        l = x + 0.35f * y2 + a;
        r = x + y2 + b;
        lr[2u * i] = c->dr_out * p_soft(c->dr * l);
        lr[2u * i + 1u] = c->dr_out * p_soft(c->dr * r);
    }
}

int sk_step(const sk_core *c) { return (int)(c->at >> PL_SBITS & 15); }
