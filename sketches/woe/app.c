/* SPDX-License-Identifier: MPL-2.0 */
/* WOE's app. The screen is the art, whole: the row being read is lit, the character being heard is turned white, and each
 * character is as bright as the part it plays is up. Under it the row again, large, a character a 16th, with what each plays:
 * the kick, the rubber, the clicks, the drips. Under that, four dials.
 *   SELECT        every page, in a line     OCT - and +  the piece     PRESET  the genre: who plays which character          ALGO  the reader, a row at a time
 *   HOME          CUTOFF, READS, TIDE, ROOM; again: what every button is, then every knob and key, then the art. Held: the art
 *                 and the row alone, large; held again, tapped, or another page: the controls again
 *   ENV ARP SEL   the kick; the rubber; the clicks and the drips      FX   the echo and the room
 *   LFO           what moves with no hand on it: FADE, TIDE, and the floor going away
 *   SEQ GLO       how the art is read, the head's shape and its stutter; tempo, key       (a button again: its next page, as the page says)
 *   white keys    a place in the row being read: puts the brush there and plays it; again: takes it away
 *   black keys    the brush, its colour, undo, and all of it off again
 *   SEL held      with ALGO: takes lines, from the row in hand up or down, and puts them at the end of the SCRAP, the scene after the
 *                 last piece; in the SCRAP it carries the line in hand. With OCT: to the SCRAP, and back. Black 11 there drops a line
 *   EDIT          holds the row, to draw on it          REC  held: what you turn springs back when you let go
 *   PLAY SAVE     stop and start; keep all of it for the next power-on
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start. */
#include "glyphs.h"

#define NP SK_DEEP
#define NBANK H_SHAPE                    /* a genre's own are those before the head's, which stay as they are in every genre */
#define SET_MAGIC 0x33454F57u            /* "WOE3" */
#define SET_MAGIC2 0x32454F57u           /* "WOE2": no SCRAP, and 32 more places drawn on */
#define SET_MAGIC1 0x31454F57u           /* "WOE1": the kick left by itself, 4 bars of 16 or 32 */
#define NED 768                          /* places drawn on, over all the pieces */
#define NASK 32u

static sk_core core;                     /* the audio interrupt's alone (the screen reads it) */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile int32_t want_stop, want_rows, out_piece;
static volatile uint32_t out_moved;
static int32_t applied_stop, applied_rows;
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;
static float gain_now;
/* what a hand drew, on its way to the core: row, step, character and colour, and whether it is struck too */
static volatile struct { uint8_t row, step, strike; uint16_t v; } ask[NASK];
static volatile uint32_t ask_in, ask_out;

/* the SCRAP's lines, on their way to the core: mailed is 1 from when they are all written until it has them */
static volatile woe_scrap mail;
static volatile uint32_t mailed;

/* what SAVE keeps. ed: a place drawn on, piece << 27 | row << 19 | step << 15 | the colour << 8 | the character; on the SCRAP the
 * row is its line's id, so what was drawn goes where the line is carried */
static struct {
    uint32_t magic;
    int16_t piece, genre, tempo, key;
    int16_t bank[WOE_GENRES][NBANK];      /* each genre's values as they were left */
    volatile int32_t n;
    uint32_t ed[NED];
    woe_scrap scrap;
    int16_t head[NP - NBANK];
} set;
#define SIZE3 (sizeof set - sizeof set.head)   /* as WOE3 was before there was a head */
#define SIZE2 (SIZE3 - (sizeof(woe_scrap) + 3u) / 4u * 4u + 128u)   /* as WOE2 kept it */
_Static_assert(SIZE3 == 3804, "WOE3's length without the head");
_Static_assert(SIZE2 == 3736, "WOE2's length");
_Static_assert(sizeof set <= 3840, "the store holds 3840 bytes an object");
#define ED_AT(piece, row, step) ((uint32_t)(piece) << 27 | (uint32_t)(row) << 19 | (uint32_t)(step) << 15)
#define ED_PLACE 0xFFFF8000u

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_KICK, S_MOVE, S_SPACE, S_RUBBER, S_CLICKS, S_ART, S_ALL, NSECT };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_LFO, B_FX, B_ARP, B_SEL, B_SEQ, B_GLO };
static const char *const BTN[NSECT] = { "HOME", "ENV", "LFO", "FX", "ARP", "SEL", "SEQ", "GLO" };   /* as the panel has them */
typedef struct { uint8_t sect; const char *name, *say; struct { uint8_t p; const char *label; } k[4]; } page_t;
static const page_t PAGE[] = {
    { S_HOME, "MAIN", "THE FOUR THAT DO THE MOST. SELECT: THE REST", { { W_CUT, "CUTOFF" }, { W_READS, "READS" }, { W_TIDE, "TIDE" }, { W_ROOM, "ROOM" } } },
    { S_KICK, "KICK", "ITS PITCH AND ITS LENGTH", { { K_START, "START" }, { K_REST, "REST" }, { K_DROP, "DROP" }, { K_LENGTH, "LENGTH" } } },
    { S_KICK, "KICK", "HOW HARD IT HITS, HOW LOUD", { { K_CLICK, "CLICK" }, { K_DRIVE, "DRIVE" }, { K_ROOM, "TO ROOM" }, { K_LEVEL, "LEVEL" } } },
    { S_RUBBER, "RUBBER", "THE BASS LINE: SQUELCH, LENGTH, SLIDE", { { L_RES, "SQUELCH" }, { L_LENGTH, "LENGTH" }, { L_SLIDE, "SLIDE" }, { L_LEVEL, "LEVEL" } } },
    { S_RUBBER, "RUBBER", "ACCENTS, TUNING, AND WHAT LINES PLAY", { { L_ACCENT, "ACCENT" }, { L_BRIGHT, "BRIGHT" }, { L_TUNE, "TUNE" }, { L_MARKS, "MARKS" } } },
    { S_CLICKS, "CLICKS", "THE SMALL TICKS AND HATS", { { C_TONE, "TONE" }, { C_LENGTH, "LENGTH" }, { C_ROOM, "TO ROOM" }, { C_LEVEL, "LEVEL" } } },
    { S_CLICKS, "DRIPS", "THE SHORT NOTES THAT LETTERS PLAY", { { V_TUNE, "TUNE" }, { V_LENGTH, "LENGTH" }, { V_ECHO, "TO ECHO" }, { V_LEVEL, "LEVEL" } } },
    { S_SPACE, "ECHO", "THE ECHO", { { E_TIME, "TIME" }, { E_FEED, "REPEATS" }, { E_TONE, "TONE" }, { E_LEVEL, "LEVEL" } } },
    { S_SPACE, "ROOM", "THE REVERB", { { R_LENGTH, "LENGTH" }, { R_TONE, "TONE" }, { R_LOW, "LOW CUT" }, { W_ROOM, "LEVEL" } } },
    { S_SPACE, "SENDS", "HOW MUCH OF EACH PART GOES IN THEM", { { L_ECHO, "RUB ECHO" }, { L_ROOM, "RUB ROOM" }, { C_ECHO, "CLK ECHO" }, { V_ECHO, "DRP ECHO" } } },
    { S_MOVE, "MOVES", "WHAT COMES AND GOES BY ITSELF", { { A_FADE, "FADE" }, { F_BARS, "FADE BARS" }, { W_TIDE, "TIDE" }, { T_BARS, "TIDE BARS" } } },
    { S_MOVE, "FLOOR", "THE KICK STAYS, UNLESS YOU SEND IT OUT", { { D_BARS, "GONE FOR" }, { D_EVERY, "EVERY" }, { D_SUB, "LAST HIT" }, { 0, 0 } } },
    { S_ART, "ART", "HOW THE ART IS READ", { { A_SLIP, "SLIP" }, { A_LOOP, "LOOP" }, { A_NEXT, "NEXT" }, { A_SWING, "SWING" } } },
    { S_ART, "HEAD", "BENDS WHERE EACH PART READS", { { H_SHAPE, "SHAPE" }, { H_BEND, "BEND" }, { H_STUT, "STUTTER" }, { H_SIZE, "REPEATS" } } },
    { S_ALL, "ALL", "TEMPO, KEY, GENRE, PIECE", { { A_TEMPO, "TEMPO" }, { A_KEY, "KEY" }, { A_GENRE, "GENRE" }, { A_PIECE, "PIECE" } } },
};
#define P_FLOOR 11                       /* (its place in PAGE) */
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
static const char *const GENRE[WOE_GENRES] = { "LATEX", "MINIMAL", "HOUSE", "ELECTRO", "ACID" };
static const char *const SHAPE[WOE_SHAPES] = { "STRAIGHT", "SLANT", "SINE", "TEAR" };
#define V_X0 8

