/* SPDX-License-Identifier: MPL-2.0 */
/* PLATTER, for the FM-1: a record that is cut while it plays. At 33 1/3 turns a minute and 133 1/3 beats, a bar is one turn.
 *   RING    a bar of sound, 32,768 bytes of it, really there: eight of them. Everything heard comes off a ring through the needle.
 *   LATHE   the voices do not go to the speaker. They are cut into a ring, just ahead of the needle (LEAD); a new bar, a new
 *           ring, over the oldest. So the last eight bars are always lying there, to go back to. REC lets the lathe go or stops it;
 *           with it stopped a ring goes round and round. A value turned then is cut over that ring, once round.
 *   CLOCK   two places: `clock` goes on at the record's proper speed whatever a hand does; `at` is where the needle is. A hand drags
 *           `at`. Let go, and it is brought back so that its next one falls on the clock's (land): never a jump, only a spin-up.
 *   CUT     a ring has sixteen slices. A white key puts the needle in its slice, at the same place inside the 16th, so it is always in
 *           time; what a held key plays stays in the ring, and goes along to the next. cut.floor keeps the low end where it was.
 *   ROOM    an echo of what is over the bass. It is off the record: it goes on when the record is held.
 * The bytes are the square root of the sound, with the highs cut hotter than they are played (as records do), and the rounding's error
 * carried on: that keeps eight bits quiet under a 46 Hz kick. The picture is drawn from the same bytes.
 * The idea (a dragged kick becoming a red line you can see, rings you can cut again) came from a Claude chat about lf1m's 33 1/3
 * and SINE WALL; the voices, the numbers and the rest are Claude's. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 59                       /* before sk.h: every value */
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define SK_TITLE "PLATTER"
#define SK_ABOUT "A record that is cut while it plays: every bar is one turn, one ring, and the last eight stay. Hold a black key and it is dragged down until the kick is a red line you can see; let go and it spins back up onto the one. The white keys cut a ring again, a 16th at a time."
#define APP_SPLASH_RGB RGB(255, 40, 60)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 120u)      /* half the screen: eight bars of sound are in the pool beside it */
#define SK_NK 4
#define PL_RINGS 8
#define PL_BITS 15
#define PL_RING 32768                    /* samples in a ring */
#define PL_MASK (PL_RING - 1)
#define PL_SBITS 11
#define PL_STEP 2048                     /* and in a 16th */
#define PL_HZ 18204.444f                 /* of them a second, at 33 1/3 */
#define PL_LEAD 96                       /* the lathe is this far ahead of the needle */
#define PL_ZERO (64 * PL_RING)           /* where both places start: a spin back from the first bar finds blank rings */
#define PL_CTRL 32u
#define PL_ECHO 16384u                   /* at half the sample rate */
#define SK_MEM_FLOATS (PL_RINGS * PL_RING / 4)

void pl_check(sk_core *c, int p);
#define SK_AUD_START(c) pl_start((c), 12)   /* the renderer's audibility check: from a bar with every voice in it */
#define SK_AUD_ALONE(c, p) pl_check((c), (p))   /* each voice's values on that voice alone; a hand's values with a hand there */

enum { PL_KICK, PL_RUMBLE, PL_MURK, PL_TICK, PL_PING, PL_DUST, PL_VOICES };
enum { DRAG_NONE, DRAG_HALF, DRAG_QUARTER, DRAG_LINE, DRAG_HAIR, DRAG_BACK, DRAG_PUSH, DRAGS };
enum { CUT_ON, CUT_AGAIN, CUT_BACK, CUTS };

enum {
    P_RUMBLE, P_MURK, P_TICK, P_PING,                                      /* the four the renderer calls knobs */
    P_KICK, P_DUST,
    K_TOP, K_REST, K_DROP, K_LENGTH, K_CLICK, K_DRIVE, K_HITS, K_TURN,
    R_TONE, R_SWELL, R_GRIT, R_WIDTH,
    M_TUNE, M_TONE, M_RESO, M_LENGTH, M_HITS, M_TURN, M_MOVES, M_TIDE,
    T_TONE, T_LENGTH, T_HITS, T_TURN, T_ACCENT, T_TIDE,
    I_TUNE, I_METAL, I_LENGTH, I_HITS, I_TURN, I_TIDE,
    D_HISS, D_COUNT,
    N_TONE, N_SECOND, N_BEHIND, N_WARP,
    E_LEVEL, E_TIME, E_BACK, E_TONE,
    C_MODE, C_FLOOR, C_SWING, C_DRIFT,
    S_RPM, S_PITCH, S_DOWN, S_UP, S_PUSH,
    S_SIDE, S_SQUEEZE,
    PL_NVAL
};

