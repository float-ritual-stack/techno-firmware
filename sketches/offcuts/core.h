/* SPDX-License-Identifier: MPL-2.0 */
/* OFFCUTS, for the FM-1: parts cut out of the other toys (SINE WALL, SWEATBOX, PLATTER, GNOMON, WOE, NOCTURNAL, UNDERPASS) and
 * spliced to one clock, after lf1m, 2026-12-23: "like de9 closer to the edit - parts, what things could be combined / synced in
 * interesting ways", and "things that also cut / edit / minimize and not just add more and more and more".
 *   LANES     six: FLOOR, LOW, DUST, VOICE, METAL, AIR. A lane plays one CUT (parts/k_cuts.h) to one PHRASE (parts/k_phrase.h)
 *   HOW       each phrase can be turned, shortened, trimmed of its least hits, played every so many laps, tied to another lane
 *             (with it, in its gaps, after it), pushed down by the floor, opened by another lane's loudness
 *   HEAD      the line that reads the lanes: straight, slanted, a sine, torn. The floor is always read straight
 *   EDITOR    left alone, it makes one edit every few bars, says it first, and can be undone. How much plays breathes between
 *             LEAST and MOST lanes, so it takes away as often as it adds. It never takes the floor. What a hand has touched it
 *             leaves alone for 16 bars; one lane is the anchor, and stays as it is for some 40. It listens too: when what is in is
 *             hardly there it lifts it, and it never trims what plays little already
 *   BIG FOUR  CROWD, MELT, SINK, FAR: each moves several values at once and the floor too (or brings lanes in), so that it is heard
 *             whatever plays; each can wander by itself, on slow waves, the kick or the editor's cuts. After lf1m, 2026-12-23: "macro
 *             controls that control a few parramatrs at once - and then being able to like, have an envvelope or lfo or something
 *             modulate the values of those". At 0 and not wandering they change nothing, to the sample
 *   GROOVE    now and then, or when a hand asks, it all goes down to four: the kick, a sub, PLATTER's rumble under it (the bed, which is no
 *             lane) and short clicks. The rest leaves one at a time, that stays for a good while, and one at a time the rest comes back.
 *             After lf1m, 2026-12-23, of PLATTER: "hits the less is more spot quite a bit", and of this one: "drift into that like
 *             kick, sub, rumble and some clackity hats that just grooves for a bit before building back up"
 *   LESS      HOW FULL, on EDIT's second page. LESS: it starts with two or three lanes, no more than three are ever over the floor, and
 *             never two that sit in one place (DUST and AIR, VOICE and METAL): one goes when the other comes. What was away comes back
 *             whole, and the LOW is never long away. AS BEFORE: the starts and the editor as they were, to the sample. After lf1m,
 *             2026-12-25: "don't start every new scene with like all voices and audio spectrum occupied", "more thoughtful of like
 *             muting or fading out parts of a song"
 *   HANDOVER  a new cut does not start: the old one's hits go to it, a few more each bar */
#ifndef CORE_H
#define CORE_H
#include "sk.h"
#include "k_cuts.h"
#include "k_kick.h"
#include "k_phrase.h"
#include "k_room.h"

#define SK_TITLE "OFFCUTS"
#define SK_ABOUT "Parts cut from the other toys, spliced to one clock. Six lanes, a head you can bend, and an editor that takes away as often as it adds."
#define APP_SPLASH_RGB RGB(255, 150, 50)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 240u)      /* the tape is as tall as the screen */
#define APP_SETTINGS_AT 0xCE000u
#define SK_NK 4
#define SK_MEM_FLOATS (KR_SPACE_FLOATS + KR_LOW_FLOATS)
#define OC_LANES KL_N

enum { G_CROWD, G_MELT, G_SINK, G_FAR,   /* the big four: each moves several things, the floor too, so that it is heard whatever is in */
       G_MOVE, G_MBARS = G_MOVE + 4, G_MSHAPE, G_APART,   /* how far each of them wanders by itself; in how many bars, how, and how unalike */
       G_BEND, G_FILT, G_TEMPO, G_KEY, G_SWING, G_DIRT, G_ECHO, G_ETIME, G_AGAIN, G_ETONE, G_ROOM, G_RTIME, G_RTONE, G_HEAD, G_STUT, G_REPT,
       G_OFTEN, G_LEAST, G_MOST, G_NERVE, G_FADE, G_FULL,
       X_KNOCK, X_BODY, X_DIRT, X_TAIL,  /* the kick's, over the eight its lane has (kick.h): four that turn several, */
       X_BEND, X_CLICKMS, X_GLUE, X_SQUARE, X_FOLD, X_GROWL, X_SKIN, X_DARK, X_SHUT, X_NOISE, X_SHAPE, X_VARY,   /* its own, */
       X_RUMBLE, X_RTONE, X_RGRIT, X_RBACK,   /* and the rumble under it */
       G_N, X_FIRST = X_KNOCK, X_N = G_N - X_FIRST };
