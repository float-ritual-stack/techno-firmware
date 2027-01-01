/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT: one building, and every toy has a room in it. Nine SCENES, four TAKES in each, six sounds in a take; every sound has presets
 * of its own for its voice, its envelope, its LFO and its pattern. Four modes, which are states of one machine (modes.h).
 *
 * What a value is, in layers, each on top of the last:
 *   the take in hand   what a scene, a preset or a hand has put there. Only a person writes it
 *   weather            GENERATIVE: a sound leans toward a relative (another cut of its voice) and back; now and then one takes another's place
 *   the four dials     the scene's own (dials.h), 50: as the take is. They sway by themselves, or go round what a hand recorded
 *   its LFO            on the clock
 *   a held key         PERFORMANCE: gone when it is let go
 * Only the first is ever written, and only by a hand: the dial it moves, no other. Leaving GENERATIVE, the weather stands still on top of the take, so
 * nothing jumps; back there it goes on. OCT- takes it off. KEEP writes down what is heard (tests/take_test.c holds all of this to it).
 * The six sounds, the clock, the echo and the room are the kit's band (parts/k_play.h). */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 29
#define KB_LINE 1150u   /* the basement (k_tile.h) stays at its own size here: shorter lines, 30 KB of the pool left over */
#include "sk.h"
#ifdef TN_ROOMY
#define K_AHEAD                          /* (a caught loop has the patterns where they were: catch.h) */
#define K_DRUMS                          /* (METAL's place has drums too: k_drum.h. The FM-1 has no room for another voice) */
#define K_STEPS                          /* (a hand can draw on a pattern's steps: how hard, how high, which slide. k_phrase.h) */
#endif
#define K_SPECKS { 1900, 7, 240, 100, 60, 90, 0, 40 }   /* PLATTER's dust stands in front of a whole room here: an octave less of its top */
#include "k_play.h"
#include "k_kick.h"
#include "modes.h"

#define SK_AUD_ALONE(c, p) tn_try((c), (p))   /* the renderer's audibility check: FROM is heard at the second return, so there it is next; the mixer's own, in a scene that has one */
#define SK_TITLE "TENEMENT"
#define SK_ABOUT "Every toy under one roof: nine scenes, four takes each, presets on every sound, and four modes to live in them."
#define APP_SPLASH_RGB RGB(196, 214, 112)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* COFFEE TABLE fills all under the head */
#define APP_SETTINGS_AT 0xC0000u
#define SK_NK 4
#define SK_MEM_FLOATS (K_BAND_FLOATS + KB_TILE_FLOATS)

enum {
    P_BIG, P_BIG2, P_BIG3, P_BIG4,
    P_LEAN, P_OFTEN, P_FULL, P_ROAM,     /* the generative ones */
    P_SPACE, P_WEIGHT, P_DEPTH,          /* the mixer's */
    P_REACT,                             /* how much the sounds mind each other: what that is, is the scene's (reacts.h). 0: not at all */
    P_WANDER, P_LINGER,                  /* how far a pattern goes from home before it turns back, 0: it stays; and how long each idea stays (strays.h) */
    P_MINDS,                             /* how far off its other state is, that it goes to and comes home from. 0: there is none (turns.h) */
    P_TEMPO, P_KEY, P_SWING,             /* from here on they are the take's */
    P_ROOM, P_ECHO, P_LID, P_RING,
    P_LEVEL,                             /* six of them */
    P_JOBS = P_LEVEL + KL_N,             /* the mixer's fourth: how much each keeps to its own place (jobs.h). 0: not at all. (At the end: what was shared before it still counts right) */
    P_ALL
};
#define P_IS_LEVEL(p) ((p) >= P_LEVEL && (p) < P_LEVEL + KL_N)
typedef char tn_all_there[P_ALL == SK_DEEP ? 1 : -1];

typedef struct { int16_t attack, hold, fade, floor; } tn_env;        /* ms, ms, ms, %: 100 is none at all */
typedef struct { int16_t rate, depth, shape, to; } tn_lfo;
typedef struct {
    int16_t cut, phrase;
    int16_t v[K_PROPS];
    tn_env env;
    tn_lfo lfo;
    int16_t level, turn, loop, trim;     /* 70 is as it was made; 16ths; 16ths, 0 its own; %, and under 0 it gives back what the big dials take (tn_caught) */
    int16_t near, late, stuck;           /* a train (DEPARTURES): %, 100 is here; % of a 16th; 0 it moves, 1..6 on ever fewer letters */
    int16_t habit;                       /* TN_HABIT's: 0, as written */
    int16_t echo, room;                  /* its own share of each, %, more or less than it sends anyway: 0, as written; -100 none, 100 four times as much */
    uint32_t add, off;                   /* steps put in and taken out by hand */
#ifdef K_STEPS
    k_line line;                         /* and what a hand has drawn on them. It goes wherever add and off go: tn_steps_from, tn_steps_same, tn_steps_none */
#endif
} tn_sound;
typedef struct { tn_sound s[KL_N]; int16_t bpm, key, swing, room, echo, lid, ring, name, big[4], waits; } tn_take;   /* name: scene * 4 + take; big: where its four dials start; waits: bits, the sounds it has and doesn't play yet */

enum { ROW_PITCH, ROW_HIT, ROW_GLIDE };
#ifdef K_STEPS
typedef struct { uint8_t on; tn_sound seed, last; } tn_thrown;   /* a part of a sound that was thrown (throw.h): what it was before, and what the last throw made of it */
#define TN_THREW 8
int tn_line_can(int cut);                /* what can be drawn on the steps of a cut, besides how hard: 1 a pitch, 2 a slide */
#endif
/* the fields of a sound, for tn_do(O_FIELD) and the dials */
enum { F_V0, F_ATTACK = K_PROPS, F_HOLD, F_FADE, F_FLOOR, F_RATE, F_DEPTH, F_SHAPE, F_TO, F_LEVEL, F_TURN, F_LOOP, F_TRIM, F_NEAR, F_LATE, F_NAME, F_STUCK, F_HABIT, F_ECHO, F_ROOM, F_N };   /* F_NAME: which of the kit's names its pattern is */
enum { TO_TONE, TO_PUSH, TO_LENGTH, TO_LEVEL, TO_PITCH, TO_N };   /* what an LFO moves, as the takes have it; TO_N + a prop: that one of the voice's */
/* F_TO as a dial: the voice's own props in their order, then LEVEL. How many there are, and the name of one */
int tn_tos(int voice);
const char *tn_to_name(int voice, int at);
enum { SH_SINE, SH_FALLS, SH_RISES, SH_STEPS, SH_WANDERS, SH_SQUARE, SH_FLOODS, SH_N };
#define TN_RATES 14
extern const uint16_t TN_RATE[TN_RATES];  /* 16ths */

