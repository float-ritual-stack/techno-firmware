/* SPDX-License-Identifier: MPL-2.0 */
/* KINDLING: the smallest toy that is made of the kit, to copy when starting one. Nothing in it but a list of what plays and
 * what four knobs do to it: the sounds, the patterns, the clock, the echo and the room are parts/k_play.h. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "k_play.h"

#define SK_TITLE "KINDLING"
#define SK_ABOUT "Six sounds from the kit and four knobs: how much burns, how it flickers, the room, the tempo. The one to copy."
#define SK_NK 4
#define SK_MEM_FLOATS K_BAND_FLOATS

struct sk_core { k_band b; };

#endif
