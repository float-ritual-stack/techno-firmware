/* SPDX-License-Identifier: MPL-2.0 */
/* THUMP's app. The picture is the kick itself: its own sound, worked out by the same code that plays it, with the time stretched where the
 * knock is; the line over it is the pitch falling. The thin outline is BEFORE: the kick as it came, or as REC marked it.
 *   HOME          the four big dials; again: on the way to another kick. SELECT turns through every page, the buttons are shortcuts
 *   ENV knock (fall, click)  SEL body  FX dirt  LFO tail  GLO rumble  SEQ pattern  EDIT what every key does
 *   ALGO          TUNE, on every page. BLACK 10, 11: a semitone down, up
 *   PRESET        every kick, one after the other, yours too
 *   WHITE KEYS    sixteen kicks; on SEQ the sixteen steps, each a hit, a hard one, a soft one or none. SAVE: keep this one there; SAVE again: load one of your own sixteen
 *   BLACK 1       hit it. 2, held: BEFORE. 3-5, held: only the body, the click, the rumble. 6, 7: hats and a bass beside it
 *   BLACK 8, 9    a cousin of this kick; a new one out of two others
 *   OCT-, OCT+    undo, redo. REC: this is BEFORE now. ARP: the kick as it came. PLAY: stop, start
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start.
 * The words, the dials' drawing and the colours are sketches/offcuts/app.c's. */
#include "app.h"
#include "fastmath.h"

#define SET_MAGIC 0x31504854u            /* "THP1" */
#define OWN 16
enum { U_FAR = SK_DEEP, U_OTHER, U_BARS, U_N };   /* the app's own dials: HOME's second page */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];
static volatile int16_t want[T_NOWN], want_tempo;
static volatile uint32_t want_steps, want_marks, want_stop, want_only, want_with, want_hits;
static int16_t applied[T_NOWN], applied_tempo;
static uint32_t done_hits;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

typedef struct { int16_t own[T_NOWN], tempo; uint16_t steps, soft, hard; } kept_t;
static struct { uint32_t magic; uint32_t used; kept_t kick[OWN]; } set;

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_ENV, S_SEL, S_FX, S_LFO, S_GLO, S_SEQ, S_EDIT, NSECT };
static const char *const SECT[NSECT] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "EDIT" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_EDIT };
typedef struct { uint8_t sect; const char *name, *say; int8_t k[4]; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "FOUR BIG DIALS", "EACH TURNS SEVERAL OF THE SMALL ONES", { T_KNOCK, T_BODY, T_DIRT, T_TAIL } },
    { S_HOME, "TO ANOTHER KICK", "SLIDE FROM THIS KICK TOWARDS ANOTHER", { U_FAR, U_OTHER, U_BARS, -1 } },
    { S_ENV, "KNOCK: THE FALL", "THE PITCH FALLS FROM TOP TO TUNE", { T_TOP, T_DROP, T_BEND, T_TUNE } },
    { S_ENV, "KNOCK: THE CLICK", "THE TICK ON THE VERY FRONT", { T_CLICK, T_CLICKAT, T_CLICKMS, T_GLUE } },
    { S_SEL, "BODY", "WHAT IS FALLING: A SINE, OR WORSE", { T_SQUARE, T_FOLD, T_GROWL, T_SKIN } },
    { S_FX, "DIRT", "DRIVE IT, THEN PUT A LID ON IT", { T_DRIVE, T_DARK, T_SHUT, T_NOISE } },
    { S_LFO, "TAIL", "HOW IT FADES, AND ON WHICH NOTE", { T_HOLD, T_LENGTH, T_SHAPE, T_TUNE } },
    { S_GLO, "RUMBLE", "THE KICK IN A LOW ROOM, UNDER ITSELF", { T_RUMBLE, T_RTONE, T_RGRIT, T_RBACK } },
    { S_SEQ, "PATTERN", "WHITE KEYS: HIT, HARD, SOFT, OFF", { T_PATTERN, T_TEMPO, T_DRIFT, T_LEVEL } },
    { S_EDIT, "THE KEYS", "WHAT EVERY KEY DOES", { -1, -1, -1, -1 } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
static const char *const LABEL[U_N] = {
    "KNOCK", "BODY", "DIRT", "TAIL", "TUNE", "TOP", "DROP", "BEND", "CLICK", "CLICK AT", "CLICK FOR", "GLUE", "SQUARE", "FOLD", "GROWL", "SKIN",
    "DRIVE", "DARK", "SHUT", "NOISE", "HOLD", "LENGTH", "SHAPE", "DRIFT", "RUMBLE", "TONE", "GRIT", "BACK", "LEVEL", "PATTERN", "TEMPO",
    "HOW FAR", "TOWARDS", "BY ITSELF" };
static const sk_par EXTRA[U_N - SK_DEEP] = {
    { "far", "%", "HOW FAR ALONG THE WAY TO THE OTHER KICK", 0, 100, 0, 0, 0, 0, 0 },
    { "towards", "", "WHICH KICK IT IS ON THE WAY TO", 0, TH_KICKS - 1, 8, 0, 0, 0, 0 },
    { "by-itself", "BARS", "IT GOES THERE AND BACK IN SO MANY BARS.  0: NEVER", 0, 32, 0, 0, 0, 0, 0 },
};
static const sk_par *par(int id) { return id < SK_DEEP ? &SK_PAR[id] : &EXTRA[id - SK_DEEP]; }

#define X0 8
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 134
#define Y_DIAL 180
#define PIC_H (Y_LINE - Y_PIC)
#define GROUND RGB(34, 26, 22)           /* (OFFCUTS's: lf1m, of black and cyan on the FM-1's own screen, "/really/ hard on the eyes") */
#define CREAM RGB(255, 246, 226)
#define SAND RGB(214, 196, 170)
#define RIM RGB(92, 76, 64)
#define SUN RGB(255, 178, 72)
#define CUT_C RGB(255, 138, 92)

#define NUNDO 12
typedef struct { int16_t lo[240], hi[240]; uint8_t hz[240]; } shape_t;   /* the picture's columns: its lowest and highest, 1/40ths of a pixel; where the pitch is, rows from the top */
static struct {
    th_set now, was, undo[NUNDO], base;  /* was: BEFORE. base: what a run of cousins is made from */
    int32_t page, save, at, bars, turned, spun, tempo, pattern;   /* at: 0..15 the built-in kicks, 16.. yours */
    uint32_t turned_at, note_at, drawn_at, spun_at, btn, keys, nz, steps, soft, hard;
    int32_t undo_n, undo_at;             /* how many are kept; where in them we are (undo_n: at the newest) */
    float owed;
    uint8_t redraw, before, changed, cousins, stale, hats, bass;
    int8_t edge;
    char note[48], woke[48];
    /* the picture, worked out a piece a frame */
    kx_kick sim;
    kx_vals sv;
    int16_t shown[T_NOWN];               /* the values the picture is of */
    int32_t col, left, prev, ms, which;   /* which: 0 this kick, 1 BEFORE; col 240: done */
    uint32_t at_n;
    shape_t shape[2], work;
    float buf[K_TICK];
} ui;

static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }

/* ------------------------------------------------------------------- audio --- */
void app_init(void)
{
    int i;
    int ok = plat_store_size(OBJ_SETTINGS) == (int)sizeof set && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && set.magic == SET_MAGIC;
    if (!ok) {
        set.magic = SET_MAGIC;
        set.used = 0;
    }
    sk_init(&core, 1u, sk_mem);
    ui.at = 2;                           /* RED LINE */
    th_load(&ui.now, TH_KICK[ui.at].v);
    ui.now.other = 13;
    ui.was = ui.base = ui.now;
    ui.tempo = SK_PAR[T_TEMPO].def;
    ui.steps = TH_STEPS[0];
    for (i = 0; i < T_NOWN; i++) {
        want[i] = (int16_t)th_value(&ui.now, T_OWN + i);
        applied[i] = -32768;
    }
    want_tempo = (int16_t)ui.tempo;
    want_steps = ui.steps;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int p, moved = 0;
    for (p = 0; p < T_NOWN; p++) {
        int16_t x = want[p];
        moved |= x != applied[p];
        applied[p] = x;
    }
    if (moved)
        th_own(&core, applied);
    if (want_tempo != applied_tempo) {
        applied_tempo = want_tempo;
        sk_deep(&core, T_TEMPO, applied_tempo);
    }
    th_steps(&core, want_steps, want_marks & 0xFFFFu, want_marks >> 16);
    th_only(&core, (int)want_only);
    th_with(&core, (int)(want_with & 1u), (int)(want_with >> 1));
    th_stop(&core, (int)want_stop);
    if (done_hits != want_hits) {
        done_hits = want_hits;
        th_hit(&core);
    }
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

/* what the hand has, on its way to the sound */
static void push(void)
{
    const th_set *s = ui.before ? &ui.was : &ui.now;
    int i;
    for (i = 0; i < T_NOWN; i++)
        want[i] = (int16_t)th_value(s, T_OWN + i);
    want_tempo = (int16_t)ui.tempo;
    want_marks = ui.soft | ui.hard << 16;
    want_steps = ui.steps;
    ui.stale = 1;
}

/* ------------------------------------------------------------------- words --- */
static char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}

static int len_of(const char *s) { int n = 0; while (n < 200 && s[n]) n++; return n; }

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

static void note(const char *a, const char *b)   /* (a may be ui.note itself) */
{
    put_s(put_s(ui.note, a), b);         /* (47 letters at most) */
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

/* a frequency's nearest note, as a MIDI number, and how many cents over it (under a semitone a straight line does) */
static int note_of(float hz, int *cents)
{
    int n = 20;
    while (n < 60 && p_note_hz(n) * 1.0293f < hz)
        n++;
    if (cents) {
        float c = 1731.2f * (hz / p_note_hz(n) - 1.0f);
        *cents = (int)(c < 0.0f ? c - 0.5f : c + 0.5f);
    }
    return n;
}
static char *put_note(char *b, float hz, int with_cents)   /* "F#1 +4 CENTS" */
{
    static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int c, n = note_of(hz, &c);
    b = put_n(put_s(b, N[n % 12]), n / 12 - 1, 0);
    if (with_cents && c)
        b = put_s(put_n(put_s(b, c > 0 ? " +" : " "), c, 0), " CENTS");
    return b;
}

static int val(int id)
{
    return id == U_FAR ? ui.now.far : id == U_OTHER ? ui.now.other : id == U_BARS ? ui.bars : id == T_TEMPO ? ui.tempo : id == T_PATTERN ? ui.pattern :
           th_value(ui.before ? &ui.was : &ui.now, id);
}

static char *put_value(char *b, int id, int v)
{
    const sk_par *q = par(id);
    if (id == T_PATTERN)
        return put_s(b, v < 0 ? "YOURS" : TH_PATTERN[v]);
    if (id == U_OTHER)
        return put_s(b, TH_KICK[v].name);
    if (id == T_DARK && v >= q->hi)
        return put_s(b, "NO LID");
    if (id == U_BARS && !v)
        return put_s(b, "NEVER");
    if (q->lo < 0 && v > 0)
        *b++ = '+';
    b = put_n(b, v, q->dec);
    if (q->unit[0])
        b = put_s(put_s(b, q->unit[0] == '%' ? "" : " "), q->unit);
    if (id == U_BARS && v == 1)
        *--b = 0;
    return b;
}

/* ------------------------------------------------------------------- hands --- */
static void copy_set(th_set *a, const th_set *b)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        a->pos[i] = b->pos[i];
    for (i = 0; i < 4; i++)
        a->fat[i] = b->fat[i];
    a->far = b->far;
    a->other = b->other;
}

static void mark(void)                   /* what is now can be come back to: call it before a change */
{
    int i;
    ui.undo_n = ui.undo_at;              /* (what was undone and not redone is gone) */
    if (ui.undo_n == NUNDO - 1) {        /* (the last place is for the present, when OCT- leaves it) */
        for (i = 0; i < NUNDO - 2; i++)
            copy_set(&ui.undo[i], &ui.undo[i + 1]);
        ui.undo_n--;
    }
    copy_set(&ui.undo[ui.undo_n++], &ui.now);
    ui.undo_at = ui.undo_n;
}

static void step_back(int d)
{
    if (d < 0 ? !ui.undo_at : ui.undo_at + 1 >= ui.undo_n) {
        note(d < 0 ? "NOTHING TO UNDO" : "NOTHING TO REDO", "");
        return;
    }
    if (d < 0 && ui.undo_at == ui.undo_n) {   /* from the present: it is kept too, to come back to */
        copy_set(&ui.undo[ui.undo_n++], &ui.now);
        ui.undo_at = ui.undo_n - 1;
    }
    ui.undo_at += d;
    copy_set(&ui.now, &ui.undo[ui.undo_at]);
    ui.bars = 0;
    ui.cousins = 0;
    ui.spun = ui.turned = -1;
    push();
    note(d < 0 ? "UNDONE" : "REDONE", d < 0 ? ".  OCT+ BRINGS IT BACK" : "");
}

