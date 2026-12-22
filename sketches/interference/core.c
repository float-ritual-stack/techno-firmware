/* SPDX-License-Identifier: MPL-2.0 */
/* INTERFERENCE's sound core. See core.h. Rules: no libm, no libc, no double; nothing is drawn from a generator but the
 * noise (the seed is the hats' and the kick's click's alone), and everything slow is counted in samples, one sample at a
 * time, so any block size gives the same audio. */
#include "core.h"

const char *const SK_KNOB[] = { "CYCLE", "DRIFT", "AGREE", "BEAT" };
const float SK_DEF[] = { 0.0f, 0.30f, 0.85f, 0.30f };    /* the whole figure; a step every 21 bars; meetings rewarded, the rest ghosts; 7.5 cents */

/* the figure, a bar long: X E4 accented, x E4, b B3, . rest. Hits on 0 3 10 11 14, never on a beat but the one, and a
 * difference cover: B meets A once or twice a bar at every one of the fifteen relations, all five times in unison (with
 * 0 3 6 10 13, six relations never met: AGREE at 1 left minutes of nothing). B at CYCLE 12 plays it to 11, then 0 3 again */
const char IF_FIG[16] = { 'X', '.', '.', 'x', '.', '.', '.', '.', '.', '.', 'X', 'b', '.', '.', 'x', '.' };

#define LEN16F ((float)IF_LEN16)
/* the hats in the dark: noise into a band of their own, four poles up from 400 Hz, four down from 900 Hz and a last pole
 * at 1.2 kHz, rising over some 3 ms: a dry, dull tok (Sleeparchive's) with its weight under 1 kHz, little of it over
 * 2 kHz and none over 4 (2026-12-14 review: a band at 1..2.4 kHz put the hats in the upper mids on every off-beat, 6 dB
 * over the old machine there). p_hband's lowest corner is 2.2 kHz: its band is not used */
#define HAT_LO 400.0f
#define HAT_HI 900.0f
#define HAT_OP 0.1572f                   /* p_op_coef(1200) */
#define HAT_LVL 0.40f                    /* ear-weighted some 15 dB under the floor (the bright hats were 3) */
#define ECHO_FB 0.62f                    /* the repeats: longer than they were (0.5), and darker (950 and 750 Hz, from 2.6 and 2.2 kHz) */
#define ECHO_LVL 0.6f                    /* the echo about as loud as the dry notes: they sit back in it (it was 0.7 of a far brighter send) */
#define SEND_K 0.1328f                   /* p_op_coef(1000) */
#define MEET_W 0.4f                      /* a meeting: within 0.4 of a sixteenth (some 48 ms), full at 0 */

/* ---------------------------------------------------------------- the notes ---
 * In the dark and behind the floor (sketches/README.md, rule 11). E4 and B3 still, a choice nobody has heard: an octave
 * down (E3, B2) they are the sub's own 4th and 3rd harmonics, inside the kick's sweep, and may fuse with the floor; that
 * octave passes the check too (pitch_of is the one line). A sine that starts at phase 0
 * on every strike (so two strikes a few milliseconds apart comb), a soft thud of pitch on its front (12% over 4 ms, where
 * it was a knock of 50% over 3 ms), a 4 ms rise (it was 1), a fall of 0.40 s (a meeting rewarded rings longer). Each note
 * is ground (if_grind: lopsided into the soft clip, its 2nd and 3rd harmonics some 15 and 18 dB under it: thicker, never
 * fizzier), and each player is heard through a wall (if_walled: four poles at 900 Hz): nothing of it reaches 2 kHz. */
#define NOTE_LEN 0.40f
#define NOTE_LVL 0.15f                   /* the players, some 11 dB under the kick (they were 5) */
#define WALL_HZ 900.0f
#define GRIND 2.0f                       /* the drive into the clip */
#define GRIND_B 0.25f                    /* its lean: the even harmonics */
#define GRIND_N 0.7172f                  /* 1 / the ground sine's largest swing, so a note keeps its level */
#define GIVE_SEND 1.2f                   /* under AGREE's middle, what of a note that gave way goes into the echo */

/* a note ground, before its level (so AGREE's louder and softer notes keep their difference): lopsided into the soft
 * clip, the lean taken out again */
static float if_grind(float x)
{
    return (p_soft(GRIND * (x + GRIND_B)) - p_soft(GRIND * GRIND_B)) * GRIND_N;
}

/* a player's sum walled: its DC out (the lean leaves some), then two poles and two more */
static float if_walled(if_wall *w, const p_svf_k *k, float x)
{
    x = p_dc_run(&w->dc, x);
    x = p_svf_run(&w->w1, k, x).lp;
    return p_svf_run(&w->w2, k, x).lp;
}

