/* SPDX-License-Identifier: MPL-2.0 */
/* WOE as a scene: sketches/woe/app.c as it is, and what FLIP asks of it (scene.h) */
#define SCENE woe
#define SCENE_OBJ 1
#include "names.h"
#include "woe/app.h"
#include "shim.h"
/* what it says of OCT, which is FLIP's here: the pieces and the SCRAP are on GLO's fourth knob */
static int32_t woe_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    static const char *const SAY[][2] = {
        { "THE PIECE. LAST: YOUR SCRAP", "THE SCENE BEFORE, AFTER" }, { "SELECT: PAGES. OCT: THE PIECE", "SELECT: PAGES. GLO: THE PIECE" },
        { "ALGO: TAKE LINES. OCT: SCRAP", "ALGO: TAKE LINES FOR SCRAP" }, { "ALGO: CARRY IT. OCT: BACK", "ALGO: CARRY THIS LINE" },
    };
    uint32_t k, i;
    for (k = 0; k < sizeof SAY / sizeof SAY[0]; k++) {
        for (i = 0; SAY[k][0][i] && s[i] == SAY[k][0][i]; i++)
            ;
        if (SAY[k][0][i] == s[i])
            return fs_text(x, y, f, SAY[k][1], c);
    }
    return fs_text(x, y, f, s, c);
}
#undef cv_text
#define cv_text woe_text
#include "woe/app.c"

static void enter(uint32_t buttons, uint32_t keys)
{
    ui.btn = buttons;
    ui.keys = keys;
    want_stop = 0;                       /* (a scene that was stopped comes in playing) */
    ui.map = 0;
    ui.told_at = plat_ms() | 1u;         /* which page is open, as when it starts */
    ui.redraw = 1;
}

static void leave(void)
{
    int k;
    if (ui.temp) {                       /* REC still down: what was turned springs back, as when it is let go */
        for (k = 0; k < NP; k++)
            if (k != A_PIECE && k != A_TEMPO && k != A_KEY)
                want[k] = ui.was[k];
        ui.temp = 0;
    }
    ui.sel_at = 0;                       /* SEL still down: what it was taking stays where it was */
    ui.sel_n = 0;
    ui.turned = -1;
    ui.note[0] = 0;
}

static void rec(int on) { (void)on; }    /* (its own app has it) */
static void where(char *b) { *b = 0; }

static uint32_t to_line(int beats)       /* the clock turns over on the line's first sample */
{
    uint32_t left = 0u - core.clock, last = beats == 4 ? 15u : 3u;
    if (core.stopped)
        return 0;
    if ((core.step & last) != last || !left)
        return SCENE_FAR;
    return (left - 1u) / core.inc;
}

static void from_bar(void)
{
    core.step = 15u;
    core.clock = 0u - core.inc;
    core.due = 0;
}

static int tempo(void) { return want[A_TEMPO]; }
static void set_tempo(int v)
{
    want[A_TEMPO] = (int16_t)hold_in(A_TEMPO, v);
    if (core.val[A_TEMPO] != (float)want[A_TEMPO])   /* (NEXT brings a piece's tempo inside the core; two at once share one) */
        sk_deep(&core, A_TEMPO, want[A_TEMPO]);
}
static int key(void) { return want[A_KEY]; }
static void set_key(int k)
{
    want[A_KEY] = (int16_t)k;
    if (core.val[A_KEY] != (float)k)
        sk_deep(&core, A_KEY, k);
}

#define LEVEL 1.0f                    /* the quietest of them: the others come down to it, since it has no room to go up */
static const uint8_t DROP[] = { 0, 1, 15, 16, 155, 156, 182, 183, 219, 221, 223, 238 };
#ifndef PLAT_HOST
#undef app_expect
#define app_expect 0
#endif
const scene SCENE_WOE = { "WOE", { 255, 170, 60 }, 2, LEVEL, 0, DROP, app_init, app_ui_init, app_frame, app_input_only, enter, leave, rec, where,
                          app_expect, app_panic, app_render, to_line, from_bar, tempo, set_tempo, key, set_key };
