/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_tile.h - a small hard room: a tiled basement. For short, airy hits that should be heard from the walls and not from the speaker.
 *   1. the SMEAR: each side's own dozen of reflections, scattered over up to 120 ms, faint, then thick, then faint: a hit has no front edge
 *   2. the ROOM: eight short lines in a loop (7 to 46 ms, by SIZE), each time round duller, some of them swaying
 *   3. the RING: two bare walls facing each other
 * Half the rate throughout. The two sides share nothing but the hit. Memory is the caller's: put it in the pool, zeroed. */
#ifndef K_TILE_H
#define K_TILE_H
#include "k_voice.h"

#define KB_LINES 8
#ifndef KB_LINE                          /* (a toy whose SIZE never passes 1 may ask for shorter ones first: 1150) */
#define KB_LINE 2100u                    /* the longest line: 1009 at twice the size, and its sway */
#endif
#define KB_EARLY 2750u                   /* 120 ms and a little */
#define KB_TAPS 12
#define KB_RINGN 700u
#define KB_AP (113u + 241u + 127u + 263u)
#define KB_TILE_FLOATS (KB_LINE * KB_LINES + 2u * KB_EARLY + 2u * KB_RINGN + KB_AP)
static const uint16_t KB_LEN[KB_LINES] = { 157, 211, 293, 389, 499, 641, 811, 1009 }, KB_APN[4] = { 113, 241, 127, 263 };

typedef struct {
    float *line[KB_LINES], *early[2], *ring[2], *ap[4];
    uint32_t w, ew, rw, aw[4], lfo[4], tick;
    float len[KB_LINES], to[KB_LINES], g[KB_LINES], d[KB_LINES];
    float spread, spread_to, damp, loose, swing, r, rn[2], rl[2], hp[2], lpin[2], y0[2], sway, lev;
    uint16_t tap[2][KB_TAPS];
    float tg[2][KB_TAPS];
} k_tile;

static inline void k_tile_init(k_tile *s, float *mem)
{
    int i;
    for (i = 0; i < KB_LINES; i++) { s->line[i] = mem; mem += KB_LINE; s->len[i] = (float)KB_LEN[i]; }
    for (i = 0; i < 2; i++) { s->early[i] = mem; mem += KB_EARLY; }
    for (i = 0; i < 2; i++) { s->ring[i] = mem; mem += KB_RINGN; }
    for (i = 0; i < 4; i++) { s->ap[i] = mem; mem += KB_APN[i]; s->lfo[i] = (uint32_t)i * 0x3A000000u; }
    s->spread = 400.0f;
}

/* smear_ms 0..120, time_ms: down 60 dB in (its lows), size 0.4..2, dull HZ, ring 0..1, sway 0..4.
 * Past 4000 ms the walls also let more of the top go round and the room gets louder: under a hit every 16th a longer tail alone is not heard.
 * Past 1 the sway is wider and quicker, and the sound swings from one side to the other. Up to there neither changes a thing */
static inline void k_tile_set(k_tile *s, float smear_ms, float time_ms, float size, float dull, float ring, float sway)
{
    int i;
    float e = 0.0f, over = p_clamp((time_ms - 4000.0f) * (1.0f / 20000.0f), 0.0f, 1.0f);
    s->spread_to = p_clamp(0.5f * P_SR * 0.001f * smear_ms, 40.0f, (float)(KB_EARLY - 4u));
    for (i = 0; i < KB_LINES; i++) {
        s->to[i] = p_clamp((float)KB_LEN[i] * size, 40.0f, (float)(KB_LINE - 60u));
        s->g[i] = p_exp2(-9.9658f * s->to[i] / (0.5f * P_SR * 0.001f * time_ms));
        e += s->g[i] * s->g[i] * 0.125f;
    }
    s->lev = p_sqrt(1.0f - 0.94f * e);   /* a long room is longer, not much louder */
    s->lev *= 1.0f + 1.5f * p_sqrt(over);
    s->damp = p_op_coef(2.0f * dull);
    s->loose = over > 0.0f ? p_op_coef(p_clamp(2.0f * dull * (1.0f + 3.0f * p_sqrt(over)), 0.0f, 20000.0f)) : s->damp;
    s->r = 0.88f * ring;
    s->rn[0] = p_clamp(171.0f * size, 20.0f, (float)(KB_RINGN - 2u));
    s->rn[1] = p_clamp(187.0f * size, 20.0f, (float)(KB_RINGN - 2u));
    s->swing = p_clamp((sway - 1.0f) * (1.0f / 3.0f), 0.0f, 1.0f);
    s->sway = 22.0f * p_clamp(sway, 0.0f, 1.0f) + 60.0f * s->swing;
}

