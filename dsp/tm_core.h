/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1 - the sound core.
 *
 * Three beds on one clock: BOTTOM (kick, sub, the plate's drone and a rumble under the kick), MIDDLE (dub chords
 * into a ping-pong delay) and TOP (squelch bleeps, noise hats, a metallic tick). A state vector (energy, density,
 * tension, memory, itch) drifts on slow sines; the arc counts from the last touch: FIDGET, SETTLE, a CALL every few
 * minutes, then THE ITCH, which never gets loud, only wrong, until a hand comes back or it gives up for a while.
 *
 * Plain C, no libm, no malloc, no I/O, no globals: the same file runs on the desktop (tools/render.c), in the
 * browser and in app_render on the FM-1 (44.1 kHz, float, blocks <= 256). Everything the engine knows is in
 * tm_engine, except the delay and reverb memory, which the caller lends it (tm_space). The same seed and the same
 * touches at the same sample times give the same audio, in any block size. */
#ifndef TM_CORE_H
#define TM_CORE_H
#include <stdint.h>

#define TM_NVOICE 4          /* drone voices: 1 modulator + 2 detuned carriers each */
#define TM_NCELL 13          /* the plate: the corridor's notes, each a cell with a life */
#define TM_CTRL 32           /* samples per control tick (LFOs, lives, targets) */
#define TM_NEV 64            /* event ring for the host and the screen */
enum { TM_TAP_KICK, TM_TAP_SUB, TM_TAP_PAD, TM_TAP_MID, TM_TAP_TOP, TM_TAP_CAVERN, TM_TAP_DELAY, TM_TAP_RUMBLE, TM_NTAP };
#define TM_SPACE_FLOATS 26000u   /* what tm_space wants at 44.1 kHz: 102 KiB of floats (delay, cavern, rumble, the chord's resonators) */

enum { TM_ENERGY, TM_DENSITY, TM_TENSION, TM_MEMORY, TM_ITCH, TM_NSTATE };
enum { TM_PH_FIDGET, TM_PH_SETTLE, TM_PH_CALL, TM_PH_ITCH, TM_NPHASE };

/* the voices a key can point at (white keys), and what a key can do to one (black keys) */
enum { TM_V_KICK, TM_V_SUB, TM_V_PAD, TM_V_CHORD, TM_V_BLEEP, TM_V_HATS, TM_V_TICK, TM_NV };
enum { TM_A_SEED, TM_A_DUST, TM_A_CHORD, TM_A_BELL, TM_A_DROP, TM_NAGENT };

/* the CALLs: five memories, each a sound with a year and a line (Evan's grief presets, as he wrote them) */
enum { TM_CALL_UNCLE, TM_CALL_WHY, TM_CALL_CRYING, TM_CALL_BBS, TM_CALL_STEREO, TM_NCALL };

/* a voice's own sound (0.5: as the engine has it) and its one modulator: an LFO of a rate and a shape (sine, falling
 * ramp, steps) that moves one of the four by up to half the knob's way. TICK TICK TICK keeps its sound: level only */
enum { TM_VP_TUNE, TM_VP_ENV, TM_VP_TONE, TM_VP_LEVEL, TM_VP_RATE, TM_VP_DEPTH, TM_VP_TARGET, TM_VP_SHAPE,
       TM_VP_KIND,           /* the voice's character, one of four (the pad and the tick have one) */
       TM_VP_N };
#define TM_PV(voice, which) (TM_P_VOICE + (voice) * TM_VP_N + (which))
#define TM_DP(voice, which) (TM_P_DEEP + (voice) * 4 + (which))
/* what each voice's own four are: the kick CLICK SNAP DROP FALL; the sub GLIDE DRIVE BODY DUCK; the pad ATTACK RELEASE DRIFT
 * FILTER (low, band, high, notch); the chord HOLLOW METAL SWELL BITE; the bleep RES GRIT SWEEP NOISE; the hats GRIT WIDTH
 * OPEN AIR; the tick RATIO INDEX PAN CHIRP */