static struct {
    int32_t page, turned;                /* turned: the value in hand, or -1 */
    uint32_t turned_at, note_at, btn, keys, drawn_at, spun_at, step, lit_row;
    int32_t spun, live;
    float speed, owed;
    int32_t brush, ink;                  /* which black key; the colour */
    int32_t letter;
    int32_t held_loop;                   /* what LOOP was before EDIT held the row; -1 when it does not */
    uint32_t told_at;                    /* when a page was opened: it says what it is for a while; 0 no more */
    int32_t walked;                      /* SELECT has been turned since the power came on */
    int32_t map;                         /* HOME again: 1 what the buttons are, 2 the knobs and the keys; 0 the art */
    uint32_t home_at;                    /* HOME went down: held, it takes the controls off or puts them back; 0 not, or done */
    int32_t home_waits;
    int32_t bare;                        /* the controls are off: the art and the row alone */
    uint8_t redraw, temp;                /* temp: REC is down, and was[] is what comes back */
    int16_t was[NP];
    struct { uint8_t row, step; uint16_t v; uint32_t deed; } undo[16];   /* (row: on the SCRAP, the line's id) */
    uint32_t undos, deed;                /* deed: counts what can be taken back, so the last goes first */
    uint32_t sel_at;                     /* SEL went down: a tap turns its page when it comes up; 0 not, or done */
    int32_t sel_used, sel_hint;          /* ALGO or OCT was turned under it; it has said what it is for */
    int32_t sel_piece, sel_row;          /* the row that was in hand; on the SCRAP its line's id */
    int32_t sel_n;                       /* lines taken, up (below 0) or down from there; on the SCRAP: 1, one is carried */
    int32_t posted;                      /* the SCRAP is on its way to the core */
    int32_t back;                        /* the piece SEL and OCT go back to */
    int32_t undo_piece;
    char note[32];
} ui;

/* the SCRAP as it was before each of the last things done to it */
#define NPAST 8u
static struct { woe_scrap s; uint32_t deed; } past[NPAST];
static uint32_t pasts;                   /* how many there are, at most NPAST */
static int scrap(void) { return woe_pieces(); }   /* its number: after the last piece */

/* ms since t. A t may be 1 ahead of the clock (they are made odd, as 0 is "not"): that is -1, not 49 days */
static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }

/* --- the drawn places --- */
static int ed_find(int piece, uint32_t row, uint32_t step)
{
    int i;
    uint32_t at = ED_AT(piece, row, step);
    for (i = 0; i < set.n; i++)
        if ((set.ed[i] & ED_PLACE) == at)
            return i;
    return -1;
}

/* (the interrupt's, as a piece lands or the SCRAP changes: all that was drawn on it) */
static void on_land(sk_core *c)
{
    int i, k;
    if (c->piece == scrap()) {
        uint8_t at[256];                 /* a line's place, from 1 */
        for (i = 0; i < 256; i++)
            at[i] = 0;
        for (k = 0; k < c->sc.n; k++)
            at[c->sc.l[k].id] = (uint8_t)(k + 1);
        for (i = 0; i < set.n; i++)
            if (set.ed[i] >> 27 == (uint32_t)scrap() && (k = at[set.ed[i] >> 19 & 255u]) != 0)
                woe_draw(c, (uint32_t)k - 1u, set.ed[i] >> 15 & 15u, set.ed[i] & 0xFFFu);
        return;
    }
    for (i = 0; i < set.n; i++)
        if (set.ed[i] >> 27 == (uint32_t)c->piece)
            woe_draw(c, set.ed[i] >> 19 & 255u, set.ed[i] >> 15 & 15u, set.ed[i] & 0xFFFu);
}

static void bank_in(int g)               /* the values of a genre to the hands; the piece stays, and so does the kick, or its breaks (FLOOR) */
{
    int p;
    for (p = 0; p < NBANK; p++)
        if (p != A_PIECE && p != A_GENRE && p != A_TEMPO && p != A_KEY && p != D_BARS && p != D_EVERY)
            want[p] = set.bank[g][p];
    want[A_GENRE] = (int16_t)g;
}

static void bank_out(void)
{
    int p, g = want[A_GENRE];
    for (p = 0; p < NBANK; p++)
        set.bank[g][p] = want[p];
    for (p = NBANK; p < NP; p++)
        set.head[p - NBANK] = want[p];
    if (ui.held_loop >= 0)
        set.bank[g][A_LOOP] = (int16_t)ui.held_loop;
}

void app_init(void)
{
    int g, p, i, size = plat_store_size(OBJ_SETTINGS), old = size == (int)SIZE2;
    ui.held_loop = -1;
    if ((size != (int)sizeof set && size != (int)SIZE3 && !old) || plat_store_load(OBJ_SETTINGS, &set, sizeof set) != size
        || (old ? set.magic != SET_MAGIC2 && set.magic != SET_MAGIC1 : set.magic != SET_MAGIC)) {
        set.scrap.n = 0;
        old = size = 0;
        set.magic = SET_MAGIC;
        set.piece = set.genre = 0;
        set.tempo = (int16_t)woe_tempo(0, 0);
        set.key = (int16_t)woe_key(0);
        set.n = 0;
        for (g = 0; g < WOE_GENRES; g++)
            for (p = 0; p < NBANK; p++)
                set.bank[g][p] = (int16_t)woe_stock(g, p);
    }
    if (set.magic == SET_MAGIC1) {       /* nobody asked for that: the kick stays in what was kept too */
        set.magic = SET_MAGIC;
        for (g = 0; g < WOE_GENRES; g++) {
            set.bank[g][D_BARS] = SK_PAR[D_BARS].def;
            set.bank[g][D_EVERY] = SK_PAR[D_EVERY].def;
        }
    }
    if (size != (int)sizeof set)         /* kept before there was a head */
        for (p = NBANK; p < NP; p++)
            set.head[p - NBANK] = SK_PAR[p].def;
    if (old)
        set.scrap.n = 0;                 /* (drawings lay there) */
    set.magic = SET_MAGIC;
    for (i = 0; i < set.scrap.n; i++)
        if (set.scrap.n > WOE_SCRAP || set.scrap.l[i].piece >= scrap() || set.scrap.l[i].row >= WOE_PIECE[set.scrap.l[i].piece].rows
            || woe_index(&set.scrap, set.scrap.l[i].id) != i)
            set.scrap.n = 0;
    set.piece = (int16_t)hold_in(A_PIECE, set.piece);
    set.genre = (int16_t)hold_in(A_GENRE, set.genre);
    set.n = set.n < 0 || set.n > NED ? 0 : set.n;
    for (i = 0; i < set.n; i++)
        if ((set.ed[i] >> 27) > (uint32_t)scrap())
            set.n = i;
    for (i = 0; i < set.n; i++)          /* what was drawn on a line dropped since */
        if (set.ed[i] >> 27 == (uint32_t)scrap() && woe_index(&set.scrap, (int)(set.ed[i] >> 19 & 255u)) < 0)
            set.ed[i--] = set.ed[--set.n];
    for (g = 0; g < WOE_GENRES; g++)
        for (p = 0; p < NBANK; p++)
            set.bank[g][p] = (int16_t)hold_in(p, set.bank[g][p]);
    sk_init(&core, 1u, sk_mem);
    core.landed = on_land;
    woe_scene(&core, &set.scrap);
    bank_in(set.genre);
    for (p = NBANK; p < NP; p++)
        want[p] = (int16_t)hold_in(p, set.head[p - NBANK]);
    want[D_BARS] = set.bank[set.genre][D_BARS];
    want[D_EVERY] = set.bank[set.genre][D_EVERY];
    want[A_PIECE] = set.piece;
    want[A_TEMPO] = (int16_t)hold_in(A_TEMPO, set.tempo);
    want[A_KEY] = (int16_t)hold_in(A_KEY, set.key);
    sk_deep(&core, A_GENRE, want[A_GENRE]);
    sk_deep(&core, A_PIECE, want[A_PIECE]);
    if (core.piece == core.piece_to)
        on_land(&core);
    for (p = 0; p < NP; p++) {
        applied[p] = want[p];
        if (p != A_PIECE && p != A_GENRE)
            sk_deep(&core, p, want[p]);
    }
    out_piece = core.piece_to;
}

static void take(int p)                  /* (the interrupt) */
{
    applied[p] = want[p];
    sk_deep(&core, p, applied[p]);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int p, all = 0;
    if (want[A_GENRE] != applied[A_GENRE]) {   /* a genre and a piece bring values of their own: then what the hands say */
        take(A_GENRE);
        all = 1;
    }
    if (want[A_PIECE] != applied[A_PIECE]) {
        take(A_PIECE);
        all = 1;
    }
    for (p = 0; p < NP; p++)
        if (p != A_PIECE && p != A_GENRE && (all || want[p] != applied[p]))
            take(p);
    if (want_rows != applied_rows) {
        woe_row(&core, want_rows - applied_rows);
        applied_rows = want_rows;
    }
    for (i = ask_out; i != ask_in; i++) {
        uint32_t k = i % NASK, st = ask[k].step, v = ask[k].v;
        woe_draw(&core, ask[k].row, st, v);
        if (ask[k].strike)
            woe_strike(&core, st, v);
    }
    ask_out = i;
    if (mailed) {
        static woe_scrap got;
        got.n = mail.n;
        for (i = 0; i < got.n; i++) {
            got.l[i].id = mail.l[i].id;
            got.l[i].piece = mail.l[i].piece;
            got.l[i].row = mail.l[i].row;
        }
        woe_scene(&core, &got);
        mailed = 0;
    }
    if (want_stop != applied_stop)
        woe_stop(&core, applied_stop = want_stop);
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
    if (core.moved != out_moved) {       /* NEXT brought a piece */
        out_piece = core.piece_to;
        out_moved = core.moved;
    }
}

void app_panic(void) { hush = 1; }

/* ------------------------------------------------------------------- words --- */
static char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}

static char *put_n(char *b, int32_t v, int dec)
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

static char *put_name(char *b, int p)    /* "rubber.squelch": RUBBER SQUELCH */
{
    const char *s;
    for (s = SK_PAR[p].name; *s; s++)
        *b++ = *s == '.' || *s == '-' ? ' ' : *s >= 'a' && *s <= 'z' ? (char)(*s - 32) : *s;
    *b = 0;
    return b;
}

