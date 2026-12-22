/* SPDX-License-Identifier: MPL-2.0 */
/* MAP's sound core. See core.h.
 *
 * The map is 3 x 3 nodes. Each node is three lanes of sixteen levels (0..9): the sub's pulse, the hat, the chord's
 * stabs. Written here from how the records are built, not transcribed from any of them and not taken from Grids:
 *   across (BROKEN): straight 8th off-beats (Hood, Basic Channel) .. the off-beat pushed to the 16th before it, swung
 *                    (Minus) .. a dotted-8th cycle, three against four (Deepchord, Dozzy)
 *   up (LIFT):       the floor (Low Blow: the sub's off-beat pulse carries it, a hat, the chord a rare stab) .. the middle
 *                    (Hood) .. the top (Basic Channel: the sub swells after each kick, an open hat, the chord answers)
 * NOW reads the four nodes around it. DENSITY's threshold says how many steps each of those nodes would play (its
 * strongest always, so no lane falls silent and SPACE always has a chord to act on); the lane plays that count blended
 * between them, on the steps whose blended level is highest. So between two nodes the count stays between theirs and
 * one node's steps hand over to the other's a step at a time: a blend, never a pile and never a hole. The kick is on
 * every beat always. */
#include "core.h"

const char *const SK_KNOB[] = { "BROKEN", "LIFT", "DENSITY", "SPACE" };
const float SK_DEF[] = { 0.12f, 0.30f, 0.62f, 0.45f };

/* NODE[y][x][lane]: y 0 the floor .. 2 the top; x 0 straight .. 2 broken; steps 0..15, the kick on 0 4 8 12. The
 * broken nodes keep their cycle's step 8 low in the sub (it falls under the kick): their strongest stays off the beat */
static const char NODE[3][3][LN_N][17] = {
    {   /* the floor */
        { "0090009000900093", "1396129413981295", "0003000000900000" },
        { "0090000900900009", "1259125912591259", "0000000900000300" },
        { "0090090060090090", "5109109109105109", "0000009000000300" },
    },
    {   /* the middle */
        { "0090009000900090", "2495249524952496", "0090000000600005" },
        { "0090000900900009", "2579256825792569", "0009000000700000" },
        { "0090080020080090", "3249249249243249", "0080000009000060" },
    },
    {   /* the top */
        { "9000900090009000", "0192019201920193", "0090000700000500" },
        { "9000900090009000", "0169016901690169", "0009000400090000" },
        { "9000900090009000", "1029029029021029", "0009007005000000" },
    },
};
/* by row (the floor, the middle, the top): each lane's loudness and length (s) */
static const float ROW_GAIN[LN_N][3] = { { 1.0f, 0.85f, 0.72f }, { 0.45f, 0.8f, 0.85f }, { 0.45f, 0.5f, 0.48f } };
static const float ROW_LEN[LN_N][3] = { { 0.15f, 0.22f, 0.55f }, { 0.010f, 0.022f, 0.11f }, { 0.09f, 0.14f, 0.24f } };
/* by column: how late the odd 16ths fall, in 16ths */
static const float COL_SWING[3] = { 0.0f, 0.14f, 0.06f };
/* the chord's brightness, read by the 16th's count: a ring of five against the bar of sixteen */
static const float RING[5] = { 1.0f, 0.55f, 0.8f, 0.45f, 1.25f };
/* the chord: E minor 7 (E3 G3 B3 D4) and the root again a little sharp */
static const int CH_NOTE[5] = { 52, 55, 59, 62, 52 };
static const float CH_DET[5] = { 1.0f, 1.0012f, 0.9991f, 1.0007f, 1.003f };
/* how much each step of the bar holds the metre up (Barlow's indispensability for sixteen 16ths, as a rank: 0 the one ..
 * 15 the last 16th). It takes up to 30% off a step's level (level()), so it sets the accents and, between steps of
 * near level, which of them sounds */
static const uint8_t RANK[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };
static const int AEOLIAN[7] = { 0, 2, 3, 5, 7, 8, 10 };

#define TRAVEL 0.5f                      /* NOW goes half the way left to the HEADING each 16th: a turn is heard on the
                                          * next 16th, and a throw across the whole map lands within half a bar */
#define CH_CEIL 0.4f                     /* the chord and echo bus's ceiling: under it the master's soft clip stays clear */
#define CTL 16u                          /* samples a control tick */
#define KICK_CLICK 0.4f                  /* LOW BLOW's kick has 1: a thud more than a tick */
#define HAT_G 1.5f                       /* the hat's level, after its band */
#define CH_DRIVE 9.0f                    /* the chord into the soft clip, after its low-pass: into it hard (at 2.6 it was
                                          * clean, the review measured) */
