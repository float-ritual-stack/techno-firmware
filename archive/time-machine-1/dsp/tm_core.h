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
#define TM_SPACE_FLOATS 37500u   /* what tm_space wants at 44.1 kHz (36979), and some room: 146 KiB of floats (delay, cavern, rumble, MATTER's string and GHOST's echo) */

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
 * FILTER (low, band, high, notch); the chord (MATTER on the screen) by its kind (TM_MK_*, below); the bleep RES GRIT SWEEP
 * NOISE; the hats GRIT WIDTH OPEN AIR; the tick RATIO INDEX PAN CHIRP. Their names in tm_par_name stay chord.hollow,
 * chord.metal, chord.swell and chord.bite whatever the kind makes of them */

/* MATTER: the chord voice is eight kinds of synthesis for the middle, KIND's eight places (the other voices have four).
 * Each kind's own four (SOUND), in order: GHOST impulse feedback diffusion darkness (a dark impulse never heard dry: its
 * own echo, 3/16 on the one clock, is the sound); INTERFERENCE separation partials drift pressure (sines a few Hz apart:
 * the beating is the pulse); RESONATOR material excitation damping tuning (clicks and bursts into four tuned resonators);
 * MUTANT FM ratio index feedback envelope; STRING pluck damp drone buzz (Karplus-Strong over a drone on the sub's root);
 * FORMANT vowel throat morph articulation; EROSION age instability emergence erosion; VOID nothing at all */
enum { TM_MK_GHOST, TM_MK_INTERF, TM_MK_RESON, TM_MK_FM, TM_MK_STRING, TM_MK_FORMANT, TM_MK_EROSION, TM_MK_VOID, TM_MK_N };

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
    TM_P_WET,                /* the echo and the cavern against the dry sum: 0 dry, 0.5 as it is, 1 two and a half times */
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
    TM_P_GRAVITY,            /* the tilt (a macro, as DEPTH and HEAT are): over the middle heavier (rumble, the sub's body, less top, the
                                master low-pass a little shut), under it lighter. The middle: nothing */
    TM_P_PATIENCE,           /* LOW BLOW's world: over the middle the arranger never escalates (no PEAK, no RELEASE, no pad's bed), the
                                groove holds (no half time, rarer dropped beats, the sub stays home, the CALLs and the temper come far
                                later) and the top moves in stereo. 0: the machine as built. A vibe sets it; no page shows it */
    TM_NPARAM
};