#define TN_SCENES 9
#define TN_STATION 8                     /* DEPARTURES: its sounds are trains, which leave slowly, and NOODLE's four dials are one train's */
#define TN_NAMES 18
#define TN_TAKES 4

extern const char *const TN_SCENE[TN_SCENES], *const TN_ABOUT[TN_SCENES];
extern const uint8_t TN_HUE[TN_SCENES][3];

/* what a big dial can pull at, -100..100 (more is further): the hits, the lengths, a lid, the distance; the drive, how the kick ducks the rest,
 * the swing, how long the struck things ring; the echo, everything going out of tune, semitones, the kick and the low; and four levels. Of trains: how many, how late, how near */
enum { A_CROWD, A_MELT, A_SINK, A_FAR, A_PUSH, A_PUMP, A_SWING, A_RING, A_ECHO, A_WARP, A_KEY, A_HEAVY, A_DUST, A_VOICE, A_METAL, A_AIR, A_TRAINS, A_LATE, A_NEAR, A_N };
typedef struct { const char *name, *lo, *hi, *say; int16_t to[2][A_N]; } tn_big;
extern const tn_big TN_BIG[TN_SCENES][4];
const char *tn_take_name(int name);
int tn_scene_bpm(int scene);

typedef struct { const char *name, *say; tn_env e; } tn_env_preset;
typedef struct { const char *name, *say; int16_t rate, depth, shape; } tn_lfo_preset;
#define TN_ENVS 8
#define TN_LFOS 9
extern const tn_env_preset TN_ENV[TN_ENVS];   /* 0..3 are short, 4..7 are long */
extern const tn_lfo_preset TN_LFO[TN_LFOS];

/* REACT: one dial, and every scene has its own thing for it to do */
enum { RE_GAPS, RE_SHAKES, RE_YIELDS, RE_WAITS };   /* struck sounds ring as long as they are left alone; the kick sets the pipes going; the dust makes room for the voice; drips grow while they wait */
typedef struct { uint8_t what; const char *name, *say; } tn_react;
extern const tn_react TN_REACT[TN_SCENES];

typedef struct { const char *name, *say; k_rule r; } tn_habit;
#define TN_HABITS 8
extern const tn_habit TN_HABIT[TN_HABITS];   /* habits.h */

#define TN_OWN 12                        /* presets of a person's own: voices, and as many envelopes and LFOs */
typedef struct { int16_t cut, v[K_PROPS]; } tn_voice;

/* a voice's presets are the kit's cuts of it, then these, then a person's own. A preset's number: a cut's, 100 + own, 200 + bend */
typedef struct { const char *name; tn_voice o; } tn_bend;
#define TN_BENDS 32
#define TN_FLOOR (TN_BENDS - 1)          /* WET FLOOR, which only DEPARTURES has */
extern const tn_bend TN_BEND[TN_BENDS];
#define TN_MANY (K_CUTS + TN_BENDS + TN_OWN)

#define TN_HOLDS 8                       /* what a key does while it is down */
extern const char *const TN_HOLD[TN_HOLDS], *const TN_HOLD_SAY[TN_HOLDS];

typedef struct {                         /* a sound's walk from its pattern and back */
    uint32_t add, cut, is;               /* what is put in and taken out just now; the pattern it is a walk from */
    uint8_t n, back, bars, from[4], to[4];   /* how many changes; on its way home; bars since the last; each: the 16th that goes, the one that comes, 99: none */
    float x, go[3];                      /* how far the sound leans with it, 0..1; which way: TONE, PUSH, LENGTH */
} tn_stray;
typedef struct { float x; uint8_t bars, to, full; } tn_turn;   /* how far to its other state it is, 0..1; bars it has been there, or home; where to, 1 away; that one is fuller, or thinner */

#define TN_CTL 128u                      /* samples between two looks at the values */

typedef struct { uint32_t step; uint8_t from, event, to; } tn_was;
#define TN_WAS 16

typedef struct {
    tn_sound got;                        /* a sound that came from another take: in the place of the take's own */
    uint8_t has, on, wants;              /* it has one; it plays; it goes out and comes back as something else */
    uint8_t since;                       /* lines since it came or went */
    uint8_t same;                        /* changes since it was another sound */
    int8_t dial;                         /* one of the scene's dials has it in, 1, or out, -1, for as long as it stands there */
    uint8_t kept;                        /* a hand brought it in: no dial takes it out */
    uint8_t held;                        /* the dials of its voice a hand has put where they are, a bit each: they do not lean */
    uint8_t rests;                       /* GENERATIVE: a hand put it out for now, so many bars ago, + 1; 0: no hand did */
#ifdef TN_ROOMY
    uint8_t down;                        /* it came in by itself, louder than what it replaced: held down by so many halves of a dB (comes_in, jobs.h). A preset a hand picks isn't */
#endif
    int16_t from;                        /* the take it came from */
    int16_t kin;                         /* the cut it leans toward, or -1: it leans by itself */
    float in, turn, lean, len;           /* how far in it is; its round of leaning, 0..1; how far it leans now, 0..1; that round, bars */
} tn_drift;

typedef struct {                         /* all of it at one moment, to come back to (stays.h) */
    tn_take hand;
    tn_drift d[KL_N];
    tn_stray stray[KL_N];
    uint32_t flood[KL_N], step, dice;    /* flood: how far each was in its round */
    float sway[4];
    tn_turn turn;
    int16_t p[4];
    uint8_t mute, anchor, less, rest, rounds, backs, lead, stay, led[KL_N], dry, turns, loops_of;
} tn_mark;
#define TN_MARKS 8                       /* how many of them BACK can go through */
#define TN_AGAIN 128u                    /* 16ths AGAIN goes round: 8 bars */

