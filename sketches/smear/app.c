/* SPDX-License-Identifier: MPL-2.0 */
/* SMEAR's app. The picture is the tiled wall the hits are heard from: each one lights the tiles where it lands (left and right as it is
 * placed, up by its tone), spread as wide as the room spreads it, and fades as the room does; the kick darkens the lot, as it does the sound. A
 * bright spot is the hit itself: the closer, the bigger. Under it the sixteen steps, each as it was last struck: how loud, which side, how near.
 *   HOME          the four big dials; again: on the way to another sound. SELECT turns through every page, the buttons are shortcuts
 *   ENV the hit   SEL what it is made of   FX the room, the walls   LFO hit to hit, near and far, how it moves   GLO the kick   SEQ pattern
 *   ALGO          VARY, on every page: how different the hits are
 *   PRESET        every sound, one after the other: the white keys', then LONG DROP, SHORT CLOTH, HAT GREMLIN, DRIP ROOM, LITTLE DITTY and BROKEN GLASS
 *                 (with the VARY they were made at; HAT GREMLIN to LITTLE DITTY with a held bar, the last two with their pattern, tempo and kick, BROKEN
 *                 GLASS with its hits' own sounds), then yours
 *   WHITE KEYS    sixteen sounds, for all but the hits that have their own; on SEQ the sixteen steps, each a hit, a loud one, a soft one or none. SAVE: keep this one there, and its bar if KEEP BAR is on; SAVE again: load one of yours
 *   SEQ again     HIT BY HIT: a white key picks one of the sixteen hits, PRESET (or K2) gives it a sound of its own. TAP THEM IN: a white key puts
 *                 its sound on the hit that is nearest as you tap, held: on every hit that comes by; stopped: one hit after the other. ARP there:
 *                 all back to the bar's. The room stays the bar's, or (K3) goes along with each hit
 *   BLACK 1       hit it. 2, held: BEFORE. 3, 4, held: only the hit, only the room. 5, held: every hit the same
 *   BLACK 6, 7    the kick on and off; another kick. 8: this bar's touches stay. 9: new ones. 10: a cousin of this sound. 11: a new one out of two
 *   OCT-, OCT+    undo, redo. REC: this is BEFORE now. ARP: the sound as it came. PLAY: stop, start
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start.
 * The bones are sketches/thump/app.c's. */
#include "app.h"
#include "fastmath.h"

#define SET_MAGIC 0x31524D53u            /* "SMR1" */
#define OWN 16
enum { U_FAR = SK_DEEP, U_OTHER, U_BARS, U_HIT, U_ITS, U_FOLLOW, U_N };   /* the app's own dials: HOME's second page, and SEQ's */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];
static volatile int16_t want[T_NOWN], want_clock[T_NCLOCK];
static volatile uint32_t want_steps, want_marks, want_stop, want_only, want_still, want_freeze, want_hits, want_rolls;
static int16_t applied[T_NOWN], applied_clock[T_NCLOCK];
static uint32_t done_hits, done_rolls;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

static sm_bar bar_in;                    /* a sound's own bar, on its way to the core */
static volatile uint32_t want_bars, want_bar_on;
static uint32_t done_bars;
static int16_t hit_in[16][T_NOWN];       /* the hits' own sounds, on their way too */
static volatile uint32_t want_hitset, want_owned, want_follow;
static volatile int32_t want_hit_step = -1;
static uint32_t done_hitset;