enum {
    TM_EV_KICK = 1,          /* a = velocity 0..127, b = step in bar */
    TM_EV_SUB,               /* a = MIDI note */
    TM_EV_SEED,              /* a = cell: a new note planted */
    TM_EV_ECHO,              /* a = cell, b = source cell: an octave or fifth answers */
    TM_EV_MUTATE,            /* a = cell, b = source cell: a note moves to its neighbour */
    TM_EV_FADE,              /* a = cell: the sweep let it go */
    TM_EV_DROP,              /* a = bars without kick (b = 0: a break; b = 2: the dark, after the itch gave up); a = 0, b = 1: a hand
                                holds the kick out (tm_drop) for as long as it likes, and TM_EV_WALL with a = 7 is its return */
    TM_EV_TOUCH,             /* a hand was here: the itch drains, new decisions */
    TM_EV_PHASE,             /* a = TM_PH_* the arc is in now; b = 1 the itch gave up by itself (and goes dark), 2 so under PATIENCE (no dark) */
    TM_EV_CALL,              /* a = TM_CALL_*, b = 1 it starts, 0 it is over */
    TM_EV_CHORD,             /* a = the chord's lowest MIDI note */
    TM_EV_BLEEP,             /* a = MIDI note, b = 1 it is the itch's honk */
    TM_EV_TICK,              /* a = 1 the tick came in, 0 it left; b = 1 it runs off the grid */
    TM_EV_AGENT,             /* a = TM_A_*, b = TM_V_* */
    TM_EV_WALL,              /* THE WALL: a = 0 after a break, 1 woken by hands, 2 relief from the itch, 3 back from the dark, 4 after a CALL, 5 a staged set landed, 6 it came back from a fit (b = 1: quietly, no crash),
                                7 the kick a hand held out is back (b = 1: under two bars, it is simply there again; b = 2: from two, a wall that rose with the bars and no crash; b = 0: from four, a crash and THE WALL) */
    TM_EV_CAST,              /* the arranger: a = TM_V_* comes in (b = 1) or steps out (b = 0); a = TM_NV: down to the bones */
    TM_EV_FIT,               /* it lost its temper: a = how often now, b = the tender bars that follow the bar of nothing */
    TM_EV_SEC,               /* the arranger's section: a = TM_SEC_*, b = its bars */
    TM_EV_MUT,               /* tm_mutate: a = TM_V_* whose stored pattern changed, b = the step or the cell (TM_EV_MUTATE is the plate's) */
    TM_EV_ANCHOR,            /* tm_anchor: b = 1 it landed on the one (a = the knobs that took their weather for their own); b = 0 refused, a set is coming in */
    TM_EV_KEY,               /* tm_play: a = TM_V_* a key played, b = its MIDI note (0: the voice is muted, or MATTER is on VOID: nothing sounded) */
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
typedef struct {                         /* the hats' band, as one strike runs through it (the hats have one, the unz another):
                                            the high-pass's and the low-pass's integrators, the fizz's split, GRIT's held sample,
                                            the band's level and the hold's phase; WIDTH's last 32 samples; GRIT's comb */
    float s1, s2, l1, l2, tl, gx, glv, gph, q1, q2;
    float dl[32], cb[64];
} tm_hband;

typedef struct {                         /* MATTER: what the kind sounding keeps (one kind at a time: a turn of KIND empties it) */
    int kind;
    uint32_t ph[6], inc[6];              /* oscillators, by kind */
    float fi[2];                         /* MUTANT FM: its two carriers' steps before the pitch envelope */
    float hz[4];                         /* the notes struck, in Hz (TUNE in them) */
    float y[4];                          /* feedback memories */
    float lv[2], pk[2], up[2], ad[2];    /* two layers (0: the chord or a key; 1: the stab): level, peak, rise a sample, fall a sample */
    int st[2];                           /* 0: rising, 1: falling */
    float ev[2], ed[2];                  /* their fast envelopes: the index and the pitch, the vowel's way */
    float lo[4], band[4], f[4], q[4], g[4];      /* four state-variable filters (the bank, the formants), their corners, dampings, gains */
    float tk, tlp, lvl;                  /* TONE's one-pole (its step and its state); LEVEL, live */
    float a, b, c, d, len;               /* its four (SOUND) and ENV (seconds) as the kind reads them, live */
    float w[3], w_to[3];                 /* three slow walks (-1..1): drift, ratio, instability */
    float gate, gate_to;                 /* EROSION's dropouts */
    int gate_n;
    float x[6];                          /* the kind's own memories: loop filters, the hold, the closure */
    float exa, exd, exk;                 /* an excitation (a burst, a pluck, a consonant): amplitude, fall, its low-pass */
    int exc;                             /* its samples left */
    float sd[2], sg[2], sk;              /* STRING: the string's and the drone's periods (samples), their loop gains; the loop's low-pass */
    float fb, dk, dg, gin, gout;         /* GHOST: the loop's feedback, darkness, diffusion; half rate in and out */
    uint32_t z, talk, talk_inc;          /* its own noise; FORMANT's mouth, an 8th a turn */
} tm_matter;

/* the weather: what moves a knob that no hand is on. Three slow walks, the arranger's tension and the three macros
 * (DEPTH, HEAT, GRAVITY) are the sources; tm_wx_row lists what each reaches and how far */
enum { TM_HC_ALWAYS, TM_HC_FIRST, TM_HC_SECOND, TM_HC_FILL, TM_HC_NOTPREV };    /* every bar; the first of two; the second; a fourth bar; not after the step before */
enum { TM_BRK_NONE, TM_BRK_LEAD, TM_BRK_LAST, TM_BRK_MID };      /* the break before a peak (THE WALL lands with it); a peak's last (the release
                                                                    follows, no wall); one in the middle (THE WALL) */
enum { TM_WX_W17, TM_WX_W29, TM_WX_W43, TM_WX_TENS, TM_WX_DEPTH, TM_WX_HEAT, TM_WX_GRAVITY, TM_WX_DUCK, TM_WX_SCR, TM_WX_NSRC };
#define TM_WX_NSLOT 48       /* knobs that have a row (44 today; `build/checks weather` fails when a row finds no slot) */
#define TM_WX_NROW 96        /* rows of the table at the most (the core refuses to build past it) */
#define TM_ROOM 0.935f       /* the sum makes room before the ceiling: the top that is there in most bars now and the pad that
                                came forward were a third of a dB of the whole (-7.15 dBFS against -7.48, six seeds of forty
                                minutes), and the machine is not to be louder for them. drive_now carries it: a meter of the
                                drive divides it out again */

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
    int k_hand;                          /* bars a hand is still on the kick (its knobs, BEAT): nothing takes the floor away */
    uint8_t k_held;                      /* this bar: the kick is a hand's (k_hand, or every other voice muted) */
    uint8_t re_new;                      /* a new seed: on the next bar the hats, the stab's loops and the motif are made anew */
    float thr, thr2, thr_ri, d_hpk;      /* SPACE 2's throw (a turn sends everything into the echo for a beat, the loop held up longer), its rise a sample, and the loop's high-pass */
    uint8_t thr_up;                      /* the throw is rising (tm_turned) */
    float cast_g[TM_NV], ar_to[TM_NV], ar_inc[TM_NV];   /* each voice's level from the arranger, where it is going, and how fast */
    float rage, grudge;                  /* grudge: hands lately; it loses it sooner for them, minutes after */
    int fits, ten, hush, hunger, k_bar, back;  /* fits so far; tender bars left; this bar is nothing; bars without a kick; kicks this bar */
    uint16_t eco, rot, k_live;           /* the kick's children; the steps that rotted; the kick's bar as it is played */
    uint32_t x_gen;                      /* counts the sets that have landed, cut or bled, and the anchors */
    /* the weather (docs/SWING.md, stage 2): a layer of offsets under the knobs. It never writes par[]: a knob with a row
     * in WX[] has a slot, the slot keeps its three shares (the walks', the tension's, the macros'; knob units, after the
     * edge rule, slewed) and the knob's live value, and every reader of such a knob reads that (lv(), tm_live) */
    uint32_t wx_rng;                     /* the walks' own generator: no other draw moves for them */
    float wx[3], wx_at[3], wx_to[3];     /* W17, W29, W43, -1..1: as the offsets read them (rounded), where each stands this bar, where it goes */
    int16_t wx_left[3];                  /* bars left of each one's period */
    uint8_t wx_hold, wx_free;            /* FREEZE: the walks stand where they are; 1: no walk, no tension, no entrance moves a knob (the checks) */
    uint8_t anchor;                      /* tm_anchor waits for the one */
    uint8_t wx_n, wx_ix[TM_NPARAM];      /* slots in use; a knob's slot + 1 (0: it has no row, and its live value is par) */
    uint8_t wx_p[TM_WX_NSLOT], wx_f[TM_WX_NSLOT];    /* a slot's knob, and its flags */
    uint8_t wx_r0[TM_WX_NSLOT], wx_rn[TM_WX_NROW];  /* a slot's rows, in the table's order: its first + 1, and each row's next + 1
                                                       (0: no more). The control tick sums a slot at a time, with nothing on the stack */
    float wx_sw[TM_WX_NSLOT], wx_st[TM_WX_NSLOT], wx_sm[TM_WX_NSLOT];   /* its shares: walks, tension, macros */
    float wx_en[TM_WX_NSLOT];            /* and what an entrance adds (the echo before the voice, the hats thin and airy) */
    float wx_el[TM_WX_NSLOT];            /* elastic: 0 as a hand sets the knob, back to 1 over four seconds */
    float wx_lv[TM_WX_NSLOT];            /* the knob as it is read */
    float wx_eld;                        /* the elastic's step a control tick */
    float tens;                          /* the arranger's tension, 0..1: it rises through a development (+1/40 a bar) and more slowly in a
                                            peak; the break before a peak lifts it to 0.7 at least, a peak's last break spends it */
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
    int drop_start, drop_len;            /* bars, inside the 32-bar phrase; -1: none. The phrase's plan: only without the arranger */
    /* with the arranger a break is the section's own, planned from its age: bars of it left, its length, and what it is */
    uint8_t brk_n, brk_len, brk_kind, sec_brk;   /* sec_brk: this section has had its one break in the middle */
    uint8_t brk_pre;                     /* bars until a break in the middle begins (its two bars of build) */
    uint8_t sec_n;                       /* counts the sections */
    int16_t sec_len;                     /* the section's bars as it was planned */
    int8_t shape[TM_NV];                 /* 1: the voice is coming in as a shape (the echo first; the hats thin and airy), -1: leaving as one */
    float thin[TM_NV], g0[TM_NV];        /* how much of the shape is left, 0..1 (1 at an entrance's start, and at an exit's end);
                                            the fader where an exit began */
    float top_g, top_s;                  /* the clap's and the unz's own fader (they left the hats' cast): the section's part of it, which
                                            moves 6 dB a bar (up at once for THE WALL, shut in the dark), and the whole with the hats' mute and a CALL */
    float p_fol;                         /* the pad's fader without its floor: what its filter follows */
    uint8_t p_bare;                      /* SKELETON: no pad under the bones, until the next section */
    uint8_t hand_drop;                   /* tm_drop's level */
    uint16_t drop_steps;                 /* 16ths the hand has held the kick out (256 at the most), until the kick that returns has weighed them */
    uint32_t hit_n[TM_NV];               /* strikes of each voice, counted as the screen's kick, hats and claps are (the stab is the chord's) */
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
    float k_lvl, s_tune, s_harm, p_tune, p_tone, p_idx, p_att;
    float p_gate, p_gd, p_gdep;          /* the pad's gate: struck on every 8th, how fast it falls, how deep it cuts (ENV under the middle) */
    int p_kd;                            /* the pad's kind, for the audio loop */
    float s_fold;            /* the sub's TONE: how far it folds over as it comes back from the kick */