/* the looper (hands.h). TN_ROOMY: as much of it as a phone's page has room for; the FM-1 takes the rest */
#ifdef TN_ROOMY
#define HD_LOOPS 16                      /* the first eight, and as many again for when those are all in use (hd_free) */
#define HD_LAYERS 240                    /* (a caught loop can have thirty; a press has its layer + 1 in a byte) */
#define HD_PAGES 2048                    /* bars of dials, for all of them: 64 KB */
#define HD_TAPS 192                      /* presses of the held keys, for all of them */
#define HD_LOG 1024
#define HD_OUTS 96                       /* dials the loops move at once */
#define HD_SIGNS 512                     /* presets put in, for all of them; a caught loop (catch.h) has some thirty */
#else
#define HD_LOOPS 8
#define HD_LAYERS 40
#define HD_PAGES 192
#define HD_TAPS 96
#define HD_LOG 384
#define HD_SIGNS 40
#define HD_OUTS 40
#endif
#define HD_BARS 16
#define HD_PT 32                         /* points a bar */
#define HD_HANDS 6
#define HD_MAGIC 0x33444E48u             /* "HND3" */
enum { HD_BIG = KL_N, HD_KEY };          /* what a layer is about: a sound's dial (its F_), one of the big four, or a group of keys */
enum { HG_FLOOR, HG_STUT, HG_LID, HG_WASH, HG_BONES, HG_THROW, HG_N };   /* two that can't both be down are one layer: NO KICK 1, ONLY KICK 2; STUTTER 1, STUTTER 4 2 */
#ifdef TN_ROOMY
#define HG_MANY (HG_N + KL_N)            /* and in a caught loop: from HG_N on, a sound each, put out for as long as it is down */
#else
#define HG_MANY HG_N
#endif
enum { HC_STAY, HC_ORDER, HC_WANDER };
enum { HL_NEXT, HL_UNDER, HL_ONCE };     /* a loop is the one that goes round; or goes on under whichever that is; or comes once and leaves */
enum { HE_AMOUNT, HE_SHIFT, HE_SMOOTH, HE_LOCK, HE_REST };
enum { HO_PICK, HO_FIRE, HO_BARS, HO_WIPE, HO_KEEP, HO_GRAB, HO_LIFT, HO_BACK, HO_REST, HO_SIGN, HO_HOLE, HO_HOME, HO_CATCH, HO_LET };   /* what O_LOOP asks */
enum { HS_SPEED, HS_MUTATE, HS_REC, HS_CHAIN, HS_ROUNDS, HS_WAIT, HS_ERASE, HS_KIND, HS_OFTEN, HS_REST, HS_PIN, HS_SPEEDS, HS_SLIDE, HS_PULL, HS_CHANCE, HS_ROLL, HS_OLD, HS_PLAIN, HS_BURIED };   /* SPEEDS: all of them */
enum { SG_VOICE, SG_ENV, SG_LFO, SG_PHRASE, SG_MIX,   /* the four parts of a sound that have presets; and the rest of it, with whether it plays at all: only a caught loop has that (catch.h) */
#ifdef TN_ROOMY
       SG_N };
#define TN_LED(c) ((c)->hands.led)       /* bits: the sounds a caught loop has all of now. Nothing else moves by itself meanwhile */
#else
       SG_N = SG_MIX };
