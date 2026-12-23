/* SPDX-License-Identifier: MPL-2.0 */
/* Three ideas from float-av, tried the FM-1's way: single floats, no libm in the sound, fixed memory, one sample at a
 * time. A listening test on the desktop, not a sketch: it has never run on an FM-1.
 *
 *   take     the hits start loose and a grid slowly takes them, then lets go   (taken_rain.py, _grid_drop)
 *   gutter   the same hits, every other four bars also ringing a tuned pipe    (taken_rain.py, gutter_ir)
 *   dice     one temperature picks the notes and pulls a drone together        (self_portrait_t0.py, softmax_T, l_choir)
 *
 * build: gcc -O2 -I PATH/TO/techno-firmware/parts gems.c -o gems ;  gems take out.raw [log]  (s16 stereo, 44.1 kHz) */
#include <stdio.h>
#include <string.h>
#include "p_math.h"
#include "p_kick.h"
#include "p_filter.h"

#define BPM 84.0f
#define STEP (P_SR * 60.0f / BPM / 4.0f)     /* samples a 16th */
#define TICK 32                               /* samples a control tick */
#define NV 12
#define NM 16
#define NC 6

static uint32_t mix(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static float h01(uint32_t a, uint32_t b) { return (float)(mix(mix(a * 0x9E3779B9u + 5u) ^ (b * 0x85EBCA6Bu)) >> 8) * (1.0f / 16777216.0f); }
static float hz(float note) { return 440.0f * p_exp2((note - 69.0f) * (1.0f / 12.0f)); }

/* ---- a drop: a sine that chirps up as it dies (a bubble), with a tick of noise on the front ---- */
typedef struct { uint32_t ph; float f, rise, env, fall, att, tick, amp, l, r; } drop;
static drop v[NV];
static int vn;
static uint32_t nz = 7;

static void drop_hit(float f, float ring_s, float rise, float amp, float pan)
{
    drop *d = &v[vn = (vn + 1) % NV];
    d->ph = 0; d->f = f; d->rise = rise; d->env = 1.0f; d->fall = p_fall(ring_s); d->att = 0.0f; d->tick = 1.0f;
    d->amp = amp; d->l = 0.5f * (1.0f - pan) + 0.2f; d->r = 0.5f * (1.0f + pan) + 0.2f;
}
static void drops_run(float *l, float *r)
{
    int i;
    float n;
    nz = nz * 1664525u + 1013904223u;
    n = (float)(int32_t)nz * (1.0f / 2147483648.0f);
    for (i = 0; i < NV; i++) {
        drop *d = &v[i];
        float y;
        if (d->env < 0.0005f)
            continue;
        d->ph += p_hz(d->f * (1.0f + d->rise * (1.0f - d->env)));
        d->att += 0.012f * (1.0f - d->att);
        y = d->amp * (p_sin(d->ph) * d->env * d->att + 0.10f * n * d->tick);
        d->env *= d->fall; d->tick = p_tidy(d->tick * 0.985f);
        *l += y * d->l; *r += y * d->r;
    }
}

/* ---- the gutter: sixteen tuned resonators, a beating pair on each of eight notes. A rotating pair of floats each ---- */
static float mx[NM], my[NM], mc[NM], ms[NM], mg[NM];
static void gutter_init(void)
{
    static const int note[8] = { 38, 45, 50, 53, 57, 60, 62, 65 };   /* D minor 7 over D2, all under 350 Hz */
    int i;
    for (i = 0; i < NM; i++) {
        float f = hz((float)note[i / 2]) * ((i & 1) ? 1.0016f : 0.9984f), k = p_fall(3.2f - 0.2f * (float)(i / 2));
        uint32_t w = p_hz(f);
        mc[i] = k * p_sin(w + 0x40000000u); ms[i] = k * p_sin(w); mg[i] = 0.0085f - 0.0003f * (float)(i / 2);
    }
}
static void gutter_run(float x, float *l, float *r)
{
    int i;
    for (i = 0; i < NM; i++) {
        float a = mc[i] * mx[i] - ms[i] * my[i] + x * mg[i], b = ms[i] * mx[i] + mc[i] * my[i];
        mx[i] = p_tidy(a); my[i] = p_tidy(b);
        if (i & 1) { *l += b; *r += 0.45f * b; } else { *r += b; *l += 0.45f * b; }
    }
}

/* ---- the take: each hit of a two-bar loop has a loose home and a grid home; q slides it, read live ---- */
static uint8_t fired[64];
static const int LADDER[8] = { 50, 57, 53, 60, 62, 57, 65, 48 };
static int is_hit(int s) { return (s * 7) % 32 < 7 || s == 11 || s == 22; }   /* nine hits in 32 */
static FILE *hits;
static void take_tick(float pos, float q)
{
    int g, g0 = (int)pos - 10;
    float loose = 1.0f - q * p_sqrt(p_sqrt(q + 1e-6f)) ;      /* near 1 - q^1.25: holds out, then lands */
    for (g = g0; g < g0 + 20; g++) {
        int s;
        float at, u, tgt, f;
        if (g < 0) continue;
        s = g & 31;
        if (!is_hit(s)) continue;
        at = (float)g + (h01(1, (uint32_t)s) - 0.5f) * 17.0f * loose;
        if (g == g0 + 19) fired[g & 63] = 0;                  /* seen for the first time */
        if (fired[g & 63] || pos < at) continue;
        fired[g & 63] = 1;
        if (hits) fprintf(hits, "%.2f %.3f %.3f\n", (double)(pos / 16.0f), (double)(pos - (float)g), (double)q);
        u = q;
        tgt = (float)LADDER[(s * 5) & 7];
        f = hz(tgt + (h01(2, (uint32_t)s) - 0.4f) * 26.0f * (1.0f - u));
        drop_hit(f, 0.030f + 0.32f * u * u, 0.5f * (1.0f - u), 0.62f - 0.16f * u,
                 (h01(3, (uint32_t)s) * 1.6f - 0.8f) * (1.0f - u) + (-0.7f + 1.4f * (float)(s & 15) / 15.0f) * u);
    }
}

/* ---- the dice: five costs, one temperature ---- */
static const uint8_t TIER[12] = { 0, 4, 3, 2, 4, 3, 4, 2, 3, 4, 3, 4 };       /* over D: root, out, scale, chord ... */
static const float COST[5] = { 0.0f, 0.05f, 0.35f, 0.8f, 1.8f };
static int dice(float T, float u)
{
    float w[5], sum = 0.0f;
    int i, t;
    for (i = 0; i < 5; i++) w[i] = p_exp2(-1.442695f * COST[i] / T);
#define W(n) w[(n) == 12 ? 0 : ((n) % 12 == 0 ? 1 : TIER[(n) % 12])]
    for (i = 0; i < 25; i++) sum += W(i);
    u *= sum;
    for (t = 0; t < 24; t++) { u -= W(t); if (u < 0.0f) break; }
    return t;
}
static float cn[NC];                                          /* the drone's voices, in notes */
static uint32_t cph[NC];

static float ramp(float x, const float *k, int n)             /* k: x0,y0,x1,y1 ... smooth between */
{
    int i;
    for (i = 0; i < n - 1; i++)
        if (x < k[2 * i + 2]) {
            float u = p_clamp((x - k[2 * i]) / (k[2 * i + 2] - k[2 * i]), 0.0f, 1.0f);
            u = u * u * (3.0f - 2.0f * u);
            return k[2 * i + 1] + u * (k[2 * i + 3] - k[2 * i + 1]);
        }
    return k[2 * n - 1];
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "take";
    int take = !strcmp(mode, "take"), gut = !strcmp(mode, "gutter"), dic = !strcmp(mode, "dice");
    static const float Q[] = { 0, 0, 4, 0, 14, 1, 22, 1, 30, 0.15f, 32, 0.15f };
    static const float T[] = { 0, 1.6f, 4, 1.6f, 14, 0.25f, 20, 0.06f, 22, 0.06f, 28, 0.6f, 32, 0.6f };
    static const float TARGET[NC] = { 38, 45, 50, 53, 57, 60 };
    int bars = gut ? 16 : 32, last = -1, i;
    uint32_t n = (uint32_t)((float)bars * 16.0f * STEP), k;
    p_kick kick;
    p_op dl, dr, gl;
    float lpc = p_op_coef(2200.0f), gain = 0.0f, duck = 0.0f, lev = 0.0f, q = 0.0f, t = 1.0f;
    FILE *f = argc > 2 ? fopen(argv[2], "wb") : NULL, *log = argc > 3 ? fopen(argv[3], "w") : NULL;
    if (!f || !(take || gut || dic)) { fprintf(stderr, "gems take|gutter|dice out.raw [log]\n"); return 1; }
    memset(&kick, 0, sizeof kick); kick.nz = 3;
    memset(&dl, 0, sizeof dl); memset(&dr, 0, sizeof dr); memset(&gl, 0, sizeof gl);
    if (!dic) hits = log;
    gutter_init();
    for (i = 0; i < NC; i++) cn[i] = 40.0f + 24.0f * h01(9, (uint32_t)i);
    for (k = 0; k < n; k++) {
        float pos = (float)k / STEP, l = 0.0f, r = 0.0f, wl = 0.0f, wr = 0.0f, y;
        int s = (int)pos;
        int16_t o[2];
        if (s != last) {
            last = s;
            if ((s & 3) == 0) { p_kick_strike(&kick, 1.0f, 150.0f, 43.0f, 0.018f, 0.13f, 1.4f, 0.35f); duck = 1.0f; }
            if (dic && h01(20, (uint32_t)(s & 63)) < 0.42f) {     /* the rhythm is fixed: a four-bar loop */
                int d = dice(t, h01(21, (uint32_t)(s & 63)));
                drop_hit(hz(38.0f + (float)d), 0.10f, 0.02f, 0.62f, h01(22, (uint32_t)(s & 15)) * 1.2f - 0.6f);
                if (log) fprintf(log, "%d %.3f %d\n", s, (double)t, d);
            }
        }
        if (k % TICK == 0) {
            q = gut ? 0.55f : ramp(pos / 16.0f, Q, 6);
            t = ramp(pos / 16.0f, T, 7);
            if (!dic) take_tick(pos, q);
            gain += 0.004f * ((gut ? (float)((s / 64) & 1) : 0.8f) - gain);
            if (dic && k % (TICK * 55) == 0)                      /* 25 times a second */
                for (i = 0; i < NC; i++) {
                    float pull = p_clamp((1.2f - t) * 0.06f, 0.003f, 0.08f), home = t < 0.12f ? 38.0f + 12.0f * (float)(i & 1) : TARGET[i];
                    cn[i] += (h01(30u + (uint32_t)i, k) - 0.5f) * 0.9f * t + pull * (home - cn[i]);
                }
        }
        duck *= 0.99985f;
        drops_run(&l, &r);
        l = p_op_lp(&dl, lpc, l); r = p_op_lp(&dr, lpc, r);
        if (!dic) {
            gutter_run(0.5f * (l + r), &wl, &wr);
            lev += 0.00002f * ((wl > 0.0f ? wl : -wl) - lev);     /* its own level, over about a second */
            wl *= 0.075f / (lev + 0.02f); wr *= 0.075f / (lev + 0.02f);
            l = 0.8f * l + gain * wl * (1.0f - 0.5f * duck); r = 0.8f * r + gain * wr * (1.0f - 0.5f * duck);
        } else
            for (i = 0; i < NC; i++) {
                cph[i] += p_hz(hz(cn[i]));
                y = 0.10f * p_sin(cph[i]) * (1.0f - 0.6f * duck);
                l += y * (i & 1 ? 1.0f : 0.5f); r += y * (i & 1 ? 0.5f : 1.0f);
            }
        y = 0.5f * p_kick_run(&kick);
        { float e = p_clamp((float)k / 8000.0f, 0, 1) * p_clamp((float)(n - k) / 60000.0f, 0, 1);
          o[0] = (int16_t)(30000.0f * e * p_soft(l + y)); o[1] = (int16_t)(30000.0f * e * p_soft(r + y)); }
        fwrite(o, 2, 2, f);
    }
    fclose(f);
    if (log) fclose(log);
    return 0;
}