    /* kick */
    uint32_t k_ph;
    float k_amp, k_pe, k_ad, k_pd, k_f0, k_f1, k_att, k_drive;

    /* sub */
    uint32_t s_ph;
    float s_hz, s_hz_to;
    int s_note;
    float s_key_hz;                      /* a key's note on the sub (tm_play), held for s_key_n control ticks, then home by GLIDE */
    int s_key_n;
    float duck, duck_t, duck_d;

    /* the roll: one saw-like note a 16th, plucked through a low-pass */
    uint32_t r_ph, r_inc;
    float r_y, r_amp, r_ad, r_env, r_ed, r_lo, r_band, r_sweep, r_gain, s_keep;
    int quiet;                           /* this bar is kept empty (the intro, WHY STILL HERE) */

    /* the floor: the kick's click, the clap, the stab loop */
    uint32_t kz;
    float k_click, k_cd;                 /* the click, and how fast it dies (SNAP) */
    float p_drift, p_spr, s_body, s_glide, s_duck, s_drv, bl_nz;     /* the voices' own knobs as the audio reads them */
    /* the hats as the audio reads them (ctrl_tick): the band's zero-delay high-pass at TUNE (its coefficients, its damping by
     * AIR), TONE's tilt (the split's coefficient, the gains under and over it), GRIT's hold (a step a sample; 0 is clean) and
     * its crush (the step, and its inverse), WIDTH's side and lean, and the metal's six squares */
    float h_a1, h_a2, h_a3, h_k, h_b1, h_b2, h_b3, h_tc, h_gl, h_gh, h_gstep, h_crush, h_gfb, h_gcn, h_side, h_pan, h_c1, h_c2, h_c3, h_mg;
    uint32_t h_minc[6], h_gd;            /* and GRIT's comb: its length, by TUNE */
    float tk_base, tk_ex, tk_exd;        /* the tick's CHIRP: its pitch, how far above (or under) it starts, how fast it gets there */
    int p_ft;                            /* the pad's filter: low, band, high, notch */
    struct { int left, step; float gap, acc; } rat[4];     /* ratchets under way: kick, hats, stab, roll */
    /* the characters: what a voice's KIND set when it was last struck */
    int k_crush, s_kind, h_kind;
    float s_y, st_fb, st_res, st_drv, st_out, bl_fb, bl_glide, bl_finc;
    uint32_t s_wob, s_wob_inc, h_ph, h_phm, bl_trem, bl_trem_inc;
    float cl_amp, cl_ad, cl_lo, cl_band;
    int cl_n, cl_t, clap_on;
    uint32_t st_ph[2], st_inc[2];
    float st_y[2], st_amp, st_ad, st_env, st_ed, st_lo, st_band, st_cut, st_open;
    uint16_t st_mask;                    /* the loop that plays: its sixteen steps */
    uint8_t st_note[16];                 /* and the note each step has in this bar (the ring walks against the bar), for the screen */
    /* the stab keeps three loops, and a wall brings another of them back: a mask, and a ring of 5 or 7 cells read by the
     * 16th's count, so it walks against the sixteen. A cell (TM_ST_*): bits 0..2 its note in STAB_NOTE (0 and 1: the
     * sub's root), bits 3..4 none, an octave up, a fifth up, an octave down; bit 5 it sounds half the time; bit 6 softer */
    struct { uint16_t mask; uint8_t len, cell[7], home[7]; } st_loop[3];
    uint8_t st_cur, st_used[3];          /* the one that plays; walls since each last played */
    uint16_t st_soft, st_half;           /* this bar: steps whose cell is the softer one; steps whose cell rests this time round */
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