static void note_strike(if_note *v, float hz, float vel, float len_s, float send)
{
    int i, q = 0;
    for (i = 1; i < IF_SLOTS; i++)       /* the quietest slot */
        if (v[i].lvl < v[q].lvl)
            q = i;
    v[q].ph = 0;
    v[q].hz = hz;
    v[q].lvl = vel;
    v[q].ad = p_fall(len_s);
    v[q].att = 0.0f;
    v[q].pe = 1.0f;
    v[q].send = send;
}

static float note_run(if_note *v, float ratio, float *send)
{
    float y, s = 0.0f, e = 0.0f;
    int i;
    for (i = 0; i < IF_SLOTS; i++) {
        if (v[i].lvl == 0.0f)
            continue;
        v[i].ph += p_hz(v[i].hz * ratio * (1.0f + 0.12f * v[i].pe));
        v[i].pe *= 0.99433f;             /* 4 ms */
        if (v[i].att < 1.0f)
            v[i].att += 1.0f / 176.0f;   /* 4 ms */
        y = v[i].lvl * if_grind((v[i].att < 1.0f ? v[i].att : 1.0f) * p_sin(v[i].ph));
        v[i].lvl *= v[i].ad;
        if (v[i].lvl < 1e-5f)
            v[i].lvl = 0.0f;
        s += y;
        e += v[i].send * y;
    }
    *send += e;
    return s;
}

/* how much of a note that gave way (by m, 0..1) goes into the echo: GIVE_SEND at all of it, three quarters of that at half */
static float give_send(float m) { return GIVE_SEND * (2.0f - m) * m; }

static float pitch_of(char ch) { return ch == 'b' ? 246.9417f : 329.6276f; }
static float vel_of(char ch) { return ch == 'X' ? 1.0f : ch == 'b' ? 0.85f : 0.75f; }

/* ---------------------------------------------------------------- meetings ---
 * closeness: how much a strike meets the other player (1 at the same instant, 0 from 0.4 of a sixteenth). AGREE says
 * what a meeting does (if_gain, core.h). Over the middle the meetings are louder, ring longer and go into the echo, and
 * the rest fall to ghosts. Under it A keeps its note and B gives way: its meeting note fades out of its place and comes a
 * sixteenth later, when neither A nor B plays that sixteenth (a hocket; with no room it is simply gone), and what gave way
 * goes into the echo as much as it gave (both its halves). At the middle nothing goes into the echo */
static void sound(sk_core *c, if_note *v, char ch, float gain, float len, float send, int is_b)
{
    if (gain < 0.02f)
        return;
    note_strike(v, pitch_of(ch), vel_of(ch) * gain, len, send);
    if (gain > 0.15f) {
        if (is_b) {
            uint32_t pos = (c->g & 3u) * IF_LEN16 + c->n, d = pos < 2u * IF_LEN16 ? pos : 4u * IF_LEN16 - pos;
            c->hits_b++;
            if (d >= 441u && d <= 1764u)  /* 10..40 ms from a kick: a flam against the floor */
                c->flams++;
        } else
            c->hits_a++;
    }
}

/* room: (B only) neither player has a note on the sixteenth after this one */
static void play(sk_core *c, if_note *v, char ch, float closeness, int is_b, int room)
{
    float a = c->agree, gain = if_gain(closeness, a, is_b), len = NOTE_LEN, send = 0.0f;
    if (is_b)
        c->strikes_b++;
    else
        c->strikes_a++;
    if (a < 0.5f) {
        float moved = 1.0f - gain;
        send = give_send(moved);         /* what gives way steps back into the dark */
        if (is_b && room && moved > 0.02f && c->pend == 0u) {
            c->pend = IF_LEN16;
            c->pend_ch = ch;
            c->pend_g = moved;
        }
    } else {
        float w = 2.0f * (a - 0.5f);
        len *= 1.0f + 1.6f * w * closeness;
        send = 0.7f * w * closeness;
    }
    sound(c, v, ch, gain, len, send, is_b);
}

static float close_of(float d) { return d < MEET_W ? 1.0f - d * (1.0f / MEET_W) : 0.0f; }

/* ---------------------------------------------------------------- the slide ---
 * B holds hold_len samples, then glides one sixteenth on over IF_GLIDE_BARS along a smoothstep, then off_int + 1 and the
 * glide back to 0: continuous. Counted in samples, so a turn of DRIFT keeps what was held so far. */
#define GLIDE_INC 16772u                 /* 2^32 / (IF_GLIDE_BARS bars of sixteenths) */
static float glide_of(const sk_core *c)
{
    float u = (float)(c->gph >> 8) * (1.0f / 16777216.0f);
    return c->gliding ? u * u * (3.0f - 2.0f * u) : 0.0f;
}

