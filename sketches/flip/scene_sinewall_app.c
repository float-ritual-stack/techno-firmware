/* SPDX-License-Identifier: MPL-2.0 */
/* SINE WALL as a scene: sketches/sinewall/app.c as it is, and what FLIP asks of it (scene.h) */
#define SCENE sinewall
#define SCENE_OBJ 0
#include "names.h"
#include "sinewall/app.h"
#include "shim.h"
#include "sinewall/app.c"

static void enter(uint32_t buttons, uint32_t keys)
{
    ui.btn = buttons;
    ui.keys = keys;
    ui.bare = 1;                         /* the picture, as when it starts */
    ui.redraw = 1;
}

static void leave(void)
{
    if (ui.temp_on)
        let_go();
    ui.turned = -1;
    ui.note[0] = 0;
}

static void rec(int on) { (void)on; }
static void where(char *b) { put_s(b, ui.bare ? VOICE[ui.voice] : ""); }   /* (bare, the picture says nothing) */

static uint32_t to_line(int beats)
{
    uint32_t left = 0u - core.ph, last = beats == 4 ? 15u : 3u;
    if ((core.s & last) != last || !left)
        return SCENE_FAR;
    return (left - 1u) / core.inc;
}

static void from_bar(void)
{
    int v;
    core.s = 15u;
    core.ph = 0u - core.inc;
    for (v = 0; v < SW_VOICES; v++)      /* what was still to come in the bar it was left in */
        core.due[v].wait = 0;
}

static int tempo(void) { return want[SW_TEMPO]; }
static void set_tempo(int v) { want[SW_TEMPO] = (int16_t)hold_in(SW_TEMPO, v); }
static int key(void) { return ((9 + want[H_TUNE]) % 12 + 12) % 12; }   /* it hums in A */
static void set_key(int k)
{
    int v = want[H_TUNE] + fl_way(key(), k);
    want[H_TUNE] = (int16_t)(v > 12 ? v - 12 : v < -12 ? v + 12 : v);
}

#define LEVEL 0.7f                    /* 3.1 dB down: -13.6 LUFS over two minutes of its tides */
static const uint8_t DROP[] = { 0, 1, 15, 33, 178, 180, 192, 194, 219, 221, 223, 236 };
#ifndef PLAT_HOST
#undef app_expect
#define app_expect 0
#endif
const scene SCENE_SINEWALL = { "SINE WALL", { 255, 40, 60 }, 4, LEVEL, 1, DROP, app_init, app_ui_init, app_frame, app_input_only, enter, leave, rec, where,
                               app_expect, app_panic, app_render, to_line, from_bar, tempo, set_tempo, key, set_key };