#define TN_LED(c) 0
#endif
enum { SL_CUT, SL_BEAT, SL_BAR, SL_ALL };             /* how a loop goes from one of them to the next */
typedef struct {
    uint8_t on, loop, lane, f, voice;    /* voice: the kind of sound it was played on */
    uint8_t lock, smooth, rest;          /* MUTATE leaves it alone; points to each side; it is switched off for now */
    int16_t amount, shift;               /* %, -100 (upside down) .. 150; points, later */
    uint16_t page[HD_BARS];              /* a bar of the pool, + 1; 0: nothing moves in it */
} hd_layer;
typedef struct { uint8_t layer, v, speed, spare; int16_t a, n; } hd_tap;   /* a press: its layer + 1 (0: none), which of the two keys; from point a of the band's time, n of them, when the loop went at this speed */
typedef struct { uint8_t bars, speed, mutate, kind, often, rest; } hd_loop;   /* speed: 0 1/4, 1 1/2, 2 1, 3 2; mutate: 0..100; often: a ONCE comes by itself every so many turns, 0: only when asked */
enum { HA_NONE, HA_HEARD, HA_HANDS };  /* what waits for a loop: what was heard (CATCH), or what the hands did (CATCH HANDS) */
enum { HR_BAR, HR_BEAT, HR_LOOP };      /* how much of a loop CHANCE asks about at a time */
typedef struct { uint8_t less, miss, roll, spare; uint16_t hole[HD_BARS]; } hd_nudge;   /* how a loop leaves room for the preset. All of it 0: it plays whole. less: 100 - AMOUNT; miss: 100 - CHANCE; roll: HR_; hole: the 16ths of each bar in which the preset plays, a bit each */
#ifdef K_STEPS
#define HD_SIGN_LINE k_line line;        /* (SG_PHRASE) */
#else
#define HD_SIGN_LINE
#endif
typedef struct { uint8_t on, lane, part, spare; int16_t at, cut, v[K_PROPS]; HD_SIGN_LINE } hd_sign;   /* a preset that was put in: its loop + 1 (0: none), its sound, which part of it, from which point of the loop on; and all its values, as they are kept in a tn_sound */
#ifdef TN_ROOMY
typedef struct { uint32_t bar[HD_BARS], late; uint16_t cut, on; } hd_from;   /* the 16th of the patterns that each bar of a caught loop began at. It was caught in the middle of one: the rest of that is from the round before, and began at late */
#endif
typedef struct {                         /* what is kept: a scene's loops */
    uint32_t magic;
    uint8_t cur, chain, rounds, wait, still, off, rows;   /* off: the sounds that were switched off then (an undo asks). rows (K_STEPS): kept since some takes have rows (scenes.h); loops from before go over their own scene's takes as those were */
    int8_t main;                         /* the loop that goes round, or -1. cur: the one that is open: that is seen, changed, recorded into */
    int16_t p[P_REACT];
    tn_take hand;
    hd_loop loop[HD_LOOPS];
    hd_layer layer[HD_LAYERS];
    hd_tap tap[HD_TAPS];
    int8_t pt[HD_PAGES][HD_PT];
    hd_sign sign[HD_SIGNS];
    uint8_t slide[HD_LOOPS];             /* SL_ */
    hd_nudge nudge[HD_LOOPS];            /* (what was kept before there was one reads as 0) */
#ifdef TN_ROOMY
    hd_from from[HD_LOOPS];
#endif
} hd_set;
typedef struct { uint32_t at; uint8_t lane, f, voice; float base, v; } hd_was;   /* the diary of the hands: at a point, a dial that stood at base was put at v */
typedef struct {
    hd_set s;
    uint8_t used[HD_PAGES];
    struct { uint8_t on, id, lane, f, over, fresh, round, wiped, knob; int16_t layer, gi, start, wrote; float v, base, last, still;
#ifdef TN_ROOMY
        float tug;                       /* how far a catch had it from where it stands when the hand came */
#endif
    } hand[HD_HANDS];   /* on: 1 there, 2 it moves; over: over a loop, or into one */
    struct { uint8_t used, on, lane, f; float now, to, had; int16_t of; } out[HD_OUTS];   /* how far each dial is moved, of its whole way. on: 1 by loops, 2 by one that came ONCE, 3 by a hand (who.h). had, of: what it was when a hand took that dial over in a solo, and where the dial itself stood: for a step back */
    struct { uint32_t begun; uint8_t on, fire, was; float at, kept_to, off; } play[HD_LOOPS];   /* begun: the 16th it began at; at: the point its dials are at; off: how much of it is left out now, 0 none .. 1 all (hd_room); was: it was to be heard a moment ago */
    struct { uint8_t down; int16_t tap; uint32_t from; } key[HG_N];   /* a hand's press as it is written */
    uint8_t key_last[HG_N], asleep[HD_LAYERS], skip[HD_TAPS];
    uint32_t heard[HD_TAPS];             /* which time round a press was last played, or left out (skip) */
    float is[HD_LAYERS];                 /* where each layer is now, as it is played */
    hd_was log[HD_LOG];
    uint32_t log_n, now, was_step, dropped, turns, rev;   /* now: the point, of the band's; dropped: when the kick was last taken away; rev: counts every change */
    float in, t, glide;
    int16_t queue;                       /* the loop on its way, or -1 */
    uint8_t rec, erase, held, by_hand, full, ran, pin;
    uint8_t old;                         /* a dial turns others on, as it did until 2026-12-31 (HS_OLD): sessions from before */
#ifdef K_STEPS
    uint8_t plain;                       /* takes come without the rows some of them have (ROWS in scenes.h), as they did until then too (HS_PLAIN) */
    uint8_t buried;                      /* a preset that is open stays where it is in the mix, and one put into a catch only holds until the catch's own comes round, as until 2026-12-31, 1 PM (HS_BURIED) */
    int16_t open;                        /* the preset that is open, + 1: its sound is in front while it is (listened) */
#endif
    uint8_t top, due, had;               /* REC has an empty loop begin at its start (HS_REC 2); it waits for its bar; there was something in it at the last look */
    uint32_t had_rev;
    int8_t tmp[HD_BARS * HD_PT];
    /* a knob for a hand: nobody feels it being let go, so a moment without a detent is that (hd_knob) */
    uint32_t young[HD_LAYERS];           /* until when a layer is in its first time round */
    int16_t born[HD_LAYERS];             /* the point it began at */
    hd_set *undo;                        /* room for the loops as they were, or 0: the page has steps of its own */
    /* what the presets in the loops make of the sounds. bits of the parts they have; the sound with them; which one it is, and since when; the fields a hand has moved since */
    uint8_t wears[KL_N];
    tn_sound worn[KL_N];
    float since[KL_N][SG_N];             /* points ago it came */
    uint32_t bent[KL_N];
    int16_t by[KL_N][SG_N];
    /* SOLO in NOODLE (who.h). kept: the fields a hand tuned there, a bit each: a loop's preset leaves them alone from then on. pass: one look as if there were no solo; stood: it was so a look ago */
    uint32_t kept[KL_N];
    uint8_t pass, stood, dress;          /* dress: a step back was taken, so the sounds are put together again, from the same presets */
#ifdef TN_ROOMY
    uint32_t ever[KL_N];                 /* and all that were, with the sounds as they stood before: which of them a step back has undone */
    tn_sound first[KL_N];
#endif
    float idle;                          /* seconds since the last thing that was done to them */
    tn_sound guest[KL_N];                /* and with undo: the sounds that stood in the take's places, */
    int16_t guest_of[KL_N];              /* which they were, or -1 */
#ifdef TN_ROOMY
    uint8_t guest_down[KL_N];            /* and how far each was held down */
#endif
    uint8_t marked, whole, said;         /* 1: there is something to take back; 2: to put back. whole: the dials go with it. said counts the answers, */
    int8_t what, answer;                 /* to which of HO_: -1 it could not */
#ifdef TN_ROOMY
    /* what was heard, to catch it after it was: a frame a point (catch.h) */
    uint16_t catches;                    /* bits, a loop each: it is a catch (hd_away_by) */
#ifdef TN_ROOMY
    float gone[HD_LOOPS];                /* how much of a catch's sounds is left out now, by the steps skipped by hand alone */
#endif
    uint8_t led, outs, forced, was_out;  /* bits, a sound each: a caught loop has it; that has it out just now; a hand had it back all the same; as it was a moment ago */
    uint32_t seen, newest;               /* how many points in a row, the last of them: newest */
    struct hd_frame { tn_sound s[KL_N]; float big[4]; uint8_t in, held, kit, alone; uint32_t read; } frame[HD_BARS * HD_PT];
    struct hd_shelf *shelf;              /* where a catch waits that there was no loop for, or 0: then there is nowhere (hd_shelve) */
    uint8_t into;                        /* the loop one of those goes into, + 1, while it does */
    uint8_t under;                       /* hd_take, 1 + the solo then: it stays on top of what is caught (frame: kit, who plays under it) */
#endif
} hd_state;
#ifdef TN_ROOMY
typedef struct hd_shelf {                /* a catch there was no loop for: what it was to be made of, safe until one is chosen for it (hd_aside_in). A place for each scene, so none has to
                                            make way for another. Beside the core and not in it: it is large, and tn_why copies the core */
    struct hd_aside { uint8_t kind, bars, under; uint32_t seen, newest, log_n, now; struct hd_frame frame[HD_BARS * HD_PT]; hd_was log[HD_LOG]; } of[TN_SCENES];   /* kind: HA_ */
    hd_set s;                            /* and the loops as they were, if it doesn't fit after all */
    uint8_t used[HD_PAGES], on[HD_LOOPS], fire[HD_LOOPS];
} hd_shelf;
#endif

