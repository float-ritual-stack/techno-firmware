/* SPDX-License-Identifier: MPL-2.0 */
/* INC's sound core. See core.h. Rules: no libm, no libc, no double; nothing is drawn (the seed is the noise's alone),
 * and anything slow is counted in samples. */
#include "core.h"

const char *const SK_KNOB[] = { "HEADING", "SPREAD", "TONE", "SPACE" };
const float SK_DEF[] = { 0.47f, 0.55f, 0.25f, 0.4f };  /* HEADING on cell 8, lags 2 and 4: cells of 12, 8 and 7; no rounding tie a detent away */

/* ---------------------------------------------------------------- the cells ---
 * Sixteen cells, each a rhythm for the hats and a figure for the tone voice, of their own lengths (one character a
 * sixteenth). Played together (SPREAD at 0) a cell's two halves interlock; apart, they meet other cells.
 * Hats: . rest, x closed, X closed and accented, o open.
 * Tone: . rest, B B3, D D4, e E4, g G4, a A4, b B4, c C5, d D5, E E5, G G5: E minor, no F (the flat second is psy's).
 * An octave over the first draft, out of the kick's body (it filled 125..250 Hz); the body the tone voice grinds an
 * octave under each note lies there again, some 10 dB under the kick. No figure is all rests: TONE always has something
 * to act on. */
static const char *const HAT[INC_NC] = {   /* no two alike: a step of SPREAD always changes the hats' figure */
    "..x.", "..X...x.", "..x..xx.", "..o.", "..x.x.", ".xX..xX.", "x.X.", "..x.xx.x.", "..o...x.", "..xX..x.",
    "..x", "..x..x.", "..X.x.x.", "...o", "xxXx", ".x..",
};
static const char *const FIG[INC_NC] = {
    "..e.............", "..e.....e..g....", "..e..b", "...e..g", "..e..", "..g..e..b..e....", "..g.e...",
    "..a..g..e...", ".e.e..b.e.e..d..", "..E..b..g..", "...d..e", "..e..g..a..g....", "..b..E..",
    "..e...d...", "...e.........B..", "..e.....D.......",
};

static uint32_t slen(const char *s)
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}

static int note_of(char ch)              /* a figure's character: MIDI note, or -1 */
{
    switch (ch) {
    case 'B': return 59;
    case 'D': return 62;
    case 'e': return 64;
    case 'g': return 67;
    case 'a': return 69;
    case 'b': return 71;
    case 'c': return 72;
    case 'd': return 74;
    case 'E': return 76;
    case 'G': return 79;
    default: return -1;
    }
}

/* the white keys: sixteen places climbing from E4 in E minor without F (E G A B C D), the figures' register up to B6.
 * Not lower: an octave down, with the body an octave under that, the bottom keys sat on the kick and the sub */
static const int8_t KEYS[16] = { 64, 67, 69, 71, 72, 74, 76, 79, 81, 83, 84, 86, 88, 91, 93, 95 };

/* ---------------------------------------------------------------- the tone voice ---
 * Two-operator FM with a body an octave under it, ground together in a lopsided soft clip and heard through a wall: a
 * four-pole low-pass after the clip. The clip makes what lies between and over the two (the fifth over the note, its
 * octave, the tenth: 1.5, 2 and 2.5 times), all of it under the wall at the default, so the grit is in the low mids
 * and is not filtered away; nothing fizzes (rule 11). The wall stands a multiple of each note over it, so the note
 * itself is always heard. TONE opens the wall, the index and the drive together: at 0 a near sine and its body with the
 * wall 1.5 times over the note, a growl; at the default (0.25) a muffled, ground dot (2.8 times: 920 Hz over E4); at the
 * middle a hollow, woody pluck (ratio 2, index 3.5) with the wall at 5.6 times, still dull; past it the modulator leaves
 * the harmonics for 3.5 and the index climbs to 7 while the wall opens to 21 times: metal, the treat at the end. The
 * index falls after each strike (60 ms); a note swells in over some 14 ms (10..90%), never struck. */
#define INC_BIAS 0.25f                   /* the clip's lean, in a full strike: how far off centre it bites */
#define INC_BODY 0.6f                    /* the body an octave under the note: the clip grinds it into the note */
#define INC_DN(d) (2.0f / (p_soft((d) * (1.0f + INC_BIAS)) - p_soft((d) * (INC_BIAS - 1.0f))))   /* a full strike, peak to peak, back at its own level */
#define INC_WALL(v) (1.5f * p_exp2(3.8f * (v)))   /* TONE's wall, in multiples of the note: 1.5 .. 2.8 (default) .. 5.6 .. 21 */

