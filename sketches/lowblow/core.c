/* SPDX-License-Identifier: MPL-2.0 */
/* LOW BLOW's sound core. See core.h. Nobody has heard it. */
#include "core.h"

/* K4 is how much CHITIN comes */
const char *const SK_KNOB[] = { "DRIFT", "SPACE", "WHOMP", "CHITIN" };
const float SK_DEF[] = { 0.2f, 0.55f, 0.5f, 0.5f };

/* ------------------------------------------------------------------ draws --- */
/* one stateless draw a (seed, salt, pass, step): a new draw anywhere moves no other */
static uint32_t lb_hash(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15;
    h = (h ^ c * 0xC2B2AE3Du) * 0x2C1B3C6Du;
    h ^= h >> 12;
    h = (h ^ (d + 0x165667B1u) * 0x27D4EB2Fu) * 0x297A2D39u;
    h ^= h >> 15;
    return h;
}
static float lb_hf(uint32_t h) { return (float)(h >> 8) * (1.0f / 16777216.0f); }

/* the authored weights (Grids' idea: a level a step, its value moves it a little). A weight of 0 never sounds and is
 * never drawn again.
 * The hats: the off-beats always, then the 'a' of each beat, then the 'e'; never on the beat, under the kick. With TOP
 * fixed at 0.55 (it was a knob): 8 a bar at home, two of them ticks.
 * The whomp: three places, one a beat each, so its rest falls a beat later each bar: the first always; at DRIFT 1 the
 * second rests about one time in five, the third two in five (at home it always rests): two notes a bar and two thirds.
 * The smear: five places, one a backbeat; SMEAR lets one more of them in each quarter of its turn at home (two of five
 * at 0, four at the middle, all five at 1), in the order 0 and 2, 3, 1, 4 */
static const float W_HATS[16] = { 0.0f, 0.35f, 1.20f, 0.55f, 0.0f, 0.35f, 1.20f, 0.55f,
                                  0.0f, 0.35f, 1.20f, 0.55f, 0.0f, 0.35f, 1.20f, 0.60f };
static const float W_LOW[3] = { 1.00f, 0.75f, 0.65f };
static const float W_SM[5] = { 1.20f, 0.60f, 0.90f, 0.75f, 0.45f };
static const float *const W_OF[LB_NLOOP] = { W_HATS, W_LOW, W_SM };
static const uint32_t LOOP_LEN[LB_NLOOP] = { 16u, 3u, 5u };

/* the start, and home: what DRIFT draws away from (values, then colours). The hats as before. The whomp rests on its
 * third place (x x . against the bar's four beats: a 3-bar cycle), its first the strongest and the most dragged. The
 * smear's colours keep its band low in the upper mids. Drawn away, the hats open, the whomp's rests move and now and
 * then it leans up a minor third, the smear comes and goes on other backbeats, its band higher or lower */
static const float V0[LB_NLOOP][LB_MAXLEN] = {
    { 0.5f, 0.67f, 0.5f, 0.5f, 0.5f, 0.8f, 0.5f, 0.9f, 0.5f, 0.6f, 0.5f, 0.7f, 0.5f, 1.0f, 0.5f, 0.9f },
    { 0.5f, 0.6f, 0.15f },
    { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f } };
static const float C0[LB_NLOOP][LB_MAXLEN] = {
    { 0.5f, 0.2f, 0.1f, 0.3f, 0.5f, 0.85f, 0.15f, 0.4f, 0.5f, 0.9f, 0.1f, 0.2f, 0.5f, 0.5f, 0.4f, 0.4f },
    { 0.6f, 0.2f, 0.4f },
    { 0.3f, 0.5f, 0.2f, 0.45f, 0.6f } };

/* what a step is, as heard: DRIFT of the way from home to what its loop holds (read now: a turn is heard on the next
 * step, and DRIFT 0 is home exactly, whatever the loops hold) */
static float ev(const sk_core *c, int l, int i) { return V0[l][i] + c->spread * (c->v[l][i] - V0[l][i]); }
static float ew(const sk_core *c, int l, int i) { return C0[l][i] + c->spread * (c->w[l][i] - C0[l][i]); }

static int hat_on(const sk_core *c, int i)
{
    return W_HATS[i] > 0.0f && W_HATS[i] + 0.6f * (ev(c, LB_HATS, i) - 0.5f) > 0.85f - 0.45f * c->top;
}
static int hat_is_tick(const sk_core *c, int i) { return (i & 3) != 2 && ew(c, LB_HATS, i) > 0.8f; }
static int low_on(const sk_core *c, int i) { return W_LOW[i] + 0.5f * (ev(c, LB_LOW, i) - 0.5f) > 0.6f; }
static int sm_on(const sk_core *c, int i) { return W_SM[i] + 0.35f * (ev(c, LB_SM, i) - 0.5f) > c->sm_thr; }
static int on_at(const sk_core *c, int lane, int i)
{
    return lane == LB_HATS ? hat_on(c, i) : lane == LB_LOW ? low_on(c, i) : sm_on(c, i);
}

/* the loop comes round to a step: with DRIFT's chance it draws two new values (Marbles' DEJA VU). The chance's draw is
 * the same at any DRIFT, so more DRIFT re-draws more of them. A redraw is counted (and marked on the screen) only when it
 * is heard: the step begins or stops sounding, or it sounds and its colour moved by a quarter */
