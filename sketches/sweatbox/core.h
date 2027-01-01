/* SPDX-License-Identifier: MPL-2.0 */
/* SWEATBOX, for the FM-1: from a story lf1m tells of the Plastikman warehouse parties (Detroit or Windsor, the whole place
 * wrapped in black garbage bags): all the sound is cut, until the entire warehouse is banging on the pipes and the ac to bring
 * the beat back in.
 *   ON       a dark, slow track. The kick and the bass stay as they are; tick, drip, knock and drone come and go over them, each at
 *            its own slow rate. It never takes the kick away by itself
 *   CUT      a hand's, always: nothing is left but the room, its air and its hum. The sixteen white keys are what there is to
 *            bang on: ducts, pipes, sheets. The clock runs on in the dark
 *   BANGS    each one counts. The CROWD picks up what was banged and repeats it a bar later, more of them each time and tighter;
 *            past half way they stomp
 *   COMING   enough bangs: the kick is back on the next one, with the metal still ringing; the crowd fades over some bars, the
 *            rest of the track finds its way in. Nobody banging for some bars brings it back too, and so does the same button
 *   METAL    a thing is five decaying sines, struck: what it is hit with sets how many of the high ones wake. After a hit the
 *            track shakes it for some bars more (float-av's gutter: a hit rings a tuned pipe, and its level has to be held) */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 63                       /* before sk.h: every value */
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define SK_TITLE "SWEATBOX"
#define SK_ABOUT "A dark warehouse track. PLAY cuts everything but the room; the white keys are pipes, ducts and sheet metal. Bang on them, the crowd joins in, and the kick comes back on the one."
#define APP_SPLASH_RGB RGB(255, 74, 40)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 240u)      /* the room is as tall as the screen */
#define APP_SETTINGS_AT 0xD6000u
#define SK_NK 4
#define SB_KEYS 16
#define SB_MODES 5
#define SB_CTRL 32u                      /* a control tick, in samples */
#define SB_LINES 8
#define SB_ECHO 12600u                   /* three 16ths at 80 BPM, at half the sample rate */
#define SB_ROOM (1103u + 1321u + 1543u + 1801u + 2111u + 2423u + 2707u + 3037u + 142u + 379u)
#define SK_MEM_FLOATS (SB_ROOM + SB_ECHO)
#define SK_AUD_START(c) sb_jump((c), 20)      /* the audibility check starts where every sound is in */
#define SK_AUD_ALONE(c, p) sb_try((c), (p))   /* and what is only heard in the dark is tried in the dark, with somebody banging */

enum { SB_KICK, SB_BASS, SB_TICK, SB_DRIP, SB_KNOCK, SB_DRONE, SB_VOICES };
enum {
    P_TEMPO, M_HIT, M_RING, R_LEVEL,                                       /* the four the renderer calls knobs */
    M_LEVEL, M_TUNE, M_RATTLE, M_SPREAD, M_SHUDDER,
    C_BANGS, C_WAIT, C_REST, C_STAYS,
    O_LEVEL, O_PEOPLE, O_LOOSE, O_STOMP,
    K_LEVEL, K_TOP, K_REST, K_DROP, K_LENGTH, K_CLICK, K_TONE, K_DRIVE,
    B_LEVEL, B_LINE, B_LENGTH, B_TONE, B_DRIVE, B_BREATHE,
    T_LEVEL, T_TONE, T_LENGTH, T_GHOST,
    D_LEVEL, D_TUNE, D_TONE, D_RES, D_LENGTH, D_LOOP, D_ECHO, D_AGAIN,
    N_LEVEL, N_LOOP, N_WHERE,
    G_LEVEL, G_TONE, G_BEAT, G_CHORD,
    W_TICK, W_DRIP, W_KNOCK, W_DRONE,
    R_TIME, R_TONE, R_HUM, R_AIR,
    P_KEY, P_SWING, P_PUSH, P_DIRT, R_METAL,
    SB_NVAL
};
#define SB_BASSLINES 6

enum { SB_ON, SB_CUT, SB_COMING };

#define SB_SOUNDS 4
extern const char *const SB_SOUND[SB_SOUNDS];
int sb_sound(int k, int p);              /* value p of factory sound k */
extern const char *const SB_THING[SB_KEYS];   /* what a white key is */
enum { SB_DUCT, SB_PIPE, SB_SHEET };
int sb_kind(int key);

typedef struct { uint32_t wait; uint8_t key; float vel, hard; } sb_due;   /* a strike on its way. key SB_KEYS: a foot */
typedef struct { uint8_t key, step, on; float dev, vel; } sb_ev;          /* what the crowd has picked up: a 16th, and how far off it */
#define SB_NDUE 32
#define SB_NEV 16