static inline void kb_taps(k_tile *s)    /* where the reflections are, for the spread as it is now */
{
    int c, i;
    for (c = 0; c < 2; c++) {
        float e = 0.0f;
        for (i = 0; i < KB_TAPS; i++) {
            float t = ((float)i + 0.15f + 0.8f * k_hash((uint32_t)i, (uint32_t)c, 77u)) * (1.0f / (float)KB_TAPS), g = p_sqrt(t) * (1.0f - t) + 0.02f;
            s->tap[c][i] = (uint16_t)(1.0f + (float)(c ? 11 : 0) + (s->spread - 14.0f) * t);
            s->tg[c][i] = (k_hash((uint32_t)i, (uint32_t)c, 9u) < 0.5f ? -g : g);
            e += g * g;
        }
        e = 1.0f / p_sqrt(e);
        for (i = 0; i < KB_TAPS; i++)
            s->tg[c][i] *= e;
    }
}

/* n samples of a ring buffer of size len, the first of them at place `at`, times g, onto out */
static inline void kb_take(const float *b, uint32_t len, uint32_t at, float g, float *out, uint32_t n)
{
    uint32_t j;
    if (at + n <= len)
        for (j = 0; j < n; j++)
            out[j] += g * b[at + j];
    else
        for (j = 0; j < n; j++, at = at + 1u < len ? at + 1u : 0u)
            out[j] += g * b[at];
}

/* n (even, <= K_TICK) samples of what each side is given; writes the room alone to l and r. Half as many go round, and all of them
 * at once: no line is as short as that, so each step can take the whole piece before the next one does */