/* FROM (P_ROAM), a bit each: what may come and play by itself. The first two: which sounds take another's place. The other two: what nudges the dials (nudges.h).
 * None: the preset, and nothing else. Only sounds: GENERATIVE as it was before there were small loops, to the bit, lean and wandering dials and all */
enum { TN_HERE = 1, TN_ELSEWHERE = 2, TN_YOURS = 4, TN_ITS = 8 };
#define TN_FROM_KEPT 16                  /* it is kept with this on it. Without: from when it was 0 nowhere, 1 this scene, 2 anywhere */
int tn_from_kept(int v);

struct sk_core {
    struct { int16_t cut; uint16_t has; int16_t v[F_FADE + 1]; } past[KL_N];   /* where a dial was that a preset had set past its ends, when a hand took it from there: it can go back (tn_ends_of) */
    k_band b;
    k_tile tile;
    tn_take hand, before;                /* what a person has; what they had */
    const tn_take *kept[TN_SCENES * TN_TAKES];   /* a take a person put in a built-in one's place */
    tn_voice own[TN_OWN];
    tn_env own_env[TN_OWN];
    tn_lfo own_lfo[TN_OWN];
    uint8_t owns, owns_env, owns_lfo;
    int16_t p[SK_DEEP], p_before[4];     /* the dials that are not the take's (the first fifteen); where the big four were before */
    volatile uint8_t state, stopped, had, picked;
    uint8_t mute, woke, alone, soon;     /* bits: sounds off; those a hand on one of their dials switched on again (an undo has them off); the one that is alone + 1 (SOLO: it goes along with what NOODLE has in hand); something changes at the next line */
    uint8_t goes_on;                     /* SOLO in NOODLE with the loops going on under it. 0: it holds still (who.h) */
    int16_t land;                        /* a take on its way, or -1 */
    float bpm_to;                        /* a tempo on its way, or 0 */
    float hold[TN_HOLDS], push[4], sway[4], dial[4], shown[KL_N][K_PROPS], lfo[KL_N];   /* how far each has come; the dials as heard */
    float lfo_at[KL_N], due_lfo[KL_N], due_at[KL_N];   /* where in its lap that is, 0..1; the same two for the next hit, where a dial is read only as a hit begins */
    uint32_t lfo_lap[KL_N], due_lap[KL_N], lfo_hits[KL_N], was_hits[KL_N], lfo_step, flood[KL_N];   /* flood: the 16th a sound that FLOODS began its round at */
    float sea[KL_N];                     /* how far in it is, 0..1. 1: all there, or it does not flood */
    float live[F_N], due_live, loud[KL_N], walls[4];   /* where a dial is now that something else moves, in the dial's own numbers (tn_live, tn_field_live) */
    uint32_t live_hits;
    uint8_t live_of;                     /* whose hits due_live waits for: the sound and its dial (0: nobody's yet) */
    uint32_t let[KL_N];                  /* the 16th its note was last over: a voice that is held open (let_go) */
    uint16_t struck[KL_N];               /* the last sixteen 16ths, the newest lowest: was it hit */
    tn_drift d[KL_N], d_before[KL_N];    /* what is on top of the take; and of what they had */
    float sway_before[4];
    uint32_t ctl, quiet, last_line, was_n, look;
    tn_was was[TN_WAS];
    float gain, walls_was;
    uint8_t snap;                        /* lanes whose values are to jump, not glide: a new cut */
    uint8_t count;                       /* HOW MANY was turned: 1 it is not that many yet, 2 it is, and the last one is on its way */
    uint8_t turns;                       /* changes so far, of those that may bring another sound */
    uint8_t way, leg;                    /* by itself: the take it is on its way to, + 1, and how many sounds of it have come (heads_for) */
    uint16_t been;                       /* and the scenes it has been to: a bit each */
    uint8_t left, by_itself;             /* home has moved on since a hand was last here: which mark that is, 1 the newest; the take on its way comes by itself */
    uint8_t loops_of, loops_were;        /* the scene the person's loops are of, + 1, where that isn't the one that plays: they came along. 0: the one that plays. (As it was before the last change: UNDO) */
    uint8_t less, rest, anchor, rounds, backs;   /* GENERATIVE: it is taking away; lines to leave it alone; the sound that holds still; turns and returns so far */
    kx_kick kick;                        /* the floor, with what THUMP's SIMMER has and the kit's kick has not */
#ifdef K_STEPS
    k_line drawn[KL_N];                  /* what is drawn on the pattern each plays now */
    tn_thrown thrown[KL_N][3];           /* its envelope, its LFO, its pattern */
    int16_t threw[TN_THREW];             /* what the last throw did, for whoever says so: which part (SG_); 1 if it was the same seed again; of a pattern how many ghosts, gaps, moves, other hits, notes and slides, of the others 1 if it was off */
    float kick_force, kick_pitch;        /* its last hit, as a hand has drawn it: -1..1, and so many times its note, less 1 */
#endif
    kv_rumble under;
    kv_metal pipes;                      /* REACT in SWEATBOX: the building itself, which nobody strikes */
    float shiver, shaken, pipes_of[3], roar;   /* how far the kick has set it going, 0..1; the same without steps; which pipe it is; how loud it rings */
    float talk;                          /* in NOCTURNAL: how much the voice has to say just now, 0..1 */
    float own_len[KL_N], own_push[KL_N]; /* octaves this hit is longer, and pushed harder, than its sound is */
    float dust_was;                      /* how much there is of the loudest DUST written with that cut (no_louder) */
    int32_t dust_of;
    float weight_is;                     /* what a thinned RUMBLE is given back (weight), and the dials it was worked out for */
    uint32_t weight_of;
    tn_stray stray[KL_N];
    uint32_t stray_bar;
    tn_turn turn;                        /* TWO MINDS */
    uint32_t kicked, spoke;              /* the 16th the last heard kick, and the last heard voice, were at */
    int kick_is;
    float away[KL_N], near[KL_N];        /* trains: how far gone each is, 0..1, and how near it sounds */
    kh_hiss flap;                        /* the board's cards */
    float flap_was;
    uint32_t flap_to;                    /* the 16th the last card falls on */
    uint8_t flaps;
    int8_t many;                         /* a dial that is about how much there is: 1 one more plays, -1 one fewer */
    float drown;
    float mix[KL_N], far[KL_N];          /* the mixer: how far each sound is turned up or down by it, dB; and how much further into the room, octaves of send */
    float throng, gave[KL_N];            /* JOBS: how many small sounds there are, 0 one, 1 three; how lately each was struck, 0..1 */
    uint32_t gave_hits[KL_N];
    uint8_t gave_to[KL_N];
    uint32_t lets[KL_N], let_step;       /* GENERATIVE: which of its places each leaves empty on the next 16th, because another starts there */
    uint8_t let_last;                    /* who did so the last time it could: a bit each */
    uint32_t mix_bar;                    /* the last bar it looked at */
    float hush;                          /* bars since a hand was on the one in front, from 8 down: how far the rest makes way for it */
    uint8_t lead, stay, quick, led[KL_N];   /* who is in front, + 1, or 0: nobody; for so many bars yet; a hand has just put it there; bars since each was */
    uint8_t dry;                         /* bars that tones have played with no low sound under them */
    p_rng dice;
    tn_mark marks[TN_MARKS + 1];         /* a ring: the newest is at mark_at - 1, and the one at mark_at is the next to be written */
    uint8_t mark_at, mark_n, went, back_to;   /* went: which of them it stands on, 1 the newest, 0: here and now; back_to: the one on its way, on the next beat */
    uint8_t still, still_was;            /* STAY; and what that was before BACK */
    tn_mark lap[2];                      /* AGAIN: how these 8 bars began, and the ones before */
    uint8_t laps, again, mine;  /* laps: how many of them there are; again: 1 it goes round, 2 it will at the next bar; mine: bits, sounds a hand has had since */
    uint32_t again_at, again_lap, lined; /* the 16th it goes round from; the lap it is in; the last 8-bar line it saw */
    struct { uint16_t at, nth; uint8_t of[2], who[2], big, asked; float in; uint32_t from; struct { uint32_t step; uint16_t at; } ask[4]; } small;   /* the small loops: which four bars these are, and the 16th they are counted from; the last four that were asked for (CHANGE NOW), how many there were, and whether this is one; what passes, up to two: 1 .. 8 a loop of the person's, 9 its own, and a bit for each sound it is on; a bit for each big dial that only this moves; how much of it, 0..1 */
#ifdef TN_ROOMY
    int8_t trim[KL_N];                   /* how loud each PLACE is, dB, whatever sound sits there: a hand's (O_TRIM), and nothing else moves it. 0: as if it weren't there. (The FM-1 has no knob for it yet) */
#endif
    hd_state hands;
};
#define TN_HELD(c) ((c)->hands.held)
#include "who.h"
void hd_touch(sk_core *c, int id, int lane, int f);
void hd_move(sk_core *c, int id, float v);
void hd_lift_off(sk_core *c, int id);
void hd_key(sk_core *c, int k, int down);
void hd_pick(sk_core *c, int to);
int hd_wait(const sk_core *c);
int hd_parked(const sk_core *c);
void hd_fire(sk_core *c, int l);
void hd_bars(sk_core *c, int bars);
void hd_wipe(sk_core *c, int layer, int from, int to);
void hd_draw(sk_core *c, int layer, int from, int to, float a, float b);
int hd_tap_add(sk_core *c, int layer, int a, int b, int v);
void hd_tap_off(sk_core *c, int t);
int hd_tap_at(const sk_core *c, int t, int *a, int *n);
void hd_edit(sk_core *c, int layer, int what, int v);
int hd_home(sk_core *c, int f);          /* a big dial (-1: all four) back where the take has it, and nothing goes on moving it: the open loop's line for it goes, another loop's rests. How many did */
#ifdef TN_ROOMY
int hd_reset(sk_core *c, int l);         /* one sound as its preset made it: voice, envelope, LFO, pattern and level. What moves it in the loops that play lets go (in the open one its lines go, in another they rest;
                                          * the presets put in for it go). Which loops those were, a bit each. -1: it is that already */