enum { L_CUT, L_PHRASE, L_LEVEL, L_SEND, L_ROOM, L_TURN, L_LOOP, L_HITS, L_EVERY, L_SPLIT, L_LOOSE, L_ACCENT, L_TIE, L_TO, L_OPENS, L_PUSH,
       L_DAT, L_DEPTH, L_DBARS, L_DSHAPE, L_V, L_N = L_V + K_PROPS };
#define OC_NV (G_N + OC_LANES * L_N)
#define OC_ID(lane, p) (G_N + (lane) * L_N + (p))

#define KB_N 17
#define OC_WHOLE 17                      /* LOOP: as long as the pattern is */
enum { T_FREE, T_WITH, T_GAPS, T_AFTER, T_NTIE };
enum { H_STRAIGHT, H_SLANT, H_SINE, H_TEAR, H_NHEAD };
enum { D_SINE, D_RAMP, D_STEPS, D_WALK, D_NSHAPE, D_KICK = D_NSHAPE, D_CUTS, D_NMOVE };   /* the last two only for the big four */
enum { MV_EIGHTH = 1, MV_SIXTEENTH = 2, MV_BACK = 4, MV_UNDER = 8, MV_ONLY = 16 };   /* held keys */

typedef struct {                         /* all that a reel is, and all that undo brings back */
    int16_t v[OC_NV];
    uint32_t add[OC_LANES], cut[OC_LANES];
    uint32_t in;                         /* bit: the lane is in */
    uint32_t home;                       /* bit: the lane is what this reel is: the editor takes it out less, and brings it back next */
    float base[KB_N];                    /* where the kick's own dials stand without its big four (kick.h) */
} oc_state;

enum { E_NONE, E_OUT, E_IN, E_TRIM, E_BACK, E_SOUND, E_PHRASE, E_TIE, E_UNTIE, E_TURN, E_SHORT, E_LONG, E_HEAD, E_SWAP, E_NKIND };
typedef struct { uint8_t op, lane; int16_t arg; } oc_edit;   /* E_SWAP: lane goes, lane arg comes, on the same one */

typedef struct { int32_t wait; float vel, hz, len; uint8_t deck, col, slide, accent, on; } oc_due;
#define OC_NDUE 12
typedef struct {
    k_state s;
    float v[K_PROPS], g;                 /* its props as they are now; its level */
    float amp;                           /* 1; to 0 when the deck is wanted for another cut */
    uint8_t cut, phrase;                 /* in all the cuts, in all the phrases */
} oc_deck;
typedef struct {
    oc_deck deck[2];
    uint8_t on, wait_cut;                /* the deck in hand; one is waiting to be laid (1 + its number) */
    float xf, xf_by;                     /* how much of the handover is done, 0..1, and by how much a 16th */
    float here, here_to, here_by;        /* how much of it is in */
    oc_due due[OC_NDUE];
    float heard;                         /* the loudness of the last few seconds: what the editor listens to */
    float lev, peak, gain, drift, last;  /* how loud it is now, 0..1; of the last tick; the smoothed gain; where the drift is */
    float glow[16];                      /* the same, by the column of its tape it was read from: the screen's */
    uint32_t n, swaps, col;
    int32_t hand;                        /* 16ths a hand still has it for */
    int32_t since;                       /* 16ths since it last came or went */
    uint32_t at;                         /* the 16th of its tape the head is on, and how much of one it is late */
    float late;
} oc_lane;

enum { GR_NONE, GR_DOWN, GR_STAY, GR_UP };   /* the groove: on the way there, there, on the way back */