static const char *name_at(int k) { return k < TH_KICKS ? TH_KICK[k].name : "YOURS"; }

static void load(int k)                  /* a kick off a key: and it is heard, whatever plays */
{
    char t[24];
    mark();
    th_load(&ui.now, k < TH_KICKS ? TH_KICK[k].v : set.kick[k - TH_KICKS].own);
    copy_set(&ui.was, &ui.now);
    ui.at = k;
    ui.changed = ui.cousins = 0;
    ui.bars = 0;
    ui.turned = ui.spun = -1;
    push();
    if (want_stop)
        want_hits++;
    put_n(t, k - TH_KICKS + 1, 0);
    if (k < TH_KICKS) {
        put_s(put_s(put_s(ui.note, TH_KICK[k].name), ", "), TH_KICK[k].from);
        note(ui.note, "");
    } else
        note("YOURS, WHITE KEY ", t);
}

static void keep(int k)
{
    char t[8];
    int i;
    for (i = 0; i < T_NOWN; i++)
        set.kick[k].own[i] = (int16_t)th_value(&ui.now, T_OWN + i);
    set.kick[k].tempo = (int16_t)ui.tempo;
    set.kick[k].steps = (uint16_t)ui.steps;
    set.kick[k].soft = (uint16_t)ui.soft;
    set.kick[k].hard = (uint16_t)ui.hard;
    set.used |= 1u << k;
    put_n(t, k + 1, 0);
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0)
        note("IT COULD NOT BE SAVED", "");
    else
        note("SAVED ON WHITE KEY ", t);
    ui.at = TH_KICKS + k;
    ui.changed = 0;
    copy_set(&ui.was, &ui.now);
    ui.save = 0;
}

static int pages(int s, int *first)      /* how many a button has */
{
    int i, n = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s && !n++)
            *first = i;
    return n;
}

static void go(int page)
{
    ui.page = (page + NPAGE) % NPAGE;
    ui.turned = -1;
    ui.save = 0;
    ui.note[0] = 0;
    ui.redraw = 1;
    app_say(SECT[PAGE[ui.page].sect], PAGE[ui.page].name);
}

static void section(int s)               /* its first page; again: its next */
{
    int first = 0, n = pages(s, &first);
    go(PAGE[ui.page].sect == s && !ui.save ? first + (ui.page - first + 1) % n : first);
}

/* a dial whose sound hangs on another that is off: that one comes up, and the screen says so */
static void wake(int id)
{
    const sk_par *q = par(id);
    int by = q->need - 1, need = q->need && val(by) == q->need_not, use = q->need_use;
    char *b;
    ui.woke[0] = 0;
    if (id == T_SHUT && val(T_DRIVE) < 22 && val(T_SQUARE) < 10 && val(T_FOLD) < 10 && val(T_GROWL) < 10)
        by = T_DRIVE, need = 1, use = 40;
    if (!need)
        return;
    th_turn(&ui.now, by, use);
    b = put_s(put_s(put_s(ui.woke, LABEL[by]), " UP TO "), "");
    put_s(put_value(b, by, use), " TOO, SO YOU HEAR THIS");
}

static void set_to(int id, int v)
{
    const sk_par *q = par(id);
    ui.edge = v < q->lo ? -1 : v > q->hi ? 1 : 0;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (id == T_TEMPO)
        ui.tempo = v;
    else if (id == T_PATTERN) {
        ui.pattern = v;
        ui.steps = TH_STEPS[v];
        ui.soft = TH_SOFT[v];
        ui.hard = TH_HARD[v];
    } else if (id == U_BARS)
        ui.bars = v;
    else if (id == U_FAR || id == U_OTHER) {
        if (id == U_FAR)
            ui.now.far = (int16_t)v, ui.bars = 0;
        else
            ui.now.other = (int16_t)v;
        ui.changed = 1;
    } else {
        if (id >= T_OWN)
            ui.bars = 0;                 /* (th_turn stops a slide where it is) */
        th_turn(&ui.now, id, v);
        ui.changed = 1;
    }
    push();
}

static void turning(int id)              /* a hand has taken this dial: from here one OCT- takes it back */
{
    if (ui.spun != id || since(ui.spun_at) > 1500) {
        ui.owed = 0.0f;
        if (id != T_TEMPO && id != T_PATTERN && id != U_BARS)
            mark();
    }
    ui.spun = id;
    ui.cousins = 0;
    ui.turned = id;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
}

static void turn(int id, int32_t e)
{
    const sk_par *q;
    char t[48];
    int32_t dt;
    int v, w;
    float most;
    if (id < 0) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    if (ui.before)
        return;
    q = par(id);
    v = val(id);
    dt = since(ui.spun_at);
    turning(id);
    wake(id);
    ui.spun_at = plat_ms();
    if (q->hi - q->lo < 40)              /* one with a few places goes a place a detent */
        w = v + (int)e;
    else {                               /* the rest by their dials: a hundredth a detent, three when it is spun */
        most = dt < 30 ? 3.0f : dt < 60 ? 1.8f : 1.0f;
        if (id >= T_OWN && id < T_TEMPO && id != T_TUNE) {
            w = th_at(id, th_pos(id, (float)v) + 0.01f * most * (float)e);
            if (w == v)
                w = v + (int)e;
            if ((e > 0 && v >= q->hi) || (e < 0 && v <= q->lo))
                w = v + (int)e;
        } else
            w = v + (int)((float)e * (q->lo < 0 ? 2.0f * most : id == T_TUNE ? (most > 1.0f ? 4.0f * most : 2.0f) : most));   /* (TUNE: 0.2 Hz, some 7 cents) */
        if (q->lo < 0 && q->hi > 0 && ((v < 0 && w > 0) || (v > 0 && w < 0)))
            w = 0;                       /* the middle is where it does nothing: not to be missed */
    }
    set_to(id, w);
    put_value(t, id, val(id));
    app_say(LABEL[id], t);
}

static void semitone(int d)
{
    int c, n = note_of(0.1f * (float)val(T_TUNE), &c);
    ui.spun = -1;                        /* each press is a step of its own to undo */
    turning(T_TUNE);
    ui.spun_at = plat_ms();
    ui.woke[0] = 0;
    set_to(T_TUNE, (int)(10.0f * p_note_hz(n + d) + 0.5f));
}

static float dice(void) { ui.nz = ui.nz * 1664525u + 1013904223u; return (float)(ui.nz >> 8) * (1.0f / 16777216.0f); }