static void visit(sk_core *c, int lane, int i)
{
    uint32_t b = (uint32_t)lane * 4u, p = c->pass[lane];
    if (W_OF[lane][i] > 0.0f && c->p_redraw > 0.0f && lb_hf(lb_hash(c->seed, b, p, (uint32_t)i)) < c->p_redraw) {
        int was = on_at(c, lane, i), is;
        float w0 = ew(c, lane, i), dw;
        c->v[lane][i] = lb_hf(lb_hash(c->seed, b + 1u, p, (uint32_t)i));
        c->w[lane][i] = lb_hf(lb_hash(c->seed, b + 2u, p, (uint32_t)i));
        is = on_at(c, lane, i);
        dw = ew(c, lane, i) - w0;
        c->redraws++;
        if (was != is || (is && (dw > 0.25f || dw < -0.25f))) {
            c->fresh[lane] |= 1u << i;
            if (c->chg[c->ci] < 255u)
                c->chg[c->ci]++;
            return;
        }
    }
    c->fresh[lane] &= ~(1u << i);
}

/* ------------------------------------------------------------------ lines --- */
static void line_at(lb_line *l, float **mem, uint32_t len)
{
    l->b = *mem;
    l->len = len;
    l->w = 0;
    *mem += len;
}
static float line_peek(const lb_line *l) { return l->b[l->w]; }   /* the oldest: a delay of its whole length */
static void line_push(lb_line *l, float x)
{
    l->b[l->w] = x;
    if (++l->w >= l->len)
        l->w = 0;
}
static float line_tap(const lb_line *l, uint32_t k)                /* k samples back, k < len */
{
    return l->b[l->w >= k ? l->w - k : l->w + l->len - k];
}
/* an all-pass (Schroeder's lattice) over the line's whole length */
static float allpass(lb_line *l, float g, float x)
{
    float z = line_peek(l), s = x - g * z;
    line_push(l, p_tidy(s));
    return z + g * s;
}
/* the slithering all-pass: its time base + exc * m (m -1..1), read between two samples */
static float allpass_mod(lb_line *l, float base, float m, float g, float x)
{
    float d = base + (float)LB_EXC * m, rp, fr, z, s;
    uint32_t i0, i1;
    rp = (float)(l->w + l->len) - d;     /* between w + 4 and w + len: positive, under 2 len */
    i0 = (uint32_t)rp;
    fr = rp - (float)i0;
    i0 %= l->len;
    i1 = i0 + 1u >= l->len ? 0u : i0 + 1u;
    z = l->b[i0] + fr * (l->b[i1] - l->b[i0]);
    s = x - g * z;
    line_push(l, p_tidy(s));
    return z + g * s;
}

/* ----------------------------------------------------------------- voices --- */
static void kick(sk_core *c)
{
    p_kick_lowblow(&c->kick, 1.0f);
    c->duck_t = 1.0f;
    c->hits[LB_V_KICK]++;
}

/* the whomp is armed on its beat and comes late: w_lag of the beat (WHOMP), a little more or less by its colour (a hand
 * that drags some notes more than others) */
static void whomp_arm(sk_core *c, float w)
{
    float lag = c->w_lag + 0.04f * (w - 0.5f);
    c->wnext_vel = 0.65f + 0.35f * w;
    c->wnext_semi = w > 0.85f ? 1.18920712f : 1.0f;   /* now and then it leans up a minor third */
    c->wl = (uint32_t)(lag * 4.0f * (float)c->len16);
    if (c->wl < 1u)
        c->wl = 1u;
    c->w_due = 1;
}
/* the note itself: its gain slews up from wherever it is (no click on a note that rings), the filter's target jumps to
 * open and the envelope follows it at the opening's pace */
static void whomp_strike(sk_core *c)
{
    c->wvel = c->wnext_vel;
    c->wsemi = c->wnext_semi;
    c->wfall = 1.0f;
    c->cf = 1.0f;
    c->hits[LB_V_LOW]++;
}

static void hat(sk_core *c, int i)
{
    float w = ew(c, LB_HATS, i), far = w - C0[LB_HATS][i];
    if (hat_is_tick(c, i)) {             /* a tick now and then: the metal, short and high, to the other side */
        p_hat_strike(&c->tick, &c->tk, 0.8f * (0.55f + 0.3f * w), 0.007f, 1);
        c->t_pan = (i & 1) ? 0.35f : -0.35f;
        c->hits[LB_V_TICK]++;
        return;
    }
    if ((i & 3) == 2) {                  /* the off-beat: closed (25 ms) to open (200 ms) by its colour; into the room */
        p_hat_strike(&c->hat, &c->hk, 0.8f * (0.6f + 0.4f * w), 0.025f + 0.175f * w * w, 0);
        c->hs_t = 1.0f;
    } else {                             /* a ghost, on a swung 16th: dry */
        p_hat_strike(&c->hat, &c->hk, 0.8f * (0.45f + 0.3f * w), 0.020f + 0.03f * w, 0);
        c->hs_t = 0.0f;
    }
    c->h_pan = 0.8f * far;               /* away from home a hat leans out by how far its colour went */
    c->hits[LB_V_HAT]++;
}

/* the smear: a burst whose band (hz, its lower of two a minor second apart) is set now; its strength rises from where
 * the last one left it, so a strike over a strike is no step */
static void smear(sk_core *c, float hz, float vel)
{
    float now = c->b_vel * c->b_rise * c->b_fall;
    c->b_hz = hz;
    c->b_vel = vel;
    c->b_fall = 1.0f;
    c->b_rise = vel > 1e-4f ? p_clamp(now / vel, 0.0f, 1.0f) : 0.0f;
    c->hits[LB_V_SM]++;
}

/* -------------------------------------------------------------------- TOK --- */
/* a dry wooden knock: three modes (1, 2.57 and 4.13 times its pitch; falling to 1/e in 9, 4.5 and 2.5 ms) begun at
 * a zero crossing, and a click of noise 0.4 ms long, high-passed: no ring. Low (790 Hz) or high (1180 Hz) */
static const float TK_RAT[3] = { 1.0f, 2.57f, 4.13f }, TK_AMP[3] = { 1.0f, 0.42f, 0.16f },
                   TK_TAU[3] = { 0.009f, 0.0045f, 0.0025f };
