/* SPDX-License-Identifier: MPL-2.0 */
/* ZERO: the smallest sketch, proving the path (host, emulator, firmware, renderer, check). A kick on every beat at 122,
 * LOW BLOW's kick from parts/, and one knob: LENGTH, from a click to a long boom. */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "p_kick.h"

#define SK_TITLE "ZERO"
#define SK_ABOUT "The smallest sketch: LOW BLOW's kick on every beat at 122, and LENGTH, from a click to a long boom."
#define SK_NK 1
#define SK_MEM_FLOATS 0

struct sk_core {
    p_kick kick;
    uint32_t n, len16;                   /* samples into the 16th; a 16th's length */
    int step;                            /* 0..15 */
    float len_s;                         /* the kick's body, to 1/e */
};

#endif
