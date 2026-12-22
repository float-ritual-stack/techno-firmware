/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/sk_app.c - the app every sketch starts with: K1..K4 (as many as the core has) are its knobs, a detent
 * a hundredth, a fast turn more (the detents that came in one frame); the screen is the knobs and the groove's step,
 * nothing else: no banners, no shake, no pages. Nothing is saved. A sketch's app.c includes this, or is its own.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 *
 * Two contexts: app_frame (the main loop) writes the knobs as volatile wants; app_render (the audio interrupt) owns the
 * core and applies them at the start of its block. Never call sk_* from the UI. */
#ifndef SK_STEPS
#define SK_STEPS 16
#endif

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS > 0 ? SK_MEM_FLOATS : 1] PLAT_POOL;   /* big memory: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];     /* one block, stereo: static, not on the interrupt's stack */

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* what the audio side last sent the core (the host's expect kN) */
static volatile int32_t shown_step = -1; /* the groove's step, for the screen */
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;           /* app_panic: silence */
static float gain_now;

void app_init(void)
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, SK_MEM_FLOATS > 0 ? sk_mem : 0);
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
}

void app_panic(void) { hush = 1; }

/* --------------------------------------------------------------------- UI --- */
static struct {
    int32_t step;                        /* the step drawn */
    uint32_t turned_at[4];
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    uint8_t redraw, redraw_steps;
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

static void input(void)
{
    int k;
    int32_t e;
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
                char t[12];
                want[k] = v;
                ui.turned_at[k] = plat_ms();
                ui.redraw = 1;
                int_text(v, t);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, 0);   /* PLAY lights on the beat */
}

void app_input_only(void) { input(); }

static void draw_knobs(void)
{
    int k;
    cv_begin(240, 144, C_BLACK);
    for (k = 0; k < SK_NK; k++) {
        int32_t y = 4 + k * 35, v = want[k], w = 220 * v / 100;
        int lit = (int)(ui.lit >> k & 1u);
        char t[12];
        cv_text(10, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        int_text(v, t);
        cv_text(230 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(10, y + 16, 220, 8, C_LINE);
        if (w > 0)
            cv_rect(10, y + 16, w, 8, C_HI);
    }
    cv_blit(0, 44);
}

static void draw_steps(void)
{
    int32_t i, s = ui.step, cw = 220 / SK_STEPS;
    cv_begin(240, 20, C_BLACK);
    for (i = 0; i < SK_STEPS; i++)
        cv_rect(10 + i * cw, 4, cw - 2, 12, i == s ? C_HI : i % 4 == 0 ? C_GRAY : C_LINE);
    cv_blit(0, 206);
}

static void draw(void)
{
    cv_begin(240, 36, C_BLACK);
    cv_text(10, 8, &FONT_B, SK_TITLE, C_WHITE);
    cv_blit(0, 0);
    draw_knobs();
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
    if (shown_step != ui.step) {
        ui.step = shown_step;
        ui.redraw_steps = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_steps = 0;
        draw();
    } else if (ui.redraw_steps) {
        ui.redraw_steps = 0;
        draw_steps();
    }
}

#ifdef PLAT_HOST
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
    else
        return 0;
    return 1;
}
#endif