static void tok(sk_core *c, int high, float vel)
{
    float f = high ? 1180.0f : 790.0f;
    int m;
    for (m = 0; m < 3; m++) {
        c->tk_ph[m] = 0;
        c->tk_inc[m] = p_hz(f * TK_RAT[m]);
        c->tk_a[m] = vel * TK_AMP[m];
    }
    c->tk_cl = 0.55f * vel;
    c->tk_pan = high ? 0.2f : -0.15f;
    c->tk_live = 1;
    c->hits[LB_V_TOK]++;
    if (c->log_tok[c->ep_n % LB_LOG] == 0xFFFFFFFFu)
        c->log_tok[c->ep_n % LB_LOG] = c->g >> 4;
}
/* the figures: four knocks a bar, in the order they join (the first is the accent); step | 16 high, step alone low.
 * Off the kick's beats, and mostly on the 16ths the hats leave empty at home (1, 3, 5, 9): the tok stands alone there.
 * Swung with the groove: an odd 16th's knock waits for the swing, as the hats do */
#define TK_H 16
static const uint8_t TK_FIG[4][4] = {
    { 3 | TK_H, 9 | TK_H, 5, 1 },
    { 3 | TK_H, 9 | TK_H, 1, 13 },
    { 5 | TK_H, 9, 3 | TK_H, 1 },
    { 1 | TK_H, 9 | TK_H, 3, 5 } };
/* how many of the figure sound in this bar: one more a bar of the herald, all four in its last; two in the approach's
 * first bar; none else, and none from 0.8 of K4 (CHITIN is held near there already: nothing arrives) */
static int tok_allowed(const sk_core *c)
{
    if (c->ch_k <= 0.0f || c->ch_k >= LB_HERE)
        return 0;
    if (c->ep_st == EP_HERALD) {
        int a = 4 - (int)(c->ep_len - 1u - c->ep_i);
        return a < 1 ? 1 : a;
    }
    return c->ep_st == EP_COME && c->ep_i == 0 ? 2 : 0;
}
static void tok16(sk_core *c)
{
    int a = tok_allowed(c), j, i = (int)(c->g & 15u);
    for (j = 0; j < a; j++)
        if ((TK_FIG[c->tk_fig][j] & 15) == i) {
            float vel = (j == 0 ? 1.0f : 0.8f) * (c->ep_st == EP_COME ? 0.5f : 1.0f);
            tok(c, TK_FIG[c->tk_fig][j] & TK_H, vel);
        }
}

/* ----------------------------------------------------------------- visits --- */
/* CHITIN's visits, from K4 (v, 0..1): its rest between visits in bars, on average (drawn 0.7 .. 1.3 of it): some 8
 * minutes at 0.25, 2.2 at the middle, half a minute at 0.75, a bar at 1. The first visit has no rest: its herald is the
 * second bar (2 s in). A turn of K4 while it rests calls the herald on the next bar line */
static float ep_rest(float v) { return v <= 0.0f ? 1e6f : 96.0f * (1.0f - v) * p_sqrt(1.0f - v) / v; }
static uint32_t ep_bars(float b) { return b < 1.0f ? 1u : b > 100000.0f ? 100000u : (uint32_t)(b + 0.5f); }
static float ep_draw(const sk_core *c, uint32_t k) { return lb_hf(lb_hash(c->seed, 64u + k, c->ep_n, 0x5EEDu)); }
static void ep_enter(sk_core *c, int st)
{
    float r = ep_draw(c, (uint32_t)st);
    c->ep_st = st;
    c->ep_i = 0;
    switch (st) {
    case EP_HERALD:                      /* 2 .. 4 bars of the tok (the first visit's 2), its figure drawn */
        c->ep_len = c->ep_n ? 2u + (uint32_t)(3.0f * r) : 2u;
        c->tk_fig = (int)(4.0f * ep_draw(c, 9u)) & 3;
        c->log_herald[c->ep_n % LB_LOG] = c->g >> 4;
        c->log_tok[c->ep_n % LB_LOG] = 0xFFFFFFFFu;
        break;
    case EP_COME:                        /* out of the dark over 10 .. 17 bars (20 .. 33 s); the first visit quicker, the
                                          * quicker the more K4 (14 bars at 0, 5 at the middle, 2 at 1) */
        c->ep_len = c->ep_n ? 10u + (uint32_t)(8.0f * r) : ep_bars(2.0f + 12.0f * (1.0f - c->ch_k) * (1.0f - c->ch_k));
        c->log_come[c->ep_n % LB_LOG] = c->g >> 4;
        break;
    case EP_NEAR:                        /* near for 8 .. 48 bars, longer by K4 */
        c->ep_len = ep_bars((8.0f + 40.0f * c->ch_k) * (0.6f + 0.8f * r));
        break;
    case EP_GO:                          /* back into the walls over 16 .. 23 bars */
        c->ep_len = 16u + (uint32_t)(8.0f * r);
        break;
    default:
        c->ep_len = ep_bars(ep_rest(c->ch_k) * (0.7f + 0.6f * r));
        c->ep_n++;
        break;
    }
    c->ep_left = c->ep_len;
}
/* a bar line: the stage moves on when its bars are spent */
static void ep_bar(sk_core *c)
{
    if (c->ep_never)
        return;
    if (c->ep_left > 1u) {
        c->ep_left--;
        c->ep_i++;
        return;
    }
    ep_enter(c, c->ep_st == EP_GO ? EP_REST : c->ep_st + 1);
}
/* every piece: how far it has come, and what CHITIN is sent. Near: closer by K4 (0.45 .. 0.9); between visits it is gone
 * (PRESENCE 0: nothing is rendered; the far murmur it had was some 45 dB under the mix and cost a visit's work); from 0.8
 * of K4 it stays near; its THREAT, SHELL, CRAWL and SWARM rise as it comes; its LEASH stands at LB_LEASH */
