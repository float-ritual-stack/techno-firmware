/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs3d/plan.h - in which order the cube is read, and when a flicked row goes on.
 * Two choices that know nothing of each other: the WAY across a side (sixteen tiles, a bar), and how the SIDES take turns. What is read is always
 * a beat: four 16ths, with one tile, two or six to each. With more than a bar in it, beats with nothing lit are passed over (path.h says why).
 * THUMBS' own are in here: TOGETHER and RIGHT is its All, AROUND and RIGHT its Around, ONE and SNAKE its Snake, without a jump between the sides. */
#ifndef PLAN_H
#define PLAN_H
#include "../thumbs/path.h"

typedef enum { WY_RIGHT, WY_LEFT, WY_DOWN, WY_UP, WY_SNAKE, WY_ZIGZAG, WY_SPIRAL, WY_SLANT, WY_N } pl_way;
typedef enum { SD_TOGETHER, SD_PAIRS, SD_ONE, SD_AROUND, SD_N } pl_sides;
typedef enum { DW_ALL, DW_TURNS, DW_N } pl_who;                           /* DRIFT: every flicked row, or one and then the next, as they were flicked */
typedef enum { DN_BAR, DN_BEAT, DN_HIT, DN_N } pl_when;                   /* HIT: a row is pushed on by its own hits, once a beat at most */
typedef struct { uint8_t way, sides, who, when; } pl_choice;              /* all 0: as THUMBS has it */

static const uint8_t PL_BEATS[SD_N] = { 4, 12, 24, 24 }, PL_TILES[SD_N] = { CF_N, 2, 1, 1 };

static int pl_place(pl_way w, int i)                                      /* the i-th tile of a side */
{
    static const uint8_t SPIRAL[16] = { 0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9 }, SLANT[16] = { 0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15 };
    const int a = i >> 2, b = i & 3;
    switch (w) {
    case WY_RIGHT: break;
    case WY_LEFT: return a * 4 + 3 - b;
    case WY_DOWN: return b * 4 + a;
    case WY_UP: return (3 - b) * 4 + a;
    case WY_SNAKE: return a * 4 + (a & 1 ? 3 - b : b);
    case WY_ZIGZAG: return ((a & 2) + (b & 1)) * 4 + (a & 1 ? 3 - b : b);   /* up and down between two rows, there and back */
    case WY_SPIRAL: return SPIRAL[i & 15];
    case WY_SLANT: return SLANT[i & 15];
    case WY_N: break;
    }
    return i & 15;
}
static int pl_cell(const pl_choice *c, int beat, int k, int n)            /* the n-th tile that is read at the k-th 16th of a beat */
{
    const pl_way w = (pl_way)c->way;
    switch ((pl_sides)c->sides) {
    case SD_TOGETHER: break;
    case SD_PAIRS: return (beat / 4 * 2 + n) * 16 + pl_place(w, (beat & 3) * 4 + k);
    case SD_ONE: return w == WY_SNAKE ? pt_cell(PT_SNAKE, beat * 4 + k) : (beat & ~3) * 4 + pl_place(w, (beat & 3) * 4 + k);
    case SD_AROUND: return (beat < 16 ? beat & 3 : beat < 20 ? CF_AIR : CF_METAL) * 16 + pl_place(w, (beat < 16 ? beat >> 2 : beat & 3) * 4 + k);
    case SD_N: break;
    }
    return n * 16 + pl_place(w, (beat & 3) * 4 + k);
}
static int pl_lit(const pl_choice *p, const cube *c, int beat)
{
    int k, n;
    for (k = 0; k < 4; k++) for (n = 0; n < PL_TILES[p->sides]; n++) if (c->at[pl_cell(p, beat, k, n)].hit) return 1;
    return 0;
}
static int pl_next(const pl_choice *p, const cube *c, int beat)           /* the next beat with a hit in it; with none at all, the next */
{
    const int all = PL_BEATS[p->sides];
    int i;
    for (i = 1; i <= all; i++) if (pl_lit(p, c, (beat + i) % all)) return (beat + i) % all;
    return (beat + 1) % all;
}
static int pl_find(const pl_choice *p, int cell)                          /* the beat a tile is in */
{
    int b, k, n;
    for (b = 0; b < PL_BEATS[p->sides]; b++) for (k = 0; k < 4; k++) for (n = 0; n < PL_TILES[p->sides]; n++) if (pl_cell(p, b, k, n) == cell) return b;
    return -1;
}

/* the rows that go on by themselves, in the order they were flicked. One of these for each cube */
typedef struct { uint32_t flicked[CB_RINGS], last; uint8_t rest[CB_RINGS]; } pl_queue;
static int pl_turn_of(const pl_queue *q, uint32_t rows)                   /* whose turn it is, of these: the one flicked next after the last that went, or the first again. -1: none */
{
    int r, next = -1, first = -1;
    for (r = 0; r < CB_RINGS; r++) {
        if (!(rows >> r & 1)) continue;
        if (first < 0 || q->flicked[r] < q->flicked[first]) first = r;
        if (q->flicked[r] > q->last && (next < 0 || q->flicked[r] < q->flicked[next])) next = r;
    }
    return next < 0 ? first : next;
}
#endif
