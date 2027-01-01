/* SPDX-License-Identifier: MPL-2.0 */
/* WOE: shypht's ANSI and ASCII from the w0e packs (1996 to 1998) as sequences. The art is the score, read as the w0e Chronicles
 * page reads it: a row is a bar, sixteen places across it are its steps, and the character and the colour at a place say
 * what plays there. Nothing is random: what is left to chance is a hash of the piece, the bar and the step, so a piece is a
 * track, the same one each time.
 *   GENRE     the rules: who plays which character. LATEX (rubber minimal) first, then MINIMAL, HOUSE, ELECTRO, ACID, all the page's.
 *             A genre brings its own values for everything under it (woe_stock).
 *   VOICES    KICK; RUBBER, a saw with a slide through a resonant low-pass, which is the bass of the other genres too; CLICKS,
 *             noise through a filter: hats, rims, claps, a ping; DRIPS, a short tone with a long echo, and the stabs
 *   SPACE     an echo of three 16ths, and a dark room; both at half the sample rate
 *   OURS      what the page has not: strokes ( _ / \ | ) play a thin rubber, letters a drip, in LATEX (MARKS is how loud). SLIP:
 *             the first time through is the page's. After that the art is a locked loop, and SLIP is how many places come off
 *             it each time round: they throw again, and read any of the five characters a place is wide (the page only reads
 *             the first), and their notes stray, the further the more. At 0 it is back on the art.
 *             FADE: the kick stays, and the parts over it sink and come back over many bars, each in its own time. LOOP, NEXT, and drawing on it (woe_draw)
 *   SCRAP     one more piece after the art's, empty at first: lines taken from the others, in the order a hand puts them (woe_scene).
 *             A line keeps its home's seed and row, so it plays the notes it plays at home; tempo, key and genre are the scene's
 *   HEAD      the rubber, the clicks and the drips can each read the row from a place of their own: SLANT, SINE, TEAR; and a bar can
 *             STUTTER, its end going over a bit of itself. The kick, and what a genre plays by the clock, stay where they are.
 *             (from lf1m's ep0ch 1997, whose head is a column of 25 rows, bent) */
#ifndef CORE_H
#define CORE_H
#define SK_DEEP 56                       /* before sk.h: the knobs and the values under them */
#include "sk.h"
#include "p_math.h"
#include "p_rng.h"
#include "p_filter.h"

#define SK_TITLE "WOE"
#define SK_ABOUT "Your ANSI from the w0e packs, playing itself: a row is a bar, sixteen steps across it, and the character and its colour say what plays. Draw on it with the keys while it goes."
#define APP_SPLASH_RGB RGB(170, 85, 0)   /* the PC's brown */
#define APP_SETTINGS_AT 0xD0000u
#define SK_NK 4
#define WOE_W 80
#define WOE_ROWS 130                     /* the longest piece */
#define WOE_ECHO 16384u                  /* the echo's length, at half the rate: three 16ths down to 61 BPM */
#define WOE_ROOM 8200u                   /* the room's eight lines and two all-passes */
#define SK_MEM_FLOATS (2u * WOE_ECHO + WOE_ROOM)

enum {
    W_CUT, W_READS, W_TIDE, W_ROOM,
    A_PIECE, A_GENRE, A_TEMPO, A_KEY, A_SWING, A_LOOP, A_SLIP, A_NEXT, A_FADE, F_BARS, T_BARS, D_BARS, D_EVERY, D_SUB,
    K_START, K_REST, K_DROP, K_LENGTH, K_CLICK, K_DRIVE, K_ROOM, K_LEVEL,
    L_RES, L_LENGTH, L_SLIDE, L_ACCENT, L_BRIGHT, L_TUNE, L_ECHO, L_ROOM, L_LEVEL, L_MARKS,
    C_TONE, C_LENGTH, C_ROOM, C_ECHO, C_LEVEL,
    V_TUNE, V_LENGTH, V_ECHO, V_LEVEL,
    E_TIME, E_FEED, E_TONE, E_LEVEL,
    R_LENGTH, R_TONE, R_LOW,
    H_SHAPE, H_BEND, H_STUT, H_SIZE
};
enum { H_STRAIGHT, H_SLANT, H_SINE, H_TEAR, WOE_SHAPES };
enum { G_LATEX, G_MINIMAL, G_HOUSE, G_ELECTRO, G_ACID, WOE_GENRES };

