/* SPDX-License-Identifier: MPL-2.0 */
/* WOE's sound core. See core.h. The rules of the five genres, their numbers and the hash are the w0e Chronicles page's (its Web
 * Audio voices, made again here a sample at a time). */
#include "core.h"
#include "art.h"

#define ROOM_GAIN 0.12f                  /* level with the page's own room: the sides of five pieces within 1 dB of its render */

const char *const SK_KNOB[] = { "CUTOFF", "READS", "TIDE", "ROOM" };
const float SK_DEF[] = { 0.1164f, 0.6f, 0.5916f, 0.33333f };

#define FREE 0, 0, 0
#define NEEDS(p, not, use) 1 + (p), (not), (use)
const sk_par SK_PAR[SK_DEEP] = {
    { "cutoff", "Hz", "HOW DARK THE RUBBER IS", 90, 4000, 140, 0, NEEDS(K_LEVEL, 999, 0) },
    { "reads", "%", "HOW MUCH OF THE ART IS PLAYED", 0, 100, 60, 0, FREE },
    { "tide", "Hz", "HOW FAR THE SLOW TIDE OPENS THE RUBBER", 0, 2000, 700, 0, FREE },
    { "room", "%", "HOW MUCH OF THE ROOM YOU HEAR", 0, 300, 100, 0, FREE },

    { "piece", "", "WHICH PIECE IS THE SCORE", 0, WOE_PIECES, 0, 0, FREE },
    { "genre", "", "WHO PLAYS WHICH CHARACTER", 0, WOE_GENRES - 1, 0, 0, FREE },
    { "tempo", "BPM", "HOW FAST. EACH PIECE BRINGS ITS OWN", 70, 150, 126, 0, FREE },
    { "key", "", "THE NOTE IT SITS ON. ITS MAIN COLOUR PICKS IT", 0, 11, 2, 0, FREE },
    { "swing", "%", "HOW LATE EVERY OTHER 16TH IS", 0, 60, 0, 0, FREE },
    { "loop", "", "HOW MANY ROWS GO ROUND", 0, 4, 0, 0, FREE },
    { "slip", "%", "0 IS THE ART, EXACTLY. MORE SLIPS OFF IT", 0, 100, 30, 0, NEEDS(A_LOOP, 9, 4) },
    { "next", "", "0 STAYS HERE. MORE, AND THE NEXT PIECE COMES SOONER", 0, 4, 0, 0, NEEDS(A_PIECE, 99, 6) },
    { "fade", "%", "HOW FAR THE PARTS SINK AND COME BACK OVER THE KICK", 0, 100, 60, 0, FREE },
    { "fade.bars", "", "HOW LONG A PART TAKES TO GO AND COME BACK", 4, 64, 24, 0, FREE },
    { "tide.bars", "", "HOW LONG THE TIDE TAKES", 1, 64, 16, 0, NEEDS(W_TIDE, 0, 1500) },
    { "drop.bars", "", "HOW MANY BARS THE KICK TAKES OFF. 0: IT STAYS", 0, 16, 0, 0, NEEDS(A_PIECE, 99, 18) },
    { "drop.every", "", "HOW OFTEN IT GOES", 4, 64, 16, 0, NEEDS(D_BARS, 0, 4) },
    { "drop.sub", "%", "THE LONG LOW HIT AS THE FLOOR GOES", 0, 300, 100, 0, NEEDS(D_BARS, 0, 12) },

    { "kick.start", "Hz", "WHERE THE KICK FALLS FROM. HIGHER KNOCKS HARDER", 50, 800, 120, 0, FREE },
    { "kick.rest", "Hz", "THE LOW NOTE THE KICK LANDS ON", 28, 90, 40, 0, FREE },
    { "kick.drop", "ms", "HOW LONG THE PITCH TAKES TO FALL", 5, 300, 110, 0, FREE },
    { "kick.length", "ms", "HOW LONG IT RINGS", 60, 1500, 550, 0, FREE },
    { "kick.click", "%", "A TICK ON THE FRONT OF IT", 0, 100, 18, 0, FREE },
    { "kick.drive", "x", "HOW HARD IT IS PUSHED. MORE IS ROUGHER", 10, 80, 10, 1, FREE },
    { "kick.room", "%", "HOW MUCH KICK GOES IN THE ROOM", 0, 100, 8, 0, FREE },
    { "kick.level", "%", "HOW LOUD THE KICK IS", 0, 150, 90, 0, FREE },

    { "rubber.squelch", "dB", "THE PEAK AT THE FILTER'S EDGE", 0, 30, 22, 0, FREE },
    { "rubber.length", "%", "HOW LONG A NOTE IS, IN PARTS OF A 16TH", 20, 400, 130, 0, FREE },
    { "rubber.slide", "ms", "HOW SLOWLY IT BENDS FROM NOTE TO NOTE", 1, 400, 60, 0, FREE },
    { "rubber.accent", "%", "HOW HARD A SOLID BLOCK HITS", 0, 200, 100, 0, NEEDS(A_PIECE, 99, 18) },
    { "rubber.bright", "Hz", "HOW MUCH A FULL ROW OPENS IT", 0, 3000, 300, 0, FREE },
    { "rubber.tune", "st", "THE RUBBER, UP OR DOWN", -12, 24, 0, 0, FREE },
    { "rubber.echo", "%", "HOW MUCH RUBBER GOES IN THE ECHO", 0, 100, 35, 0, FREE },
    { "rubber.room", "%", "HOW MUCH RUBBER GOES IN THE ROOM", 0, 100, 45, 0, FREE },
    { "rubber.level", "%", "HOW LOUD THE RUBBER IS", 0, 200, 100, 0, FREE },
    { "marks", "%", "HOW LOUD LINES, DOTS AND LETTERS PLAY", 0, 200, 140, 0, FREE },

    { "clicks.tone", "st", "ALL THE CLICKS, DULLER OR BRIGHTER", -36, 24, 0, 0, NEEDS(L_LEVEL, 999, 0) },
    { "clicks.length", "%", "HOW LONG THE CLICKS ARE", 20, 800, 100, 0, NEEDS(L_LEVEL, 999, 0) },
    { "clicks.room", "%", "HOW MUCH CLICK GOES IN THE ROOM", 0, 200, 25, 0, NEEDS(C_LEVEL, 0, 1600) },
    { "clicks.echo", "%", "HOW MUCH CLICK GOES IN THE ECHO", 0, 100, 50, 0, NEEDS(C_LEVEL, 0, 1600) },
    { "clicks.level", "%", "HOW LOUD THE CLICKS ARE", 0, 1600, 400, 0, FREE },

    { "drips.tune", "st", "THE DRIPS, UP OR DOWN", -24, 24, 0, 0, NEEDS(V_LEVEL, 0, 300) },
    { "drips.length", "ms", "HOW LONG A DRIP IS", 10, 1000, 90, 0, NEEDS(V_LEVEL, 0, 300) },
    { "drips.echo", "%", "HOW MUCH DRIP GOES IN THE ECHO", 0, 150, 100, 0, NEEDS(V_LEVEL, 0, 300) },
    { "drips.level", "%", "HOW LOUD THE DRIPS ARE", 0, 300, 100, 0, FREE },

    { "echo.time", "/16", "HOW LATE THE ECHO IS", 1, 4, 3, 0, FREE },
    { "echo.repeats", "%", "HOW MUCH OF IT COMES ROUND AGAIN", 0, 95, 55, 0, FREE },
    { "echo.tone", "Hz", "EACH REPEAT LOSES WHAT IS OVER THIS", 200, 6000, 2400, 0, FREE },
    { "echo.level", "%", "HOW LOUD THE ECHO IS", 0, 150, 50, 0, FREE },

    { "room.length", "s", "HOW LONG THE ROOM TAKES TO DIE", 3, 120, 26, 1, FREE },
    { "room.tone", "Hz", "HOW BRIGHT THE ROOM IS", 300, 6000, 2600, 0, FREE },
    { "room.low-cut", "Hz", "WHAT THE ROOM LETS GO UNDER", 30, 800, 180, 0, FREE },

    { "head", "", "WHERE THE PARTS READ THE ROW FROM", 0, WOE_SHAPES - 1, 0, 0, FREE },
    { "head.bend", "", "HOW FAR IT BENDS, IN STEPS", 0, 8, 3, 0, NEEDS(H_SHAPE, 0, H_SLANT) },
    { "stutter", "%", "HOW MANY BARS TRIP OVER THEIR OWN END", 0, 100, 0, 0, FREE },
    { "stutter.size", "", "HOW LONG THE BIT IS THAT REPEATS", 0, 4, 0, 0, NEEDS(H_STUT, 0, 100) },
};

