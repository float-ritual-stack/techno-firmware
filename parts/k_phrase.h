/* SPDX-License-Identifier: MPL-2.0 */
/* parts/k_phrase.h - when a cut is struck. A PHRASE is a line of text you can read, a character a 16th, up to 32 of them; its
 * length is its loop, so a phrase of 11 slides over one of 16:
 *     X loud   x a hit   o soft   ~ a hit that slides from the one before   - the one before, held   . nothing
 * and the notes its hits take in turn, in semitones over the key.
 * Reading one is a pure function of the 16th: nothing is kept, so it can be asked ahead (the screen), backwards, or late.
 * A NAME is a phrase too (its lane is KL_N: anybody's): the vowels of what is written on the board are the hits, a letter a 16th, and
 * k_read_in reads it for a lane, which gives each vowel its note there and says how slowly that lane spells.
 * What can be done to it without writing another: TURN it, SHORTen the loop, TRIM the least of its hits, cut or add one by hand; and in a toy
 * that has room (K_STEPS), draw on its steps: how hard, how high, and which of them slide (k_line). */
#ifndef K_PHRASE_H
#define K_PHRASE_H
#include "k_voice.h"
#include "k_cuts.h"

typedef struct { const char *name, *grid; uint8_t lane, nn; int8_t note[8]; } k_phrase;
#ifdef K_STEPS
/* what a hand has drawn on the steps. All 0: nothing, and it is played as written to the bit */
typedef struct {
    int8_t pitch[32];                    /* semitones over the note that is written */
    int8_t hit[32];                      /* how hard, 1..100; 0: as written. 80 is a plain hit, 92 a loud one, 40 a soft one */
    uint32_t slide;                      /* bits: that step is slid into */
    uint8_t pitch_n, hit_n, spare[2];    /* a row of its own length goes round by itself, a place a 16th, whatever the pattern does; 0: it is the pattern's own steps */
} k_line;
#endif
typedef struct {                         /* how it is read */
    int turn, loop;                      /* loop 0: its own */
    float trim;                          /* 0..1: this much of it is gone, the least of it first */
    uint32_t add, cut;                   /* bit i: a hit by hand, or one taken out, at place i of the loop */
#ifdef K_STEPS
    const k_line *line;                  /* or 0 */
#endif
} k_how;
#ifdef K_STEPS
#define K_READ_DRAWN int8_t pitch, hit; uint8_t slide;   /* of the hit that is read, as in a k_line */
#else
#define K_READ_DRAWN
#endif
typedef struct { char c; uint8_t at; int8_t note; uint8_t hold; uint32_t lap; uint8_t vowel; float part; K_READ_DRAWN } k_read_t;   /* c '.': nothing. hold: 16ths. vowel: 1..5, in a name. part: 0..1, of the one that THIN takes next */

