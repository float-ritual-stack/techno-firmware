/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). sketches/common/app.h, but WOE keeps what you drew and turned. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(170, 85, 0)   /* the PC's brown */
#define APP_PALETTE 2
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: what you drew and turned, in two sectors of its own, not TIME MACHINE's (0xFC000) and not GNOMON's (0xD8000), so that
 * neither's first save wipes the other's. The panel's calibration is where all the sketches have it: done in one, done in all */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xD0000u, 0xDC000u}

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