typedef struct { int16_t own[T_NOWN], clock[T_NCLOCK]; uint16_t steps, soft, hard; } kept_t;
typedef struct { uint16_t lean[TW_N]; int8_t touch[TW_N][16]; } kept_bar;   /* sm_bar, small enough to keep sixteen */
static struct { uint32_t magic; uint32_t used; kept_t sound[OWN]; kept_bar bar[OWN]; uint8_t hit[OWN][17]; } set;   /* used: a bit a key, and from bit 16 on which came with a bar. hit: each hit's own sound + 1 or OF_YOURS + its key, or 0; and whose room */
#define SET_BARS ((int)(sizeof set - sizeof set.hit))   /* the length before the hits had sounds, */
#define SET_FIRST (SET_BARS - (int)sizeof set.bar)      /* and before there were bars: what was saved then still loads */
typedef char set_fits[sizeof set <= PLAT_STORE_MAX ? 1 : -1];

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_ENV, S_SEL, S_FX, S_LFO, S_GLO, S_SEQ, S_EDIT, NSECT };
static const char *const SECT[NSECT] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "EDIT" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_EDIT };
typedef struct { uint8_t sect; const char *name, *say; int8_t k[4]; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "FOUR BIG DIALS", "EACH TURNS SEVERAL OF THE SMALL ONES", { T_GRAIN, T_SMEAR, T_WET, T_SWEAT } },
    { S_HOME, "SOUND TO SOUND", "SLIDE FROM THIS SOUND TOWARDS ANOTHER", { U_FAR, U_OTHER, U_BARS, -1 } },
    { S_ENV, "THE HIT", "WHAT STRIKES, BEFORE THE ROOM HAS IT", { T_TONE, T_LENGTH, T_SOFT, T_FALL } },
    { S_SEL, "MADE OF", "AIR, METAL, GRAINS OR WATER", { T_NARROW, T_METAL, T_GRIT, T_PING } },
    { S_FX, "THE ROOM", "HOW MUCH HIT, HOW MUCH ROOM", { T_DRY, T_ROOM, T_BLUR, T_TIME } },
    { S_FX, "THE WALLS", "TILES: HOW BIG, HOW DULL, HOW BARE", { T_SIZE, T_DULL, T_RING, T_SWAY } },
    { S_LFO, "HIT TO HIT", "HOW FAR ONE HIT IS FROM THE NEXT", { T_VLOUD, T_VSIDE, T_VTONE, T_VLENGTH } },
    { S_LFO, "NEAR, FAR", "SOME HITS CLOSE BY, SOME AT THE BACK", { T_VWET, T_VFAR, T_VLATE, -1 } },
    { S_LFO, "HOW IT MOVES", "HOW THE DIFFERENCES THEMSELVES CHANGE", { T_CHANGE, T_WANDER, T_VARY, -1 } },
    { S_GLO, "THE KICK", "IT PUSHES THE ROOM DOWN, KICK OR NOT", { T_KICK, T_KICKLEVEL, T_DUCK, T_BACK } },
    { S_SEQ, "PATTERN", "WHITE KEYS: HIT, LOUD, SOFT, OFF", { T_PATTERN, T_TEMPO, T_SWING, T_LEVEL } },
    { S_SEQ, "HIT BY HIT", "WHITE KEY: WHICH HIT.  PRESET: ITS SOUND", { U_HIT, U_ITS, U_FOLLOW, -1 } },
    { S_SEQ, "TAP THEM IN", "WHITE KEYS: SOUNDS.  TAP OR HOLD", { U_HIT, U_ITS, U_FOLLOW, -1 } },
    { S_EDIT, "THE KEYS", "WHAT EVERY KEY DOES", { -1, -1, -1, -1 } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define P_TAP (NPAGE - 2)                /* TAP THEM IN; the one before it is HIT BY HIT */
static const char *const LABEL[U_N] = {
    "GRAIN", "SMEAR", "WET", "SWEAT", "TONE", "LENGTH", "SOFT", "FALL", "NARROW", "METAL", "GRIT", "DROP", "DRY", "ROOM", "BLUR", "RINGS FOR",
    "SIZE", "DULL", "FLUTTER", "SWAY", "LOUD +-", "SIDE +-", "TONE +-", "LENGTH +-", "WET +-", "FAR", "LATE BY", "CHANGE", "WANDER", "DUCK", "BACK",
    "LEVEL", "VARY", "KICK", "KICK LVL", "PATTERN", "TEMPO", "SWING", "HOW FAR", "TOWARDS", "BY ITSELF", "HIT", "ITS SOUND", "ITS ROOM" };
static const sk_par EXTRA[U_N - SK_DEEP] = {
    { "far", "%", "HOW FAR ALONG THE WAY TO THE OTHER SOUND", 0, 100, 0, 0, 0, 0, 0 },
    { "towards", "", "WHICH SOUND IT IS ON THE WAY TO", 0, SM_SOUNDS - 1, 8, 0, 0, 0, 0 },
    { "by-itself", "BARS", "IT GOES THERE AND BACK IN SO MANY BARS.  0: NEVER", 0, 32, 0, 0, 0, 0, 0 },
    { "hit", "", "WHICH OF THE SIXTEEN.  WHITE KEYS PICK ONE TOO", 1, 16, 1, 0, 0, 0, 0 },
    { "its-sound", "", "THIS HIT'S OWN SOUND.  FAR LEFT: THE BAR'S", 0, SM_SOUNDS + OWN, 0, 0, 0, 0, 0 },
    { "its-room", "", "ALL IN THE BAR'S ROOM, OR THE WALLS JUMP TO EACH HIT'S OWN", 0, 1, 0, 0, 0, 0, 0 },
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
#define TILE_W 20
#define TILE_H 7
static struct {
    sm_set now, was, undo[NUNDO], base;  /* was: BEFORE. base: what a run of cousins is made from */
    int32_t page, save, at, bars, turned, spun;   /* at: 0..15 the built-in sounds, 16.. yours */
    int16_t clock[T_NCLOCK], kick;       /* kick: the one black 6 brings back */
    uint32_t turned_at, note_at, drawn_at, spun_at, btn, keys, nz, steps, soft, hard;
    int32_t undo_n, undo_at;             /* how many are kept; where in them we are (undo_n: at the newest) */
    int8_t undo_from[NUNDO];             /* the sound (at) each was made from: its name comes back with it */
    uint8_t undo_vary[NUNDO];            /* the change after it moved VARY by itself: undo takes that along. A VARY turned by hand stays */
    int16_t vary_at[NUNDO], was_at[NUNDO];   /* VARY and vary_was as they were there */
    int16_t vary_was;                    /* the hand's VARY before one of the hand-made sounds brought its own; -1: none is on */
    uint8_t redraw, before, changed, cousins, freeze, brought, freeze_was;   /* brought: the bar is the sound's own; freeze_was: KEEP BAR before it */
    int8_t edge;
    uint8_t clock_of;                    /* 1, 2: LITTLE DITTY's clock is on, BROKEN GLASS's; what the hand had: */
    int16_t clock_was[T_NCLOCK];
    uint32_t steps_was, soft_was, hard_was;
    int8_t hits[16], hits_was[16], undo_hits[NUNDO][16], undo_in[NUNDO];   /* each hit's own sound (as at), or -1: the bar's. hits_was: before a kept sound brought its own */
    uint8_t follow, follow_was, hits_in; /* hits_in: they are the sound's, and go with it. Once a hand has given one a sound they are the hand's, and stay */
    int8_t pick, tap;                    /* the hit in hand; the white key that is held on TAP THEM IN, or -1 */
    uint32_t tap_at;
    char note[48], woke[48];
    /* the wall */
    float lit[TILE_H][TILE_W], spot_x[4], spot_y[4], spot[4];
    uint32_t seen, wall_at;
    float vel[16], side[16], near[16];   /* each step as it was last struck */
} ui;
#define CLOCK(p) ui.clock[(p) - T_CLOCK]

static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }

/* ------------------------------------------------------------------- audio --- */
void app_init(void)
{
    int i;
    int size = plat_store_size(OBJ_SETTINGS);
    int ok = (size == (int)sizeof set || size == SET_BARS || size == SET_FIRST) && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == size && set.magic == SET_MAGIC;
    if (ok && size == SET_FIRST)
        set.used &= (1u << OWN) - 1u;
    if (!ok) {
        set.magic = SET_MAGIC;
        set.used = 0;
    }
    sk_init(&core, 1u, sk_mem);
    ui.at = 0;
    ui.vary_was = -1;
    ui.brought = ui.freeze = ui.clock_of = 0;
    for (i = 0; i < 16; i++)
        ui.hits[i] = -1;
    ui.tap = -1;
    want_freeze = want_bar_on = 0;
    sm_load(&ui.now, SM_SOUND[ui.at].v);
    ui.now.other = 11;
    ui.was = ui.base = ui.now;
    ui.kick = 1;
    ui.steps = SM_STEPS[0];
    ui.soft = SM_SOFT[0];
    ui.hard = SM_HARD[0];
    for (i = 0; i < T_NOWN; i++) {
        want[i] = (int16_t)sm_value(&ui.now, T_OWN + i);
        applied[i] = -32768;
    }
    for (i = 0; i < T_NCLOCK; i++) {
        want_clock[i] = ui.clock[i] = SK_PAR[T_CLOCK + i].def;
        applied_clock[i] = -32768;
    }
    want_steps = ui.steps;
    want_marks = ui.soft | ui.hard << 16;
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
        sm_own(&core, applied);
    for (p = 0; p < T_NCLOCK; p++) {
        int16_t x = want_clock[p];
        if (x != applied_clock[p]) {
            applied_clock[p] = x;
            if (T_CLOCK + p != T_PATTERN)    /* (the steps come below) */
                sk_deep(&core, T_CLOCK + p, x);
        }
    }
    sm_steps(&core, want_steps, want_marks & 0xFFFFu, want_marks >> 16);
    sm_only(&core, (int)want_only, (int)want_still);
    if (done_bars != want_bars) {
        done_bars = want_bars;
        sm_bring(&core, want_bar_on ? &bar_in : 0);
    }
    if (done_hitset != want_hitset) {
        done_hitset = want_hitset;
        sm_hits(&core, (const int16_t (*)[T_NOWN])hit_in, want_owned, (int)want_follow);
    }
    sm_touch(&core, (int)want_freeze);
    sm_stop(&core, (int)want_stop);
    if (done_hits != want_hits) {
        done_hits = want_hits;
        sm_hit(&core, (int)want_hit_step);
    }
    if (done_rolls != want_rolls) {
        done_rolls = want_rolls;
        sm_reroll(&core);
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
    const sm_set *s = ui.before ? &ui.was : &ui.now;
    int i;
    for (i = 0; i < T_NOWN; i++)
        want[i] = (int16_t)sm_value(s, T_OWN + i);
    for (i = 0; i < T_NCLOCK; i++)
        want_clock[i] = ui.clock[i];
    want_marks = ui.soft | ui.hard << 16;
    want_steps = ui.steps;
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

static int val(int id)
{
    return id == U_FAR ? ui.now.far : id == U_OTHER ? ui.now.other : id == U_BARS ? ui.bars : id == U_HIT ? ui.pick + 1 : id == U_ITS ? ui.hits[ui.pick] + 1 : id == U_FOLLOW ? ui.follow : id >= T_CLOCK ? CLOCK(id) :
           sm_value(ui.before ? &ui.was : &ui.now, id);
}

static char *put_value(char *b, int id, int v)
{
    const sk_par *q = par(id);
    if (id == T_PATTERN)
        return put_s(b, v < 0 ? "YOURS" : SM_PATTERN[v]);
    if (id == U_OTHER)
        return put_s(b, SM_SOUND[v].name);
    if (id == U_ITS)
        return !v ? put_s(b, "THE BAR'S") : v <= SM_SOUNDS ? put_s(b, SM_SOUND[v - 1].name) : put_n(put_s(b, "YOURS "), v - SM_SOUNDS, 0);
    if (id == U_FOLLOW)
        return put_s(b, v ? "EACH ITS OWN" : "THE BAR'S");
    if (id == T_KICK)
        return put_s(b, SM_KICK[v]);
    if ((id == U_BARS || id == T_WANDER) && !v)
        return put_s(b, "NEVER");
    if (q->lo < 0 && v > 0)
        *b++ = '+';
    b = put_n(b, v, q->dec);
    if (q->unit[0])
        b = put_s(put_s(b, q->unit[0] == '%' ? "" : " "), q->unit);
    if ((id == U_BARS || id == T_WANDER) && v == 1)
        *--b = 0;
    return b;
}

/* ------------------------------------------------------------------- hands --- */
static void copy_set(sm_set *a, const sm_set *b)
{
    int i;
    for (i = 0; i < T_NOWN; i++)
        a->pos[i] = b->pos[i];
    for (i = 0; i < 4; i++)
        a->fat[i] = b->fat[i];
    a->far = b->far;
    a->other = b->other;
}

static void copy_hits(int8_t *a, const int8_t *b)
{
    int i;
    for (i = 0; i < 16; i++)
        a[i] = b[i];
}

static void keep_vary(int i)
{
    ui.vary_at[i] = CLOCK(T_VARY);
    ui.was_at[i] = ui.vary_was;
    ui.undo_vary[i] = 0;
    copy_hits(ui.undo_hits[i], ui.hits);
    ui.undo_in[i] = (int8_t)ui.hits_in;
}

static void mark(void)                   /* what is now can be come back to: call it before a change */
{
    int i;
    ui.undo_n = ui.undo_at;              /* (what was undone and not redone is gone) */
    if (ui.undo_n == NUNDO - 1) {        /* (the last place is for the present, when OCT- leaves it) */
        for (i = 0; i < NUNDO - 2; i++)
            copy_set(&ui.undo[i], &ui.undo[i + 1]), ui.undo_from[i] = ui.undo_from[i + 1], ui.undo_vary[i] = ui.undo_vary[i + 1],
                ui.vary_at[i] = ui.vary_at[i + 1], ui.was_at[i] = ui.was_at[i + 1], copy_hits(ui.undo_hits[i], ui.undo_hits[i + 1]), ui.undo_in[i] = ui.undo_in[i + 1];
        ui.undo_n--;
    }
    ui.undo_from[ui.undo_n] = (int8_t)ui.at;
    keep_vary(ui.undo_n);
    copy_set(&ui.undo[ui.undo_n++], &ui.now);
    ui.undo_at = ui.undo_n;
}

static void bar_for(int k)               /* a sound with a bar of its own brings it, held; any other gives back what was there, KEEP BAR too */
{
    int p, s, own = k - SM_SOUNDS;
    if ((k >= SM_GREMLIN && k <= SM_DITTY) || (own >= 0 && set.used >> (OWN + own) & 1u)) {
        for (p = 0; p < TW_N; p++) {
            bar_in.lean[p] = own < 0 ? SM_GREMLIN_BAR.lean[p] : (uint32_t)set.bar[own].lean[p] << 16;
            for (s = 0; s < 16; s++)
                bar_in.touch[p][s] = own < 0 ? SM_GREMLIN_BAR.touch[p][s] : (float)set.bar[own].touch[p][s] * (1.0f / 127.0f);
        }
        if (!ui.brought)
            ui.freeze_was = ui.freeze;
        ui.brought = ui.freeze = 1;
    } else if (ui.brought) {
        ui.brought = 0;
        ui.freeze = ui.freeze_was;
    } else
        return;
    want_bar_on = ui.brought;
    want_bars++;
    want_freeze = ui.freeze;
}

/* the clocks LITTLE DITTY and BROKEN GLASS bring, from T_VARY on: VARY, KICK and its level, PATTERN, TEMPO, SWING */
static const int16_t BRINGS[2][T_NCLOCK] = { { 74, 1, 0, 3, 111, 65 }, { 100, 1, 0, 0, 126, 54 } };
static void clock_for(int k)             /* they bring all of that (but VARY: vary_for); any other sound gives back what the hand had, where no hand has been since */
{
    int i, now = k == SM_DITTY ? 1 : k == SM_GLASS ? 2 : 0;
    if (now == ui.clock_of)
        return;
    for (i = 1; i < T_NCLOCK; i++) {
        int pattern = i == T_PATTERN - T_CLOCK;
        if (ui.clock_of && ui.clock[i] == BRINGS[ui.clock_of - 1][i]) {
            ui.clock[i] = ui.clock_was[i];
            if (pattern)
                ui.steps = ui.steps_was, ui.soft = ui.soft_was, ui.hard = ui.hard_was;
        }
        if (now) {
            int v = BRINGS[now - 1][i];
            ui.clock_was[i] = ui.clock[i];
            ui.clock[i] = (int16_t)v;
            if (pattern) {
                ui.steps_was = ui.steps, ui.soft_was = ui.soft, ui.hard_was = ui.hard;
                ui.steps = SM_STEPS[v], ui.soft = SM_SOFT[v], ui.hard = SM_HARD[v];
            }
        }
    }
    ui.clock_of = (uint8_t)now;
    if (CLOCK(T_KICK))
        ui.kick = CLOCK(T_KICK);
}

static const int16_t *values_of(int k) { return k < SM_SOUNDS ? SM_SOUND[k].v : set.sound[k - SM_SOUNDS].own; }
static int own_hits(void)                /* how many have one */
{
    int s, n = 0;
    for (s = 0; s < 16; s++)
        n += ui.hits[s] >= 0;
    return n;
}
static void send_hits(void)
{
    uint32_t owned = 0;
    int s, i;
    for (s = 0; s < 16; s++)
        if (ui.hits[s] >= 0) {
            owned |= 1u << s;
            for (i = 0; i < T_NOWN; i++)
                hit_in[s][i] = values_of(ui.hits[s])[i];
        }
    want_owned = owned;
    want_follow = ui.follow;
    want_hitset++;
    ui.redraw = 1;
}
/* BROKEN GLASS's: GRIT on the off-beats, NEXT ROOM on steps 8 and 16 */
static const uint8_t GLASS[17] = { 0, 0, 10, 0, 0, 0, 10, 13, 0, 0, 10, 0, 0, 0, 10, 13, 0 };
#define OF_YOURS 128                     /* in the store: one of yours, by its key. (The first build to have hits counted on from its 21 sounds) */
static int its(int k, int s)             /* the sound that k brings for hit s, or -1 */
{
    int v = k == SM_GLASS ? GLASS[s] : k >= SM_SOUNDS ? set.hit[k - SM_SOUNDS][s] : 0;
    return v >= OF_YOURS ? SM_SOUNDS + ((v - OF_YOURS) & 15) : v > 21 ? SM_SOUNDS + ((v - 22) & 15) : v - 1;
}
static int brings_hits(int k)
{
    int s;
    for (s = 0; s < 16; s++)
        if (its(k, s) >= 0)
            return 1;
    return 0;
}
static void hits_for(int k)              /* BROKEN GLASS, or one that was kept with its hits, brings them; any other gives back what was there */
{
    int s;
    if (brings_hits(k)) {
        if (!ui.hits_in)
            copy_hits(ui.hits_was, ui.hits), ui.follow_was = ui.follow;
        for (s = 0; s < 16; s++)
            ui.hits[s] = (int8_t)its(k, s);
        ui.follow = k < SM_SOUNDS ? 0 : set.hit[k - SM_SOUNDS][16];
    } else if (ui.hits_in)
        copy_hits(ui.hits, ui.hits_was), ui.follow = ui.follow_was;
    else
        return;
    ui.hits_in = (uint8_t)brings_hits(k);
    send_hits();
}
static int can_be_its(int v)             /* (as ITS SOUND counts: 0 the bar's.) As a hit LONG DROP and LITTLE DITTY are HAT GREMLIN, BROKEN GLASS is WET CLOTH: what sets those apart is the bar's */
{
    return v <= SM_SOUNDS ? v != SM_KEYS + 1 && v != SM_DITTY + 1 && v != SM_GLASS + 1 : (int)(set.used >> (v - SM_SOUNDS - 1) & 1u);
}

static void step_back(int d)
{
    if (d < 0 ? !ui.undo_at : ui.undo_at + 1 >= ui.undo_n) {
        note(d < 0 ? "NOTHING TO UNDO" : "NOTHING TO REDO", "");
        return;
    }
    if (d < 0 && ui.undo_at == ui.undo_n) {   /* from the present: it is kept too, to come back to */
        ui.undo_from[ui.undo_n] = (int8_t)ui.at;
        keep_vary(ui.undo_n);
        copy_set(&ui.undo[ui.undo_n++], &ui.now);
        ui.undo_at = ui.undo_n - 1;
    }
    ui.vary_at[ui.undo_at] = CLOCK(T_VARY);   /* (a hand may have turned it since we came here) */
    ui.was_at[ui.undo_at] = ui.vary_was;
    ui.undo_at += d;
    copy_set(&ui.now, &ui.undo[ui.undo_at]);
    if (ui.undo_vary[d < 0 ? ui.undo_at : ui.undo_at - 1]) {
        CLOCK(T_VARY) = ui.vary_at[ui.undo_at];
        ui.vary_was = ui.was_at[ui.undo_at];
    }
    if (ui.at != ui.undo_from[ui.undo_at]) {
        ui.at = ui.undo_from[ui.undo_at];
        bar_for(ui.at);
        clock_for(ui.at);
    }
    copy_hits(ui.hits, ui.undo_hits[ui.undo_at]);
    ui.hits_in = (uint8_t)ui.undo_in[ui.undo_at];
    send_hits();
    ui.bars = 0;
    ui.cousins = 0;
    ui.spun = ui.turned = -1;
    push();
    note(d < 0 ? "UNDONE" : "REDONE", d < 0 ? ".  OCT+ BRINGS IT BACK" : "");
}

static const char *name_at(int k) { return k < SM_SOUNDS ? SM_SOUND[k].name : "YOURS"; }

static void vary_for(int k)              /* those made by hand bring the VARY they were made at; a white key gives back the hand's, if nobody turned it since */
{
    const int16_t vary = CLOCK(T_VARY), was = ui.vary_was;
    if (k >= SM_KEYS && k < SM_SOUNDS) {
        if (ui.vary_was < 0)
            ui.vary_was = CLOCK(T_VARY);
        CLOCK(T_VARY) = k == SM_DITTY ? BRINGS[0][0] : k == SM_GLASS ? BRINGS[1][0] : SM_HAND_VARY;
    } else if (k < SM_KEYS) {
        if (ui.vary_was >= 0 && (CLOCK(T_VARY) == SM_HAND_VARY || (ui.clock_of && CLOCK(T_VARY) == BRINGS[ui.clock_of - 1][0])))
            CLOCK(T_VARY) = ui.vary_was;
        ui.vary_was = -1;
    }
    ui.undo_vary[ui.undo_n - 1] = vary != CLOCK(T_VARY) || was != ui.vary_was;   /* (load() marked just now: undo and redo over this take VARY along) */
}

static void strike_one(int s)            /* one now: with that hit's sound, or -1: the bar's */
{
    want_hit_step = s;
    want_hits++;
}

static void load(int k, int walk)        /* a sound: and it is heard, whatever plays. walk: off PRESET or SAVE, the hits' own sounds come and go with it. A white key and RELOAD change the bar's only */
{
    char t[40];
    mark();
    sm_load(&ui.now, values_of(k));
    copy_set(&ui.was, &ui.now);
    vary_for(k);
    bar_for(k);
    clock_for(k);
    if (walk || brings_hits(k))
        hits_for(k);
    ui.at = k;
    ui.changed = ui.cousins = 0;
    ui.bars = 0;
    ui.turned = ui.spun = -1;
    push();
    if (want_stop)
        strike_one(-1);
    put_n(t, k - SM_SOUNDS + 1, 0);
    if (k >= SM_SOUNDS)
        note("YOURS, WHITE KEY ", t);
    else if (own_hits()) {
        put_s(put_n(put_s(t, ".  "), own_hits(), 0), own_hits() == 1 ? " HIT HAS ITS OWN" : " HITS HAVE THEIR OWN");
        note(SM_SOUND[k].name, t);
    } else
        note(SM_SOUND[k].name, "");
}

static void keep(int k)
{
    static kept_t old;                   /* (static: the stack is small) */
    static kept_bar old_bar;
    uint8_t old_hit[17];
    uint32_t used = set.used;
    char t[32];
    int i, s;
    for (s = 0; s < 16; s++)
        if (ui.hits[s] == SM_SOUNDS + k) {
            note("A HIT USES THAT ONE.  TAKE ANOTHER KEY", "");
            return;
        }
    old = set.sound[k];
    old_bar = set.bar[k];
    for (s = 0; s < 17; s++) {
        old_hit[s] = set.hit[k][s];
        set.hit[k][s] = (uint8_t)(s == 16 ? ui.follow : ui.hits[s] >= SM_SOUNDS ? OF_YOURS + ui.hits[s] - SM_SOUNDS : ui.hits[s] + 1);
    }
    for (i = 0; i < T_NOWN; i++)
        set.sound[k].own[i] = (int16_t)sm_value(&ui.now, T_OWN + i);
    for (i = 0; i < T_NCLOCK; i++)
        set.sound[k].clock[i] = ui.clock[i];
    set.sound[k].steps = (uint16_t)ui.steps;
    set.sound[k].soft = (uint16_t)ui.soft;
    set.sound[k].hard = (uint16_t)ui.hard;
    set.used |= 1u << k;
    set.used &= ~(1u << (OWN + k));
    if (ui.freeze) {                     /* KEEP BAR is on: the bar is half of what is heard, so it is kept too */
        set.used |= 1u << (OWN + k);
        for (i = 0; i < TW_N; i++) {
            set.bar[k].lean[i] = (uint16_t)(core.wph[i] >> 16);
            for (s = 0; s < 16; s++)
                set.bar[k].touch[i][s] = (int8_t)(127.0f * core.touch[i][s] + (core.touch[i][s] < 0.0f ? -0.5f : 0.5f));
        }
    }
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0) {   /* what was there stays there, and the hand keeps its sound */
        set.sound[k] = old;
        set.bar[k] = old_bar;
        for (s = 0; s < 17; s++)
            set.hit[k][s] = old_hit[s];
        set.used = used;
        note("IT COULD NOT BE SAVED", "");
        return;
    }
    put_s(put_n(t, k + 1, 0), ui.freeze ? own_hits() ? ", BAR AND HITS" : ", WITH ITS BAR" : own_hits() ? ", WITH ITS HITS" : "");
    note("SAVED ON WHITE KEY ", t);
    ui.at = SM_SOUNDS + k;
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
    int by = q->need - 1, need = q->need && val(by) == q->need_not, use = by == T_KICK ? ui.kick : q->need_use;   /* the kick: the one that was on last */
    char *b;
    ui.woke[0] = 0;
    if (!need)
        return;
    if (by >= T_CLOCK)
        CLOCK(by) = (int16_t)use;
    else
        sm_turn(&ui.now, by, use);
    b = put_s(put_s(put_s(ui.woke, LABEL[by]), " UP TO "), "");
    put_s(put_value(b, by, use), " TOO, SO YOU HEAR THIS");
}

static void give(int s, int k)           /* hit s has this sound now (-1: the bar's). One that was off comes on */
{
    if (k >= 0 && !(ui.steps >> s & 1u)) {
        ui.steps |= 1u << s;
        ui.soft &= ~(1u << s);
        ui.hard &= ~(1u << s);
        CLOCK(T_PATTERN) = -1;
        push();
    }
    ui.hits[s] = (int8_t)k;
    ui.hits_in = 0;
    ui.changed = 1;
    send_hits();
    if (want_stop)
        strike_one(s);
}

static void tell(int s)                  /* "HIT 5: WET CLOTH" */
{
    char t[32];
    put_value(put_s(put_n(t, s + 1, 0), ": "), U_ITS, ui.hits[s] + 1);
    note("HIT ", t);
}

static int next_on(int s)                /* the first step from s on that has a hit; s itself if none has */
{
    int i;
    for (i = 0; i < 16; i++)
        if (ui.steps >> ((s + i) & 15) & 1u)
            return (s + i) & 15;
    return s & 15;
}

static void tap(int k)                   /* a sound tapped onto the hit it is nearest to */
{
    int s = ui.pick, i, past = 0;
    mark();
    ui.turned = -1;
    if (!want_stop) {
        float gone = p_clamp(1.0f - core.due / core.len, 0.0f, 1.0f);   /* of the step we are in */
        int next = next_on((int)(core.step & 15u)), last = (int)((core.step - 1u) & 15u), n = (int)((uint32_t)(next - (int)core.step) & 15u);
        for (i = 0; i < 15 && !(ui.steps >> last & 1u); i++)
            last = (last + 15) & 15;
        past = gone + (float)i < 1.0f - gone + (float)n;
        s = past ? last : next;
    }
    give(s, k);
    if (past)                            /* it has just been: it sounds now as well, so the hand hears what it did */
        strike_one(s);
    tell(s);
    ui.pick = (int8_t)(want_stop ? next_on(s + 1) : s);
    ui.tap = (int8_t)k;
    ui.tap_at = plat_ms();
}

static void set_to(int id, int v)
{
    const sk_par *q = par(id);
    ui.edge = v < q->lo ? -1 : v > q->hi ? 1 : 0;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (id >= T_CLOCK && id < SK_DEEP) {
        CLOCK(id) = (int16_t)v;
        if (id == T_KICK && v)
            ui.kick = (int16_t)v;
        if (id == T_PATTERN) {
            ui.steps = SM_STEPS[v];
            ui.soft = SM_SOFT[v];
            ui.hard = SM_HARD[v];
        }
    } else if (id == U_BARS)
        ui.bars = v;
    else if (id == U_HIT)
        ui.pick = (int8_t)(v - 1);
    else if (id == U_FOLLOW)
        ui.follow = (uint8_t)v, send_hits();
    else if (id == U_ITS) {
        int d = v > ui.hits[ui.pick] + 1 ? 1 : -1;
        while (v <= q->hi && !can_be_its(v))
            v += d;
        if (v > q->hi)                   /* none further on: it stays */
            v = ui.hits[ui.pick] + 1, ui.edge = 1;
        give(ui.pick, v - 1);
    }
    else if (id == U_FAR || id == U_OTHER) {
        if (id == U_FAR)
            ui.now.far = (int16_t)v, ui.bars = 0;
        else
            ui.now.other = (int16_t)v;
        ui.changed = 1;
    } else {
        if (id >= T_OWN)
            ui.bars = 0;                 /* (sm_turn stops a slide where it is) */
        sm_turn(&ui.now, id, v);
        ui.changed = 1;
    }
    push();
}

static void turning(int id)              /* a hand has taken this dial: from here one OCT- takes it back */
{
    if (ui.spun != id || since(ui.spun_at) > 1500) {
        if ((id < T_CLOCK || id >= SK_DEEP) && id != U_BARS && id != U_HIT && id != U_FOLLOW)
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
        if (id >= T_OWN && id < T_CLOCK) {
            w = sm_at(id, sm_pos(id, (float)v) + 0.01f * most * (float)e);
            if (w == v)
                w = v + (int)e;
            if ((e > 0 && v >= q->hi) || (e < 0 && v <= q->lo))
                w = v + (int)e;
        } else
            w = v + (int)((float)e * (q->lo < 0 || id == T_VARY ? 2.0f * most : most));
        if (q->lo < 0 && q->hi > 0 && ((v < 0 && w > 0) || (v > 0 && w < 0)))
            w = 0;                       /* the middle is where it does nothing: not to be missed */
    }
    set_to(id, w);
    put_value(t, id, val(id));
    app_say(LABEL[id], t);
}

static float dice(void) { ui.nz = ui.nz * 1664525u + 1013904223u; return (float)(ui.nz >> 8) * (1.0f / 16777216.0f); }

static void cousin(void)                 /* six of its dials moved a little, and LEVEL so that it is as loud: always from the same sound, however often it is pressed */
{
    char t[24];
    int i, n;
    mark();
    if (!ui.cousins)
        copy_set(&ui.base, &ui.now);
    copy_set(&ui.now, &ui.base);
    for (n = 0; n < 6; n++) {
        i = T_OWN + (int)(dice() * (float)(T_LEVEL - T_OWN));
        sm_turn(&ui.now, i, sm_at(i, sm_pos(i, (float)sm_value(&ui.now, i)) + 0.36f * sm_part(i) * (dice() - 0.5f)));
    }
    i = sm_value(&ui.base, T_LEVEL) + (int)(10.0f * (sm_loud(&ui.base) - sm_loud(&ui.now)) + 1000.5f) - 1000;   /* as loud as what it came from (tenths of a dB) */
    sm_turn(&ui.now, T_LEVEL, i);
    ui.cousins = ui.changed = 1;
    push();
    if (own_hits()) {                    /* (a picked hit is a sound off PRESET, whole: only the others are the bar's) */
        put_s(put_n(t, own_hits(), 0), own_hits() == 1 ? " PICKED HIT STAYS" : " PICKED HITS STAY");
        note("A COUSIN.  THE ", t);
    } else
        note("A COUSIN OF IT.  AGAIN: ANOTHER", "");
}

static void stranger(void)               /* each dial from one of two other sounds */
{
    int a = (int)(dice() * (float)SM_KEYS), b = (a + 1 + (int)(dice() * (float)(SM_KEYS - 1))) % SM_KEYS, i, g;
    int16_t own[T_NOWN];
    mark();
    for (g = 0; g < T_NOWN; g += 4) {    /* by the page, so that what belongs together stays so */
        int k = dice() < 0.5f ? a : b;
        for (i = g; i < g + 4 && i < T_NOWN; i++)
            own[i] = SM_SOUND[k].v[i];
    }
    own[T_LEVEL - T_OWN] = (int16_t)((SM_SOUND[a].v[T_LEVEL - T_OWN] + SM_SOUND[b].v[T_LEVEL - T_OWN]) / 2);
    sm_load(&ui.now, own);
    ui.bars = 0;
    ui.cousins = 0;
    ui.changed = 1;
    push();
    put_s(put_s(put_s(ui.note, SM_SOUND[a].name), " AND "), SM_SOUND[b].name);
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
        note("THIS IS BEFORE NOW.  BLACK 2: HEAR IT", "");
        break;
    case B_ARP:
        if (PAGE[ui.page].k[0] == U_HIT && !ui.save) {
            mark();
            for (s = 0; s < 16; s++)
                ui.hits[s] = -1;
            ui.hits_in = 0;
            send_hits();
            note("ALL HITS HAVE THE BAR'S SOUND.  OCT-: UNDO", "");
        } else
            load(ui.at, 0);
        break;
    case B_OCTDN: step_back(-1); break;
    case B_OCTUP: step_back(1); break;
    case B_SAVE: ui.save = (ui.save + 1) % 3; ui.turned = -1; ui.note[0] = 0; ui.redraw = 1; break;
    default: break;
    }
}

/* --------------------------------------------------- what each key does now --- */
static const char *const BLACK_IS[11] = { "HIT IT", "BEFORE", "HIT", "ROOM", "ALL ALIKE", "KICK", "KICK >", "KEEP BAR", "RESHUFFLE", "COUSIN", "NEW ONE" };
static const uint8_t BTN_AT[14] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_OCTDN, B_OCTUP, B_REC, B_ARP, B_SAVE, B_PLAY, B_EDIT };
static const char *const BTN_IS[14] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "OCT-", "OCT+", "REC", "ARP", "SAVE", "PLAY", "EDIT" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "BIG FOUR", "THE HIT", "MADE OF", "ROOM", "HIT TO HIT", "KICK", "PATTERN", "UNDO", "REDO", "MARK", "RELOAD", "KEEP IT", "STOP", "KEYS" };
    return BTN_AT[i] == B_PLAY && want_stop ? "START" : BTN_AT[i] == B_ARP && PAGE[ui.page].k[0] == U_HIT ? "CLEAR HITS" : SAYS[i];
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
    int i, seq = ui.page < P_TAP - 1 && PAGE[ui.page].sect == S_SEQ && !ui.save, pick = ui.page == P_TAP - 1 && !ui.save, tap_in = ui.page == P_TAP && !ui.save;
    for (i = 0; i < 16; i++) {
        int full = (int)(set.used >> i & 1u), hit = (int)(ui.steps >> i & 1u);
        b = put_who(b, 'w', i, seq ? hit + (int)(ui.hard >> i & 1u) : ui.save ? (ui.at == SM_SOUNDS + i ? 2 : full) : (pick ? ui.pick == i : tap_in ? ui.hits[ui.pick] == i : ui.at == i) ? 2 : 1);
        if (pick) {
            b = put_s(put_n(b, i + 1, 0), "|");
            if (hit && ui.hits[i] >= 0) {
                char t[24];
                put_value(t, U_ITS, ui.hits[i] + 1);
                b = put_split(b, t);
            } else
                b = put_s(b, hit ? "BAR'S" : "-");
        } else if (seq)
            b = put_s(put_n(b, i + 1, 0), !hit ? "|-" : ui.soft >> i & 1u ? "|SOFT" : ui.hard >> i & 1u ? "|LOUD" : "|HIT");
        else if (ui.save)
            b = put_s(b, ui.save == 1 ? "SAVE|HERE" : full ? "LOAD|YOURS" : "EMPTY");
        else
            b = put_split(b, SM_SOUND[i].name);
        *b++ = '\n';
    }
    for (i = 0; i < 11; i++) {
        int on = i == 1 ? ui.before : i == 2 || i == 3 ? (int)want_only == i - 1 : i == 4 ? (int)want_still : i == 5 ? CLOCK(T_KICK) != 0 : i == 7 ? ui.freeze : 1;
        b = put_who(b, 'k', i, on);
        if (i >= 1 && i <= 4)
            b = put_split(put_s(b, i == 1 || i == 4 ? "HOLD|" : "HOLD|ONLY|"), BLACK_IS[i]);
        else if (i == 5)
            b = put_s(b, on ? "KICK|ON" : "KICK|OFF");
        else if (i == 6)
            b = put_s(b, "NEXT|KICK");
        else if (i == 7)
            b = put_s(put_s(b, "KEEP|BAR"), on ? "|ON" : "");
        else
            b = put_split(b, BLACK_IS[i]);
        *b++ = '\n';
    }
    for (i = 0; i < 14; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "PAGE\n");
    b = put_s(put_value(put_s(put_who(b, 'e', EN_ALGO, 1), "VARY: "), T_VARY, val(T_VARY)), "\n");
    b = put_s(put_who(b, 'e', EN_PRESET, 1), pick || tap_in ? "ITS SOUND\n" : "WHICH SOUND\n");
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
    int k, struck = core.struck && core.now - core.last[(core.struck - 1u) % SM_HITS].at < P_SR / 20, s = shown_step, seq = PAGE[ui.page].sect == S_SEQ && ui.page != P_TAP && !ui.save, tap_in = ui.page == P_TAP && !ui.save;
    if (want_stop ? plat_ms() / 400u & 1u : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    for (k = 0; k < 16; k++)
        if (seq ? k == s || (ui.page == P_TAP - 1 && k == ui.pick) : ui.save ? ui.at == SM_SOUNDS + k : tap_in ? ui.hits[ui.pick] == k : ui.at == k)
            keys |= 1u << WHITE[k];
        else if (seq ? ui.steps >> k & 1u : ui.save ? ui.save == 1 || (set.used >> k & 1u) : 1u)
            dim |= 1u << WHITE[k];
    for (k = 0; k < 11; k++)
        if ((k == 0 && struck) || (k == 1 && ui.before) || (k >= 2 && k <= 3 && (int)want_only == k - 1) || (k == 4 && want_still) || (k == 5 && CLOCK(T_KICK)) || (k == 7 && ui.freeze))
            keys |= 1u << BLACK[k];
        else
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    static const char *const HELD[3] = { "HELD: ONLY THE HIT, NO ROOM", "HELD: ONLY THE ROOM", "HELD: EVERY HIT THE SAME" };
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
                    load(SM_SOUNDS + k, 1);   /* (first: it keeps what was, VARY too, for undo) */
                    if (set.sound[k].clock[T_VARY - T_CLOCK] != CLOCK(T_VARY))
                        ui.undo_vary[ui.undo_n - 1] = 1;
                    for (e = 0; e < T_NCLOCK; e++)
                        ui.clock[e] = set.sound[k].clock[e];
                    ui.kick = CLOCK(T_KICK) ? CLOCK(T_KICK) : ui.kick;
                    ui.steps = set.sound[k].steps;
                    ui.soft = set.sound[k].soft;
                    ui.hard = set.sound[k].hard;
                    push();
                } else
                    note("EMPTY.  NOTHING IS KEPT HERE YET", "");
            } else if (ui.page == P_TAP)
                tap(k);
            else if (ui.page == P_TAP - 1) {
                ui.pick = (int8_t)k;
                ui.turned = -1;
                tell(k);
                if (want_stop)
                    strike_one(k);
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
                note(!(ui.steps & b) ? "STEP OFF" : ui.soft & b ? "SOFT: QUIET, DULL, SHORT" : ui.hard & b ? "LOUD: BRIGHTER AND LONGER TOO" : "A HIT.  AGAIN: LOUD, SOFT, OFF", "");
                CLOCK(T_PATTERN) = -1;
                push();
                ui.redraw = 1;
            } else
                load(k, 0);
        }
    if (down >> BLACK[0] & 1u)
        strike_one(PAGE[ui.page].k[0] == U_HIT && !ui.save ? ui.pick : -1);
    if (ui.tap >= 0 && (!(keys >> WHITE[ui.tap] & 1u) || ui.page != P_TAP || ui.save))
        ui.tap = -1;
    if (ui.tap >= 0 && !want_stop && since(ui.tap_at) > 220) {   /* held: the hits that come by take it too */
        k = next_on((int)(core.step & 15u));
        if (ui.hits[k] != ui.tap) {
            give(k, ui.tap);
            ui.pick = (int8_t)k;
            tell(k);
        }
    }
    before = (int)(keys >> BLACK[1] & 1u);
    if (before != ui.before) {
        ui.before = (uint8_t)before;
        push();
        note(before ? "HELD: AS IT WAS BEFORE" : "AS IT IS NOW", "");
    }
    for (k = 2; k < 5; k++) {
        if (k < 4 && keys >> BLACK[k] & 1u)
            only = k - 1;
        if (down >> BLACK[k] & 1u)
            note(k == 2 && !val(T_DRY) ? "NO DRY HIT HERE.  FX, K1 BRINGS IT" : HELD[k - 2], "");
    }
    want_only = (uint32_t)only;
    want_still = keys >> BLACK[4] & 1u;
    if (down >> BLACK[5] & 1u) {
        CLOCK(T_KICK) = CLOCK(T_KICK) ? 0 : ui.kick;
        push();
        note(CLOCK(T_KICK) ? "KICK ON: " : "KICK OFF.  THE ROOM STILL MAKES WAY", CLOCK(T_KICK) ? SM_KICK[ui.kick] : "");
    }
    if (down >> BLACK[6] & 1u) {
        ui.kick = CLOCK(T_KICK) = (int16_t)(CLOCK(T_KICK) ? 1 + CLOCK(T_KICK) % SM_KICKS : ui.kick);
        push();
        note("KICK: ", SM_KICK[ui.kick]);
    }
    if (down >> BLACK[7] & 1u) {
        ui.freeze = !ui.freeze;
        want_freeze = ui.freeze;
        note(ui.freeze ? "THIS BAR STAYS AS IT IS" : "THE HITS CHANGE AGAIN", "");
    }
    if (down >> BLACK[8] & 1u) {
        want_rolls++;
        note("SIXTEEN NEW DIFFERENCES", "");
    }
    if (down >> BLACK[9] & 1u)
        cousin();
    if (down >> BLACK[10] & 1u)
        stranger();
    if ((e = plat_enc(EN_SELECT)) != 0)
        go(ui.page + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_ALGO)) != 0)
        turn(T_VARY, e);
    if ((e = plat_enc(EN_PRESET)) != 0 && PAGE[ui.page].k[0] == U_HIT && !ui.save)
        turn(U_ITS, e);
    else if (e != 0) {
        k = ui.at;
        do
            k = (k + (e > 0 ? 1 : SM_SOUNDS + OWN - 1)) % (SM_SOUNDS + OWN);
        while (k >= SM_SOUNDS && !(set.used >> (k - SM_SOUNDS) & 1u));
        load(k, 1);
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(ui.save ? -1 : PAGE[ui.page].k[k], e);
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
#define TILE 12
#define WALL_H (TILE * TILE_H)

static void lands(const sm_hit_t *u)    /* a hit lands on the wall */
{
    float x = 10.0f + 8.5f * u->side, y = p_clamp(6.6f - 1.45f * fm_log2f(u->tone * (1.0f / 380.0f)), 0.5f, 6.4f);
    float far = u->wet / (u->wet + u->dry + 1e-6f), r = 0.7f + far * (0.8f + 0.035f * (float)val(T_BLUR)), k = 1.0f / (r * r), a;
    int i, j;
    a = 0.6f * u->vel * p_clamp(0.6f * u->wet, 0.0f, 1.0f);
    for (j = 0; j < TILE_H; j++)
        for (i = 0; i < TILE_W; i++) {
            float dx = (float)i + 0.5f - x, dy = (float)j + 0.5f - y, d = (dx * dx * 0.6f + dy * dy) * k;
            ui.lit[j][i] += a * (0.7f + 0.6f * k_hash((uint32_t)i, (uint32_t)j, core.struck)) / (1.0f + d * d);   /* no two tiles alike */
        }
    ui.spot_x[ui.seen & 3u] = x * (float)TILE;
    ui.spot_y[ui.seen & 3u] = y * (float)TILE;
    ui.spot[ui.seen & 3u] = p_clamp(2.2f * u->dry * u->vel, 0.0f, 1.3f);
    ui.vel[u->step & 15u] = u->vel;
    ui.side[u->step & 15u] = u->side;
    ui.near[u->step & 15u] = 1.0f - far;
}

static uint16_t mixed(uint16_t a, uint16_t b, float t)
{
    int r = a >> 11, g = a >> 5 & 63, u = a & 31, q = (int)(256.0f * p_clamp(t, 0.0f, 1.0f));
    r += (((b >> 11) - r) * q) >> 8;
    g += (((b >> 5 & 63) - g) * q) >> 8;
    u += (((b & 31) - u) * q) >> 8;
    return (uint16_t)(r << 11 | g << 5 | u);
}

static void draw_picture(void)
{
    const uint16_t tile = RGB(56, 44, 38), warm = RGB(214, 128, 58), floor = RGB(120, 48, 34);
    float dt = p_clamp(0.001f * (float)since(ui.wall_at), 0.0f, 0.2f), fall = p_exp2(-6.0f * dt * 1000.0f / (float)(val(T_TIME) + 120)), duck, kick;
    uint32_t n = core.struck;
    int i, j, s = shown_step;
    ui.wall_at = plat_ms();
    if (n - ui.seen > SM_HITS)
        ui.seen = n - SM_HITS;
    while (ui.seen != n) {
        lands(&core.last[ui.seen % SM_HITS]);
        ui.seen++;
    }
    duck = 1.0f - 0.0075f * (float)val(T_DUCK) * core.ducked;
    kick = CLOCK(T_KICK) && core.kicked ? p_exp2(-(float)(core.now - core.kick_at) * (1.0f / 4000.0f)) : 0.0f;
    cv_begin(240, PIC_H, GROUND);
    for (j = 0; j < TILE_H; j++)
        for (i = 0; i < TILE_W; i++) {
            float a = ui.lit[j][i] * duck;
            uint16_t c = mixed(tile, warm, a);
            ui.lit[j][i] = ui.lit[j][i] > 1.6f ? 1.6f * fall : ui.lit[j][i] * fall;
            if (a > 1.0f)
                c = mixed(warm, CREAM, a - 1.0f);
            if (kick > 0.05f && j > 3)   /* the kick, from the floor up */
                c = mixed(c, floor, kick * (float)(j - 3) * 0.24f);
            cv_rect(i * TILE, j * TILE, TILE - 1, TILE - 1, c);
        }
    for (i = 0; i < 4; i++) {            /* the hits themselves */
        int32_t w = (int32_t)(11.0f * ui.spot[i] + 0.5f);
        if (w > 0)
            cv_rect((int32_t)ui.spot_x[i] - w / 2, (int32_t)ui.spot_y[i] - w / 2, w, w, CREAM);
        ui.spot[i] *= p_exp2(-14.0f * dt);
    }
    for (i = 0; i < 16; i++) {           /* the bar: how loud, which side, how near */
        int32_t x = 15 * i, h;
        cv_rect(x + 1, PIC_H - 1, 13, 1, i == s ? CREAM : i % 4 ? RIM : SAND);
        if (ui.hits[i] >= 0)             /* one with a sound of its own */
            cv_rect(x + 1, PIC_H - 3, 13, 3, i == s ? CREAM : CUT_C);
        if (PAGE[ui.page].k[0] == U_HIT && !ui.save && i == ui.pick)
            cv_rect(x + 5, PIC_H - 21, 5, 3, CREAM);
        if (!(ui.steps >> i & 1u))
            continue;
        h = (int32_t)(13.0f * p_clamp(0.25f + 0.55f * ui.vel[i], 0.1f, 1.0f));
        cv_rect(x + 5 + (int32_t)(4.5f * ui.side[i] + (ui.side[i] < 0.0f ? -0.5f : 0.5f)), PIC_H - 2 - h, 5, h, mixed(RGB(150, 84, 48), CREAM, 1.6f * ui.near[i] + (i == s ? 0.5f : 0.0f)));
    }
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
    cv_text(X0 + x + 7, 0, &FONT_B, ui.save == 2 ? "YOURS" : ui.save ? "SAVE THIS ONE" : g->name, CREAM);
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
    if (id == U_OTHER && !val(U_FAR) && !ui.bars)
        return "HEARD WHEN YOU TURN HOW FAR";
    if (id == U_FOLLOW && !own_hits())
        return "NO HIT HAS A SOUND OF ITS OWN YET";
    return 0;
}

static void draw_line(void)
{
    char t[72];
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (ui.save) {
        cv_text(X0, 2, &FONT_XS, ui.save == 2 ? "WHITE KEYS LOAD A SOUND YOU KEPT" : "WHITE KEYS KEEP IT AS IT SOUNDS NOW", CREAM);
        cv_text(X0, 19, &FONT_XS, "ITS PATTERN, KICK AND TEMPO COME WITH IT", SAND);
    } else if (ui.turned >= 0) {
        put_value(put_s(put_s(t, LABEL[ui.turned]), "  "), ui.turned, val(ui.turned));
        cv_text(X0, 1, &FONT_B, t, CREAM);
        s = ui.woke[0] ? ui.woke : quiet(ui.turned);
        if (!s && ui.edge)
            s = ui.edge < 0 ? "ALL THE WAY DOWN: TURN RIGHT" : "ALL THE WAY UP: TURN LEFT";
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : par(ui.turned)->say, s ? CUT_C : CREAM);
    } else {
        cv_text(X0, 2, &FONT_XS, PAGE[ui.page].say, CREAM);
        if (PAGE[ui.page].k[0] == U_HIT)
            put_s(put_n(put_s(t, "WITH THEIR OWN: "), own_hits(), 0), " OF 16.  ARP CLEARS");
        else
            put_value(put_s(t, "VARY IS ALWAYS ON ALGO: "), T_VARY, val(T_VARY));
        cv_text(X0, 19, &FONT_XS, t, SAND);
    }
    cv_blit(0, Y_LINE);
}