    /* middle: MATTER (the chord voice), struck by the machine's chord, a key and the stab loop */
    uint32_t c_inc[4];                   /* the notes last struck, as steps a sample (the screen, the checks) */
    tm_matter mt;
    int bars_to_chord, chord_step, chord_again, chord_root;

    /* top */
    tm_bleep bl;
    int blip_step[2], blip_note[2];      /* this bar's bleeps: the 16th each falls on (-1: none) and its MIDI note */
    int touch_blip, touched;             /* a touch is answered: a bleep on the next step, a note at the next bar */
    uint32_t hat_mask, hat_open, hat_erode;   /* this bar's hats (bit per 16th), the open ones, the steps the itch took */
    /* the hats' pattern is kept: a threshold a step (it sounds while the bar's odds for the step are over it, so steps come
     * and go in the same order as the density moves) and a condition (TM_HC_*). Made for a section (a 32-bar phrase without
     * the arranger), and one of them, or one of the unz's four, is drawn again on every 8-bar line */
    uint8_t h_th[16], h_cond[16];
    uint8_t h_made, h_new;               /* the section it was made for; what the last 8-bar line drew again (0..15 a step, 16..19 an unz
                                            threshold, 20 all of it) */
    uint16_t h_pat, h_set;               /* this bar: steps whose threshold is under the odds, and those whose condition holds too */
    uint16_t h_dust;                     /* this bar: steps a key's dust added */
    uint8_t h_bar, h_flag;               /* this bar: its place in four; 1 the hats play, 2 a build's last bar (all sixteen), 4 the 14th is open */
    float h_odd[3];                      /* this bar's odds: the off-beat 8ths, the 16th after each, the other 16ths */
    uint8_t k_half, k_drop, k_beat;      /* the kick's eight bars, decided on their line: half time; which bars lose a beat (a bit a bar); which beat */
    float h_amp, h_ad, h_nz;
    float h_oamp, h_oad;                 /* the open envelope: OPEN's off-beats, the 14th's lid, a key; the closed hits do not choke it */
    tm_hband hb, zb;                     /* the band the hats ring through, and the one the unz does: every hats knob is the unz's too */
    float h_lean, h_msq;                 /* this hit's lean (-1 or 1); the metal's last sum (it is heard as its edges) */
    uint32_t h_mph[6];                   /* the metal's six squares */
    int h_key;                           /* a key struck the hats (tm_play): the metal's two oscillators on its note, through the noise */
    uint32_t h_kinc, h_kincm;
    uint32_t unz_mask, zz, z_ph, z_phm;      /* unz: the off-beats it takes this bar (bit per 16th), its noise, its metal */
    float z_th[4], z_amp, z_ad, z_choke, z_nz, z_lean;     /* z_lean: PATIENCE leans each off-beat its own way */
    float z_fill;                        /* how much of UNZ the figure is given: all of it in a PEAK, at THE WALL and under a hand; else by the
                                            tension, read on a bar's line and only while the fader (top_s) stands where the section holds it */
    int z_kind;
    tm_ping tk, bell;
    int tk_on, tk_free, tk_step;         /* the tick sounds this phrase; it runs on its own clock; its 16th */
    float tk_acc, tk_len, tk_drift;      /* tk_drift: samples the tick has slid against the grid */
    tm_swell sw[2];
    float sw_g;                          /* the swells' own level: a CALL's voice is not the chord's, and the cast does not reach it */

