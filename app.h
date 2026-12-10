/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1: a generative hypnotic-techno firmware for the M-VAVE FM-1, on fm1-base.
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "TIME MACHINE"
#define APP_SPLASH_RGB RGB(60, 180, 235)
#define APP_PALETTE 2                    /* cyan: underwater */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: the app's settings and the panel calibration (the platform's), and their flash offsets */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the saved settings (or defaults), then the engine */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the host simulator's checks (tests/basic.txt "expect"): seed, depth, heat, spin, dirty, kicks, bar, alive */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