typedef struct {                         /* a sound, and all that is said of it, for the step back from that */
    tn_take before; tn_drift d, d_before; tn_sound s, worn, first;
    uint32_t bent, kept, ever;
    struct { uint8_t on, f; float now, to, had; int16_t of; } out[F_N];
    float since[SG_N]; int16_t by[SG_N];
    uint8_t lane, wears, had, outs;
} hd_one;
void hd_one_is(const sk_core *c, int l, hd_one *o);
void hd_one_was(sk_core *c, const hd_one *o);   /* (the loops are put back first) */
#endif
int hd_here(sk_core *c, int f, float v); /* a big dial at v for all of the open loop, as if a finger had held it there. -1: no room */
int hd_cell(int bars);                   /* a loop's steps, as a page shows them, 16 at most: how many 16ths each is */
int hd_holes(const sk_core *c, int k);   /* step k of the open loop: 1 the preset plays there, 0 the loop does, 2 some of each */
void hd_hole(sk_core *c, int from, int to, int on);   /* the open loop's 16ths from .. to - 1: the preset's (1), or its own */
void hd_set_to(sk_core *c, int what, int v);
int hd_copy(sk_core *c);
int hd_lift(sk_core *c, int layer);
void hd_keep(sk_core *c);
int hd_last(sk_core *c);
int hd_grab(sk_core *c, int bars);
int hd_catch(sk_core *c, int bars);      /* the last bars as they were heard, whoever did it, into a loop. -1: no room, or nothing was heard yet */
#ifdef TN_ROOMY
int hd_take(sk_core *c, int bars);       /* the one or the other: what the hands did, or else what was heard */
int hd_aside_in(sk_core *c, int l);      /* a catch there was no loop for goes into this one now: what was in it makes way. -1 for l: into an empty one. Gives which; -1: it has no room even so, and all is as it was */
void hd_shelve(sk_core *c, hd_shelf *on); /* after sk_init, and all of it 0: what is caught with no loop free can wait there */
int hd_waits(const sk_core *c);          /* does one, for this scene: HA_ */
void hd_aside_off(sk_core *c);           /* or it isn't wanted after all */
void hd_empty(sk_core *c, int l);        /* a loop, whichever is open: nothing in it any more */
int hd_tight(const sk_core *c);          /* there is less room left than a big catch takes */
#endif
void hd_let_go(sk_core *c);              /* a caught loop waits, and what moves by itself goes on */
int hd_caught(const sk_core *c, int l);  /* is that loop a catch */
void hd_heard(const sk_core *c, int lane, tn_sound *own);   /* a sound with what loops and hands do to it */
float hd_off_by(const tn_sound *own, const tn_sound *heard, int f);   /* how far one of its dials is heard from where it stands, of its whole way */
hd_set *hd_kept(sk_core *c);
int hd_back(sk_core *c, int all);
int hd_sounds(const sk_core *c, int l);
int hd_period(const sk_core *c, int l);
int hd_target(const sk_core *c, int layer);
float hd_line_at(const sk_core *c, int layer, int i);
void hd_knob(sk_core *c, int lane, int f, int d);   /* a knob, d detents on, for a finger */
void hd_doze(sk_core *c, int off);        /* the sounds a hand's dial switched on, as they were when these were off */
void hd_ask(sk_core *c, int what, int b);   /* HO_: with room to take it back */
void tn_now(const sk_core *c, int lane, tn_sound *s);   /* the same as far as it leans now: what its dials say, and where a hand goes on from */
void hd_named(const sk_core *c, int lane, int moved, tn_sound *own);   /* that, for its presets' names: on its way from one to another it is the one that was put in. moved: and with what loops and hands do to it */
void hd_sign_is(const sk_core *c, int i, tn_sound *own);   /* a sound with that preset in it */
void hd_sign_off(sk_core *c, int i);
#ifdef TN_ROOMY
/* the same as blocks (blocks.h): i a sign; f a dial of its part; a point: from its own start, a 32nd of a bar */
int hd_block(const sk_core *c, int i);   /* how many points it holds. 0: it is none */
void hd_as(const sk_core *c, tn_sound *t, int part, int what);   /* a preset of a part (SG_) onto a sound: what as O_CUT, O_ENV, O_LFO, O_PHRASE take it */
int hd_block_came(const sk_core *c, int i, tn_sound *own);   /* a sound with the preset it came from. 0: nobody knows that */
int hd_block_bent(const sk_core *c, int i);
void hd_block_edge(sk_core *c, int i, int by);   /* it begins so much later */
void hd_block_order(sk_core *c, int i, int to);  /* it is the to-th of its ring */
int hd_block_split(sk_core *c, int i);
void hd_block_off(sk_core *c, int i);
void hd_block_swap(sk_core *c, int i, int what);
void hd_block_plain(sk_core *c, int i);
void hd_block_set(sk_core *c, int i, int f, int v);
void hd_block_step(sk_core *c, int i, int a);
void hd_block_draw(sk_core *c, int i, int f, int from, int to, float a, float b);
float hd_block_at(const sk_core *c, int i, int f, int x);
int hd_block_value(const sk_core *c, int i, int f, float at);
int hd_block_lined(const sk_core *c, int i, int f);
void hd_block_hear(sk_core *c, int i);
float hd_ear(const sk_core *c, int l);   /* times how loud that sound is, for whoever listens: not 1 while a preset is open */
#endif
int hd_loops_on(const sk_core *c, int lane);   /* bits: the loops that sound now and have something of that sound */
int hd_layer_of(const sk_core *c, int lane, int f);   /* the open loop's layer for that, or -1 */
int hd_looped(const sk_core *c, int lane, int f);   /* a loop that is to be heard moves it */

