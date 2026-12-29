/* SPDX-License-Identifier: MPL-2.0 */
/* OFFCUTS's app. The screen is the tape: six strips, a bar of each, the floor at the bottom; every hit is drawn as the toy it was cut
 * from draws it, as bright as it sounds. The white line that reads them bends with the head. What the editor takes away falls off
 * its strip and lies on the floor under them; what it puts back goes up again. The line at the foot says what it will do next.
 *   HOME          the big four, each moving a lot at once; again: how far each wanders by itself. HOME held: only the tape. SELECT turns through every page, the buttons are shortcuts
 *   ENV sound (the KICK has seven pages there: its four big dials, then all that they turn)
 *   ARP tie  SEL bin  LFO drift  SEQ pattern  FX echo, room, head  GLO tempo, key  EDIT the editor
 *   ALGO, BLACK 1-6   which lane, and its dials; the same black key again: out, or back in
 *   WHITE KEYS    that lane's sixteen 16ths: a hit out, or in
 *   BLACK 7-10    held: stutter, faster, backwards, only this lane and the floor
 *   BLACK 11      the groove: down to the kick, a sub, its rumble and clicks; again: the rest comes back, one at a time
 *   PRESET        the reels. SAVE: white 10-16 keep what sounds now; SAVE again: white keys play one
 *   REC           the editor on, off. OCT-: take its last cut back. OCT+: the next one now. PLAY: stop, start on the one
 * Two contexts, as in sketches/common/sk_app.c: app_frame asks (a queue), app_render does it at its block's start.
 * The words, the dials and the speed of a spun knob are sketches/sweatbox/app.c's. */
#include "app.h"
#include "k_look.h"

#define SET_MAGIC 0x3343464Fu            /* "OFC3" */
#define OWN 7                            /* reels of one's own */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

enum { Q_SET, Q_STEP, Q_IN, Q_OUT, Q_MOVE, Q_EDITOR, Q_NOW, Q_UNDO, Q_STOP, Q_LOAD, Q_KEEP, Q_GROOVE };
#define NQ 32u
static volatile struct { uint8_t what, a; int16_t b, v; } q_do[NQ];
static volatile uint32_t q_in, q_out;
static oc_state keeping;                 /* one to be kept: the interrupt copies it whole, then says so */
static volatile int kept;
static oc_state loading;                 /* a reel on its way: the main loop writes it, then asks */
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush, step_ms;
static float gain_now;

/* a reel as it lies in the flash, where an object is 3840 bytes at most: what a lane is told in a byte each, over its least */
typedef struct {
    float base[KB_N];
    uint32_t add[OC_LANES], cut[OC_LANES], in, home;
    int16_t g[G_N - 1], own[OC_LANES][K_PROPS];
    uint8_t l[OC_LANES][L_V];
} saved_t;

static struct {
    uint32_t magic;
    uint16_t used;                       /* bit k: reel k is kept */
    int16_t at;                          /* the reel it starts on: 0..8 the factory's, 9.. one's own */
    saved_t reel[OWN];
} set;
typedef char set_fits[sizeof set <= PLAT_STORE_MAX ? 1 : -1];

#define SAVED_LESS 0x80000000u
/* (volatile, as in oc_copy: a plain loop becomes memcpy, and the FM-1 has none) */
static void pack(saved_t *t, const oc_state *s)
{
    int i, l;
    for (i = 0; i < KB_N; i++)
        *(volatile float *)&t->base[i] = s->base[i];
    for (i = 0; i < G_N; i++)            /* (HOW FULL is a bit of home: what was saved before there was less has none, and stays as it was) */
        if (i != G_FULL)
            *(volatile int16_t *)&t->g[i - (i > G_FULL)] = s->v[i];
    for (l = 0; l < OC_LANES; l++) {
        for (i = 0; i < L_V; i++)
            *(volatile uint8_t *)&t->l[l][i] = (uint8_t)(s->v[OC_ID(l, i)] - OC_LANE[i].lo);
        for (i = 0; i < K_PROPS; i++)
            *(volatile int16_t *)&t->own[l][i] = s->v[OC_ID(l, L_V + i)];
        *(volatile uint32_t *)&t->add[l] = s->add[l];
        *(volatile uint32_t *)&t->cut[l] = s->cut[l];
    }
    t->in = s->in;
    t->home = s->home | (s->v[G_FULL] ? 0u : SAVED_LESS);
}
static void unpack(oc_state *s, const saved_t *t)
{
    int i, l;
    for (i = 0; i < KB_N; i++)
        *(volatile float *)&s->base[i] = t->base[i];
    for (i = 0; i < G_N; i++)
        if (i != G_FULL)
            *(volatile int16_t *)&s->v[i] = t->g[i - (i > G_FULL)];
    s->v[G_FULL] = (int16_t)(t->home & SAVED_LESS ? 0 : 1);
    for (l = 0; l < OC_LANES; l++) {
        for (i = 0; i < L_V; i++)
            *(volatile int16_t *)&s->v[OC_ID(l, i)] = (int16_t)(t->l[l][i] + OC_LANE[i].lo);
        for (i = 0; i < K_PROPS; i++)
            *(volatile int16_t *)&s->v[OC_ID(l, L_V + i)] = t->own[l][i];
        *(volatile uint32_t *)&s->add[l] = t->add[l];
        *(volatile uint32_t *)&s->cut[l] = t->cut[l];
    }
    s->in = t->in;
    s->home = t->home & ~SAVED_LESS;
}

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_ENV, S_ARP, S_SEL, S_LFO, S_SEQ, S_FX, S_GLO, S_EDIT, NSECT };
static const char *const SECT[NSECT] = { "HOME", "ENV", "ARP", "SEL", "LFO", "SEQ", "FX", "GLO", "EDIT" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_ARP, B_SEL, B_LFO, B_SEQ, B_FX, B_GLO, B_EDIT };
#define L(p) (100 + (p))                 /* the lane's in hand */
#define K(p) L(L_V + KK_##p)
enum { P_ALL, P_KICK, P_REST };          /* whose page: anybody's, the kick's, everybody else's */
typedef struct { uint8_t sect; const char *name, *say; int16_t k[4]; uint8_t whose; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "THE BIG FOUR", "EACH MOVES A LOT AT ONCE, THE KICK TOO", { G_CROWD, G_MELT, G_SINK, G_FAR }, P_ALL },
    { S_HOME, "LET THEM WANDER", "HOW FAR EACH ONE MOVES BY ITSELF", { G_MOVE, G_MOVE + 1, G_MOVE + 2, G_MOVE + 3 }, P_ALL },
    { S_HOME, "HOW THEY WANDER", "SLOW WAVES, THE KICK, OR THE AUTO CHANGES", { G_MBARS, G_MSHAPE, G_APART, -1 }, P_ALL },
    { S_HOME, "THE KEYS", "WHAT EVERY KEY DOES", { -1, -1, -1, -1 }, P_ALL },   /* a map: draw_keys() */
    { S_ENV, "THE KICK", "EACH TURNS SEVERAL.  ENV AGAIN: TUNE IT", { X_KNOCK, X_BODY, X_DIRT, X_TAIL }, P_KICK },
    { S_ENV, "TUNE IT", "K2 IS ITS NOTE.  IT FALLS THERE FROM TOP", { K(TOP), K(REST), K(DROP), X_BEND }, P_KICK },
    { S_ENV, "ITS CLICK", "THE TICK ON THE VERY FRONT", { K(CLICK), K(TONE), X_CLICKMS, X_GLUE }, P_KICK },
    { S_ENV, "ITS BODY", "WHAT IS FALLING: A SINE, OR WORSE", { X_SQUARE, X_FOLD, X_GROWL, X_SKIN }, P_KICK },
    { S_ENV, "ITS DIRT", "DRIVE IT, THEN PUT A LID ON IT", { K(DRIVE), X_DARK, X_SHUT, X_NOISE }, P_KICK },
    { S_ENV, "ITS TAIL", "HOW IT FADES", { K(HOLD), K(LENGTH), X_SHAPE, X_VARY }, P_KICK },
    { S_ENV, "ITS RUMBLE", "THE KICK IN A LOW ROOM, UNDER ITSELF", { X_RUMBLE, X_RTONE, X_RGRIT, X_RBACK }, P_KICK },
    { S_ENV, "TUNE IT", "WHAT THIS SOUND IS MADE OF", { L(L_V), L(L_V + 1), L(L_V + 2), L(L_V + 3) }, P_REST },
    { S_ENV, "TUNE IT MORE", "THE OTHER HALF OF ITS SOUND", { L(L_V + 4), L(L_V + 5), L(L_V + 6), L(L_V + 7) }, P_REST },
    { S_ARP, "TIED TO", "THIS SOUND FOLLOWS ANOTHER ONE", { L(L_TIE), L(L_TO), L(L_OPENS), L(L_PUSH) }, P_ALL },
    { S_SEL, "PICK A SOUND", "WHICH SOUND, WHICH PATTERN, HOW LOUD", { L(L_CUT), L(L_PHRASE), L(L_LEVEL), L(L_HITS) }, P_ALL },
    { S_SEL, "HOW IT SITS", "HOW MUCH RINGS ON, HOW EXACT IT IS", { L(L_SEND), L(L_ROOM), L(L_LOOSE), L(L_SPLIT) }, P_ALL },
    { S_LFO, "DRIFT", "ONE OF ITS DIALS TURNS BY ITSELF", { L(L_DAT), L(L_DEPTH), L(L_DBARS), L(L_DSHAPE) }, P_ALL },
    { S_SEQ, "ITS LOOP", "WHITE KEYS: STEPS ON AND OFF", { L(L_LOOP), L(L_TURN), L(L_HITS), L(L_EVERY) }, P_ALL },
    { S_FX, "ECHO", "ONE ECHO, FOR EVERY SOUND", { G_ECHO, G_ETIME, G_AGAIN, G_ETONE }, P_ALL },
    { S_FX, "WAREHOUSE", "THE ROOM IT ALL STANDS IN", { G_ROOM, G_RTIME, G_RTONE, G_FILT }, P_ALL },
    { S_FX, "THE HEAD", "THE WHITE LINE THAT READS THE TAPE", { G_HEAD, G_BEND, G_STUT, G_REPT }, P_ALL },
    { S_GLO, "THE CLOCK", "WHAT EVERY SOUND SHARES", { G_TEMPO, G_KEY, G_SWING, G_DIRT }, P_ALL },
    { S_EDIT, "AUTO CHANGES", "REC: ON OR OFF.  OCT-: UNDO.  OCT+: NOW", { G_OFTEN, G_LEAST, G_MOST, G_NERVE }, P_ALL },
    { S_EDIT, "HOW FULL IT GETS", "THE STARTS: SAVE TWICE, THEN WHITE 1 TO 9", { G_FULL, G_FADE, -1, -1 }, P_ALL },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define X0 8