/* the genres, where they are not latex (SK_PAR's defaults): minimal, house, electro, acid */
static const struct { uint8_t p; int16_t v[4]; } STOCK[] = {
    { W_CUT, { 120, 220, 300, 260 } }, { W_READS, { 55, 80, 100, 100 } }, { W_TIDE, { 0, 0, 0, 1600 } },
    { A_SWING, { 7, 7, 0, 0 } }, { D_SUB, { 0, 0, 0, 0 } },
    { K_START, { 130, 150, 110, 150 } }, { K_REST, { 46, 44, 38, 44 } }, { K_LENGTH, { 300, 420, 650, 420 } }, { K_ROOM, { 0, 0, 0, 0 } },
    { K_LEVEL, { 95, 100, 100, 100 } }, { K_CLICK, { 12, 8, 8, 8 } },
    { L_RES, { 2, 9, 6, 16 } }, { L_LENGTH, { 80, 90, 70, 90 } }, { L_BRIGHT, { 500, 1400, 900, 900 } },
    { L_ECHO, { 0, 0, 0, 10 } }, { L_ROOM, { 0, 0, 0, 0 } }, { L_MARKS, { 0, 0, 0, 0 } },
    { C_LEVEL, { 100, 100, 100, 100 } }, { C_ROOM, { 0, 0, 0, 0 } }, { C_ECHO, { 30, 0, 0, 0 } },
    { V_LENGTH, { 70, 70, 50, 70 } }, { E_FEED, { 48, 40, 40, 40 } },
};

int woe_pieces(void) { return WOE_PIECES; }

int woe_index(const woe_scrap *s, int id)
{
    int i;
    for (i = 0; i < s->n; i++)
        if (s->l[i].id == id)
            return i;
    return -1;
}

int woe_lead(const woe_scrap *s, int piece) { return piece < WOE_PIECES ? piece : s->n ? s->l[0].piece : 0; }

const woe_piece *woe_from(const sk_core *c, uint32_t row, uint32_t *at)
{
    static const uint8_t NOTHING[2 * WOE_W], NONE[1];
    static const woe_piece EMPTY = { "SCRAP", NOTHING, NONE, 1, 0, 0, 0, 0 };
    *at = row;
    if (c->piece < WOE_PIECES)
        return c->pc;
    if (row < c->sc.n) {
        *at = c->sc.l[row].row;
        return &WOE_PIECE[c->sc.l[row].piece];
    }
    *at = 0;
    return &EMPTY;
}

int woe_stock(int genre, int p)
{
    uint32_t i;
    if (genre > G_LATEX && genre < WOE_GENRES)
        for (i = 0; i < sizeof STOCK / sizeof STOCK[0]; i++)
            if (STOCK[i].p == p)
                return STOCK[i].v[genre - 1];
    return p == A_GENRE ? genre : SK_PAR[p].def;
}

/* the page's h01: 0..1 from three numbers */
static float h01(uint32_t a, uint32_t b, uint32_t d)
{
    uint32_t h = (a ^ 0x9E3779B9u) * 0x85EBCA6Bu ^ (b + 0x632BE5ABu) * 0xC2B2AE35u ^ (d + 7u) * 0x27D4EB2Fu;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}

int woe_tempo(int piece, int genre)
{
    static const uint8_t LO[WOE_GENRES] = { 124, 125, 120, 126, 127 }, HI[WOE_GENRES] = { 129, 130, 125, 134, 134 };
    return LO[genre] + (int)(h01(WOE_PIECE[piece].seed, 1u, 0u) * (float)(HI[genre] - LO[genre] + 1));
}

int woe_key(int piece) { return WOE_PIECE[piece].root; }
int woe_loop(int v) { return v <= 0 ? 0 : 16 >> v; }
int woe_next(int v) { return v <= 0 ? 0 : 16 >> v; }

static const int8_t EVERY[] = { 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 13, 14, 16, 20, 24, 32, 48, 64 };

int woe_step(int p, int v, int e)
{
    const sk_par *q = &SK_PAR[p];
    int d = e < 0 ? -1 : 1, i, n = (int)sizeof EVERY;
    for (; e; e -= d) {
        if (p == T_BARS || p == D_EVERY || p == F_BARS) {
            for (i = d > 0 ? 0 : n - 1; i >= 0 && i < n && (d > 0 ? EVERY[i] <= v : EVERY[i] >= v); i += d)
                ;
            v = i < 0 ? EVERY[0] : i >= n ? EVERY[n - 1] : EVERY[i];
        } else {
            int a = d > 0 ? v : v - 1, s = a < 100 ? 1 : a < 300 ? 2 : a < 1000 ? 5 : a < 3000 ? 20 : 50;
            v = s == 1 ? v + d : d > 0 ? (v / s + 1) * s : (v - 1) / s * s;
        }
        if (v <= q->lo || v >= q->hi)
            break;
    }
    return v < q->lo ? q->lo : v > q->hi ? q->hi : v;
}

/* ------------------------------------------------------------------ the score --- */
static const uint8_t MINOR[5] = { 0, 3, 5, 7, 10 }, DORIAN[5] = { 0, 2, 3, 7, 9 };
static const uint8_t *scale(const woe_piece *p) { return h01(p->seed, 2u, 0u) < 0.5f ? MINOR : DORIAN; }

/* whether a place has slipped, this time round. The first time through never does. p, at: where the row is from (woe_from) */
static int slipped(const sk_core *c, const woe_piece *p, uint32_t at, uint32_t pass, uint32_t step)
{
    return pass && h01(p->seed ^ 0xD21F7u, pass, at * 16u + step) < 0.01f * c->val[A_SLIP];
}

/* a place is five characters wide and the first is the one that is read; one that has slipped reads any of the five */
static uint32_t read_at(const sk_core *c, uint32_t row, uint32_t pass, uint32_t step, uint32_t *col)
{
    uint32_t at, x = step * 5u, v = c->drawn[row][step];
    const woe_piece *p = woe_from(c, row, &at);
    const uint8_t *a;
    if (!v && slipped(c, p, at, pass, step))
        x += (uint32_t)(4.99f * h01(p->seed ^ 0xD21F8u, pass, at * 16u + step));
    *col = x;
    a = &p->cell[2u * (at * WOE_W + x)];
    return v ? v : (uint32_t)a[0] | (uint32_t)a[1] << 8;
}

/* the note of a place that slipped. Every semitone has a price (the root nothing, its octave little, a chord's notes more, the scale's
 * more, the rest most) and SLIP is what there is to spend: a little finds roots and octaves, a lot goes out of key.
 * (from self_portrait_t0.py in lf1m's float-av) */
static int8_t strayed(const sk_core *c, float x)
{
    static const uint8_t PRICE[13] = { 0, 180, 80, 35, 180, 80, 180, 35, 180, 180, 80, 180, 5 };   /* hundredths, in the minor */
    float t = -1.442695f / (0.06f + 0.008f * c->val[A_SLIP]), w[13], all = 0.0f;
    int i;
    for (i = 0; i < 13; i++)
        all += w[i] = p_exp2(0.01f * (float)PRICE[i] * t);
    x *= all;
    for (i = 0; i < 12 && x >= w[i]; i++)
        x -= w[i];
    return (int8_t)i;
}

static int is_stroke(uint32_t ch) { return ch == '_' || ch == '/' || ch == '\\' || ch == '|' || ch == '(' || ch == ')' || ch == '$' || (ch >= 179u && ch <= 218u); }
static int is_dot(uint32_t ch) { return ch == ':' || ch == '.' || ch == '-' || ch == '=' || ch == 250u; }