    /* space: lent memory (tm_space); without it the beds are dry */
    tm_line dl, dr;                      /* the ping-pong delay, 3/16 a side */
    tm_line rv[4], ap[2];                /* the cavern: four lines in a loop behind two all-passes */
    tm_line rm[2];                       /* the rumble: two short lines under the kick */
    tm_line cb[2];                       /* MATTER's STRING: the string and the drone, at the full rate */
    tm_line gd, ga[2];                   /* MATTER's GHOST: its echo (3/16 at half rate, fitted with the delay) and two all-passes in its loop */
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
    uint32_t hat_n, clap_n;              /* hats (the unz too) and claps that sounded so far: the screen shimmers and flips on them */
    /* SCRUNCH: set at each 16th from the knobs; the fold's gain and level, the crush's hold, the squelch */
    int sq_on, sq_n, sq_cnt;
    float sq_g, sq_out, sq_hold, sq_env, sq_dec, sq_gb, sq_k, sq_q, sq_lp, sq_bp;
    float sq_dr, sq_m;                   /* SCRUNCH's drive before the fold, and how much of the fold is heard */
    /* PATIENCE's groove (LOW BLOW): the variation lives inside the few things that play. Five slow walks (-1..1) from their
       own rng, stepped on bar lines (no draw of the machine's moves for them): the pocket, the kick's length, the sub's
       swell after it, the off-beat's length and the roll's. Read only while PATIENCE is over 0 */
    uint8_t pat_on;                      /* PATIENCE at the middle or over it, latched on a bar's line (the arranger reads this) */
    uint32_t gv_rng, gv_nz;              /* the walks' draws; the side's noise */
    float gv_w[5], gv_to[5];             /* where each walk is, and where it goes */
    float gv_sw, gv_swn;                 /* the pocket (added to SWING): the next bar's, and the one this bar plays */
    float gv_acc[4];                     /* the off-beats' accents, a figure that changes a cell at a time */
    float gv_slp[2];                     /* the side: noise high-passed twice, as wide as the hats and the unz are loud */
    float gv_hc[2];                      /* and its two one-pole corners (the hats' corners as they were before their band, by TUNE and AIR) */
    float gv_sg;                         /* the sub's level against its swell: a slower swell is a little louder (1 without PATIENCE) */

#ifdef TM_HOST_TAPS
    float *tap[TM_NTAP];                 /* host only: mono stems of the block being rendered */
    uint32_t hats;                       /* host only: hats played (they are too many for the event ring) */
    uint32_t ticks;                      /* host only: ticks that sounded (the tick in, not muted, its LEVEL up) */
    uint32_t k_itch[2];                  /* host only: kicks the itch took away, and kicks it held back a 16th */
    uint32_t bar_t, bar_c[6];            /* host only: the sample the bar began at, and hat_n, clap_n, ticks, k_itch[] and clangs as it began */
    uint32_t clangs;                     /* host only: clangs struck (the world's one-shot has no event: a bar it rings in jumps on no mark) */
    float *htap[2];                      /* host only: the hats' own dry stereo of the block (the unz, the clap and the sends not in it) */
    uint32_t *h_on, h_on_n, h_on_cap;    /* host only: the sample each hat was struck at (h_on_cap of them at the most) */
    uint8_t *h_onk;                      /* host only: and how (hat_play's open: 0 closed, 1 open, 2 an off-beat) */
    uint32_t bad_n;                      /* host only: times a guard (the pad's, the middle's) found its signal not finite and emptied the filters. Any is a bug: the checks want 0 */
#endif
} tm_engine;