static void cousin(void)                 /* six of its dials moved a little: always from the same kick, however often it is pressed */
{
    int i, n;
    mark();
    if (!ui.cousins)
        copy_set(&ui.base, &ui.now);
    copy_set(&ui.now, &ui.base);
    for (n = 0; n < 6; n++) {
        i = T_TOP + (int)(dice() * (float)(T_LEVEL - T_TOP));
        th_turn(&ui.now, i, th_at(i, th_pos(i, (float)th_value(&ui.now, i)) + 0.36f * (dice() - 0.5f)));
    }
    ui.cousins = ui.changed = 1;
    push();
    note("A COUSIN OF IT.  AGAIN: ANOTHER", "");
}

static void stranger(void)               /* each dial from one of two other kicks; the note stays */
{
    int a = (int)(dice() * (float)TH_KICKS), b = (a + 1 + (int)(dice() * (float)(TH_KICKS - 1))) % TH_KICKS, i, g, tune = val(T_TUNE);
    int16_t own[T_NOWN];
    mark();
    for (g = 0; g < T_NOWN; g += 4) {    /* by the page, so that what belongs together stays so */
        int k = dice() < 0.5f ? a : b;
        for (i = g; i < g + 4 && i < T_NOWN; i++)
            own[i] = TH_KICK[k].v[i];
    }
    own[T_LEVEL - T_OWN] = (int16_t)((TH_KICK[a].v[T_LEVEL - T_OWN] + TH_KICK[b].v[T_LEVEL - T_OWN]) / 2);
    own[0] = (int16_t)tune;
    th_load(&ui.now, own);
    ui.bars = 0;
    ui.cousins = 0;
    ui.changed = 1;
    push();
    put_s(put_s(put_s(ui.note, TH_KICK[a].name), " AND "), TH_KICK[b].name);
    note(ui.note, "");
}

static void button(int b)
{
    int s;
    for (s = 0; s < NSECT; s++)
        if (SECT_BTN[s] == b) {
            section(s);
            return;
        }
    switch (b) {
    case B_PLAY:
        want_stop = !want_stop;
        note(want_stop ? "STOPPED.  BLACK KEY 1 HITS IT" : "PLAYING", "");
        break;
    case B_REC:
        copy_set(&ui.was, &ui.now);
        ui.stale = 1;
        note("THIS IS BEFORE NOW.  BLACK 2: HEAR IT", "");
        break;
    case B_ARP: load(ui.at); break;
    case B_OCTDN: step_back(-1); break;
    case B_OCTUP: step_back(1); break;
    /* 1: a white key keeps. 2: it loads. (Loading came first, and SAVE and a key lost what was there: lf1m, 2026-12-23, on SMEAR) */
    case B_SAVE: ui.save = (ui.save + 1) % 3; ui.turned = -1; ui.note[0] = 0; ui.redraw = 1; break;
    default: break;
    }
}

/* --------------------------------------------------- what each key does now --- */
static const char *const BLACK_IS[11] = { "HIT IT", "BEFORE", "BODY", "CLICK", "RUMBLE", "HATS", "BASS", "COUSIN", "NEW ONE", "TUNE -", "TUNE +" };
static const uint8_t BTN_AT[14] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_OCTDN, B_OCTUP, B_REC, B_ARP, B_SAVE, B_PLAY, B_EDIT };
static const char *const BTN_IS[14] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "OCT-", "OCT+", "REC", "ARP", "SAVE", "PLAY", "EDIT" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "BIG FOUR", "KNOCK", "BODY", "DIRT", "TAIL", "RUMBLE", "PATTERN", "UNDO", "REDO", "MARK", "RELOAD", "KEEP IT", "STOP", "KEYS" };
    return BTN_AT[i] == B_PLAY && want_stop ? "START" : SAYS[i];
}

#ifdef PLAT_WEB
static char *put_split(char *b, const char *s)   /* a new line for every word */
{
    while (*s)
        *b++ = *s == ' ' ? '|' : *s, s++;
    *b = 0;
    return b;
}

static char *put_who(char *b, char kind, int i, int state)
{
    *b++ = kind;
    return put_s(put_n(put_s(put_n(b, i, 0), " "), state, 0), " ");
}

[[clang::export_name("web_labels")]] const char *web_labels(void);   /* (the host build takes __attribute__ away: plat_host.c) */
const char *web_labels(void)
{
    static char all[2048];
    char *b = all;
    int i, seq = PAGE[ui.page].sect == S_SEQ && !ui.save;
    for (i = 0; i < 16; i++) {
        int full = (int)(set.used >> i & 1u), hit = (int)(ui.steps >> i & 1u);
        b = put_who(b, 'w', i, seq ? hit + (int)(ui.hard >> i & 1u) : ui.save ? (ui.at == TH_KICKS + i ? 2 : full) : ui.at == i ? 2 : 1);
        if (seq)
            b = put_s(put_n(b, i + 1, 0), !hit ? "|-" : ui.soft >> i & 1u ? "|SOFT" : ui.hard >> i & 1u ? "|HARD" : "|KICK");
        else if (ui.save)
            b = put_s(b, ui.save == 1 ? "SAVE|HERE" : full ? "LOAD|YOURS" : "EMPTY");
        else
            b = put_split(b, TH_KICK[i].name);
        *b++ = '\n';
    }
    for (i = 0; i < 11; i++) {
        int on = i == 1 ? ui.before : i >= 2 && i <= 4 ? (int)want_only == i - 1 : i == 5 ? ui.hats : i == 6 ? ui.bass : 1;
        b = put_who(b, 'k', i, on);
        if (i >= 1 && i <= 4)
            b = put_s(put_s(b, i == 1 ? "HOLD|" : "HOLD|ONLY|"), BLACK_IS[i]);
        else if (i == 5 || i == 6)
            b = put_s(put_s(b, BLACK_IS[i]), on ? "|ON" : "|OFF");
        else
            b = put_split(b, BLACK_IS[i]);
        *b++ = '\n';
    }
    for (i = 0; i < 14; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "PAGE\n");
    b = put_s(put_value(put_s(put_who(b, 'e', EN_ALGO, 1), "TUNE: "), T_TUNE, val(T_TUNE)), "\n");
    b = put_s(put_who(b, 'e', EN_PRESET, 1), "WHICH KICK\n");
    for (i = 0; i < 4; i++) {
        int id = PAGE[ui.page].k[i];
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id >= 0 && !ui.save)
            b = put_value(put_s(put_s(b, LABEL[id]), ": "), id, val(id));
        *b++ = '\n';
    }
    *b = 0;
    return all;
}
#endif