static void ep_steer(sk_core *c)
{
    float k = c->ch_k, x = 0.0f, u, here, peak, th;
    uint32_t inbar = c->g == 0xFFFFFFFFu ? 0u : (c->g & 15u) * c->len16 + c->n;
    u = ((float)c->ep_i + (float)inbar / (16.0f * (float)c->len16)) / (float)(c->ep_len ? c->ep_len : 1u);
    u = p_clamp(u, 0.0f, 1.0f);
    if (c->ep_st == EP_COME)             /* it comes at once after the tok (halfway in a fifth of the approach), then
                                          * settles in slowly: the herald's bars are just before it is heard */
        x = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
    else if (c->ep_st == EP_NEAR)
        x = 1.0f;
    else if (c->ep_st == EP_GO)          /* back into the walls, slowly */
        x = 1.0f - u * u * (3.0f - 2.0f * u);
    here = p_clamp((k - LB_HERE) * 5.0f, 0.0f, 1.0f);
    if (x < here)
        x = here;
    c->ep_x = x;
    peak = (0.45f + 0.45f * k) * p_clamp(4.0f * k, 0.0f, 1.0f);   /* at 1 under the smear above 1 kHz */
    c->pres = k > 0.0f ? peak * x : 0.0f;
    th = 0.15f + 0.3f * k + 0.45f * k * x;
    chitin_set(&c->ch, CHITIN_PRESENCE, c->pres);
    chitin_set(&c->ch, CHITIN_THREAT, th);
    chitin_set(&c->ch, CHITIN_SHELL, 0.74f + 0.1f * x);
    chitin_set(&c->ch, CHITIN_CRAWL, 0.28f + 0.17f * x);
    chitin_set(&c->ch, CHITIN_SWARM, 0.22f + 0.33f * x * (0.5f + 0.5f * k));
    chitin_set(&c->ch, CHITIN_LEASH, LB_LEASH);
}