static void fm_strike(inc_fm *f, int note, float vel)
{
    f->hz = p_note_hz(note);
    f->inc = p_hz(f->hz);
    f->peak = vel;
    f->att = 1;
    f->ixe = 1.0f;
}

static float fm_run(inc_fm *f, float ix, float rat, float drv, float dn, float dcc)
{
    float m, y;
    if (f->att) {                        /* rises from where it was, over some 14 ms (10..90%): a swell, not a strike */
        f->lvl += (f->peak - f->lvl) * 0.0035f;
        if (f->lvl >= 0.98f * f->peak)
            f->att = 0;
    } else {
        f->lvl *= f->ad;
        if (f->lvl < 1e-6f)
            f->lvl = 0.0f;
    }
    if (f->lvl == 0.0f && !f->att)
        return p_op_hp(&f->dc, dcc, 0.0f) * dn;
    f->ixe *= 0.99962f;                  /* 60 ms */
    f->mph += p_hz(f->hz * rat);
    m = ix * (0.4f + 0.6f * f->ixe) * p_sin(f->mph);
    f->ph += f->inc;
    m *= 1.0f / 6.2831853f;              /* the offset in turns, folded into one turn: an index past pi is not clipped */
    m -= (float)(int)m;
    m = m > 0.5f ? m - 1.0f : m < -0.5f ? m + 1.0f : m;
    f->bph += f->inc >> 1;
    y = p_sin(f->ph + p_pm(m * P_TURN)) + INC_BODY * p_sin(f->bph);   /* and its body an octave under, into the clip with it */
    y = f->lvl * y / (1.0f + 0.05f * ix);      /* the level of a phase-modulated sine stands; brighter sounds louder, a little */
    /* into a lopsided clip: the top flattens before the bottom, so it makes the even harmonics, the 2nd an octave over
     * the note, under the wall at every turn of TONE: grit the wall cannot take away */
    y = p_soft(drv * (y + INC_BIAS)) - p_soft(drv * INC_BIAS);
    return p_op_hp(&f->dc, dcc, y) * dn; /* the lopsided clip pushes the floor about with the level: out, under 90 Hz */
}

static float fm_out(sk_core *c, inc_fm *f)   /* through the wall (TONE's low-pass, four poles: a wall, not a tilt) */
{
    float y = p_svf_run(&f->lp, &f->wk, fm_run(f, c->ix, c->rat, c->drv, c->dn, c->dcc)).lp;
    return p_svf_run(&f->lp2, &f->wk, y).lp;
}

/* the wall stands a multiple of the note over it (INC_WALL), so every note's own pitch is heard at every turn of TONE
 * and only what is over it goes: set on a strike, and for the notes ringing when TONE moves */
static void fm_wall(const sk_core *c, inc_fm *f)
{
    p_svf_set(&f->wk, (f->hz > 20.0f ? f->hz : 330.0f) * c->wall, 0.7071f);
}

/* ---------------------------------------------------------------- the walk ---
 * Places are counted without wrapping (a player 3 behind cell 2 is at -1, on cell 16); a cell is the place mod 16.
 * A player's place is a function of the two knobs alone: HEADING less its lag, SPREAD x 4 for the hats, x 7 for tone 2,
 * none for tone 1, rounded. Nothing is drawn: a detent that moves no lag moves nothing, and out and back is home. */
#define INC_MOD(p) ((((p) % INC_NC) + INC_NC) % INC_NC)
static const float LAG_MAX[3] = { 4.0f, 0.0f, 7.0f };

static int target(const sk_core *c, int v) { return c->head - (int)(c->k[1] * LAG_MAX[v] + 0.5f); }

/* a player on its way: a cell a step toward its place, on a beat, a bar at least after its last step. A step back the
 * way it came waits for nothing but the beat: a knob brushed out and back is home on the next beat */
static void travel(sk_core *c, int v)
{
    int t = target(c, v), dir;
    inc_walk *w = &c->w[v];
    if (w->wait > 0)
        w->wait--;
    if (w->pos == t || (c->gstep & 3u) != 0)
        return;
    dir = t > w->pos ? 1 : -1;
    if (w->wait > 0 && dir == w->dir)
        return;
    w->pos += dir;
    w->cur = INC_MOD(w->pos);
    w->dir = dir;
    w->wait = 16u;
}

