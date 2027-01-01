/* SPDX-License-Identifier: MPL-2.0 */
/* SMEAR: hats you hear from the walls. A small airy hit (parts/k_hiss.h) in a tiled basement (parts/k_tile.h), every hit a little
 * different from the last, and a kick that keeps pushing the room out of the way.
 *
 * Held as THUMP is: four FAT dials (GRAIN, SMEAR, WET, SWEAT) that each push several values along their own dials, and at 0 push
 * nothing. A value's own dial always shows what is heard.
 *
 * What differs from hit to hit has two parts. A TOUCH: each of the sixteen steps has its own small lean in loudness, side, tone,
 * length, wetness and time. It comes round every bar, so the ear has something to hold, and a few of the sixteen are swapped each bar.
 * A WANDER: all sixteen lean together, slowly, one way and back. VARY is how much of both. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 38                       /* (before sk.h: T_ALL, below) */
#include "sk.h"
#include "k_hiss.h"
#include "k_kick.h"
#include "k_cuts.h"
#include "k_room.h"
#include "k_tile.h"

#define SK_TITLE "SMEAR"
#define SK_ABOUT "Hats you hear from the walls: an airy hit in a tiled basement, every 16th a little different, and a kick that keeps pushing the room out of the way."
#define APP_SPLASH_RGB RGB(255, 178, 72)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* THE KEYS fills all under the head */
#define APP_SETTINGS_AT 0xC6000u
#define SK_NK 4
#define SK_MEM_FLOATS (KR_LOW_FLOATS + KB_TILE_FLOATS)

enum {
    T_GRAIN, T_SMEAR, T_WET, T_SWEAT,    /* the fat ones, -100..100 */
    T_TONE, T_LENGTH, T_SOFT, T_FALL,    /* a sound's own values, from here to T_LEVEL */
    T_NARROW, T_METAL, T_GRIT, T_PING,
    T_DRY, T_ROOM, T_BLUR, T_TIME,
    T_SIZE, T_DULL, T_RING, T_SWAY,
    T_VLOUD, T_VSIDE, T_VTONE, T_VLENGTH,
    T_VWET, T_VFAR, T_VLATE,
    T_CHANGE, T_WANDER,
    T_DUCK, T_BACK,
    T_LEVEL,
    T_VARY,                              /* the hand's and the clock's, not the sound's */
    T_KICK, T_KICKLEVEL,
    T_PATTERN, T_TEMPO, T_SWING,
    T_ALL
};
typedef char sm_all_there[T_ALL == SK_DEEP ? 1 : -1];
#define T_OWN T_TONE
#define T_NOWN (T_LEVEL - T_TONE + 1)
#define T_CLOCK T_VARY                   /* from here on: sent one by one */
#define T_NCLOCK (T_ALL - T_VARY)
#define SM_KEYS 16                       /* the sounds on the white keys, all as loud (tests/level.c) */
#define SM_SOUNDS (SM_KEYS + 6)          /* and those made by hand on the toy, as they were left: at the end of PRESET's walk */
#define SM_GREMLIN (SM_KEYS + 2)         /* HAT GREMLIN: LONG DROP with one bar held. It and the two after it bring that bar */
#define SM_DITTY (SM_KEYS + 4)           /* LITTLE DITTY: the same again, with its own VARY, pattern, tempo and kick */
#define SM_GLASS (SM_KEYS + 5)           /* BROKEN GLASS: WET CLOTH, six hits with sounds of their own, and its clock */
#define SM_HAND_VARY 186                 /* the VARY those were made at, all but the last two */
#define SM_KICKS 5                       /* KICK: 0 is none */
#define SM_PATTERNS 8
#define SM_HITS 8

typedef struct { const char *name; int16_t v[T_NOWN]; } sm_sound;
extern const sm_sound SM_SOUND[SM_SOUNDS];
extern const char *const SM_PATTERN[SM_PATTERNS], *const SM_KICK[SM_KICKS + 1];
extern const uint16_t SM_STEPS[SM_PATTERNS], SM_SOFT[SM_PATTERNS], SM_HARD[SM_PATTERNS];   /* step 1 is bit 0 */

