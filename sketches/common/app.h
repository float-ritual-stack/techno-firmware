/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). The same for every sketch: what differs (APP_SPLASH_RGB, APP_PALETTE,
 * APP_CANVAS_PX, APP_SETTINGS_AT) a sketch defines at the top of its core.h. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#ifndef APP_SPLASH_RGB
#define APP_SPLASH_RGB RGB(60, 180, 235)
#endif
#ifndef APP_PALETTE
#define APP_PALETTE 2
#endif
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: what a toy keeps, in two flash sectors of its own, so that one toy's first save never wipes another's (they all go on under the same
 * identity); the panel calibration is the platform's, and shared. Taken: 
 * 0xBE000 ROSIN, 0xC0000 TENEMENT, 0xC2000 QUARTERS, 0xC4000 SCAB, 0xC6000 SMEAR, 0xCE000 OFFCUTS, 0xD0000 WOE, 0xD2000
 * NOCTURNAL, 0xD4000 THUMP, 0xD6000 SWEATBOX, 0xD8000 GNOMON, 0xDA000 SINE WALL */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#ifndef APP_SETTINGS_AT
#define APP_SETTINGS_AT 0xFC000u         /* nothing is saved */
#endif
#define APP_STORE_MAP {APP_SETTINGS_AT, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (tests/basic.txt "expect"): k1..k4 (hundredths, as the audio side last applied them),
 * step, sound (1 once a sample over -60 dBFS went out), clips (samples held at full scale), bad (NaN or infinity
 * samples the core gave, sent out as silence) */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