/* --------------------------------------------------------------- contract --- */
static void ctrl(sk_core *c);

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int l, i;
    sk_zero(c, sizeof *c);
    c->seed = seed;
    c->len16 = (uint32_t)(SK_SR * 60.0f / 122.0f / 4.0f + 0.5f);   /* 5422 */
    c->swing = (uint32_t)(0.12f * (float)c->len16);                 /* 56 % swing: the odd 16ths some 15 ms late */
    c->n = 0;
    c->g = 0xFFFFFFFFu;                  /* the first sample begins 16th 0 */
    c->odd_due = 0;
    c->ct = 0;
    for (l = 0; l < LB_NLOOP; l++) {
        c->fresh[l] = 0;
        c->pass[l] = 0;
        for (i = 0; i < LB_MAXLEN; i++) {
            c->v[l][i] = lb_hf(lb_hash(seed, (uint32_t)l * 4u + 1u, 0xFFFFFFFFu, (uint32_t)i));
            c->w[l][i] = lb_hf(lb_hash(seed, (uint32_t)l * 4u + 2u, 0xFFFFFFFFu, (uint32_t)i));
        }
    }
    for (i = 0; i < 8; i++)
        c->chg[i] = 0;
    c->ci = 0;
    c->top = 0.55f;
    c->kick.nz = seed ^ 0x1234567u;
    c->kick.amp = c->kick.pe = 0.0f;
    c->ph = 0;
    c->duck_t = c->duck = 0.0f;
    c->sub_g = 0.39f;
    /* the whomp */
    c->wl = 0;
    c->w_due = 0;
    c->wpa = 0;
    c->wpb = 0x40000000u;                /* the layers a quarter turn apart */
    c->wia = c->wib = 0;
    c->wvel = c->wnext_vel = 0.0f;
    c->wsemi = c->wnext_semi = 1.0f;
    c->wfall = c->wg = c->cf = c->ce = 0.0f;
    c->ws.s1 = c->ws.s2 = 0.0f;
    c->w_lp.y = 0.0f;
    c->w_lpk = p_op_coef(220.0f);
    c->w_out = 0.0f;
    c->wah.ph = 0x40000000u;
    c->wdrift.ph = 0;
    p_lfo_period(&c->wah, 3.7f, P_SR / (float)LB_CTRL);
    p_lfo_period(&c->wdrift, 9.1f, P_SR / (float)LB_CTRL);
    /* the hats */
    p_hband_set(&c->hk, 0.20f, 0.55f, 0.35f);
    p_hband_set(&c->tk, 0.70f, 0.60f, 0.65f);
    c->hat.nz = seed * 747796405u + 1u;
    c->tick.nz = seed * 2891336453u + 7u;
    c->hat.amp = c->tick.amp = 0.0f;
    c->h_pan = c->t_pan = 0.0f;
    c->hs = c->hs_t = 0.0f;
    c->nz = seed + 99u;
    c->hp3k = p_op_coef(3000.0f);
    /* the smear */
    c->sz = seed * 1664525u + 1013904223u;
    c->b_rise = c->b_fall = c->b_vel = 0.0f;
    c->b_rk = 1.0f / (0.030f * P_SR);    /* the swell: 10 to 90 % in some 65 ms */
    c->b_fd = p_fall(0.110f);
    c->b_hz = 2000.0f;
    c->bdrift.ph = 0;
    p_lfo_period(&c->bdrift, 23.0f, P_SR / (float)LB_CTRL);
    p_svf_set(&c->bkb, 380.0f, 1.2f);    /* a little body, above the lows */
    c->bs1.s1 = c->bs1.s2 = c->bs2.s1 = c->bs2.s2 = c->bsb.s1 = c->bsb.s2 = 0.0f;
    c->b_hpk = p_op_coef(300.0f);
    c->b_lpk = p_op_coef(6000.0f);
    /* the room */
    if (mem) {
        float *m = mem;
        static const uint32_t DI[4] = { 142u, 107u, 379u, 277u };
        sk_zero(mem, (uint32_t)(SK_MEM_FLOATS * sizeof(float)));
        for (i = 0; i < 4; i++)
            line_at(&c->di[i], &m, DI[i]);
        line_at(&c->am, &m, 672u + 2u * LB_EXC + 4u);
        line_at(&c->bm, &m, 908u + 2u * LB_EXC + 4u);
        line_at(&c->ad1, &m, 4453u);
        line_at(&c->aa, &m, 1800u);
        line_at(&c->ad2, &m, 3720u);
        line_at(&c->bd1, &m, 4217u);
        line_at(&c->ba, &m, 2656u);
        line_at(&c->bd2, &m, 3163u);
    } else {
        for (i = 0; i < 4; i++)
            c->di[i].b = 0, c->di[i].len = c->di[i].w = 0;
        c->am.b = c->bm.b = c->ad1.b = c->aa.b = c->ad2.b = c->bd1.b = c->ba.b = c->bd2.b = 0;
    }
    c->la.ph = 0;
    c->lb.ph = 0x80000000u;
    p_lfo_period(&c->la, 2.3f, P_SR);    /* the slither: two slow swings of the tank's all-passes, ticked each sample */
    p_lfo_period(&c->lb, 3.2f, P_SR);
    c->damp_k = p_op_coef(5000.0f);
    c->ta_lp = c->tb_lp = 0.0f;
    c->o_hpk = p_op_coef(250.0f);
    c->o_lpk = p_op_coef(7000.0f);
    c->o_g = 0.42f;
    for (i = 0; i < 2; i++)
        c->ohl[i].y = c->ohr[i].y = 0.0f;
    c->oll.y = c->olr.y = 0.0f;
    c->sm_l = c->sm_r = 0.0f;
    /* the smear as K4's middle left it when K4 was its (two to four of five backbeats, struck at 0.9) */
    c->sm_thr = 0.55f;
    c->b_lvl = 0.9f;
    /* CHITIN, after the room in the pool */
    c->ch_ok = mem != 0;
    if (mem) {
        chitin_init(&c->ch, seed, mem + LB_ROOM);
        c->ch.rdep = LB_RECOIL;
        c->ch.mkup = LB_MKUP;
    } else
        sk_zero(&c->ch, (uint32_t)sizeof c->ch);
    c->cp = 0;
    c->ch_run = 0;
    c->ch_k = 0.0f;
    c->ep_st = EP_REST;
    c->ep_never = 1;
    c->ep_left = c->ep_i = c->ep_n = 0;
    c->ep_len = 1;
    c->ep_x = c->pres = 0.0f;
    c->ch_g = 1.5f;
    c->ch_l = c->ch_r = 0.0f;
    for (i = 0; i < LB_LOG; i++)
        c->log_herald[i] = c->log_come[i] = c->log_tok[i] = 0xFFFFFFFFu;
    c->tk_fig = 0;
    for (i = 0; i < 3; i++) {
        c->tk_ph[i] = c->tk_inc[i] = 0;
        c->tk_a[i] = 0.0f;
        c->tk_d[i] = p_fall(TK_TAU[i]);
    }
    c->tk_z = seed * 22695477u + 1u;
    c->tk_cl = c->tk_pan = c->tk_out = 0.0f;
    c->tk_cd = p_fall(0.0004f);
    c->tk_live = 0;
    c->tk_hp.y = 0.0f;
    c->tk_hpk = p_op_coef(1500.0f);
    c->t_kick = 0.0f;
    for (i = 0; i < LB_NV; i++)
        c->hits[i] = 0;
    c->redraws = 0;
    for (i = 0; i < SK_NK; i++) {
        c->knob[i] = -1.0f;
        sk_set(c, i, SK_DEF[i]);
    }
    c->dec = c->dec_t;
    c->o_w = c->o_w_t;
    if (c->ch_k > 0.0f)                  /* the first visit comes at once: its herald from the second bar */
        c->ep_left = c->ep_len = 1u;
    ctrl(c);
    ep_steer(c);
    if (c->ch_ok)                        /* CHITIN starts where it is steered, not where its own defaults stood */
        chitin_control(&c->ch, 1);
}

/* DRIFT: how far the loops are from home, heard at once: every step is DRIFT of the way from its authored values to
 * what its loop holds, and the chance a step draws new ones when its loop comes round is 0.4 DRIFT. At 0, home, for
 * ever. Away from home the ghosts re-order, the hats open and lean out, the whomp's rests and leans move, the smear's
 * backbeats and bands move.
 * SPACE: the room, tight and dry to long and wet: the tank's decay 0.40 .. 0.88 (0.70 at the default), its return 0.6 ..
 * 1.4 times, and the off-beat hats' send into it. Never dry: the smear is only ever heard through the room.
 * WHOMP: the bass's lope and lean: the note's drag into the beat (0.58 .. 0.76 of it; 2:1, the shuffle's triplet, at
 * the middle), its length (a fall of 0.16 .. 0.29 s), the filter's opening (10 to 90 % in some 40 .. 130 ms) and the
 * sub's swell back after the kick (0.12 .. 0.30 s). Lazier all together.
 * CHITIN: how often and how near it visits (above, at the visits). The smear K4 was is frozen where its middle left it */