typedef struct {                         /* a sound in hand: sketches/thump's th_set */
    float pos[T_NOWN];
    int16_t fat[4], far, other;
} sm_set;

float sm_pos(int p, float v);
float sm_part(int p);                    /* how much of its dial is one whole old travel: a step along a dial is times this */
int sm_at(int p, float pos);
void sm_load(sm_set *s, const int16_t *own);
int sm_value(const sm_set *s, int p);
void sm_turn(sm_set *s, int p, int v);
float sm_loud(const sm_set *s);          /* dB, LEVEL left out: for how much louder one sound is than another close to it */

enum { TW_LOUD, TW_SIDE, TW_TONE, TW_LENGTH, TW_WET, TW_LATE, TW_N };
typedef struct { float touch[TW_N][16]; uint32_t lean[TW_N]; } sm_bar;   /* what makes a bar's sixteen hits differ: touches -1..1, and where the shared lean is (a phase) */
extern const sm_bar SM_GREMLIN_BAR;
typedef struct { float vel, side, tone, wet, dry, length; uint32_t at; uint8_t step; } sm_hit_t;   /* one as it was struck, for the screen. at: core.now */

struct sk_core {
    kh_hiss h[2];
    float gl[2], gr[2], sl[2], sr[2];    /* each hit's own dry left and right, and what it sends the room from each side */
    k_tile tile;
    kx_kick k;
    kx_vals kv;
    kv_rumble rum;
    k_lowroom low;
    sm_set set;
    int16_t v[SK_DEEP];                  /* as last sent */
    float rv[K_PROPS];
    float touch[TW_N][16];               /* -1..1 */
    uint32_t wph[TW_N], wnz;
    float due, len, level, k_level, g_kick, g_room, rumble, k_gain, duck, ducked, held, g_dry, g_wet, wet_now;
    float dry[K_TICK], wet[K_TICK], l[K_TICK], r[K_TICK], il[K_TICK], ir[K_TICK], tl[K_TICK], tr[K_TICK], one[K_TICK], out[2 * K_TICK];
    uint32_t step, at, now, voice;
    int32_t wait;                        /* ticks until the hit that is due, or -1 */
    uint32_t wait_step;
    float wait_force;
    uint16_t steps, soft, hard;
    uint8_t stopped, hit, only, still;   /* only: 1 the hit, 2 the room. still: no hit differs */
    uint8_t frozen, brought;             /* frozen: the touches stay as they are. brought: they are a sound's own */
    sm_bar mine;                         /* the ones that were there before, for when that sound goes */
    int16_t own[16][T_NOWN];             /* the steps with a sound of their own: its values */
    uint16_t owned;                      /* which steps those are, a bit each */
    uint8_t follow, moved;               /* follow: the room is each hit's own too. moved: it is another than the bar's now */
    int8_t hit_step;
    sm_hit_t last[SM_HITS];
    volatile uint32_t struck, kicked, kick_at;   /* for the screen */
};

void sm_own(sk_core *c, const int16_t *own);
void sm_steps(sk_core *c, uint32_t hits, uint32_t soft, uint32_t hard);
void sm_hits(sk_core *c, const int16_t (*own)[T_NOWN], uint32_t owned, int follow);   /* a sound for a step: the hit, how near, how loud and how it varies. The room, the duck and VARY stay the bar's; follow: the room goes along */
void sm_hit(sk_core *c, int step);       /* one now: with that step's sound, or -1: the bar's */
void sm_stop(sk_core *c, int stop);
void sm_only(sk_core *c, int what, int still);
void sm_touch(sk_core *c, int freeze);   /* freeze: this bar's touches stay */
void sm_reroll(sk_core *c);              /* sixteen new ones */
void sm_bring(sk_core *c, const sm_bar *b);   /* a sound's own bar, or 0: back to the one before it */
/* for the check (tools/sketch_render.c): the hats by themselves, but for what is the kick's */
void sm_alone(sk_core *c, int p);
#define SK_AUD_START(c) sk_deep(c, T_KICK, 0)
#define SK_AUD_ALONE(c, p) sm_alone(c, p)
#endif