static char *put_value(char *b, int p, int v)
{
    static const char *const NOTE[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    switch (p) {
    case A_PIECE: return v == scrap() ? put_s(b, "SCRAP") : put_n(b, v + 1, 0);
    case A_GENRE: return put_s(b, GENRE[v]);
    case A_KEY: return put_s(b, NOTE[v]);
    case A_LOOP: return v ? put_s(put_n(b, woe_loop(v), 0), v == 4 ? " ROW" : " ROWS") : put_s(b, "ALL");
    case A_NEXT: return v ? put_s(put_s(b, "AFTER "), v == 1 ? "8" : v == 2 ? "4" : v == 3 ? "2" : "1") : put_s(b, "STAY");
    case H_SHAPE: return put_s(b, SHAPE[v]);
    case H_BEND: return put_s(put_n(b, v, 0), v == 1 ? " STEP" : " STEPS");
    case H_STUT: if (!v) return put_s(b, "NEVER"); break;
    case H_SIZE: return v ? put_s(put_n(b, 16 >> v, 0), v == 4 ? " STEP" : " STEPS") : put_s(b, "MIXED");
    case A_SLIP: if (!v) return put_s(b, "THE ART"); break;
    case T_BARS: case F_BARS: case D_BARS: case D_EVERY:
        if (!v)
            return put_s(b, "NEVER");
        return put_s(put_n(b, v, 0), v == 1 ? " BAR" : " BARS");
    default: break;
    }
    b = put_n(b, v, SK_PAR[p].dec);
    if (SK_PAR[p].unit[0] && SK_PAR[p].unit[0] != '/')
        *b++ = ' ';
    return put_s(b, SK_PAR[p].unit);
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

static void note(const char *a)          /* 28 letters at most */
{
    put_s(ui.note, a);
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(a, "");
}

/* ------------------------------------------------------------------- hands --- */
static void hold_row(int on)             /* EDIT: the row goes round by itself */
{
    if (on == (ui.held_loop >= 0))
        return;
    if (on) {
        ui.held_loop = want[A_LOOP];
        want[A_LOOP] = 4;
    } else {
        want[A_LOOP] = (int16_t)ui.held_loop;
        ui.held_loop = -1;
    }
}

/* its name, and which of how many: said when it comes, not left standing */
static void note_piece(int k)
{
    char t[40];
    if (k < scrap())
        put_n(put_s(put_n(put_s(put_s(t, WOE_PIECE[k].name), "  "), k + 1, 0), "/"), woe_pieces(), 0);
    else if (set.scrap.n)
        put_s(put_n(put_s(t, "SCRAP: YOUR OWN  "), set.scrap.n, 0), set.scrap.n == 1 ? " LINE" : " LINES");
    else
        put_s(t, "SCRAP: YOUR OWN, EMPTY");
    note(t);
}

static void piece(int k)
{
    int n = woe_pieces() + 1;            /* (and the SCRAP) */
    k = (k % n + n) % n;
    ui.sel_n = 0;                        /* (what was being taken was from the other) */
    hold_row(0);
    want[A_TEMPO] = (int16_t)woe_tempo(woe_lead(&set.scrap, k), want[A_GENRE]);
    want[A_KEY] = (int16_t)woe_key(woe_lead(&set.scrap, k));
    if (want[A_PIECE] != scrap())
        ui.back = want[A_PIECE];
    want[A_PIECE] = (int16_t)k;
    ui.map = 0;                          /* the art is what changed: show it */
    note_piece(k);
}

static void genre(int g)
{
    char t[24];
    g = (g % WOE_GENRES + WOE_GENRES) % WOE_GENRES;
    if (ui.temp)
        return;                          /* (not while what is turned is to spring back) */
    bank_out();
    ui.held_loop = -1;
    want[A_TEMPO] = (int16_t)woe_tempo(woe_lead(&set.scrap, want[A_PIECE]), g);
    bank_in(g);
    put_n(put_s(put_s(t, GENRE[g]), "  "), want[A_TEMPO], 0);
    note(t);
}

static void go(int page)
{
    ui.page = page;
    ui.turned = -1;
    ui.map = ui.bare = 0;                /* (a page is its dials: they come back) */
    ui.note[0] = 0;
    ui.told_at = plat_ms() | 1u;
    ui.redraw = 1;
    app_say(PAGE[page].name, PAGE[page].say);
}

/* where a page is among its button's, from 0; how many they are in *n; the one its button gives next in *next */
static int among(int page, int *n, int *next)
{
    int i, at = 0, first = -1;
    *n = 0;
    *next = -1;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == PAGE[page].sect) {
            first = first < 0 ? i : first;
            at = i == page ? *n : at;
            *next = i > page && *next < 0 ? i : *next;
            ++*n;
        }
    *next = *next < 0 ? first : *next;
    return at;
}

static void section(int s)               /* its first page; again: its next. HOME again: what everything is */
{
    int i, first = -1, next = -1;
    if (s == S_HOME && PAGE[ui.page].sect == S_HOME) {
        ui.map = (ui.map + 1) % 3;
        ui.told_at = 0;
        ui.turned = -1;
        app_say(ui.map == 1 ? "WHAT THE BUTTONS ARE" : ui.map ? "THE KNOBS AND THE KEYS" : "THE ART", "");
        return;
    }
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s) {
            if (first < 0)
                first = i;
            if (i > ui.page && next < 0)
                next = i;
        }
    go(PAGE[ui.page].sect == s && next >= 0 ? next : first);
}

/* HOME: on another page it goes home at once; on HOME it waits to see whether it is held */
#define HOLD_MS 700
static void home_down(void)
{
    ui.home_at = plat_ms() | 1u;
    ui.home_waits = PAGE[ui.page].sect == S_HOME;
    if (!ui.home_waits)
        section(S_HOME);
}

static void home_held(int down)
{
    if (!ui.home_at)
        return;
    if (down && since(ui.home_at) >= HOLD_MS) {
        ui.home_at = 0;
        ui.bare = !ui.bare;
        ui.map = 0;
        ui.told_at = 0;
        ui.turned = -1;
        note(ui.bare ? "HOLD HOME: THE CONTROLS" : "HOLD HOME: ONLY THE ART");
    } else if (!down) {
        ui.home_at = 0;
        if (ui.home_waits && ui.bare)
            go(ui.page);                 /* a tap brings them back too */
        else if (ui.home_waits)
            section(S_HOME);
        ui.redraw = 1;
    }
}

static void keep(void)
{
    bank_out();
    set.piece = want[A_PIECE];
    set.genre = want[A_GENRE];
    set.tempo = want[A_TEMPO];
    set.key = want[A_KEY];
    note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "KEPT FOR NEXT TIME" : "COULD NOT SAVE");
}

/* the brush: a character for each of the first eight black keys */
#define BRUSHES 8
static uint32_t brush_ch(int b)
{
    static const uint8_t CH[BRUSHES] = { 176, 177, 178, 219, 220, '/', '.', 'w' }, WOE[3] = { 'w', '0', 'e' };
    return b == 7 ? WOE[ui.letter % 3] : CH[b];
}

static void send(uint32_t row, uint32_t step, uint32_t v, int strike)
{
    uint32_t k = ask_in % NASK;
    if (ask_in - ask_out >= NASK)
        return;
    ask[k].row = (uint8_t)row;
    ask[k].step = (uint8_t)step;
    ask[k].v = (uint16_t)v;
    ask[k].strike = (uint8_t)strike;
    ask_in++;
}

/* what a row being played is kept under: itself, or on the SCRAP its line's id; -1: the SCRAP is empty */
static int kept_as(uint32_t row)
{
    return core.piece < scrap() ? (int)row : row < core.sc.n ? core.sc.l[row].id : -1;
}

/* v on a place of a piece; 0: the art's own again. row: as kept_as has it */
static int put_ed(int piece, uint32_t row, uint32_t step, uint32_t v)
{
    int i = ed_find(piece, row, step);
    if (!v) {
        if (i >= 0) {
            set.ed[i] = set.ed[set.n - 1];
            set.n--;
        }
        return 1;
    }
    if (i < 0 && set.n >= NED)
        return 0;
    if (i >= 0)
        set.ed[i] = ED_AT(piece, row, step) | v;
    else {
        set.ed[set.n] = ED_AT(piece, row, step) | v;
        set.n++;
    }
    return 1;
}

static const uint8_t *art_at(uint32_t row, uint32_t step)   /* the character and colour the art has there */
{
    uint32_t at;
    const woe_piece *p = woe_from(&core, row, &at);
    return &p->cell[2u * (at * WOE_W + 5u * step)];
}

static void press(uint32_t step)         /* a white key: the brush on that place, or off it */
{
    uint32_t row = core.row, was = core.drawn[row][step], v = brush_ch(ui.brush) | (uint32_t)ui.ink << 8, now;
    const uint8_t *a = art_at(row, step);
    int as = kept_as(row);
    if (as < 0) {
        note("NO LINE HERE YET TO DRAW ON");
        return;
    }
    now = was ? was : (uint32_t)a[0] | (uint32_t)(a[1] & 15u) << 8;
    if ((now & 255u) == (v & 255u) && (was || (now & 0xFFFu) == v))
        v = was ? 0u : 32u | 7u << 8;    /* the brush again: the art's own, or nothing where the art has just that */
    if (!put_ed(core.piece, (uint32_t)as, step, v)) {
        note("NO ROOM FOR MORE DRAWING");
        return;
    }
    if (ui.undo_piece != core.piece)
        ui.undos = 0;
    ui.undo_piece = core.piece;
    ui.undo[ui.undos % 16u].row = (uint8_t)as;
    ui.undo[ui.undos % 16u].deed = ++ui.deed;
    ui.undo[ui.undos % 16u].step = (uint8_t)step;
    ui.undo[ui.undos % 16u].v = (uint16_t)was;
    ui.undos++;
    send(row, step, v, v != 0u);
    ui.redraw = 1;
}

