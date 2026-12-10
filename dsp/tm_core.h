/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1 - the sound core (M0: kick + sub + one evolving pad).
 *
 * Plain C, no libm, no malloc, no I/O, no globals: the same file runs on the desktop
 * (tools/render.c) and, later, in app_render on the FM-1 (44.1 kHz, float, blocks <= 256).
 * Everything the engine knows is in tm_engine; the same seed gives the same audio. */
#ifndef TM_CORE_H
#define TM_CORE_H
#include <stdint.h>

#define TM_NVOICE 4          /* pad voices: 1 modulator + 2 detuned carriers each */
#define TM_NCELL 13          /* the plate: the corridor's notes, each a cell with a life */
#define TM_CTRL 32           /* samples per control tick (LFOs, lives, targets) */
#define TM_NEV 64            /* event ring for the host and, later, the screen */

enum { TM_ENERGY, TM_DENSITY, TM_TENSION, TM_MEMORY, TM_ITCH, TM_NSTATE };

enum {
    TM_EV_KICK = 1,          /* a = velocity 0..127, b = step in bar */
    TM_EV_SUB,               /* a = MIDI note */
    TM_EV_SEED,              /* a = cell: a new note planted */
    TM_EV_ECHO,              /* a = cell, b = source cell: an octave or fifth answers */
    TM_EV_MUTATE,            /* a = cell, b = source cell: a note moves to its neighbour */
    TM_EV_FADE,              /* a = cell: the sweep let it go */
    TM_EV_DROP               /* a = bars without kick */
};

typedef struct { uint32_t t; uint8_t type, a, b, pad; } tm_event;   /* t: sample time */
typedef struct { uint32_t ph, inc; } tm_lfo;                       /* ticked at control rate */

typedef struct {
    int cell;                            /* -1: free */
    uint32_t ph_m, ph_l, ph_r;           /* modulator, left and right carrier */
    uint32_t inc_m, inc_l, inc_r;
    float hz, ratio, mdet_hz, spread;    /* note, modulator ratio and offset (Hz), carrier spread (cents) */
    float gain, bal;                     /* note gain, left/right balance -1..1 */
    float env, att;                      /* attack envelope and its rate per control tick */
    float lev;                           /* smoothed level target */
    float amp, amp_d, idx, idx_d;        /* per-sample ramps between control ticks */
    tm_lfo drift, breathe;               /* per-voice pitch drift and FM-index breathing */
} tm_voice;

typedef struct {
    float sr, ctrl_rate, hz2inc;
    uint32_t rng, t;                     /* t wraps after ~27 h at 44.1 kHz: only event stamps use it */
    int ctrl_n;

    /* the state vector: three slow sines each, periods that share no beat */
    tm_lfo slow[TM_NSTATE][3];
    float state[TM_NSTATE];
    float bias[TM_NSTATE], bias_s[TM_NSTATE];   /* the player's lean on each value (-0.5..0.5), and it smoothed */
    float spin;                          /* how fast the slow sines turn: 1 as written, 0.25..4 */

    /* clock */
    float step_len, step_acc;            /* samples per 16th */
    uint32_t step;                       /* 16ths since start */
    int drop_start, drop_len;            /* bars, inside the 32-bar phrase; -1: none */
    int bar_mask, ghost_step;
    int bars_to_pad;

    /* kick */
    uint32_t k_ph;
    float k_amp, k_pe, k_ad, k_pd, k_f0, k_f1, k_att;

    /* sub */
    uint32_t s_ph;
    float s_hz, s_hz_to;
    int s_note;
    float duck, duck_t, duck_d;

    /* pad */
    float life[TM_NCELL];
    tm_voice v[TM_NVOICE];
    float f_c, f_q, f_low[2], f_band[2];
    float dc_r, dc_x[2], dc_y[2];
    float pump;

    /* events */
    tm_event ev[TM_NEV];
    uint32_t ev_w, ev_r;

#ifdef TM_HOST_TAPS
    float *tap_kick, *tap_sub, *tap_pad; /* host only: mono stems of the block being rendered */
#endif
} tm_engine;

void tm_init(tm_engine *e, float sample_rate, uint32_t seed);
void tm_render(tm_engine *e, float *l, float *r, int n);   /* overwrites l and r, any n */
/* the player's side; call them where tm_render is called (the audio interrupt), never beside it */
void tm_lean(tm_engine *e, int which, float bias);         /* lean a state value: -0.5 .. 0.5 */
void tm_spin(tm_engine *e, float rate);                    /* the drift's speed: 0.25 .. 4 */
void tm_reseed(tm_engine *e, uint32_t seed);               /* new decisions from here on; what sounds, stays */
int tm_poll(tm_engine *e, tm_event *out);                  /* 1: an event was taken from the ring */
int tm_cell_note(int cell);                                /* MIDI note of a plate cell */
uint32_t tm_cells_alive(const tm_engine *e);               /* bit per cell with life left */

#endif