int woe_part(uint32_t ch)
{
    return ch == 32u || ch == 0u || ch == 255u ? WOE_NONE : is_dot(ch) ? WOE_CLICKS : (ch >= 176u && ch <= 223u) || is_stroke(ch) ? WOE_RUBBER : WOE_DRIPS;
}

static int blank(uint32_t ch) { return ch == 32u || ch == 0u || ch == 255u; }

static float fullness(const sk_core *c, uint32_t row)
{
    uint32_t at;
    const woe_piece *p = woe_from(c, row, &at);
    int32_t s, n = p->full[at];
    for (s = 0; s < 16; s++)
        if (c->drawn[row][s])
            n += blank(c->drawn[row][s] & 255u) ? -5 : 5;
    return p_clamp((float)n * (1.0f / 80.0f), 0.0f, 1.0f);
}

/* FLOOR: bars until the kick is back (0: it is in); whether it is due to leave and finds too little to leave the room to */
int woe_away(const sk_core *c) { return (int)c->gone; }
int woe_waits(const sk_core *c) { return c->gone_due; }

/* what place s of a row plays at step t: the character is the place's, what a genre does by the clock is the step's */
static woe_cell cell_at(const sk_core *c, uint32_t row, uint32_t pass, uint32_t bar, uint32_t s, uint32_t t16)
{
    uint32_t at;
    const woe_piece *p = woe_from(c, row, &at);
    uint32_t col, next = 32u, v = read_at(c, row, pass, s, &col), ch = v & 255u, fg = v >> 8 & 15u, o = 0, x;
    int g = (int)c->val[A_GENRE], gone = c->gone > 0u;
    int off = slipped(c, p, at, pass, s);
    uint32_t dice = off ? bar : at;   /* the first time through a row is a bar: from then on, the same throw unless it slipped */
    float h = h01(p->seed, dice, s), all = c->val[W_READS] / (float)woe_stock(g, W_READS), t = all > 1.0f ? all : 1.0f;
    int shade = ch >= 176u && ch <= 178u, block = ch >= 219u && ch <= 223u, letter = ch > 47u && ch < 123u;
    int some = all >= 1.0f || h01(p->seed ^ 0x5EEDu, dice, s) < all;   /* READS under where the genre has it thins every voice the art plays */
    woe_cell r;
    if (s < 15u)
        next = read_at(c, row, pass, s + 1u, &x);
    r.ch = (uint8_t)ch;
    r.fg = (uint8_t)fg;
    r.col = (uint8_t)col;
    r.degree = (uint8_t)((fg * 2u + s / 4u) % 5u);
    r.semi = off ? strayed(c, h01(p->seed ^ 0x7E3Fu, bar, s)) : -1;
    switch (g) {
    case G_LATEX: {
        int stroke = is_stroke(ch);
        int word = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
        if (t16 % 4u == 0u && !gone)
            o |= DO_KICK;
        if (gone && t16 == 0u && c->gone_new)
            o |= DO_SUB;
        if (shade && h < 0.55f * t && some)
            o |= DO_RIM;
        if (t16 % 8u == 6u && h < 0.5f)
            o |= DO_PING;
        if ((shade || block) && h < 0.6f * t && some)
            o |= DO_LINE | (ch == 219u ? DO_ACCENT : 0u) | (blank(next & 255u) ? 0u : DO_SLIDE);
        if (c->val[L_MARKS] > 0.0f && some) {   /* (ours) */
            if (stroke && h < 0.5f * t)
                o |= DO_THIN | DO_SLIDE;
            if (word && h > 1.0f - 0.3f * t)
                o |= DO_DRIP;
            if (is_dot(ch) && h < 0.4f * t)
                o |= DO_DOT;
        }
        break; }
    case G_MINIMAL:
        if (t16 % 4u == 0u && !gone)
            o |= DO_KICK;
        if (t16 % 4u == 2u)
            o |= DO_HAT;
        if (((shade && t16 % 2u) || (letter && h < 0.55f * t)) && some)
            o |= DO_RIM;
        if (t16 == 14u && bar % 4u == 3u)
            o |= DO_CLAP;
        if (block && t16 % 4u == 3u && some)
            o |= DO_LINE;
        if (t16 == (uint32_t)(3 + 3 * (int)(h01(p->seed, 3u, 0u) * 4.0f)) + (h01(p->seed, 3u, 0u) >= 0.5f ? 2u : 0u) && bar % 8u == 0u)
            o |= DO_STAB;
        break;
    case G_HOUSE:
        if (t16 % 4u == 0u && !gone)
            o |= DO_KICK;
        if (t16 % 4u == 2u)
            o |= DO_OPEN;
        else if (shade || (p->shade > 20u && t16 % 2u))
            o |= DO_HAT;
        if ((p->block > 15u || h01(p->seed, 5u, 0u) < 0.5f) && t16 % 8u == 4u && !gone)
            o |= DO_CLAP;
        if ((block || shade) && t16 % 4u != 0u && h < 0.8f * t && some)
            o |= DO_LINE;
        if (t16 == (uint32_t)(3 + 3 * (int)(h01(p->seed, 3u, 0u) * 4.0f)) + (h01(p->seed, 3u, 0u) >= 0.5f ? 2u : 0u) && bar % 2u == 0u)
            o |= DO_STAB;
        if (letter && some)
            o |= DO_DRIP;
        r.degree = (uint8_t)((fg + s) % 5u);
        break;
    case G_ELECTRO: {
        static const uint8_t AT[6] = { 0, 3, 6, 10, 11, 14 };
        for (x = 0; x < 6u; x++)
            if (t16 == AT[x] && !gone && (t16 == 0u || h01(p->seed, 6u, x) < 0.7f))
                o |= DO_KICK;
        if (t16 % 8u == 4u)
            o |= DO_SNARE;
        if (t16 % 2u == 0u)
            o |= DO_HAT;
        if ((block || shade) && t16 % 2u == 0u && some)
            o |= DO_LINE;
        if (letter && some)
            o |= DO_DRIP;
        if (t16 == 10u && bar % 2u)
            o |= DO_COW;
        r.degree = (uint8_t)(fg % 5u);
        break; }
    default:
        if (t16 % 4u == 0u && !gone)
            o |= DO_KICK;
        o |= t16 % 4u == 2u ? DO_OPEN : DO_HAT;
        if ((p->block > 15u || h01(p->seed, 5u, 0u) < 0.5f) && t16 % 8u == 4u)
            o |= DO_CLAP;
        if (!blank(ch) && !(s % 4u == 0u && h < 0.3f) && some)
            o |= DO_LINE | (ch == 219u || ch == 178u ? DO_ACCENT : 0u) | ((next >> 8 & 15u) == fg && !blank(next & 255u) ? DO_SLIDE : 0u);
        r.degree = (uint8_t)((fg + at % 16u) % 5u);
        break;
    }
    r.plays = o;
    return r;
}

/* the head. A stutter takes the end of a bar and goes over its first bit again; then the shape puts the parts apart:
 * SLANT each part later than the last, SINE all three to and fro over three bars, a third of a turn apart, TEAR anywhere, anew each bar */
int woe_place(const sk_core *c, int part, uint32_t bar, uint32_t step)
{
    uint32_t seed = c->pc->seed, at = step;
    int bend = (int)c->val[H_BEND], off = 0;
    float x;
    if (c->val[H_STUT] > 0.0f && h01(seed ^ 0x57077u, bar, 1u) < 0.01f * c->val[H_STUT]) {
        uint32_t size = (uint32_t)c->val[H_SIZE], n = size ? 16u >> size : 8u >> (uint32_t)(2.99f * h01(seed ^ 0x57077u, bar, 2u));
        uint32_t from = n == 8u ? 0u : n == 1u ? 12u : 8u;
        at = step < from ? step : from + (step - from) % n;
    }
    switch ((int)c->val[H_SHAPE]) {
    case H_SLANT: off = (bend * (part + 1) + 1) / 3; break;   /* (the kick is its first) */
    case H_SINE:
        x = (float)bend * p_sin((bar % 3u * 16u + step) * 89478485u + (uint32_t)part * 1431655765u);
        off = (int)(x + (x < 0.0f ? -0.5f : 0.5f));
        break;
    case H_TEAR: off = (int)(h01(seed ^ 0x7EA4u, bar, (uint32_t)part) * (float)(2 * bend + 1)) - bend; break;
    default: break;
    }
    return (int)((at - (uint32_t)off) & 15u);
}