/* --- the SCRAP: a scene of lines from the others --- */
static void post(void)                   /* as it is now, to the core */
{
    int i;
    mailed = 0;
    mail.n = set.scrap.n;
    for (i = 0; i < set.scrap.n; i++) {
        mail.l[i].id = set.scrap.l[i].id;
        mail.l[i].piece = set.scrap.l[i].piece;
        mail.l[i].row = set.scrap.l[i].row;
    }
    mailed = 1;
    ui.posted = 1;
}

static void scrap_note(const char *a)    /* and how many lines it has now */
{
    char t[40];
    put_s(put_n(put_s(t, a), set.scrap.n, 0), set.scrap.n == 1 ? " LINE" : " LINES");
    note(t);
}

static void remember(void)               /* before anything is done to it */
{
    uint32_t i;
    if (pasts == NPAST)
        for (pasts--, i = 0; i < pasts; i++)
            past[i] = past[i + 1u];
    past[pasts].s = set.scrap;
    past[pasts].deed = ++ui.deed;
    pasts++;
}

static int new_id(void)                  /* one no line has, nor one that undo could bring back; what was drawn under it goes */
{
    int id, i;
    uint32_t k;
    for (id = 0; id < 255; id++) {
        for (k = 0; k < pasts && woe_index(&past[k].s, id) < 0; k++)
            ;
        if (k == pasts && woe_index(&set.scrap, id) < 0)
            break;
    }
    for (i = 0; i < set.n; i++)
        if (set.ed[i] >> 19 == ((uint32_t)scrap() << 8 | (uint32_t)id))
            set.ed[i--] = set.ed[--set.n];
    return id;
}

/* the rows from .. to of a piece go to its end, with what a hand drew on them */
static void take_lines(int k, int from, int to)
{
    char t[40];
    int r, n = to - from + 1;
    uint32_t s;
    remember();
    for (r = from; r <= to; r++) {
        int id = new_id(), i, at = set.scrap.n;
        for (s = 0; s < 16u; s++)
            if ((i = ed_find(k, (uint32_t)r, s)) >= 0)
                (void)put_ed(scrap(), (uint32_t)id, s, set.ed[i] & 0xFFFu);
        set.scrap.l[at].id = (uint8_t)id;
        set.scrap.l[at].piece = (uint8_t)k;
        set.scrap.l[at].row = (uint8_t)r;
        set.scrap.n++;
    }
    post();
    put_n(put_s(put_n(put_s(put_n(t, n, 0), n == 1 ? " LINE TO SCRAP  " : " LINES TO SCRAP  "), set.scrap.n, 0), "/"), WOE_SCRAP, 0);
    note(t);
}

static void drop(void)                   /* the line carried, or the one in hand */
{
    int i = woe_index(&set.scrap, ui.sel_n ? ui.sel_row : kept_as(core.row));
    if (i < 0) {
        note("NO LINE HERE TO DROP");
        return;
    }
    remember();
    for (set.scrap.n--; i < set.scrap.n; i++)
        set.scrap.l[i] = set.scrap.l[i + 1];
    ui.sel_n = 0;
    post();
    note("DROPPED. BLACK 10: BACK");
}

static void sel_down(void)
{
    ui.sel_at = plat_ms() | 1u;
    ui.sel_used = ui.sel_hint = ui.sel_n = 0;
    ui.sel_piece = core.piece;
    ui.sel_row = kept_as(core.row);
}

/* ALGO under SEL. On a piece: that many lines more, or fewer, or up from there. On the SCRAP: the line goes with it */
static void sel_turn(int e)
{
    char t[40];
    int i, to, room = WOE_SCRAP - set.scrap.n;
    ui.sel_used = 1;
    ui.map = 0;
    ui.told_at = 0;
    ui.turned = -1;
    if (core.piece != ui.sel_piece || core.piece != want[A_PIECE]) {
        ui.sel_n = 0;                    /* (another piece came while it was held) */
        note("ANOTHER PIECE. LET GO FIRST");
        return;
    }
    if (core.piece == scrap()) {
        struct { uint8_t id, piece, row; } was;
        i = woe_index(&set.scrap, ui.sel_row);
        if (i < 0) {
            note("NO LINE HERE TO CARRY");
            return;
        }
        to = i + e < 0 ? 0 : i + e >= set.scrap.n ? set.scrap.n - 1 : i + e;
        if (to != i && !ui.sel_n)
            remember();                  /* (one hold is one thing to take back) */
        ui.sel_n |= to != i;
        was.id = set.scrap.l[i].id;
        was.piece = set.scrap.l[i].piece;
        was.row = set.scrap.l[i].row;
        for (; i != to; i += to > i ? 1 : -1)
            set.scrap.l[i] = set.scrap.l[to > i ? i + 1 : i - 1];
        set.scrap.l[i].id = was.id;
        set.scrap.l[i].piece = was.piece;
        set.scrap.l[i].row = was.row;
        post();
        put_n(put_s(put_n(put_s(t, "CARRIED TO "), to + 1, 0), " OF "), set.scrap.n, 0);
        note(t);
        return;
    }
    if (!room) {
        note("SCRAP IS FULL: 64 LINES");
        return;
    }
    i = ui.sel_n + e;
    to = (int)core.pc->rows - ui.sel_row;   /* (how many there are down; up) */
    i = i > to ? to : i < -(ui.sel_row + 1) ? -(ui.sel_row + 1) : i;
    ui.sel_n = i > room ? room : i < -room ? -room : i;
    if (ui.sel_n)
        put_s(put_n(t, ui.sel_n < 0 ? -ui.sel_n : ui.sel_n, 0), ui.sel_n == 1 || ui.sel_n == -1 ? " LINE. LET GO: TO SCRAP" : " LINES. LET GO: TO SCRAP");
    else
        put_s(t, "NONE. LET GO: NOTHING TAKEN");
    note(t);
}

/* SEL: a tap is its page, as it comes up; held, it says what ALGO and OCT do under it; and what was taken lands as it is let go */
#define SEL_MS 500
static void sel_held(int down)
{
    if (!ui.sel_at)
        return;
    if (down) {
        if (!ui.sel_used && !ui.sel_hint && since(ui.sel_at) >= SEL_MS) {
            ui.sel_hint = 1;
            note(core.piece == scrap() ? "ALGO: CARRY IT. OCT: BACK" : "ALGO: TAKE LINES. OCT: SCRAP");
        }
        if (ui.sel_n || (ui.sel_hint && !ui.sel_used))
            ui.note_at = plat_ms();      /* (it stands as long as the hand is there) */
        return;
    }
    if (!ui.sel_used && !ui.sel_hint)
        section(S_CLICKS);
    else if (ui.sel_n && ui.sel_piece < scrap() && core.piece == ui.sel_piece)
        take_lines(ui.sel_piece, ui.sel_n > 0 ? ui.sel_row : ui.sel_row + ui.sel_n + 1, ui.sel_n > 0 ? ui.sel_row + ui.sel_n - 1 : ui.sel_row);
    ui.sel_at = 0;
    ui.sel_n = 0;
    ui.redraw = 1;
}

/* whether row r of what is played is one being taken, or carried */
static int taken(int r)
{
    if (!ui.sel_at || !ui.sel_n || core.piece != ui.sel_piece)
        return 0;
    if (core.piece == scrap())
        return kept_as((uint32_t)r) == ui.sel_row;
    return ui.sel_n > 0 ? r >= ui.sel_row && r < ui.sel_row + ui.sel_n : r <= ui.sel_row && r > ui.sel_row + ui.sel_n;
}

/* the row the screen is around: the reader's, or the end of what is being taken */
static uint32_t eye(void)
{
    int r;
    if (!ui.sel_at || !ui.sel_n || core.piece != ui.sel_piece)
        return core.row;
    r = core.piece == scrap() ? woe_index(&core.sc, ui.sel_row) : ui.sel_row + ui.sel_n + (ui.sel_n > 0 ? -1 : 1);
    return r < 0 ? core.row : (uint32_t)r;
}

static void undo(void)
{
    uint32_t k = (ui.undos - 1u) % 16u, u;
    int row, drew = ui.undos && ui.undo_piece == core.piece;
    if (pasts && (!drew || past[pasts - 1u].deed > ui.undo[k].deed)) {
        set.scrap = past[--pasts].s;
        ui.sel_n = 0;
        post();
        scrap_note("SCRAP: ONE BACK. ");
        return;
    }
    if (!drew) {
        note("NOTHING TO TAKE BACK");
        return;
    }
    u = ui.undo[k].v;
    row = core.piece < scrap() ? ui.undo[k].row : woe_index(&core.sc, ui.undo[k].row);
    (void)put_ed(core.piece, ui.undo[k].row, ui.undo[k].step, u);
    if (row >= 0)
        send((uint32_t)row, ui.undo[k].step, u, 0);
    ui.undos--;
    if (ui.undos % 16u == 0u)            /* (sixteen are kept) */
        ui.undos = 0;
    note("TOOK ONE BACK");
}