/* what the player sets: every one 0..1, mapped inside the engine into a range where each position sounds good */
enum {
    TM_P_DEPTH,              /* FIELD: leans memory */
    TM_P_HEAT,               /* leans tension */
    TM_P_SPIN,               /* the drift's speed, 1/4 .. 4 times */
    TM_P_TEND,               /* SELECT: leans energy */
    TM_P_WALK,               /* AGENTS: how often the plate makes a move */
    TM_P_MUTATE,             /* how often a move is a mutation and not an echo */
    TM_P_SYMMETRY,           /* 1: left and right alike; 0: voices wander wide */
    TM_P_DECAY,              /* how long a note lives on the plate */
    TM_P_RATE1, TM_P_RATE2, TM_P_RATE3,   /* DRIFT: the speed of each of the three slow sines */
    TM_P_AMOUNT,             /* how far the state swings */
    TM_P_DENSITY,            /* PATTERN: leans density */
    TM_P_ARC,                /* the arc's length, 10 .. 40 minutes; 1: never (no itch) */
    TM_P_SWING,              /* the off-beat 8ths come late: 0 straight, 1 a heavy shuffle */
    TM_P_DROPS,              /* how often the kick steps out */
    TM_P_REVERB,             /* SPACE: the cavern */
    TM_P_DELAY,              /* the delay's feedback */
    TM_P_RETURN,             /* the dub return: how much of the delay comes back, and into the cavern */
    TM_P_FILTER,             /* the master low-pass: 1 open */
    TM_P_ROLL,               /* LOW: a rolling bass on the three 16ths after each beat; 0: none, the sub alone */
    TM_P_PLUCK,              /* how far each of its notes opens */
    TM_P_RUMBLE,             /* the rumble under the kick: 0 none, 0.5 as it was, 1 four times that */
    TM_P_UNZ,                /* the open hat on the off-beat: how often under 0.6, every one over it, louder and pumping to the top */
    TM_P_TEMPO,              /* FLOOR: 120 .. 150 BPM */
    TM_P_DRIVE,              /* how hard the sum hits the ceiling */
    TM_P_STAB,               /* the hypnotic loop: a sixteen-step stab that mutates, into the delay */
    TM_P_CLAP,               /* how often a phrase has the clap on 2 and 4 */
    TM_P_SIREN,              /* WORLD: the siren over the field, loudest in a break */
    TM_P_CLANG,              /* metal, struck far away */
    TM_P_WIND,               /* the wind, and the riser before the kick steps out */
    TM_P_DOOM,               /* a low cluster a semitone wide under everything */
    /* how many of its hits a voice plays: the middle is what the machine decides, less thins it, more adds */
    TM_P_HITS_KICK, TM_P_HITS_HATS, TM_P_HITS_STAB, TM_P_HITS_BLEEP,
    /* ratchets: how often a hit is played two, three or four times inside its 16th */
    TM_P_RAT_KICK, TM_P_RAT_HATS, TM_P_RAT_STAB, TM_P_RAT_ROLL,
    TM_P_VOICE,              /* from here: TM_VP_N values for each voice, TM_PV(voice, which) */
    TM_P_X = TM_P_VOICE + TM_NV * TM_VP_N,       /* from here: what came after the voices' block (appended, so saved knobs keep their place) */
    TM_P_ECHO = TM_P_X,      /* a voice's send into the echo, one each: 0 none, 0.5 as the machine has it (or none), 1 four times */
    TM_P_CAVE = TM_P_ECHO + TM_NV,       /* and into the cavern */
    TM_P_TIME = TM_P_CAVE + TM_NV,       /* SPACE 2: the echo's time: 1/16, 1/8 triplet, 1/8, 3/16 */
    TM_P_ETONE,              /* how dark the echo's loop is */
    TM_P_FXDUCK,             /* how far the kick pushes the echo and the cavern down */
    TM_P_WET,                /* the echo and the cavern against the dry sum: 0 dry, 0.5 as it is, 1 half as much again */
    TM_P_ARP,                /* ARP: the bleep plays a figure: off, up, down, up-down, answer, random */
    TM_P_ARATE,              /* on quarters, 8ths or 16ths */
    TM_P_ARANGE,             /* two to eight notes of the corridor */
    TM_P_ACHANCE,            /* how often a note of the figure sounds */
    TM_P_BEAT,               /* the kick's pattern: four on the floor, half-time, dembow (3-3-2), the wall (every 8th) */
    TM_P_BASS,               /* BASS: the bassline's shape: as the machine rolls it, off-beat, bunker, a loop of 12 steps, of 7 */
    TM_P_TEMPER,             /* how fast the machine loses its temper (0: it has none) */
    TM_P_DEEP,               /* from here: each voice's own four knobs, TM_DP(voice, which) (EDIT's second page) */
    TM_P_SCRUNCH = TM_P_DEEP + 4 * 7,    /* SCRUNCH (GLO again): the middle crumples, folded over and crushed (0: as it is) */
    TM_P_JUICE,              /* a resonant low-pass over it that squelches open on every 16th (0: none) */
    TM_P_SNAP,               /* how fast the squelch shuts: a slow wah .. a zap */
    TM_P_WHO,                /* what goes in: the middle (chord, bleep, stab); and the sub; and the top */
    TM_NPARAM
};

