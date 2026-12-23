/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_look.h - how a cut is drawn: each hit is one cell of its lane's strip, in the manner of the toy it was cut from.
 * A look is a function of its cell and of how loud the cut is there now (k_cell.lit, measured, never an animation of its own);
 * it needs cv_rect(x, y, w, h, colour) and RGB(r, g, b), and nothing else: the same file draws on the FM-1 and on a web page. */
#ifndef K_LOOK_H
#define K_LOOK_H
#include "k_cuts.h"

typedef struct {
    int32_t x, y, w, h;                  /* its cell; a held one is as wide as it is held */
    float lit;                           /* 0..1: how loud it is here now */
    float weight;                        /* 0..1: a soft hit, a loud one */
    float dim;                           /* 0..1: light on the whole strip */
    uint8_t r, g, b;
    uint32_t seed, ms;                   /* what makes it differ from its neighbours; the clock */
} k_cell;

static uint16_t k_ink(const k_cell *q, float a)   /* its colour at a: 0 black, 1 itself, 2 white */
{
    float w = a > 1.0f ? a - 1.0f : 0.0f, k = a > 1.0f ? 1.0f : a < 0.0f ? 0.0f : a;
    w = w > 1.0f ? 1.0f : w;
    return RGB((int)(k * ((float)q->r + w * (255.0f - (float)q->r))), (int)(k * ((float)q->g + w * (255.0f - (float)q->g))), (int)(k * ((float)q->b + w * (255.0f - (float)q->b))));
}
static void k_disc(int32_t cx, int32_t cy, int32_t r, int32_t hole, uint16_t c)
{
    int32_t y, x, in;
    for (y = -r; y <= r; y++) {
        for (x = r; x * x + y * y > r * r + r; x--)
            ;
        in = -1;
        if (hole > 0 && y > -hole && y < hole)
            for (in = hole; in * in + y * y > hole * hole; in--)
                ;
        if (in < 0)
            cv_rect(cx - x, cy + y, 2 * x + 1, 1, c);
        else {
            cv_rect(cx - x, cy + y, x - in, 1, c);
            cv_rect(cx + in + 1, cy + y, x - in, 1, c);
        }
    }
}