/* what a hand asks. All of it is done in the audio interrupt, between two blocks */
typedef enum {
    O_EVENT,                             /* a: EV_NEXT .. EV_PER */
    O_DIAL,                              /* value a (P_) to b */
    O_TAKE,                              /* scene * 4 + take, on the next beat; b 1: as it came, not as it was kept */
    O_PICK,                              /* which sound NOODLE has in hand */
    O_FIELD,                             /* a: F_ field of the picked one, b */
    O_CUT, O_ENV, O_LFO, O_PHRASE,       /* a preset for the picked one: a. From 100 on: a person's own */
    O_STEP,                              /* step a of its pattern, on or off */
    O_NOTE,                              /* the picked one played by hand: a, semitones */
    O_MUTE, O_ALONE, O_ALL,              /* sound a off or on (while one is alone: that is over); alone, b 1, or not, 2, or the other, 0; what a hand put out is back, or if nothing is, what waits comes in */
    O_HOLD,                              /* key a: b down */
    O_UNDO, O_STOP,                      /* ; b 1 stop, 0 start */
    O_MIDDLE,                            /* dial a back to where the take has it */
    O_CALM, O_NOW,                       /* the weather gone, the take as it is; the next change at the next line */
    O_HAND, O_LOOP,                      /* a knob for a hand: a = lane * 64 + its dial (HD_BIG: one of the big four), b detents; HO_ a, b */
    O_THROW,                             /* the picked sound: another relative, bent a little. Where there is room (throw.h), a: which part of it, SG_VOICE .. SG_PHRASE: another take of what is there */
    O_STAY,                              /* a: 1 nothing changes by itself any more, 0 it may again, 2 the other */
    O_BACK,                              /* a: 1 to how it was before this, further each time; -1 the other way */
    O_AGAIN,                             /* a: 1 the last 8 bars go round, 0 on from here, 2 the other */
    O_LOOP_SET,                          /* HS_ a, b */
    O_LOOP_EDIT,                         /* a = layer * 8 + HE_, b */
    O_OUT,                               /* sound a: b 1 out for now, and it comes back by itself (GENERATIVE; elsewhere it is off), 2 off until a hand has it back */
    O_TRIM,                              /* place a: b dB, TN_TRIM_LO .. TN_TRIM_HI. Over the mixer, its LEVEL and what is caught, and in none of them */
    O_LIVE,                              /* the solo in NOODLE: a 1 the loops go on under it, 0 all stands as it was heard (who.h), 2 the other */
#ifdef K_STEPS
    O_PITCH, O_HIT, O_GLIDE,             /* step a of what is drawn on its pattern: b semitones; b 1..100 as hard, 0 as written; slid into, or not: b */
    O_ROW,                               /* a: of ROW_: b places long, 0 as the pattern; or b -1: nothing is drawn there; -2: what the preset has there */
#endif
    O_N
} sk_cmd;
#define TN_TRIM_LO -12
#define TN_TRIM_HI 3
void tn_do(sk_core *c, sk_cmd what, int a, int b);
#define SK_DO tn_do
void tn_try(sk_core *c, int p);
/* what moves by itself now: the state's own, and the loops */
int tn_moves(const sk_core *c);
int tn_small(const sk_core *c, int lane);
const char *tn_says(const sk_core *c);   /* what this state does, in words */
static inline int tn_round(const sk_core *c, int p) { return p <= P_BIG4 && hd_looped(c, HD_BIG, p); }   /* this dial goes round */
#define tn_loops_of(c) ((c)->loops_of ? (c)->loops_of - 1 : (c)->hand.name / TN_TAKES)
#define tn_station(c) ((c)->hand.name / TN_TAKES == TN_STATION)
void tn_caught(const sk_core *c, tn_take *t);   /* what is heard, all of it, as a take: KEEP's */
int tn_can_back(const sk_core *c);       /* there is something further back */
int tn_ebbs(const sk_core *c, int l);    /* it FLOODS, and is out just now */
int tn_astray(const sk_core *c, int l);  /* how many changes from its own pattern it is */
int tn_lingers(int linger, int most);    /* LINGER in bars: how long a change of WANDER's stays, the shortest and the longest of the sounds */
int tn_turn_stays(int linger);           /* and how long TWO MINDS stays at each end */
float tn_turned(const sk_core *c);       /* how far to its other state it is: -1 the thinner one, 1 the fuller */
int tn_plays(const sk_core *c, int l);   /* it is in, or on its way in; what a hand put out counts as in */