typedef struct {
    const char *name;
    const uint8_t *cell;                 /* a row after a row: 80 times a character and its colour (ink, paper << 4) */
    const uint8_t *full;                 /* how many of a row's 80 are not blank */
    uint8_t rows;
    uint32_t seed;                       /* the file's own hash, as the page takes it */
    uint8_t root, shade, block;          /* the colour that is most of it, as a key; its shades and blocks, percent */
} woe_piece;
extern const woe_piece WOE_PIECE[];
int woe_pieces(void);                    /* the art's; the piece of that number is the SCRAP */

#define WOE_SCRAP 64                     /* lines it holds */
typedef struct {
    uint8_t n;
    struct { uint8_t id, piece, row; } l[WOE_SCRAP];   /* id: the line's own while it is there, wherever it is carried */
} woe_scrap;
int woe_index(const woe_scrap *s, int id);   /* where it is; -1 it is not */
int woe_lead(const woe_scrap *s, int piece);  /* the piece whose tempo and key it comes with: the SCRAP's is its first line's */

/* what a genre and a piece come with */
int woe_stock(int genre, int p);         /* value p in this genre (not PIECE, TEMPO or KEY) */
int woe_tempo(int piece, int genre);
int woe_key(int piece);
int woe_loop(int v);                     /* LOOP's rows: 0 all */
int woe_next(int v);                     /* NEXT's times through: 0 stays */
int woe_step(int p, int v, int e);       /* e detents from v, held in the range */

int woe_away(const sk_core *c);          /* FLOOR has the kick out: bars until it is back; 0 it is in */
int woe_waits(const sk_core *c);         /* it is due to leave, and waits until something else holds the room */

/* one place read: what is there and what it plays */
enum { DO_KICK = 1, DO_SUB = 2, DO_LINE = 4, DO_ACCENT = 8, DO_SLIDE = 16, DO_THIN = 32, DO_HAT = 64, DO_OPEN = 128, DO_RIM = 256,
       DO_PING = 512, DO_CLAP = 1024, DO_SNARE = 2048, DO_DRIP = 4096, DO_STAB = 8192, DO_COW = 16384, DO_DOT = 32768 };
#define DO_LOW (DO_KICK | DO_SUB)
#define DO_RUBBER (DO_LINE | DO_THIN)
#define DO_CLICKS (DO_HAT | DO_OPEN | DO_RIM | DO_PING | DO_CLAP | DO_SNARE | DO_DOT)
#define DO_DRIPS (DO_DRIP | DO_STAB | DO_COW)
typedef struct {
    uint8_t ch, fg, col;                 /* col: which of the 80 it was read from */
    uint8_t degree;                      /* the rubber's note, a place in the scale */
    int8_t semi;                         /* a note it strayed to, semitones over the key; -1: the degree's */
    uint32_t plays;                      /* DO_*: every one that sounds */
} woe_cell;

typedef struct { float e, at, pk, k; uint32_t n; uint8_t on; } woe_env;   /* up in a ramp, down by a factor; n: samples left */
typedef struct { woe_env v; uint8_t kind; float gl, gr, echo, room; p_svf_k k; p_svf f; } woe_noise;
typedef struct { woe_env v; uint8_t kind; uint32_t ph, inc; float gl, gr, echo; } woe_tone;
typedef struct {
    woe_env v;
    uint8_t kind;                        /* 0 saw, 1 sine, 2 square */
    uint32_t ph;
    float hz, hz_to, hz_k, fc, fc_to, fc_k, q, gl, gr, echo, room;
    p_svf_k k;
    p_svf f;
} woe_line;
#define WOE_NOISES 6
#define WOE_TONES 6
#define WOE_LINES 3