static const k_phrase K_PHRASE[] = {
    { "FOUR", "X...x...x...x...", KL_FLOOR, 1, { 0 } },
    { "LEAN", "X...x...x...x.o.", KL_FLOOR, 1, { 0 } },
    { "LIMP", "X...x.....x.x...", KL_FLOOR, 1, { 0 } },
    { "DEMBOW", "X..x..x.X..x..x.", KL_FLOOR, 1, { 0 } },
    { "HALF TIME", "X.......x.o.....", KL_FLOOR, 1, { 0 } },

    { "OFF BEAT", "..x...x...x...x.", KL_LOW, 1, { 0 } },
    { "SWEATBOX 1", "..x...x...x..x..", KL_LOW, 1, { 0 } },
    { "SWEATBOX 2", "..xx..x...xx..x.", KL_LOW, 6, { 0, 0, 0, 0, 0, 3 } },
    { "STRETCHED", "X.~.x..x~.X..x~.", KL_LOW, 7, { 0, 12, 0, 3, 0, 0, -2 } },
    { "SHADOW", "...x..o..x....o.", KL_LOW, 4, { 0, 0, 3, -2 } },
    { "THREES", ".xxx.xxx.xxx.xxo", KL_LOW, 1, { 0 } },
    { "TWELVE", "x..x..o..x..", KL_LOW, 5, { 0, 0, 3, 0, 7 } },
    { "SEVEN", "x..x.o.", KL_LOW, 4, { 0, 0, 0, 3 } },
    { "HELD", "x---------------", KL_LOW, 1, { 0 } },
    { "HELD, MOVING", "x---------------", KL_LOW, 8, { 0, 0, 0, 0, 0, 0, 3, 3 } },
    { "BY THE BEAT", "x---x---x---x---", KL_LOW, 1, { 0 } },

    { "OFF BEATS", "..x...x...x...x.", KL_DUST, 1, { 0 } },
    { "FIVE", "x..x..x..x..x...", KL_DUST, 5, { 0, 3, 7, 12, 3 } },
    { "SEVEN OF 16", "o.x.x.xo.x.x.x..", KL_DUST, 4, { 0, 3, 7, 12 } },
    { "EVERY 16TH", "xoxoXoxoxoxoXoxo", KL_DUST, 1, { 0 } },
    { "GHOSTS", "..x.o.x...xo..x.", KL_DUST, 1, { 0 } },
    { "ELEVEN", "x..o..x..o.", KL_DUST, 4, { 0, 3, 7, 12 } },
    { "HARDLY", "....x.......x..o", KL_DUST, 1, { 0 } },

    { "DRIPPING 11", "x..x.o..x..", KL_VOICE, 7, { 0, 0, 3, 0, 7, 0, -2 } },
    { "FOUR IN A ROW", "x.x.x.x.........", KL_VOICE, 1, { 0 } },
    { "THREE NOTES", "x....x....x.....", KL_VOICE, 6, { 0, 3, 7, 0, 3, 5 } },
    { "CALLING", "x.....o.......x.", KL_VOICE, 7, { 7, 3, 0, 7, 3, 10, 5 } },
    { "SEVEN ROUND", "x..o...", KL_VOICE, 3, { 0, 7, 3 } },
    { "SKIN", "x.o.x..x.o..x.o.", KL_VOICE, 5, { 0, 5, 10, 3, 8 } },
    { "ONE, FAR OFF", "......x.........", KL_VOICE, 4, { 7, 10, 3, 5 } },

    { "KNOCK 14", "....x.......x.", KL_METAL, 2, { 0, 5 } },
    { "SIX", "x....o", KL_METAL, 2, { 0, 3 } },
    { "BACK OF IT", "....x.......x...", KL_METAL, 1, { 0 } },
    { "SINE WALL 7", "x.xx.x..x.x..x..", KL_METAL, 1, { 0 } },
    { "ONCE", "..........x.....", KL_METAL, 4, { 0, 3, 0, 7 } },
    { "FACTORY", "x..o..x..o..x.o.", KL_METAL, 5, { 0, 0, 5, 0, 7 } },
    { "THIRTEEN", "..x.....o..x.", KL_METAL, 3, { 0, 7, 3 } },

    { "ALL OF IT", "x---------------", KL_AIR, 1, { 0 } },
    { "SLOW TURN", "x---------------", KL_AIR, 8, { 0, 0, 3, 3, -2, -2, 0, 0 } },
    { "HALF A BAR", "x-------........", KL_AIR, 2, { 0, 3 } },
    { "UNDER THE KICK", "..x-..x-..x-..x-", KL_AIR, 1, { 0 } },
    { "SLABS", "XoxoxoxoXoxoxoxo", KL_AIR, 1, { 0 } },
    { "REACHING", "x-.x.x-.x.x-.x..", KL_AIR, 3, { 0, 0, 3 } },
    { "ANSWER", "........x-----..", KL_AIR, 4, { 0, 5, 3, 0 } },

    /* names: DEPARTURES' board (web/departures) */
    { "UNDERPASS", "x..x..x..", KL_N, 1, { 0 } },
    { "NOWHERE", ".x..x.x", KL_N, 1, { 0 } },
    { "THE POOL", "..x..xx.", KL_N, 1, { 0 } },
    { "WET CLOTH", ".x....x..", KL_N, 1, { 0 } },
    { "BOILER ROOM", ".xx.x...xx.", KL_N, 1, { 0 } },
    { "NIGHT BUS", ".x.....x.", KL_N, 1, { 0 } },
    { "DEAD AIR", ".xx..xx.", KL_N, 1, { 0 } },
    { "AFTERS", "x..x..", KL_N, 1, { 0 } },
    { "QUARRY", ".xx..x", KL_N, 1, { 0 } },
    { "KEBAB", ".x.x.", KL_N, 1, { 0 } },
    { "THE SEA", "..x..xx", KL_N, 1, { 0 } },
    { "LOW BLOW", ".x....x.", KL_N, 1, { 0 } },
    { "CAR PARK", ".x...x..", KL_N, 1, { 0 } },
    { "PIPE ORGAN", ".x.x.x..x.", KL_N, 1, { 0 } },
    { "SOMEWHERE DAMP", ".x.x..x.x..x..", KL_N, 1, { 0 } },
    { "THE LONG WAY", "..x..x....xx", KL_N, 1, { 0 } },
    { "COAT CHECK", ".xx....x..", KL_N, 1, { 0 } },
    { "SMOKING AREA", "..x.x...x.xx", KL_N, 1, { 0 } },
#ifdef K_DRUMS
    /* a drum's: all one bar long, so each hit is at the same place every time */
    { "HOLD IT", "....X..o.o..X...", KL_METAL, 1, { 0 } },
    { "HANDS", "..xo..x...xo..x.", KL_METAL, 6, { 5, 5, 0, 5, 5, 0 } },
    { "THREE TOMS", "...x..x.......x.", KL_METAL, 3, { 0, 0, 5 } },
#endif
};
#define K_PHRASES ((int)(sizeof K_PHRASE / sizeof K_PHRASE[0]))
static inline int k_phrase_first(int lane) { int i; for (i = 0; i < K_PHRASES && K_PHRASE[i].lane != lane; i++) { } return i; }
static inline int k_phrase_count(int lane) { int i, n = 0; for (i = 0; i < K_PHRASES; i++) n += K_PHRASE[i].lane == lane; return n; }