struct sk_core {
    float val[SK_DEEP];
    /* the clock */
    uint32_t ph, inc, ct, step_n;        /* a 32-bit phase a 16th; samples in one */
    uint32_t s, n16;                     /* the 16th in the bar; 16ths since the start */
    int32_t place;                       /* the bar, for the tides */
    uint8_t fresh;
    /* the cut */
    uint8_t st, keep;                    /* SB_ON ..; REC: the crowd stays */
    int32_t bangs, quiet, left, since;   /* bangs in this cut; 16ths since the last; 16ths until the kick; 16ths since it came back */
    float heat, gate, tail, dark;        /* 0..1; the track let through; its echo; how much it is the room alone */
    /* the crowd */
    sb_ev ev[SB_NEV];
    uint32_t ev_i, hits_n;
    sb_due due[SB_NDUE];
    int32_t due_n;
    float crowd;                         /* how loud it is now, 0..1 */
    /* the metal, at half the rate */
    float mx[SB_KEYS][SB_MODES], my[SB_KEYS][SB_MODES], mc[SB_KEYS][SB_MODES], ms[SB_KEYS][SB_MODES], mf[SB_KEYS][SB_MODES];
    float shake[SB_KEYS], pl[SB_KEYS], pr[SB_KEYS], pk[SB_KEYS];
    uint8_t awake[SB_KEYS];
    uint32_t stale, m_nz;                /* bit k: thing k's numbers are to be made again */
    float thud, thud_l, thud_r, thud_c, thud_y, rat_y, m_env, m_g, m_to, ml, mr, ml1, mr1, feed;
    /* the feet */
    uint32_t f_ph, f_nz;
    float f_e, f_f, f_n, f_y;
    /* kick */
    uint32_t k_ph, k_n, k_nz, k_drop;
    float k_f, k_m, k_e, k_d, k_a, k_c, k_last, k_rest, duck;
    p_svf_k k_bp;
    p_svf k_bps;
    /* bass */
    uint32_t b_ph, b_n, b_len;
    float b_f, b_to, b_e, b_a, b_y, b_y2, b_c;
    /* tick */
    uint32_t t_nz, t_wait;
    float t_e, t_d, t_a;
    p_svf_k t_bp;
    p_svf t_bps;
    /* drip */
    uint32_t d_ph, d_i, d_wait;
    float d_e, d_d, d_at, d_w, d_a;
    p_svf_k d_lp;
    p_svf d_lps;
    uint32_t b_wait, n_wait, n_key;
    float b_next, d_next, t_next;
    /* drone */
    uint32_t g_ph[3], g_i[3], g_lfo;
    float g_lev;
    p_svf_k g_lp;
    p_svf g_lps;
    /* the echo and the room, at half the rate */
    float *echo;
    uint32_t e_w, e_n;
    float e_in, e_lp, e_hp, e_y, e_y1;
    float *line[SB_LINES], *ap[2];
    uint32_t lw[SB_LINES], aw[2];
    float lg[SB_LINES], ld[SB_LINES], lc, rin, rl, rr, rl1, rr1;
    uint8_t odd;
    /* the air */
    uint32_t h_nz, h_ph, h_fan;
    float h_a, h_b, h_lev, air0, air1;
    /* levels */
    float tide[SB_VOICES], in[SB_VOICES], up[SB_VOICES];
    int32_t touch[SB_VOICES];
    uint32_t seed;
    uint8_t ghost;                       /* the check's own hand (sb_try) */
    /* the screen's */
    float glow[SB_KEYS], see_kick, see_foot, see_v[SB_VOICES], top[SB_VOICES], see_air;
    uint32_t bang_n, back_n;             /* bangs, and returns, since the start */
    uint8_t bang_key;
};

void sb_bang(sk_core *c, int key);       /* a hand's, on a white key */
void sb_cut(sk_core *c);                 /* all of it, now */
void sb_back(sk_core *c);                /* the kick is back with the next beat */
void sb_keep(sk_core *c, int on);        /* the crowd goes on over the track, and picks up what is banged */
int sb_left(const sk_core *c);           /* 16ths until the kick is back, if nobody bangs any more. 0: it plays */
void sb_touch(sk_core *c, int voice);    /* a hand is on it: it is in for eight bars */
void sb_jump(sk_core *c, int bar);
void sb_try(sk_core *c, int p);
float sb_tide(const sk_core *c, int voice, float at);
int sb_voice_of(int p);                  /* whose value p is, or -1 */
int sb_step(int p, int v, int e);        /* e detents from v */
#endif
