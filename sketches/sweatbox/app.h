/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). sketches/common/app.h, but SWEATBOX keeps sounds and draws the whole screen at once. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(255, 74, 40)
#define APP_PALETTE 4
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 240u)      /* the room is as tall as the screen */

/* the store: the sounds saved on the black keys, in two sectors of their own: between NOCTURNAL's (0xD2000) and GNOMON's (0xD8000) */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xD6000u, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (tests/basic.txt "expect"): see app_expect in app.c */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