void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k < 0 || k >= SK_NK || v == c->knob[k])
        return;
    c->knob[k] = v;
    switch (k) {
    case 0:
        c->spread = v;
        c->p_redraw = 0.4f * v;
        break;
    case 1:
        c->dec_t = v <= 0.55f ? 0.40f + 0.55f * v : 0.7025f + 0.1775f / 0.45f * (v - 0.55f);   /* to 0.88: over
                                          * it the smear stood still (some 13 s to -60 dB at 0.95) */
        c->h_room = 0.10f + 0.40f * v;
        c->o_w_t = 0.6f + 0.8f * v;
        break;
    case 2:
        c->w_lag = 0.58f + 0.18f * v;
        c->wfall_d = p_fall(v <= 0.5f ? 0.16f * p_exp2(1.25f * v) : 0.2462f * p_exp2(0.5f * (v - 0.5f)));   /* to
                                          * 0.29 s: at 0.38 a note rang on into the next kick */
        c->cf_d = p_fall(0.11f * p_exp2(1.25f * v));
        c->ce_k = 1.0f / (0.018f * p_exp2(1.7f * v) * P_SR);
        c->duck_d = p_fall(0.12f * p_exp2(1.3f * v));
        break;
    default:                             /* CHITIN: how much it comes. At 0 it goes at once and never comes; turned up
                                          * from 0 its herald begins within two bars; turned while it rests (up or
                                          * down), on the next bar line */
        if (v <= 0.0f) {
            c->ep_never = 1;
            c->ep_st = EP_REST;
            c->ep_i = 0;
        } else if (c->ep_never) {
            c->ep_never = 0;
            c->ep_st = EP_REST;
            c->ep_i = 0;
            c->ep_left = 2u;
            c->ep_len = 2u;
        } else if (c->ep_st == EP_REST && c->ep_left > 1u) {
            c->ep_left = 1u;             /* a turn while it rests calls it: the herald from the next bar line */
        }
        c->ch_k = v;
        break;
    }
}

/* a 16th's steps, at its time (the odd ones after the swing) */
static void sixteenth(sk_core *c)
{
    uint32_t g = c->g, o;
    int i;
    if ((g & 15u) == 0 && g) {           /* a new bar: its count of heard redraws begins at 0 */
        c->ci = (c->ci + 1u) & 7u;
        c->chg[c->ci] = 0;
    }
    if ((g & 15u) == 0 && g)             /* CHITIN's visits move on bar lines */
        ep_bar(c);
    i = (int)(g & 15u);                  /* the hats */
    if (i == 0 && g)
        c->pass[LB_HATS]++;
    visit(c, LB_HATS, i);
    if (hat_on(c, i))
        hat(c, i);
    if ((g & 3u) == 0) {                 /* the kick, and the whomp's three places on the beats */
        kick(c);
        o = g >> 2;
        i = (int)(o % 3u);
        if (i == 0 && o)
            c->pass[LB_LOW]++;
        visit(c, LB_LOW, i);
        if (low_on(c, i))
            whomp_arm(c, ew(c, LB_LOW, i));
    }
    if ((g & 7u) == 5u) {                /* the smear: the 'e' after beats 2 and 4, in the gap the kick and off-beat leave */
        o = g >> 3;
        i = (int)(o % 5u);
        if (i == 0 && o)
            c->pass[LB_SM]++;
        visit(c, LB_SM, i);
        if (sm_on(c, i)) {
            float w = ew(c, LB_SM, i);
            smear(c, 2000.0f * p_exp2(1.2f * (w - 0.3f)), c->b_lvl * (0.75f + 0.25f * w));
        }
    }
}

/* every LB_CTRL samples: the whomp's pitch (its drift of a few cents and its sag as it falls) and filter (opening,
 * closing, its throb), and the smear's bands (their slow drift) */
static void ctrl(sk_core *c)
{
    float cents, ratio, f, cut;
    p_lfo_tick(&c->wah);
    p_lfo_tick(&c->wdrift);
    p_lfo_tick(&c->bdrift);
    cents = 6.0f * p_lfo_sin(&c->wdrift);
    ratio = c->wsemi * p_exp2(cents * (1.0f / 1200.0f)) * (1.0f - 0.022f * (1.0f - c->wfall));
    f = 82.4069f * ratio;                /* E2, over the sub's E1 */
    c->wia = p_hz(f);
    c->wib = p_hz(f * 1.0045f);          /* the second layer 0.37 Hz above: they beat every 2.7 s */
    cut = (65.0f + (110.0f + 150.0f * c->wvel) * c->ce) * (1.0f + 0.45f * p_lfo_sin(&c->wah));
    p_svf_set(&c->wk, cut, 2.2f);
    f = c->b_hz * p_exp2(0.33f * p_lfo_tri(&c->bdrift));   /* some four semitones either way over 23 s */
    p_svf_set(&c->bk1, f, 3.0f);
    p_svf_set(&c->bk2, f * 1.0594631f, 3.0f);
}