static int place(int id, int v)          /* 0..135 */
{
    const sk_par *q = par(id);
    if (v < q->lo)
        return 0;
    return id < SK_DEEP ? (int)(135.0f * sm_pos(id, (float)v) + 0.5f) : 135 * (v - q->lo) / (q->hi - q->lo);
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
            uint16_t c = ui.at == SM_SOUNDS + k ? CREAM : set.used >> k & 1u ? SUN : RIM;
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
        if (id < T_CLOCK && ui.changed && (old = place(id, sm_value(&ui.was, id))) != at)   /* where it stood BEFORE */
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
    cv_text(X0, 82, &FONT_XS, "WHITE: 16 SOUNDS.  ON SEQ: 16 STEPS", CREAM);
    cv_text(X0, 98, &FONT_XS, "ALGO: VARY.  PRESET: WHICH SOUND", CREAM);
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
    ui.wall_at = plat_ms();
    ui.redraw = 1;
}

void app_frame(void)
{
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
    if (!ui.redraw && since(ui.drawn_at) < 33)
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
/* the host's expect: any value by its name as the audio side has it (grain.. sweat as the hand has them); far, towards; step; at (the sound, from
 * 1; 17..22: LONG DROP, SHORT CLOTH, HAT GREMLIN, DRIP ROOM, LITTLE DITTY, BROKEN GLASS; 23 on: yours); touch: the bar's first touch, in thousandths); page (from 1); before; only; steps; stopped; struck (hits so far); still; frozen; undo; reach (values with a dial); wide (words too wide
 * for their place, on every page); sound, clips, bad as every sketch */
static int too_wide(void)
{
    int i, k, n = 0;
    char t[72];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++) {
        int first = 0, m = pages(PAGE[i].sect, &first);
        WIDE(&FONT_XS, PAGE[i].say, 230);
        for (k = 0; k < SM_SOUNDS; k++)
            if (text_w(&FONT_XS, SECT[PAGE[i].sect]) + 15 + text_w(&FONT_B, PAGE[i].name) + 4 + text_w(&FONT_T, SM_SOUND[k].name) > 224)
                WIDE(&FONT_B, PAGE[i].name, 0);
        if (m > 1) {
            put_s(put_s(put_s(put_s(t, "PAGE 1 OF 3.  PRESS "), SECT[PAGE[i].sect]), ": "), PAGE[first + (i - first + 1) % m].name);
            WIDE(&FONT_XS, t, 230);
        }
    }
    for (i = 0; i < U_N; i++) {
        const char *s = par(i)->say;
        int32_t w = 0;
        WIDE(&FONT_T, LABEL[i], 59);
        if (i != U_OTHER) {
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
            *got = p >= T_OWN && p < T_CLOCK ? applied[p - T_OWN] : p >= T_CLOCK && p < SK_DEEP && p != T_PATTERN ? applied_clock[p - T_CLOCK] : val(p);
            return 1;
        }
    if (!strcmp(what, "step")) *got = shown_step;
    else if (!strcmp(what, "at")) *got = ui.at + 1;
    else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "before")) *got = ui.before;
    else if (!strcmp(what, "only")) *got = core.only;
    else if (!strcmp(what, "steps")) *got = core.steps;
    else if (!strcmp(what, "softs")) *got = core.soft;
    else if (!strcmp(what, "louds")) *got = core.hard;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "struck")) *got = (int)core.struck;
    else if (!strcmp(what, "undo")) *got = ui.undo_at;
    else if (!strcmp(what, "changed")) *got = ui.changed;
    else if (!strcmp(what, "still")) *got = core.still;
    else if (!strcmp(what, "frozen")) *got = core.frozen;
    else if (!strcmp(what, "owned")) *got = core.owned;
    else if (!strcmp(what, "own-tone")) *got = core.own[ui.pick][0];
    else if (!strcmp(what, "touch")) *got = (int)(1000.0f * core.touch[0][0]);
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
