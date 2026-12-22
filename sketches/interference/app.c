/* SPDX-License-Identifier: MPL-2.0 */
/* INTERFERENCE's app: sketches/common/sk_app.c with two lanes. K1..K4 are CYCLE, DRIFT, AGREE and BEAT, a detent a
 * hundredth. The screen: the four knobs in plain words (by the core's laws in core.h); a dial of how far B is ahead of A (sixteen places, the hand
 * between two while B glides); then two lanes, A over B, the next fourteen sixteenths coming in from the right, each
 * strike drawn as loud as AGREE will let it sound, and a line between two that meet: you see a meeting coming. The beats
 * of the kick are ticks between the lanes. A white key puts B that many sixteenths ahead (w0: with A).
 * No banners, no shake; PLAY lights on the beat. Nothing is saved.
 * Two contexts: app_frame (the main loop) writes volatile wants; app_render (the audio interrupt) owns the core. */
#define SK_STEPS 16

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;   /* the echo's lines: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];     /* one block, stereo: static, not on the interrupt's stack */

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* what the audio side last sent the core (the host's expect kN) */
static volatile int32_t shown_step = -1; /* A's sixteenth, for the screen */
static volatile uint32_t shown_g;        /* A's sixteenths since the start */
static volatile int32_t shown_rel, shown_len;   /* B: its sixteenth's lead over A's, its loop (CYCLE) */
static volatile uint32_t shown_jb;      /* B's place: its sixteenths since the start */
static volatile float shown_fa, shown_fb, shown_ahead;    /* how far into its sixteenth A is, B's glide, B's lead */
static volatile uint32_t shown_keyn, shown_meets, shown_bar_meets;   /* keys taken, meetings so far, in the last whole bar */
static uint32_t bar_at, meets_at;        /* the audio side's: the bar it counts in, meetings at its start */
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;           /* app_panic: silence */
static volatile uint8_t key_q[8];        /* white keys pressed, for the audio side */
static volatile uint32_t key_w, key_r;
static float gain_now;

void app_init(void)
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, sk_mem);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, (float)applied[k] * 0.01f);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int k;
    for (k = 0; k < SK_NK; k++) {        /* the hand's wants, at the block's start */
        int32_t w = want[k];
        if (w != applied[k]) {
            applied[k] = w;
            sk_set(&core, k, (float)w * 0.01f);
        }
    }
    while (key_r != key_w) {             /* the keys pressed since the last block */
        if_key(&core, key_q[key_r & 7u]);
        key_r++;
    }
    while (done < n) {
        uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        sk_render(&core, sk_buf, m);
        for (i = 0; i < m; i++) {
            float l = sk_buf[2u * i], r = sk_buf[2u * i + 1u];
            gain_now += (gain - gain_now) * 0.004f;
            if (!(l - l == 0.0f) || !(r - r == 0.0f)) {   /* NaN or infinity: silence, never an undefined cast */
                out_bad++;
                l = r = 0.0f;
            }
            if (hush)
                l = r = 0.0f;
            if (l > 0.001f || l < -0.001f)
                out_sound = 1;
            if (l >= 1.0f || l <= -1.0f || r >= 1.0f || r <= -1.0f)
                out_clips++;
            l = l > 1.0f ? 1.0f : l < -1.0f ? -1.0f : l;
            r = r > 1.0f ? 1.0f : r < -1.0f ? -1.0f : r;
            lr[2u * (done + i)] = (int32_t)(l * gain_now);
            lr[2u * (done + i) + 1u] = (int32_t)(r * gain_now);
        }
        done += m;
    }
    shown_step = sk_step(&core);
    shown_g = core.g;
    shown_rel = (int32_t)(core.ib_last - core.g - core.off_int);
    shown_jb = core.ib_last;
    shown_len = core.len_b;
    shown_fa = (float)core.n * (1.0f / (float)IF_LEN16);
    shown_fb = core.offf * (1.0f / (float)IF_LEN16);
    shown_ahead = if_ahead(&core);
    shown_keyn = core.keyn;
    shown_meets = core.meets;
    if (core.g / 16u != bar_at) {
        shown_bar_meets = core.meets - meets_at;
        bar_at = core.g / 16u;
        meets_at = core.meets;
    }
}