/* n frames; lr holds CHITIN's piece on the way in (added by the caller), the whole sum on the way out */
static void lb_run(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float kk, sub, s1, side, h, t, wh, rin = 0.0f, l, r, cl = lr[2u * i], cr = lr[2u * i + 1u];
        if (c->n == 0) {                 /* a new 16th: the even ones at once, the odd ones after the swing */
            c->g++;
            if (c->g & 1u)
                c->odd_due = 1;
            else {
                sixteenth(c);            /* (a bar line moves CHITIN's visit on first) */
                tok16(c);
            }
        }
        if (c->odd_due && c->n == c->swing) {
            c->odd_due = 0;
            sixteenth(c);
            tok16(c);                    /* the tok swung with the groove */
        }
        if (++c->n >= c->len16)
            c->n = 0;
        if (c->w_due && --c->wl == 0) {  /* the whomp, as late as its drag */
            c->w_due = 0;
            whomp_strike(c);
        }
        if (++c->ct >= LB_CTRL) {
            c->ct = 0;
            ctrl(c);
        }

        kk = p_kick_run(&c->kick);
        c->t_kick = 0.6f * kk;
        /* the sub, ducked by the kick and swelling back */
        c->duck_t = p_tidy(c->duck_t * c->duck_d);
        c->duck = p_tidy(c->duck + (c->duck_t - c->duck) * 0.012f);
        c->ph += p_hz(41.2034f);
        s1 = p_sin(c->ph);
        sub = s1 * c->sub_g * (1.0f - 0.9f * c->duck);
        /* the whomp: two saws a little apart through the resonant low-pass, and a sine on the sub's phase under them;
         * rounded, held under 300 Hz, ducked by the kick as the sub is */
        c->wfall = p_tidy(c->wfall * c->wfall_d);
        c->wg = p_tidy(c->wg + (c->wvel * c->wfall - c->wg) * (1.0f / 530.0f));
        c->cf = p_tidy(c->cf * c->cf_d);
        c->ce = p_tidy(c->ce + (c->cf - c->ce) * c->ce_k);
        c->wpa += c->wia;
        c->wpb += c->wib;
        wh = 0.5f * ((float)(int32_t)c->wpa + (float)(int32_t)c->wpb) * (1.0f / 2147483648.0f);
        wh = p_svf_run(&c->ws, &c->wk, wh).lp;
        wh = c->wg * (0.9f * wh + 0.4f * s1);
        wh = 0.7f * p_soft(1.4f * wh);
        wh = p_op_lp(&c->w_lp, c->w_lpk, wh) * (1.0f - 0.7f * c->duck);
        c->w_out = wh;
        /* the hats and the tick, each through its band */
        h = 1.1f * p_hband_run(&c->hb[0], &c->hk, p_hat_src(&c->hat));
        t = 0.7f * p_hband_run(&c->hb[1], &c->tk, p_hat_src(&c->tick));
        /* the top's width: a side of its own noise under each hat and tick, high-passed, + left and - right (it cancels
         * in mono). The hats' grows with DRIFT: home is narrow, away is wide */
        side = p_op_hp(&c->s_hp2, c->hp3k, p_op_hp(&c->s_hp1, c->hp3k, p_noise(&c->nz)))
               * (0.8f * (0.2f + 1.6f * c->spread) * c->hat.amp + 0.6f * c->tick.amp);
        /* the smear's burst: noise into two bands a minor second apart and a little body, swelling and falling; held
         * between 300 Hz and 6 kHz; it goes into the room only */
        if (c->b_vel > 0.0f) {
            float e, x, nz;
            c->b_rise += (1.0f - c->b_rise) * c->b_rk;
            c->b_fall *= c->b_fd;
            e = c->b_vel * c->b_rise * c->b_fall;
            nz = p_noise(&c->sz);
            x = p_svf_run(&c->bs1, &c->bk1, nz).bp + p_svf_run(&c->bs2, &c->bk2, nz).bp
                + 0.15f * p_svf_run(&c->bsb, &c->bkb, nz).bp;
            x = p_op_lp(&c->b_lp, c->b_lpk, p_op_hp(&c->b_hp, c->b_hpk, e * x));
            rin = x;
            if (c->b_fall < 1e-5f)
                c->b_vel = c->b_rise = c->b_fall = 0.0f;
        }
        /* the tok: three modes and a click, dry but for a touch of the room */
        if (c->tk_live) {
            float x = p_op_hp(&c->tk_hp, c->tk_hpk, c->tk_cl * p_noise(&c->tk_z));
            int m;
            for (m = 0; m < 3; m++) {
                x += c->tk_a[m] * p_sin(c->tk_ph[m]);
                c->tk_ph[m] += c->tk_inc[m];
                c->tk_a[m] = p_tidy(c->tk_a[m] * c->tk_d[m]);
            }
            c->tk_cl = p_tidy(c->tk_cl * c->tk_cd);
            if (c->tk_a[0] < 1e-5f) {
                c->tk_live = 0;
                c->tk_a[0] = c->tk_a[1] = c->tk_a[2] = c->tk_cl = 0.0f;
                c->tk_hp.y = 0.0f;
            }
            c->tk_out = 0.3f * x;
            rin += 0.04f * c->tk_out;
        } else
            c->tk_out = 0.0f;
        c->hs += (c->hs_t - c->hs) * 0.005f;
        rin += c->h_room * c->hs * h;
        /* the room: four diffusers, then the tank; its two halves cross into each other (a figure eight) */
        if (c->am.b) {
            float ya = line_peek(&c->ad2), yb = line_peek(&c->bd2), x, ol, or_;
            int k;
            static const float GD[4] = { 0.75f, 0.75f, 0.625f, 0.625f };
            c->dec += (c->dec_t - c->dec) * 0.0005f;
            c->o_w += (c->o_w_t - c->o_w) * 0.0005f;
            p_lfo_tick(&c->la);
            p_lfo_tick(&c->lb);
            x = rin;
            for (k = 0; k < 4; k++)
                x = allpass(&c->di[k], GD[k], x);
            /* half a */
            {
                float y = allpass_mod(&c->am, 672.0f, p_lfo_sin(&c->la), 0.7f, p_soft(x + c->dec * yb));
                float d = line_peek(&c->ad1);
                line_push(&c->ad1, y);
                c->ta_lp = p_tidy(c->ta_lp + c->damp_k * (d - c->ta_lp));
                line_push(&c->ad2, allpass(&c->aa, 0.5f, c->dec * c->ta_lp));
            }
            /* half b */
            {
                float y = allpass_mod(&c->bm, 908.0f, p_lfo_sin(&c->lb), 0.7f, p_soft(x + c->dec * ya));
                float d = line_peek(&c->bd1);
                line_push(&c->bd1, y);
                c->tb_lp = p_tidy(c->tb_lp + c->damp_k * (d - c->tb_lp));
                line_push(&c->bd2, allpass(&c->ba, 0.5f, c->dec * c->tb_lp));
            }
            /* the taps (Dattorro's): each side reads both halves, so the two sides differ and the room is wide */
            ol = line_tap(&c->bd1, 266u) + line_tap(&c->bd1, 2974u) - line_tap(&c->ba, 1913u) + line_tap(&c->bd2, 1996u)
                 - line_tap(&c->ad1, 1990u) - line_tap(&c->aa, 187u) - line_tap(&c->ad2, 1066u);
            or_ = line_tap(&c->ad1, 353u) + line_tap(&c->ad1, 3627u) - line_tap(&c->aa, 1228u)
                  + line_tap(&c->ad2, 2673u) - line_tap(&c->bd1, 2111u) - line_tap(&c->ba, 335u) - line_tap(&c->bd2, 121u);
            /* out: two poles over 250 Hz (never in the lows), one under 7 kHz (no fizz), and it breathes with the kick */
            ol = p_op_hp(&c->ohl[1], c->o_hpk, p_op_hp(&c->ohl[0], c->o_hpk, ol));
            or_ = p_op_hp(&c->ohr[1], c->o_hpk, p_op_hp(&c->ohr[0], c->o_hpk, or_));
            ol = p_op_lp(&c->oll, c->o_lpk, ol);
            or_ = p_op_lp(&c->olr, c->o_lpk, or_);
            c->sm_l = c->o_g * c->o_w * ol * (1.0f - 0.45f * c->duck);
            c->sm_r = c->o_g * c->o_w * or_ * (1.0f - 0.45f * c->duck);
        }

        /* the sum, through a soft clip on purpose: the floor (kick, sub and whomp) mono, the top and the room wide */
        l = 0.6f * kk + sub + wh;
        r = l;
        l += h * (1.0f - c->h_pan) + t * (1.0f - c->t_pan) + side + c->sm_l;
        r += h * (1.0f + c->h_pan) + t * (1.0f + c->t_pan) - side + c->sm_r;
        /* the tok, a little off the middle by its pitch; CHITIN, stepping aside under each kick (its knock and the whomp
         * are the floor's) */
        l += c->tk_out * (1.0f - c->tk_pan);
        r += c->tk_out * (1.0f + c->tk_pan);
        c->ch_l = c->ch_g * cl * (1.0f - 0.6f * c->duck);
        c->ch_r = c->ch_g * cr * (1.0f - 0.6f * c->duck);
        l += c->ch_l;
        r += c->ch_r;
        lr[2u * i] = 0.97f * p_soft(l);
        lr[2u * i + 1u] = 0.97f * p_soft(r);
    }
}