int tn_presets(const sk_core *c, int engine, uint8_t *list);   /* all of a voice's, in their order; list holds TN_MANY */
#ifdef K_DRUMS
int tn_kind(int engine);                                      /* the voice whose presets those are: a drum's are in METAL's list, right behind the pipes */
#else
#define tn_kind(engine) (engine)
#endif
int tn_preset_is(const sk_core *c, const tn_sound *s);         /* the one it is now, or -1: bent by hand */
int tn_field(const tn_sound *s, int f);
void tn_ends(const tn_sound *s, int f, int *lo, int *hi);   /* the least and the most it can be */
void tn_ends_of(const sk_core *c, int l, const tn_sound *s, int f, int *lo, int *hi);   /* the same for a hand on lane l: and as far as where it took the dial from */
const k_prop *tn_prop(const tn_sound *s, int i);
const k_prop *tn_prop_of(int voice, int i);
int tn_role(int voice, int to);          /* the prop that is a voice's TONE, PUSH or LENGTH; -1 - prop: by semitones */
typedef struct { int16_t voice, f, on, less, at, to, says; } tn_wait;   /* a dial that does nothing by itself: of which voice (-1: any), which, the one it needs, less of that (1) or more (0), than what. to: where the old way put it */
#define TN_WAITS 19
#define TN_TOUCH (-1)                    /* says: while its notes touch */
#define TN_PLACE 64                      /* on, from here: a dial of all of it (P_), not of the sound */
extern const tn_wait TN_WAIT[TN_WAITS];
const tn_wait *tn_waits(const sk_core *c, int l, const tn_sound *s, int f);   /* what it waits for with the sound like this, or 0. c: or 0, what the sound alone can tell */
const tn_wait *tn_waits_now(const sk_core *c, int l, int f);   /* the same as it is heard, with what loops and hands do to it: what a page is to say */
/* and why a dial of the whole (P_) does nothing just now, or 0: a solo; only the kick and the low play; nothing wanders (LINGER); no source is lit; STAY; nobody is in anybody's way (JOBS); ROOM is at 0 (ECHO); no hit between the eighths (SWING); no sound with a note plays (KEY) */
enum { QT_HEARD, QT_SOLO, QT_FEW, QT_HOME, QT_FROM, QT_STAY, QT_ALONE, QT_ROOM, QT_EVEN, QT_NOTE, QT_N };
int tn_quiet(const sk_core *c, int p);
int tn_env_is(const tn_sound *s);        /* which preset it is, or -1 */
int tn_lfo_is(const tn_sound *s);
int tn_cut_is(const tn_sound *s);        /* its cut, if nobody has bent it, or -1 */
const tn_sound *tn_heard(const sk_core *c, int lane);   /* the one that plays there now */
int tn_by_hits(const tn_sound *s);       /* its LFO has a place for each hit, not one for each moment: what it moves is read only as a hit begins, or each hit is short */
int tn_dial(const sk_core *c, int p);
float tn_live(const sk_core *c, int p);        /* where it is now, whatever moves it */
float tn_field_live(const sk_core *c, int f);   /* the same, for the sound in hand */
#ifdef TN_ROOMY
enum { WHY_SET, WHY_LOOPS, WHY_ITSELF, WHY_BIG, WHY_PLAYS = WHY_BIG + 4, WHY_N };
void tn_why(const sk_core *c, sk_core *spare, int f, float *is);   /* why it is there: where the hand left it, then with each thing on top of the last (WHY_), and what plays. Only looks: it tries them on a spare */
#endif
void tn_load(const sk_core *c, tn_take *t, int name, int as_it_came);
#ifdef K_STEPS
void tn_line_held(k_line *d);            /* one that was kept, or shared: within what there is */
int tn_line_came(const sk_core *c, const tn_sound *s, int l, k_line *d);   /* what the take in hand came with on that sound's steps, while it has the pattern it came with. 0: nothing, and d is empty */
#endif
void tn_copy(void *to, const void *from, uint32_t bytes);
#define tn_mode(c) (TN_STATE[(c)->state].mode)
#endif