void tm_init(tm_engine *e, float sample_rate, uint32_t seed);
void tm_space(tm_engine *e, float *mem, uint32_t n);        /* lend n zeroed floats (TM_SPACE_FLOATS) for the space */
void tm_render(tm_engine *e, float *l, float *r, int n);   /* overwrites l and r, any n */
/* the player's side; call them where tm_render is called (the audio interrupt), never beside it */
void tm_set(tm_engine *e, int param, float v);             /* TM_P_*, 0..1. A hand or MOTION: the knob's weather is gone at once and fades back in over four seconds */
void tm_turned(tm_engine *e, int param);                   /* a hand turned it (a detent, a throw): the kick's floor is the hand's 32 bars, SPACE 2
                                                              throws the echo, AGENTS move the plate. Never for MOTION, a crossing or a set */
float tm_live(const tm_engine *e, int param);              /* the knob as the engine reads it now: what the hand set and what the weather adds */
int tm_wx_row(int i, int *src, int *param, float *reach);  /* row i of the weather's table: TM_WX_*, TM_P_*, how far in knob units (0 past the end) */
void tm_wx_hold(tm_engine *e, int on);                     /* FREEZE: the three walks stand where they are. Not a knob, not saved */
void tm_mutate(tm_engine *e, int voice);                   /* now: one step changes in that voice's stored pattern (the hats' thresholds, the
                                                              chord's stab ring, the bleep's motif). Any other voice, or -1: the voice in
                                                              front in a PEAK, the hats elsewhere. Emits TM_EV_MUT. One way, and bounded */