static const uint32_t OF_PART[3] = { DO_RUBBER, DO_CLICKS, DO_DRIPS };   /* as WOE_RUBBER, WOE_CLICKS, WOE_DRIPS */
static int bent(const sk_core *c) { return c->val[H_SHAPE] > 0.0f || c->val[H_STUT] > 0.0f; }

woe_cell woe_at(const sk_core *c, uint32_t row, uint32_t pass, uint32_t bar, uint32_t s)
{
    woe_cell r = cell_at(c, row, pass, bar, s, s);
    uint32_t o = r.plays & DO_LOW;
    int k;
    if (!bent(c))
        return r;
    for (k = 0; k < 3; k++) {
        uint32_t at = (uint32_t)woe_place(c, k, bar, s);
        o |= (at == s ? r.plays : cell_at(c, row, pass, bar, at, s).plays) & OF_PART[k];
    }
    r.plays = o;
    return r;
}

/* ------------------------------------------------------------------ striking --- */
/* 2^x for the small x of a factor applied every sample (p_exp2 is a little low just under 0, and that multiplies up) */
static float step2(float x) { return 1.0f + x * (0.6931472f + x * (0.2402265f + x * 0.0555041f)); }

static float log_2(float x)            /* for x over 0: coefficients only */
{
    float n = 0.0f, z, z2;
    while (x > 1.4142f) { x *= 0.5f; n += 1.0f; }
    while (x < 0.7071f) { x *= 2.0f; n -= 1.0f; }
    z = (x - 1.0f) / (x + 1.0f);
    z2 = z * z;
    return n + 2.8853901f * z * (1.0f + z2 * (0.3333333f + z2 * (0.2f + z2 * 0.1428571f)));
}

/* up to peak in a seconds, then down to a ten-thousandth in d (the page's env()) */
static void env(woe_env *v, float peak, float a, float d)
{
    v->on = peak > 0.0002f;
    if (!v->on)
        return;
    v->pk = peak;
    v->e = 0.0f;
    v->at = peak / (a * P_SR + 1.0f);
    v->n = (uint32_t)(d * P_SR) + 1u;
    v->k = step2(-log_2(peak * 10000.0f) / (float)v->n);
}

static inline float env_run(woe_env *v)
{
    if (v->at > 0.0f) {
        v->e += v->at;
        if (v->e >= v->pk) {
            v->e = v->pk;
            v->at = 0.0f;
        }
        return v->e;
    }
    v->e *= v->k;
    if (!--v->n)
        v->on = 0;
    return v->e;
}

static float semis(float st) { return p_exp2(st * (1.0f / 12.0f)); }
static float q_db(float db) { return p_exp2(db * (1.0f / 6.0206f)); }

/* left and right. In the middle a voice goes to both whole, as on the page; a panned one is at equal power */
static void pan(float x, float *l, float *r)
{
    *l = *r = 1.0f;
    if (x > 0.001f || x < -0.001f) {
        uint32_t ph = p_pm((p_clamp(x, -1.0f, 1.0f) + 1.0f) * 536870912.0f);   /* half of a quarter turn each way */
        *r = p_sin(ph);
        *l = p_sin(ph + 0x40000000u);
    }
}

static void kick(sk_core *c, float vel, float f0, float f1, float len, float room)
{
    const float *x = c->val;
    float d = 0.1f * x[K_DRIVE];
    c->k_rest += c->k_last;              /* what still rang fades instead of stopping */
    env(&c->kv, 1.0f, 0.002f, len);
    c->k_ph = 0;
    c->k_n = 0;
    c->k_fall = (uint32_t)(0.001f * P_SR * x[K_DROP]) + 1u;
    c->k_f = f0;
    c->k_to = f1;
    c->k_m = step2(log_2(f1 / f0) / (float)c->k_fall);
    c->k_room = room;
    c->k_dr = d;
    c->k_mix = p_clamp(d - 1.0f, 0.0f, 1.0f);
    c->k_out = vel;
    c->k_c = 0.006f * vel * x[K_CLICK];
    c->duck = 1.0f;
    c->kicks++;
}

static float kick_run(sk_core *c)
{
    float y = 0.0f;
    if (c->kv.on) {
        if (++c->k_n < c->k_fall)
            c->k_f *= c->k_m;
        else
            c->k_f = c->k_to;
        c->k_ph += p_hz(c->k_f);
        y = p_sin(c->k_ph) * env_run(&c->kv);
        if (c->k_mix > 0.0f)
            y += c->k_mix * (p_soft(c->k_dr * y) * (0.9f + 0.1f / c->k_dr) - y);
        y *= c->k_out;
        if (c->k_c > 1e-5f) {
            y += p_op_hp(&c->k_hp, 0.24f, p_noise(&c->nz)) * c->k_c;
            c->k_c *= 0.9925f;           /* 3 ms */
        }
    }
    c->k_last = y;
    if (c->k_rest != 0.0f) {
        y += c->k_rest;
        c->k_rest *= 0.95f;
        if (c->k_rest < 1e-5f && c->k_rest > -1e-5f)
            c->k_rest = 0.0f;
    }
    return y;
}

enum { N_HP, N_BP };
static void noise(sk_core *c, int kind, float hz, float q, float vol, float len, float at, float echo, float room)
{
    const float *x = c->val;
    woe_noise *v = &c->noise[c->ni];
    c->ni = (c->ni + 1u) % WOE_NOISES;
    vol *= 0.01f * x[C_LEVEL] * c->up[1];
    env(&v->v, vol, 0.001f, p_clamp(len * 0.01f * x[C_LENGTH], 0.002f, 2.0f));
    v->kind = (uint8_t)kind;
    p_svf_set(&v->k, p_clamp(hz * semis(x[C_TONE]), 60.0f, 15000.0f), q);
    pan(at, &v->gl, &v->gr);
    v->echo = echo;
    v->room = room + 0.01f * x[C_ROOM];
    c->t_click += vol * 4.0f;
}

enum { T_SINE, T_TRI, T_SQUARE };
static void tone(sk_core *c, int kind, float hz, float vol, float len, float at, float echo, int drip)
{
    woe_tone *v = &c->tone[c->ti];
    c->ti = (c->ti + 1u) % WOE_TONES;
    env(&v->v, vol, 0.001f, len);
    v->kind = (uint8_t)kind;
    v->ph = 0;
    v->inc = p_hz(p_clamp(hz, 20.0f, 12000.0f));
    pan(at, &v->gl, &v->gr);
    v->echo = echo;
    if (drip)
        c->t_drip += vol * 5.0f;
}

static void rim(sk_core *c, float vol, float at, float echo)
{
    const float *x = c->val;
    noise(c, N_BP, 2300.0f, 6.0f, vol, 0.025f, at, echo, 0.0f);
    tone(c, T_TRI, 1700.0f * semis(x[C_TONE]), vol * 0.006f * x[C_LEVEL] * c->up[1], p_clamp(0.0002f * x[C_LENGTH], 0.002f, 2.0f), at, 0.0f, 0);
}

static void hat(sk_core *c, int open, float vol, float at) { noise(c, N_HP, open ? 6800.0f : 8200.0f, 0.7f, vol, open ? 0.14f : 0.03f, at, 0.0f, 0.0f); }