#define CH_BIAS 0.6f                     /* and off centre, so the clip makes even products as well as odd */
#define CH_GLP 320.0f                    /* what the clip made is then held between two one-pole high-passes at some 140 Hz
                                          * and a 2-pole low-pass at 320 Hz (485 at LIFT's top, hat_band) */
#define CH_BODY 0.12f                    /* and a one-pole at some 900 Hz (p_op_coef(900)): a grind low down, never a fizz */
#define CH_G 2.0f                        /* the chord's level */

static float dist(float a, float b) { return a > b ? a - b : b - a; }

static float row_of(const float t[3], float y)   /* a row's value at y, between rows linearly */
{
    float g = p_clamp(y, 0.0f, 1.0f) * 2.0f;
    int i = g >= 1.0f ? 1 : 0;
    float f = g - (float)i;
    return t[i] + f * (t[i + 1] - t[i]);
}

/* a node's level at a step, 0..1, with the metre's weight on it */
static float node_level(int y, int x, int lane, int s)
{
    return (float)(NODE[y][x][lane][s] - '0') * (1.0f / 9.0f) * (1.0f - 0.02f * (float)RANK[s]);
}

/* a lane's bar from NOW at the threshold: the four nodes around NOW each count the steps they would play (their
 * strongest always); the lane plays that count, blended, on the steps whose blended level is highest. lv: each step's
 * blended level */
static uint16_t lane_mask(const sk_core *c, int lane, float thr, float *lv)
{
    float gx = p_clamp(c->px, 0.0f, 1.0f) * 2.0f, gy = p_clamp(c->py, 0.0f, 1.0f) * 2.0f, fx, fy, w[4], want = 0.0f;
    int ix = gx >= 1.0f ? 1 : 0, iy = gy >= 1.0f ? 1 : 0, q, s, n, k;
    uint16_t m = 0;
    fx = gx - (float)ix;
    fy = gy - (float)iy;
    w[0] = (1.0f - fx) * (1.0f - fy);
    w[1] = fx * (1.0f - fy);
    w[2] = (1.0f - fx) * fy;
    w[3] = fx * fy;
    for (s = 0; s < 16; s++)
        lv[s] = 0.0f;
    for (q = 0; q < 4; q++) {
        int y = iy + (q >> 1), x = ix + (q & 1), cnt = 0;
        float top = 0.0f;
        for (s = 0; s < 16; s++) {
            float l = node_level(y, x, lane, s);
            lv[s] += w[q] * l;
            if (l > thr)
                cnt++;
            if (l > top)
                top = l;
        }
        if (cnt == 0 && top > 0.0f)      /* its strongest always */
            cnt = 1;
        want += w[q] * (float)cnt;
    }
    n = (int)(want + 0.5f);
    for (k = 0; k < n; k++) {            /* the n highest blended levels; an earlier step wins a tie */
        int best = -1;
        for (s = 0; s < 16; s++)
            if (!(m >> s & 1u) && lv[s] > 0.0f && (best < 0 || lv[s] > lv[best]))
                best = s;
        if (best < 0)
            break;
        m = (uint16_t)(m | (1u << best));
    }
    return m;
}

static void chord_strike(sk_core *c, float vel, float len, int semis)
{
    int i;
    for (i = 0; i < 5; i++)
        c->cinc[i] = p_hz(p_note_hz(CH_NOTE[i] + semis) * CH_DET[i]);
    c->c_vel = vel;
    c->c_amp = vel;
    c->c_ad = p_fall(len);
    c->c_env = 1.0f;
    c->c_ed = p_fall(0.5f * len);
    c->c_bright = RING[c->nstep % 5u];
    c->hits[3]++;
}

static void strike(sk_core *c, int lane, float vel, float len)
{
    if (lane == LN_SUB) {
        c->s_tgt = vel;
        c->s_fall = p_fall(len);
        c->hits[1]++;
    } else if (lane == LN_HAT) {
        p_hat_strike(&c->hat, &c->hk, vel, len, 0);
        c->h_e = 0.0f;
        c->hits[2]++;
    } else
        chord_strike(c, vel, len, c->deg);
}

/* the hat's band from where NOW is up the map: a dull knock (300 .. 620 Hz, under the mids Low Blow keeps empty) from the
 * floor through the middle, opening only over the last third of LIFT, to 2.1 .. 6.1 kHz at the top (Basic Channel's open
 * hat): the brightness is the end's. The chord's grind opens a little with it (320 .. 485 Hz) */
static void hat_band(sk_core *c)
{
    float o = p_clamp((c->py - 0.62f) * (1.0f / 0.38f), 0.0f, 1.0f);
    o *= o;
    if (o == c->h_open)
        return;
    c->h_open = o;
    p_svf_set(&c->hlo, 300.0f * p_exp2(2.8f * o), 0.75f);
    p_svf_set(&c->hhi, 620.0f * p_exp2(3.3f * o), 0.75f);
    c->h_g = HAT_G * (1.0f - 0.61f * o);   /* the wider band, no louder (the open hat as loud as before the knock) */
    p_svf_set(&c->cgk, CH_GLP * p_exp2(0.6f * o), 0.6f);   /* the chord's grind opens with it, only at the top */
}

/* a new 16th: travel, read the map, strike */
static void step_begin(sk_core *c)
{
    float u, thr, room, swing, gx, lv[16];
    int lane, ix;
    c->step = (c->step + 1) & 15;
    c->nstep++;
    c->px += (c->hx - c->px) * TRAVEL;  /* NOW toward the HEADING; it stops there */
    c->py += (c->hy - c->py) * TRAVEL;
    if (dist(c->hx, c->px) < 0.004f && dist(c->hy, c->py) < 0.004f) {
        c->px = c->hx;
        c->py = c->hy;
    }
    hat_band(c);
    if ((c->step & 3) == 0) {            /* the floor: every beat, always */
        p_kick_strike(&c->kick, 1.0f, 196.4f, 38.18f, 0.013f, 0.080f, 2.06f, KICK_CLICK);   /* LOW BLOW's, its click lower */
        p_sub_duck(&c->sub, 1.0f);
        c->kenv = 1.0f;
        c->hits[0]++;
    }
    u = 1.0f - c->dens;                  /* the threshold: 0.12 + 0.85 (1 - DENSITY)^0.75. At 1 the single ghosts (a 1 in
                                          * the nodes) still stay out, so the nodes differ there too */
    thr = 0.12f + 0.85f * p_sqrt(p_sqrt(u * u * u));
    room = 1.0f - thr;
    gx = p_clamp(c->px, 0.0f, 1.0f) * 2.0f;
    ix = gx >= 1.0f ? 1 : 0;
    swing = COL_SWING[ix] + (gx - (float)ix) * (COL_SWING[ix + 1] - COL_SWING[ix]);
    for (lane = 0; lane < LN_N; lane++) {
        uint16_t m = lane_mask(c, lane, thr, lv);
        c->mask[lane] = m;
        if (m >> c->step & 1u) {
            float vel = row_of(ROW_GAIN[lane], c->py) * (0.45f + 0.55f * p_clamp((lv[c->step] - thr) / room, 0.0f, 1.0f));
            float len = row_of(ROW_LEN[lane], c->py);
            uint32_t wait = (c->step & 1) ? (uint32_t)(swing * (float)MAP_L16) : 0u;
            if (wait == 0u)
                strike(c, lane, vel, len);
            else {
                c->pend[lane].vel = vel;
                c->pend[lane].len = len;
                c->pend[lane].wait = wait;
                c->pend[lane].on = 1;
            }
        }
    }
}

static void control(sk_core *c)
{
    p_svf_set(&c->ck, 150.0f + (300.0f + 520.0f * c->h_open) * c->c_env * c->c_bright * c->c_vel, 1.3f);
    c->send += (c->send_t - c->send) * 0.02f;
    c->fb += (c->fb_t - c->fb) * 0.02f;
    c->tone += (c->tone_t - c->tone) * 0.02f;
    p_echo_set(&c->el, MAP_EL, c->fb, c->tone);
    p_echo_set(&c->er, MAP_ER, c->fb, c->tone * 0.8f);
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    sk_zero(c, sizeof *c);
    c->kick.nz = seed;
    c->hat.nz = seed * 2654435761u + 1u;
    c->step = 15;                        /* the first sample begins step 0 */
    c->n = 0;
    c->fresh = 1;
    p_sub_lowblow(&c->sub);
    p_sub_set(&c->sub, 41.2034f, 0.12f, 0.9f, 0.25f);
    p_hband_set(&c->hk, 0.35f, 0.5f, 0.35f);
    c->h_open = -1.0f;                   /* hat_band sets the band on the first 16th */
    c->h_e = 0.0f;
    p_svf_set(&c->ck, 400.0f, 2.4f);
    c->c_bright = 1.0f;
    p_echo_init(&c->el, mem, MAP_EL + 1u);
    p_echo_init(&c->er, mem + MAP_EL + 1u, MAP_ER + 1u);
    for (k = 0; k < SK_NK; k++)
        sk_set(c, k, SK_DEF[k]);
    control(c);
}

/* BROKEN and LIFT set the heading (and NOW too, before the first sample: a boot starts where the knobs are). DENSITY
 * is read on the next 16th. SPACE's three settings are slewed over some 20 ms */
void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k == 0)
        c->hx = v;
    else if (k == 1)
        c->hy = v;
    else if (k == 2)
        c->dens = v;
    else if (k == 3) {
        c->space = v;
        c->send_t = 0.1f + 0.75f * v;
        c->fb_t = 0.3f + 0.55f * v;       /* longer: 0.3 .. 0.85 */
        c->tone_t = 640.0f * p_exp2(-0.45f * v);  /* darker: the repeats under 640 Hz, 470 at the end (the loop's
                                                     * 120 Hz high-pass under it: lower, they would die sooner) */
    }
    if (c->fresh) {
        c->px = c->hx;
        c->py = c->hy;
        c->send = c->send_t;
        c->fb = c->fb_t;
        c->tone = c->tone_t;
    }
}

