/* SPDX-License-Identifier: MPL-2.0 */
/* A TIME MACHINE sketch on fm1-base: the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). The same for every sketch; a sketch may bring its own (make sketch copies the sketch's files over
 * sketches/common's). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "core.h"

#define APP_NAME SK_TITLE
#define APP_SPLASH_RGB RGB(60, 180, 235)
#define APP_PALETTE 2
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: nothing of the sketch's is saved (no settings, no migrations); the panel calibration is the platform's */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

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
