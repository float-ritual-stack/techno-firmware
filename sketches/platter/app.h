/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). sketches/common/app.h, but PLATTER draws its picture in two halves, since the record itself takes the memory. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(255, 40, 60)
#define APP_PALETTE 4
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 120u)      /* half the screen: eight bars of sound are in the pool beside it */

/* the store: nothing of PLATTER is saved; the panel calibration is the platform's */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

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
