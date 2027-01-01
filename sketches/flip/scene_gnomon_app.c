/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON as a scene: sketches/gnomon/app.c as it is, and what FLIP asks of it (scene.h) */
#define SCENE gnomon
#define SCENE_OBJ 2
#include "names.h"
#include "gnomon/app.h"
#include "shim.h"
#include "gnomon/app.c"

static int16_t rec_was[NP];
static uint8_t rec_on, rec_edited;

static void rec(int on)                  /* GNOMON has nothing on REC: here, as in the others, what is turned meanwhile springs back */
{
    int p;
    if (on == rec_on)
        return;
    rec_on = (uint8_t)on;
    for (p = 0; p < NP; p++)
        if (on)
            rec_was[p] = want[p];
        else
            want[p] = rec_was[p];
    if (on)
        rec_edited = ui.edited;
    else
        ui.edited = rec_edited;
    note(on ? "LET GO: IT SPRINGS BACK" : "BACK", "");
}

static void enter(uint32_t buttons, uint32_t keys)
{
    ui.btn = buttons;
    ui.keys = keys;
    ui.redraw = 1;
}

static void leave(void)
{
    rec(0);
    ui.turned = -1;
    ui.note[0] = 0;
}

static void where(char *b) { *b = 0; }   /* (its first line says it) */

static uint32_t to_line(int beats)       /* the sample that finds the blade at or past the line is the line's first */
{
    uint32_t turn = 0x20000000u * (uint32_t)beats, at = core.blade & (turn - 1u), left = turn - at;
    if (at < core.inc)
        return 0;
    return left > 0x08000000u ? SCENE_FAR : (left + core.inc - 1u) / core.inc;
}

static void from_bar(void)               /* two bars are a turn */
{
    if (core.blade & 0x7FFFFFFFu) {
        core.turns += core.blade >= 0x80000000u;
        core.blade = (core.blade & 0x80000000u) ^ 0x80000000u;
    }
}

static int tempo(void) { return want[GN_TEMPO]; }
static void set_tempo(int v) { want[GN_TEMPO] = (int16_t)hold_in(GN_TEMPO, v); }
static int key(void) { return ((5 + want[M_TUNE]) % 12 + 12) % 12; }   /* the murk's F */
static void set_key(int k)
{
    int v = want[M_TUNE] + fl_way(key(), k);
    want[M_TUNE] = (int16_t)(v > 12 ? v - 12 : v < -12 ? v + 12 : v);
}

#define LEVEL 0.525f                    /* 5.6 dB down: at its sounds' usual -11 LUFS it is that much over WOE's -16.7 */
static const uint8_t DROP[] = { 0, 1, 2, 18, 20, 22, 135, 152, 179, 181, 219, 221 };   /* empty on all its pages (so far) */
#ifndef PLAT_HOST
#undef app_expect
#define app_expect 0
#endif
const scene SCENE_GNOMON = { "GNOMON", { 60, 180, 235 }, 2, LEVEL, 0, DROP, app_init, app_ui_init, app_frame, app_input_only, enter, leave, rec, where,
                             app_expect, app_panic, app_render, to_line, from_bar, tempo, set_tempo, key, set_key };