/* the rubber, and every bass. acid: the page's 303-shaped one, which slides and has an accent */
static void rubber(sk_core *c, int kind, int acid, float hz, float len, float vol, float cut, int accent, int slide)
{
    const float *x = c->val;
    woe_line *v = &c->line[c->li];
    float a = accent ? 0.01f * x[L_ACCENT] : 0.0f, pk, end, over;
    c->li = (c->li + 1u) % WOE_LINES;
    v->hz_to = hz;
    v->hz = acid && slide && c->last_hz > 0.0f ? c->last_hz : hz;
    v->hz_k = step2(log_2(hz / v->hz) / (0.001f * P_SR * x[L_SLIDE]));
    if (acid)
        c->last_hz = hz;
    v->kind = (uint8_t)kind;
    v->ph = 0;
    v->q = q_db(x[L_RES] + 6.0f * a);
    pk = acid ? cut * (2.6f + 1.9f * a) : 3.0f * cut;
    end = acid ? 0.45f * cut : cut;
    over = acid ? 1.4f * len : 0.8f * len;
    pk = p_clamp(pk, 60.0f, 14000.0f);
    end = p_clamp(end, acid ? 90.0f : 40.0f, 14000.0f);
    v->fc = pk;
    v->fc_to = end;
    v->fc_k = step2(log_2(end / pk) * 16.0f / (over * P_SR));
    p_svf_set(&v->k, pk, v->q);
    v->f.s1 = v->f.s2 = 0.0f;
    env(&v->v, vol * (1.0f + 0.45f * a) * 0.01f * x[L_LEVEL] * c->up[0], acid ? 0.003f : 0.004f, slide ? 1.6f * len : len);
    v->gl = v->gr = 1.0f;
    if (acid)
        pan(-0.1f, &v->gl, &v->gr);      /* a hair left, and 3 dB under the middle, as the page's panner has it */
    v->echo = 0.01f * x[L_ECHO];
    v->room = 0.01f * x[L_ROOM];
    c->t_line += vol * 0.02f * x[L_LEVEL] * c->up[0];
}

static void stab(sk_core *c, const int *note, int n, float cut, float vol)
{
    int i;
    env(&c->sv, vol * 0.01f * c->val[V_LEVEL] * c->up[2], 0.003f, 0.22f);
    c->s_n = n;
    for (i = 0; i < n; i++) {
        float hz = p_note_hz(note[i]) * semis(c->val[V_TUNE]);
        c->s_inc[2 * i] = p_hz(hz * 0.99654f);   /* 6 cents either way */
        c->s_inc[2 * i + 1] = p_hz(hz * 1.00347f);
        c->s_ph[2 * i] = c->s_ph[2 * i + 1] = 0x80000000u;
    }
    p_svf_set(&c->sk, cut, 1.4125f);
    c->t_drip += vol * 4.0f;
}

/* what a place plays, struck */
static void strike(sk_core *c, const woe_cell *w, uint32_t s, float full)
{
    static const float SPREAD[WOE_GENRES] = { 0.8f, 0.7f, 0.4f, 0.6f, 0.4f };   /* how far the clicks go left and right */
    static const float BASE[WOE_GENRES] = { 0.18f, 0.4f, 0.32f, 0.22f, 0.16f };
    const float *x = c->val;
    uint32_t home;
    const uint8_t *sc = scale(woe_from(c, c->row, &home));
    int g = (int)x[A_GENRE], root = (int)x[A_KEY], i, ch = w->ch;
    uint32_t o = w->plays;
    float s16 = P_TURN / (float)c->inc * (1.0f / P_SR), wander = SPREAD[g], side = (float)w->col * (1.0f / 80.0f), e = 0.01f * x[C_ECHO];
    if (o & DO_KICK)
        kick(c, 0.01f * x[K_LEVEL], x[K_START], x[K_REST], 0.001f * x[K_LENGTH], 0.01f * x[K_ROOM]);
    if (o & DO_SUB)                      /* one long low hit into the room, as the floor goes */
        kick(c, 0.007f * x[D_SUB], 60.0f, 0.75f * x[K_REST], 1.2f, 0.9f);
    if (o & DO_RIM) {
        if (g == G_LATEX)                /* clicks that wander the stereo field */
            rim(c, 0.045f, p_sin(c->bar * 478495693u + s * 683565276u) * wander, e);
        else
            rim(c, ch == 178 ? 0.09f : ch == 176 || ch == 177 ? 0.05f : 0.07f, (1.4f * side - 0.7f) * wander * 1.43f, e);
    }
    if (o & DO_DOT)
        noise(c, N_BP, 1500.0f, 7.0f, 0.0004f * x[L_MARKS], 0.018f, (1.6f * side - 0.8f) * wander * 1.25f, e, 0.4f);
    if (o & DO_PING)
        noise(c, N_BP, 900.0f + 1800.0f * full, 9.0f, 0.06f, 0.05f, p_sin(c->bar * 1160373157u + s * 268435456u) * wander, 0.0f, 0.6f);   /* (on the page it stays in the middle) */
    if (o & DO_HAT)
        hat(c, 0, g == G_MINIMAL ? 0.09f : g == G_HOUSE ? (ch == 178 ? 0.13f : 0.07f) : g == G_ELECTRO ? (ch >= 176 && ch <= 178 ? 0.1f : 0.06f) : 0.05f,
            g == G_MINIMAL ? 0.43f * wander : g == G_ELECTRO ? 0.33f * wander : 0.0f);
    if (o & DO_OPEN)
        hat(c, 1, g == G_HOUSE ? 0.18f : 0.14f, 0.0f);
    if (o & DO_CLAP) {
        c->clap = 1;
        c->clap_at = 0;
        c->clap_vol = g == G_MINIMAL ? 0.25f : g == G_ACID ? 0.35f : 0.45f;
    }
    if (o & DO_SNARE) {
        noise(c, N_HP, 1800.0f, 0.7f, 0.38f, 0.14f, 0.0f, 0.0f, 0.1f);
        tone(c, T_TRI, 190.0f, 0.00304f * x[C_LEVEL] * c->up[1], 0.08f, 0.0f, 0.0f, 0);
    }
    if (o & (DO_LINE | DO_THIN)) {
        int thin = !(o & DO_LINE), oct = g == G_ACID ? (ch == 223 || ch == 220 ? 12 : 0) : g == G_HOUSE ? (ch == 223 ? 12 : 0) : 0;
        int deg = w->semi >= 0 ? w->semi : g == G_MINIMAL ? 0 : sc[w->degree];
        float hz = p_note_hz(36 + root + deg + oct) * semis(x[L_TUNE]), len = s16 * 0.01f * x[L_LENGTH] * (g == G_HOUSE && ch == 219 ? 1.78f : 1.0f);
        rubber(c, g == G_MINIMAL ? 1 : g == G_ELECTRO ? 2 : 0, g == G_LATEX || g == G_ACID, hz, thin ? 1.5f * len : len,
               BASE[g] * (thin ? 0.0075f * x[L_MARKS] : 1.0f), x[W_CUT] + x[L_BRIGHT] * full + x[W_TIDE] * c->tide, (o & DO_ACCENT) != 0, (o & DO_SLIDE) != 0);
    }
    if (o & DO_STAB) {
        int n[4], b = 60 + root;
        n[0] = b + sc[0]; n[1] = b + sc[2]; n[2] = b + sc[3]; n[3] = b + sc[4];
        if (g == G_MINIMAL)
            stab(c, n, 3, 380.0f + 900.0f * full, 0.1f);
        else
            stab(c, n, 4, 500.0f + 2600.0f * full, 0.16f);
    }
    if (o & DO_DRIP) {                   /* in latex, ours: an octave down and quiet */
        int deg = g == G_ELECTRO ? sc[((uint32_t)ch + s) % 5u] : sc[ch % 5] + (ch % 2 ? 12 : 0);
        float hz = p_note_hz((g == G_LATEX ? 60 : 72) + root + deg) * semis(x[V_TUNE]);
        float vol = 0.01f * x[V_LEVEL] * c->up[2] * (g == G_LATEX ? 0.0009f * x[L_MARKS] : g == G_ELECTRO ? 0.05f : 0.09f);
        tone(c, g == G_ELECTRO ? T_SQUARE : T_SINE, hz, vol, 0.001f * x[V_LENGTH], 1.6f * side - 0.8f, 0.01f * x[V_ECHO], 1);
    }
    if (o & DO_COW)
        tone(c, T_SQUARE, 540.0f, 0.05f, 0.05f, 0.0f, 0.5f, 1);
    for (i = 0; i < 4; i++) {            /* (what the screen's meters read) */
        float *t = i == 0 ? &c->t_kick : i == 1 ? &c->t_line : i == 2 ? &c->t_click : &c->t_drip;
        *t = *t > 1.0f ? 1.0f : *t;
    }
    if (o & DO_LOW)
        c->t_kick = 1.0f;
}

/* ------------------------------------------------------------------ the space --- */
static const uint16_t ROOM_N[8] = { 509, 631, 743, 863, 991, 1117, 1259, 1381 };
static const uint16_t AP_N[2] = { 113, 337 };

