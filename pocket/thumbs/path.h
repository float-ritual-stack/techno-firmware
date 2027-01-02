/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/path.h - which tile is next. ALL is the cube as it was made: six sides, a bar each, at once. The others are one playhead on
 * one line: AROUND the cube a row at a time, and then under and over it; SNAKE, back and forth over a side and on to the next, never a
 * jump; MINE, the tiles a hand has tapped, in that order. The line is of places: what a turn brings onto it is what is heard.
 * 96 tiles are six bars, and mostly dark ones: AROUND and SNAKE pass over a beat (four tiles) with nothing in it. In MINE the way from
 * tile to tile is the time between them: next to each other a 16th, further apart up to a beat; and it starts again on a beat. */
#ifndef PATH_H
#define PATH_H
#include "cube.h"

typedef enum { PT_ALL, PT_AROUND, PT_SNAKE, PT_MINE } pt_path;
enum { PT_BEATS = CB_CELLS / 4 };
typedef struct { uint8_t n, at[CB_CELLS]; } pt_route;

/* the i-th tile of the line */
static int pt_cell(pt_path p, int i)
{
    static const uint8_t WAY[CF_N] = { 0, 31, 23, 43, 9, 39 };           /* side * 8 + (1: from the bottom, 2: from the right, 4: by columns). Each ends beside where the next begins, and the last beside the first */
    const int w = WAY[i >> 4], r = i >> 2 & 3, c = r & 1 ? 3 - (i & 3) : i & 3, a = w & 1 ? 3 - r : r, b = w & 2 ? 3 - c : c;
    if (p == PT_SNAKE) return (w >> 3) * 16 + (w & 4 ? b * 4 + a : a * 4 + b);
    return i < 64 ? cb_ring[i >> 4][i & 15] : (i < 80 ? CF_AIR : CF_METAL) * 16 + (i & 15);
}
static inline int pt_beat(pt_path p, const cube *c, int beat)                   /* the next one with a hit in it; with none at all, the next */
{
    int i, k;
    for (i = 1; i <= PT_BEATS; i++) for (k = 0; k < 4; k++) if (c->at[pt_cell(p, (beat + i) % PT_BEATS * 4 + k)].hit) return (beat + i) % PT_BEATS;
    return (beat + 1) % PT_BEATS;
}

static int pt_find(const pt_route *m, int cell) { int i; for (i = 0; i < m->n; i++) if (m->at[i] == cell) return i; return -1; }
static void pt_drop(pt_route *m, int i) { for (m->n--; i < m->n; i++) m->at[i] = m->at[i + 1]; }
static inline int pt_far(int a, int b)                                          /* tiles from one to the other, 1 to 4. Round a corner counts as it looks */
{
    const int dr = (a >> 2 & 3) - (b >> 2 & 3), dc = (a & 3) - (b & 3), y = dr < 0 ? -dr : dr, x = dc < 0 ? -dc : dc;
    int r, p, q, d, best = 4;
    if (a >> 4 == b >> 4) return y > x ? y : x;
    for (r = 0; r < CB_RINGS; r++) for (p = 0; p < 16; p++) for (q = 0; q < 16; q++) {
        d = cb_wrap(p - q); d = d < 0 ? -d : d;
        if (cb_ring[r][p] == a && cb_ring[r][q] == b && d < best) best = d;
    }
    return best;
}
#endif