#define OC_UNDO 8
struct sk_core {
    oc_state st;
    oc_lane lane[OC_LANES];
    k_space sp;
    k_lowroom low;
    struct { kx_kick k; kx_vals v; float x[X_N]; } kick[2];   /* the floor's two decks: this instead of the kit's KICK */
    /* the clock */
    float next, step_n;                  /* samples until the next 16th; in one */
    uint32_t g16, pos;                   /* 16ths since the start; samples of the block given out */
    uint8_t fresh, stopped;
    float lb[K_TICK], rb[K_TICK], tl[K_TICK], tr[K_TICK], fb[K_TICK], wet[K_TICK], ein[K_TICK], rin[K_TICK], ml[K_TICK], mr[K_TICK], sr[K_TICK];
    float duck, wet_on;
    /* the master */
    p_svf_k lid_k;
    p_svf lid[2];
    float lid_hz, env, glue, eout, rout, under;
    p_svf_k thin_k;
    p_svf thin[2];
    float thin_by;                       /* FILTER to the left: how far, 0..1 */
    p_dc dc[2];
    /* the big four as they are now, -1..1: where they were put, and how far they have wandered */
    float beat[2];                       /* CROWD and MELT as the hits hear them: they change on a one, so that nothing slides */
    float mac[4], cuts;                  /* cuts: 1 at each of the editor's, and down from there */
    int32_t mhand[4];                    /* 16ths until one a hand has turned wanders again */
    p_svf_k floor_k;
    p_svf floor_f;
    float floor_by;
    /* moves */
    uint32_t mv, mv_at;
    uint8_t solo;                        /* MV_ONLY: the lane that stays with the floor */
    /* the editor */
    uint8_t ed_on, ed_now;
    uint8_t smears;                      /* a hand has picked one of SMEAR's hats, or the reel has one: the editor may find them too */
    uint32_t anchor, anchor_to, ed_n, ed_bar, seed;   /* the lane that stays, until which bar; edits so far; the bar of the next */
    oc_edit did, will;
    uint32_t did_n;                      /* counts edits, a hand's undo too: what the screen looks at */
    uint8_t gr, gr_hand;                 /* the groove; a hand sent it there, and a hand lets it go */
    uint32_t gr_went, gr_to;             /* the lanes that left for it; the bar it lasts to, or the next begins at */
    float bed, bed_v[K_PROPS];           /* how much of the rumble under it is in, 0..1; its props */
    float rum;                           /* how much of it the kick's own RUMBLE asks for: there is one rumble, never two */
    kv_rumble bed_s;
    float tide;                          /* how much it wants in now, 0..1 */
    oc_state undo[OC_UNDO];
    uint32_t undo_n, undo_i;
    float lfo;                           /* a slow lean, -1..1 */
};

extern const k_prop OC_GLOBAL[G_N], OC_LANE[L_V];
extern const char *const OC_LANE_NAME[OC_LANES];
#define OC_REELS 9
extern const char *const OC_REEL[OC_REELS];

const k_prop *oc_prop(const sk_core *c, int id);         /* what value id is; a cut's own props change with the cut */
const char *oc_word(const sk_core *c, int id, int v);    /* v in words, where it is one of a few. Or 0 */
int oc_range(const sk_core *c, int id, int hi);          /* its two ends, as they are now */
void oc_set(sk_core *c, int id, int v);                  /* a hand's. The lane is left alone by the editor for a while */
void oc_reel(oc_state *s, int reel, int full);           /* factory reel, written out; full: as it was before there was less */
void oc_load(sk_core *c, const oc_state *s);             /* handed over, in a bar; can be undone */
void oc_in(sk_core *c, int lane, int in);                /* put in or taken out, now */
void oc_step(sk_core *c, int lane, int step);            /* a hand on one 16th of its phrase: out if it is there, in if it is not */
void oc_audition(sk_core *c, int lane);                  /* struck once, now */
void oc_move(sk_core *c, uint32_t mv);
void oc_editor(sk_core *c, int on);
void oc_edit_now(sk_core *c);
void oc_groove(sk_core *c, int on);                      /* down to the groove, or build it up again */
static inline int oc_grooves(const sk_core *c) { return c->gr == GR_DOWN || c->gr == GR_STAY; }
int oc_undo(sk_core *c);
void oc_stop(sk_core *c, int stop);
int oc_shows(const sk_core *c, int lane, int step, k_read_t *o);   /* its tape, this bar: 0 nothing, 1 a hit, 2 one that is trimmed away */
int oc_fits(int cut, int phrase);
int oc_low_rumbles(const sk_core *c);    /* the LOW that plays is a rumble itself: then the kick has none of its own */
int oc_is_long(int cut);                 /* held rather than struck: it has no hits to thin, tie or loop */
void oc_copy(oc_state *to, const oc_state *from);
static inline int oc_cut_of(const sk_core *c, int lane) { return k_cut_first(lane) + c->st.v[OC_ID(lane, L_CUT)]; }
static inline int oc_phrase_of(const sk_core *c, int lane) { return k_phrase_first(lane) + c->st.v[OC_ID(lane, L_PHRASE)]; }
#endif