static inline int k_length(const k_phrase *p) { int n = 0; while (n < 32 && p->grid[n]) n++; return n; }   /* (the bound also keeps gcc from calling strlen: the FM-1 has none) */
static inline int k_is_hit(char c) { return c == 'X' || c == 'x' || c == 'o' || c == '~'; }

/* place i as a hand has left it, before anything is trimmed */
static inline char k_written(const k_phrase *p, int len, const k_how *h, int i)
{
    char c = i < len ? p->grid[i] : '.';
    if (h->cut >> i & 1u)
        return '.';
    if (h->add >> i & 1u && !k_is_hit(c))
        return 'x';
    return c;
}

/* how much a hit is missed if it goes: the loud ones and the ones on the beat are the last to */
static inline float k_weight(char c, int i)
{
    return (c == 'X' ? 3.0f : c == 'o' ? 1.0f : 2.0f) + (i % 16 == 0 ? 1.2f : i % 4 == 0 ? 0.6f : i % 2 == 0 ? 0.25f : 0.0f) + 0.2f * k_hash((uint32_t)i, 5u, 9u);
}

#ifdef K_STEPS
static inline int k_row_at(uint32_t n, int own, int i) { return (own ? (int)(n % (uint32_t)own) : i) & 31; }   /* which place of a row is read at 16th n, where the pattern is at its place i */
static inline float k_hard(int hit) { return 0.0125f * (float)hit; }
static inline int k_hit_of(char c) { return c == 'X' ? 92 : c == 'o' ? 40 : 80; }   /* where a row begins: what is written, as it would be drawn */
/* the same as k_weight, for one a hand has drawn: it weighs what is drawn, on the same scale: at an o's, an x's or an X's place, exactly what they do. Quieter than an o, the beat it is on hardly saves it */
static inline float k_weight_drawn(int hit, int i)
{
    const float v = k_hard(hit);
    return (v < 1.0f ? 2.0f * v : 2.0f + (v - 1.0f) * (1.0f / 0.15f)) + (v < 0.5f ? 2.0f * v : 1.0f) * (k_weight('o', i) - 1.0f);
}
static inline float k_weighs(const k_how *h, char c, int j, uint32_t n)   /* place j of the loop, which comes at 16th n */
{
    const int hit = h->line ? h->line->hit[k_row_at(n, h->line->hit_n, j)] : 0;
    return hit ? k_weight_drawn(hit, j) : k_weight(c, j);
}
#else
#define k_weighs(h, c, j, n) k_weight(c, j)
#endif

