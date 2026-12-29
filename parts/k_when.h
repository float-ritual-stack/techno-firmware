/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_when.h - WHEN a hit is not like the others, and what is different about it. The pattern is not touched: k_phrase.h says
 * what is written at a 16th, this says how that hit is played. No dice: the same take from the same place does the same.
 *
 * Three clocks, and they are not the same one:
 *   KW_BAR    16 16ths, whatever the pattern's length
 *   KW_LAP    once round the pattern's own loop (DRIPPING 11: eleven 16ths)
 *   KW_HIT    the hits that were really struck: not the ones a trim, a mute or a rule took out
 *   KW_FIRST  not a clock: the first hit since the sound came in
 * and a rule holds on the pass-th of every `of` of them, counted from 1. REST keeps it still for so many bars after it has done something.
 *
 * What starts the counting again: k_when_reset (a take arrives, the transport starts), another rule, another cut, another phrase.
 * What does not: a change of mode, and a mute. While a sound is muted its bars and laps go by and its hits are not counted; when it is
 * back, KW_FIRST holds again. While the pattern stutters or sticks (`held`) every hit is as written and nothing is counted.
 *
 * All of it is a function of the 16th and of four numbers a lane keeps, so PRE (did the last rule hold: `did`) and a neighbour's last hit
 * (`struck`) can become clocks of their own here, without anything else moving. */
#ifndef K_WHEN_H
#define K_WHEN_H
#include "k_voice.h"

enum { KW_NEVER, KW_BAR, KW_LAP, KW_HIT, KW_FIRST };
enum { KW_ONE, KW_ALL };                 /* the first hit of that bar or lap, or all of them */

/* how a hit goes to the echo and the room, in a byte: 0 as the lane sends it, else so many times that, by eighths up to 31.7 */
#define KW_X(x) ((uint8_t)(1.5f + 8.0f * (x)))
static inline float k_when_x(uint8_t code) { return code ? 0.125f * (float)(code - 1) : 1.0f; }
/* and what else is different: the low bits which of the hands plays it (0: nobody's in particular), the high one that it is not heard itself */
#define KW_HANDS 4
#define KW_HAND 0x0fu
#define KW_GONE 0x80u

typedef struct {
    uint8_t clock, pass, of, which, rest;   /* rest: bars */
    uint8_t echo, room;                  /* KW_X */
    uint8_t gone;                        /* 1: only its echo and its room are heard */
    uint8_t out;                         /* 1: it is not struck at all */
    uint8_t hands;                       /* so many hands take turns, a hit each, whatever the clock says. 0: one */
    uint8_t stands;                      /* the echo of a hit plays the next one, if that comes where the echo does. 1: and has its note; 2: whatever its note */
} k_rule;

typedef struct {
    const k_rule *rule, *had;            /* rule: yours to set. 0: every hit as written */
    int cut, phrase;
    uint32_t from, lap;                  /* the bar and the lap that count as the first */
    uint32_t hits, struck, fired, seen;  /* struck: the 16th of the last one. fired: the bar a rule last did something in. seen: the last pass it did, + 1 */
    uint32_t due;                        /* the 16th at which the echo plays a hit, if owed */
    float owed, len;                     /* how much of a hit will come back for it, in a room of 1, and how long a 16th was then */
    uint32_t stood;                      /* so many hits the echo has played, for a test and for the screen */
    uint8_t first, did, fresh;
} k_when;

typedef struct {                         /* what the band knows about it as it is read */
    uint32_t step, lap;
    int cut, phrase, held, heard;        /* held: a stutter. heard: it is not muted */
    int next;                            /* the next hit comes just where the echo does, with nothing in between: 1, and it has the same note: 2 */
    float len, room;                     /* a 16th, samples; the ROOM dial, which is how loud the echo is */
    float x, back;                       /* sent to the echo so many times harder, this much of the hit comes back, all told */
} k_moment;
typedef struct { uint8_t echo, room, how, out; } k_say;
#ifdef KW_LAB
static int kw_lab;
#endif

static inline void k_when_reset(k_when *w) { w->fresh = 1; w->owed = 0.0f; }

static inline int k_when_holds(const k_rule *r, const k_when *w, uint32_t bar, uint32_t lap)
{
    uint32_t n = r->clock == KW_BAR ? bar - w->from : r->clock == KW_LAP ? lap - w->lap : w->hits, of = r->of ? r->of : 1u;
    if (r->clock == KW_NEVER || (w->fired && bar + 1u - w->fired < r->rest))
        return 0;
    if (r->clock == KW_FIRST)
        return w->first;
    return n % of + 1u == r->pass && (r->clock == KW_HIT || r->which == KW_ALL || w->seen != n + 1u);
}

#define KW_ENOUGH 0.4f                   /* an echo stands in for a hit at no less than this much of it, -8 dB: else the hit is played as it is written, */
#define KW_AIM 0.7f                      /* is brought to this much if it can be, -3 dB, */
#define KW_MOST 24.0f                    /* no hit goes to the echo at more than so many times what is usual, */
#define KW_RAISE 2.5f                     /* and the echo is never turned up more than this for it, for that one 16th */

/* a written hit is about to be played: how */
static inline k_say k_when_ask(k_when *w, const k_moment *m)
{
    const k_rule *r = w->rule;
    const uint32_t bar = m->step >> 4;
    k_say s = { 0, 0, 0, 0 };
    int owed;
    if (r != w->had || m->cut != w->cut || m->phrase != w->phrase)
        k_when_reset(w);
    if (w->fresh) {
        w->had = r; w->cut = m->cut; w->phrase = m->phrase;
        w->from = bar; w->lap = m->lap;
        w->hits = w->fired = w->seen = 0;
        w->owed = 0.0f;
        w->first = 1; w->did = w->fresh = 0;
    }
    owed = w->owed > 0.0f && w->due == m->step && m->len > 0.99f * w->len && m->len < 1.01f * w->len && w->owed * m->room >= 0.9f * KW_ENOUGH;
    w->owed = 0.0f;
    if (!r || m->held)
        return s;
    if (!m->heard) { w->first = 1; return s; }
    if (owed) {                          /* the echo has this one */
        w->stood++;
        w->fired = bar + 1u;
        s.out = 1;
        return s;
    }
    w->did = (uint8_t)k_when_holds(r, w, bar, m->lap);
    if (w->did && !r->stands) {
        w->seen = (r->clock == KW_BAR ? bar - w->from : r->clock == KW_LAP ? m->lap - w->lap : w->hits) + 1u;
        w->fired = bar + 1u;
        s.echo = r->echo; s.room = r->room; s.out = r->out;
        s.how = r->gone ? KW_GONE : 0;
    } else if (w->did && m->next >= (r->stands == 1 ? 2 : 1) && m->back >= KW_ENOUGH) {
        s.echo = KW_X(m->x);
        w->owed = m->back / m->room;
#ifdef KW_LAB
        if (kw_lab) s.echo = 0;          /* (sketches/tenement/tests/echo.c: the same, and nothing in its place) */
#endif
        w->due = m->step + 3u;
        w->len = m->len;
    }
    if (s.out)
        return s;
    if (r->hands)
        s.how |= (uint8_t)(1u + w->hits % (r->hands < KW_HANDS ? r->hands : KW_HANDS));
    w->hits++;
    w->struck = m->step;
    w->first = 0;
    return s;
}
#endif
