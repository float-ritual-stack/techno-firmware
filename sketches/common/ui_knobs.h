/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/ui_knobs.h - ui.h for a toy whose four knobs are all it has (sk_app.c, and the apps made from it): the knobs in
 * hundredths, from the main loop's hand to the core. */
#pragma once
#include "ui.h"

#ifndef SK_STEPS
#define SK_STEPS 16
#endif

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* what the audio side last sent the core (the host's expect kN) */

static void knobs_start(void)            /* the core, with every knob where SK_DEF has it */
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, SK_MEM_FLOATS > 0 ? sk_mem : 0);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, (float)applied[k] * 0.01f);
}

/* the hand's wants, at a block's start. Only one that changed is sent: a knob the core has moved by itself (RECALL) stays moved */
static void knobs_in(void)
{
    int k;
    for (k = 0; k < SK_NK; k++) {
        int32_t w = want[k];
        if (w == applied[k])
            continue;
        applied[k] = w;
        sk_set(&core, k, (float)w * 0.01f);
    }
}

static inline void cat(char *d, const char *s)   /* s after what d has */
{
    while (*d)
        d++;
    put_s(d, s);
}

/* a bar of the steps, h high from y down, and the one the groove is on */
static inline void draw_steps(int32_t s, int32_t y, int32_t h)
{
    int32_t i, cw = 220 / SK_STEPS;
    cv_begin(240, h, C_BLACK);
    for (i = 0; i < SK_STEPS; i++)
        cv_rect(10 + i * cw, 4, cw - 2, h - 8, i == s ? C_HI : i % 4 == 0 ? C_GRAY : C_LINE);
    cv_blit(0, y);
}

#ifdef PLAT_HOST
#define EXPECT_KNOBS(what, got, facts) (expect_knob(what, got) || EXPECT(what, got, facts))
static int expect_knob(const char *what, int *got)   /* k1..k4; -1: it has no such knob */
{
    int k = what[0] == 'k' && what[1] >= '1' && what[1] <= '4' && !what[2] ? what[1] - '1' : -1;
    if (k >= 0)
        *got = k < SK_NK ? applied[k] : -1;
    return k >= 0;
}

#endif