#define KB_HALF (K_TICK / 2u)
static __attribute__((noinline)) void k_tile_run(k_tile *s, const float *il, const float *ir, float *l, float *r, uint32_t n)
{
    float e[2][KB_HALF], y[KB_LINES][KB_HALF], sum[KB_HALF], o[KB_HALF];
    uint32_t j, m = n / 2u;
    int i, c;
    float kr = 0.55f * s->lev, ro = p_sqrt(1.0f - s->r * s->r);
    s->spread += 0.05f * (s->spread_to - s->spread);
    if (!(s->tick++ & 3u))
        kb_taps(s);
    for (i = 0; i < 4; i++)
        s->lfo[i] += (uint32_t)((float)n * (P_TURN / P_SR) * (0.23f + 0.17f * (float)i) * (1.0f + 2.0f * s->swing));
    for (c = 0; c < 2; c++) {            /* 1. the smear */
        const float *in = c ? ir : il;
        float *x = e[c], lp = s->lpin[c];
        uint32_t w = s->ew;
        for (j = 0; j < m; j++) {
            s->early[c][w] = 0.5f * (in[2u * j] + in[2u * j + 1u]);
            w = w + 1u < KB_EARLY ? w + 1u : 0u;
            *(volatile float *)&x[j] = 0.0f;   /* (a plain loop becomes memset) */
        }
        for (i = 0; i < KB_TAPS; i++) {
            uint32_t at = s->ew + KB_EARLY - s->tap[c][i];
            kb_take(s->early[c], KB_EARLY, at >= KB_EARLY ? at - KB_EARLY : at, s->tg[c][i], x, m);
        }
        for (i = 2 * c; i < 2 * c + 2; i++) {   /* twelve are few: two all-passes make them many */
            float *b = s->ap[i];
            uint32_t a = s->aw[i], len = KB_APN[i];
            for (j = 0; j < m; j++) {
                float d = b[a], v = x[j] - 0.58f * d;
                b[a] = p_tidy(v);
                x[j] = d + 0.58f * v;
                a = a + 1u < len ? a + 1u : 0u;
            }
            s->aw[i] = a;
        }
        for (j = 0; j < m; j++) {
            lp += s->damp * (x[j] - lp);
            x[j] = 0.35f * x[j] + 0.65f * lp;
        }
        s->lpin[c] = p_tidy(lp);
    }
    s->ew = s->ew + m < KB_EARLY ? s->ew + m : s->ew + m - KB_EARLY;
    for (j = 0; j < m; j++)
        *(volatile float *)&sum[j] = 0.0f;
    for (i = 0; i < KB_LINES; i++) {     /* 2. the room: what comes back on every line, */
        const float *b = s->line[i];
        float off, at, fr, d = s->d[i], g = s->g[i];
        uint32_t k, k1;
        /* (the walls move to where they are going, 0.9 of a sample a tick at the most: it bends and does not tear) */
        s->len[i] += p_clamp(0.02f * (s->to[i] - s->len[i]), -0.9f, 0.9f);
        off = s->len[i] + (i & 1 ? s->sway * (1.0f + p_sin(s->lfo[i >> 1])) : 0.0f);
        off = off < (float)(KB_LINE - 4u) ? off : (float)(KB_LINE - 4u);
        at = (float)s->w - off;
        at = at < 0.0f ? at + (float)KB_LINE : at;
        k = (uint32_t)at;
        fr = at - (float)k;
        k = k >= KB_LINE ? k - KB_LINE : k;
        for (j = 0; j < m; j++) {
            k1 = k + 1u < KB_LINE ? k + 1u : 0u;
            d += s->loose * (b[k] + fr * (b[k1] - b[k]) - d);
            y[i][j] = g * d;
            sum[j] += g * d;
            k = k1;
        }
        s->d[i] = p_tidy(d);
    }
    for (i = 0; i < KB_LINES; i++) {     /* and what goes in: a Householder mix, the left's hit into every other line, the right's into the rest */
        float *b = s->line[i];
        const float *x = e[i & 1];
        uint32_t w = s->w;
        for (j = 0; j < m; j++) {
            b[w] = p_tidy(0.7f * x[j] + y[i][j] - 0.25f * sum[j]);
            w = w + 1u < KB_LINE ? w + 1u : 0u;
        }
    }
    s->w = s->w + m < KB_LINE ? s->w + m : s->w + m - KB_LINE;
    for (c = 0; c < 2; c++) {            /* 3. the ring, and back up to the full rate, joined by straight lines */
        const float *a = y[c], *b = y[2 + c], *d = y[4 + c], *f = y[7 - c];
        float *out = c ? r : l, *rb = s->ring[c], rl = s->rl[c], hp = s->hp[c], y0 = s->y0[c];
        uint32_t w = s->rw, at = w + KB_RINGN - (uint32_t)s->rn[c];
        at = at >= KB_RINGN ? at - KB_RINGN : at;
        for (j = 0; j < m; j++) {
            float v = 0.55f * e[c][j] + kr * (a[j] - b[j] + d[j] - f[j]);
            rl += 0.6f * (rb[at] - rl);
            v = p_tidy(ro * v + s->r * rl);
            rb[w] = v;
            hp += 0.09f * (v - hp);      /* nothing under some 330 Hz: that is the kick's */
            o[j] = v - hp;
            w = w + 1u < KB_RINGN ? w + 1u : 0u;
            at = at + 1u < KB_RINGN ? at + 1u : 0u;
        }
        if (s->swing > 0.0f) {
            float v = 1.0f + (c ? -0.8f : 0.8f) * s->swing * p_sin(s->lfo[1]);
            for (j = 0; j < m; j++)
                o[j] *= v;
        }
        s->rl[c] = p_tidy(rl);
        s->hp[c] = p_tidy(hp);
        for (j = 0; j < m; j++) {
            out[2u * j] = 0.5f * (y0 + o[j]);
            out[2u * j + 1u] = y0 = o[j];
        }
        s->y0[c] = y0;
    }
    s->rw = s->rw + m < KB_RINGN ? s->rw + m : s->rw + m - KB_RINGN;
}
#endif