enum {
    TM_EV_KICK = 1,          /* a = velocity 0..127, b = step in bar */
    TM_EV_SUB,               /* a = MIDI note */
    TM_EV_SEED,              /* a = cell: a new note planted */
    TM_EV_ECHO,              /* a = cell, b = source cell: an octave or fifth answers */
    TM_EV_MUTATE,            /* a = cell, b = source cell: a note moves to its neighbour */
    TM_EV_FADE,              /* a = cell: the sweep let it go */
    TM_EV_DROP,              /* a = bars without kick */
    TM_EV_TOUCH,             /* a hand was here: the itch drains, new decisions */
    TM_EV_PHASE,             /* a = TM_PH_* the arc is in now; b = 1 the itch gave up by itself */
    TM_EV_CALL,              /* a = TM_CALL_*, b = 1 it starts, 0 it is over */
    TM_EV_CHORD,             /* a = the chord's lowest MIDI note */
    TM_EV_BLEEP,             /* a = MIDI note, b = 1 it is the itch's honk */
    TM_EV_TICK,              /* a = 1 the tick came in, 0 it left; b = 1 it runs off the grid */
    TM_EV_AGENT,             /* a = TM_A_*, b = TM_V_* */
    TM_EV_WALL,              /* THE WALL: a = 0 after a break, 1 woken by hands, 2 relief from the itch, 3 back from the dark, 4 after a CALL, 5 a staged set landed, 6 it came back from a fit (b = 1: quietly, no crash) */
    TM_EV_CAST,              /* the arranger: a = TM_V_* comes in (b = 1) or steps out (b = 0); a = TM_NV: down to the bones */
    TM_EV_FIT,               /* it lost its temper: a = how often now, b = the tender bars that follow the bar of nothing */
    TM_EV_SEC,               /* the arranger's section: a = TM_SEC_*, b = its bars */
    TM_NEVTYPE
};

enum { TM_SEC_FOUND, TM_SEC_DEVEL, TM_SEC_PEAK, TM_SEC_RELEASE, TM_NSEC };    /* the arranger's four states */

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

typedef struct {                         /* a squelch: one saw-like oscillator into a resonant low-pass */
    uint32_t ph, inc;
    float y1, amp, amp_d, env, env_d;    /* amp and env fall by their factor every sample */
    float cut, cut_env, q, lo, band, gain;
} tm_bleep;

typedef struct {                         /* a tick or a bell: a sine with a little FM, falling */
    uint32_t ph, ph_m, inc, inc_m;
    float amp, amp_d, idx, idx_d, bal;
} tm_ping;

typedef struct {                         /* one note of a swell: three sines a few cents apart */
    uint32_t ph[3], inc[3];
    float lev, amp, amp_d;               /* envelope at control rate, ramped per sample */
    float att, dec, sus, rel;            /* per control tick */
    int stage;                           /* 0 off, 1 attack, 2 decay, 3 release */
} tm_swell;

typedef struct { float *buf; uint32_t len, w; } tm_line;            /* a delay line in the lent memory */