static void room_length(sk_core *c)
{
    int i;
    for (i = 0; i < 8; i++)              /* down 60 dB in 1.2 times what the dial says: the page's room, as it starts */
        c->rg[i] = p_exp2(-9.9658f * (float)ROOM_N[i] / (0.5f * P_SR * 0.12f * c->val[R_LENGTH]));
}

/* one step of the echo and the room, every other sample */
static void space(sk_core *c)
{
    float t = c->e_len, f, l, r, x, sum = 0.0f, yl = 0.0f, yr = 0.0f, *m = c->room;
    uint32_t n, a, b, i;
    c->e_len += (c->e_len_to - c->e_len) * 0.0002f;   /* (a new tempo bends it, as tape does) */
    n = (uint32_t)t;
    f = t - (float)n;
    a = (c->ew + WOE_ECHO - n) % WOE_ECHO;
    b = (a + WOE_ECHO - 1u) % WOE_ECHO;
    l = c->echo[a] + f * (c->echo[b] - c->echo[a]);
    r = c->echo[WOE_ECHO + a] + f * (c->echo[WOE_ECHO + b] - c->echo[WOE_ECHO + a]);
    l = p_svf_run(&c->ef[0], &c->ek, l).lp;
    r = p_svf_run(&c->ef[1], &c->ek, r).lp;
    c->echo[c->ew] = p_tidy(1.2f * p_soft((0.5f * c->in_el + c->fb * l) * 0.8333f));
    c->echo[WOE_ECHO + c->ew] = p_tidy(1.2f * p_soft((0.5f * c->in_er + c->fb * r) * 0.8333f));
    c->ew = (c->ew + 1u) % WOE_ECHO;
    /* the room: eight lines that feed each other, behind two all-passes */
    x = p_svf_run(&c->rhp, &c->rk, 0.5f * c->in_r).hp;
    for (i = 0; i < 2u; i++) {
        float d = m[c->ap[i]], y = d - 0.6f * x;
        m[c->ap[i]] = p_tidy(x + 0.6f * y);
        c->ap[i] = c->ap[i] + 1u < AP_N[i] ? c->ap[i] + 1u : 0u;
        x = y;
        m += AP_N[i];
    }
    for (i = 0; i < 8u; i++) {
        float d = m[c->rp[i]];
        c->rs[i] = p_tidy(c->rs[i] + c->r_damp * (d - c->rs[i]));
        sum += c->rs[i];
        if (i & 1u)
            yr += i & 2u ? c->rs[i] : -c->rs[i];
        else
            yl += i & 2u ? -c->rs[i] : c->rs[i];
        m += ROOM_N[i];
    }
    m = c->room + AP_N[0] + AP_N[1];
    sum *= 0.25f;
    for (i = 0; i < 8u; i++) {
        m[c->rp[i]] = c->rg[i] * (c->rs[i] - sum) + x;
        c->rp[i] = c->rp[i] + 1u < ROOM_N[i] ? c->rp[i] + 1u : 0u;
        m += ROOM_N[i];
    }
    c->in_el = c->in_er = c->in_r = 0.0f;
    c->el = l;
    c->er = r;
    c->rl = yl;
    c->rr = yr;
}

/* ------------------------------------------------------------------ values --- */
static void clock_set(sk_core *c)
{
    float s16 = P_SR * 15.0f / c->val[A_TEMPO];
    c->inc = p_inc(P_TURN / s16);
    c->e_len_to = p_clamp(0.5f * s16 * c->val[E_TIME], 16.0f, (float)(WOE_ECHO - 4u));
}

static void put(sk_core *c, int p, float v)
{
    int i;
    c->val[p] = v;
    switch (p) {
    case W_ROOM: c->r_out_t = 0.01f * v; break;
    case A_PIECE:
        c->piece_to = (int32_t)v;
        put(c, A_TEMPO, (float)woe_tempo(woe_lead(&c->sc, (int)v), (int)c->val[A_GENRE]));
        put(c, A_KEY, (float)woe_key(woe_lead(&c->sc, (int)v)));
        break;
    case A_GENRE:
        for (i = 0; i < SK_DEEP; i++)
            if (i != A_PIECE && i != A_GENRE && i != A_TEMPO && i != A_KEY)
                put(c, i, (float)woe_stock((int)v, i));
        put(c, A_TEMPO, (float)woe_tempo(woe_lead(&c->sc, c->piece_to), (int)v));
        break;
    case A_LOOP: c->loop_at = c->row; break;
    case D_BARS: case D_EVERY: c->gone = c->ahead = 0; c->gone_due = 0; break;   /* (and the kick is in) */
    case A_TEMPO: case E_TIME: clock_set(c); break;
    case E_FEED: c->fb_t = 0.01f * v; break;
    case E_LEVEL: c->e_out_t = 0.01f * v; break;
    case E_TONE: p_svf_set(&c->ek, 2.0f * v, 1.122f); break;
    case R_LENGTH: room_length(c); break;
    case R_TONE: c->r_damp = p_op_coef(2.0f * v); break;
    case R_LOW: p_svf_set(&c->rk, 2.0f * v, 0.7f); break;
    default: break;
    }
}

static void undrawn(sk_core *c)
{
    uint32_t i, s;
    for (i = 0; i < WOE_ROWS; i++)
        for (s = 0; s < 16u; s++)
            c->drawn[i][s] = 0;
}

static void land(sk_core *c, int32_t piece)
{
    c->piece = piece;
    c->pc = piece < WOE_PIECES ? &WOE_PIECE[piece] : &c->mine;
    undrawn(c);
    c->bar = c->row = c->pass = c->times = c->loop_at = 0;
    c->gone = c->ahead = 0;
    c->gone_due = 0;
    c->last_hz = 0.0f;
    if (c->landed)
        c->landed(c);
}

void woe_scene(sk_core *c, const woe_scrap *s)
{
    int row = c->row < c->sc.n ? c->sc.l[c->row].id : -1, loop = c->loop_at < c->sc.n ? c->sc.l[c->loop_at].id : -1;
    uint32_t last;
    c->sc = *s;
    c->mine.name = "SCRAP";
    c->mine.rows = s->n ? s->n : 1u;     /* (empty: a row of nothing, so the clock has something to go round) */
    if (c->piece < WOE_PIECES)
        return;
    last = c->mine.rows - 1u;
    row = row < 0 ? -1 : woe_index(s, row);
    loop = loop < 0 ? -1 : woe_index(s, loop);
    c->row = row >= 0 ? (uint32_t)row : c->row > last ? last : c->row;   /* its line is gone: the one that took its place */
    c->loop_at = loop >= 0 ? (uint32_t)loop : c->loop_at > last ? last : c->loop_at;
    c->ahead = 0;
    c->a_on = 0;
    undrawn(c);
    if (c->landed)
        c->landed(c);
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    static const woe_scrap NO_LINES;
    int p;
    sk_zero(c, sizeof *c);
    c->echo = mem;
    c->room = mem + 2u * WOE_ECHO;
    c->nz = seed * 2654435761u + 1u;     /* (only the noise's: the art is the seed) */
    c->gain = c->gain_t = 1.0f;
    c->up[0] = c->up[1] = c->up[2] = 1.0f;
    woe_scene(c, &NO_LINES);
    land(c, 0);
    for (p = 0; p < SK_DEEP; p++)
        c->val[p] = (float)SK_PAR[p].def;
    for (p = 0; p < SK_DEEP; p++)
        if (p != A_PIECE && p != A_GENRE)
            put(c, p, (float)SK_PAR[p].def);
    c->e_len = c->e_len_to;
    c->fb = c->fb_t;
    c->e_out = c->e_out_t;
    c->r_out = c->r_out_t;
    c->step = 15u;                       /* the first sample turns it over to 0 */
    c->clock = 0u - c->inc;
    c->bar = 0u - 1u;
    c->fresh = 1;
}

void sk_deep(sk_core *c, int p, int v)
{
    if (p < 0 || p >= SK_DEEP)
        return;
    v = v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
    if (c->val[p] != (float)v)
        put(c, p, (float)v);
}