/* what is played at 16th n since the start (n may be anything) */
static inline void k_read(const k_phrase *p, const k_how *h, uint32_t n, k_read_t *o)
{
    int len = k_length(p), loop = h->loop > 0 && h->loop < 33 ? h->loop : len, i, j, hits = 0, over = 0, before = 0, keep;
    uint32_t at = n + (uint32_t)(((h->turn % loop) + loop) % loop);
    float w;
    char c;
    i = (int)(at % (uint32_t)loop);
    o->lap = at / (uint32_t)loop;
    o->at = (uint8_t)i;
    o->note = 0;
    o->vowel = 0;
    o->hold = 0;
    o->part = 1.0f;
    o->c = c = k_written(p, len, h, i);
    if (!k_is_hit(c)) {
        o->c = '.';
        return;
    }
    w = k_weighs(h, c, i, n);
    for (j = 0; j < loop; j++) {
        char d = k_written(p, len, h, j);
        if (!k_is_hit(d))
            continue;
        hits++;
        before += j < i;
        over += k_weighs(h, d, j, n + (uint32_t)(j - i)) > w;
    }
    keep = (int)((float)hits * (1.0f - h->trim) + 0.999f);
    if (over >= keep) {
        o->c = '.';
        return;
    }
    w = (float)hits * (1.0f - h->trim) - (float)over;
    o->part = w < 1.0f ? w : 1.0f;       /* (it goes quieter before it goes: no steps in the dial. A name has three hits or so) */
    o->note = p->note[(o->lap * (uint32_t)hits + (uint32_t)before) % p->nn];
#ifdef K_STEPS
    o->pitch = o->hit = 0; o->slide = 0;
    if (h->line) {
        o->pitch = h->line->pitch[k_row_at(n, h->line->pitch_n, i)];
        o->hit = h->line->hit[k_row_at(n, h->line->hit_n, i)];
        o->slide = h->line->slide >> i & 1u;
    }
#endif
    for (o->hold = 1; i + o->hold < loop && k_written(p, len, h, i + o->hold) == '-'; o->hold++)
        ;
}

static inline int k_vowel(char c) { return c == 'A' ? 1 : c == 'E' ? 2 : c == 'I' || c == 'Y' ? 3 : c == 'O' ? 4 : c == 'U' ? 5 : 0; }
static inline int k_is_name(const k_phrase *p) { return p->lane == KL_N; }
/* how slowly a lane spells a name: a letter is 1 << this 16ths. Drums rattle it off, what has a note takes two, a hum four */
static inline int k_spells(const k_phrase *p, int lane) { return !k_is_name(p) ? 0 : lane == KL_VOICE ? 1 : lane == KL_AIR ? 2 : 0; }

/* the same, as a lane plays it: a name's vowels have notes there, and a LOW comes round with the bar whatever its name is */
static inline void k_read_in(const k_phrase *p, int lane, const k_how *h, uint32_t n, k_read_t *o)
{
    static const int8_t NOTE[KL_N][5] = { { 0 }, { 0, 3, 5, 0, -2 }, { 0, 3, 7, 12, 3 }, { 0, 3, 7, -2, -5 }, { 0, 5, 10, -5, -9 }, { 0, 3, 7, 0, -2 } };
    int slow = k_spells(p, lane), i;
    k_how own;
    if (!k_is_name(p)) {
        k_read(p, h, n, o);
        return;
    }
    own.turn = h->turn; own.trim = h->trim; own.add = h->add; own.cut = h->cut;
    own.loop = h->loop ? h->loop : lane == KL_LOW ? 16 : 0;
#ifdef K_STEPS
    own.line = h->line;
#endif
    k_read(p, &own, n >> slow, o);
    if (o->c == '.')
        return;
    if (n & ((1u << slow) - 1u)) {       /* the rest of a letter that lasts longer than a 16th */
        o->c = '.';
        return;
    }
    for (i = o->at < k_length(p) ? o->at : k_length(p) - 1; i > 0 && !k_vowel(p->name[i]); i--)
        ;                                /* (a hit by hand on a consonant says the vowel before it) */
    o->vowel = (uint8_t)(k_vowel(p->name[i]) ? k_vowel(p->name[i]) : 1);
    o->note = NOTE[lane < KL_N ? lane : 0][o->vowel - 1];
    for (i = 1; lane == KL_AIR && o->at + i < k_length(p) && !k_is_hit(p->grid[o->at + i]); i++)
        ;                                /* (a hum holds a vowel till the next) */
    o->hold = (uint8_t)(i << slow);
}
#endif