/* The screen's colours, its own and not the theme's: lf1m, 2026-12-23, of the first one, on the FM-1's own screen: "the black and cyan
 * is /really/ hard on the eyes". So: a warm dark ground instead of black, words only in cream and sand, never in a cut's colour; one
 * amber for where a dial stands; solid shapes instead of dots */
#define GROUND RGB(34, 26, 22)
#define CREAM RGB(255, 246, 226)
#define SAND RGB(214, 196, 170)
#define RIM RGB(92, 76, 64)
#define SUN RGB(255, 178, 72)
#define CUT_C RGB(255, 138, 92)

#define NSCRAP 90
typedef struct { int16_t x, y, vx, vy; uint8_t on, lane, w, h; } scrap_t;   /* x, y in 16ths. on: 1 falls, 2 lies, 3 goes back up */

static struct {
    int32_t page, save, bare, lane;      /* save: 1 the reels, 2 which to keep. bare: 1 the hand is gone, 2 HOME was held */
    uint32_t mid_at, drawn_at, touched_at, turned_at, note_at, btn, keys, spun_at, home_at, name_at[OC_LANES], line_at;
    int32_t home_waits, turned, spun, mid, wakes;
    float speed, owed;
    int32_t at, asked_id, asked_v;
    uint32_t asked_q, did_n, mv, swaps[OC_LANES], in, tape_g16, nz;
    uint8_t redraw, full;
    int8_t edge;                         /* the dial in hand is at its end: -1 left, 1 right */
    int16_t midy[OC_LANES];               /* the middle of each strip, on the canvas */
    char note[48], woke[48];             /* woke: what else was turned up, so that this dial is heard */
    struct { uint8_t c, hold, soft; } tape[OC_LANES][16];
    scrap_t scrap[NSCRAP];
    uint8_t pile[60];                    /* how high the scraps lie, by four pixels */
    float tall[OC_LANES];                /* how high each strip stands now: what plays takes the room of what does not */
    int keep_on;                         /* the white key a reel is about to be kept on, 0: none */
} ui;

/* ------------------------------------------------------------------- audio --- */
static int sane(const saved_t *s)        /* a kept one may be from an older table: does all it names still exist? */
{
    int i;
    for (i = 0; i < OC_LANES; i++)
        if (s->l[i][L_CUT] >= k_cut_count(i) || s->l[i][L_PHRASE] >= k_phrase_count(i))
            return 0;
    return 1;
}