typedef struct {
    float sr, ctrl_rate, hz2inc;
    uint32_t rng, nz, t;                 /* t wraps after ~27 h at 44.1 kHz: only event stamps use it */
    int ctrl_n;
    float par[TM_NPARAM];
    float stage[TM_NPARAM];              /* the set that waits for the one */
    int swap;                            /* 1: it is coming in, and this is the fill */
    float x_from[TM_NPARAM], x_to[TM_NPARAM];    /* a set that bleeds in (tm_bleed): where each knob left and where it goes */
    uint8_t x_live[TM_NPARAM];           /* 1: the crossing still moves this knob (a hand on it takes it out) */
    int x_on, x_pos, x_len;              /* the crossing, in steps */
    /* the temper: rage builds with every kick that lands, and faster each time it has lost it. Past a fifth the kick has
     * children (eco, a row of cells grown from the kick's own pattern), past 0.6 the pattern rots, at 1 it loses it: a bar
     * of nothing at all, then tender bars with no floor, then it comes back (THE WALL, reason 6) */
    /* the arranger: the kick and the sub are the bones; of the pad, the chord, the bleep, the hats and the tick only a few
     * are in at a time. One comes in every so many bars up to a peak (DENSITY), then one leaves, or all of them do */
    uint8_t cast, cast_free;             /* a bit a voice that is in (any level); 1: no arranger, everything is in (the checks) */
    int8_t fg;                           /* the voice in the foreground, or -1 */
    int sc_bars, sc_n;                   /* bars left in this scene; voices over the bones in it (0: the bones alone) */
    uint8_t sec, sec_set, sec_next;      /* the section (TM_SEC_*) and the voices it chose (what a hand holds is outside it); the
                                            next, decided as a section begins, so a development can build into a peak */
    int16_t sec_age;                     /* bars since the section began */
    int8_t pend[TM_NV];                  /* bars until a voice the section wants comes in (0: none): one leaves before another comes */
    float pend_to[TM_NV];
    int16_t rest[TM_NV], age[TM_NV];     /* bars a voice that left must rest before it may return; bars it has been in */
    uint8_t mo_n, mo_step[6], mo_note[6];        /* the bleep's motif: so many notes on these 16ths of the call's bar, cells */
    uint8_t mo_bar;                      /* this bar: 0 no motif, 1 the call, 2 the answer */
    uint8_t mo_on, mo_old_n, mo_old_step[6], mo_old_note[6];   /* the motif before this one: a peak may bring it back */
    int keep[TM_NV];                     /* bars a hand still holds a voice in (it was sculpted, or asked for) */
    float cast_g[TM_NV], ar_to[TM_NV], ar_inc[TM_NV];   /* each voice's level from the arranger, where it is going, and how fast */
    float rage, grudge;                  /* grudge: hands lately; it loses it sooner for them, minutes after */
    int fits, ten, hush, hunger, k_bar, back;  /* fits so far; tender bars left; this bar is nothing; bars without a kick; kicks this bar */
    uint16_t eco, rot, k_live;           /* the kick's children; the steps that rotted; the kick's bar as it is played */
    uint32_t x_gen;                      /* counts the sets that have landed, cut or bled */
    float lfo_rate[3], life_scale, width, w_main, w_cross, w_pp;   /* derived from par when it is set */

    /* the state vector: three slow sines each, periods that share no beat; the itch is not one of them */
    tm_lfo slow[TM_NSTATE][3];
    float state[TM_NSTATE];
    float bias[TM_NSTATE], bias_s[TM_NSTATE];   /* the player's lean on each value (-0.5..0.5), and it smoothed */

    /* the arc: counted in control ticks from the last touch */
    uint32_t since, arc_ticks;           /* arc_ticks 0: never */
    float itch, settle;                  /* 0..1, smoothed: what the sound follows */
    int gave;                            /* the itch gave up by itself and recedes slowly; a touch clears it */
    int phase;
    int call, call_bar, call_step;       /* the CALL that sounds (-1: none), its bar and its phrase step */
    int call_bars, call_bag;             /* bars until the next one; the memories not yet heard this round (bits) */
    int phase_hold;                      /* bars the CALL phase is still shown after its last note */

    /* clock */
    float step_len, step_acc, step_now;   /* samples per 16th, and until the next one (swing) */
    uint32_t step;                       /* 16ths since start */
    int drop_start, drop_len;            /* bars, inside the 32-bar phrase; -1: none */
    int bar_mask, ghost_step;
    int bars_to_pad;
    int mute[TM_NV], dust[TM_NV];        /* bars a voice is still silent, or still busy (the keys' agents) */
    float vgain[TM_NV];                  /* a muted voice's gain glides */

    /* the voices' own knobs: each with its modulator applied (vp), and what follows from them */
    tm_lfo vlfo[TM_NV];
    uint32_t vl_rnd;
    float vl_step[TM_NV];
    float vp[TM_NV][4];
    float mf_v;                          /* the master filter's place now, 0..1: its knob and the modulators on it */
    int mf_mod;
    float sg_e[TM_NV], sg_c[TM_NV], se_lp, sc_lp, fx_wet, fx_dk, d_damp;    /* sends (smoothed gains), their low cuts, SPACE 2 */
    uint32_t arp_i;
    int8_t arp_tr;           /* the arp's figure, moved by a key: semitones from A */
    uint8_t key_note;        /* a key's note waiting to sound (0: none) */
    uint32_t off;                        /* voices a hand has muted: a bit each, until it lets them back */
    int run;                             /* 0: stopped. The clock stands, the drones step back, the keys still speak */
    float run_g;
    int aud[TM_NV];                      /* stopped: control ticks a spoken sub or pad is still open */
    float k_lvl, s_tune, s_harm, p_tune, p_tone, p_idx, p_att, c_tone, h_c;
    float c_q, c_sweep, c_tk, c_rng;     /* the chord's filter: its damping, how far the envelope opens it, and TONE's scale and range (live, not only at the strike) */
    float p_gate, p_gd, p_gdep;          /* the pad's gate: struck on every 8th, how fast it falls, how deep it cuts (ENV under the middle) */
    int p_kd;                            /* the pad's kind, for the audio loop */
    float s_fold;            /* the sub's TONE: how far it folds over as it comes back from the kick */
    uint32_t h_hold;

    /* kick */
    uint32_t k_ph;
    float k_amp, k_pe, k_ad, k_pd, k_f0, k_f1, k_att, k_drive;

    /* sub */
    uint32_t s_ph;
    float s_hz, s_hz_to;
    int s_note;
    float duck, duck_t, duck_d;

    /* the roll: one saw-like note a 16th, plucked through a low-pass */
    uint32_t r_ph, r_inc;
    float r_y, r_amp, r_ad, r_env, r_ed, r_lo, r_band, r_sweep, r_gain, s_keep;
    int quiet;                           /* this bar is kept empty (the intro, WHY STILL HERE) */

    /* the floor: the kick's click, the clap, the stab loop */
    uint32_t kz;
    float k_click, k_cd;                 /* the click, and how fast it dies (SNAP) */
    float p_drift, p_spr, s_body, s_glide, s_duck, s_drv, h_w, h_c2, bl_nz;     /* the voices' own knobs as the audio reads them */
    float tk_base, tk_ex, tk_exd;        /* the tick's CHIRP: its pitch, how far above (or under) it starts, how fast it gets there */
    int p_ft;                            /* the pad's filter: low, band, high, notch */
    struct { int left, step; float gap, acc; } rat[4];     /* ratchets under way: kick, hats, stab, roll */
    /* the characters: what a voice's KIND set when it was last struck */
    int k_crush, s_kind, h_kind;
    float s_y, st_fb, st_res, st_drv, st_out, c_fb, c_drv, bl_fb, bl_glide, bl_finc;
    uint32_t s_wob, s_wob_inc, h_ph, h_phm, bl_trem, bl_trem_inc;
    float cl_amp, cl_ad, cl_lo, cl_band;
    int cl_n, cl_t, clap_on;
    uint32_t st_ph[2], st_inc[2];
    float st_y[2], st_amp, st_ad, st_env, st_ed, st_lo, st_band, st_cut, st_open;
    uint16_t st_mask;
    uint8_t st_note[16];
    float d_max;                         /* the delay's memory, in samples at half rate: enough for 120 BPM */

    /* the world: a siren, metal, wind, a cluster; and the break they swell in */
    uint32_t si_ph[2], dm_ph[2];
    tm_lfo si_lfo, wn_lfo;
    float si_hz, si_lvl, si_amp, dm_y[2], dm_lp, dm_lvl, dm_amp, wn_lo, wn_band, wn_f, wn_lvl, wn_amp;
    tm_ping clang;
    float brk, brk_to, rise, rise_to;    /* 0..1: in a break; building toward one */
    float wall;                          /* THE WALL: 1 when the floor comes back, falling over eight bars */
    float drive, drive_now, dm_dc;

    /* its temper: hands heat it, neglect rots it, and silence is part of it */
    float heat;                          /* 0..1: how much it has been handled lately; hot, it runs fast and hard */
    uint32_t heat_t;                     /* control ticks since it last warmed: one sweep of a knob is one hand */
    float cr_amp, cr_ad, cr_lp;          /* the crash, its own voice */
    uint16_t k_show;                     /* this bar's kicks by the BEAT knob, a bit per 16th (0: four on the floor, by bar_mask) */
    uint16_t r_show;                     /* this bar's bass notes as they fall, a bit per 16th (for the screen) */
    float r_ratio, r_long;               /* the note of a shape's step against the root; how long it rings */
    uint16_t r_mask, r_flat, r_oct;      /* the roll this phrase: which 16ths, which lean a semitone up, which jump */
    int r_shape;
    int was_brk;                         /* the bar before was a break's */
    int woke;                            /* it has been woken and not yet cooled */
    float k_late;                        /* a kick the itch holds back by a 16th (its velocity; 0: none) */
    int relief, dark;                    /* a touch broke the itch: the wall at the next step; bars of dark left */
    float gate, gate_to;                 /* the hole: everything stops for a beat before the floor returns */

    /* the plate and its drone */
    float life[TM_NCELL];
    tm_voice v[TM_NVOICE];
    float f_c, f_q, f_low[2], f_band[2];
    float dc_r, dc_x[2], dc_y[2];
    float pump;

    /* middle: the dub chord, four saw-like notes into one low-pass */
    uint32_t c_ph[4], c_inc[4];
    float c_y[4], c_amp, c_ad, c_env, c_ed, c_lo, c_band;
    int bars_to_chord, chord_step, chord_again, chord_root;

    /* top */
    tm_bleep bl;
    int blip_step[2], blip_note[2];      /* this bar's bleeps: the 16th each falls on (-1: none) and its MIDI note */
    int touch_blip, touched;             /* a touch is answered: a bleep on the next step, a note at the next bar */
    uint32_t hat_mask, hat_open, hat_erode;   /* this bar's hats (bit per 16th), the open ones, the steps the itch took */
    float h_amp, h_ad, h_lp[2], h_nz;
    uint32_t unz_mask, zz, z_ph, z_phm;      /* unz: the off-beats it takes this bar (bit per 16th), its noise, its metal */
    float z_th[4], z_amp, z_ad, z_choke, z_lp[2], z_nz;
    int z_kind;
    tm_ping tk, bell;
    int tk_on, tk_free, tk_step;         /* the tick sounds this phrase; it runs on its own clock; its 16th */
    float tk_acc, tk_len, tk_drift;      /* tk_drift: samples the tick has slid against the grid */
    tm_swell sw[2];

    /* space: lent memory (tm_space); without it the beds are dry */
    tm_line dl, dr;                      /* the ping-pong delay, 3/16 a side */
    tm_line rv[4], ap[2];                /* the cavern: four lines in a loop behind two all-passes */
    tm_line rm[2];                       /* the rumble: two short lines under the kick */
    tm_line cb[2];                       /* the chord's resonators: two combs on its root and its fifth, at the full rate */
    int cb_d[2];                         /* their lengths in samples */
    float cb_fb, cb_wet, c_rise, c_ri;   /* HOLLOW: how long they ring, how much of them; SWELL: the chord's way in */
    float p_up, p_dn, p_sw;              /* the pad: ATTACK and RELEASE as steps a control tick, and how far it has swelled (0..1) */
    float d_fb, d_ret, d_lp[2], d_hp[2];
    float rv_g, rv_damp, rv_send, rv_lp[4];
    float rm_lp[2], rm_gain;
    float sp_send, sp_dry, sp_kick, sp_l, sp_r, sp_dl;   /* half rate: two inputs summed, the output held */
    float mf_g, mf_g_to, mf_d, mf_k, mf_s1[2], mf_s2[2];   /* the master low-pass */
    int mf_open, mf_hp;                  /* open: the middle of the knob; hp: its right half */

    /* events */
    tm_event ev[TM_NEV];
    uint32_t ev_w, ev_r;
    uint32_t hat_n, clap_n;
    /* SCRUNCH: set at each 16th from the knobs; the fold's gain and level, the crush's hold, the squelch */
    int sq_on, sq_n, sq_cnt;
    float sq_g, sq_out, sq_hold, sq_env, sq_dec, sq_gb, sq_k, sq_q, sq_lp, sq_bp;              /* hats (the unz too) and claps struck so far: the screen shimmers and flips on them */

#ifdef TM_HOST_TAPS
    float *tap[TM_NTAP];                 /* host only: mono stems of the block being rendered */
    uint32_t hats;                       /* host only: hats played (they are too many for the event ring) */
#endif
} tm_engine;