static void lights(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t lit = 1u << (ui.save ? B_SAVE : SECT_BTN[PAGE[ui.page].sect]), keys = 0, dim = 0;
    int k, s = shown_step, seq = PAGE[ui.page].sect == S_SEQ && !ui.save;
    if (want_stop ? plat_ms() / 400u & 1u : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    for (k = 0; k < 16; k++)
        if (seq ? k == s : ui.save ? ui.at == TH_KICKS + k : ui.at == k)
            keys |= 1u << WHITE[k];
        else if (seq ? ui.steps >> k & 1u : ui.save ? ui.save == 1 || (set.used >> k & 1u) : 1u)
            dim |= 1u << WHITE[k];
    for (k = 0; k < 11; k++)
        if ((k == 0 && core.age < 3000u) || (k == 1 && ui.before) || (k >= 2 && k <= 4 && (int)want_only == k - 1) || (k == 5 && ui.hats) || (k == 6 && ui.bass))
            keys |= 1u << BLACK[k];
        else
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    static const char *const ONLY[3] = { "HELD: ONLY THE BODY", "HELD: ONLY THE CLICK", "HELD: ONLY THE RUMBLE" };
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys;
    int32_t e;
    int k, only = 0, before;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    for (k = 0; k < 16; k++)
        if (down >> WHITE[k] & 1u) {
            if (ui.save == 1)
                keep(k);
            else if (ui.save) {
                if (set.used >> k & 1u) {
                    ui.tempo = set.kick[k].tempo;
                    ui.steps = set.kick[k].steps;
                    ui.soft = set.kick[k].soft;
                    ui.hard = set.kick[k].hard;
                    ui.pattern = -1;
                    for (e = 0; e < TH_PATTERNS; e++)
                        if (TH_STEPS[e] == ui.steps && TH_SOFT[e] == ui.soft && TH_HARD[e] == ui.hard)
                            ui.pattern = e;
                    load(TH_KICKS + k);
                } else
                    note("EMPTY.  NOTHING IS KEPT HERE YET", "");
            } else if (PAGE[ui.page].sect == S_SEQ) {
                uint32_t b = 1u << k;    /* off, a hit, a hard one, a soft one, off */
                if (!(ui.steps & b))
                    ui.steps |= b;
                else if (ui.soft & b)
                    ui.steps &= ~b, ui.soft &= ~b;
                else if (ui.hard & b)
                    ui.hard &= ~b, ui.soft |= b;
                else
                    ui.hard |= b;
                note(!(ui.steps & b) ? "STEP OFF" : ui.soft & b ? "SOFT: ITS LOWS STAY, ITS KNOCK GOES" : ui.hard & b ? "HARD: MORE KNOCK, CLICK AND DRIVE" : "A HIT.  AGAIN: HARD, SOFT, OFF", "");
                ui.pattern = -1;
                push();
                ui.redraw = 1;
            } else
                load(k);
        }
    if (down >> BLACK[0] & 1u)
        want_hits++;
    before = (int)(keys >> BLACK[1] & 1u);
    if (before != ui.before) {
        ui.before = (uint8_t)before;
        push();
        note(before ? "HELD: AS IT WAS BEFORE" : "AS IT IS NOW", "");
    }
    for (k = 2; k < 5; k++) {
        if (keys >> BLACK[k] & 1u)
            only = k - 1;
        if (down >> BLACK[k] & 1u)
            note(k == 4 && !val(T_RUMBLE) ? "NO RUMBLE YET.  GLO, K1 BRINGS IT" : ONLY[k - 2], "");
    }
    want_only = (uint32_t)only;
    if (down >> BLACK[5] & 1u)
        ui.hats = !ui.hats, note(ui.hats ? "HATS BESIDE IT" : "NO HATS", "");
    if (down >> BLACK[6] & 1u)
        ui.bass = !ui.bass, note(ui.bass ? "A BASS BESIDE IT, ON THE KICK'S NOTE" : "NO BASS", "");
    want_with = (uint32_t)(ui.hats | ui.bass << 1);
    if (down >> BLACK[7] & 1u)
        cousin();
    if (down >> BLACK[8] & 1u)
        stranger();
    if (down >> BLACK[9] & 1u)
        semitone(-1);
    if (down >> BLACK[10] & 1u)
        semitone(1);
    if ((e = plat_enc(EN_SELECT)) != 0)
        go(ui.page + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_ALGO)) != 0)
        turn(T_TUNE, e);
    if ((e = plat_enc(EN_PRESET)) != 0) {
        k = ui.at;
        do
            k = (k + (e > 0 ? 1 : TH_KICKS + OWN - 1)) % (TH_KICKS + OWN);
        while (k >= TH_KICKS && !(set.used >> (k - TH_KICKS) & 1u));
        load(k);
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(ui.save ? -1 : PAGE[ui.page].k[k], e);
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
/* time goes across as its square root: the first thirtieth of the picture's time has a sixth of its width */
static int32_t col_ends(int32_t col) { return (int32_t)((float)ui.ms * 44.1f * (float)((col + 1) * (col + 1)) * (1.0f / 57600.0f)); }
static int32_t col_at(float samples) { float x = samples / ((float)ui.ms * 44.1f); return x >= 1.0f ? 240 : (int32_t)(240.0f * p_sqrt(x)); }

static int32_t window(const th_set *s)   /* how much time the picture shows: 1/4, 1/2, 1 or 2 s */
{
    float t = (float)th_value(s, T_HOLD) + 0.55f * (float)th_value(s, T_LENGTH);
    return t < 240.0f ? 250 : t < 480.0f ? 500 : t < 960.0f ? 1000 : 2000;
}

static uint8_t row_of(float hz) { return (uint8_t)p_clamp(13.6f * (11.0f - fm_log2f(hz < 20.0f ? 20.0f : hz)), 0.0f, (float)(PIC_H - 2)); }   /* 2 kHz at the top, 20 Hz at the foot */

static void sim_start(int which)
{
    const th_set *s = which ? &ui.was : &ui.now;
    volatile uint8_t *z = (volatile uint8_t *)&ui.sim;
    uint32_t i;
    for (i = 0; i < sizeof ui.sim; i++)
        z[i] = 0;
    for (i = 0; i < T_NOWN; i++)
        ui.shown[i] = (int16_t)th_value(s, T_OWN + (int)i);
    th_vals(ui.shown, &ui.sv);
    ui.sv.drift = 0.0f;                  /* the kick itself, not one of its hits */
    ui.which = which;
    ui.col = 0;
    ui.at_n = 0;
    ui.left = 0;
    ui.sim.nz = 1u;
    kx_strike(&ui.sim, &ui.sv, 1.0f);
}

static void sim_some(int32_t samples)    /* a piece of it; when it is whole it takes the old one's place */
{
    shape_t *w = &ui.work;
    int32_t end = col_ends(ui.col), i;
    while (ui.col < 240 && samples > 0) {
        for (i = 0; i < (int32_t)K_TICK; i++)
            ui.buf[i] = 0.0f;
        kx_run(&ui.sim, &ui.sv, ui.buf, K_TICK, 0u);
        samples -= (int32_t)K_TICK;
        for (i = 0; i < (int32_t)K_TICK && ui.col < 240; i++) {
            int32_t y = (int32_t)(1400.0f * p_clamp(ui.buf[i], -1.4f, 1.4f));
            if (!ui.left)
                w->lo[ui.col] = w->hi[ui.col] = (int16_t)(ui.at_n ? ui.prev : y);   /* joined to the one before */
            ui.left = 1;
            if (y < w->lo[ui.col]) w->lo[ui.col] = (int16_t)y;
            if (y > w->hi[ui.col]) w->hi[ui.col] = (int16_t)y;
            ui.prev = y;
            ui.at_n++;
            while (ui.col < 240 && (int32_t)ui.at_n >= end) {
                w->hz[ui.col] = row_of(ui.sv.rest + (ui.sim.f.bend == 0.0f ? ui.sim.f.a : ui.sim.f.bend > 0.0f ?
                    k_mix(ui.sim.f.a, ui.sim.f.b * (1.0f + ui.sim.f.x + 0.5f * ui.sim.f.x * ui.sim.f.x), ui.sim.f.bend) :
                    k_mix(ui.sim.f.a, 0.7f * ui.sim.f.b + 0.3f * ui.sim.f.c, -ui.sim.f.bend)));
                if (!ui.left)            /* a column narrower than a sample */
                    w->lo[ui.col] = w->hi[ui.col] = (int16_t)y;
                ui.col++;
                ui.left = 0;
                end = col_ends(ui.col);
            }
        }
    }
    if (ui.col < 240)
        return;
    for (i = 0; i < 240; i++) {
        ui.shape[ui.which].lo[i] = w->lo[i];
        ui.shape[ui.which].hi[i] = w->hi[i];
        ui.shape[ui.which].hz[i] = w->hz[i];
    }
}

static void think(void)
{
    if (ui.col < 240) {
        sim_some(14000);
        return;
    }
    if (ui.stale) {                      /* both again: BEFORE shares the window, and it may have changed */
        int32_t a = window(&ui.now), b = window(&ui.was);
        ui.stale = 0;
        ui.ms = a > b ? a : b;
        sim_start(0);
        sim_some(14000);
    } else if (ui.which == 0) {
        sim_start(1);
        sim_some(14000);
    }
}

static uint16_t heat(float t, float a)   /* its colour: high pitch amber, where it lands a dark red. a: how lit */
{
    t = p_clamp(t, 0.0f, 1.0f);
    return RGB((int)(a * (176.0f + 79.0f * t)), (int)(a * (58.0f + 120.0f * t)), (int)(a * (44.0f + 28.0f * t)));
}

static int32_t next_kick(void)           /* the shortest way from one kick of the pattern to the next, samples. 0: there is one only */
{
    int i, last = -1, first = -1, best = 99;
    for (i = 0; i < 16; i++)
        if (ui.steps >> i & 1u) {
            if (last >= 0 && i - last < best)
                best = i - last;
            if (first < 0)
                first = i;
            last = i;
        }
    if (first < 0)
        return 0;
    if (first + 16 - last < best)
        best = first + 16 - last;
    return (int32_t)((float)best * P_SR * 15.0f / (float)ui.tempo);
}

static void draw_picture(void)
{
    const shape_t *s = &ui.shape[ui.before ? 1 : 0], *g = &ui.shape[1];
    int32_t x, mid = 56, head = core.age < 88200u ? col_at((float)core.age) : 240, at, y0, y1;
    int low = s->hz[239], high = s->hz[0] < low - 4 ? s->hz[0] : low - 4, rum = val(T_RUMBLE), tw;
    float back = 0.0005f * (float)val(T_RBACK) * P_SR;
    char t[24];
    cv_begin(240, PIC_H, GROUND);
    if (rum)                             /* the room: how far it comes back up after the kick has pushed it down */
        for (x = 0; x < 240; x++) {
            float n = (float)col_ends(x), d = 1.0f / (1.0f + n / back + 0.5f * n * n / (back * back) + 0.17f * n * n * n / (back * back * back));
            int32_t h = (int32_t)(0.40f * (float)rum * (1.0f - 0.82f * d));
            cv_rect(x, PIC_H - h, 1, h, RGB(74, 44, 40));
        }
    cv_rect(0, mid, 240, 1, RIM);
    for (x = 0; x < 240; x++) {          /* the sound; what the needle has just gone over is brighter */
        float a = x <= head && x > head - 26 ? 1.0f : 0.78f;
        y1 = mid - s->lo[x] / 33;
        y0 = mid - s->hi[x] / 33;
        cv_rect(x, y0, 1, y1 - y0 + 1, heat((float)(low - s->hz[x]) / (float)(low - high), a));
    }
    if (ui.changed && !ui.before)        /* BEFORE, a thin outline */
        for (x = 0; x < 240; x++) {
            cv_rect(x, mid - g->hi[x] / 33, 1, 1, SAND);
            cv_rect(x, mid - g->lo[x] / 33, 1, 1, SAND);
        }
    at = next_kick();
    x = at ? col_at((float)at) : 240;
    if (x < 236) {
        for (y0 = 14; y0 < PIC_H; y0 += 6)
            cv_rect(x, y0, 1, 3, SAND);
        tw = text_w(&FONT_T, "NEXT KICK");
        x = x + tw / 2 > 238 ? 238 - tw : x - tw / 2;
        cv_rect(x - 2, 0, tw + 4, 14, GROUND);
        cv_text(x, 1, &FONT_T, "NEXT KICK", SAND);
    }
    for (x = 1; x < 240; x++) {          /* the pitch, falling */
        y0 = s->hz[x - 1] < s->hz[x] ? s->hz[x - 1] : s->hz[x];
        y1 = s->hz[x - 1] < s->hz[x] ? s->hz[x] : s->hz[x - 1];
        cv_rect(x, y0, 1, y1 - y0 + 2, CREAM);
    }
    if (head < 240)
        cv_rect(head, 0, 1, PIC_H, CREAM);
    put_s(put_n(t, (int32_t)(0.1f * (float)val(T_TUNE) * k_semis(0.1f * (float)val(T_TOP)) + 0.5f), 0), " HZ");
    y0 = s->hz[0] > 16 ? s->hz[0] - 16 : s->hz[0] + 4;
    cv_rect(2, y0, text_w(&FONT_T, t) + 4, 13, GROUND);
    cv_text(4, y0, &FONT_T, t, CREAM);
    put_note(t, 0.1f * (float)val(T_TUNE), 0);
    cv_text(236 - text_w(&FONT_T, t), low - 14, &FONT_T, t, CREAM);
    put_s(put_n(t, ui.ms, 0), " MS");
    cv_text(236 - text_w(&FONT_T, t), PIC_H - 13, &FONT_T, t, SAND);
    cv_blit(0, Y_PIC);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------ values --- */
static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    const char *btn = ui.save ? "SAVE" : SECT[g->sect], *who = name_at(ui.at);
    int first = 0, n = pages(g->sect, &first), pg = ui.page - first;
    int32_t x;
    cv_begin(240, Y_PIC, GROUND);
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, 1, x, 15, CREAM);
    cv_text(X0 + 4, 1, &FONT_XS, btn, GROUND);
    cv_text(X0 + x + 7, 0, &FONT_B, ui.save == 2 ? "YOUR KICKS" : ui.save ? "SAVE THIS ONE" : g->name, CREAM);
    cv_text(232 - text_w(&FONT_T, who), 2, &FONT_T, who, ui.changed ? SAND : CREAM);
    if (ui.save)
        put_s(t, ui.save == 2 ? "PRESS A WHITE KEY.  SAVE: CANCEL" : "SAVE AGAIN: LOAD ONE YOU KEPT");
    else if (n > 1)
        put_s(put_s(put_s(put_s(put_n(put_s(put_n(put_s(t, "PAGE "), pg + 1, 0), " OF "), n, 0), ".  PRESS "), SECT[g->sect]), ": "), PAGE[first + (pg + 1) % n].name);
    else
        put_s(t, "TURN SELECT FOR MORE PAGES");
    if (g->sect == S_GLO && plat_cpu_pct() && !ui.save)
        put_s(put_n(put_s(t, "SELECT: MORE PAGES.  CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
    cv_text(X0, Y_WHERE + 1, &FONT_XS, ui.note[0] ? ui.note : t, ui.note[0] ? CREAM : SAND);
    cv_blit(0, 0);
}

static int32_t wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, int32_t h, const char *s, uint16_t c)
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

static const char *quiet(int id)         /* why turning it is not heard, or not yet. Or NULL */
{
    if (want_stop)
        return "STOPPED.  BLACK KEY 1 HITS IT, PLAY STARTS";
    if (id == T_BEND && val(T_TOP) < 20)
        return "TOP IS NEAR 0: THERE IS NO FALL TO BEND";
    if (id == U_OTHER && !val(U_FAR) && !ui.bars)
        return "HEARD WHEN YOU TURN HOW FAR";
    return 0;
}

static void draw_line(void)
{
    char t[72], *b;
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (ui.save) {
        cv_text(X0, 2, &FONT_XS, ui.save == 2 ? "WHITE KEYS LOAD A KICK YOU KEPT" : "WHITE KEYS KEEP IT AS IT SOUNDS NOW", CREAM);
        cv_text(X0, 19, &FONT_XS, "ITS PATTERN AND TEMPO COME WITH IT", SAND);
    } else if (ui.turned >= 0) {
        b = put_value(put_s(put_s(t, LABEL[ui.turned]), "  "), ui.turned, val(ui.turned));
        if (ui.turned == T_TUNE)
            put_note(put_s(b, "  "), 0.1f * (float)val(T_TUNE), 1);
        cv_text(X0, 1, &FONT_B, t, CREAM);
        s = ui.woke[0] ? ui.woke : quiet(ui.turned);
        if (!s && ui.edge)
            s = ui.edge < 0 ? "ALL THE WAY DOWN: TURN RIGHT" : "ALL THE WAY UP: TURN LEFT";
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : par(ui.turned)->say, s ? CUT_C : CREAM);
    } else {
        cv_text(X0, 2, &FONT_XS, PAGE[ui.page].say, CREAM);
        b = put_s(t, "TUNE IS ALWAYS ON ALGO: ");
        put_note(b, 0.1f * (float)val(T_TUNE), 0);
        cv_text(X0, 19, &FONT_XS, t, SAND);
    }
    cv_blit(0, Y_LINE);
}

static int place(int id, int v)          /* 0..135 */
{
    const sk_par *q = par(id);
    if (v < q->lo)
        return 0;
    return id < SK_DEEP ? (int)(135.0f * th_pos(id, (float)v) + 0.5f) : 135 * (v - q->lo) / (q->hi - q->lo);
}

static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;   /* 270 degrees from the lower left, 2 a step; r in half pixels */
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

static void draw_dials(void)
{
    char t[48];
    int k, i, r, n;
    cv_begin(240, 240 - Y_DIAL, GROUND);
    if (ui.save) {
        for (k = 0; k < 16; k++) {
            int32_t x = X0 + 28 * (k % 8), y = 2 + 26 * (k / 8);
            uint16_t c = ui.at == TH_KICKS + k ? CREAM : set.used >> k & 1u ? SUN : RIM;
            cv_rect(x, y, 25, 22, c);
            put_n(t, k + 1, 0);
            cv_text(x + (25 - text_w(&FONT_XS, t)) / 2, y + 4, &FONT_XS, t, c == RIM ? SAND : GROUND);
        }
        cv_blit(0, Y_DIAL);
        return;
    }
    for (k = 0; k < 4; k++) {
        int id = PAGE[ui.page].k[k], hot, at, mid, old;
        int32_t cx = 30 + 60 * k;
        if (id < 0)
            continue;
        hot = ui.turned == id;
        at = place(id, val(id));
        mid = par(id)->lo < 0 && par(id)->hi > 0 && id != T_LEVEL ? place(id, 0) : 0;   /* one with a middle is lit from there */
        cv_text(cx - text_w(&FONT_T, LABEL[id]) / 2, 0, &FONT_T, LABEL[id], hot ? CREAM : SAND);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, (i <= at && i >= mid) || (i >= at && i <= mid) ? (hot ? CREAM : SUN) : RIM);
        if (id < T_PATTERN && ui.changed && (old = place(id, th_value(&ui.was, id))) != at)   /* where it stood BEFORE */
            for (r = 24; r <= 30; r++)
                dial_dot(cx, 28, old, r, 2, CUT_C);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, CREAM);
        put_value(t, id, val(id));
        for (n = len_of(t); n > 1 && text_w(&FONT_T, t) > 58; )
            t[--n] = 0;
        cv_text(cx - text_w(&FONT_T, t) / 2, 48, &FONT_T, t, CREAM);
    }
    cv_blit(0, Y_DIAL);
}