void sk_set(sk_core *c, int k, float v)
{
    v = p_clamp(v, 0.0f, 1.0f);
    if (k == W_CUT)
        sk_deep(c, k, (int)(90.0f * p_exp2(5.473931f * v) + 0.5f));
    else if (k == W_TIDE)                /* (hertz: finer where it is low) */
        sk_deep(c, k, (int)((float)SK_PAR[k].hi * v * v + 0.5f));
    else if (k >= 0 && k < SK_NK)
        sk_deep(c, k, (int)((float)SK_PAR[k].hi * v + 0.5f));
}

void woe_row(sk_core *c, int by)
{
    int32_t n = c->pc->rows, r = (int32_t)c->row + by % n;
    c->row = (uint32_t)(r < 0 ? r + n : r >= n ? r - n : r);
    c->loop_at = c->row;
    c->ahead = 0;
}

void woe_draw(sk_core *c, uint32_t row, uint32_t step, uint32_t v)
{
    if (row < WOE_ROWS && step < 16u)
        c->drawn[row][step] = (uint16_t)v;
}

void woe_stop(sk_core *c, int stopped)
{
    c->stopped = stopped != 0;
    if (!stopped) {                      /* from the start of the row in hand */
        c->step = 15u;
        c->clock = 0u - c->inc;
        c->bar--;
        c->fresh = 1;
        c->due = 0;
        c->gone = c->ahead = 0;
    }
}

int sk_step(const sk_core *c) { return (int)(c->step & 15u); }

/* ------------------------------------------------------------------ playing --- */
/* the next bar: the row under this one, round the loop, and over again; the next piece when it is time (the SCRAP stays till a hand leaves it) */
/* FADE: over the kick, which stays, the rubber, the clicks and the drips each sink and come back in their own time. Their three
 * lengths have nothing in common, so what is up together is not the same twice in hours (1 : 1.62 : 2.24 of FADE BARS) */
static void fades(sk_core *c)
{
    static const float LONG[3] = { 1.0f, 0.618f, 0.4467f }, FROM[3] = { 0.85f, 0.8f, 0.9f };
    float depth = 0.01f * c->val[A_FADE], at, y;
    int i;
    for (i = 0; i < 3; i++) {
        c->f_at[i] += LONG[i] / (16.0f * c->val[F_BARS]);
        c->f_at[i] -= c->f_at[i] >= 1.0f ? 1.0f : 0.0f;
        at = c->f_at[i] + FROM[i];
        y = 0.5f + 0.75f * p_sin((uint32_t)((at - (float)(int)at) * 4294967040.0f) + 0x40000000u);   /* it rests at the top and at the bottom */
        y = p_clamp(y, 0.0f, 1.0f);
        y = 1.0f - depth * (1.0f - y);
        c->up[i] = y * y;                /* (as an ear takes it) */
    }
}

/* the row after row: 1 if it is round again */
static int row_after(const sk_core *c, uint32_t *row)
{
    uint32_t rows = c->pc->rows, loop = (uint32_t)woe_loop((int)c->val[A_LOOP]), end = loop ? c->loop_at + loop : rows;
    end = end > rows ? rows : end;
    if (++*row < end)
        return 0;
    *row = loop ? c->loop_at : 0u;
    return 1;
}

/* whether a bar has enough in it without the kick: six clicks or drips, or three notes of the rubber, or some of each, as loud as
 * FADE and their levels have them now */
static int holds(const sk_core *c, uint32_t row, uint32_t pass, uint32_t bar)
{
    float marks = c->val[A_GENRE] == (float)G_LATEX ? 0.01f * c->val[L_MARKS] : 1.0f, sum = 0.0f, r, k, d;
    uint32_t s;
    r = 2.0f * p_clamp(0.01f * c->val[L_LEVEL] * c->up[0], 0.0f, 1.0f);
    k = p_clamp(0.01f * c->val[C_LEVEL] * c->up[1], 0.0f, 1.0f);
    d = p_clamp(0.01f * c->val[V_LEVEL] * c->up[2], 0.0f, 1.0f);
    marks = p_clamp(marks, 0.0f, 1.0f);
    for (s = 0; s < 16u; s++) {
        uint32_t o = woe_at(c, row, pass, bar, s).plays;
        sum += (o & DO_LINE ? r : o & DO_THIN ? r * marks : 0.0f) + (o & DO_CLICKS ? k : 0.0f) + (o & DO_DRIPS ? d * marks : 0.0f);
    }
    return sum >= 6.0f;
}

/* FLOOR, as a bar begins: the last bars of so many are the kick's to leave, if two of them in a row at least hold without it; if they
 * do not it waits for some that do. It is back early when what held them is gone (faded, turned down, another row) */
static void floor_bar(sk_core *c)
{
    uint32_t every = (uint32_t)c->val[D_EVERY], n = (uint32_t)c->val[D_BARS];
    n = n < every ? n : every - 1u;
    c->gone_new = 0;
    if (c->gone && --c->gone && !holds(c, c->row, c->pass, c->bar))
        c->gone = 0;
    if (!n || c->gone)
        return;
    if (c->bar % every == every - n)
        c->gone_due = 1;
    if (c->gone_due && c->ahead >= (n < 2u ? n : 2u)) {
        c->gone = c->ahead < n ? c->ahead : n;
        c->gone_due = 0;
        c->gone_new = 1;
    }
}

/* and through the bar before, a row a 16th: how many of the bars to come hold, one after another */
static void look_ahead(sk_core *c)
{
    if (c->step == 0u) {
        c->ahead = 0;
        c->a_row = c->row;
        c->a_pass = c->pass;
        c->a_on = c->val[D_BARS] > 0.0f && !c->gone;
    }
    if (!c->a_on)
        return;
    c->a_pass += (uint32_t)row_after(c, &c->a_row);
    if (holds(c, c->a_row, c->a_pass, c->bar + 1u + c->step))
        c->ahead++;
    else
        c->a_on = 0;
}

static void next_bar(sk_core *c)
{
    uint32_t over = 0;
    c->bar++;
    if (c->fresh) {                      /* the start: this row, not the one after */
        c->fresh = 0;
        return;
    }
    if (row_after(c, &c->row)) {
        c->pass++;
        over = !woe_loop((int)c->val[A_LOOP]);
    }
    floor_bar(c);
    if (over) {
        uint32_t n = (uint32_t)woe_next((int)c->val[A_NEXT]);
        c->times++;
        if (n && c->times >= n && c->piece_to == c->piece && c->piece < WOE_PIECES) {
            put(c, A_PIECE, (float)((c->piece + 1) % WOE_PIECES));
            c->moved++;
        }
    }
}

static void sixteenth(sk_core *c)
{
    float x;
    if (c->piece_to != c->piece && c->step % 4u == 0u) {   /* another piece starts on the beat, from its top */
        land(c, c->piece_to);
        c->step = 0;
    }
    c->struck++;
    x = ((float)(c->bar % (uint32_t)c->val[T_BARS]) + (float)c->step * (1.0f / 16.0f)) / c->val[T_BARS];
    c->tide = 0.5f - 0.5f * p_sin((uint32_t)(int32_t)((x - 0.5f) * 4294967040.0f) + 0xC0000000u);
    fades(c);
    c->now = woe_at(c, c->row, c->pass, c->bar, c->step);
    if (!bent(c))
        strike(c, &c->now, c->step, fullness(c, c->row));
    else {                               /* each part what it reads where it is */
        float full = fullness(c, c->row);
        woe_cell w = c->now;
        int k;
        w.plays &= DO_LOW;
        strike(c, &w, c->step, full);
        for (k = 0; k < 3; k++) {
            w = cell_at(c, c->row, c->pass, c->bar, (uint32_t)woe_place(c, k, c->bar, c->step), c->step);
            w.plays &= OF_PART[k];
            strike(c, &w, c->step, full);
        }
    }
    look_ahead(c);
}