void app_init(void)
{
    int k, ok = plat_store_size(OBJ_SETTINGS) == (int)sizeof set && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && set.magic == SET_MAGIC;
    if (!ok) {
        set.magic = SET_MAGIC;
        set.used = 0;
        set.at = 0;
    }
    for (k = 0; k < OWN; k++)
        if ((set.used >> k & 1u) && !sane(&set.reel[k]))
            set.used &= (uint16_t)~(1u << k);
    if (set.at < 0 || set.at >= OC_REELS + OWN || (set.at >= OC_REELS && !(set.used >> (set.at - OC_REELS) & 1u)))
        set.at = 0;
    sk_init(&core, 1u, sk_mem);
    if (set.at) {
        if (set.at < OC_REELS)
            oc_reel(&loading, set.at, 0);
        else
            unpack(&loading, &set.reel[set.at - OC_REELS]);
        oc_load(&core, &loading);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    while (q_out != q_in) {
        uint32_t k = q_out % NQ;
        int a = q_do[k].a, b = q_do[k].b, v = q_do[k].v;
        switch (q_do[k].what) {
        case Q_SET: oc_set(&core, b, v); break;
        case Q_STEP: oc_step(&core, a, b); break;
        case Q_IN: oc_in(&core, a, 1); break;
        case Q_OUT: oc_in(&core, a, 0); break;
        case Q_MOVE: core.solo = (uint8_t)b; oc_move(&core, (uint32_t)a); break;
        case Q_EDITOR: oc_editor(&core, a); break;
        case Q_NOW: oc_edit_now(&core); break;
        case Q_GROOVE: oc_groove(&core, a); break;
        case Q_UNDO: oc_undo(&core); break;
        case Q_STOP: oc_stop(&core, a); break;
        case Q_LOAD: oc_load(&core, &loading); break;
        case Q_KEEP: oc_copy(&keeping, &core.st); kept = 1; break;
        default: break;
        }
        q_out++;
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

static int ask(uint32_t what, int a, int b, int v)
{
    uint32_t k = q_in % NQ;
    if (q_in - q_out >= NQ)
        return 0;
    q_do[k].what = (uint8_t)what;
    q_do[k].a = (uint8_t)a;
    q_do[k].b = (int16_t)b;
    q_do[k].v = (int16_t)v;
    q_in++;
    return 1;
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

static void note(const char *a, const char *b)
{
    put_s(put_s(ui.note, a), b);         /* (39 letters at most) */
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

static void note_n(const char *a, int n)
{
    char t[12];
    put_n(t, n, 0);
    note(a, t);
}

static int lane_id(int k) { return k >= 100 ? OC_ID(ui.lane, k - 100) : k; }
static int on_lane(void) { return PAGE[ui.page].k[0] >= 100 || PAGE[ui.page].whose == P_KICK; }
static int there(int page) { return PAGE[page].whose == P_ALL || (PAGE[page].whose == P_KICK) == (ui.lane == KL_FLOOR); }   /* is it one of the sound in hand's */
static int keys_page(void) { return PAGE[ui.page].k[0] < 0; }
static const char *cut_name(int l) { return K_CUT[oc_cut_of(&core, l)].name; }
/* the same, where a hand asks: the kick is called the kick (lf1m, 2026-12-23: "cant figure out where to like, just tune the sound of the kick") */
static const char *called(int l) { return l ? cut_name(l) : "THE KICK"; }

/* the value as the core has it, or as it will when it has heard the last thing asked of it */
static int val(int id) { return id == ui.asked_id && q_out - ui.asked_q >= 0x80000000u ? ui.asked_v : core.st.v[id]; }

static char *put_value(char *b, int id, int v)
{
    const k_prop *q = oc_prop(&core, id);
    const char *w = oc_word(&core, id, v);
    if (w)
        return put_s(b, w);
    if (q->unit[0] == '1')               /* 16ths */
        return put_s(put_n(b, v, 0), "/16");
    b = put_n(b, v, q->dec);
    if (q->unit[0]) {
        b = put_s(put_s(b, " "), q->unit);
        if (v == 1 && b[-1] == 'S' && b[-2] != 'M')
            *--b = 0;                    /* 1 BAR, 1 LANE, 1 LAP; 1 MS */
    }
    return b;
}

/* what edit e does, as a sentence; will: it has not happened yet */
static void put_edit(char *t, const oc_edit *e, int will)
{
    int l = e->lane, f = k_cut_first(l);
    char *b = t;
    const char *n = cut_name(l);
    switch (e->op) {
    case E_OUT: put_s(put_s(b, n), will ? " STOPS" : " STOPPED"); break;
    case E_IN: if (will) put_s(put_s(put_s(b, "THE "), OC_LANE_NAME[l]), " SOUND STARTS"); else put_s(put_s(b, n), " STARTED"); break;
    case E_TRIM: put_s(put_s(b, n), " PLAYS FEWER HITS"); break;
    case E_BACK: put_s(put_s(b, n), " GETS ITS HITS BACK"); break;
    case E_SOUND: if (will) put_s(put_s(put_s(b, OC_LANE_NAME[l]), " BECOMES "), K_CUT[f + e->arg].name); else put_s(put_s(b, "NOW IT IS "), n); break;
    case E_PHRASE: put_s(put_s(b, n), ": NEW PATTERN"); break;
    case E_TIE: put_s(put_s(put_s(b, n), (e->arg & 3) == T_GAPS ? " FITS AROUND " : (e->arg & 3) == T_WITH ? " HITS WITH " : " HITS AFTER "), OC_LANE_NAME[(e->arg >> 2) % OC_LANES]); break;
    case E_UNTIE: put_s(put_s(b, n), " IS ON ITS OWN AGAIN"); break;
    case E_TURN: put_s(put_s(b, n), " SHIFTS IN TIME"); break;
    case E_SHORT: put_s(put_n(put_s(put_s(b, n), " LOOPS IN "), e->arg, 0), " STEPS"); break;
    case E_LONG: put_s(put_s(b, n), ": FULL LOOP AGAIN"); break;
    case E_HEAD: put_s(put_s(b, "THE WHITE LINE: "), oc_word(&core, G_HEAD, e->arg)); break;
    case E_SWAP:
        if (will) put_s(put_s(put_s(b, n), " OFF, "), OC_LANE_NAME[e->arg % OC_LANES]), put_s(b + len_of(b), " ON");
        else put_s(put_s(put_s(b, cut_name(e->arg % OC_LANES)), " REPLACES "), n);
        break;
    default: put_s(b, "NO CHANGE"); break;
    }
}

/* ------------------------------------------------------------------- hands --- */
static int pages(int s, int *first)      /* how many a button has */
{
    int i, n = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s && there(i) && !n++)
            *first = i;
    return n;
}

static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }   /* signed: a time kept as plat_ms() | 1u can be 1 ms ahead */

static void go(int page)
{
    int by = page < ui.page ? NPAGE - 1 : 1;
    page = (page + NPAGE) % NPAGE;
    while (!there(page))
        page = (page + by) % NPAGE;
    ui.page = page;
    ui.turned = -1;
    ui.save = ui.bare = 0;
    ui.note[0] = 0;
    ui.redraw = 1;
    app_say(SECT[PAGE[ui.page].sect], PAGE[ui.page].name);
}

static void section(int s)               /* its first page; again: its next */
{
    int first = 0, n = pages(s, &first);
    if (ui.full && PAGE[ui.page].sect == s)
        go(ui.page);                     /* it was not on the screen: now it is */
    else if (n == 1 && PAGE[ui.page].sect == s && !ui.save) {   /* (lf1m pressed SEQ fourteen times in a row, 2026-12-23: nothing said there is no more) */
        note(SECT[s], " HAS ONE PAGE.  TURN SELECT FOR MORE");
    } else
        go(PAGE[ui.page].sect == s && !ui.save ? first + (ui.page - first + 1) % n : first);
}

#define STAY_MS 60000                    /* a page stays this long after the last touch: long enough to turn, listen, think */
/* HOME: on another page it goes home at once; on HOME it waits to see whether it is held */
#define HOLD_MS 700
static void home_held(int down)
{
    if (!ui.home_at)
        return;
    if (down && since(ui.home_at) >= HOLD_MS) {
        ui.home_at = 0;
        ui.bare = ui.bare == 2 ? 0 : 2;
        ui.turned = -1;
        note(ui.bare ? "HOLD HOME TO GET THE DIALS BACK" : "HOLD HOME FOR ONLY THE PICTURE", "");
    } else if (!down) {
        ui.home_at = 0;
        if (ui.home_waits == 2)
            go(ui.page);
        else if (ui.home_waits)
            section(S_HOME);
    }
}

/* a lane in hand: does it play, and which key changes that. Said the same whatever brought it here: its key, or ALGO */
static char *lane_words(char *t, const char *name, int l, int plays)
{
    return put_s(put_n(put_s(put_s(t, name), plays ? " PLAYS.  BLACK KEY " : " IS OFF.  BLACK KEY "), l + 1, 0), plays ? ": STOP IT" : ": START IT");
}
static void note_lane(int l, int plays)
{
    lane_words(ui.note, called(l), l, plays);
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

static void lane(int l)                  /* a strip in hand: its own four, if the page has none of its dials */
{
    int first = 0, was = on_lane() || keys_page();
    ui.lane = (l + OC_LANES) % OC_LANES;
    if (!was || !there(ui.page)) {
        pages(S_ENV, &first);
        go(first);
    }
    ui.turned = -1;
    ui.redraw = 1;
    ui.name_at[ui.lane] = plat_ms() | 1u;
    note_lane(ui.lane, (int)(core.st.in >> ui.lane & 1u));
}

static void reel(int k)                  /* 0..8 the factory's, 9..15 one's own */
{
    if (q_in != q_out)
        return;                          /* (loading is one buffer) */
    if (k >= OC_REELS && !(set.used >> (k - OC_REELS) & 1u)) {
        note_n("NOTHING SAVED YET ON WHITE KEY ", k + 1);
        return;
    }
    if (k < OC_REELS)
        oc_reel(&loading, k, core.st.v[G_FULL]);
    else
        unpack(&loading, &set.reel[k - OC_REELS]);
    if (!ask(Q_LOAD, 0, 0, 0))
        return;
    ui.at = k;
    if (k < OC_REELS)
        note(OC_REEL[k], "");
    else
        note_n("YOURS, WHITE KEY ", k + 1);
}

static void keep_on(int k)
{
    if (k < OC_REELS) {
        note("THAT ONE IS BUILT IN.  SAVE AGAIN: LOAD IT", "");
        return;
    }
    if (ui.keep_on || !ask(Q_KEEP, 0, 0, 0))
        return;
    ui.keep_on = k;                      /* (0 is a factory reel: never kept on) */
}

static void keep(void)                   /* the copy is whole: into the flash with it */
{
    int k = ui.keep_on;
    kept = 0;
    ui.keep_on = 0;
    pack(&set.reel[k - OC_REELS], &keeping);
    set.used |= (uint16_t)(1u << (k - OC_REELS));
    set.at = (int16_t)k;
    ui.at = k;
    ui.save = 0;
    note_n(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "SAVED ON WHITE KEY " : "NOT SAVED: WHITE KEY ", k + 1);
}

static void button(int b)
{
    int k;
    for (k = 1; k < NSECT; k++)
        if (SECT_BTN[k] == b) {
            section(k);
            return;
        }
    ui.redraw = 1;
    switch (b) {
    case B_HOME:
        ui.home_at = plat_ms() | 1u;
        ui.home_waits = PAGE[ui.page].sect == S_HOME ? ui.full ? 2 : 1 : 0;
        if (!ui.home_waits)
            section(S_HOME);
        break;
    case B_PLAY:
        ask(Q_STOP, !core.stopped, 0, 0);
        note(core.stopped ? "PLAYING" : "STOPPED.  PRESS PLAY TO START", "");
        break;
    case B_REC:
        ask(Q_EDITOR, !core.ed_on, 0, 0);
        note(core.ed_on ? "AUTO CHANGES OFF.  REC TURNS THEM ON" : "AUTO CHANGES ON.  REC TURNS THEM OFF", "");
        break;
    case B_SAVE:
        ui.save = (ui.save + 1) % 3;     /* 1: a white key keeps. 2: it loads. (Loading came first, and SAVE and a key lost what was there: lf1m, 2026-12-23, on SMEAR) */
        ui.note[0] = 0;                  /* which of the two it is has to be readable at once */
        ui.bare = 0;
        break;
    case B_OCTDN:
        note(core.undo_n ? "THE LAST CHANGE IS UNDONE" : "NOTHING TO UNDO", "");
        ask(Q_UNDO, 0, 0, 0);
        break;
    case B_OCTUP:
        note("A CHANGE, ON THE NEXT BEAT", "");
        ask(Q_NOW, 0, 0, 0);
        break;
    default: break;
    }
}

/* one click: units where they are few, else a hundredth of the way, finer low down where the unit is a ratio */
static int step_of(int id, int v)
{
    int lo = oc_range(&core, id, 0), hi = oc_range(&core, id, 1), all = hi - lo, s;
    char u = oc_prop(&core, id)->unit[0];
    if (all <= 130)
        return 1;
    if (id == OC_ID(KL_FLOOR, L_V + KK_REST))
        return 5;                        /* half a Hz, a fifth of a semitone: fine enough to tune by, and heard */
    if (u == 'H' || u == 'M') {
        s = (v < 0 ? -v : v) / 24;
        return s < 1 ? 1 : s;
    }
    s = all / 100;
    return s < 1 ? 1 : s;
}

/* e clicks as steps: a slow hand gets one for one, a fast one up to its whole range in 36 clicks (sketches/gnomon/app.c) */
static int32_t quick(int id, int32_t e)
{
    uint32_t now = plat_ms(), dt = now - ui.spun_at;
    int32_t v, all = 0, n;
    float most, x;
    if (ui.spun != id || dt > 120u || (float)e * ui.speed < 0.0f)
        ui.speed = ui.owed = 0.0f;
    else
        ui.speed += 0.5f * ((float)e * 1000.0f / (float)(dt < 8u ? 8u : dt) - ui.speed);
    ui.spun = id;
    ui.spun_at = now;
    for (v = oc_range(&core, id, 0); v < oc_range(&core, id, 1) && all < 1000; all++)
        v += step_of(id, v);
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

/* A dial that cannot be heard, because of another one, turns that one on and says so. (lf1m, 2026-12-23: "a large amount of knobs that
 * don't have any noitcable impact on things".) Returns 1 if there was one */
static int also(int id, int v, const char *say)
{
    if (!ask(Q_SET, 0, id, v))
        return 0;
    put_s(ui.woke, say);
    app_say(ui.woke, "");
    return 1;
}

static int wake_lane(int l, int id)      /* the lane itself: is it in, and up, and struck at all */
{
    const int16_t *v = &core.st.v[OC_ID(l, 0)];
    if (!(core.st.in >> l & 1u)) {
        if (!ask(Q_IN, l, 0, 0))
            return 0;
        put_s(put_s(ui.woke, cut_name(l)), " WAS SILENT: IT PLAYS NOW");
        app_say(ui.woke, "");
        return 1;
    }
    if (v[L_LEVEL] < 10 && id != OC_ID(l, L_LEVEL))
        return also(OC_ID(l, L_LEVEL), 100, "ITS LEVEL WAS AT 0: UP NOW");
    if (v[L_HITS] < -90 && id != OC_ID(l, L_HITS) && id != OC_ID(l, L_LEVEL))
        return also(OC_ID(l, L_HITS), 0, "ITS HITS WERE GONE: THEY ARE BACK");
    return 0;
}

static int wake(int id)
{
    static const struct { uint8_t voice, prop, needs, to; const char *say; } NEEDS[] = {
        { KV_PING, KP_RATIO, KP_METAL, 70, "METAL WAS AT 0: IT IS UP NOW" },
        { KV_GRAIN, KG_AT, KG_BODY, 90, "BODY WAS AT 0: IT IS UP NOW" },
    };
    /* the dial of each voice that is heard best as it moves: from 1, in KV_ order */
    static const uint8_t PLAIN[KV_N] = { 5, 3, 2, 4, 2, 1, 2, 2, 4, 6, 4, 1, 3, 1 };
    const int16_t *g = core.st.v, *v;
    int l = (id - G_N) / L_N, p = (id - G_N) % L_N;
    uint32_t i;
    if (id < G_N) {
        if (id >= G_MBARS && id <= G_APART && !g[G_MOVE] && !g[G_MOVE + 1] && !g[G_MOVE + 2] && !g[G_MOVE + 3])
            return also(G_MOVE + 2, 60, "NONE OF THEM MOVED: SINK DOES NOW");
        if ((id == G_ETIME || id == G_AGAIN || id == G_ETONE) && g[G_ECHO] < 90)
            return also(G_ECHO, 120, "THE ECHO WAS LOW: IT IS UP NOW");
        if ((id == G_RTIME || id == G_RTONE) && g[G_ROOM] < 100)
            return also(G_ROOM, 140, "THE ROOM WAS LOW: IT IS UP NOW");
        if ((id >= G_ECHO && id <= G_RTONE) && g[G_FAR] < -60)
            return also(G_FAR, 0, "FAR WAS AT DRY: IT IS BACK IN THE MIDDLE");
        if (id == G_REPT && g[G_STUT] < 30)
            return also(G_STUT, 60, "STUTTER WAS OFF: IT IS ON NOW");
        if (id >= X_FIRST) {
            if (wake_lane(KL_FLOOR, id))
                return 1;
            if ((id == X_CLICKMS || id == X_GLUE) && !g[OC_ID(KL_FLOOR, L_V + KK_CLICK)])
                return also(OC_ID(KL_FLOOR, L_V + KK_CLICK), 60, "ITS CLICK WAS AT 0: IT IS UP NOW");
            if (id == X_SHUT && g[OC_ID(KL_FLOOR, L_V + KK_DRIVE)] < 12)
                return also(OC_ID(KL_FLOOR, L_V + KK_DRIVE), 40, "NOTHING TO SHUT IN: DRIVE IS UP NOW");
            if (id >= X_RTONE && !g[X_RUMBLE])
                return also(X_RUMBLE, 60, "RUMBLE WAS AT 0: IT IS UP NOW");
        }
        if (id == G_BEND && g[G_HEAD] == H_STRAIGHT)
            return also(G_HEAD, H_SLANT, "SHAPE WAS STRAIGHT: IT IS SLANT NOW");
        return 0;
    }
    v = &g[OC_ID(l, 0)];
    if (wake_lane(l, id))
        return 1;
    if (p == L_SEND && g[G_ECHO] < 20)
        return also(G_ECHO, 90, "THE ECHO WAS LOW: IT IS UP NOW");
    if (p == L_ROOM && g[G_ROOM] < 20)
        return also(G_ROOM, 140, "THE ROOM WAS LOW: IT IS UP NOW");
    if ((p == L_SEND || p == L_ROOM) && g[G_FAR] < -60)
        return also(G_FAR, 0, "FAR WAS AT DRY: IT IS BACK IN THE MIDDLE");
    if (p == L_TO && v[L_TIE] == T_FREE && !v[L_OPENS] && l && !oc_is_long(oc_cut_of(&core, l)))
        return also(OC_ID(l, L_TIE), T_WITH, "IT FOLLOWED NOBODY: IT DOES NOW");
    if (p == L_DAT && !v[L_DEPTH])
        return also(OC_ID(l, L_DEPTH), 50, "HOW FAR WAS AT 0: IT IS UP NOW");
    if (p >= L_DEPTH && p <= L_DSHAPE && !v[L_DAT])
        return also(OC_ID(l, L_DAT), PLAIN[K_CUT[oc_cut_of(&core, l)].voice], "NOTHING DRIFTED: SOMETHING DOES NOW");
    if ((p == L_DBARS || p == L_DSHAPE) && !v[L_DEPTH])
        return also(OC_ID(l, L_DEPTH), 50, "HOW FAR WAS AT 0: IT IS UP NOW");
    if (p >= L_V)
        for (i = 0; i < sizeof NEEDS / sizeof NEEDS[0]; i++)
            if (NEEDS[i].voice == K_CUT[oc_cut_of(&core, l)].voice && NEEDS[i].prop == p - L_V && v[L_V + NEEDS[i].needs] < 20)
                return also(OC_ID(l, L_V + NEEDS[i].needs), NEEDS[i].to, NEEDS[i].say);
    return 0;
}

/* One at a time, and only once what was asked for last is done, so that it looks at things as they are: from turn(), then every frame */
static void waking(int id)
{
    if (!ui.wakes || q_in != q_out)
        return;
    if (wake(id))
        ui.wakes--, ui.edge = 0, ui.redraw = 1;
    else
        ui.wakes = 0;
}

static void turn(int k, int32_t e)
{
    int id = PAGE[ui.page].k[k], v, lo, hi, was, i, up;
    char t[48], u[32];
    if (ui.save) {                       /* its dials are not on the screen: back to them first */
        ui.save = 0;
        ui.redraw = 1;
        return;
    }
    if (id < 0) {
        note(keys_page() ? "NO DIALS HERE.  TURN SELECT FOR MORE PAGES" : "NOTHING ON THIS KNOB HERE", "");
        return;
    }
    id = lane_id(id);
    if (id != ui.spun || since(ui.spun_at) > 150 || since(ui.mid_at) > 250)
        ui.mid = 0;
    was = v = val(id);
    lo = oc_range(&core, id, 0);
    hi = oc_range(&core, id, 1);
    e = quick(id, e);
    up = e > 0;
    for (i = up ? e : -e; i > 0; i--)
        v += up ? step_of(id, v) : -step_of(id, v);
    v = v < lo ? lo : v > hi ? hi : v;
    if (ui.mid && id == ui.spun && !was)
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (lo < 0 && ((v <= 0 && was > 0) || (v >= 0 && was < 0)))
        v = 0, ui.mid = 1, ui.mid_at = plat_ms();   /* a quarter of a second at most: a longer stop feels like a dead knob */
    ui.save = 0;
    if (ui.turned != id)
        ui.woke[0] = 0;
    ui.edge = (int8_t)(v == was ? up ? 1 : -1 : 0);
    ui.wakes = 6;                        /* more than any dial needs: its lane, LEVEL, HITS, the ROOM and FAR are five */
    waking(id);
    ui.turned = id;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (ui.bare == 1)
        ui.bare = 0;
    if (v == was || !ask(Q_SET, 0, id, v))
        return;
    ui.asked_id = id;
    ui.asked_v = v;
    ui.asked_q = q_in;
    put_value(u, id, v);
    app_say(put_s(t, oc_prop(&core, id)->label) - 0 ? t : "", u);
}

/* ---------------------------------------------------- what every key does ---
 * lf1m, 2026-12-23: "can we update the ui of the synth keys to show wahts what". One table of words for both places: the page THE KEYS on
 * the FM-1's own screen (draw_keys), and the keys as the emulator's page draws them (web_labels, sketches/common/web/emu/app.js) */
static const char *const HOLD_KEY[5] = { "STUTTER", "FASTER", "REVERSE", "SOLO", "GROOVE" };   /* the black keys 7 to 10, while they are held, and 11, which is pressed */
#define K_GROOVE 10
static const uint8_t HELD_IS[4] = { MV_EIGHTH, MV_SIXTEENTH, MV_BACK, MV_ONLY };
static const uint8_t BTN_AT[14] = { B_HOME, B_SEL, B_ENV, B_SEQ, B_ARP, B_LFO, B_FX, B_GLO, B_EDIT, B_REC, B_OCTDN, B_OCTUP, B_SAVE, B_PLAY };
static const char *const BTN_IS[14] = { "HOME", "SEL", "ENV", "SEQ", "ARP", "LFO", "FX", "GLO", "EDIT", "REC", "OCT-", "OCT+", "SAVE", "PLAY" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "BIG FOUR", "PICK", "TUNE", "LOOP", "FOLLOW", "DRIFT", "ECHO", "TEMPO", "AUTO", "", "UNDO", "CHANGE", "OR LOAD", "STOP" };
    return BTN_AT[i] == B_REC ? (core.ed_on ? "AUTO: ON" : "AUTO: OFF") : BTN_AT[i] == B_PLAY && core.stopped ? "START" : SAYS[i];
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
    int i;
    for (i = 0; i < 16; i++) {
        int hit = ui.tape[ui.lane][i].c == 1, full = i < OC_REELS || (set.used >> (i - OC_REELS) & 1u);
        b = put_who(b, 'w', i, ui.save ? i == ui.at ? 2 : full : hit);
        if (!ui.save)
            b = put_s(put_n(b, i + 1, 0), hit ? "|HIT" : "|-");
        else if (i < OC_REELS)
            b = put_split(b, ui.save == 2 ? OC_REEL[i] : "-");
        else
            b = put_s(b, ui.save == 1 ? "SAVE|HERE" : full ? "LOAD|YOURS" : "EMPTY");
        *b++ = '\n';
    }
    for (i = 0; i < 11; i++) {
        b = put_who(b, 'k', i, i < OC_LANES ? i == ui.lane && (on_lane() || keys_page()) ? 2 : (int)(core.st.in >> i & 1u) : i == K_GROOVE ? oc_grooves(&core) : 1);
        b = i < OC_LANES ? put_s(put_split(b, i ? cut_name(i) : "KICK"), core.st.in >> i & 1u ? "|ON" : "|OFF") : i == K_GROOVE ? put_s(b, oc_grooves(&core) ? "GROOVE|ON" : "GROOVE|OFF") : put_s(put_s(b, "HOLD|"), HOLD_KEY[i - OC_LANES]);
        *b++ = '\n';
    }
    for (i = 0; i < 13; i++)             /* (PLAY STOP says so itself) */
        b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "PAGE\n");
    b = put_s(put_who(b, 'e', EN_ALGO, 1), "SOUND\n");
    b = put_s(put_who(b, 'e', EN_PRESET, 1), "REEL\n");
    for (i = 0; i < 4; i++) {
        int id = PAGE[ui.page].k[i];
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id >= 0 && !ui.save) {
            id = lane_id(id);
            b = put_value(put_s(put_s(b, oc_prop(&core, id)->label), ": "), id, val(id));
        }
        *b++ = '\n';
    }
    *b = 0;
    return all;
}
#endif

static void lights(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t lit = 0, keys = 0, dim = 0;
    int k;
    if (core.stopped ? plat_ms() / 400u & 1u : shown_step >= 0 && shown_step % 4 == 0)
        lit |= 1u << B_PLAY;
    if (core.ed_on)
        lit |= 1u << B_REC;
    lit |= 1u << (ui.save ? B_SAVE : SECT_BTN[PAGE[ui.page].sect]);
    for (k = 0; k < 16; k++)
        if (ui.save) {
            if (k == ui.at)
                keys |= 1u << WHITE[k];
            else if (ui.save == 1 ? k >= OC_REELS : k < OC_REELS || (set.used >> (k - OC_REELS) & 1u))
                dim |= 1u << WHITE[k];
        } else if ((int)(core.lane[ui.lane].at & 15u) == k && !core.stopped)
            keys |= 1u << WHITE[k];
        else if (ui.tape[ui.lane][k].c == 1)
            dim |= 1u << WHITE[k];
    for (k = 0; k < OC_LANES; k++) {     /* a lane's key flickers with its sound; the one in hand is there anyway */
        if (core.lane[k].lev > 0.25f || (k == ui.lane && plat_ms() / 250u & 1u))
            keys |= 1u << BLACK[k];
        else if (core.st.in >> k & 1u || k == ui.lane)
            dim |= 1u << BLACK[k];
    }
    for (k = 6; k < 11; k++) {
        if (k == K_GROOVE ? oc_grooves(&core) : (int)(core.mv & HELD_IS[k - 6]))
            keys |= 1u << BLACK[k];
        else
            dim |= 1u << BLACK[k];
    }
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    static const char *const MOVE[4] = { "HELD: STUTTER", "HELD: STUTTER, TWICE AS FAST", "HELD: BACKWARDS", "HELD: ONLY THIS AND THE KICK" };
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, mv = 0;
    int32_t e;
    int k, any = 0;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u) {
            button(k);
            any = 1;
        }
    home_held((int)(btn >> B_HOME & 1u));
    for (k = 0; k < 16; k++)
        if (down >> WHITE[k] & 1u) {
            if (ui.save == 1)
                keep_on(k);
            else if (ui.save)
                reel(k);
            else {
                ask(Q_STEP, ui.lane, k, 0);
                put_s(put_n(put_s(put_s(ui.note, called(ui.lane)), ": STEP "), k + 1, 0), ui.tape[ui.lane][k].c == 1 ? " OFF" : " ON");
                ui.note_at = plat_ms();
                ui.redraw = 1;
                app_say(ui.note, "");
            }
            any = 1;
        }
    for (k = 0; k < OC_LANES; k++)
        if (down >> BLACK[k] & 1u) {
            if (k == ui.lane && !ui.full && !ui.save && (on_lane() || keys_page())) {   /* (only where it can be seen to be the one in hand) */
                int in = (int)(core.st.in >> k & 1u);
                ask(in ? Q_OUT : Q_IN, k, 0, 0);
                note_lane(k, !in);
            } else
                lane(k);
            any = 1;
        }
    if (down >> BLACK[K_GROOVE] & 1u) {
        ask(Q_GROOVE, !oc_grooves(&core), 0, 0);
        note(oc_grooves(&core) ? "THE REST COMES BACK, ONE AT A TIME" : "DOWN TO KICK, SUB, RUMBLE AND CLICKS", "");
        any = 1;
    }
    for (k = 6; k < K_GROOVE; k++) {
        if (keys >> BLACK[k] & 1u)
            mv |= HELD_IS[k - 6];
        if (down >> BLACK[k] & 1u) {
            note(MOVE[k - 6], "");
            any = 1;
        }
    }
    if (mv != ui.mv && ask(Q_MOVE, (int)mv, ui.lane, 0))
        ui.mv = mv;
    if ((e = plat_enc(EN_SELECT)) != 0) {
        go(ui.page + (e > 0 ? 1 : -1));
        any = 1;
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        lane(ui.lane + (e > 0 ? 1 : -1));
        any = 1;
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        k = ui.at;
        do
            k = (k + (e > 0 ? 1 : OC_REELS + OWN - 1)) % (OC_REELS + OWN);
        while (k >= OC_REELS && !(set.used >> (k - OC_REELS) & 1u));
        reel(k);
        any = 1;
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            turn(k, e);
            any = 1;
        }
    if (any) {
        ui.touched_at = plat_ms();
        if (ui.bare == 1) {
            ui.bare = 0;
            ui.redraw = 1;
        }
    }
    lights();
}

void app_input_only(void) { input(); }

/* ---------------------------------------------------------------- the tape --- */
#define CW 15                            /* a 16th is so wide */
static uint32_t dice(void) { return (ui.nz = ui.nz * 1664525u + 1013904223u) >> 8; }

static void scrap_new(int l, int col, int32_t y, int up)
{
    int i, k = -1;
    for (i = 0; i < NSCRAP; i++)
        if (!ui.scrap[i].on || (ui.scrap[i].on == 2 && k < 0)) {
            k = i;
            if (!ui.scrap[i].on)
                break;
        }
    if (k < 0 || up)
        return;
    ui.scrap[k].on = 1;
    ui.scrap[k].lane = (uint8_t)l;
    ui.scrap[k].x = (int16_t)(16 * (CW * col + 3 + (int32_t)(dice() % 6u)));
    ui.scrap[k].y = (int16_t)(16 * y);
    ui.scrap[k].vx = (int16_t)((int32_t)(dice() % 25u) - 12);
    ui.scrap[k].vy = (int16_t)(-(int32_t)(dice() % 30u));
    ui.scrap[k].w = (uint8_t)(3 + dice() % 6u);
    ui.scrap[k].h = (uint8_t)(2 + dice() % 3u);
}

/* what is written on the tape now; what was there a moment ago and is not falls off */
static void read_tape(void)
{
    int l, i;
    k_read_t o;
    for (l = 0; l < OC_LANES; l++) {
        int here = core.st.in >> l & 1u || core.lane[l].here > 0.0f, gone = 0;
        for (i = 0; i < 16; i++) {
            int s = oc_shows(&core, l, i, &o);
            if (!here)
                s = 0;
            if (ui.tape[l][i].c == 1 && s != 1 && (s == 2 || !here) && gone < 8) {
                scrap_new(l, i, ui.midy[l], 0);
                gone++;
            }
            if (s == 1 && ui.tape[l][i].c != 1) {   /* it is back: a scrap of its lane goes up again */
                int k;
                for (k = 0; k < NSCRAP; k++)
                    if (ui.scrap[k].on == 2 && ui.scrap[k].lane == l) {
                        ui.scrap[k].on = 3;
                        ui.scrap[k].vx = (int16_t)((CW * i + 5) * 16);   /* where to */
                        ui.scrap[k].vy = (int16_t)((ui.midy[l]) * 16);
                        break;
                    }
            }
            ui.tape[l][i].c = (uint8_t)s;
            ui.tape[l][i].hold = o.hold;
            ui.tape[l][i].soft = o.c == 'o' ? 0 : o.c == 'X' ? 2 : 1;
        }
    }
}

static uint16_t shade(const k_cut *k, float a) { return RGB((int)((float)k->r * a), (int)((float)k->g * a), (int)((float)k->b * a)); }

static uint16_t strip(const k_cut *k, float a)   /* the ground, with so much of a cut's colour over it */
{
    return RGB((int)(34.0f + a * ((float)k->r - 34.0f)), (int)(26.0f + a * ((float)k->g - 26.0f)), (int)(22.0f + a * ((float)k->b - 22.0f)));
}

/* the strips, the head through them, the scraps under them. What plays shares the height, what is out keeps a sliver, so the less
 * there is the bigger it stands; big: the lane in hand has so much of it whatever plays */
static void draw_tape(int32_t top, int32_t hh, int32_t big, int32_t foot)
{
    uint32_t t = plat_ms(), g16 = core.g16;
    int32_t y, l, i, x, px = -1;
    float phase = 1.0f - core.next / core.step_n, lid = p_clamp(1.0f - 0.45f * k_abs(0.01f * (float)core.st.v[G_FILT] + core.mac[2]), 0.45f, 1.0f), push = core.duck;
    int32_t hx[OC_LANES], yt[OC_LANES + 1], room = hh, high = 0;
    float share = 0.0f, up;
    phase = p_clamp(phase, 0.0f, 1.0f);
    if (g16 != ui.tape_g16 || ui.redraw) {
        read_tape();
        ui.tape_g16 = g16;
    }
    for (i = 0; i < 60; i++)
        high = ui.pile[i] > high ? ui.pile[i] : high;
    room = hh - (high && hh > 150 ? high + 3 : 0);
    for (l = 0; l < OC_LANES; l++)
        if (!(big && l == ui.lane))
            share += 0.10f + p_sqrt(core.lane[l].here);
    for (l = 0; l < OC_LANES; l++) {
        up = big && l == ui.lane ? (float)big : (float)(room - big) * (0.10f + p_sqrt(core.lane[l].here)) / share;
        ui.tall[l] += (up - ui.tall[l]) * (ui.tall[l] < 1.0f ? 1.0f : 0.14f);
    }
    up = 0.0f;
    for (l = OC_LANES - 1; l >= 0; l--) {
        yt[l] = (int32_t)up;
        up += ui.tall[l];
    }
    cv_begin(240, (uint32_t)hh, GROUND);
    for (l = OC_LANES - 1; l >= 0; l--) {
        const oc_lane *q = &core.lane[l];
        const k_cut *k = &K_CUT[oc_cut_of(&core, l)];
        int32_t h = (l ? yt[l - 1] : room) - yt[l], dy = l ? (int32_t)(0.03f * (float)core.st.v[OC_ID(l, L_PUSH)] * push) : 0;
        float here = q->here, lev = p_clamp(q->lev, 0.0f, 1.0f), dim = (0.35f + 0.65f * here) * (l ? lid : 1.0f);
        int in = here > 0.0f || (core.st.in >> l & 1u);
        k_cell c;
        y = yt[l];
        ui.midy[l] = (int16_t)(y + h / 2);
        cv_rect(0, y, 240, h - 1, strip(k, in ? (0.05f + 0.30f * lev * lev) * dim : 0.0f));   /* the whole strip glows as loud as it is */
        c.y = y + 2 + dy;
        c.h = h - 5 < 3 ? 3 : h - 5;
        c.r = k->r;
        c.g = k->g;
        c.b = k->b;
        c.dim = dim;
        c.ms = t;
        for (i = 0; i < 16; i++) {
            int s = ui.tape[l][i].c;
            float lit = core.lane[l].glow[i];
            if (!in || !s)
                continue;
            c.x = CW * i;
            c.w = CW;
            if (s == 2) {                /* trimmed away: the place it was in */
                cv_rect(c.x + 6, y + h - 5, 3, 1, shade(k, 0.45f * dim));
                continue;
            }
            if (ui.tape[l][i].hold > 1) {
                int n = ui.tape[l][i].hold;
                n = n > 16 - i ? 16 - i : n;
                c.w = CW * n;
            }
            c.lit = p_clamp(lit * 1.25f, 0.0f, 1.0f);
            c.weight = 0.5f * (float)ui.tape[l][i].soft;
            c.seed = (uint32_t)(l * 16 + i) + (q->swaps << 8);
            /* what goes into the echo is seen again, further on */
            if (core.st.v[OC_ID(l, L_SEND)] > 15 && c.lit > 0.05f && c.w == CW) {
                float e = 0.00009f * (float)core.st.v[OC_ID(l, L_SEND)] * (float)core.st.v[G_ECHO] * c.lit;
                x = CW * ((i + core.st.v[G_ETIME]) & 15);
                if (e > 0.12f)
                    cv_rect(x + 4, c.y + 1, CW - 8, c.h - 2, shade(k, p_clamp(0.10f + 0.45f * e, 0.0f, 0.45f)));
            }
            k_look(k->look, &c);
        }
        if (l == ui.lane && foot) {      /* which one is in hand */
            cv_rect(0, y, 2, h - 1, CREAM);
            cv_rect(238, y, 2, h - 1, CREAM);
        }
        if (ui.name_at[l] && since(ui.name_at[l]) < 4000 && in) {
            x = text_w(&FONT_T, k->name);
            cv_rect(4, y + 1, x + 5, 12, GROUND);
            cv_text(6, y + 1, &FONT_T, k->name, CREAM);
            if (h > 27 && hh > 150) {
                cv_rect(4, y + 13, text_w(&FONT_T, k->from) + 5, 12, GROUND);
                cv_text(6, y + 13, &FONT_T, k->from, SAND);
            }
        }
        x = (int32_t)(((float)(q->at & 15u) + phase - (q->late < 1.0f ? q->late : 0.0f)) * (float)CW);
        hx[l] = x < 0 ? x + 240 : x > 239 ? x - 240 : x;
    }
    for (l = OC_LANES - 1; l >= 0; l--) {   /* the head: a line through all of them, broken where it goes round */
        int32_t h = (l ? yt[l - 1] : room) - yt[l];
        cv_rect(hx[l], yt[l], 2, h, CREAM);
        if (px >= 0 && (px - hx[l] < 120 && hx[l] - px < 120)) {
            int32_t yy = yt[l], a = px < hx[l] ? px : hx[l], b = px < hx[l] ? hx[l] : px;
            cv_rect(a, yy, b - a + 2, 1, CREAM);
        }
        px = hx[l];
    }
    /* the scraps */
    for (i = 0; i < 60; i++)
        ui.pile[i] = 0;
    for (i = 0; i < NSCRAP; i++) {
        scrap_t *s = &ui.scrap[i];
        const k_cut *k;
        int32_t fl = hh - 1, col, sx, sy;
        if (!s->on)
            continue;
        k = &K_CUT[oc_cut_of(&core, s->lane)];
        col = (s->x >> 4) / 4;
        col = col < 0 ? 0 : col > 58 ? 58 : col;
        if (s->on == 1) {
            s->vy = (int16_t)(s->vy + 7);
            s->x = (int16_t)(s->x + s->vx);
            s->y = (int16_t)(s->y + s->vy);
            if (s->x < 16 || s->x > 16 * 230) {
                s->vx = (int16_t)-s->vx;
                s->x = (int16_t)(s->x < 16 ? 16 : 16 * 230);
            }
            if ((s->y >> 4) + s->h >= fl - ui.pile[col]) {
                s->on = 2;
                s->vx = s->vy = 0;
            }
        } else if (s->on == 3) {
            s->x = (int16_t)(s->x + (s->vx - s->x) / 5);
            s->y = (int16_t)(s->y + (s->vy - s->y) / 5);
            if (s->vy - s->y > -40 && s->vy - s->y < 40)
                s->on = 0;
        }
        sx = s->x >> 4;
        sy = s->y >> 4;
        if (s->on == 2) {
            sy = fl - ui.pile[col] - s->h;
            s->y = (int16_t)(sy * 16);
            if (ui.pile[col] < 34) {
                ui.pile[col] = (uint8_t)(ui.pile[col] + s->h + 1);
                ui.pile[col + 1] = ui.pile[col];
            }
        }
        cv_rect(sx, sy, s->w, s->h, shade(k, s->on == 2 ? 0.55f : 1.0f));
    }
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------- what is going on --- */
static void put_next(char *t)            /* "IN 3 BARS: DRIP GOES OUT" */
{
    int left = (int)(core.ed_bar - (core.g16 >> 4));
    char *b = t;
    if (!core.stopped && core.gr == GR_STAY && (left > 3 || core.will.op == E_NONE)) {
        put_s(t, "THE GROOVE.  BLACK KEY 11: BUILD IT UP");
        return;
    }
    if (!core.ed_on && !core.gr) {
        put_s(t, "AUTO CHANGES OFF.  REC TURNS THEM ON");
        return;
    }
    if (core.stopped || core.will.op == E_NONE) {
        put_s(t, core.stopped ? "STOPPED.  PRESS PLAY TO START" : "NO CHANGE PLANNED YET");
        return;
    }
    left = left < 1 ? 1 : left;
    b = put_s(put_n(put_s(b, "IN "), left, 0), left == 1 ? " BAR: " : " BARS: ");
    put_edit(b, &core.will, 1);
}

static void draw_foot(void)              /* one line under the whole tape */
{
    char t[64];
    cv_begin(240, 16, GROUND);
    if (ui.turned >= 0) {
        put_value(put_s(put_s(t, oc_prop(&core, ui.turned)->label), "  "), ui.turned, val(ui.turned));
        cv_text(X0, 1, &FONT_XS, t, CREAM);
    } else if (ui.note[0])
        cv_text(X0, 1, &FONT_XS, ui.note, CREAM);
    else {
        static const char *const HINT[5] = { "TURN SELECT TO SEE EVERY PAGE", "BLACK KEYS 1 TO 6: PICK A SOUND", "TUNE THE KICK: BLACK KEY 1, ENV, K2", "BLACK KEY 11: DOWN TO THE GROOVE", "PRESS HOME FOR THE FOUR BIG DIALS" };
        uint32_t s = plat_ms() / 4000u;
        put_next(t);
        if (!ui.touched_at && s & 1u)    /* until somebody has touched it: where to begin, every other line */
            put_s(t, HINT[(s >> 1) % 5u]);
        cv_text(X0, 1, &FONT_XS, t, core.ed_on ? CREAM : SAND);
    }
    cv_blit(0, 224);
}

/* ------------------------------------------------------------------ values --- */
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 134
#define Y_DIAL 180

static void where_words(char *t, int page)   /* the second line: which page of how many, what the same button gives next */
{
    const page_t *g = &PAGE[page];
    int first = 0, n = pages(g->sect, &first), pg = page - first;
    if (n > 1)
        put_s(put_s(put_s(put_s(put_n(put_s(put_n(put_s(t, "PAGE "), pg + 1, 0), " OF "), n, 0), ".  PRESS "), SECT[g->sect]), ": "), PAGE[first + (pg + 1) % n].name);
    else
        put_s(t, "TURN SELECT FOR MORE PAGES");
    if (g->sect == S_GLO && plat_cpu_pct())   /* how busy the chip is: nobody has measured it on a real one yet */
        put_s(put_n(put_s(t, "TURN SELECT FOR MORE.  CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
}

static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    const char *btn = ui.save ? "SAVE" : SECT[g->sect];
    int32_t x;
    cv_begin(240, Y_PIC, GROUND);
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, 1, x, 15, CREAM);
    cv_text(X0 + 4, 1, &FONT_XS, btn, GROUND);
    cv_text(X0 + x + 7, 0, &FONT_B, ui.save == 2 ? "LOAD A REEL" : ui.save ? "SAVE THIS ONE" : g->name, CREAM);
    if (!ui.save && on_lane()) {         /* whose dials these are */
        const k_cut *k = &K_CUT[oc_cut_of(&core, ui.lane)];
        char who[24];
        put_s(put_s(who, ui.lane ? "" : "KICK: "), k->name);
        x = 232 - text_w(&FONT_XS, who);
        cv_text(x, 2, &FONT_XS, who, CREAM);
        cv_rect(x - 10, 5, 6, 8, shade(k, 1.0f));
    }
    if (ui.save)
        put_s(t, ui.save == 2 ? "PRESS A WHITE KEY.  SAVE: CANCEL" : "WHITE KEY 10 TO 16.  SAVE AGAIN: LOAD ONE");
    else
        where_words(t, ui.page);
    if (ui.note[0])
        cv_text(X0, Y_WHERE + 1, &FONT_XS, ui.note, CREAM);
    else
        cv_text(X0, Y_WHERE + 1, &FONT_XS, t, SAND);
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

/* why turning it is not heard, or not yet. Or NULL */
static const char *quiet(int id)
{
    int l = (id - G_N) / L_N, p = (id - G_N) % L_N, i, some = 0, k, voice;
    const char *g;
    if (core.stopped)
        return "STOPPED.  PRESS PLAY TO HEAR IT";
    if (id <= G_FAR && core.st.v[G_MOVE + id])
        return "YOURS FOR FOUR BARS, THEN IT WANDERS ON";
    if (id == G_MSHAPE && core.st.v[id] == D_CUTS && !core.ed_on)
        return "AUTO CHANGES ARE OFF.  REC: ON";
    if (id >= G_OFTEN && id <= G_NERVE && !core.ed_on)
        return "AUTO CHANGES ARE OFF.  REC: ON";
    if (id == G_OFTEN || id == G_NERVE || id == G_FULL)
        return "HEARD AT THE NEXT CHANGE.  OCT+: NOW";
    if (id >= X_RUMBLE && id <= X_RBACK && oc_low_rumbles(&core))
        return "LOW RUMBLES ALREADY.  BLACK 2, TWICE: STOP";
    if (id < G_N)
        return 0;
    k = oc_cut_of(&core, l);
    voice = K_CUT[k].voice;
    g = K_PHRASE[oc_phrase_of(&core, l)].grid;
    if (oc_is_long(k) && (p == L_HITS || p == L_TIE || p == L_TO))
        return "ONE LONG SOUND: IT HAS NO HITS FOR THIS";
    if (!l && (p == L_TIE || p == L_TO || p == L_OPENS))
        return "THE KICK FOLLOWS NOBODY";
    if (p == L_OPENS && (voice == KV_PING || voice == KV_HUM))
        return "THIS SOUND HAS NO FILTER TO OPEN";
    if (voice == KV_STRINGS && (p == L_V + KS_SWELL || p == L_V + KS_FADE) && g[0] == 'x' && g[15] == '-')
        return "HEARD WHEN THIS SOUND NEXT STARTS";
    if ((voice == KV_RUBBER && (p == L_V + KR_SLIDE || p == L_V + KR_ACCENT)) || (voice == KV_BASS && p == L_V + KB_SLIDE)) {
        for (i = 0; g[i] && i < 32; i++)
            some |= g[i] == (p == L_V + KR_ACCENT && voice == KV_RUBBER ? 'X' : '~');
        if (!some)
            return p == L_V + KR_ACCENT && voice == KV_RUBBER ? "NO LOUD HITS IN THIS PATTERN" : "NO SLIDES HERE.  TRY PATTERN STRETCHED";
    }
    return 0;
}

static void draw_line(void)
{
    char t[72];
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (ui.save) {
        if (ui.at < OC_REELS)
            put_s(put_s(t, "PLAYING: "), OC_REEL[ui.at]);
        else
            put_n(put_s(t, "PLAYING: YOURS, WHITE KEY "), ui.at + 1, 0);
        cv_text(X0, 2, &FONT_XS, t, CREAM);
        cv_text(X0, 19, &FONT_XS, ui.save == 2 ? "WHITE 1 TO 9: BUILT IN.  10 TO 16: YOURS" : "IT IS SAVED THE WAY IT SOUNDS NOW", SAND);
    } else if (ui.turned >= 0) {
        const k_prop *q = oc_prop(&core, ui.turned);
        put_value(put_s(put_s(t, q->label), "  "), ui.turned, val(ui.turned));
        cv_text(X0, 1, &FONT_B, t, CREAM);
        s = ui.woke[0] ? ui.woke : quiet(ui.turned);
        if (!s && ui.edge)
            s = ui.edge < 0 ? "ALL THE WAY DOWN: TURN RIGHT" : "ALL THE WAY UP: TURN LEFT";
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : q->say, s ? CUT_C : CREAM);
    } else {
        cv_text(X0, 2, &FONT_XS, PAGE[ui.page].say, CREAM);
        put_next(t);
        cv_text(X0, 19, &FONT_XS, t, SAND);
    }
    cv_blit(0, Y_LINE);
}

/* a value's place on its dial, 0..135 */
static int place(int id, float v)
{
    float lo = (float)oc_range(&core, id, 0), hi = (float)oc_range(&core, id, 1), k = 0.0f;
    char u = oc_prop(&core, id)->unit[0];
    if (hi <= lo)
        return 0;
    if ((u == 'H' || u == 'M') && lo >= 0.0f)
        k = 0.06f * hi;                  /* what is wide goes by its ratios, near enough: as much turn low down as high up */
    if (k > 0.0f)
        return (int)(135.0f * ((v - lo) / (v - lo + k)) * ((hi - lo + k) / (hi - lo)) + 0.5f);
    return (int)(135.0f * (v - lo) / (hi - lo) + 0.5f);
}

static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;   /* 270 degrees from the lower left, 2 a step; r in half pixels */
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

/* the value under a dial: a word that is too wide loses its end (the line over the dials has it whole) */
static void put_under(char *t, int id, int v)
{
    int n;
    put_value(t, id, v);
    n = len_of(t);
    while (n > 1 && text_w(&FONT_T, t) > 58)
        t[--n] = 0;
    while (n > 1 && t[n - 1] == ' ')
        t[--n] = 0;
}

static void draw_dials(void)
{
    char t[48];
    int k, i, r;
    cv_begin(240, 240 - Y_DIAL, GROUND);
    if (ui.save) {                       /* no dials here: what is on the first nine keys, by name */
        for (k = 0; k < OC_REELS; k++) {
            put_s(put_s(put_n(t, k + 1, 0), "  "), OC_REEL[k]);
            cv_text(X0 + 78 * (k / 3), 2 + 17 * (k % 3), &FONT_T, t, k == ui.at ? CREAM : SAND);
        }
        cv_blit(0, Y_DIAL);
        return;
    }
    for (k = 0; k < 4; k++) {
        int id = PAGE[ui.page].k[k], hot, at, v, dr, mid;
        int32_t cx = 30 + 60 * k;
        const char *l;
        if (id < 0)
            continue;
        id = lane_id(id);
        l = oc_prop(&core, id)->label;
        hot = ui.turned == id;
        v = val(id);
        at = place(id, (float)v);
        mid = oc_range(&core, id, 0) < 0 ? place(id, 0.0f) : 0;   /* one with a middle is lit from there */
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, hot ? CREAM : SAND);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, (i <= at && i >= mid) || (i >= at && i <= mid) ? (hot ? CREAM : SUN) : RIM);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, CREAM);
        dr = id >= G_N ? core.st.v[OC_ID(ui.lane, L_DAT)] : 0;
        if (dr && (id - G_N) % L_N == L_V + dr - 1 && core.st.v[OC_ID(ui.lane, L_DEPTH)]) {   /* it moves by itself: where it is now */
            at = place(id, core.lane[ui.lane].deck[core.lane[ui.lane].on].v[dr - 1]);
            for (r = 24; r <= 30; r++)
                dial_dot(cx, 28, at, r, 3, CUT_C);
        }
        if (id <= G_FAR && core.st.v[G_MOVE + id]) {   /* so does one of the big four */
            at = place(id, 100.0f * core.mac[id]);
            for (r = 24; r <= 30; r++)
                dial_dot(cx, 28, at, r, 3, CUT_C);
        }
        put_under(t, id, v);
        cv_text(cx - text_w(&FONT_T, t) / 2, 48, &FONT_T, t, CREAM);
    }
    cv_blit(0, Y_DIAL);
}