/* B, this sample: where it is, and a strike when it begins a sixteenth of its own */
static void b_tick(sk_core *c)
{
    uint32_t ib;
    int32_t d;
    if (c->drift_on) {
        if (!c->gliding) {
            if (++c->hold_n >= c->hold_len) {
                c->gliding = 1;
                c->gph = 0;
            }
        } else {
            uint32_t prev = c->gph;
            c->gph += GLIDE_INC;
            if (c->gph < prev) {         /* a glide done: a sixteenth on, the glide back to 0, a new hold */
                c->off_int++;
                c->gliding = 0;
                c->gph = 0;
                c->hold_n = 0;
            }
        }
    }
    c->offf = glide_of(c) * LEN16F;
    ib = c->g + c->off_int + ((float)c->n + c->offf >= LEN16F ? 1u : 0u);
    d = (int32_t)(ib - c->ib_last);
    c->ib_last = ib;
    if (d <= 0)
        return;
    {
        char ch = if_bch(c->len_b, ib);
        if (ch != '.') {                 /* how near A's nearest sixteenth is, and whether A or B plays the next */
            uint32_t half = IF_LEN16 / 2u, sa = c->n < half ? c->g : c->g + 1u;
            float dist = (float)(c->n < half ? c->n : IF_LEN16 - c->n) * (1.0f / LEN16F);
            play(c, c->nb, ch, IF_FIG[sa & 15u] != '.' ? close_of(dist) : 0.0f, 1,
                 IF_FIG[(sa + 1u) & 15u] == '.' && if_bch(c->len_b, ib + 1u) == '.');
        }
    }
}

/* A's sixteenth (n == 0, after b_tick): the floor, the hats, A's strike and its meeting with B's nearest */
static void a_tick(sk_core *c)
{
    uint32_t s = c->g & 15u;
    char ch = IF_FIG[s];
    if ((s & 3u) == 0) {
        p_kick_lowblow(&c->kick, 1.0f);
        p_sub_duck(&c->sub, 1.0f);
        c->kicks++;
    }
    if ((s & 3u) == 2u) {                /* the off-beat, and a ghost before the one */
        p_hat_strike(&c->hat, &c->hk, s == 14u ? 0.8f : 0.7f, 0.035f, 0);
        c->hrise = 0.0f;
        c->hats++;
    } else if (s == 15u) {
        p_hat_strike(&c->hat, &c->hk, 0.22f, 0.02f, 0);
        c->hrise = 0.0f;
        c->hats++;
    }
    if (ch != '.') {
        float fr = c->offf;              /* how far into its sixteenth B is */
        uint32_t j = fr <= 0.5f * LEN16F ? c->ib_last : c->ib_last + 1u;
        float dist = fr <= 0.5f * LEN16F ? fr * (1.0f / LEN16F) : 1.0f - fr * (1.0f / LEN16F);
        float cl = if_bch(c->len_b, j) != '.' ? close_of(dist) : 0.0f;
        if (cl > 0.5f)
            c->meets++;
        play(c, c->na, ch, cl, 0, 0);
    }
}

static void place_b(sk_core *c, uint32_t ahead)
{
    c->off_int = ahead;
    c->gliding = 0;
    c->gph = 0;
    c->hold_n = 0;                       /* it holds there first */
    c->offf = 0.0f;
    c->ib_last = c->g + ahead;           /* begun already: no strike for the move itself */
}

/* ---------------------------------------------------------------- the contract --- */
void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    sk_zero(c, sizeof *c);
    c->seed = seed;
    c->kick.nz = seed * 747796405u + 1u;
    c->hat.nz = seed * 2891336453u + 7u;
    p_sub_lowblow(&c->sub);
    p_hband_set(&c->hk, 0.5f, 0.5f, 0.3f);   /* p_hat_strike reads its m (the metal's tuning): noise does not use it */
    p_svf_set(&c->hk_hp, HAT_LO, 0.7071f);
    p_svf_set(&c->hk_lp, HAT_HI, 0.8f);
    p_svf_set(&c->wk, WALL_HZ, 0.7071f);
    p_echo_init(&c->el, mem, IF_DL);
    p_echo_init(&c->er, mem + IF_DL, IF_DR);
    p_echo_set(&c->el, 3u * IF_LEN16, ECHO_FB, 950.0f);
    p_echo_set(&c->er, 5u * IF_LEN16, ECHO_FB, 750.0f);
    c->el.hpc = c->er.hpc = p_op_coef(150.0f);   /* the repeats keep off the sub, and keep their body */
    c->key = -1;
    c->ib_last = 0xFFFFFFFFu;            /* B's first sixteenth begins with the first sample, on A's */
    c->len_b = 16;
    c->pend_ch = '.';
    for (k = 0; k < SK_NK; k++) {
        c->k[k] = -1.0f;
        sk_set(c, k, SK_DEF[k]);
    }
    c->beat = c->beat_t;
}