#define PL_SOUNDS 5
extern const char *const PL_SOUND[PL_SOUNDS];
int pl_sound(int k, int p);              /* value p of record k */
int pl_step(int p, int v, int e);        /* e detents from v */

/* one way of reading a ring: which, and from where */
typedef struct { int32_t off; uint8_t ring, back; } pl_map;
typedef struct { pl_map now, was; float fade; } pl_needle;

struct sk_core {
    float val[SK_DEEP];
    int8_t *groove;                      /* PL_RINGS rings */
    float dec[256];
    uint32_t ct;
    /* the two places, in ring samples, and how fast each goes */
    int32_t clock, at, bar;
    uint32_t clock_f, at_f;
    float base, base_to, inc, drag, rate;   /* base: 1 at 33 1/3. drag: the hand's part, 1 when there is none */
    int32_t hand, motor;                 /* DRAG_*; the motor is on */
    int32_t landing, l_from, l_len, l_at, l_dist;   /* coming back: from this place of the clock, for so long, from here, so far */
    float l_slope;
    uint32_t landed;                     /* how many times it has */
    /* rings */
    uint8_t seq[16];                     /* which ring each of the last bars played */
    uint8_t ring, head, last, cutting, full;   /* the needle's; the newest; the one before; REC; bit r: ring r has been cut */
    int32_t score[PL_RINGS], count, redo;   /* which bar of the piece is in it; the next one */
    uint8_t cut[PL_RINGS][16];           /* 0: as it is. 128 + slice, + 16: backwards */
    int32_t key, key_from, key_up;       /* the white key held, or -1; the 16th it began in; let go, but not heard yet */
    pl_needle n_low, n_top;              /* the ring as it was cut; as it has been cut again */
    int32_t map_step, lock;
    /* the lathe */
    int32_t l_pos, lead;
    uint8_t l_ring, l_write, mute;       /* mute, demo: the renderer's checks */
    int32_t demo;
    float shelf, shelf_c, err, r_lv, m_lv;
    uint32_t nz;
    int32_t due[PL_VOICES], due_s[PL_VOICES];   /* what swing holds back: samples to go, its 16th */
    float due_v[PL_VOICES];
    uint32_t k_ph, k_n;
    float k_f, k_e, k_c, k_rest, k_last, k_m, k_d, k_a, k_dr;
    p_svf k_hp; p_svf_k k_hpk;
    float r_e, r_up; p_svf r_bp, r_lp; p_svf_k r_k, r_lpk;
    int32_t r_down;
    uint32_t m_ph, m_inc, m_n, m_len, m_ct;
    float m_a, m_v, m_open, m_wide; p_svf m_f; p_svf_k m_k;
    float t_e, t_d; p_svf t_f; p_svf_k t_k;
    uint32_t i_ph, i_ph2, i_inc, i_inc2; float i_e, i_d, i_at, i_m;
    /* what comes after the needle */
    float de, de_c, lo[4], lo_c, s_de, s_lo, s_c, e_hp, dr, dr_out, second;
    p_svf tone, hp; p_svf_k tone_k, hp_k;
    int16_t echo[PL_ECHO];
    uint32_t e_w, odd;
    float e_t, e_to, e_in, e_lp, el, er, el1, er1, e_c, e_back, e_send;
    float heard;                         /* the needle, for the screen */
};

void pl_drag(sk_core *c, int how);       /* DRAG_*: a hand on the record, or DRAG_NONE */
void pl_motor(sk_core *c, int on);
void pl_key(sk_core *c, int k, int down);   /* a white key */
void pl_ring(sk_core *c, int d);         /* the needle to an older (-) or newer ring; the lathe stops */
void pl_lathe(sk_core *c, int on);       /* new bars, or this one round and round */
void pl_heal(sk_core *c);                /* the ring as it was cut */
void pl_start(sk_core *c, int bar);      /* from this bar of the piece */
int pl_age(const sk_core *c, int ring);  /* 0: the newest */
int pl_ring_of(const sk_core *c, int age);   /* the ring that old, or -1: not cut */
int pl_voice_of(int p);
float pl_level(const sk_core *c, int voice, float bar);   /* how far in a voice is, 0..1 */
#endif
