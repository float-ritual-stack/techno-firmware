/* SPDX-License-Identifier: MPL-2.0 */
/* FLIP's joins: see core.h */
#include "core.h"

static float hold(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static float ease(float x)
{
    x = hold(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

void fl_init(fl_core *c, int16_t *echo)
{
    uint8_t *p = (uint8_t *)c;
    uint32_t i;
    for (i = 0; i < sizeof *c; i++)
        *(volatile uint8_t *)&p[i] = 0;
    for (i = 0; i < FL_ECHO; i++)
        *(volatile int16_t *)&echo[i] = 0;
    c->echo = echo;
    c->delay = c->delay_to = 4134.0f;
    c->amount = 0.7f;
    for (i = 0; i < FL_SCENES; i++)
        c->st[i].low = c->st[i].low_to = 1.0f;
}

void fl_tempo(fl_core *c, float bpm) { c->delay_to = hold(11025.0f * (bpm < 84.0f ? 30.0f : 45.0f) / bpm, 1000.0f, (float)FL_ECHO - 110.0f); }

void fl_low(fl_core *c, int i, float to, uint32_t n)
{
    fl_strip *s = &c->st[i];
    s->low_to = to;
    s->low_by = (to - s->low) / (float)(n ? n : 1u);
    if (!n)
        s->low = to;
}

int fl_idle(const fl_core *c, int i)
{
    const fl_strip *s = &c->st[i];
    return s->low >= 1.0f && s->low_to >= 1.0f && s->g >= 1.0f && s->c >= 1.0f && s->s <= 0.0f && c->loud < 0.0002f && c->pk <= 0.97f;
}

/* what went into the echo n rounds ago (n under FL_ECHO) */
static float ago(const fl_core *c, uint32_t n) { return (float)c->echo[c->w >= n ? c->w - n : c->w + FL_ECHO - n]; }

static int16_t q15(float x) { return (int16_t)(32767.0f * hold(x, -1.0f, 1.0f)); }

static float blur(int16_t *line, uint32_t *at, uint32_t n, float x)
{
    float d = (float)line[*at] * (1.0f / 32768.0f), v = x - 0.55f * d;
    line[*at] = q15(v);
    *at = *at + 1u < n ? *at + 1u : 0u;
    return d + 0.55f * v;
}

/* four samples of what was sent: once round */
static void room(fl_core *c, float x)
{
    float d = c->delay, f, a, b, y, o;
    uint32_t n;
    c->delay += hold(c->delay_to - d, -0.05f, 0.05f);   /* a tempo that glides bends it a little */
    n = (uint32_t)d;
    f = d - (float)n;
    a = ago(c, n);
    b = ago(c, n + 1u);
    y = (a + (b - a) * f) * (1.0f / 32768.0f);
    o = ago(c, n + 97u) * (1.0f / 32768.0f);   /* the other ear: 9 ms later */
    c->lp += 0.5f * (x + 0.62f * y - c->lp);            /* about 1.4 kHz a time round, and nothing under 170 Hz: the kick's room */
    c->hp += 0.09f * (c->lp - c->hp);
    c->echo[c->w] = q15(blur(c->ap2, &c->i2, FL_AP2, blur(c->ap1, &c->i1, FL_AP1, c->lp - c->hp)));
    c->w = c->w + 1u < FL_ECHO ? c->w + 1u : 0u;
    c->was[0] = c->out[0];
    c->was[1] = c->out[1];
    c->out[0] = y;
    c->out[1] = o;
    a = y < 0.0f ? -y : y;
    b = x < 0.0f ? -x : x;
    a = a > b ? a : b;
    c->loud = a > c->loud ? a : c->loud * 0.9997f;      /* falls 60 dB in two seconds */
}

void fl_mix(fl_core *c, const fl_in in[2], float *lr, uint32_t m)
{
    /* 180 Hz, two poles: what is under it can be taken out, and with none taken out it is the sample itself */
    const float g = 0.012823f, k = 1.4142f, a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2, per = 1.0f / (float)m;
    float send[2u * FL_CHUNK];
    uint32_t i;
    int n, ch;
    for (i = 0; i < 2u * m; i++)
        *(volatile float *)&send[i] = lr[i] = 0.0f;
    for (n = 0; n < 2; n++) {
        fl_strip *s;
        float u, gt, ct, st, dg, dc, ds;
        if (in[n].i < 0)
            continue;
        s = &c->st[in[n].i];
        u = hold(in[n].u, 0.0f, 1.0f);
        gt = ease(u * (1.0f / 0.65f));
        ct = 1.0f - hold(u * (1.0f / 0.6f), 0.0f, 1.0f);
        ct = 1.0f - ct;
        ct = 0.05f + 0.95f * ct * ct * ct;              /* from 360 Hz up to all of it */
        ct = u >= 0.6f ? 1.0f : ct;
        st = c->amount * (hold(1.5f * (1.0f - u), 0.0f, 1.0f) + in[n].more);
        dg = (gt - s->g) * per;
        dc = (ct - s->c) * per;
        ds = (st - s->s) * per;
        for (i = 0; i < m; i++) {
            s->g += dg;
            s->c += dc;
            s->s += ds;
            if (s->low != s->low_to) {
                s->low += s->low_by;
                if ((s->low_by >= 0.0f && s->low >= s->low_to) || (s->low_by < 0.0f && s->low <= s->low_to))
                    s->low = s->low_to;
            }
            for (ch = 0; ch < 2; ch++) {
                float l, x = in[n].x[2u * i + (uint32_t)ch], v3 = x - s->b[ch], v1 = a1 * s->a[ch] + a2 * v3, v2 = s->b[ch] + a2 * s->a[ch] + a3 * v3;
                s->a[ch] = 2.0f * v1 - s->a[ch];
                s->b[ch] = 2.0f * v2 - s->b[ch];
                l = k * v1 + v2;
                x -= l;
                s->d1[ch] += s->c * (x - s->d1[ch]);
                s->d2[ch] += s->c * (s->d1[ch] - s->d2[ch]);
                x = s->d2[ch] * s->g;
                lr[2u * i + (uint32_t)ch] += x + l * s->low;   /* the floor is all there or not there: it does not fade */
                l = l < 0.0f ? -l : l;
                s->floor = l > s->floor ? l : s->floor * 0.99995f;
                send[2u * i + (uint32_t)ch] += x * s->s;
            }
        }
        s->g = gt;
        s->c = ct;
        s->s = st;
    }
    for (i = 0; i < m; i++) {
        float f, p, q, t;
        c->sum += send[2u * i] + send[2u * i + 1u];
        if (++c->sub == 4u) {
            c->sub = 0;
            room(c, 0.125f * c->sum);
            c->sum = 0.0f;
        }
        f = 0.25f * (float)(c->sub + 1u);
        lr[2u * i] += c->was[0] + (c->out[0] - c->was[0]) * f;
        lr[2u * i + 1u] += c->was[1] + (c->out[1] - c->was[1]) * f;
        p = lr[2u * i] < 0.0f ? -lr[2u * i] : lr[2u * i];
        q = lr[2u * i + 1u] < 0.0f ? -lr[2u * i + 1u] : lr[2u * i + 1u];
        t = p > q ? p : q;
        c->pk = t > c->pk ? t : c->pk * 0.9999f;        /* two at once can be more than full: turned down together */
        if (c->pk > 0.97f) {
            t = 0.97f / c->pk;
            lr[2u * i] *= t;
            lr[2u * i + 1u] *= t;
        }
    }
}
