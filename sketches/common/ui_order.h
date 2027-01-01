/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/ui_order.h - what a hand asks of the core, from the main loop to the audio interrupt: one writer, one reader, no lock.
 * The core names its kinds (an enum, sk_cmd) and does one with SK_DO(core, kind, a, b), in a switch with a case for each. */
#pragma once
#include "ui.h"

#ifndef ORDERS
#define ORDERS 64u
#endif

static volatile struct { uint8_t what; int16_t a, b; } order[ORDERS];
static volatile uint32_t order_in, order_out;
static uint32_t asked_at;                /* when the last was asked (a toy may put it back to 0) */

static void ask(sk_cmd what, int a, int b)   /* from the main loop. Full: what does not fit is not asked */
{
    uint32_t i = order_in;
    if (i - order_out >= ORDERS)
        return;
    order[i % ORDERS].what = (uint8_t)what;
    order[i % ORDERS].a = (int16_t)a;
    order[i % ORDERS].b = (int16_t)b;
    order_in = i + 1u;
    asked_at = plat_ms();
}

static void orders_done(void)            /* in the audio interrupt, at a block's start */
{
    while (order_out != order_in) {
        uint32_t i = order_out % ORDERS;
        SK_DO(&core, (sk_cmd)order[i].what, order[i].a, order[i].b);
        order_out++;
    }
}