/* every player on its place at once: at the start, and for a knob set before the first sample (the boot's knobs) */
static void place(sk_core *c)
{
    int v;
    for (v = 0; v < 3; v++) {
        c->w[v].pos = target(c, v);
        c->w[v].cur = INC_MOD(c->w[v].pos);
    }
}

int inc_travelling(const sk_core *c)
{
    int v;
    for (v = 0; v < 3; v++)
        if (c->w[v].pos != target(c, v))
            return 1;
    return 0;
}

/* the hats, in the dark: noise into a band of their own, 1.1 .. 2 kHz and a last pole at 2.4 kHz, so a hit is a dry,
 * dull tick (Sleeparchive's), little of it in the presence over 2 kHz and almost nothing over 4 kHz, its peaks some
 * 10 dB under the kick's, rising over some 3 ms. p_hband's lowest corner is 2.2 kHz:
 * its band is not used */
static void hat_play(sk_core *c, char ch)
{
    float vel, len;
    switch (ch) {
    case 'x': vel = 0.55f; len = 0.030f; break;
    case 'X': vel = 1.0f; len = 0.040f; break;
    case 'o': vel = 0.75f; len = 0.120f; break;
    default: return;
    }
    p_hat_strike(&c->hat, &c->hk, vel, len, 0);
    c->hrise = 0.0f;
    c->w[0].hits++;
}

static void tone_play(sk_core *c, inc_fm *f, int v)
{
    const char *s = FIG[c->w[v].cur];
    int note = note_of(s[c->gstep % slen(s)]);   /* the one clock: two players on one cell play it together */
    if (note >= 0) {
        fm_strike(f, note, 1.0f);
        fm_wall(c, f);
        c->w[v].hits++;
    }
}

/* the sixteenth: the players on their way, the kick, the hats' cell and the two tone players' */
static void floor_tick(sk_core *c)
{
    int v;
    for (v = 0; v < 3; v++)
        travel(c, v);
    if ((c->gstep & 3u) == 0) {
        p_kick_lowblow(&c->kick, 1.0f);
        p_sub_duck(&c->sub, 1.0f);
        c->kicks++;
    }
    {
        const char *h = HAT[c->w[0].cur];
        hat_play(c, h[c->gstep % slen(h)]);
    }
    tone_play(c, &c->fa, 1);
    tone_play(c, &c->fb, 2);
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
    p_hband_set(&c->hk, 0.48f, 0.55f, 0.35f);   /* p_hat_strike reads its m (the metal's tuning): noise does not use it */
    p_svf_set(&c->hk_hp, 1100.0f, 0.7071f);
    p_svf_set(&c->hk_lp, 2000.0f, 0.7071f);
    c->fa.ad = c->fb.ad = c->fh.ad = p_fall(0.30f);
    c->dcc = p_op_coef(90.0f);
    c->rat = c->rat_t = 2.0f;
    p_echo_init(&c->el, mem, INC_DL);
    p_echo_init(&c->er, mem + INC_DL, INC_DR);
    c->el.hpc = c->er.hpc = p_op_coef(250.0f);   /* the repeats keep out of the sub and the kick's body */
    p_svf_set(&c->shk, 280.0f, 0.7071f);   /* and so does the send: the tone's body grinds dry, its echo is thin */
    for (k = 0; k < SK_NK; k++) {
        c->k[k] = -1.0f;
        sk_set(c, k, SK_DEF[k]);
    }
    place(c);                            /* each player starts on its place, not on the way there */
    c->ix = c->ix_t;                     /* and the sound where the knobs are */
    c->rat = c->rat_t;
    c->drv = c->drv_t;
    c->dn = INC_DN(c->drv);
    c->snd = c->snd_t;
    c->fbk = c->fbk_t;
    c->el.d = 3u * INC_LEN16;
    c->er.d = 5u * INC_LEN16;
    c->el.fb = c->er.fb = c->fbk;
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k < 0 || k >= SK_NK || v == c->k[k])
        return;
    c->k[k] = v;
    switch (k) {
    case 0:                              /* HEADING: cell 1 .. 16, a sixteenth of the turn each; the players set off on the next beat */
        c->head = (int)(v * 15.0f + 0.501f);   /* a hair over a half: a hundredth on the knob rounds as the screen rounds it */
        if (c->gstep == 0 && c->n == 0)
            place(c);                    /* before the first sample: where the machine starts, no walk */
        break;
    case 1:                              /* SPREAD: the others' cells behind HEADING (target()) */
        if (c->gstep == 0 && c->n == 0)
            place(c);
        break;
    case 2:                              /* TONE: the index 0 .. 3.5 at the middle .. 7 (folded, never clipped); ratio 2, then to 3.5
                                          * past the middle; the wall 1.5 .. 5.6 at the middle .. 21 times the note */
        c->ix_t = 7.0f * v;
        c->rat_t = v > 0.5f ? 2.0f + 1.5f * (2.0f * v - 1.0f) * (2.0f * v - 1.0f) : 2.0f;
        c->wall = INC_WALL(v);
        fm_wall(c, &c->fa);
        fm_wall(c, &c->fb);
        fm_wall(c, &c->fh);
        c->drv_t = 1.0f + 3.5f * v;      /* and the drive 1 .. 4.5: at 0 the body barely ground, harder as the wall opens */
        break;
    case 3:                              /* SPACE: dry .. a dark dub echo that keeps going, longer and darker as it grows: the
                                          * loop's corner 1.5 kHz .. 650 Hz, the send darkened to it before the first repeat and
                                          * thinned under 280 Hz (the tone's body grinds dry; its repeats leave the kick's body
                                          * alone). The send rises fast over the first quarter, so that quarter is heard */
        c->snd_t = v * (1.5f + v * (-1.867f + 2.167f * v));   /* the send: 0.29 at a quarter, 0.44 at the default, 1.8 at 1 */
        c->fbk_t = 0.3f + 0.6f * v;     /* a tail to -60 dB of some 3 s at the default, 5.6 s at 1 (an E4 burst, one line) */
        c->el.damp = c->er.damp = c->sdc = p_op_coef(1500.0f * p_exp2(-1.2f * v));
        break;
    }
}

