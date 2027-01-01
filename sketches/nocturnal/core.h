/* SPDX-License-Identifier: MPL-2.0 */
/* NOCTURNAL ACCUMULATOR, for the FM-1: layers arrive and stay. After lf1m's float-av piece of that name
 * (compositions/nocturnal_accumulator_v1.py), whose patterns, pitches and order these are; there it lasts 56 seconds, here it goes on.
 *   LAYERS   ten, each with a fixed pattern that never changes by itself: insects, kick, sub, hats, wall, reach, tabla, dembow,
 *            soul, melody. The script's kick steps a beat at a time through [1,0,0,0], so it lands once a bar: kept.
 *   NIGHT    what brings them and takes them. First the script's order, then for ever: it fills up to CROWD, thins out one at
 *            a time, and fills again in another order. The kick, once it has come, stays: only a hand sends it away. One more stays through each thinning. The wall never
 *            stays long. Nothing cuts in: a layer comes up over FADE bars, from far off (dull, and more echo than itself).
 *   IN       a layer is the night's, or a hand put it there (HERE, AWAY): then the night leaves it alone.
 *   WANDER   one movement for each layer pushes any one of its values around where its dial stands; it starts as the script's slow
 *            random curves. The patterns stand still, the sounds in them drift.
 *   EVOLVE   over tens of minutes. A layer that has been away comes back a little different: its count, its pitch, its sound. And
 *            every CHAPTER something larger turns: the root all the notes stand on, how often the kick lands, the dark, the echo, the
 *            sub, how many layers there are. All of it is an offset round where the dials stand, never a walk away from them. What a
 *            hand holds is left alone.
 *   LOOPS    seven of the ten have a pattern of their own length (LOOP), so that they slide against each other and against the kick,
 *            which with the sub and the long notes keeps the bar. How many hits, turned how far, bunched into runs, the loop's first
 *            one louder, now and then one split into two to four, and SLIP, a slide of its own. (The dials are SINE WALL's idea; lf1m asked
 *            for them here.) EVOLVE hands out lengths as layers arrive, and changes one now and then.
 *   GUEST    now and then, once the night is well on, something from next door for a chapter or two: a far pipe being knocked, a drip, or
 *            a run of pips, in a loop that is not sixteen long. (The idea is SWEATBOX's; the sound is made here.)
 *   ECHO     one dark stereo echo at a quarter of the rate, a little blurrier each time round. Everything can be sent to it.
 *   VALUES   all that has a number is in SK_PAR (core.c). */
#ifndef CORE_H
#define CORE_H
#define NL 10                            /* layers */
#define NV 14                            /* values a layer has */
#define NG 16                            /* values of the whole */
#define NQ 6                             /* and those of a layer's loop */
#define NQL 7                            /* the layers that have one: not the kick, the sub, the soul */
#define NA_SEQ0 (NG + NL * NV)
#define SK_DEEP (NA_SEQ0 + NQL * NQ)
#include "sk.h"
#define SK_AUD_START(c) ((void)(c))
#define SK_AUD_ALONE(c, p) na_try((c), (p))   /* the renderer's audibility check: GUEST is tried with the guest there */
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define SK_TITLE "NOCTURNAL"
#define SK_ABOUT "Nocturnal Accumulator: ten layers with fixed patterns that arrive, stay, and drift off one at a time, for as long as it is left on; a white key brings one in or sends it away."
#define APP_SPLASH_RGB RGB(140, 80, 220)
#define APP_SETTINGS_AT 0xD2000u
#define SK_NK 4
#define NA_CTRL 64u                      /* a control tick, in samples */
#define NA_LINE 14336u                   /* the echo, a side: 1.3 s at 11025 Hz */
#define NA_AP 2u
#define NA_APN 512u
#define SK_MEM_FLOATS (2u * NA_LINE + 2u * NA_AP * NA_APN)

