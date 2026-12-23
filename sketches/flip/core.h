/* SPDX-License-Identifier: MPL-2.0 */
/* FLIP's own sound: only the joins. Two scenes come in as they are; what goes out is one sinking into the room while the other creeps
 * out of it, over one kick at a time. With one scene there, at rest, and the room rung out, it changes nothing (fl_idle).
 * Plain C, no libm, no malloc, state in one struct, as every sketch's core. */
#ifndef CORE_H
#define CORE_H
#include <stdint.h>

#define SK_TITLE "FLIP"
#define SK_ABOUT "SINE WALL, WOE and GNOMON in one firmware, each left as it is. OCT flips between them: the kick stays while one sinks into a dark echo and the next creeps out of it."

#define FL_SCENES 3
#define FL_CHUNK 64u                     /* samples the joins are worked out in */
#define FL_ECHO 6144u                    /* the room: 11 kHz, 0.56 s; as much as fits beside the three scenes */
#define FL_AP1 211u
#define FL_AP2 331u

typedef struct {
    float a[2], b[2], d1[2], d2[2];      /* the split under 180 Hz; the dark */
    float low, low_to, low_by;           /* its low end, 0..1; on its way there, a sample's step */
    float g, c, s;                       /* gain, dark, send of all that is over the split, as the last chunk left them */
    float floor;                         /* how loud its low end is by itself, let through or not: a peak that falls 20 dB in a second */
} fl_strip;

typedef struct {
    fl_strip st[FL_SCENES];
    int16_t *echo;
    int16_t ap1[FL_AP1], ap2[FL_AP2];
    uint32_t w, i1, i2, sub;
    float sum, delay, delay_to, lp, hp, lp2, out[2], was[2], amount;
    float pk, loud;                      /* the ceiling's; how loud the room is */
} fl_core;

void fl_init(fl_core *c, int16_t *echo);
void fl_tempo(fl_core *c, float bpm);    /* the echo is three 16ths; under 84 BPM, two */
void fl_low(fl_core *c, int i, float to, uint32_t n);   /* scene i's low end to 0..1, there in n samples */
int fl_idle(const fl_core *c, int i);    /* scene i alone, whole, and the room silent: its samples can go straight out */
/* m (up to FL_CHUNK) stereo frames: scene i (or -1) at u of being there, 0..1, and more of it to the room by `more` */
typedef struct { int i; float u, more; const float *x; } fl_in;
void fl_mix(fl_core *c, const fl_in in[2], float *lr, uint32_t m);
#endif