static void draw_keys(void)              /* THE KEYS: all of them, and they do it here too */
{
    char t[48];
    int i;
    cv_begin(240, 240 - Y_PIC, GROUND);
    cv_text(X0, 2, &FONT_XS, "BLACK 1 TO 6: A SOUND.  AGAIN: ON, OFF", SAND);
    for (i = 0; i < OC_LANES; i++) {
        int32_t x = X0 + 76 * (i % 3), y = 19 + 19 * (i / 3);
        int on = (int)(core.st.in >> i & 1u);
        const char *n = i ? cut_name(i) : "KICK";
        if (i == ui.lane)
            cv_rect(x - 2, y - 2, 76, 19, CREAM);
        cv_rect(x, y, 73, 15, on ? strip(&K_CUT[oc_cut_of(&core, i)], 0.35f) : GROUND);
        put_n(t, i + 1, 0);
        cv_text(x + 3, y, &FONT_T, t, on ? CREAM : SAND);
        cv_text(x + 10, y, &FONT_T, n, on ? CREAM : SAND);
    }
    cv_text(X0, 59, &FONT_XS, "HOLD 7 TO 10:", SAND);
    for (i = 0; i < 5; i++) {
        put_s(put_s(put_n(put_s(t, i == 4 ? "TAP " : ""), 7 + i, 0), " "), HOLD_KEY[i]);
        cv_text(X0 + 76 * ((i + 1) % 3), 60 + 15 * ((i + 1) / 3), &FONT_T, t, (i == 4 ? oc_grooves(&core) : (int)(core.mv & HELD_IS[i])) ? SUN : CREAM);
    }
    put_s(put_s(t, "WHITE: THE 16 STEPS OF "), called(ui.lane));
    cv_text(X0, 95, &FONT_XS, t, SAND);
    for (i = 0; i < 16; i++)
        cv_rect(X0 + 14 * i, 112, 12, 13, ui.tape[ui.lane][i].c == 1 ? (int)(core.lane[ui.lane].at & 15u) == i ? CREAM : SUN : RIM);
    for (i = 0; i < 14; i++) {
        int32_t x = X0 + 76 * (i % 3), y = 132 + 14 * (i / 3);
        cv_text(x, y, &FONT_T, BTN_IS[i], SAND);
        cv_text(x + text_w(&FONT_T, BTN_IS[i]) + 5, y, &FONT_T, btn_says(i), CREAM);
    }
    cv_blit(0, Y_PIC);
}