struct sk_core {
    void (*landed)(sk_core *);           /* set by the app: a piece just landed, from its top; draw on it now */
    float val[SK_DEEP];
    /* the score */
    const woe_piece *pc;                 /* (its cells: ask woe_from) */
    woe_scrap sc;
    woe_piece mine;                      /* the SCRAP as a piece: its rows */
    int32_t piece, piece_to;             /* where it is; what lands on the next beat */
    uint16_t drawn[WOE_ROWS][16];        /* what a hand put over a place: character, colour << 8; 0 nothing */
    uint32_t bar, row, pass, times;      /* bars since the piece began; the row being read; times round; whole times through */
    uint32_t loop_at;                    /* the first row of the loop */
    uint32_t moved;                      /* counts the pieces NEXT has brought */
    uint32_t step, clock, inc;           /* the 16th, how far into it (a turn is a 16th) */
    float f_at[3], up[3];                /* FADE: where the rubber, the clicks and the drips are in their rounds, and how far up */
    uint32_t gone, ahead, a_row, a_pass; /* FLOOR: bars the kick is out yet; how many bars to come hold without it, and how far that has looked */
    uint8_t gone_due, gone_new, a_on;
    uint8_t due, stopped, fresh, clap;
    uint32_t clap_at;
    float clap_vol, tide;                /* the tide: 0..1, over TIDE BARS */
    woe_cell now;                        /* the place that sounded last */
    uint32_t kicks, struck;              /* counted, for the screen */
    float t_kick, t_line, t_click, t_drip;   /* how loud each just was, falling */
    /* the kick */
    woe_env kv;
    uint32_t k_ph, k_n, k_fall;
    float k_f, k_to, k_m, k_room, k_mix, k_dr, k_out, k_last, k_rest, k_c, k_cd, duck;
    p_op k_hp;
    uint32_t nz;
    woe_noise noise[WOE_NOISES];
    woe_tone tone[WOE_TONES];
    woe_line line[WOE_LINES];
    uint32_t ni, ti, li;
    float last_hz;                       /* the rubber's last note: a slide starts from it */
    woe_env sv;                          /* the stab: four notes, two saws each */
    uint32_t s_ph[8], s_inc[8];
    int32_t s_n;
    p_svf_k sk;
    p_svf sf;
    /* the space, at half the rate */
    float *echo, *room;
    uint32_t ew, half, ct;
    float e_len, e_len_to, fb, fb_t, e_out, e_out_t, r_out, r_out_t;
    float in_el, in_er, in_r, el, er, dl, dr, rl, rr, ql, qr;   /* what goes in, gathered; the echo and room as they were and will be */
    p_svf_k ek, rk;
    p_svf ef[2], rhp;
    uint32_t rp[8], ap[2];
    float rg[8], rs[8], r_damp;
    /* the glue */
    float lev, gain, gain_t;
    p_dc dc[2];
};

woe_cell woe_at(const sk_core *c, uint32_t row, uint32_t pass, uint32_t bar, uint32_t step);   /* what a place is, and plays in that bar */
const woe_piece *woe_from(const sk_core *c, uint32_t row, uint32_t *at);   /* the piece a row is from, and its row there */
void woe_scene(sk_core *c, const woe_scrap *s);   /* the SCRAP's lines from now on: the reader and the loop stay with theirs */
int woe_place(const sk_core *c, int part, uint32_t bar, uint32_t step);   /* which of the 16 a part (WOE_RUBBER, CLICKS, DRIPS) reads then */
void woe_row(sk_core *c, int by);        /* the reader, moved by hand */
void woe_draw(sk_core *c, uint32_t row, uint32_t step, uint32_t v);   /* v: character, colour << 8; 0: as it was */
void woe_strike(sk_core *c, uint32_t step, uint32_t v);   /* that character, now */
enum { WOE_RUBBER, WOE_CLICKS, WOE_DRIPS, WOE_NONE };
int woe_part(uint32_t ch);               /* the part a character belongs to in LATEX: as up[] counts them */
void woe_stop(sk_core *c, int stopped);
#endif