void app_panic(void) { hush = 1; }

/* --------------------------------------------------------------------- UI --- */
static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;

static struct {
    int32_t step;
    uint32_t turned_at[4], keys;
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    int32_t dial;                        /* the dial's hand, in 64ths of a turn */
    uint8_t redraw, redraw_lanes;
} ui;

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void cat(char *d, const char *s)  /* no libc */
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

void app_say(const char *a, const char *b)   /* to a screen reader only: the screen has no banners */
{
    char t[48];
    uint32_t i = 0, j;
    if (!ann_on())
        return;
    for (j = 0; a && a[j] && i < 46u; j++)
        t[i++] = a[j];
    if (b && b[0] && i < 46u)
        t[i++] = ' ';
    for (j = 0; b && b[j] && i < 46u; j++)
        t[i++] = b[j];
    t[i] = 0;
    ann_say(t, 0, ANN_NOW);
}

/* a knob's value in plain words, by the core's own laws (core.h) */
static void knob_text(int k, int32_t v, char *t)
{
    char u[12];
    float f = (float)v * 0.01f;
    t[0] = 0;
    switch (k) {
    case 0:                              /* how much of the figure B plays before it starts again */
        int_text(if_cycle(f), u);
        cat(t, u);
        cat(t, " OF 16");
        break;
    case 1:                              /* bars from one relation to the next */
        if (v == 0) {
            cat(t, "HELD");
            break;
        }
        int_text((int32_t)(if_drift_bars(f) + 0.5f), u);
        cat(t, u);
        cat(t, " BARS");
        break;
    case 2:
        cat(t, v < 45 ? "APART " : v <= 55 ? "BOTH " : "MEET ");
        int_text(v, u);
        cat(t, u);
        break;
    default:                             /* cents */
        int_text((int32_t)(if_cents(f) + 0.5f), u);
        cat(t, u);
        cat(t, " CENTS");
        break;
    }
}

