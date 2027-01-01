/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/sk_app.c - the app every sketch starts with: K1..K4 (as many as the core has) are its knobs, a detent
 * a hundredth, a fast turn more (the detents that came in one frame); the screen is the knobs and the groove's step,
 * nothing else: no banners, no shake, no pages. Nothing is saved. A sketch's app.c includes this, or is its own.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 *
 * Two contexts: app_frame (the main loop) writes the knobs as volatile wants; app_render (the audio interrupt) owns the
 * core and applies them at the start of its block. Never call sk_* from the UI. */
#include "ui_knobs.h"

void app_init(void)
{
    knobs_start();
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    knobs_in();
    sound_out(lr, n, master_q12);
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    int32_t step;                        /* the step drawn */
    uint32_t turned_at[4];
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    uint8_t redraw, redraw_steps;
} ui;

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
                put_n(t, v, 0);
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
        put_n(t, v, 0);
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
    return expect_knob(what, got) || expect_fact(what, got, 0, 0);
}
#endif
