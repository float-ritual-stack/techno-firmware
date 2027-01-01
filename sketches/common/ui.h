/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/ui.h - what every toy with an app of its own shares: the core and the way its sound goes out, words, dials' dots,
 * the speed of a spun knob, and the answers to the host's "expect". It replaces app.h and fastmath.h at the top of an app.c.
 * ui_note.h is the part that needs the toy's own `ui`. */
#pragma once
#include "app.h"
#include "fastmath.h"
#include "p_math.h"

/* -------------------------------------------------------- the audio interrupt's --- */
static sk_core core;                     /* the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS > 0 ? SK_MEM_FLOATS : 1] PLAT_POOL;   /* big memory: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

/* the end of every app_render: n frames of the core, at MASTER's gain (full scale is 2^23) */
static void sound_out(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    while (done < n) {
        uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        sk_render(&core, sk_buf, m);
        for (i = 0; i < 2u * m; i++) {
            float x = sk_buf[i];
            if (!(i & 1u))
                gain_now += (gain - gain_now) * 0.004f;
            if (!(x - x == 0.0f)) {      /* NaN or infinity: silence, never an undefined cast */
                out_bad++;
                x = 0.0f;
            }
            if (hush)
                x = 0.0f;
            if (x > 0.001f || x < -0.001f)
                out_sound = 1;
            if (x >= 1.0f || x <= -1.0f)
                out_clips++;
            x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
            lr[2u * done + i] = (int32_t)(x * gain_now);
        }
        done += m;
    }
    shown_step = sk_step(&core);
}

void app_panic(void) { hush = 1; }

/* ------------------------------------------------------------------- words --- */
static inline int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }   /* signed: a time kept as plat_ms() | 1u can be 1 ms ahead */

static inline char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}

static inline char *put_split(char *b, const char *s)   /* a new line for every word */
{
    while (*s)
        *b++ = *s == ' ' ? '|' : *s, s++;
    *b = 0;
    return b;
}

static char *put_n(char *b, int32_t v, int dec)   /* dec: how many of its digits are decimals */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
        if (n == dec)
            t[n++] = '.';
    } while ((u || (dec && n < dec + 2)) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

/* a value's name as it is said: "kick.click-tone" is KICK CLICK TONE */
static inline char *put_words(char *b, const char *s)
{
    for (; *s; s++)
        *b++ = *s == '.' || *s == '-' ? ' ' : *s >= 'a' && *s <= 'z' ? (char)(*s - 32) : *s;
    *b = 0;
    return b;
}

/* a line of web_labels: which control (w white, k black, b button, e encoder), its number, its state; then its words */
static inline char *put_who(char *b, char kind, int i, int state)
{
    *b++ = kind;
    return put_s(put_n(put_s(put_n(b, i, 0), " "), state, 0), " ");
}

void app_say(const char *a, const char *b)   /* to a screen reader only */
{
    char t[80];
    uint32_t i = 0, j;
    if (!ann_on())
        return;
    for (j = 0; a && a[j] && i < 78u; j++)
        t[i++] = a[j];
    if (b && b[0] && i < 78u)
        t[i++] = ' ';
    for (j = 0; b && b[j] && i < 78u; j++)
        t[i++] = b[j];
    t[i] = 0;
    ann_say(t, 0, ANN_NOW);
}

static inline int len_of(const char *s) { int n = 0; while (n < 200 && s[n]) n++; return n; }

/* ------------------------------------------------------------------- hands --- */
static struct { int32_t id; uint32_t at; float speed, owed; } spin = { -1, 0, 0.0f, 0.0f };   /* the dial last turned; clicks a second; the part of a step owed */

/* e clicks of dial id as steps, of the `all` it has: a slow hand gets one for one, a spun knob covers its range in some 36 clicks
 * (tuned on lf1m's hands, for GNOMON) */
static inline int32_t spun(int32_t id, int32_t e, int32_t all)
{
    uint32_t now = plat_ms(), dt = now - spin.at;
    float most = (float)all * (1.0f / 36.0f), x;
    int32_t n;
    if (spin.id != id || dt > 120u || (float)e * spin.speed < 0.0f)   /* another dial, a rest, a turn back: from slow */
        spin.speed = spin.owed = 0.0f;
    else
        spin.speed += 0.5f * ((float)e * 1000.0f / (float)(dt < 8u ? 8u : dt) - spin.speed);
    spin.id = id;
    spin.at = now;
    x = ((spin.speed < 0.0f ? -spin.speed : spin.speed) - 35.0f) * (1.0f / 75.0f);
    if (most <= 1.0f || x <= 0.0f) {
        spin.owed = 0.0f;
        return e;
    }
    spin.owed += (float)e * (1.0f + (most - 1.0f) * (x > 1.0f ? 1.0f : x));
    n = (int32_t)spin.owed;
    spin.owed -= (float)n;
    return n;
}

static inline int within(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#ifdef SK_DEEP
static inline int hold_in(int p, int v) { return within(v, SK_PAR[p].lo, SK_PAR[p].hi); }   /* value p as far as it goes */
#endif

/* ------------------------------------------------------------------ screen --- */
/* a line w wide, and a round thing */
static inline void stroke(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, n = ax > ay ? ax : ay, i;
    if (!n)
        cv_rect(x0, y0, w, w, c);
    for (i = 0; i < n; i++)
        cv_rect(x0 + (dx * i * 2 + (dx < 0 ? -n : n)) / (2 * n), y0 + (dy * i * 2 + (dy < 0 ? -n : n)) / (2 * n), w, w, c);
}

static inline void ball(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t w = (int32_t)p_sqrt((float)(r * r + r - y * y));
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

/* a dot of a dial's ring: i 0..135, 2 degrees a step, 270 from the lower left; r in half pixels; w its side */
static inline void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

/* s in lines no wider than w, h apart; where the next would be */
static inline int32_t wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, int32_t h, const char *s, uint16_t c)
{
    char t[64];
    while (*s) {
        int n = 0, end = 0;
        while (s[n] && n < 62) {
            t[n] = s[n];
            t[++n] = 0;
            if (s[n] == ' ' || !s[n]) {
                if (text_w(f, t) > w)
                    break;
                end = n;
            }
        }
        end = end ? end : n;
        t[end] = 0;
        cv_text(x, y, f, t, c);
        y += h;
        s += end;
        while (*s == ' ')
            s++;
    }
    return y;
}

#ifdef PLAT_HOST
/* ------------------------------------------- the host's "expect", in tests/basic.txt --- */
typedef struct { const char *name; int is; } sk_fact;
#define EXPECT(what, got, facts) expect_fact(what, got, facts, (int)(sizeof(facts) / sizeof((facts)[0])))

static int expect_fact(const char *what, int *got, const sk_fact *own, int n)   /* the toy's own facts, and those every toy has */
{
    const sk_fact all[] = { { "step", shown_step }, { "sound", (int)out_sound }, { "clips", (int)out_clips }, { "bad", (int)out_bad } };
    int i;
    for (i = 0; i < n + 4; i++) {
        const sk_fact *f = i < n ? &own[i] : &all[i - n];
        if (!strcmp(what, f->name)) {
            *got = f->is;
            return 1;
        }
    }
    return 0;
}

/* how many of the values 0..values-1 have a dial on some page; dial_at says which one knob k of a page turns */
static inline int reached(int (*dial_at)(int page, int k), int pages, int values)
{
    int p, i, n = 0;
    for (p = 0; p < values; p++) {
        int has = 0;
        for (i = 0; i < 4 * pages; i++)
            has |= dial_at(i / 4, i % 4) == p;
        n += has;
    }
    return n;
}
#endif
