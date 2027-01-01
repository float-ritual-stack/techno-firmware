/* SPDX-License-Identifier: MPL-2.0 */
/* THUMP: one kick, to play and to bend by itself. The sound is parts/k_kick.h, the room under it the kit's (k_room.h, RUMBLE).
 *
 * Two ways to hold it, over the same values. The four FAT dials (KNOCK, BODY, DIRT, TAIL) each push several values along their own
 * dials; at 0 they push nothing. A value's own dial always shows what is heard, push and all: turn it, and that is what it becomes.
 * So nothing is ever hidden under a macro, and a fat dial back at 0 gives back what was there (th_set, th_value, th_turn). */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 31                       /* (before sk.h: T_ALL, below) */
#include "sk.h"
#include "k_kick.h"
#include "k_cuts.h"
#include "k_room.h"

#define SK_TITLE "THUMP"
#define SK_ABOUT "One kick, to shape: its tune always on one dial, four fat ones (KNOCK, BODY, DIRT, TAIL), every fine one a press behind, and its real shape drawn while it bends."
#define APP_SPLASH_RGB RGB(255, 178, 72)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* THE KEYS fills all under the head */
#define APP_SETTINGS_AT 0xD4000u
#define SK_NK 4
#define SK_MEM_FLOATS KR_LOW_FLOATS

enum {
    T_KNOCK, T_BODY, T_DIRT, T_TAIL,     /* the fat ones, -100..100 */
    T_TUNE, T_TOP, T_DROP, T_BEND,       /* a kick's own values, from here to T_LEVEL: what a kick on a key is made of */
    T_CLICK, T_CLICKAT, T_CLICKMS, T_GLUE,
    T_SQUARE, T_FOLD, T_GROWL, T_SKIN,
    T_DRIVE, T_DARK, T_SHUT, T_NOISE,
    T_HOLD, T_LENGTH, T_SHAPE, T_DRIFT,
    T_RUMBLE, T_RTONE, T_RGRIT, T_RBACK,
    T_LEVEL,
    T_PATTERN, T_TEMPO,                  /* the clock's, not the kick's */
    T_ALL
};
typedef char th_all_there[T_ALL == SK_DEEP ? 1 : -1];
#define T_OWN T_TUNE                     /* the first of a kick's own values, and how many */
#define T_NOWN (T_LEVEL - T_TUNE + 1)
#define TH_KICKS 17                      /* a white key each, and the rest after them on PRESET */
#define TH_PATTERNS 7

typedef struct { const char *name, *from; int16_t v[T_NOWN]; } th_kick;
extern const th_kick TH_KICK[TH_KICKS];
extern const char *const TH_PATTERN[TH_PATTERNS];
extern const uint16_t TH_STEPS[TH_PATTERNS], TH_SOFT[TH_PATTERNS], TH_HARD[TH_PATTERNS];   /* step 1 is bit 0; which of them are soft, or hard */

/* a kick in hand: where each of its dials stands (0..1, further where a fat one holds it off its end), the fat dials, and how far
 * it is on the way to another kick */
typedef struct {
    float pos[T_NOWN];
    int16_t fat[4], far, other;          /* far 0..100 */
} th_set;

float th_pos(int p, float v);            /* a value's place on its dial, 0..1, and back. p: a T_ */
int th_at(int p, float pos);
void th_load(th_set *s, const int16_t *own);   /* a kick, with the fat dials at 0 */
int th_value(const th_set *s, int p);    /* what is heard, everything counted in */
void th_turn(th_set *s, int p, int v);   /* so that th_value is v from now on */
void th_vals(const int16_t *own, kx_vals *k);  /* a kick's own values as its sound wants them */

struct sk_core {
    kx_kick k;
    kx_vals kv, now;                     /* the kick; and as this hit has it: soft, hard, or just so */
    kv_rumble rum;
    kv_grain hat;
    kv_bass bass;
    k_lowroom low;
    th_set set;
    int16_t v[SK_DEEP];                  /* as last sent */
    float rv[K_PROPS], hv[K_PROPS], bv[K_PROPS];
    float due, len, level, g_level, room, g_room, g_dry, g_hat, g_bass, duck;
    float dry[K_TICK], wet[K_TICK], l[K_TICK], r[K_TICK], out[2 * K_TICK];
    uint32_t step, at, hits;
    uint16_t steps, soft, hard;
    float force;                         /* the last hit's */
    uint8_t stopped, hit, fresh;
    uint8_t only;                        /* 0 all of it, 1 the body, 2 the click, 3 the rumble */
    uint8_t hats, bassline;
    volatile uint32_t struck, age;       /* for the screen: how many kicks, and how many samples ago the last */
};

void th_own(sk_core *c, const int16_t *own);   /* a whole kick's own values at once, no fat dial counted in: as the app sends them */
void th_steps(sk_core *c, uint32_t hits, uint32_t soft, uint32_t hard);
void th_hit(sk_core *c);                 /* one kick now, by hand */
void th_stop(sk_core *c, int stop);
void th_only(sk_core *c, int what);
void th_with(sk_core *c, int hats, int bass);
#endif