static void k_look(int look, const k_cell *q)
{
    int32_t x = q->x, y = q->y, w = q->w, h = q->h, cx = x + w / 2, cy = y + h / 2, i, n, d;
    float on = q->lit > 1.0f ? 1.0f : q->lit, rest = (0.42f + 0.33f * q->weight) * q->dim, a = rest + on * (1.75f - rest);
    uint16_t c = k_ink(q, a), low = k_ink(q, 0.45f * a);
    switch (look) {
    case LK_DISC:                        /* a drum from the front: it swells as it is struck */
        n = (h < 44 ? h : 44) / 2;
        d = (int32_t)((float)n * (0.42f + 0.14f * q->weight + 0.36f * on) + 0.5f);
        k_disc(cx, cy, d + (int32_t)(1.0f + 0.12f * (float)h * on), d + 1, low);
        k_disc(cx, cy, d - 1, 0, c);
        if (d > 5)
            k_disc(cx, cy, d - 3, d - 4, low);
        break;
    case LK_EMBER:                       /* GNOMON: heat that rises from the foot of its strip */
        for (i = 0; i < h; i += 2) {
            float up = (float)i / (float)h, e = a * (1.0f - up * (1.25f - 0.85f * on - 0.2f * q->weight));
            if (e <= 0.02f)
                break;
            d = (int32_t)((float)w * 0.5f * (1.0f - 0.7f * up));
            cv_rect(cx - d, y + h - 2 - i, 2 * d, 2, k_ink(q, e * (1.0f - 0.3f * up)));
        }
        break;
    case LK_BLOCKS:                      /* WOE: the four shades of an ANSI block */
        n = on > 0.55f ? 4 : on > 0.25f ? 3 : q->weight > 0.7f ? 2 : 1;
        if (n == 4)
            cv_rect(x + 1, y + 1, w - 2, h - 2, c);
        else
            for (d = 0; d < h - 2; d += 2)
                for (i = (n == 3 ? 0 : (d >> 1 & 1) * (n == 1 ? 2 : 1)) * 2; i < w - 2; i += n == 1 ? 8 : 4) {
                    cv_rect(x + 1 + i, y + 1 + d, 2, 2, c);
                    if (n == 3 && (d >> 1 & 1))
                        cv_rect(x + 3 + i, y + 1 + d, 2, 2, c);
                }
        break;
    case LK_BAR:                         /* SINE WALL: a white bar, there or not */
        d = on > 0.3f ? w - 2 : 2 + (int32_t)(3.0f * q->weight);
        cv_rect(cx - d / 2, y, d, h, c);
        break;
    case LK_SPECK: {                     /* dust: some grains, thrown up as it is struck */
        n = 4 + (int32_t)(5.0f * q->weight) + w / 12 + h / 6;
        for (i = 0; i < n; i++) {
            float px = k_hash(q->seed, (uint32_t)i, 1u), py = k_hash(q->seed, (uint32_t)i, 2u);
            int32_t s = (on > 0.3f ? 2 : 1) + (h > 20 && !(i & 1));
            cv_rect(x + 1 + (int32_t)(px * (float)(w - 3)), y + h - 3 - (int32_t)((py * 0.5f + 0.5f * on * py + 0.1f) * (float)(h - 4)), s, s, i & 1 ? low : c);
        }
        break;
    }
    case LK_RING:                        /* a drop: rings that run out as it fades */
        n = (h < 48 ? h : 48) / 2 - 1;
        d = h / 12 > 3 ? 3 : h / 12;
        k_disc(cx, cy, 1 + d + (int32_t)(1.5f * q->weight), 0, c);
        if (on > 0.03f) {
            d = 2 + (int32_t)((float)n * (1.0f - on * on));
            k_disc(cx, cy, d, d - 1, c);
            if (d > 6)
                k_disc(cx, cy, d - 4, d - 5, low);
        }
        break;
    case LK_PIPE:                        /* SWEATBOX: a pipe on the wall, which swings as far as it rings */
        for (i = 0; i < h; i += 2) {
            d = (int32_t)(8.0f + 5.0f * on * p_sin((uint32_t)i * (0x80000000u / (uint32_t)h)) * p_sin(q->ms * 87300097u)) - 8;
            cv_rect(cx - 4 + d, y + i, 8, 2, low);
            cv_rect(cx - 2 + d, y + i, 2 + (on > 0.3f), 2, c);
        }
        cv_rect(cx - 5, y, 10, 2, c);
        cv_rect(cx - 5, y + h - 2, 10, 2, c);
        break;
    case LK_GROOVE:                      /* PLATTER: grooves, pushed apart where it is loud */
        for (i = 0; i < 3; i++) {
            int32_t at = cy + (i - 1) * (h / 5), j, k;
            for (j = 0; j < w; j += 2) {
                float s = p_sin((uint32_t)(x + j) * 0x0C000000u + q->ms * 21000037u + (uint32_t)i * 0x40000000u);
                k = (int32_t)(8.5f + (0.6f + 0.32f * (float)h * on) * s) - 8;
                cv_rect(x + j, at + k, 2, 1 + h / 18 + (i == 1 && on > 0.2f), i == 1 ? c : low);
            }
        }
        break;
    case LK_STRING:                      /* a string, held at both ends */
        for (d = 0; d < 2; d++)
            for (i = 0; i < w; i += 2) {
                float s = p_sin((uint32_t)i * (0x80000000u / (uint32_t)w)) * p_sin(q->ms * 61000043u + (uint32_t)d * 0x60000000u + (uint32_t)i * 0x02000000u);
                cv_rect(x + i, cy + (d ? 2 : -2) + (int32_t)(16.5f + 0.42f * (float)h * on * s) - 16, 2, d ? 1 : 2, d ? low : c);
            }
        break;
    case LK_RAMP:                        /* what leans in: thin, then thick */
    default:
        for (i = 0; i < w; i += 2) {
            float up = (float)(i + 2) / (float)w, s = 1.0f - up;
            s = 1.0f - s * s * s;
            s = i > w - 6 ? s * (float)(w - i) * (1.0f / 6.0f) : s;
            d = (int32_t)((float)h * (0.24f + 0.22f * q->weight + 0.5f * on) * s);
            cv_rect(x + i, cy - d / 2, 2, d + 1, k_ink(q, a * (0.4f + 0.6f * up)));
        }
        break;
    }
}
#endif