static void draw_keys(void)              /* THE KEYS: all of them, and they do it here too */
{
    char t[48];
    int i;
    cv_begin(240, 240 - Y_PIC, GROUND);
    cv_text(X0, 0, &FONT_XS, "BLACK", SAND);
    for (i = 0; i < 11; i++) {
        put_s(put_s(put_n(t, i + 1, 0), " "), BLACK_IS[i]);
        cv_text(X0 + 76 * ((i + 1) % 3), 1 + 15 * ((i + 1) / 3), &FONT_T, t, i >= 1 && i <= 4 ? SUN : CREAM);
    }
    cv_text(X0, 62, &FONT_XS, "2 TO 5 WORK WHILE YOU HOLD THEM", SUN);
    cv_text(X0, 82, &FONT_XS, "WHITE: 16 KICKS.  ON SEQ: 16 STEPS", CREAM);
    cv_text(X0, 98, &FONT_XS, "ALGO: TUNE.  PRESET: WHICH KICK", CREAM);
    for (i = 0; i < 14; i++) {
        int32_t x = X0 + 76 * (i % 3), y = 122 + 15 * (i / 3);
        cv_text(x, y, &FONT_T, BTN_IS[i], SAND);
        cv_text(x + text_w(&FONT_T, BTN_IS[i]) + 5, y, &FONT_T, btn_says(i), CREAM);
    }
    cv_blit(0, Y_PIC);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, GROUND);
    ui.turned = ui.spun = -1;
    ui.nz = 7u;
    ui.col = 240;
    ui.which = 1;
    ui.ms = 1000;
    ui.stale = 1;
    ui.redraw = 1;
}