static void clean(void)                  /* the row in hand, as it was drawn in 1997 */
{
    uint32_t s, n = 0;
    if (core.piece == scrap()) {
        drop();
        return;
    }
    for (s = 0; s < 16u; s++)
        if (core.drawn[core.row][s]) {
            (void)put_ed(core.piece, core.row, s, 0);
            send(core.row, s, 0, 0);
            n++;
        }
    ui.undos = 0;
    note(n ? "THIS ROW IS THE ART AGAIN" : "THIS ROW IS THE ART");
}

static void black(int k)
{
    if (k < BRUSHES) {
        if (k == 7 && ui.brush == 7)
            ui.letter++;
        ui.brush = k;
        note(k < 3 ? "BRUSH: SHADE. WHITE KEYS DRAW" : k < 5 ? "BRUSH: BLOCK. WHITE KEYS DRAW" : k == 5 ? "BRUSH: LINE. WHITE KEYS DRAW"
             : k == 6 ? "BRUSH: DOT. WHITE KEYS DRAW" : "BRUSH: LETTER. AGAIN: ANOTHER");
    } else if (k == 8) {
        ui.ink = ui.ink % 15 + 1;
        note("ITS COLOUR IS ITS NOTE");
    } else if (k == 9)
        undo();
    else
        clean();
}

static void button(int b)
{
    int k;
    for (k = 0; k < NSECT; k++)
        if (SECT_BTN[k] == b && b != B_HOME && b != B_SEL)
            section(k);
    if (b == B_SEL)
        sel_down();
    if (b == B_HOME)
        home_down();
    if ((b == B_OCTUP || b == B_OCTDN) && ui.sel_at) {
        ui.sel_used = 1;                 /* to the SCRAP from anywhere, and back */
        piece(want[A_PIECE] == scrap() ? ui.back : scrap());
    } else if (b == B_OCTUP || b == B_OCTDN)
        piece(want[A_PIECE] + (b == B_OCTUP ? 1 : -1));
    else if (b == B_PLAY) {
        want_stop = !want_stop;
        note(want_stop ? "STOPPED. PLAY: FROM THIS ROW" : "PLAYING");
    } else if (b == B_SAVE)
        keep();
    else if (b == B_EDIT) {
        hold_row(ui.held_loop < 0);
        note(ui.held_loop >= 0 ? "THIS ROW REPEATS. EDIT: GO ON" : "ON THROUGH THE ART");
    } else if (b == B_REC) {
        for (k = 0; k < NP; k++)
            ui.was[k] = want[k];
        ui.temp = 1;
        note("LET GO: IT SPRINGS BACK");
    }
    ui.redraw = 1;
}

/* e clicks as steps: a slow hand gets one for one, a spun knob covers its range in some 36 clicks (as GNOMON's, tuned on lf1m's hands) */
static int32_t quick(int p, int32_t e)
{
    uint32_t now = plat_ms(), dt = now - ui.spun_at;
    int32_t v, all = 0, n;
    float most, x;
    if (ui.spun != p || dt > 120u || (float)e * ui.speed < 0.0f)
        ui.speed = ui.owed = 0.0f;
    else
        ui.speed += 0.5f * ((float)e * 1000.0f / (float)(dt < 8u ? 8u : dt) - ui.speed);
    ui.spun = p;
    ui.spun_at = now;
    for (v = SK_PAR[p].lo; v < SK_PAR[p].hi && all < 1000; all++)
        v = woe_step(p, v, 1);
    most = (float)all * (1.0f / 36.0f);
    x = ((ui.speed < 0.0f ? -ui.speed : ui.speed) - 35.0f) * (1.0f / 75.0f);
    if (most <= 1.0f || x <= 0.0f) {
        ui.owed = 0.0f;
        return e;
    }
    ui.owed += (float)e * (1.0f + (most - 1.0f) * (x > 1.0f ? 1.0f : x));
    n = (int32_t)ui.owed;
    ui.owed -= (float)n;
    return n;
}

