/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS: four panes, two knobs each. Fiddle with one, and it goes on doing what your hand did, at a quarter of the speed.
 *
 * A PANE is a square with a dot in it: one knob takes the dot left and right, another up and down, and each of the two ways moves one
 * value of the sound. Any of QT_PANED values can go on either. A TAKE is what the dots did while it was recorded: a point every QT_POINT
 * samples, up to QT_MAX of them, for every pane at once, but only the panes a hand touched keep it. Each pane then goes round its own take,
 * at its own speed and in its own way, so two from one take drift apart. Turning a knob while its pane goes round moves the whole loop.
 * Each pane has two sides of tape: a take goes on the side that isn't playing, so the one before is still there to go back to.
 *
 * What sounds is the kit's band (parts/k_play.h): six sounds and a groove that stays put while the panes lean on it. Not all six at once:
 * the kick and a few of the others, which ones changing slowly (parts/k_rest.h). A pane whose sound rests goes on round, unheard, and a
 * hand on it brings the sound back. AT ONCE at 5 is all of them all the time, as it was at first. */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 31                       /* (before sk.h: T_ALL, below) */
#include "sk.h"
#include "k_play.h"
#include "k_rest.h"

#define SK_TITLE "QUARTERS"
#define SK_ABOUT "Four panes, two knobs each. Record a fiddle and it loops at quarter speed, each pane at a speed of its own."
#define APP_SPLASH_RGB RGB(255, 176, 84)
#define APP_PALETTE 4
#define APP_CANVAS_PX (240u * 210u)      /* THE KEYS fills all under the head */
#define APP_SETTINGS_AT 0xC2000u
#define SK_NK 4
#define SK_MEM_FLOATS K_BAND_FLOATS

enum {
    T_LID, T_RING, T_LTONE, T_LPUSH,     /* the two panes on top, as they come: the four the renderer calls knobs */
    T_HTONE, T_HLEN, T_HMANY, T_HTURN,
    T_VNOTE, T_VLEN, T_VMANY, T_VTURN,
    T_PTONE, T_PRING, T_PMANY,
    T_ATONE,
    T_KLEN, T_KDRIVE, T_KTUNE,
    T_ROOM, T_AGAIN,
    T_LKICK, T_LLOW, T_LHATS, T_LVOICE, T_LPIPE, T_LAIR,
    T_TEMPO, T_KEY, T_GROOVE,
    T_MANY,
    T_ALL
};
typedef char qt_all_there[T_ALL == SK_DEEP ? 1 : -1];
#define QT_PANED T_TEMPO                 /* the ones a pane can move: all but the clock, the key and the groove */

#define QT_PANES 4
#define QT_CTL 128u                      /* samples between two looks at the panes */
#define QT_EVERY 12u                     /* looks to a point of a take: 28.7 a second */
#define QT_POINT (QT_CTL * QT_EVERY)
#define QT_MAX 1024                      /* 35 seconds */
#define QT_LEAST 8                       /* a take shorter than this is a slip of the hand */
#define QT_FRAC 20                       /* a place in a take: points, and so many bits under them */
#define QT_FULL 16000                    /* a pane's whole width, in a point */

typedef struct { int16_t x, y; } qt_pt;

#define QT_SPEEDS 13
#define QT_QUARTER 3
typedef struct { uint8_t num, den; } qt_speed;
extern const qt_speed QT_SPEED[QT_SPEEDS];
enum { QT_ON, QT_BACK, QT_BOTH, QT_JUMPS, QT_WAYS };   /* forward; backward; there and back; an eighth of it at a time, in any order */

#define QT_THINGS 14
typedef struct { const char *name; uint8_t x, y; } qt_thing;
extern const qt_thing QT_THING[QT_THINGS];

#define QT_GROOVES 6
typedef struct { const char *name; const char *cut[KL_N], *phrase[KL_N]; int16_t bpm; } qt_groove;
extern const qt_groove QT_GROOVE[QT_GROOVES];

typedef struct {
    uint8_t what[2];                     /* the value left-right moves, and the one up-down does */
    uint8_t speed, way, size, smooth;    /* size: % of what the hand did; smooth: 0..100 */
    uint8_t side, loop, held, had;       /* which tape; it goes round; it goes round but stands still; the other side can be gone back to */
    uint16_t len[2];
    float mid[2][2];                     /* each side's middle */
    uint32_t pos;
    uint8_t back, seg;                   /* there and back: on the way back; JUMPS: the eighth it is in */
    int8_t at;                           /* a finger holds it at this 16th of the take, or -1 */
    float hand[2], off[2];               /* where the hand has the dot, 0..1; how far it has moved the loop */
    float now[2];                        /* where the dot is */
} qt_pane;

/* what the hand asks: made in the main loop, done at the next look */
typedef enum { Q_TURN, Q_REC, Q_UNDO, Q_ERASE, Q_DICE, Q_HOLD, Q_AT, Q_TOP, Q_SPEED, Q_WAY, Q_SIZE, Q_SMOOTH, Q_WHAT, Q_FIT, Q_STOP, Q_DIAL, Q_CMDS } sk_cmd;

struct sk_core {
    k_band b;
    k_rest rest;
    qt_pane p[QT_PANES];
    qt_pt tape[QT_PANES][2][QT_MAX];
    float want[SK_DEEP], v[SK_DEEP];     /* where each value is going, and is */
    uint8_t moved[SK_DEEP];              /* a pane has it: which, a bit each */
    volatile uint8_t rec, touched;       /* 0; 1 waits for the first turn; 2 records. Which panes a hand was on in it */
    volatile uint16_t rec_n;
    uint8_t fit, stopped, top;           /* a pass lasts whole bars; ...; all start over on the next one */
    int8_t groove;
    uint32_t ctl, look;
    float gain;
    p_rng dice;
};

void qt_do(sk_core *c, sk_cmd what, int a, int b);
#define SK_DO qt_do
/* TURN axis a (2 * pane + 0 or 1) by b hundredths; REC a: 1 wait for a hand, 0 stop and go round; UNDO; ERASE pane a's loop, the dot stays;
 * DICE a take for pane a; HOLD pane a: b 1 still, 0 on; AT pane a, 16th b or -1; TOP; SPEED, WAY, SIZE, SMOOTH of pane a to b;
 * WHAT axis a moves: b; FIT a; STOP a */
void qt_point(const sk_core *c, int pane, uint32_t pos, float *x, float *y);   /* where the dot is at a place in the take, as the loop stands now */
float qt_lasts(const sk_core *c, int pane);   /* one time round, seconds; 0: it has no loop */
void qt_stretch(sk_core *c, int pane, const qt_pt *pt, int m, int n);   /* a take from the store: m points of it, n long as it was */
void qt_hand(sk_core *c, int pane);       /* a hand is on this pane: what it moves is heard, if it sat out */
int qt_lane(int p);                      /* whose value it is: a lane of the band, or -1 */
int qt_shows(const sk_core *c, int p, float v, const char **unit, int *dec);   /* a value as the sound has it: "2.7 KHZ" and not "61%" */
void qt_still(sk_core *c);               /* for the check: no pane goes round */
#define SK_AUD_START(c) qt_still(c)
#endif