enum { G_TEMPO, G_DARK, G_ECHO, G_SWING, G_ETIME, G_EDAMP, G_EBLUR, G_DUCK, G_PACE, G_CROWD, G_FADE, G_FAR, G_NIGHT, G_EVOLVE, G_CHAPTER, G_GUEST };
enum { L_INSECTS, L_KICK, L_SUB, L_HATS, L_WALL, L_REACH, L_TABLA, L_DEMBOW, L_SOUL, L_MELODY };
enum { V_IN, V_LEVEL, V_SEND, V_A, V_B, V_C, V_D, V_E, V_F, V_G, V_AT, V_DEPTH, V_EVERY, V_SHAPE };
#define NA_P(l, v) (NG + (l) * NV + (v))
enum { Q_LOOP = NV, Q_TURN, Q_ACCENT, Q_RUN, Q_SPLIT, Q_SLIP };   /* a loop's own values, as kinds beside V_ */
#define NA_ROW(l) ((l) == L_INSECTS ? 0 : (l) < L_SOUL ? (l) - 2 : (l) - 3)
#define NA_Q(l, q) (NA_SEQ0 + NA_ROW(l) * NQ + (q) - NV)
int na_loops(int l);                     /* whether l has a loop of its own */
int na_layer(int p);                     /* whose value p is: -1 everybody's */
int na_kind(int p);                      /* and which of them: V_ or Q_, or -1 */
int na_hits(int l);                      /* the value that is how many hits are in l's loop, or -1 */
#define NA_TARGETS 9                     /* what a movement can push: LEVEL, SEND and the layer's own seven, in that order */
enum { IN_AWAY, IN_NIGHT, IN_HERE };
enum { SH_WANDER, SH_SINE, SH_TRI, SH_RAMP, SH_STEP, SH_RAND, SH_RISE, SH_FALL, NA_SHAPES };

/* a layer's own seven, V_A .. V_G */
enum { INS_TUNE = V_A, INS_LEN, INS_HITS, INS_FALL, INS_DUST, INS_DHITS, INS_WIDE };
enum { KIK_START = V_A, KIK_LEN, KIK_EVERY, KIK_REST, KIK_DROP, KIK_CLICK, KIK_DRIVE };   /* the dembow's too */
enum { SUB_CUT = V_A, SUB_RES, SUB_DRIVE, SUB_TUNE, SUB_STEP, SUB_GLIDE, SUB_PULL };
enum { HAT_TONE = V_A, HAT_LEN, HAT_OPEN, HAT_EVERY, HAT_PLAY, HAT_RING, HAT_WIDE };
enum { WAL_TUNE = V_A, WAL_LEN, WAL_DRIVE, WAL_HITS, WAL_METAL, WAL_MTONE, WAL_MLEN };
enum { REA_CUT = V_A, REA_LEN, REA_HITS, REA_GATE, REA_VOICES, REA_TUNE, REA_WIDE };
enum { TAB_TUNE = V_A, TAB_LEN, TAB_HITS, TAB_BEND, TAB_SKIN, TAB_NOTES, TAB_WIDE };
enum { SOU_ATT = V_A, SOU_FADE, SOU_EVERY, SOU_TUNE, SOU_WARM, SOU_PULL, SOU_WIDE };
enum { MEL_TONE = V_A, MEL_LEN, MEL_HITS, MEL_TUNE, MEL_SOFT, MEL_NOTES, MEL_EVERY };

/* the nights: sets of values to start from. 0 is the script */
#define NA_NIGHTS 6
extern const char *const NA_NIGHT[NA_NIGHTS];
int na_night(int n, int p);

int na_step(int p, int v, int e);        /* e detents from v: fine at small numbers, wider at large, held in the range */
int na_is_every(int p);
float na_place(int p, float v);          /* where v is on its dial, 0..1 */
float na_moved(int p, float v, float by);   /* v pushed by a part of its dial */
int na_target(int l, int i);             /* the i-th value a layer's movement can push: its place in SK_PAR */
float na_shape(int shape, uint32_t s16, uint32_t every, float part, uint32_t who);

void na_solo(sk_core *c, int layer);     /* hear one layer alone: 0 all, else 1 + which */
enum { NA_DROWN = 1, NA_THIN = 2, NA_SMEAR = 4 };
void na_hold(sk_core *c, int mask);      /* what is done to all of it while a key is held */

/* what a chapter turned, for the screen: c->news, since c->news_bar */
enum { NEWS_NONE, NEWS_ROOT, NEWS_KICK, NEWS_DARKER, NEWS_OPENER, NEWS_WETTER, NEWS_DRIER, NEWS_FEWER, NEWS_MORE, NEWS_SUB, NEWS_PIPE, NEWS_DRIP, NEWS_ALONE, NEWS_PIPS, NEWS_LOOP };
enum { GUEST_NONE, GUEST_PIPE, GUEST_DRIP, GUEST_PIPS };
float na_heard(const sk_core *c, int p); /* where p stands with what EVOLVE has done to it, before its movement */
void na_plain(sk_core *c, int p);        /* p back to its dial */
void na_fresh(sk_core *c);               /* all of them, and the root: another night starts as it is written */
void na_seed(sk_core *c, uint32_t seed); /* another course from here on */
void na_try(sk_core *c, int p);

