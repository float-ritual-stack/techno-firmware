/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/sk.h - what every sketch's sound core is, to the app (sk_app.c), the renderer and the check
 * (tools/sketch_render.c). A core is plain C: no libm, no libc, no malloc, no double, no I/O, its state in one struct.
 *
 * A sketch's core.h includes this first, then defines:
 *   SK_TITLE        "ZERO": the name on the screen and on the index (capitals)
 *   SK_ABOUT        one sentence: what it is, for the index
 *   SK_NK           how many knobs it has, 1..4 (K1..K4; the screen shows these only)
 *   SK_MEM_FLOATS   floats of big memory it wants (delay lines): the app puts them in the pool. 0: none
 *   struct sk_core  its whole state
 * and core.c defines the five functions and the two tables below. */
#ifndef SK_H
#define SK_H
#include <stdint.h>

#define SK_SR 44100                      /* the sample rate, fixed */

typedef struct sk_core sk_core;

/* the start, from the seed: the knobs at SK_DEF. mem: SK_MEM_FLOATS floats, zeroed (or NULL when there are none) */
void sk_init(sk_core *c, uint32_t seed, float *mem);
/* knob k (0 .. SK_NK-1) to v (0..1), between two renders. The device sends it in steps of 0.01, at the start of a block
 * of 256 frames: smooth what would click. Same value twice: nothing happens */
void sk_set(sk_core *c, int k, float v);
/* n stereo frames, interleaved, full scale +-1. Anything slow is counted in samples, never in calls: the same seed and
 * knobs give the same audio in any block size (sketch-check renders at 1, 64, 256 and random) */
void sk_render(sk_core *c, float *lr, uint32_t n);
/* where the groove is, for the screen: 0 .. SK_STEPS-1, or -1 */
int sk_step(const sk_core *c);

/* zero a struct or a buffer: a volatile store, since a plain loop becomes memset and the FM-1 has no libc */
static inline void sk_zero(void *p, uint32_t bytes)
{
    uint8_t *b = (uint8_t *)p;
    uint32_t i;
    for (i = 0; i < bytes; i++)
        *(volatile uint8_t *)&b[i] = 0;
}

extern const char *const SK_KNOB[];      /* the knobs' names: plain words, capitals, 8 letters at most */
extern const float SK_DEF[];             /* where each starts, 0..1 */

#endif
