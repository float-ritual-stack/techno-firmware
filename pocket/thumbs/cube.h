/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/cube.h - a 4x4x4 cube as a sequencer. Six faces, each a sound; a face's sixteen stickers are the bar's sixteen 16ths, read
 * as you read a page. Twelve slices, each a ring of sixteen stickers through four faces: turning one moves its hits, a tile a step,
 * and past a face's edge they are on the next face, which is the next sound. Nothing is made and nothing is lost by a turn.
 * (A real cube's outer slice takes its end face round with it. Here it doesn't: a ring is a ring.)
 * What was turned is written down, so it can be turned back; each sticker knows where it lives, so that always ends at home. */
#ifndef CUBE_H
#define CUBE_H
#include <stdint.h>

enum { CF_LOW, CF_HATS, CF_VOICE, CF_TICK, CF_METAL, CF_AIR, CF_N };   /* front, right, back, left, up, down */
enum { CB_CELLS = CF_N * 16, CB_RINGS = 12, CB_LOG = 240 };

typedef struct { uint8_t hit; int8_t note; uint8_t id, pad; } cb_tile;   /* hit: 0 none, 1 soft, 2, 3 loud. id: the cell it lives in */
typedef struct { int8_t ring, n; } cb_turn;
typedef struct { uint32_t turns; cb_turn log[CB_LOG]; cb_tile at[CB_CELLS]; } cube;
typedef struct { uint8_t ring, from; int8_t way; } cb_line;              /* a row or a column: its j-th tile is place from + way * j of that ring */

static uint8_t cb_ring[CB_RINGS][16];                                     /* which cell each place of a ring is */
static cb_line cb_lines[CF_N][8];                                         /* a face's four rows, then its four columns */

typedef struct { int x, y, z; } cb_v;
static inline cb_v cb_go(cb_v a, int k, cb_v b, int m, cb_v c, int n) { return (cb_v){ a.x * k + b.x * m + c.x * n, a.y * k + b.y * m + c.y * n, a.z * k + b.z * m + c.z * n }; }
static inline int cb_dot(cb_v a, cb_v b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static const struct { cb_v out, right, down; } CB_FACE[CF_N] = {
    { { 0, 0, 1 }, { 1, 0, 0 }, { 0, -1, 0 } }, { { 1, 0, 0 }, { 0, 0, -1 }, { 0, -1, 0 } }, { { 0, 0, -1 }, { -1, 0, 0 }, { 0, -1, 0 } },
    { { -1, 0, 0 }, { 0, 0, 1 }, { 0, -1, 0 } }, { { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, 1 } }, { { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } },
};

/* the sticker that sits at p, looked at from `out`. p: -3, -1, 1, 3 along the two other ways */
static inline int cb_cell(cb_v out, cb_v p)
{
    int f = 0;
    while (f < CF_N - 1 && cb_dot(CB_FACE[f].out, out) != 1) f++;
    return f * 16 + (cb_dot(CB_FACE[f].down, p) + 3) / 2 * 4 + (cb_dot(CB_FACE[f].right, p) + 3) / 2;
}

static void cb_find(int f, int line)
{
    const int a = f * 16 + (line < 4 ? line * 4 : line - 4), b = a + (line < 4 ? 1 : 4);
    int r, p, way;
    for (r = 0; r < CB_RINGS; r++)
        for (p = 0; p < 16; p++)
            for (way = -1; way < 2; way += 2)
                if (cb_ring[r][p] == a && cb_ring[r][(p + way) & 15] == b) cb_lines[f][line] = (cb_line){ (uint8_t)r, (uint8_t)p, (int8_t)way };
}

static void cb_build(void)
{
    static const cb_v OUT[3] = { { 0, 0, 1 }, { 0, 0, 1 }, { 1, 0, 0 } }, ALONG[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 1, 0 } }, AXIS[3] = { { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, 1 } };
    int r, p, f, i;
    for (r = 0; r < CB_RINGS; r++) {
        cb_v out = OUT[r / 4], along = ALONG[r / 4], was;
        for (p = 0; p < 16; p++) {
            cb_ring[r][p] = (uint8_t)cb_cell(out, cb_go(out, 4, along, 2 * (p & 3) - 3, AXIS[r / 4], 2 * (r & 3) - 3));
            if ((p & 3) < 3) continue;
            was = out; out = along; along = cb_go(was, -1, was, 0, was, 0);   /* round the corner */
        }
    }
    for (f = 0; f < CF_N; f++) for (i = 0; i < 8; i++) cb_find(f, i);
}

static void cb_shift(cube *c, int ring, int n)
{
    cb_tile t[16];
    int p;
    for (p = 0; p < 16; p++) t[p] = c->at[cb_ring[ring][p]];
    for (p = 0; p < 16; p++) c->at[cb_ring[ring][(p + n) & 15]] = t[p];
}

static inline int cb_wrap(int n) { n &= 15; return n > 8 ? n - 16 : n; }

/* a turn, written down. The same ring again is one turn and not two */
static void cb_do(cube *c, int ring, int n)
{
    cb_turn *last = c->turns ? &c->log[c->turns - 1u] : 0;
    uint32_t i;
    cb_shift(c, ring, n);
    if (last && last->ring == ring) {
        last->n = (int8_t)cb_wrap(last->n + n);
        if (!last->n) c->turns--;
        return;
    }
    if (c->turns == CB_LOG) {                                             /* an hour of it: the first half is forgotten, and cb_home puts right what that leaves */
        for (i = CB_LOG / 2; i < CB_LOG; i++) c->log[i - CB_LOG / 2] = c->log[i];
        c->turns = CB_LOG / 2;
    }
    if (cb_wrap(n)) c->log[c->turns++] = (cb_turn){ (int8_t)ring, (int8_t)cb_wrap(n) };
}

static cb_turn cb_back(cube *c)                                           /* the last turn, turned back */
{
    cb_turn t = c->log[--c->turns];
    t.n = (int8_t)-t.n;
    cb_shift(c, t.ring, t.n);
    return t;
}

static void cb_home(cube *c)                                              /* every sticker where it lives, with what it carries now */
{
    cb_tile t[CB_CELLS];
    int i;
    for (i = 0; i < CB_CELLS; i++) t[i] = c->at[i];
    for (i = 0; i < CB_CELLS; i++) c->at[t[i].id] = t[i];
    c->turns = 0;
}

/* a tap. A new hit takes the note of the nearest one before it on this face, so that it fits */
static void cb_tap(cube *c, int cell)
{
    cb_tile *t = &c->at[cell], *q;
    int i;
    if (t->hit) { t->hit = 0; return; }
    t->hit = 2;
    for (i = 1; i < 16; i++) {
        q = &c->at[(cell & ~15) | ((cell - i) & 15)];
        if (q->hit) { t->note = q->note; return; }
    }
}
#endif