/* The patterns, for the engine and for the screen alike: whether layer l is struck on 16th s (counted from the start), 0 no, 1 or 2 (louder,
 * or the open hat, or the stepped note). na_cells: a loop of it as cells of *unit 16ths each. na_where: which cell s is in, and which time round;
 * na_cell: what is in one */
int na_on(const float *val, int l, uint32_t s);
int na_cells(const float *val, int l, int *unit);
uint32_t na_where(const float *val, int l, uint32_t s, uint32_t *lap);
int na_cell(const float *val, int l, uint32_t i, uint32_t lap);
float na_loud(const float *val, int l, uint32_t i, uint32_t lap);   /* and how loud, 0..1, in a layer that has a loop */

typedef struct {
    uint32_t ph, n, n_click;
    float amp, e, d, f, fd, rest, click, cd, drive, out, last, tail;
} na_kick;
typedef struct { uint32_t ph, ph2, n, len; float hz, amp, d, pan, bend, bd, noise, nd, at, ak; } na_ping;

struct sk_core {
    uint32_t ph, inc, n32, ct, s16;      /* the clock: a phase over a 32nd; the 32nds; samples into this tick; the last 16th struck */
    uint32_t swing, pend;
    float beat_s;
    float val[SK_DEEP], base[SK_DEEP];   /* as it sounds, and where its dial stands */
    float mv[NL];
    uint8_t mv_on[NL];
    uint32_t nz;                         /* the noise */
    /* who is here */
    float here[NL], here_to[NL], here_d[NL];   /* 0 away .. 1 here; where it is going; a tick's step */
    float gain[NL], gain_t[NL];          /* what that comes to, with LEVEL and the solo */
    float far_k[NL], send[NL];
    p_op far_l[NL], far_r[NL];
    uint8_t solo;
    p_rng rng;
    uint32_t bar, since[NL];             /* the bar each came or went in */
    uint32_t next_bar;                   /* when the night does its next thing, and what: a layer and which way, or -1 */
    int8_t next_l, next_in, anchor, ebb;
    uint8_t stage, low;
    /* what EVOLVE has done */
    float evo[SK_DEEP], evo_t[SK_DEEP];  /* parts of the dial, now and where it glides to */
    float root;                          /* semitones, under every note */
    uint32_t evo_i, chap, chaps, news_bar;   /* the value looked at next; the bar of the next chapter; how many there were */
    uint8_t theme, news, news_l;         /* news_l: whose loop it was */
    p_rng erng;                          /* its own dice: EVOLVE at 0 leaves the tide's course as it was */
    uint8_t guest, guest_loop;
    float g_in, g_to, g_amp[4], g_d[4], g_bend, g_pan;
    uint32_t g_ph[4], g_inc[4], guest_n;
    p_op g_lp;
    struct { int32_t wait, gap; uint32_t s; float vel; uint8_t n; } due[NL];   /* the rest of a split hit */
    /* the layers */
    na_ping ins, tab[3], mel[3], sol[2];
    uint32_t tab_i, mel_i, sol_i;
    float dust, dust_d, dust_pan, dust_x;
    na_kick kik, dem;
    uint32_t sub_ph, sub_ph2;
    float sub_hz, sub_to, sub_k;
    p_svf_k sub_f;
    p_svf sub_s;
    float hat, hat_d, hat_pan, hat_out;
    p_svf_k hat_f;
    p_svf hat_s;
    uint32_t wal_ph, met_ph, wal_inc, met_inc;
    float wal, wal_d, met, met_d, wal_dr, wal_last;
    uint32_t rea_ph[5], rea_inc[5], rea_n;
    float rea, rea_d, rea_g, rea_v[5];
    p_svf_k rea_f;
    p_svf rea_sl, rea_sr;
    float mel_k, tune[NL];
    p_op mel_lp[2][2];
    float duck, duck_d;
    /* the echo */
    float *line[2], *ap[2][NA_AP];
    uint32_t ew, aw[NA_AP], eq;
    float etime, etime_t, ein[2], eout[2], estep[2], fb, fb_t, ret, ret_t, damp, blur;
    p_op e_lp[2], e_hp[2];
    /* the end */
    uint8_t hold;
    float lid, lid_t, thin, thin_t, smear;
    p_svf_k lid_k, thin_k;
    p_svf lid_s[2], thin_s[2];
    p_dc dc[2];
    /* for the screen and for measures; nothing here is heard */
    float env[NL], out[NL];              /* each layer's level as it is heard, held and falling; its last sample */
    uint32_t hits[NL];                   /* counts its strikes */
    int8_t note[NL];                     /* which of its pitches the last one was */
    float pan[NL];
};
#endif