void tm_init(tm_engine *e, float sample_rate, uint32_t seed);
void tm_space(tm_engine *e, float *mem, uint32_t n);        /* lend n zeroed floats (TM_SPACE_FLOATS) for the space */
void tm_render(tm_engine *e, float *l, float *r, int n);   /* overwrites l and r, any n */
/* the player's side; call them where tm_render is called (the audio interrupt), never beside it */
void tm_set(tm_engine *e, int param, float v);             /* TM_P_*, 0..1 */
void tm_stage(tm_engine *e, int param, float v);           /* a knob of the set that tm_swap brings in */
void tm_swap(tm_engine *e);                                /* the staged set lands on the next one, after a fill; at once when stopped */
void tm_bones(tm_engine *e);                               /* down to kick and sub now; the rest comes back one at a time */
void tm_keep(tm_engine *e, int voice, int bars);           /* a hand is working on this voice: it stays in so many bars */
void tm_bleed(tm_engine *e, int bars);                     /* or bleeds in over so many bars, a lane after another: top, space, middle, low, floor */
void tm_scrub(tm_engine *e, int bars);                     /* a hand pushes the crossing on, or pulls it back */
int tm_lane(int param);                                    /* the lane a knob crosses in, 0 (top) .. 4 (floor) */
void tm_mute(tm_engine *e, uint32_t mask);                 /* a bit a voice: silent until the bit is gone */
void tm_run(tm_engine *e, int on);                         /* stop and start the clock */
void tm_hand(tm_engine *e);                                /* a hand on a knob: the itch drains, and nothing else answers */
void tm_touch(tm_engine *e);                               /* a hand: the itch drains, new decisions, the arc restarts */
void tm_reseed(tm_engine *e, uint32_t seed);               /* new decisions from here on; what sounds, stays */
void tm_call(tm_engine *e, int which);                     /* a CALL at the next bar (TM_CALL_*) */
void tm_note(tm_engine *e, int note);                      /* a key: the bleep plays it, the arp stands on it */
void tm_agent(tm_engine *e, int agent, int voice);         /* TM_A_* on TM_V_* (voice < 0: the agent's own) */
int tm_poll(tm_engine *e, tm_event *out);                  /* 1: an event was taken from the ring */
int tm_cell_note(int cell);                                /* MIDI note of a plate cell */
uint32_t tm_cells_alive(const tm_engine *e);               /* bit per cell with life left */
float tm_arc_pos(const tm_engine *e);                      /* 0 at the touch, 1 where the itch is whole */
const char *tm_sec_name(int sec);                         /* "FOUNDATION" ... "RELEASE" */
const char *tm_par_name(int param);                       /* "depth" ... "kick.tune" ... (0 past the end) */
float tm_tick_off(const tm_engine *e);                     /* how far the tick is off the grid, in 16ths, 0..1 */

#endif
