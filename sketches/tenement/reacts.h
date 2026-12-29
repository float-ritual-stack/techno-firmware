/* SPDX-License-Identifier: MPL-2.0 */
/* REACT, the dial of how much the sounds of a scene mind each other. At nothing they don't: every take is as it was made. A sound that is not
 * heard has no say. What each way does is in core.c: building(), about_hit(), and `minds` in hear(). */
#ifndef TN_REACTS_H
#define TN_REACTS_H
#include "core.h"
#define TN_PIPES 0.25f                   /* how loud the building is with the dial all the way up */
#define TN_ROAR 0.5f                     /* and as loud as it rings before it is held (both sides together) */
#define GAPS_ RE_GAPS, "ROOM TO RING", "A HIT RINGS AS LONG AS IT IS LEFT ALONE.  LEFT: OFF"
const tn_react TN_REACT[TN_SCENES] = {
    { GAPS_ }, { GAPS_ },
    { RE_SHAKES, "THE SHAKES", "THE KICK SETS THE PIPES GOING.  MUTE IT: THEY SETTLE" },
    { GAPS_ }, { GAPS_ }, { GAPS_ },
    { RE_YIELDS, "MANNERS", "THE INSECTS HOLD BACK WHILE THE VOICE TALKS" },
    { RE_WAITS, "PATIENCE", "THE LONGER A DRIP WAITS, THE BIGGER IT FALLS" },
    { GAPS_ },
};
#endif