static void turn(int k, int32_t e)
{
    int p = PAGE[ui.page].k[k].p, v;
    char t[48], u[24];
    if (!PAGE[ui.page].k[k].label) {
        note("NO DIAL ON THIS KNOB");
        return;
    }
    if (p == A_PIECE) {
        piece(want[p] + (e > 0 ? 1 : -1));
        return;
    }
    if (p == A_GENRE) {
        genre(want[p] + (e > 0 ? 1 : -1));
        return;
    }
    if (p == A_LOOP)
        ui.held_loop = -1;
    v = woe_step(p, want[p], quick(p, e));
    ui.turned = p;
    ui.told_at = 0;
    ui.map = 0;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (v == want[p])
        return;
    want[p] = (int16_t)v;
    put_name(t, p);
    put_value(u, p, v);
    app_say(t, u);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, gone = ui.btn & ~btn, lit = 0, klit = 0, kmid = 0;
    int32_t e;
    int k;
    ui.btn = btn;
    ui.keys = keys;
    if (gone >> B_REC & 1u && ui.temp) {
        for (k = 0; k < NP; k++)
            if (k != A_PIECE && k != A_TEMPO && k != A_KEY)
                want[k] = ui.was[k];
        if (ui.was[A_PIECE] == want[A_PIECE]) {
            want[A_TEMPO] = ui.was[A_TEMPO];
            want[A_KEY] = ui.was[A_KEY];
        }
        ui.temp = 0;
        ui.turned = -1;
        note("BACK");
    }
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    home_held((int)(btn >> B_HOME & 1u));
    if ((e = plat_enc(EN_SELECT)) != 0) {   /* a page a click, round and round */
        go(((ui.page + (int)e) % NPAGE + NPAGE) % NPAGE);
        if (!ui.walked)                  /* it was the piece's until 2026-12-23: say once where that went */
            note("SELECT: PAGES. OCT: THE PIECE");
        ui.walked = 1;
    }
    if ((e = plat_enc(EN_PRESET)) != 0)
        genre(want[A_GENRE] + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (ui.sel_at)
            sel_turn((int)e);
        else
            want_rows += e;
    }
    sel_held((int)(btn >> B_SEL & 1u));
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(k, e);
    for (k = 0; k < 16; k++)
        if (down >> WHITE[k] & 1u)
            press((uint32_t)k);
    for (k = 0; k < 11; k++)
        if (down >> BLACK[k] & 1u)
            black(k);
    for (k = 0; k < 16; k++) {           /* the keys are the row: lit where it is, half where a character stands */
        uint32_t v = core.drawn[core.row][k];
        v = v ? v & 255u : art_at(core.row, (uint32_t)k)[0];
        if (!want_stop && (uint32_t)k == core.step)
            klit |= 1u << WHITE[k];
        else if (woe_part(v) != WOE_NONE)
            kmid |= 1u << WHITE[k];
    }
    klit |= 1u << BLACK[ui.brush];
    if (!want_stop && core.step % 4u == 0u && core.t_kick > 0.3f)
        lit |= 1u << B_PLAY;
    lit |= 1u << SECT_BTN[PAGE[ui.page].sect];
    if (ui.held_loop >= 0)
        lit |= 1u << B_EDIT;
    if (ui.temp)
        lit |= 1u << B_REC;
    plat_lights(lit, klit, ((1u << NB) - 1u) & ~lit, 0u, 1);
    plat_lights_mid(0u, kmid);
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ screen --- */
static const uint8_t INK[16][3] = {      /* the PC's */
    { 0, 0, 0 }, { 170, 0, 0 }, { 0, 170, 0 }, { 170, 85, 0 }, { 0, 0, 170 }, { 170, 0, 170 }, { 0, 170, 170 }, { 170, 170, 170 },
    { 85, 85, 85 }, { 255, 85, 85 }, { 85, 255, 85 }, { 255, 255, 85 }, { 85, 85, 255 }, { 255, 85, 255 }, { 85, 255, 255 }, { 255, 255, 255 }
};
enum { LN_KICK, LN_RUBBER, LN_CLICKS, LN_DRIPS, LANES };
static const uint32_t LANE[LANES] = { DO_LOW, DO_RUBBER, DO_CLICKS, DO_DRIPS };
static const uint16_t LANE_C[LANES] = { RGB(235, 235, 235), RGB(255, 80, 150), RGB(80, 220, 230), RGB(250, 190, 60) };
#define C_OFF RGB(255, 170, 60)          /* what has come off the art, or moves by itself */

#define Y_ART 17
#define ROWS 23
#define H_ART (6 * ROWS)
#define Y_ROW 157
#define H_ROW 25
#define Y_DIAL 184
#define H_SAY 38
#define H_TELL 54
/* with the controls off: a row 8 high (as tall as a monitor of 1997 drew it), or 6 and more of them for a piece longer than that; drawn
 * in two halves, since a canvas is 144 high at most; and the row in hand at one and a half times its size */
#define H_BARE 184
#define H_HALF 96
#define H_BIG 56

static uint16_t mix(const uint8_t *paper, const uint8_t *ink, int cover, int part)   /* cover in 4ths, part in 256ths */
{
    int c[3], i;
    for (i = 0; i < 3; i++) {
        c[i] = (paper[i] * (4 - cover) + ink[i] * cover) * part / 1024;
        c[i] = c[i] > 255 ? 255 : c[i];
    }
    return RGB(c[0], c[1], c[2]);
}

/* the first row on the screen, and how far down a short piece starts */
static uint32_t top_row(int32_t *down, uint32_t fit, uint32_t h, int32_t high)
{
    uint32_t n = core.pc->rows, r = eye(), t;
    *down = n < fit ? (high - (int32_t)(h * n)) / 2 : 0;
    if (n <= fit)
        return 0;
    t = r < fit / 2u ? 0u : r - fit / 2u;
    return t > n - fit ? n - fit : t;
}

/* what a button gives next: "ENV AGAIN: HOW HARD IT HITS" */
static char *put_next(char *b)
{
    int n, next;
    (void)among(ui.page, &n, &next);
    if (PAGE[ui.page].sect == S_HOME)
        return put_s(b, "HOME AGAIN: A MAP. HOLD IT: ONLY THE ART");
    if (n < 2)
        return put_s(b, "HOME: BACK TO THE MAIN FOUR");
    b = put_s(put_s(b, BTN[PAGE[ui.page].sect]), " AGAIN: ");
    if (next < ui.page)
        return put_s(put_s(b, "ROUND TO "), PAGE[next].name);
    return put_s(b, PAGE[next].say);
}

static int same(const char *a, const char *b)   /* (the FM-1 has no strcmp) */
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

static char *put_page(char *b)           /* "ENV  KICK 1/2" */
{
    int n, next, at = among(ui.page, &n, &next);
    b = put_s(put_s(put_s(b, BTN[PAGE[ui.page].sect]), "  "), PAGE[ui.page].name);
    return n > 1 ? put_n(put_s(put_n(put_s(b, " "), at + 1, 0), "/"), n, 0) : b;
}

static const char *const MAP[2][12][2] = {
    { { "HOME", "MAIN FOUR. HOLD: ONLY ART" }, { "ENV", "KICK, 2 PAGES" }, { "ARP", "RUBBER BASS, 2 PAGES" }, { "SEL", "CLICKS, DRIPS. HOLD: LINES" },
      { "FX", "ECHO, ROOM, SENDS" }, { "LFO", "MOVES, THEN FLOOR" }, { "SEQ", "HOW IT IS READ, THE HEAD" }, { "GLO", "TEMPO, KEY, GENRE, PIECE" },
      { "OCT", "THE PIECE. LAST: YOUR SCRAP" }, { "EDIT", "REPEAT THIS ROW" }, { "REC", "HOLD: KNOBS SPRING BACK" }, { "SAVE", "KEEP IT ALL" } },
    { { "SELECT", "EVERY PAGE IN A LINE" }, { "PRESETS", "THE GENRE" }, { "ALGORITHM", "THE ROW. SEL HELD: TAKE IT" }, { "WHITE KEYS", "DRAW ON THE ROW" },
      { "BLACK 1-3", "BRUSH: SHADES" }, { "BLACK 4-5", "BRUSH: BLOCKS" }, { "BLACK 6-8", "LINE, DOT, LETTER" }, { "BLACK 9", "THE COLOUR" },
      { "BLACK 10", "UNDO" }, { "BLACK 11", "ROW AS IT WAS. SCRAP: DROP IT" }, { "PLAY", "STOP AND START" }, { "HOME", "BACK TO THE ART" } }
};

static void draw_map(void)
{
    int i;
    cv_begin(240, H_ART, C_BLACK);
    for (i = 0; i < 12; i++) {
        cv_text(V_X0, 11 * i + 3, &FONT_T, MAP[ui.map - 1][i][0], C_OFF);
        cv_text(82, 11 * i + 3, &FONT_T, MAP[ui.map - 1][i][1], C_WHITE);
    }
    cv_blit(0, Y_ART);
}

/* the art as a picture high points high, its rows h (6 or 8) high: the part of it from y0, on a canvas of 240 x hc */
static void art_part(uint32_t first, uint32_t fit, uint32_t h, int32_t down, int32_t y0, int32_t hc)
{
    uint32_t r, x, i, j, rows = core.pc->rows, hand = core.row, at = core.now.col, s16 = core.step;
    int up[4], k, kick = (int)(54.0f * core.t_kick);
    uint8_t head[16];                    /* where the head is off the clock: a bit a part */
    if (at / 5u != s16)
        at = 5u * s16;
    for (k = 0; k < 16; k++)
        head[k] = 0;
    if (want[H_SHAPE] || want[H_STUT])
        for (k = 0; k < 3; k++)
            head[woe_place(&core, k, core.bar, s16)] |= (uint8_t)(1 << k);
    for (k = 0; k < 3; k++)              /* a character is as bright as the part it plays is up */
        up[k] = 80 + (int)(190.0f * p_clamp(core.up[k], 0.0f, 1.0f));
    up[3] = 200;
    cv_begin(240, hc, C_BLACK);
    for (i = 0; i < fit && first + i < rows; i++) {
        int here, mine;
        const woe_piece *from_p;
        uint32_t at_r;
        int32_t top = down + (int32_t)(h * i) - y0, from = top < 0 ? -top : 0, to = hc - top < (int32_t)h ? hc - top : (int32_t)h;
        r = first + i;
        here = r == hand;
        if (from >= to)
            continue;                    /* (in the other half) */
        mine = taken((int)r);
        from_p = woe_from(&core, r, &at_r);
        for (x = 0; x < WOE_W; x++) {
            uint32_t v = core.drawn[r][x / 5u];
            const uint8_t *c = &from_p->cell[2u * (at_r * WOE_W + x)], *g;
            uint8_t paper[3];
            uint16_t col[5];
            int ch = v ? (int)(v & 255u) : c[0], fg = v ? (int)(v >> 8 & 15u) : c[1] & 15, bg = v ? 0 : c[1] >> 4 & 7, part, lit = here && x == at && !want_stop;
            uint32_t made = 0;
            if (!here && !mine && !bg && (ch == 32 || !ch))
                continue;
            part = here ? 340 : up[core.val[A_GENRE] == (float)G_LATEX ? woe_part((uint32_t)ch) : 3];
            for (k = 0; k < 3; k++)
                paper[k] = lit ? 255 : (uint8_t)(here ? 26 + kick + INK[bg][k] / 2 : INK[bg][k]);
            if (here && !lit && !want_stop && head[x / 5u])   /* a part reads there: in its colour, or theirs together */
                for (k = 0; k < 3; k++) {
                    static const uint8_t C[3][3] = { { 200, 40, 110 }, { 40, 160, 170 }, { 190, 130, 20 } };
                    int j3, sum = 0, n3 = 0;
                    for (j3 = 0; j3 < 3; j3++)
                        if (head[x / 5u] >> j3 & 1)
                            sum += C[j3][k], n3++;
                    paper[k] = (uint8_t)(sum / n3);
                }
            if (mine && !lit) {          /* in hand: on amber */
                paper[0] = (uint8_t)(paper[0] / 2 + 110);
                paper[1] = (uint8_t)(paper[1] / 2 + 58);
                paper[2] = paper[2] / 2;
                part = part < 256 ? 256 : part;
            }
            g = h == 8u ? &TALL[24u * (uint32_t)ch] : &TINY[18u * (uint32_t)ch];
            for (j = 3u * (uint32_t)from; j < 3u * (uint32_t)to; j++) {
                int cover = g[j];
                if (!(made >> cover & 1u)) {
                    col[cover] = swap16(mix(paper, INK[lit ? 0 : here && !fg ? 8 : fg], cover, lit ? 256 : part));
                    made |= 1u << cover;
                }
                cv_px[(uint32_t)(top + (int32_t)(j / 3u)) * 240u + 3u * x + j % 3u] = col[cover];
            }
        }
    }
}

/* the SCRAP before there is a line on it: how one gets there */
static void draw_empty(int32_t y)
{
    static const char *const T[3] = { "NO LINES YET. IN ANY PIECE:", "HOLD SEL AND TURN ALGO TO TAKE SOME.", "LET GO, AND THEY LAND HERE." };
    int i;
    if (core.piece == scrap() && !core.sc.n)
        for (i = 0; i < 3; i++)
            cv_text((240 - text_w(&FONT_T, T[i])) / 2, y + 13 * i, &FONT_T, T[i], i == 1 ? C_OFF : C_WHITE);
}

/* the value in hand, in words, with its top at y */
static void draw_say(int32_t y, int under)
{
    char t[64], *b;
    const sk_par *q = &SK_PAR[ui.turned];
    cv_rect(0, y, 240, H_SAY, C_BLACK);
    cv_rect(0, under ? y : y + H_SAY - 1, 240, 1, C_GRAY);
    b = put_s(put_name(t, ui.turned), "  ");
    put_value(b, ui.turned, want[ui.turned]);
    cv_text(V_X0, y + 4, &FONT_B, t, C_WHITE);
    cv_text(V_X0, y + 23, text_w(&FONT_XS, q->say) > 228 ? &FONT_T : &FONT_XS, q->say, ui.temp ? C_OFF : C_HI);
}

/* the kick is out because FLOOR sent it: for how long yet */
static char *put_away(char *b)
{
    return put_n(put_s(b, "KICK BACK IN "), woe_away(&core), 0);
}

/* the controls off: the art over the whole width and three quarters of the height. What a hand does is still said, at the end the
 * reader is not at, for as long as elsewhere */
static void draw_bare(void)
{
    int32_t down, y0, hc, y;
    uint32_t h = core.pc->rows * 8u > H_BARE ? 6u : 8u, fit = H_BARE / h, first = top_row(&down, fit, h, H_BARE);
    int low = (int32_t)(eye() - first) * (int32_t)h + down <= H_BARE / 2;   /* the words go under */
    for (y0 = 0; y0 < H_BARE; y0 += H_HALF) {
        hc = H_BARE - y0 < H_HALF ? H_BARE - y0 : H_HALF;
        art_part(first, fit, h, down, y0, hc);
        if (y0)
            draw_empty(20);
        if (low == (y0 != 0)) {
            y = low ? hc : 0;
            if (ui.turned >= 0)
                draw_say(low ? y - H_SAY : 0, low);
            else if (ui.note[0]) {
                cv_rect(0, low ? y - Y_ART : 0, 240, Y_ART, C_BLACK);
                cv_text(V_X0, low ? y - Y_ART + 1 : 1, &FONT_XS, ui.note, C_WHITE);
            } else if (woe_away(&core) && !want_stop) {
                char t[40];
                put_away(put_s(t, "LFO FLOOR: "));
                cv_rect(235 - V_X0 - text_w(&FONT_XS, t), low ? y - Y_ART : 0, 240, Y_ART, C_OFF);
                cv_text(240 - V_X0 - text_w(&FONT_XS, t), low ? y - Y_ART + 1 : 1, &FONT_XS, t, C_BLACK);
            }
        }
        cv_blit(0, y0);
    }
}

/* SELECT's line: a mark a page, a gap between two buttons', this one lit; at the right */
static void draw_line(int32_t y)
{
    int32_t i, x = 240 - V_X0;
    for (i = NPAGE - 1; i >= 0; i--) {
        x -= 4;
        cv_rect(x, i == ui.page ? y - 2 : y, 4, i == ui.page ? 8 : 4, i == ui.page ? C_OFF : C_GRAY);
        x -= i && PAGE[i - 1].sect != PAGE[i].sect ? 5 : 1;
    }
}

static void draw_art(void)
{
    int32_t down, y;
    uint32_t first;
    int low;
    if (ui.bare) {
        draw_bare();
        return;
    }
    if (ui.map) {
        draw_map();
        return;
    }
    first = top_row(&down, ROWS, 6u, H_ART);
    low = (int32_t)(eye() - first) * 6 + down <= H_ART / 2;
    art_part(first, ROWS, 6u, down, 0, H_ART);
    draw_empty(18);
    if (ui.turned >= 0)                  /* over the end of the art the reader is not at */
        draw_say(low ? H_ART - H_SAY : 0, low);
    else if (ui.told_at) {               /* a page just opened: its button, which it is, what it is for, what the next press gives */
        char t[64];
        y = low ? H_ART - H_TELL : 0;
        cv_rect(0, y, 240, H_TELL, C_BLACK);
        cv_rect(0, y ? y : H_TELL - 1, 240, 1, C_OFF);
        put_page(t);
        cv_text(V_X0, y + 4, &FONT_B, t, C_OFF);
        draw_line(y + 9);
        cv_text(V_X0, y + 25, &FONT_T, PAGE[ui.page].say, C_WHITE);
        put_next(t);
        cv_text(V_X0, y + 39, &FONT_T, t, C_HI);
    }
    cv_blit(0, Y_ART);
}

/* the first line is for finding the way, on HOME too: the button and page open, the row of how many, what the same button gives next.
 * The piece's name comes when the piece does, and stands on GLO alone, in the row's place, where its knob is */
static char *head_left(char *b)
{
    if (ui.map)
        return put_s(b, ui.map == 1 ? "HOME  THE BUTTONS" : "HOME  KNOBS AND KEYS");
    return put_page(b);
}

static char *head_right(char *b)
{
    int n, next, at;
    (void)among(ui.page, &n, &next);
    if (PAGE[ui.page].sect == S_HOME)
        return put_s(b, ui.map == 1 ? "AGAIN: KNOBS" : ui.map ? "AGAIN: ART" : "AGAIN: MAP");
    if (n < 2)
        return put_s(b, "HOME: BACK");
    if (!same(PAGE[next].name, PAGE[ui.page].name))   /* by name, or by number where the name is the same */
        return put_s(put_s(b, "AGAIN: "), PAGE[next].name);
    at = among(next, &n, &next);
    return put_n(put_s(put_n(put_s(b, "AGAIN: "), at + 1, 0), "/"), n, 0);
}

static void draw_head(void)
{
    char l[40], r[40], t[24];
    int32_t a, z;
    cv_begin(240, Y_ART, C_BLACK);
    if (ui.note[0])
        cv_text(V_X0, 1, &FONT_XS, ui.note, C_WHITE);
    else if (!ui.map && !want_stop && (woe_away(&core) || (woe_waits(&core) && ui.page == P_FLOOR))) {
        int out = woe_away(&core);
        put_page(l);
        if (out)
            put_away(r);
        else
            put_s(r, "KICK WAITS: TOO BARE");
        cv_text(V_X0, 1, &FONT_XS, l, C_OFF);
        a = 240 - V_X0 - text_w(&FONT_XS, r);
        if (out)
            cv_rect(a - 5, 0, 240 - a + 5, Y_ART - 1, C_OFF);
        cv_text(a, 1, &FONT_XS, r, out ? C_BLACK : C_HI);
    } else {
        head_left(l);
        head_right(r);
        a = V_X0 + text_w(&FONT_XS, l);
        z = 240 - V_X0 - text_w(&FONT_XS, r);
        cv_text(V_X0, 1, &FONT_XS, l, C_OFF);
        cv_text(z, 1, &FONT_XS, r, C_HI);
        if (PAGE[ui.page].sect == S_ALL)
            put_s(t, want[A_PIECE] < scrap() ? WOE_PIECE[want[A_PIECE]].name : "SCRAP");
        else
            put_n(put_s(put_n(put_s(t, "ROW "), (int32_t)core.row + 1, 0), "/"), (int32_t)core.pc->rows, 0);
        if (!ui.map)                     /* in the middle of what the two leave */
            cv_text((a + z - text_w(&FONT_T, t)) / 2, 3, &FONT_T, t, C_WHITE);
    }
    cv_blit(0, 0);
}

/* the row in hand: its sixteen characters as the PC drew them, and what each plays under it. One that slipped has an amber line over it */
static void draw_row(void)
{
    uint32_t s, y, k, big = ui.bare != 0, wide = big ? 12u : 8u, high = big ? 24u : 16u;
    int32_t x, l, yl = big ? 32 : 17, dl = big ? 6 : 2;
    cv_begin(240, big ? H_BIG : H_ROW, C_BLACK);
    for (s = 0; s < 16u; s++) {
        woe_cell w = woe_at(&core, core.row, core.pass, core.bar, s);
        int now = s == core.step && !want_stop, on;
        uint16_t c[5];
        const uint8_t *g = &VGA[16u * w.ch], paper[3] = { 70, 70, 84 };
        for (k = 0; k < 5u; k++)
            c[k] = mix(now ? paper : INK[0], INK[w.fg ? w.fg : 8], (int)k, now && k == 4u ? 380 : 256);
        x = (int32_t)(15u * s);
        if (now)
            cv_rect(x, 0, 14, (int32_t)high + (big ? 4 : 1), RGB(70, 70, 84));
        for (y = 0; y < high; y++)
            for (k = 0; k < wide; k++) {
                uint32_t a = k, b = k, d = y, e = y;
                if (big)                 /* a point is two thirds of the character's: it lies over one or two of them each way */
                    a = 2u * k / 3u, b = (2u * k + 1u) / 3u, d = 2u * y / 3u, e = (2u * y + 1u) / 3u;
                on = (g[d] >> (7u - a) & 1) + (g[d] >> (7u - b) & 1) + (g[e] >> (7u - a) & 1) + (g[e] >> (7u - b) & 1);
                if (on)
                    cv_pset(x + (big ? 1 : 3) + (int32_t)k, (int32_t)y + (big ? 2 : 1), c[on]);
            }
        if (w.semi >= 0 && w.ch != 32u)
            cv_rect(x, 0, 14, 1, C_OFF);
        for (l = 0; l < LANES; l++) {
            on = (w.plays & LANE[l]) != 0;
            cv_rect(x + (s % 4u ? 1 : 0), yl + dl * l, s % 4u ? 13 : 14, on ? dl - (int32_t)big : 1, on ? LANE_C[l] : s % 4u ? RGB(24, 24, 28) : RGB(48, 48, 54));
        }
    }
    cv_blit(0, big ? H_BARE : Y_ROW);
}

/* a dot on a dial of radius r half pixels, at i of 0..135 */
static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

static int place(int p, int v)           /* where v is on p's dial, 0..135: as many detents as the hand would turn */
{
    int i, n = 0, all = 0, x;
    for (x = SK_PAR[p].lo, i = 0; x < SK_PAR[p].hi && i < 1000; i++) {
        n += x < v;
        x = woe_step(p, x, 1);
        all++;
    }
    return 135 * n / all;
}

/* a value that moves by itself: where it is now, and how far it goes. The tide moves the cutoff, FADE the parts' levels */
static int moving(int p, int *now, int *from, int *to)
{
    int part = p == L_LEVEL ? 0 : p == C_LEVEL ? 1 : p == V_LEVEL ? 2 : -1;
    if (p == W_CUT && want[W_TIDE]) {
        *from = want[p];
        *to = want[p] + want[W_TIDE];
        *now = want[p] + (int)((float)want[W_TIDE] * core.tide);
        return 1;
    }
    if (part >= 0 && want[A_FADE]) {
        float low = 1.0f - 0.01f * (float)want[A_FADE];
        *to = want[p];
        *from = (int)((float)want[p] * low * low);
        *now = (int)((float)want[p] * core.up[part]);
        return 1;
    }
    return 0;
}

static int lane_of(int p)
{
    return (p >= K_START && p <= K_LEVEL) || (p >= D_BARS && p <= D_SUB) ? LN_KICK : (p >= L_RES && p <= L_MARKS) || p == W_CUT || p == W_TIDE || p == T_BARS ? LN_RUBBER
         : p >= C_TONE && p <= C_LEVEL ? LN_CLICKS : p >= V_TUNE && p <= V_LEVEL ? LN_DRIPS : -1;
}

static void draw_dials(void)
{
    int k, i, a, b, n;
    char t[24];
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    for (k = 0; k < 4; k++) {
        const char *l = PAGE[ui.page].k[k].label;
        int p = PAGE[ui.page].k[k].p, hot = ui.turned == p, at, lane;
        int32_t cx = 30 + 60 * k, cy = 25, r;
        if (!l)
            continue;
        lane = lane_of(p);
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, lane >= 0 ? LANE_C[lane] : hot ? C_WHITE : C_GRAY);   /* the lane it changes */
        at = place(p, want[p]);
        for (i = 0; i <= 135; i++) {     /* 270 degrees from the lower left, 2 a step */
            uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;
            float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
            for (r = 19; r <= 24; r++)
                cv_pset(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64,
                        i <= at ? (hot ? C_WHITE : C_HI) : C_LINE);
            if (i == at)
                for (r = 6; r <= 20; r++)
                    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64, 2, 2, C_WHITE);
        }
        if (moving(p, &n, &a, &b)) {     /* the amber ring: how far it is moved; the dot: where it is now */
            a = place(p, a);
            b = place(p, b);
            for (i = a; i <= b; i++)
                dial_dot(cx, cy, i, 28, 1, C_OFF);
            dial_dot(cx, cy, place(p, n), 23, 5, C_OFF);
        }
        put_value(t, p, want[p]);
        cv_text(cx - text_w(&FONT_XS, t) / 2, 41, &FONT_XS, t, p == A_PIECE || p == A_GENRE || p == A_TEMPO || p == A_KEY || want[p] == woe_stock(want[A_GENRE], p) ? C_HI : C_WHITE);
    }
    cv_blit(0, Y_DIAL);
}

