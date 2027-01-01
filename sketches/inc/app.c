/* SPDX-License-Identifier: MPL-2.0 */
/* INC's app: sketches/common/sk_app.c with a heading. K1..K4 are HEADING, SPREAD, TONE and SPACE, a detent a hundredth.
 * The screen: the four knobs (HEADING as its cell, 1..16), then the ring as sixteen cells, a row for each player (the
 * hats, tone 1, tone 2) lit on the cell it plays, and the HEADING row: the cell the hand set. ON THE WAY while a player
 * is still travelling. A white key plays a note on the tone voice (E minor without F from E4, climbing).
 * No banners, no shake; PLAY lights on the beat. Nothing is saved.
 * Two contexts: app_frame (the main loop) writes volatile wants; app_render (the audio interrupt) owns the core. */
#include "ui_knobs.h"

static volatile int32_t shown_cell[3], shown_lead, shown_way;
static volatile uint32_t shown_keyn;
static volatile uint8_t key_q[8];        /* white keys pressed, for the audio side */
static volatile uint32_t key_w, key_r;

void app_init(void)
{
    knobs_start();
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    int k;
    knobs_in();
    while (key_r != key_w) {             /* the keys pressed since the last block */
        inc_key(&core, key_q[key_r & 7u]);
        key_r++;
    }
    sound_out(lr, n, master_q12);
    for (k = 0; k < 3; k++)
        shown_cell[k] = inc_cell(&core, k);
    shown_lead = core.head;
    shown_way = inc_travelling(&core);
    shown_keyn = core.keyn;
}

/* --------------------------------------------------------------------- UI --- */
static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;

static struct {
    int32_t step, cell[3], lead, way;
    uint32_t turned_at[4], keys;
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    uint8_t redraw, redraw_steps, redraw_map;
} ui;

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
                char t[12];
                want[k] = v;
                ui.turned_at[k] = plat_ms();
                ui.redraw = 1;
                put_n(t, v, 0);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    for (k = 0; k < 16; k++)             /* a white key pressed: a note, sent to the audio side */
        if (down >> WHITE[k] & 1u && key_w - key_r < 8u) {
            key_q[key_w & 7u] = (uint8_t)k;
            key_w++;
        }
    ui.keys = keys;
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, keys);   /* PLAY lights on the beat */
}

void app_input_only(void) { input(); }

/* the knobs, two by two: name, value, bar. K1 and K2 at y 44..70, K3 and K4 at y 78..104 */
static void draw_knobs(void)
{
    int k;
    cv_begin(240, 66, C_BLACK);
    for (k = 0; k < SK_NK; k++) {
        int32_t x = 10 + (k & 1) * 115, y = 2 + (k >> 1) * 34, v = want[k], w = 105 * v / 100;
        int lit = (int)(ui.lit >> k & 1u);
        char t[16];
        cv_text(x, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        put_n(t, k == 0 ? (v * 15 + 50) / 100 + 1 : v, 0);   /* HEADING as its cell, as the core rounds it */
        cv_text(x + 105 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(x, y + 16, 105, 7, C_LINE);
        if (w > 0)
            cv_rect(x, y + 16, w, 7, C_HI);
    }
    cv_blit(0, 42);
}

/* the ring: sixteen cells, a row a player, lit where it plays; HEADING is the hand's. Behind cell 1 is cell 16 */
#define MAP_Y 110
#define CX 62
#define CW 11
static void draw_map(void)
{
    static const char *const ROW[4] = { "HATS", "TONE 1", "TONE 2", "HEADING" };
    int r, i;
    char t[24];
    cv_begin(240, 106, C_BLACK);
    cv_text(CX, 0, &FONT_XS, "1", C_DIM);
    cv_text(CX + 16 * CW - text_w(&FONT_XS, "16") - 2, 0, &FONT_XS, "16", C_DIM);
    for (r = 0; r < 4; r++) {
        int32_t y = 16 + r * 18, on = r < 3 ? ui.cell[r] : ui.lead;
        cv_text(4, y, &FONT_XS, ROW[r], r < 3 ? C_GRAY : C_AMB);
        for (i = 0; i < INC_NC; i++) {
            uint16_t col = i == on ? (r < 3 ? C_HI : C_AMB) : (i % 4 == 0 ? C_DIM : C_LINE);
            if (r < 3)
                cv_rect(CX + i * CW, y + 1, CW - 2, 11, col);
            else
                cv_rect(CX + i * CW, y + 5, CW - 2, i == on ? 7 : 3, col);
        }
    }
    t[0] = 0;                            /* one line, only while a player is on its way */
    if (ui.way)
        cat(t, "ON THE WAY");
    cv_text(CX, 90, &FONT_XS, t, C_DIM);
    cv_blit(0, MAP_Y);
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
    cv_begin(240, 40, C_BLACK);
    cv_text(10, 8, &FONT_B, SK_TITLE, C_WHITE);
    cv_text(70, 14, &FONT_XS, "CELLS OVER A FLOOR", C_DIM);
    cv_blit(0, 0);
    draw_knobs();
    draw_map();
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
    for (k = 0; k < 3; k++)
        if (shown_cell[k] != ui.cell[k]) {
            ui.cell[k] = shown_cell[k];
            ui.redraw_map = 1;
        }
    if (shown_lead != ui.lead || shown_way != ui.way) {
        ui.lead = shown_lead;
        ui.way = shown_way;
        ui.redraw_map = 1;
    }
    if (shown_step != ui.step) {
        ui.step = shown_step;
        ui.redraw_steps = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_steps = ui.redraw_map = 0;
        draw();
    } else {
        if (ui.redraw_map) {
            ui.redraw_map = 0;
            draw_map();
        }
        if (ui.redraw_steps) {
            ui.redraw_steps = 0;
            draw_steps();
        }
    }
}

#ifdef PLAT_HOST
/* the host's expect: k1..k4, step, sound, clips, bad (as every sketch), and cell1..cell3 (the hats', tone 1's, tone 2's
 * cell, 1..16), heading (the hand's cell), way (1 while a player travels), keys (notes the keys played) */
int app_expect(const char *what, int *got)
{
    const sk_fact facts[] = {
        { "heading", shown_lead + 1 },
        { "way", shown_way },
        { "keys", (int)shown_keyn },
    };
    if (!strncmp(what, "cell", 4) && what[4] >= '1' && what[4] <= '3' && !what[5]) {
        *got = shown_cell[what[4] - '1'] + 1;
        return 1;
    }
    return EXPECT_KNOBS(what, got, facts);
}
#endif