void inc_key(sk_core *c, int w)
{
    if (w < 0 || w > 15)
        return;
    fm_strike(&c->fh, KEYS[w], 1.0f);
    fm_wall(c, &c->fh);
    c->keyn++;
}

/* the levels of the voices over the floor: back, under the kick (rule 11) */
#define INC_HATS 0.50f
#define INC_TONE 0.054f
#define INC_ECHO 1.1f
#define INC_HOP 0.30f                    /* the hats' last pole: p_op_coef(2400) */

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
        float kk, sb, flr, hat, ta, tb, th, sd, send, l, r, el, er;
        if (c->n == 0)
            floor_tick(c);
        c->ix += (c->ix_t - c->ix) * 0.0005f;
        c->rat += (c->rat_t - c->rat) * 0.0005f;
        c->snd += (c->snd_t - c->snd) * 0.0005f;
        c->fbk += (c->fbk_t - c->fbk) * 0.002f;
        c->el.fb = c->er.fb = c->fbk;
        kk = 0.45f * p_kick_run(&c->kick);
        sb = 0.32f * p_sub_run(&c->sub);
        flr = kk + sb;
        c->hrise += (1.0f - c->hrise) * 0.012f;   /* some 3 ms to the top of a hit */
        hat = p_hat_src(&c->hat) * c->hrise;
        hat = p_svf_run(&c->hb_hp, &c->hk_hp, hat).hp;
        hat = p_svf_run(&c->hb_hp2, &c->hk_hp, hat).hp;   /* four poles under the band: the tick leaves the tone's mids alone */
        hat = p_svf_run(&c->hb_lp, &c->hk_lp, hat).lp;
        hat = INC_HATS * p_op_lp(&c->hb_op, INC_HOP, hat);
        c->drv += (c->drv_t - c->drv) * 0.0005f;
        c->dn = INC_DN(c->drv);
        ta = INC_TONE * fm_out(c, &c->fa);
        tb = INC_TONE * fm_out(c, &c->fb);
        th = 1.5f * INC_TONE * fm_out(c, &c->fh);
        sd = c->snd * (ta + tb + th + 0.25f * hat);
        send = p_op_lp(&c->sl, c->sdc, p_svf_run(&c->shp, &c->shk, sd).hp);
        el = p_echo_run(&c->el, send);
        er = p_echo_run(&c->er, send);
        l = flr + 0.9f * hat + 0.85f * ta + 0.5f * tb + 0.7f * th + INC_ECHO * el;
        r = flr + 0.95f * hat + 0.5f * ta + 0.85f * tb + 0.7f * th + INC_ECHO * er;
        lr[2u * i] = ceil_(l);
        lr[2u * i + 1u] = ceil_(r);
        if (++c->n >= INC_LEN16) {
            c->n = 0;
            c->gstep++;
        }
    }
}

int sk_step(const sk_core *c) { return (int)(c->gstep & 15u); }