static void draw_moving(void)            /* the dials again, when something on them has moved */
{
    int k, sum = 1, n, a, b;
    for (k = 0; k < 4; k++)
        if (PAGE[ui.page].k[k].label && moving(PAGE[ui.page].k[k].p, &n, &a, &b))
            sum = sum * 137 + place(PAGE[ui.page].k[k].p, n);
    if (sum != ui.live) {
        ui.live = sum;
        draw_dials();
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.turned = ui.spun = -1;
    ui.brush = 3;
    ui.ink = 9;
    ui.told_at = plat_ms() | 1u;         /* it starts by saying where the map is */
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t moved, seen, row;
    static int32_t bare, on = -1;
    uint32_t now = plat_ms(), at;
    input();
    ann_tick(now);
    if (out_moved != moved) {            /* the next piece came by itself */
        moved = out_moved;
        want[A_TEMPO] = (int16_t)woe_tempo(out_piece, want[A_GENRE]);
        want[A_KEY] = (int16_t)woe_key(out_piece);
        want[A_PIECE] = (int16_t)out_piece;
        note_piece(out_piece);
    }
    if (core.piece != on) {              /* it landed: also while it is stopped */
        on = core.piece;
        ui.redraw = 1;
    }
    if (ui.posted && !mailed) {          /* the core has the SCRAP as it is now: show that, also while it is stopped */
        ui.posted = 0;
        ui.redraw = 1;
    }
    if (ui.turned >= 0 && since(ui.turned_at) > 1600) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.told_at && since(ui.told_at) > 3500) {
        ui.told_at = 0;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 1800) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    at = core.struck * 4u + (core.t_kick > 0.66f ? 2u : core.t_kick > 0.33f ? 1u : 0u);   /* a place, and the flash of the kick falling */
    if (ui.redraw) {
        ui.redraw = 0;
        seen = at;
        row = core.row + 256u * core.bar;
        if (ui.bare != bare) {           /* (what lies between the parts is another's) */
            bare = ui.bare;
            lcd_fill(0, 0, 240, 240, C_BLACK);
        }
        if (!ui.bare)
            draw_head();
        draw_art();
        draw_row();
        if (!ui.bare)
            draw_dials();
        ui.drawn_at = now;
    } else if (at != seen && now - ui.drawn_at >= 25u) {
        if (!ui.map)
            draw_art();
        if (at / 4u != seen / 4u) {
            draw_row();
            if (!ui.bare)
                draw_moving();
        }
        if (core.row + 256u * core.bar != row && !ui.bare) {
            row = core.row + 256u * core.bar;
            draw_head();
        }
        seen = at;
        ui.drawn_at = now;
    }
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name (tempo, kick.start) as the audio side has it; sound, clips, bad; step, row, bar, at (the
 * piece being played, from 1); held (EDIT); drawn (places drawn on, in all); there (the character at the last place a key
 * drew on); scrap, line.N, taking (the SCRAP); inked (drawn on, in the piece being played); struck.PART (what the row in hand plays: kick, rubber, clicks, drips, how many of the 16); reach (values with a dial); wide (words too long for
 * their line) */
int app_expect(const char *what, int *got)
{
    static const char *const NAME[LANES] = { "row.kick", "row.rubber", "row.clicks", "row.drips" };
    int p, i, k;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p] == (int)core.val[p] ? applied[p] : -999;   /* (and the core agrees) */
            return 1;
        }
    for (k = 0; k < LANES; k++)
        if (!strcmp(what, NAME[k])) {
            for (*got = 0, i = 0; i < 16; i++)
                *got += (woe_at(&core, core.row, core.pass, core.bar, (uint32_t)i).plays & LANE[k]) != 0;
            return 1;
        }
    if (!strcmp(what, "step"))
        *got = sk_step(&core);
    else if (!strcmp(what, "row"))
        *got = (int)core.row;
    else if (!strcmp(what, "bar"))
        *got = (int)core.bar;
    else if (!strcmp(what, "at"))
        *got = core.piece + 1;
    else if (!strcmp(what, "held"))
        *got = ui.held_loop >= 0;
    else if (!strcmp(what, "drawn"))
        *got = set.n;
    else if (!strcmp(what, "there")) {
        i = ui.undo[(ui.undos - 1u) % 16u].row;
        i = core.piece == scrap() ? woe_index(&core.sc, i) : i;
        *got = ui.undos && i >= 0 ? core.drawn[i][ui.undo[(ui.undos - 1u) % 16u].step] & 255 : 0;
    } else if (!strcmp(what, "scrap"))   /* lines on it, if the core has the same */
        *got = core.sc.n == set.scrap.n ? core.sc.n : -999;
    else if (!strcmp(what, "apart"))     /* how many of a bar's reads are off the clock */
        for (*got = 0, p = 0; p < 48; p++)
            *got += woe_place(&core, p % 3, core.bar, (uint32_t)p / 3u) != p / 3;
    else if (!strcmp(what, "taking"))
        *got = ui.sel_at ? ui.sel_n : 0;
    else if (!strncmp(what, "line.", 5)) {   /* line.N: where the SCRAP's Nth is from, its piece * 1000 + its row, both from 1 */
        for (i = 0, what += 5; *what >= '0' && *what <= '9'; what++)
            i = 10 * i + *what - '0';
        i--;
        *got = i >= 0 && i < core.sc.n ? 1000 * (core.sc.l[i].piece + 1) + core.sc.l[i].row + 1 : 0;
    } else if (!strcmp(what, "inked"))   /* places drawn on in the piece being played, as the core has them */
        for (*got = 0, p = 0; p < WOE_ROWS * 16; p++)
            *got += core.drawn[p / 16][p % 16] != 0;
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "wide")) {    /* how many of the values' words do not fit on their line */
        for (*got = 0, p = 0; p < NP; p++)
            if (text_w(&FONT_T, SK_PAR[p].say) > 232) {
                printf("too wide: %s\n", SK_PAR[p].say);
                ++*got;
            }
        for (i = 0, p = ui.page, ui.map = 0; i < NPAGE; i++) {   /* and the pages', and the map's */
            char t[64];
            ui.page = i;
            put_next(t);
            *got += text_w(&FONT_T, t) > 232 || text_w(&FONT_T, PAGE[i].say) > 232;
            put_page(t);
            *got += text_w(&FONT_B, t) > 122;   /* (SELECT's line is beside it) */
            head_left(t);
            k = text_w(&FONT_XS, t);
            head_right(t);
            k += text_w(&FONT_XS, t) + text_w(&FONT_T, "ROW 888/888");
            if (k > 240 - 2 * V_X0 - 12)
                printf("too wide a first line: page %d, %d\n", i, k), ++*got;
        }
        ui.page = p;
        for (i = 0; i < 24; i++)
            *got += text_w(&FONT_T, MAP[i / 12][i % 12][0]) > 72 || text_w(&FONT_T, MAP[i / 12][i % 12][1]) > 152;
    } else if (!strcmp(what, "map"))
        *got = ui.map;
    else if (!strcmp(what, "away"))      /* the kick out, by FLOOR: bars until it is back */
        *got = woe_away(&core);
    else if (!strcmp(what, "waits"))
        *got = woe_waits(&core);
    else if (!strcmp(what, "bare"))
        *got = ui.bare;
    else if (!strcmp(what, "reach")) {
        int n = 0;
        for (p = 0; p < NP; p++) {
            int has = 0;
            for (i = 0; i < NPAGE; i++)
                for (k = 0; k < 4; k++)
                    has |= PAGE[i].k[k].label && PAGE[i].k[k].p == p;
            n += has;
        }
        *got = n;
    } else
        return 0;
    return 1;
}
#endif