void map_key(sk_core *c, int key)
{
    int d = key - 7, o = 0;
    while (d < 0) { d += 7; o -= 12; }
    while (d >= 7) { d -= 7; o += 12; }
    c->deg = AEOLIAN[d] + o;             /* the pattern's stabs stay on it until the next key */
    chord_strike(c, row_of(ROW_GAIN[LN_CHORD], c->py), row_of(ROW_LEN[LN_CHORD], c->py), c->deg);
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    int lane, j;
    c->fresh = 0;
    for (i = 0; i < n; i++) {
        float kick, sub, hat, saw = 0.0f, ch, duck, el, er, m, l, r;
        if (c->n == 0)
            step_begin(c);
        if (++c->n >= MAP_L16)
            c->n = 0;
        for (lane = 0; lane < LN_N; lane++)   /* the swung hits */
            if (c->pend[lane].on && --c->pend[lane].wait == 0u) {
                c->pend[lane].on = 0;
                strike(c, lane, c->pend[lane].vel, c->pend[lane].len);
            }
        if (c->ctl == 0u) {
            control(c);
            c->ctl = CTL;
        }
        c->ctl--;
        kick = 0.62f * p_kick_run(&c->kick);
        c->kenv = p_tidy(c->kenv * 0.99975f);
        c->s_tgt = p_tidy(c->s_tgt * c->s_fall);
        c->s_g = p_tidy(c->s_g + (c->s_tgt - c->s_g) * 0.015f);
        sub = 0.55f * c->s_g * p_sub_run(&c->sub);
        c->h_e += (1.0f - c->h_e) * 0.045f;    /* the hat comes in over some 0.5 ms: a knock, not a "chff" */
        hat = p_hat_src(&c->hat) * c->h_e;
        hat = p_svf_run(&c->hl, &c->hlo, hat).hp;
        hat = c->h_g * p_svf_run(&c->hh, &c->hhi, hat).lp;
        for (j = 0; j < 5; j++) {
            c->cph[j] += c->cinc[j];
            saw += (float)(int32_t)c->cph[j] * (1.0f / 2147483648.0f);
        }
        c->c_amp = p_tidy(c->c_amp * c->c_ad);
        c->c_g = p_tidy(c->c_g + (c->c_amp - c->c_g) * 0.0015f);   /* the chord swells in over some 15 ms */
        c->c_env = p_tidy(c->c_env * c->c_ed);
        ch = p_svf_run(&c->cf, &c->ck, 0.2f * saw).lp;   /* the saws' low-pass, then the drive, off centre */
        ch = p_soft(CH_DRIVE * ch + CH_BIAS) - p_soft(CH_BIAS);
        ch = p_op_hp(&c->cdc, 0.02f, ch);                 /* some 140 Hz: the bias's DC and the low products, gone before
                                                           * the swell shapes them */
        ch = p_svf_run(&c->cg, &c->cgk, ch).lp;           /* what the clip made over 320 Hz taken down, 12 dB an octave,
                                                           * 18 past the 900 Hz pole */
        ch = p_op_lp(&c->cbody, CH_BODY, ch) * c->c_g;
        ch = CH_G * p_op_hp(&c->chp, 0.02f, ch);
        el = p_echo_run(&c->el, ch * c->send);
        er = p_echo_run(&c->er, ch * c->send);
        duck = 1.0f - 0.45f * c->kenv;
        m = kick + sub + hat;
        l = m + CH_CEIL * p_soft((ch + 2.4f * el) * duck * (1.0f / CH_CEIL));   /* the chord and its echo have a */
        r = m + CH_CEIL * p_soft((ch + 2.4f * er) * duck * (1.0f / CH_CEIL));   /* ceiling of their own */
        lr[2u * i] = 0.96f * p_soft(l);
        lr[2u * i + 1u] = 0.96f * p_soft(r);
    }
}

int sk_step(const sk_core *c) { return c->step; }