static void draw_reels(void)
{
    int k;
    char t[8];
    cv_begin(240, Y_LINE - Y_PIC, GROUND);
    for (k = 0; k < OC_REELS + OWN; k++) {
        int32_t x = X0 + 28 * (k % 8), y = 10 + 44 * (k / 8);
        int full = k < OC_REELS || (set.used >> (k - OC_REELS) & 1u), on = k == ui.at;
        uint16_t c = on ? CREAM : ui.save == 1 && k >= OC_REELS ? CUT_C : full ? SAND : RIM;
        cv_rect(x, y, 25, 36, c);
        put_n(t, k + 1, 0);
        cv_text(x + (25 - text_w(&FONT_XS, t)) / 2, y + 11, &FONT_XS, t, c == RIM ? SAND : GROUND);
    }
    cv_blit(0, Y_PIC);
}

void app_ui_init(void)
{
    int l;
    lcd_fill(0, 0, 240, 240, GROUND);
    ui.turned = ui.spun = ui.asked_id = -1;
    ui.at = set.at;
    ui.nz = 7u;
    ui.lane = KL_LOW;
    ui.bare = 1;                         /* the first thing is the tape */
    ui.redraw = 1;
    for (l = 0; l < OC_LANES; l++)
        ui.name_at[l] = plat_ms() | 1u;  /* and who is on it */
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    int full, l;
    input();
    if (kept)
        keep();
    if (ui.woke[0] && ui.turned >= 0 && since(ui.turned_at) < 300)
        ui.redraw = 1;                   /* the other dial moves when the sound has heard of it */
    if (ui.turned >= 0)
        waking(ui.turned);
    ann_tick(now);
    if (ui.turned >= 0 && since(ui.turned_at) > 6000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.bare && since(ui.touched_at) > STAY_MS) {   /* the hand is gone: the tape again */
        ui.bare = 1;
        ui.page = 0;                     /* and whoever comes back finds the big four under it */
        ui.save = 0;
        ui.redraw = 1;
    }
    for (l = 0; l < OC_LANES; l++) {     /* a new cut, or one that comes in, says its name */
        if (core.lane[l].swaps != ui.swaps[l] || (core.st.in >> l & 1u) > (ui.in >> l & 1u)) {
            ui.name_at[l] = now | 1u;
            ui.redraw = 1;
        }
        ui.swaps[l] = core.lane[l].swaps;
    }
    ui.in = core.st.in;
    if (core.did_n != ui.did_n) {        /* it says what it did, unless a hand is being answered */
        ui.did_n = core.did_n;
        if (core.did.op && !ui.note[0] && ui.turned < 0)
            put_edit(ui.note, &core.did, 0), ui.note_at = now;
        ui.redraw = 1;
    }
    full = ui.bare != 0;
    if (full != ui.full || (since(ui.line_at) > 500 && ui.turned < 0)) {
        ui.redraw = 1;                   /* (the countdown) */
        ui.line_at = now;
    }
    ui.full = (uint8_t)full;
    if (!ui.redraw && since(ui.drawn_at) < 33)
        return;
    if (full) {
        if (ui.bare == 2 && ui.turned < 0 && !ui.note[0])
            draw_tape(0, 240, 0, 0);
        else {
            draw_tape(0, 224, 0, 0);
            if (ui.redraw)
                draw_foot();
        }
    } else {
        if (ui.redraw)
            draw_head();
        if (keys_page() && !ui.save) {
            read_tape();
            draw_keys();
            ui.drawn_at = plat_ms();
            ui.redraw = 0;
            return;
        }
        if (ui.save)
            draw_reels();
        else if (on_lane())
            draw_tape(Y_PIC, Y_LINE - Y_PIC, 46, 1);
        else
            draw_tape(Y_PIC, Y_LINE - Y_PIC, 0, 0);
        if (ui.redraw) {
            draw_line();
            draw_dials();
        } else if (on_lane() && core.st.v[OC_ID(ui.lane, L_DAT)] && PAGE[ui.page].sect == S_ENV)
            draw_dials();
        else if (!ui.page && !ui.save && (core.st.v[G_MOVE] || core.st.v[G_MOVE + 1] || core.st.v[G_MOVE + 2] || core.st.v[G_MOVE + 3]))
            draw_dials();
    }
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: a value by its name (CROWD), or a lane's (LOW.HITS), as the core has it; in (how many lanes, the floor too); edits;
 * editor; full; bare; page (from 1); at (the reel, from 1); lane (from 1); missing (hits of the lane in hand that are out); wide
 * (words too wide for the screen, over every page, lane and cut); reach (how many of the 80 values have a dial); sound, clips, bad */
static const char *const LONGEST[] = {   /* of what wake() and quiet() say, which is one line */
    "HEARD WHEN THIS SOUND NEXT STARTS", "ONE LONG SOUND: IT HAS NO HITS FOR THIS", "NO SLIDES HERE.  TRY PATTERN STRETCHED",
    "NO DIALS HERE.  TURN SELECT FOR MORE PAGES", "BLACK 1 TO 6: A SOUND.  AGAIN: ON, OFF", "AUTO CHANGES OFF.  REC TURNS THEM ON", "AUTO CHANGES ON.  REC TURNS THEM OFF", "WHITE KEY 10 TO 16.  SAVE AGAIN: LOAD ONE", "THAT ONE IS BUILT IN.  SAVE AGAIN: LOAD IT",
    "THE GROOVE.  BLACK KEY 11: BUILD IT UP", "DOWN TO KICK, SUB, RUMBLE AND CLICKS", "TUNE THE KICK: BLACK KEY 1, ENV, K2",
    "NOTHING DRIFTED: SOMETHING DOES NOW", "NOTHING TO SHUT IN: DRIVE IS UP NOW", "LOW RUMBLES ALREADY.  BLACK 2, TWICE: STOP", "ITS HITS WERE GONE: THEY ARE BACK", "FAR WAS AT DRY: IT IS BACK IN THE MIDDLE", "SHAPE WAS STRAIGHT: IT IS SLANT NOW",
};
int app_expect(const char *what, int *got)
{
    int p, i, k, l, n = 0;
    char t[96];
    for (p = 0; p < G_N; p++)
        if (!strcmp(what, OC_GLOBAL[p].label) || (p >= X_FIRST && !strncmp(what, "KICK.", 5) && !strcmp(what + 5, OC_GLOBAL[p].label))) {
            *got = core.st.v[p];
            return 1;
        }
    for (l = 0; l < OC_LANES; l++)
        for (p = 0; p < L_N; p++) {
            put_s(put_s(put_s(t, OC_LANE_NAME[l]), "."), oc_prop(&core, OC_ID(l, p))->label);
            for (i = 0; t[i]; i++)
                if (t[i] == ' ')
                    t[i] = '_';          /* (the script's words end at a space) */
            if (!strcmp(what, t)) {
                *got = core.st.v[OC_ID(l, p)];
                return 1;
            }
        }
    if (!strcmp(what, "HOW_FULL")) *got = core.st.v[G_FULL];
    else if (!strcmp(what, "in")) {
        for (l = 0; l < OC_LANES; l++)
            n += (int)(core.st.in >> l & 1u);
        *got = n;
    } else if (!strcmp(what, "edits")) *got = (int)core.did_n;
    else if (!strcmp(what, "editor")) *got = core.ed_on;
    else if (!strcmp(what, "lanes")) *got = (int)core.st.in;   /* which: a bit each, the kick 1 */
    else if (!strcmp(what, "groove")) *got = core.gr;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "moves")) *got = (int)core.mv;
    else if (!strcmp(what, "full")) *got = ui.full;
    else if (!strcmp(what, "bare")) *got = ui.bare;
    else if (!strcmp(what, "page")) {    /* as SELECT counts them for the sound in hand */
        for (i = 0; i <= ui.page; i++)
            n += there(i);
        *got = n;
    }
    else if (!strcmp(what, "at")) *got = ui.at + 1;
    else if (!strcmp(what, "lane")) *got = ui.lane + 1;
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else if (!strcmp(what, "wide")) {
#define WIDE(font, w) do { if (text_w(font, t) > (w)) { printf("wide: %s\n", t); n++; } } while (0)
        int was = ui.lane;
        for (i = 0; i < G_N; i++) {      /* the big four say it in one line, the kick's too */
            if (i > G_APART && (i < X_KNOCK || i > X_TAIL))
                continue;
            put_s(t, OC_GLOBAL[i].say); WIDE(&FONT_XS, 230);
        }
        for (i = 0; i < NPAGE; i++) {
            ui.lane = PAGE[i].whose == P_KICK ? KL_FLOOR : KL_LOW;
            put_s(t, PAGE[i].name); WIDE(&FONT_B, PAGE[i].whose == P_KICK ? 105 : 150);
            put_s(t, PAGE[i].say); WIDE(&FONT_XS, 230);
            where_words(t, i); WIDE(&FONT_XS, 230);
            put_s(put_s(t, SECT[PAGE[i].sect]), " HAS ONE PAGE.  TURN SELECT FOR MORE"); WIDE(&FONT_XS, 230);
            for (k = 0; k < 4; k++)
                if (PAGE[i].k[k] >= 0 && PAGE[i].k[k] < 100 + L_V) {
                    p = PAGE[i].k[k] < 100 ? PAGE[i].k[k] : OC_ID(1, PAGE[i].k[k] - 100);
                    put_s(t, oc_prop(&core, p)->label); WIDE(&FONT_T, 58);
                }
        }
        for (i = 0; i < KV_N; i++)
            for (k = 0; k < K_PROPS; k++) {
                const k_prop *q = &K_VOICE[i].prop[k];
                put_s(t, q->label); WIDE(&FONT_T, 58);
                put_s(put_s(put_n(put_s(put_s(t, q->label), "  "), q->hi, q->dec), " "), q->unit); WIDE(&FONT_B, 230);
            }
        for (l = 0; l < K_CUTS; l++) {   /* what a hand is told, and a splice */
            lane_words(t, K_CUT[l].name, K_CUT[l].lane, 1); WIDE(&FONT_XS, 230);
            lane_words(t, K_CUT[l].name, K_CUT[l].lane, 0); WIDE(&FONT_XS, 230);
            put_s(put_s(t, K_CUT[l].name), ": STEP 16 OFF"); WIDE(&FONT_XS, 230);
            put_s(put_s(t, "WHITE: THE 16 STEPS OF "), K_CUT[l].lane ? K_CUT[l].name : "THE KICK"); WIDE(&FONT_XS, 230);
            put_s(t, K_CUT[l].name); WIDE(&FONT_T, 63);
            put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[l].name), " OFF, VOICE ON"); WIDE(&FONT_XS, 230);
            put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[l].name), " LOOPS IN 12 STEPS"); WIDE(&FONT_XS, 230);
            put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[l].name), " GETS ITS HITS BACK"); WIDE(&FONT_XS, 230);
            put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[l].name), " IS ON ITS OWN AGAIN"); WIDE(&FONT_XS, 230);
            put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[l].name), ": FULL LOOP AGAIN"); WIDE(&FONT_XS, 230);
            for (k = 0; k < K_CUTS; k++) {
                put_s(put_s(put_s(t, K_CUT[l].name), " REPLACES "), K_CUT[k].name); WIDE(&FONT_XS, 230);
            }
        }
        for (i = 0; i < 14; i++) {
            put_s(put_s(t, BTN_IS[i]), btn_says(i)); WIDE(&FONT_T, 69);
        }
        for (i = 0; i < OC_REELS; i++) {
            put_s(put_s(put_n(t, i + 1, 0), "  "), OC_REEL[i]); WIDE(&FONT_T, 76);
        }
        put_s(t, "WHITE 1 TO 9: BUILT IN.  10 TO 16: YOURS"); WIDE(&FONT_XS, 230);
        for (i = 0; i < (int)(sizeof LONGEST / sizeof LONGEST[0]); i++) {
            put_s(t, LONGEST[i]); WIDE(&FONT_XS, 230);
        }
        for (l = 0; l < K_CUTS; l++) {
            put_s(put_s(t, K_CUT[l].name), " WAS SILENT: IT PLAYS NOW"); WIDE(&FONT_XS, 230);
        }
        for (l = 1; l < OC_LANES; l++)   /* every edit, of every cut it could be of */
            for (i = 0; i < k_cut_count(l); i++) {
                put_s(put_s(put_s(t, "IN 32 BARS: "), K_CUT[k_cut_first(l) + i].name), " FITS AROUND METAL"); WIDE(&FONT_XS, 230);
                put_s(put_s(put_s(put_s(t, "IN 32 BARS: "), OC_LANE_NAME[l]), " BECOMES "), K_CUT[k_cut_first(l) + i].name); WIDE(&FONT_XS, 230);
            }
        ui.lane = was;
        *got = n;
    } else if (!strcmp(what, "reach")) {
        for (p = 0; p < G_N + L_N; p++) {
            int has = 0;
            for (i = 0; i < NPAGE; i++)
                for (k = 0; k < 4; k++)
                    has |= PAGE[i].k[k] == (p < G_N ? p : L(p - G_N));
            n += has;
        }
        *got = n;
    } else
        return 0;
    return 1;
}
#endif