/* in pieces that end every LB_PIECE samples (counted in samples, so any block size cuts them in the same places): at a
 * piece's first sample CHITIN is steered, then rendered for the piece from the groove's clock as it stands, then the
 * rest of the sum is made around it */
void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t done = 0;
    while (done < n) {
        uint32_t m = LB_PIECE - c->cp;
        float *o = lr + 2u * done;
        if (m > n - done)
            m = n - done;
        if (c->cp == 0) {                /* steered, and whether it is gone, decided once a piece: a block's edge inside
                                          * the piece changes nothing */
            ep_steer(c);
            c->ch_run = c->ch_ok && !chitin_gone(&c->ch);
        }
        sk_zero(o, m * 2u * (uint32_t)sizeof(float));
        if (c->ch_run)                   /* gone: nothing is rendered and its limbs wait */
            chitin_render(&c->ch, o, m, c->len16, c->swing, c->n,
                          c->n == 0 ? (int)((c->g + 1u) & 31u) : (int)(c->g & 31u));
        c->cp = (c->cp + m) % LB_PIECE;
        lb_run(c, o, m);
        done += m;
    }
}

int sk_step(const sk_core *c) { return c->g == 0xFFFFFFFFu ? -1 : (int)(c->g & 15u); }

/* ------------------------------------------------------------ the screen --- */
void lb_view_of(const sk_core *c, lb_view *o)
{
    int l, i;
    uint32_t bar0 = c->g == 0xFFFFFFFFu ? 0u : (c->g & ~15u) >> 2;   /* the beat count at this bar's first */
    for (l = 0; l < LB_NLOOP; l++) {
        o->on[l] = o->fresh[l] = 0;
        if (l == LB_LOW) {               /* this bar's four beats, each its place of the three, drawn on the off-beat */
            for (i = 0; i < 4; i++) {
                int p = (int)((bar0 + (uint32_t)i) % 3u);
                if (low_on(c, p))
                    o->on[l] |= 1u << (2 + 4 * i);
                if (c->fresh[l] >> p & 1u)
                    o->fresh[l] |= 1u << (2 + 4 * i);
            }
            continue;
        }
        o->fresh[l] = c->fresh[l];
        for (i = 0; i < (int)LOOP_LEN[l]; i++)
            if (on_at(c, l, i))
                o->on[l] |= 1u << i;
    }
    o->pos[LB_HATS] = o->pos[LB_LOW] = c->g == 0xFFFFFFFFu ? -1 : (int)(c->g & 15u);
    o->pos[LB_SM] = c->g == 0xFFFFFFFFu ? -1 : (int)((c->g >> 3) % 5u);
    for (i = 0; i < LB_NV; i++)
        o->hits[i] = c->hits[i];
    o->hits[LB_V_CH] = c->ch.ev_n;
    {
        int a = tok_allowed(c), j;
        o->tok = a > 0;
        o->tok_on = 0;
        for (j = 0; j < a; j++)
            o->tok_on |= 1u << (TK_FIG[c->tk_fig][j] & 15);
    }
    o->near = c->ch.near;
}

void lb_key(sk_core *c, int white)
{
    smear(c, 600.0f * p_exp2(0.15f * (float)(white & 15)), 1.0f);
}

int lb_changes(const sk_core *c)
{
    int i, n = 0;
    if (c->p_redraw <= 0.0f)
        return -1;
    for (i = 0; i < 8; i++)
        n += c->chg[i];
    return n;
}
