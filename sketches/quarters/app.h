/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS on fm1-base: the app's half of the contract with the platform (device/unity.c, host/plat_host.c).
 * sketches/common/app.h, but it keeps panes and draws taller. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(255, 176, 84)
#define APP_PALETTE 4
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 210u)      /* THE KEYS fills all under the head */

/* the store: the panes, their takes and the dials, in two sectors of their own, under SCAB's (0xC4000) */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xC2000u, 0xDC000u}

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