void tm_drop(tm_engine *e, int on);                        /* a level, sent every block: while it is on the kick is out (16 bars at the most);
                                                              the sub, the roll and the unz go on. The return has weight by how long it was held */
int tm_anchor(tm_engine *e);                               /* on the next one every knob takes its walks' share for its own and the walks start again from 0.
                                                              0: refused, a set is coming in (TM_EV_ANCHOR says which) */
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
void tm_reseed(tm_engine *e, uint32_t seed);               /* new decisions from here on; on the next bar the hats, the stab's loops and the motif are new */
void tm_call(tm_engine *e, int which);                     /* a CALL at the next bar (TM_CALL_*) */
void tm_note(tm_engine *e, int note);                      /* a key on ARP: the bleep plays it, the arp stands on it */
void tm_play(tm_engine *e, int voice, int deg);            /* a key anywhere else: that voice plays the corridor's place DEG (0..15) from
                                                              the sub's root, now, and is in at once (key_in); TM_EV_KEY says what sounded */
int tm_key_note(const tm_engine *e, int deg);               /* the MIDI note a key's place is now (the bleep's register, A3 = 57 on A) */
void tm_agent(tm_engine *e, int agent, int voice);         /* TM_A_* on TM_V_* (voice < 0: the agent's own) */
int tm_poll(tm_engine *e, tm_event *out);                  /* 1: an event was taken from the ring */
int tm_cell_note(int cell);                                /* MIDI note of a plate cell */
int tm_kinds(int voice);                                   /* how many places its KIND has: 8 for the chord (MATTER, TM_MK_*), 4 for the others */
int tm_kind(const tm_engine *e, int voice);                /* the place its KIND is at, as the engine reads it */
uint32_t tm_cells_alive(const tm_engine *e);               /* bit per cell with life left */
float tm_arc_pos(const tm_engine *e);                      /* 0 at the touch, 1 where the itch is whole */
const char *tm_sec_name(int sec);                         /* "FOUNDATION" ... "RELEASE" */
const char *tm_par_name(int param);                       /* "depth" ... "kick.tune" ... (0 past the end) */
float tm_tick_off(const tm_engine *e);                     /* how far the tick is off the grid, in 16ths, 0..1 */

#endif
