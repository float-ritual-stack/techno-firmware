/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform. sketches/common/app.h, but FLIP keeps
 * three sketches' sounds, and one of them draws the whole screen at once. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(236, 236, 240)
#define APP_PALETTE 4
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 240u)

/* the store: what each scene keeps, in the order of SCENE_OBJ (scene_NAME_app.c). Nowhere that a sketch by itself keeps its own:
 * WOE 0xD0000, NOCTURNAL 0xD2000, GNOMON 0xD8000, SINE WALL 0xDA000, TIME MACHINE 0xFC000. SWEATBOX 0xD6000. The panel's calibration is one for all of them */
enum { OBJ_SINEWALL, OBJ_WOE, OBJ_GNOMON, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xC8000u, 0xCA000u, 0xCC000u, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