static void input(void)
{
    int k;
    int32_t e;
    uint32_t keys = plat_keys(), down = keys & ~ui.keys;
    (void)plat_enc(EN_SELECT);           /* the others are drained: they do nothing here */
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    for (k = 0; k < 4; k++) {
        if ((e = plat_enc(EN_K1 + k)) == 0 || k >= SK_NK)
            continue;
        {
            int32_t v = want[k] + e;     /* a detent a hundredth; a fast turn brings more detents a frame */
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (v != want[k]) {
                char t[16];
                want[k] = v;
                ui.turned_at[k] = plat_ms();
                ui.redraw = 1;
                knob_text(k, v, t);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    for (k = 0; k < 16; k++)             /* a white key: B that many sixteenths ahead, sent to the audio side */
        if (down >> WHITE[k] & 1u && key_w - key_r < 8u) {
            key_q[key_w & 7u] = (uint8_t)k;
            key_w++;
        }
    ui.keys = keys;
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, keys);   /* PLAY lights on the beat */
}

void app_input_only(void) { input(); }

/* the knobs, two by two: name, value in words, bar. K1 and K2 at y 44..70, K3 and K4 at y 78..104 */
static void draw_knobs(void)
{
    int k;
    cv_begin(240, 66, C_BLACK);
    for (k = 0; k < SK_NK; k++) {
        int32_t x = 10 + (k & 1) * 115, y = 2 + (k >> 1) * 34, v = want[k], w = 105 * v / 100;
        int lit = (int)(ui.lit >> k & 1u);
        char t[16];
        cv_text(x, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        knob_text(k, v, t);
        cv_text(x + 105 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(x, y + 16, 105, 7, C_LINE);
        if (w > 0)
            cv_rect(x, y + 16, w, 7, C_HI);
    }
    cv_blit(0, 42);
}

/* the dial: how far B is ahead of A, sixteen places round, the hand between two while B glides */
#define DIAL_X 214
#define DIAL_Y 20
#define DIAL_R 15
static void dial_xy(int32_t q64, float r, int32_t *x, int32_t *y)   /* q64: 64ths of a turn */
{
    uint32_t ph = (uint32_t)(q64 & 63) << 26;
    *x = DIAL_X + (int32_t)(r * p_sin(ph));
    *y = DIAL_Y - (int32_t)(r * p_sin(ph + 1073741824u));
}

static void draw_head(void)
{
    int i;
    int32_t x, y;
    cv_begin(240, 40, C_BLACK);
    cv_text(10, 8, &FONT_B, SK_TITLE, C_WHITE);
    for (i = 0; i < 16; i++) {
        dial_xy(4 * i, (float)DIAL_R, &x, &y);
        cv_rect(x - 1, y - 1, i == 0 ? 3 : 2, i == 0 ? 3 : 2, i == 0 ? C_GRAY : C_DIM);
    }
    dial_xy(ui.dial, (float)(DIAL_R - 4), &x, &y);
    cv_line(DIAL_X, DIAL_Y, x, y, C_HI);
    cv_rect(DIAL_X - 1, DIAL_Y - 1, 3, 3, C_HI);
    cv_blit(0, 0);
}

/* ---------------------------------------------------------------- the lanes ---
 * Now is x 38; a sixteenth is 14 px; A's lane y 18..30, B's 46..58 of the canvas, the beats between. Each strike is
 * drawn by what AGREE makes of it (the core's play()): bright, dim, or an outline where it is silenced */
#define LANE_Y 112
#define NOW_X 38
#define PX16 14
static void draw_hit(int32_t x, int32_t y, char ch, float g)
{
    int32_t h = ch == 'X' ? 12 : 9;
    uint16_t col = g > 0.75f ? (g > 1.1f ? C_WHITE : C_HI) : g > 0.35f ? C_AMB : C_DIM;
    if (x < 14 || x > 234)               /* clear of the lanes' letters */
        return;
    if (g < 0.02f) {                     /* silenced: its outline */
        cv_rect(x, y + 12 - h, 4, 1, C_DIM);
        cv_rect(x, y + 11, 4, 1, C_DIM);
        return;
    }
    cv_rect(x, y + 12 - h, 4, h, col);
}

static void draw_lanes(void)
{
    float ta[20], tb[20], fa = shown_fa, fb = shown_fb;
    char ca[20], cb[20];
    int mb[20];
    int na = 0, nb = 0, m, i, j, len = shown_len, rel = shown_rel;
    uint32_t g = shown_g, jb = shown_jb;
    int32_t agree = want[2];
    float af = (float)agree * 0.01f;
    cv_begin(240, 106, C_BLACK);
    cv_text(4, 18, &FONT_XS, "A", C_GRAY);
    cv_text(4, 46, &FONT_XS, "B", C_GRAY);
    for (m = -2; m <= 14; m++) {         /* the beats, and the sixteenths dimmer */
        int32_t x = NOW_X + (int32_t)(((float)m - fa) * (float)PX16);
        if (x < 14 || x > 238)
            continue;
        cv_rect(x, 37, 1, ((g + (uint32_t)m) & 3u) == 0 ? 6 : 2, ((g + (uint32_t)m) & 15u) == 0 ? C_GRAY : C_DIM);
    }
    for (m = -2; m <= 14 && na < 20; m++) {   /* A: on the grid */
        char ch = IF_FIG[(g + (uint32_t)m) & 15u];
        if (ch != '.') {
            ta[na] = (float)m - fa;
            ca[na++] = ch;
        }
    }
    for (m = -3; m <= 15 && nb < 20; m++) {   /* B: its sixteenths, where they fall against A's */
        char ch = if_bch(len, jb + (uint32_t)m);
        if (ch != '.') {
            tb[nb] = (float)(rel + m) - fb - fa;
            mb[nb] = m;
            cb[nb++] = ch;
        }
    }
    for (i = 0; i < na; i++) {
        float best = 1.0f, gain;
        for (j = 0; j < nb; j++) {
            float d = ta[i] - tb[j];
            d = d < 0.0f ? -d : d;
            if (d < best)
                best = d;
        }
        best = best < 0.4f ? 1.0f - best * (1.0f / 0.4f) : 0.0f;
        gain = if_gain(best, af, 0);
        draw_hit(NOW_X + (int32_t)(ta[i] * (float)PX16), 18, ca[i], gain);
    }
    for (j = 0; j < nb; j++) {
        float best = 1.0f, gain;
        int bi = -1;
        for (i = 0; i < na; i++) {
            float d = ta[i] - tb[j];
            d = d < 0.0f ? -d : d;
            if (d < best) {
                best = d;
                bi = i;
            }
        }
        best = best < 0.4f ? 1.0f - best * (1.0f / 0.4f) : 0.0f;
        gain = if_gain(best, af, 1);
        {
            int32_t x = NOW_X + (int32_t)(tb[j] * (float)PX16);
            draw_hit(x, 46, cb[j], gain);
            if (agree < 50 && best > 0.0f && bi >= 0 && IF_FIG[(g + (uint32_t)(int32_t)(ta[bi] + fa + 1.5f)) & 15u] == '.' &&
                if_bch(len, jb + (uint32_t)(mb[j] + 1)) == '.')
                draw_hit(x + PX16, 46, cb[j], 1.0f - gain);   /* the note that gave way, a sixteenth on */
            if (best > 0.0f && bi >= 0 && x > 14 && x < 234) {   /* a meeting: a line from B up to A */
                int32_t xa = NOW_X + (int32_t)(ta[bi] * (float)PX16);
                cv_line(xa + 2, 31, x + 2, 45, agree < 45 ? C_DIM : best > 0.7f ? C_WHITE : C_AMB);
            }
        }
    }
    cv_rect(NOW_X - 2, 14, 1, 48, C_GRAY);   /* now */
    cv_blit(0, LANE_Y);
}

static void draw_steps(void)
{
    int32_t i, s = ui.step, cw = 220 / SK_STEPS;
    cv_begin(240, 18, C_BLACK);
    for (i = 0; i < SK_STEPS; i++)
        cv_rect(10 + i * cw, 4, cw - 2, 10, i == s ? C_HI : i % 4 == 0 ? C_GRAY : C_LINE);
    cv_blit(0, 220);
}

static void draw(void)
{
    draw_head();
    draw_knobs();
    draw_lanes();
    draw_steps();
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.step = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), lit = 0;
    int32_t dial;
    int k;
    input();
    ann_tick(now);
    for (k = 0; k < SK_NK; k++)          /* a knob turned lights its label for a moment */
        if (ui.turned_at[k] && now - ui.turned_at[k] < 400u)
            lit |= 1u << k;
    if (lit != ui.lit) {
        ui.lit = lit;
        ui.redraw = 1;
    }
    dial = (int32_t)(shown_ahead * 4.0f + 0.5f) & 63;
    if (shown_step != ui.step) {         /* the lanes move a sixteenth at a time */
        ui.step = shown_step;
        ui.redraw_lanes = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_lanes = 0;
        ui.dial = dial;
        draw();
    } else {
        if (ui.redraw_lanes) {
            ui.redraw_lanes = 0;
            draw_lanes();
            draw_steps();
        }
        if (dial != ui.dial) {
            ui.dial = dial;
            draw_head();
        }
    }
}

#ifdef PLAT_HOST
/* the host's expect: k1..k4, step, sound, clips, bad (as every sketch), and ahead (B's lead in sixteenths, rounded down),
 * len (B's loop), keys (white keys taken), meets (meetings so far), barmeets (meetings in the last whole bar) */
int app_expect(const char *what, int *got)
{
    if (what[0] == 'k' && what[1] >= '1' && what[1] <= '4' && !what[2])
        *got = what[1] - '1' < SK_NK ? applied[what[1] - '1'] : -1;
    else if (!strcmp(what, "step"))
        *got = shown_step;
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "ahead"))
        *got = (int)shown_ahead;
    else if (!strcmp(what, "len"))
        *got = shown_len;
    else if (!strcmp(what, "keys"))
        *got = (int)shown_keyn;
    else if (!strcmp(what, "meets"))
        *got = (int)shown_meets;
    else if (!strcmp(what, "barmeets"))
        *got = (int)shown_bar_meets;
    else
        return 0;
    return 1;
}
#endif