void app_frame(void)
{
    int fresh;
    input();
    ann_tick(plat_ms());
    if (ui.bars && !want_stop) {         /* there and back by itself */
        uint32_t n = (uint32_t)(ui.bars * 16);
        int32_t x = (int32_t)(core.step % n * 200u / n);
        x = x > 100 ? 200 - x : x;
        if (x != ui.now.far) {
            ui.now.far = (int16_t)x;
            ui.changed = 1;
            push();
            ui.redraw = 1;
        }
    }
    if (ui.turned >= 0 && since(ui.turned_at) > 6000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    fresh = ui.col < 240 || ui.stale || !ui.which;
    think();
    if (!ui.redraw && !(fresh && since(ui.drawn_at) >= 33) && since(ui.drawn_at) < 33)
        return;
    if (ui.redraw)
        draw_head();
    if (PAGE[ui.page].k[0] < 0 && !ui.save) {
        if (ui.redraw)
            draw_keys();
        ui.drawn_at = plat_ms();
    } else {
        draw_picture();
        if (ui.redraw) {
            draw_line();
            draw_dials();
        }
    }
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name as the audio side has it (knock.. tail as the hand has them); far, towards; step; at (the kick, from
 * 1; 17 on: yours); page (from 1); before; only; steps; stopped; struck (kicks so far); undo; reach (values with a dial); wide (words too wide
 * for their place, on every page); sound, clips, bad as every sketch */
static int too_wide(void)
{
    int i, k, n = 0;
    char t[72];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++) {
        int first = 0, m = pages(PAGE[i].sect, &first);
        WIDE(&FONT_XS, PAGE[i].say, 230);
        for (k = 0; k < TH_KICKS; k++)
            if (text_w(&FONT_XS, SECT[PAGE[i].sect]) + 15 + text_w(&FONT_B, PAGE[i].name) + 4 + text_w(&FONT_T, TH_KICK[k].name) > 224)
                WIDE(&FONT_B, PAGE[i].name, 0);
        if (m > 1) {
            put_s(put_s(put_s(put_s(t, "PAGE 1 OF 2.  PRESS "), SECT[PAGE[i].sect]), ": "), PAGE[first + (i - first + 1) % m].name);
            WIDE(&FONT_XS, t, 230);
        }
    }
    for (i = 0; i < U_N; i++) {
        const char *s = par(i)->say;
        int32_t w = 0;
        WIDE(&FONT_T, LABEL[i], 59);
        if (i != T_PATTERN && i != U_OTHER) {
            put_value(t, i, par(i)->lo);
            WIDE(&FONT_T, t, 58);
            put_value(t, i, par(i)->hi);
            WIDE(&FONT_T, t, 58);
        }
        w = text_w(&FONT_XS, s);
        if (w > 420)                     /* two lines, less what wrapping loses */
            WIDE(&FONT_XS, s, 420);
    }
    for (i = 0; i < 11; i++)
        WIDE(&FONT_T, BLACK_IS[i], 60);
    return n;
}

int app_expect(const char *what, int *got)
{
    int p, i, k, n = 0;
    for (p = 0; p < U_N; p++)
        if (!strcmp(what, par(p)->name)) {
            *got = p >= T_OWN && p < T_PATTERN ? applied[p - T_OWN] : p == T_TEMPO ? applied_tempo : val(p);
            return 1;
        }
    if (!strcmp(what, "step")) *got = shown_step;
    else if (!strcmp(what, "at")) *got = ui.at + 1;
    else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "before")) *got = ui.before;
    else if (!strcmp(what, "only")) *got = core.only;
    else if (!strcmp(what, "steps")) *got = core.steps;
    else if (!strcmp(what, "soft")) *got = core.soft;
    else if (!strcmp(what, "hard")) *got = core.hard;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "struck")) *got = (int)core.struck;
    else if (!strcmp(what, "undo")) *got = ui.undo_at;
    else if (!strcmp(what, "changed")) *got = ui.changed;
    else if (!strcmp(what, "wide")) *got = too_wide();
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else if (!strcmp(what, "reach")) {
        for (p = 0; p < U_N; p++) {
            int has = 0;
            for (i = 0; i < NPAGE; i++)
                for (k = 0; k < 4; k++)
                    has |= PAGE[i].k[k] == p;
            n += has;
        }
        *got = n;
    } else
        return 0;
    return 1;
}
#endif