void woe_strike(sk_core *c, uint32_t step, uint32_t v)
{
    woe_cell w;
    uint32_t ch = v & 255u;
    int g = (int)c->val[A_GENRE], shade = ch >= 176u && ch <= 178u, block = ch >= 219u && ch <= 223u;
    if (blank(ch))
        return;
    w.ch = (uint8_t)ch;
    w.fg = (uint8_t)(v >> 8 & 15u);
    w.col = (uint8_t)(step * 5u);
    w.degree = (uint8_t)((w.fg * 2u + step / 4u) % 5u);
    w.semi = -1;
    if (shade || block)
        w.plays = DO_LINE | (ch == 219u ? DO_ACCENT : 0u) | (shade ? g == G_HOUSE || g == G_ELECTRO ? DO_HAT : DO_RIM : 0u);
    else
        w.plays = g != G_LATEX ? DO_DRIP : is_stroke(ch) ? DO_THIN | DO_SLIDE : is_dot(ch) ? DO_DOT : DO_DRIP;
    strike(c, &w, step, fullness(c, c->row));
}

static inline float blep(float t, float dt)
{
    if (t < dt) { t = t / dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

static inline float saw(uint32_t ph, uint32_t inc)
{
    float t = (float)(ph >> 8) * (1.0f / 16777216.0f), dt = (float)inc * (1.0f / 4294967296.0f);
    return 2.0f * t - 1.0f - blep(t, dt);
}

static void tick(sk_core *c)             /* every 16 samples */
{
    float a, over, y;
    int i;
    for (i = 0; i < WOE_LINES; i++) {
        woe_line *v = &c->line[i];
        if (!v->v.on)
            continue;
        v->fc *= v->fc_k;
        if (v->fc_k < 1.0f ? v->fc < v->fc_to : v->fc > v->fc_to) {
            v->fc = v->fc_to;
            v->fc_k = 1.0f;
        }
        p_svf_set(&v->k, v->fc, v->q);
    }
    c->fb += (c->fb_t - c->fb) * 0.02f;
    c->e_out += (c->e_out_t - c->e_out) * 0.02f;
    c->r_out += (c->r_out_t - c->r_out) * 0.02f;
    c->t_kick *= 0.9975f;
    c->t_line *= 0.9965f;
    c->t_click *= 0.994f;
    c->t_drip *= 0.996f;
    /* the page's compressor: over -14 dB, four to one, a knee of 30 dB, and the little gain it makes up */
    a = c->lev;
    over = a > 0.0001f ? 6.0206f * log_2(a) + 14.0f : 0.0f;
    y = over <= 0.0f ? 0.0f : over < 30.0f ? 0.0125f * over * over : 0.75f * over - 11.25f;
    c->gain_t = p_exp2((1.47f - y) * (1.0f / 6.0206f));
    if (c->clap) {                       /* three hits, 11 ms apart, the last the long one */
        uint32_t t = c->clap_at;
        c->clap_at += 16u;
        for (i = 0; i < 3; i++)
            if (t <= 485u * (uint32_t)i && t + 16u > 485u * (uint32_t)i)
                noise(c, N_BP, 1500.0f, 1.4f, c->clap_vol, i == 2 ? 0.16f : 0.02f, 0.0f, 0.0f, 0.15f);
        if (t > 1000u)
            c->clap = 0;
    }
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i, k;
    if (c->stopped && c->piece_to != c->piece)
        land(c, c->piece_to);            /* (no beat to wait for: the screen shows it, and its lines can be taken) */
    for (i = 0; i < n; i++) {
        float l, r, kk, el = 0.0f, er = 0.0f, rm, h;
        if (!c->stopped) {
            uint32_t was = c->clock;
            c->clock += c->inc;
            if (c->clock < was || c->fresh) {
                if (c->fresh)
                    c->clock = 0;
                c->step = (c->step + 1u) % 16u;
                if (c->step == 0u || c->fresh)
                    next_bar(c);
                c->due = 1;
            }
            if (c->due && (!(c->step & 1u) || c->clock >= (uint32_t)(0.01f * c->val[A_SWING] * 4294967040.0f))) {
                c->due = 0;
                sixteenth(c);
            }
        }
        if (c->ct == 0u)
            tick(c);
        c->ct = (c->ct + 1u) % 16u;

        kk = kick_run(c);
        l = r = kk;
        rm = kk * c->k_room;
        for (k = 0; k < WOE_NOISES; k++) {
            woe_noise *v = &c->noise[k];
            p_svf_out o;
            float y;
            if (!v->v.on)
                continue;
            o = p_svf_run(&v->f, &v->k, p_noise(&c->nz));
            y = (v->kind == N_HP ? o.hp : o.bp * v->k.k) * env_run(&v->v);
            l += y * v->gl;
            r += y * v->gr;
            el += y * v->gl * v->echo;
            er += y * v->gr * v->echo;
            rm += y * v->room;
        }
        for (k = 0; k < WOE_TONES; k++) {
            woe_tone *v = &c->tone[k];
            float y;
            if (!v->v.on)
                continue;
            v->ph += v->inc;
            if (v->kind == T_SINE)
                y = p_sin(v->ph);
            else if (v->kind == T_TRI) {
                y = (float)(int32_t)(v->ph + 0x40000000u) * (1.0f / 1073741824.0f);
                y = y < 0.0f ? -1.0f - y : y - 1.0f;
            } else
                y = 0.5f * (saw(v->ph, v->inc) - saw(v->ph + 0x80000000u, v->inc)) * 2.0f;
            y *= env_run(&v->v);
            l += y * v->gl;
            r += y * v->gr;
            el += y * v->gl * v->echo;
            er += y * v->gr * v->echo;
        }
        for (k = 0; k < WOE_LINES; k++) {
            woe_line *v = &c->line[k];
            uint32_t inc;
            float y;
            if (!v->v.on)
                continue;
            if (v->hz != v->hz_to) {
                v->hz *= v->hz_k;
                if (v->hz_k >= 1.0f ? v->hz >= v->hz_to : v->hz <= v->hz_to)
                    v->hz = v->hz_to;
            }
            inc = p_hz(v->hz);
            v->ph += inc;
            y = v->kind == 1 ? p_sin(v->ph) : v->kind == 2 ? saw(v->ph, inc) - saw(v->ph + 0x80000000u, inc) : saw(v->ph + 0x80000000u, inc);
            y = p_svf_run(&v->f, &v->k, y).lp * env_run(&v->v);
            l += y * v->gl;
            r += y * v->gr;
            el += y * v->gl * v->echo;
            er += y * v->gr * v->echo;
            rm += 0.5f * (v->gl + v->gr) * y * v->room;
        }
        if (c->sv.on) {
            float y = 0.0f, e = 0.01f * c->val[V_ECHO];
            for (k = 0; k < 2u * (uint32_t)c->s_n; k++) {
                c->s_ph[k] += c->s_inc[k];
                y += saw(c->s_ph[k], c->s_inc[k]);
            }
            y = p_svf_run(&c->sf, &c->sk, y).lp * env_run(&c->sv);
            l += y;
            r += y;
            el += y * e;
            er += y * e;
            rm += 0.1f * y;
        }
        c->in_el += el;
        c->in_er += er;
        c->in_r += rm;
        if (c->half ^= 1u) {             /* (half the samples: the one between is half way) */
            c->dl = c->el; c->dr = c->er; c->ql = c->rl; c->qr = c->rr;
            space(c);
            l += c->e_out * 0.5f * (c->dl + c->el);
            r += c->e_out * 0.5f * (c->dr + c->er);
            l += ROOM_GAIN * c->r_out * 0.5f * (c->ql + c->rl);
            r += ROOM_GAIN * c->r_out * 0.5f * (c->qr + c->rr);
        } else {
            l += c->e_out * c->el + ROOM_GAIN * c->r_out * c->rl;
            r += c->e_out * c->er + ROOM_GAIN * c->r_out * c->rr;
        }
        l *= 0.8f;
        r *= 0.8f;
        h = l < 0.0f ? -l : l;
        rm = r < 0.0f ? -r : r;
        h = h > rm ? h : rm;
        c->lev += (h - c->lev) * (h > c->lev ? 0.02f : 0.0002f);
        c->gain += (c->gain_t - c->gain) * 0.005f;
        l = p_dc_run(&c->dc[0], l * c->gain);
        r = p_dc_run(&c->dc[1], r * c->gain);
        lr[2u * i] = 0.98f * p_soft(1.05f * l);
        lr[2u * i + 1u] = 0.98f * p_soft(1.05f * r);
    }
}