void sk_set(sk_core *c, int k, float v)
{
    float old;
    v = p_clamp(v, 0.0f, 1.0f);
    if (k < 0 || k >= SK_NK || v == c->k[k])
        return;
    old = c->k[k];
    c->k[k] = v;
    switch (k) {
    case 0:                              /* CYCLE: how much of the figure B plays before it starts it again; its place stays */
        c->len_b = if_cycle(v);
        break;
    case 1: {                            /* DRIFT: held, then a hold and a glide every 48 .. 24 .. 12 .. 6 .. 3 bars */
        int up = v > old && old >= 0.0f;
        c->drift_on = v > 0.0f;
        if (c->drift_on) {
            float hold = (if_drift_bars(v) - (float)IF_GLIDE_BARS) * (16.0f * LEN16F);
            c->hold_len = hold > 1.0f ? (uint32_t)hold : 1u;
            if (c->ib_last == 0xFFFFFFFFu)   /* before the first sample: B with A for a fifth of a hold (7 s as built) */
                c->hold_n = c->hold_len - c->hold_len / 5u;
            else if (up && !c->gliding)  /* turned up: the hold ends at once; turned down, B stays */
                c->hold_n = c->hold_len;
        }
        break;
    }
    case 2:                              /* AGREE: B gives way .. all of both .. meetings, the rest ghosts (if_gain) */
        c->agree = v;
        break;
    case 3:                              /* BEAT: B over A by 0 .. 25 cents */
        c->beat_t = p_exp2(if_cents(v) * (1.0f / 1200.0f));
        break;
    }
}

void if_key(sk_core *c, int k)
{
    if (k >= 0 && k < 16)
        c->key = k;
}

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
        float kk, sb, flr, hat, pa, pb, send = 0.0f, el, er, l, r;
        if (c->key >= 0) {               /* a white key: B k ahead, at once */
            place_b(c, (uint32_t)c->key);
            c->key = -1;
            c->keyn++;
        }
        b_tick(c);
        if (c->n == 0)
            a_tick(c);
        if (c->pend > 0u && --c->pend == 0u)   /* B's note that gave way, a sixteenth on */
            sound(c, c->nb, c->pend_ch, c->pend_g, NOTE_LEN, give_send(c->pend_g), 1);
        c->beat += (c->beat_t - c->beat) * 0.0008f;
        kk = 0.45f * p_kick_run(&c->kick);
        sb = 0.30f * p_sub_run(&c->sub);
        flr = kk + sb;
        c->hrise += (1.0f - c->hrise) * 0.012f;   /* some 3 ms to the top of a hat */
        hat = p_hat_src(&c->hat) * c->hrise;
        hat = p_svf_run(&c->hb_hp, &c->hk_hp, hat).hp;
        hat = p_svf_run(&c->hb_hp2, &c->hk_hp, hat).hp;
        hat = p_svf_run(&c->hb_lp, &c->hk_lp, hat).lp;
        hat = p_svf_run(&c->hb_lp2, &c->hk_lp, hat).lp;
        hat = HAT_LVL * p_op_lp(&c->hb_op, HAT_OP, hat);
        pa = NOTE_LVL * if_walled(&c->wa, &c->wk, note_run(c->na, 1.0f, &send));
        pb = NOTE_LVL * if_walled(&c->wb, &c->wk, note_run(c->nb, c->beat, &send));
        send = p_op_lp(&c->send_lp, SEND_K, if_walled(&c->ws, &c->wk, send));   /* the send through the players' wall and a
                                                 * pole more, before the first repeat: a repeat is never brighter than the dry */
        el = p_echo_run(&c->el, 0.22f * send);
        er = p_echo_run(&c->er, 0.22f * send);
        l = flr + hat + 0.80f * pa + 0.45f * pb + ECHO_LVL * el;
        r = flr + hat + 0.45f * pa + 0.80f * pb + ECHO_LVL * er;
        lr[2u * i] = ceil_(l);
        lr[2u * i + 1u] = ceil_(r);
#ifdef IF_STEMS                          /* the measures' taps (host only): each voice as it goes into the sum */
        IF_STEMS(kk, sb, hat, 0.80f * pa, 0.45f * pa, 0.45f * pb, 0.80f * pb, ECHO_LVL * el, ECHO_LVL * er, lr[2u * i], lr[2u * i + 1u]);
#endif
        if (++c->n >= IF_LEN16) {
            c->n = 0;
            c->g++;
        }
    }
}

int sk_step(const sk_core *c) { return (int)(c->g & 15u); }
