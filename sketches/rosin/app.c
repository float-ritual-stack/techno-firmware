/* SPDX-License-Identifier: MPL-2.0 */
/* ROSIN's app. The picture is the wheel, turning as fast and as lopsided as it sounds. Its rim has sixteen places; what is at the top, under the
 * strings, sounds now. The pins are the places that set the rattle off, the long ones even at a crawl. Leave the dials alone for a while and
 * the wheel has the whole screen.
 *   ALGO          the crank, on every page. Right: turn it. Left: drag it.  K1 on the first page is the crank too
 *   WHITE KEYS    the other string's note, as on a hurdy-gurdy. On SEQ: which places on the rim rattle, and how easily
 *   BLACK 1-5     five cellars (PRESET goes through them too).  6: one good shove.  7: held at full speed while you hold it.
 *         8-11    kick, strings, rattle, pipe: in and out
 *   HOME          the crank and three big dials; again: how it runs.  LFO the wheel, and what it does alone  ENV kick  SEL strings, rattle, pipe
 *   FX the cellar  GLO levels  SELECT every page  EDIT the keys
 *   REC           this is home now: the dials take what the drift had made of them, and it drifts on from there
 *   OCT-          a hand on the rim, while held.  OCT+ a shove.  PLAY: it stops for real.  ARP: all as it came.  SAVE: it starts like this
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants and orders, app_render takes them at its block's start.
 * The words and the dials' drawing are sketches/thump/app.c's, by way of sketches/scab/app.c. */
#include "app.h"
#include "fastmath.h"

#define SET_MAGIC 0x314E5352u            /* "RSN1" */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];
static volatile int16_t want[SK_DEEP];
static int16_t applied[SK_DEEP];
#define ORDERS 64u
static volatile struct { uint8_t what; int8_t a, b; } order[ORDERS];
static volatile uint32_t order_in, order_out;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

static struct { uint32_t magic; int16_t v[SK_DEEP]; uint8_t rim[16]; uint8_t mute, skin; } set;

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_LFO, S_ENV, S_SEL, S_FX, S_GLO, S_SEQ, S_EDIT, NSECT };
static const char *const SECT[NSECT] = { "HOME", "LFO", "ENV", "SEL", "FX", "GLO", "SEQ", "EDIT" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_LFO, B_ENV, B_SEL, B_FX, B_GLO, B_SEQ, B_EDIT };
#define CRANK (-2)                       /* not a dial: the crank itself */
typedef struct { uint8_t sect; const char *name; int8_t k[4]; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "CRANK IT", { CRANK, T_GRIP, T_LURCH, T_CELLAR } },
    { S_HOME, "HOW IT RUNS", { T_COAST, T_SHOVE, T_CRAWL, T_TOP } },
    { S_LFO, "THE WHEEL", { T_HEAVY, T_SAG, T_FLUTTER, T_KEY } },
    { S_LFO, "LEFT ALONE", { T_WANDER, T_SOMEONE, T_HOLD, -1 } },
    { S_ENV, "KICK", { T_KTUNE, T_KKNOCK, T_KLENGTH, T_RUMBLE } },
    { S_ENV, "MORE KICK", { T_KDIRT, T_FALLS, -1, -1 } },
    { S_SEL, "STRINGS", { T_TONE, T_BEAT, T_SECOND, T_BREATH } },
    { S_SEL, "RATTLE", { T_LOOSE, T_DTONE, T_DLENGTH, T_DDIRT } },
    { S_SEL, "PIPE", { T_PIPE, T_PRING, T_POFTEN, -1 } },
    { S_FX, "CELLAR", { T_CELLAR, T_SIZE, -1, -1 } },
    { S_GLO, "LEVELS", { T_LKICK, T_LSTRING, T_LDOG, T_LPIPE } },
    { S_SEQ, "THE RIM", { T_LOOSE, T_DTONE, T_DLENGTH, T_LDOG } },
    { S_EDIT, "THE KEYS", { -1, -1, -1, -1 } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
static const char *const LABEL[SK_DEEP] = {
    "HOLD", "GRIP", "LURCH", "CELLAR", "COAST", "SHOVE", "CRAWL", "TOP", "HEAVY", "SAG", "FLUTTER", "SOMEONE", "WANDER", "KEY",
    "TUNE", "KNOCK", "LENGTH", "RUMBLE", "DIRT", "FALLS", "TONE", "BEAT", "OTHER", "BREATH", "LOOSE", "TONE", "LENGTH", "DIRT",
    "WHICH", "RING", "OFTEN", "SIZE", "KICK", "STRINGS", "RATTLE", "PIPE" };
static const char *const LANE[RO_LANES] = { "KICK", "STRINGS", "RATTLE", "PIPE" };
static const uint8_t KEYBOARD[16] = { 0, 2, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19, 20, 22, 24, 27 };   /* minor, two octaves */

#define X0 8
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 150
#define Y_DIAL 180
#define GROUND RGB(20, 14, 10)           /* warm and nearly black */
#define PALE RGB(250, 236, 208)
#define SAND RGB(188, 160, 126)
#define RIM RGB(74, 53, 36)
#define FAINT RGB(40, 28, 19)
#define BLOOD RGB(226, 142, 40)          /* rosin */
#define WARN RGB(255, 178, 84)
#define LOOK_MS 9000                     /* the dials go after so long without a hand on one */

static struct {
    int32_t page, turned, skin;
    uint32_t turned_at, note_at, drawn_at, spun_at, hand_at, crank_at, btn, keys, fresh;
    uint8_t redraw, stop, mute, held, brake, whole, rim[16];
    int8_t edge;
    char note[48], woke[48];
} ui;

static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }

/* ------------------------------------------------------------------- audio --- */
static void ask(int what, int a, int b)  /* from the main loop */
{
    uint32_t i = order_in;
    if (i - order_out >= ORDERS)
        return;
    order[i % ORDERS].what = (uint8_t)what;
    order[i % ORDERS].a = (int8_t)a;
    order[i % ORDERS].b = (int8_t)b;
    order_in = i + 1u;
}

void app_init(void)
{
    int i, ok = plat_store_size(OBJ_SETTINGS) == (int)sizeof set && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && set.magic == SET_MAGIC;
    if (!ok) {
        set.magic = SET_MAGIC;
        set.mute = 0;
        set.skin = 0;
        for (i = 0; i < SK_DEEP; i++)
            set.v[i] = SK_PAR[i].def;
        for (i = 0; i < 16; i++)
            set.rim[i] = RO_RIM[i];
    }
    sk_init(&core, 1u, sk_mem);
    for (i = 0; i < SK_DEEP; i++) {
        want[i] = (int16_t)(set.v[i] < SK_PAR[i].lo ? SK_PAR[i].lo : set.v[i] > SK_PAR[i].hi ? SK_PAR[i].hi : set.v[i]);
        applied[i] = core.v[i];
    }
    for (i = 0; i < 16; i++) {
        ui.rim[i] = set.rim[i] > 4 ? 4 : set.rim[i];
        ro_do(&core, RO_WEIGHT, i, ui.rim[i]);
    }
    ui.mute = set.mute & 15u;
    ui.skin = set.skin < RO_SKINS ? set.skin : 0;
    ro_do(&core, RO_MUTE, ui.mute, 0);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int p;
    for (p = 0; p < SK_DEEP; p++)
        if (want[p] != applied[p]) {
            applied[p] = want[p];
            sk_deep(&core, p, applied[p]);
        }
    while (order_out != order_in) {
        i = order_out % ORDERS;
        ro_do(&core, order[i].what, order[i].a, order[i].b);
        order_out++;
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

static const char *const NOTE[12] = { "F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E" };
static const char *note_name(int st) { return NOTE[(st + 24) % 12]; }

static char *put_value(char *b, int id, int v)
{
    static const char *const FALLS[4] = { "FOUR", "TWO", "LIMP", "FIVE" };
    const sk_par *q = &SK_PAR[id];
    if (id == T_FALLS)
        return put_s(b, FALLS[v & 3]);
    if (id == T_SOMEONE && !v)
        return put_s(b, "NOBODY");
    if (id == T_HOLD && !v)
        return put_s(b, "NO");
    if (id == T_PIPE)
        return put_s(b, KT_THE[(v - 1) & 15].name);
    if (id == T_HEAVY)
        return put_n(b, v + 1, 0);
    if (id >= T_LKICK && v <= q->lo)
        return put_s(b, "OFF");
    if ((id == T_TONE || id == T_DTONE) && v >= 1000)
        return put_s(put_n(b, v / 100, 1), " KHZ");
    if (id == T_KEY)
        return put_s(b, note_name(v));
    if (q->lo < 0 && v > 0)
        *b++ = '+';
    b = put_n(b, v, q->dec);
    if (q->unit[0])
        b = put_s(put_s(b, q->unit[0] == '%' ? "" : " "), q->unit);
    return b;
}

/* ------------------------------------------------------------------- hands --- */
static int pages(int s, int *first)      /* how many a button has */
{
    int i, n = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s && !n++)
            *first = i;
    return n;
}

static void touched(void)                /* a hand on a dial or a button: the dials are there */
{
    ui.hand_at = plat_ms();
    ui.whole = 0;
    ui.redraw = 1;
}

static void go(int page)
{
    ui.page = (page + NPAGE) % NPAGE;
    ui.turned = -1;
    ui.note[0] = 0;
    touched();
    if (PAGE[ui.page].sect == S_SEQ)
        note("WHITE KEYS: HOW EASILY EACH PLACE RATTLES", "");
    app_say(SECT[PAGE[ui.page].sect], PAGE[ui.page].name);
}

static void section(int s)               /* its first page; again: its next */
{
    int first = 0, n = pages(s, &first);
    go(PAGE[ui.page].sect == s ? (ui.whole ? ui.page : first + (ui.page - first + 1) % n) : first);
}

static void set_to(int id, int v)
{
    const sk_par *q = &SK_PAR[id];
    ui.edge = v < q->lo ? -1 : v > q->hi ? 1 : 0;
    want[id] = (int16_t)(v < q->lo ? q->lo : v > q->hi ? q->hi : v);
}

static void crank(int32_t e)              /* the one that matters. It doesn't bring the dials: the wheel is the thing to look at */
{
    int32_t n = e > 6 ? 6 : e < -6 ? -6 : e;
    ui.crank_at = plat_ms();
    ask(RO_PUSH, (int)n, 0);
    ui.redraw |= 2u;
}

static void turn(int id, int32_t e)
{
    const sk_par *q;
    char t[48];
    int32_t dt = since(ui.spun_at);
    float most = dt < 30 ? 3.0f : dt < 60 ? 1.8f : 1.0f, w;
    int v, span, to;
    if (id == CRANK) {
        crank(e);
        return;
    }
    touched();
    if (id < 0) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    q = &SK_PAR[id];
    v = want[id];
    span = q->hi - q->lo;
    ui.woke[0] = 0;
    if ((id == T_TOP || id == T_COAST || id == T_SHOVE) && core.sp < 0.45f) {   /* those are only heard on a wheel that runs */
        ask(RO_PUSH, 3, 0);
        put_s(ui.woke, "A SHOVE, SO THAT YOU HEAR IT");
    }
    if (span < 40 || id == T_CRAWL || id == T_TOP)
        to = v + (int)e;                 /* one with a few places goes a place a detent */
    else if (q->lo > 0 && q->hi > 8 * q->lo)   /* hertz and milliseconds: a part of what they are */
        w = (float)v * p_exp2(0.05f * most * (float)e), to = (int)(w + 0.5f), to = to == v ? v + (int)e : to;
    else
        w = 0.01f * (float)span * most * (float)e, to = v + (w > 0.0f ? w < 1.0f ? 1 : (int)w : w > -1.0f ? -1 : (int)w);
    if (id == T_HEAVY)                   /* (the rim is round) */
        to &= 15;
    if (q->lo < 0 && q->hi > 0 && ((v < 0 && to > 0) || (v > 0 && to < 0)))
        to = 0;                          /* the middle is where it came: not to be missed */
    set_to(id, to);
    ui.turned = id;
    ui.turned_at = ui.spun_at = plat_ms();
    ui.redraw = 1;
    put_value(t, id, want[id]);
    app_say(LABEL[id], t);
}

static void wear(int k)                  /* another cellar */
{
    int16_t v[SK_DEEP];
    int i;
    for (i = 0; i < SK_DEEP; i++)
        v[i] = want[i];
    ro_wear(v, k);
    for (i = 0; i < SK_DEEP; i++)
        want[i] = v[i];
    ui.skin = k;
    ui.turned = -1;
    note(RO_SKIN[k].name, "");
}

static void keep_all(void)
{
    int i;
    for (i = 0; i < SK_DEEP; i++)
        set.v[i] = want[i];
    for (i = 0; i < 16; i++)
        set.rim[i] = ui.rim[i];
    set.mute = ui.mute;
    set.skin = (uint8_t)ui.skin;
    note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0 ? "IT COULD NOT BE SAVED" : "KEPT.  IT STARTS LIKE THIS NEXT TIME", "");
}

static void anchor(void)                 /* where it has drifted to is home */
{
    int w, any = 0;
    for (w = 0; w < RO_WALKS; w++) {
        int id = RO_LEANS[w], v;
        float x = ro_leans(&core, id);
        v = (int)(x < 0.0f ? x - 0.5f : x + 0.5f);
        any |= v;
        if (id == T_HEAVY)
            want[id] = (int16_t)((want[id] + v) & 15);
        else
            set_to(id, want[id] + v);
    }
    want[T_SECOND] = (int16_t)(want[T_SECOND] + (int)ro_leans(&core, T_SECOND));
    ask(RO_ANCHOR, 0, 0);
    note(any ? "THIS IS HOME NOW.  IT DRIFTS ON FROM HERE" : "IT HAS NOT DRIFTED ANYWHERE YET", "");
}

static void button(int b)
{
    int s, i;
    touched();
    for (s = 0; s < NSECT; s++)
        if (SECT_BTN[s] == b) {
            section(s);
            return;
        }
    switch (b) {
    case B_PLAY:
        ui.stop = !ui.stop;
        ask(RO_STOP, ui.stop, 0);
        note(ui.stop ? "IT GRINDS TO A STOP" : "IT TURNS", "");
        break;
    case B_REC: anchor(); break;
    case B_ARP:
        for (i = 0; i < SK_DEEP; i++)
            want[i] = SK_PAR[i].def;
        for (i = 0; i < 16; i++) {
            ui.rim[i] = RO_RIM[i];
            ask(RO_WEIGHT, i, ui.rim[i]);
        }
        ui.skin = 0;
        ui.turned = -1;
        note("ALL OF IT AS IT CAME", "");
        break;
    case B_OCTUP: crank(4); note("SHOVED", ""); break;
    case B_SAVE: keep_all(); break;
    default: break;
    }
}

/* --------------------------------------------------- what each key does now --- */
static const char *const BLACK_IS[11] = { "CELLAR", "BARREL", "CHAIN", "CHOKE", "U-TAKER", "SHOVE", "FLAT OUT", "KICK", "STRINGS", "RATTLE", "PIPE" };
static const uint8_t BTN_AT[14] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_OCTDN, B_OCTUP, B_REC, B_ARP, B_SAVE, B_PLAY, B_EDIT };
static const char *const BTN_IS[14] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "OCT-", "OCT+", "REC", "ARP", "SAVE", "PLAY", "EDIT" };
static const char *const HOW[5] = { "NEVER", "FLAT OUT", "CRANKED", "EASILY", "ALWAYS" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "CRANK", "KICK", "SOUNDS", "CELLAR", "WHEEL", "LEVELS", "THE RIM", "BRAKE", "SHOVE", "HOME IS", "RESET", "KEEP IT", "STOP", "KEYS" };
    return BTN_AT[i] == B_PLAY && ui.stop ? "START" : SAYS[i];
}

#ifdef PLAT_WEB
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
    int i, seq = PAGE[ui.page].sect == S_SEQ;
    for (i = 0; i < 16; i++) {
        b = put_who(b, 'w', i, seq ? (ui.rim[i] > 0) + (ui.rim[i] > 3) : want[T_SECOND] == KEYBOARD[i] ? 2 : 1);
        if (seq)
            b = put_s(put_s(put_n(b, i + 1, 0), "|"), HOW[ui.rim[i]]);
        else
            b = put_s(b, note_name(KEYBOARD[i] + want[T_KEY]));
        *b++ = '\n';
    }
    for (i = 0; i < 11; i++) {
        b = put_who(b, 'k', i, i < 5 ? (ui.skin == i ? 2 : 1) : i < 7 ? 1 : !(ui.mute >> (i - 7) & 1u));
        if (i < 7)
            b = put_s(put_s(b, i == 6 ? "HOLD|" : ""), BLACK_IS[i]);
        else
            b = put_s(put_s(b, BLACK_IS[i]), ui.mute >> (i - 7) & 1u ? "|OUT" : "|IN");
        *b++ = '\n';
    }
    for (i = 0; i < 14; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "PAGE\n");
    b = put_s(put_who(b, 'e', EN_ALGO, 2), "THE CRANK\n");
    b = put_s(put_s(put_s(put_who(b, 'e', EN_PRESET, 1), "IN: "), RO_SKIN[ui.skin].name), "\n");
    for (i = 0; i < 4; i++) {
        int id = PAGE[ui.page].k[i];
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id == CRANK)
            b = put_s(b, "THE CRANK");
        else if (id >= 0)
            b = put_value(put_s(put_s(b, LABEL[id]), ": "), id, want[id]);
        *b++ = '\n';
    }
    *b = 0;
    return all;
}
#endif

static void lights(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t lit = 1u << SECT_BTN[PAGE[ui.page].sect], keys = 0, dim = 0;
    int k, s = shown_step, seq = PAGE[ui.page].sect == S_SEQ;
    if (ui.stop ? plat_ms() / 400u & 1u : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    for (k = 0; k < 16; k++)
        if (k == s || (!seq && want[T_SECOND] == KEYBOARD[k]))   /* the wheel goes round on them */
            keys |= 1u << WHITE[k];
        else if (!seq || ui.rim[k])
            dim |= 1u << WHITE[k];
    for (k = 0; k < 11; k++)
        if (k < 5 ? ui.skin == k : k == 5 ? core.jerk > 0.3f : k == 6 ? ui.held : !(ui.mute >> (k - 7) & 1u))
            keys |= 1u << BLACK[k];
        else if (k < 7)
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys;
    int32_t e;
    int k, b;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    b = (int)(btn >> B_OCTDN & 1u);
    if (b != ui.brake) {
        ui.brake = (uint8_t)b;
        ask(RO_BRAKE, b, 0);
        note(b ? "A HAND ON THE RIM" : "IT ROLLS AGAIN", "");
    }
    for (k = 0; k < 16; k++)
        if (down >> WHITE[k] & 1u) {
            if (PAGE[ui.page].sect == S_SEQ) {
                touched();
                ui.rim[k] = (uint8_t)((ui.rim[k] + 4u) % 5u);
                ask(RO_WEIGHT, k, ui.rim[k]);
                note("RATTLES: ", HOW[ui.rim[k]]);
            } else {
                want[T_SECOND] = KEYBOARD[k];
                note("THE OTHER STRING: ", note_name(KEYBOARD[k] + want[T_KEY]));
            }
        }
    for (k = 0; k < 5; k++)
        if (down >> BLACK[k] & 1u)
            wear(k);
    if (down >> BLACK[5] & 1u)
        crank(5);
    b = (int)(keys >> BLACK[6] & 1u);
    if (b != ui.held) {
        ui.held = (uint8_t)b;
        ask(RO_PIN_IT, b, 0);
        note(b ? "FLAT OUT, AS LONG AS YOU HOLD IT" : "LET GO", "");
    }
    for (k = 0; k < RO_LANES; k++)
        if (down >> BLACK[7 + k] & 1u) {
            ui.mute ^= (uint8_t)(1u << k);
            ask(RO_MUTE, ui.mute, 0);
            note(LANE[k], ui.mute >> k & 1u ? " OUT" : " IN");
        }
    if ((e = plat_enc(EN_SELECT)) != 0)
        go(ui.whole ? ui.page : ui.page + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_ALGO)) != 0)
        crank(e);
    if ((e = plat_enc(EN_PRESET)) != 0)
        wear((ui.skin + (e > 0 ? 1 : RO_SKINS - 1)) % RO_SKINS);
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(PAGE[ui.page].k[k], e);
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static uint16_t mix(const uint8_t *p, const uint8_t *q, float t)
{
    t = p_clamp(t, 0.0f, 1.0f);
    return RGB((int)((float)p[0] + t * (float)(q[0] - p[0])), (int)((float)p[1] + t * (float)(q[1] - p[1])), (int)((float)p[2] + t * (float)(q[2] - p[2])));
}
static const uint8_t C_COLD[3] = { 74, 53, 36 }, C_HOT[3] = { 226, 142, 40 }, C_LIT[3] = { 255, 236, 190 }, C_WOOD[3] = { 41, 20, 16 }, C_WARM[3] = { 70, 38, 14 };

static void disc(int32_t cx, int32_t cy, float r, uint16_t c)
{
    int32_t y, w, n = (int32_t)r;
    for (y = -n; y <= n; y++) {
        w = (int32_t)(p_sqrt(r * r - (float)(y * y) + 0.5f) + 0.5f);
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

static void line(float x0, float y0, float x1, float y1, int32_t w, uint16_t c)
{
    float dx = x1 - x0, dy = y1 - y0, m = k_abs(dx) > k_abs(dy) ? k_abs(dx) : k_abs(dy);
    int i, n = (int)m + 1;
    for (i = 0; i <= n; i++) {
        float t = (float)i / (float)n;
        cv_rect((int32_t)(x0 + t * dx + 256.5f) - 256 - w / 2, (int32_t)(y0 + t * dy + 256.5f) - 256 - w / 2, w, w, c);
    }
}

static float age_of(uint32_t at, float ms) /* 1 just now .. 0 after so many ms */
{
    float a;
    if (!at)
        return 0.0f;
    a = 1.0f - (float)(core.now_n - at) * (1000.0f / 44100.0f) / ms;
    return a > 0.0f && a <= 1.0f ? a : a > 1.0f ? 1.0f : 0.0f;
}

/* the wheel. Its rim is round and its axle is not in the middle of it; the place at the top is what sounds. h: how much of the picture there is */
static void draw_picture(int32_t h)
{
    float sp = core.sp, ax = 120.0f, ay = h > 150 ? 122.0f : 128.0f, R = h > 150 ? 74.0f : 84.0f, off = 0.16f * R * 0.01f * (float)want[T_LURCH];
    float kick = age_of(core.struck[L_KICK], 260.0f), dog = age_of(core.struck[L_DOG], 220.0f), pipe = age_of(core.struck[L_PIPE], 900.0f), top, sn, cs, x, y;
    uint32_t ph = core.ph, a, heavy = (uint32_t)want[T_HEAVY] << 28;
    int i, j;
    cv_begin(240, (uint32_t)h, GROUND);
    if (pipe > 0.0f)                     /* the pipe runs down the wall behind */
        cv_rect(206, 0, 7, h, mix(C_WOOD, C_HOT, pipe * 0.8f));
    cv_rect(209, 0, 1, h, FAINT);
    /* where the wheel's middle is: the heavy side of it hangs out from the axle */
    a = ph - heavy;
    ax += off * p_sin(a);
    ay -= off * p_sin(a + 0x40000000u);
    disc((int32_t)ax, (int32_t)ay, R, mix(C_COLD, C_HOT, 0.15f + 0.85f * sp));
    disc((int32_t)ax, (int32_t)ay, R - 5.0f - 2.0f * sp, mix(C_WOOD, C_WARM, 0.8f * sp + 0.4f * kick));
    for (i = 0; i < 5; i++) {            /* spokes; and when it runs, the spokes just gone */
        for (j = sp > 0.35f ? 2 : 0; j >= 0; j--) {
            a = (uint32_t)i * 858993459u + ph - (uint32_t)j * (uint32_t)(sp * 60000000.0f);
            sn = p_sin(a), cs = p_sin(a + 0x40000000u);
            line(ax, ay, ax + (R - 7.0f) * sn, ay - (R - 7.0f) * cs, j ? 1 : 3, j ? RIM : mix(C_COLD, C_HOT, 0.6f * sp));
        }
    }
    for (i = 0; i < 16; i++) {           /* the pins, each as long as it is easily set off */
        float lit = age_of(core.bark[2 * i], 300.0f), odd = age_of(core.bark[2 * i + 1], 200.0f), len = 2.0f + 2.6f * (float)ui.rim[i];
        a = ph - ((uint32_t)i << 28);
        sn = p_sin(a), cs = p_sin(a + 0x40000000u);
        lit = lit > odd ? lit : odd;
        if (ui.rim[i])
            line(ax + (R + 1.0f) * sn, ay - (R + 1.0f) * cs, ax + (R + len + 5.0f * lit) * sn, ay - (R + len + 5.0f * lit) * cs, lit > 0.0f ? 4 : 3, ui.mute & 4u ? RIM : mix(C_COLD, C_LIT, 0.35f + 0.65f * lit));
        if (!(i & 3))                    /* where the kick falls: a nail in the rim */
            disc((int32_t)(ax + (R - 12.0f) * sn), (int32_t)(ay - (R - 12.0f) * cs), 3.0f, ui.mute & 1u ? RIM : PALE);
    }
    disc((int32_t)ax, (int32_t)ay, 15.0f + 15.0f * kick * kick, ui.mute & 1u ? RIM : mix(C_COLD, C_LIT, 0.25f + 0.75f * kick));   /* the hub is the kick */
    a = ph;                              /* the crank */
    x = ax + 46.0f * p_sin(a), y = ay - 46.0f * p_sin(a + 0x40000000u);
    line(ax, ay, x, y, 7, mix(C_HOT, C_LIT, 0.4f));
    disc((int32_t)x, (int32_t)y, 9.0f, mix(C_HOT, C_LIT, core.jerk));
    disc((int32_t)ax, (int32_t)ay, 5.0f, GROUND);
    /* the two strings, on the rim: they swing as loud as they are, and are pushed up by whatever goes by under them */
    top = ay - R - 5.0f;
    for (j = 0; j < 2; j++) {
        float amp = (2.0f + 60.0f * core.loud) * (j ? 0.8f : 1.0f), base = top - 3.0f - 8.0f * (float)j - 5.0f * dog, was = 0.0f, bend;
        int32_t sx;
        uint32_t f = j ? 27000000u + (uint32_t)want[T_SECOND] * 900000u : 21000000u, t = plat_ms() * (j ? 47000003u : 31000003u);
        amp = ui.mute & 2u ? 0.0f : amp > 9.0f ? 9.0f : amp;
        for (sx = 0; sx < 240; sx += 2) {
            float far = k_abs((float)sx - ax) * (1.0f / 120.0f);
            bend = base + 12.0f * far * far + amp * p_sin((uint32_t)sx * f + t) * p_clamp(1.15f - far, 0.0f, 1.0f);
            if (sx) {
                float lo = was < bend ? was : bend, d = k_abs(was - bend);
                cv_rect(sx - 1, (int32_t)(lo + 64.5f) - 64, 2, (int32_t)d + 1 + (j == 0), ui.mute & 2u ? RIM : j ? SAND : PALE);
            }
            was = bend;
        }
    }
    if (dog > 0.0f && !(ui.mute & 4u))   /* and sparks where it jumped */
        for (i = 0; i < 7; i++) {
            float k = 1.0f - dog, far = 14.0f + (30.0f + 9.0f * (float)(i * 5 % 7)) * k;
            a = (uint32_t)(i - 3) * 190000000u + core.struck[L_DOG] * 97u % 90000000u;
            sn = p_sin(a), cs = p_sin(a + 0x40000000u);
            line(ax + far * sn, top - 2.0f - far * cs + 26.0f * k * k, ax + (far + 7.0f * dog) * sn, top - 2.0f - (far + 7.0f * dog) * cs + 26.0f * k * k, 2, mix(C_HOT, C_LIT, dog));
        }
    cv_blit(0, Y_PIC);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------ values --- */
static char *put_doing(char *t)          /* what the wheel is up to, and what comes */
{
    int n = core.alone;
    if (ui.stop)
        return put_s(t, "STOPPED.  PLAY STARTS IT");
    if (ui.held)
        return put_s(t, "FLAT OUT");
    if (ui.brake)
        return put_s(t, "A HAND ON THE RIM");
    if (core.nudges > 0)
        return put_s(t, "SOMEBODY IS AT THE CRANK");
    if (since(ui.crank_at) < 700 && ui.crank_at)
        return put_s(t, "YOU ARE CRANKING");
    if (want[T_HOLD])
        return put_s(t, "KEPT TURNING: LFO, HOLD");
    if (want[T_SOMEONE] && n > 0 && n <= 4 && core.e < 0.35f)
        return put_s(put_n(put_s(t, "SOMEBODY IS COMING: "), n, 0), n == 1 ? " TURN" : " TURNS");
    return put_s(t, core.sp > 0.06f ? "COASTING.  ALGO: CRANK IT" : "CRAWLING.  ALGO: CRANK IT");
}

static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    const char *btn = SECT[g->sect];
    int first = 0, n = pages(g->sect, &first), pg = ui.page - first;
    int32_t x;
    cv_begin(240, Y_PIC, GROUND);
    if (ui.whole) {
        put_s(put_n(t, (int32_t)(core.bpm * core.run + 0.5f), 0), " BPM");
        cv_text(X0, 0, &FONT_B, t, PALE);
        cv_text(232 - text_w(&FONT_T, RO_SKIN[ui.skin].name), 2, &FONT_T, RO_SKIN[ui.skin].name, SAND);
    } else {
        x = text_w(&FONT_XS, btn) + 8;
        cv_rect(X0, 1, x, 15, PALE);
        cv_text(X0 + 4, 1, &FONT_XS, btn, GROUND);
        cv_text(X0 + x + 7, 0, &FONT_B, g->name, PALE);
        if (n > 1) {
            put_n(put_s(put_n(t, pg + 1, 0), "/"), n, 0);
            cv_text(232 - text_w(&FONT_T, t), 2, &FONT_T, t, SAND);
        }
    }
    if (!ui.whole && g->sect == S_GLO && plat_cpu_pct())
        put_s(put_n(put_s(t, "CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
    else
        put_doing(t);
    cv_text(X0, Y_WHERE + 1, &FONT_XS, ui.note[0] ? ui.note : t, ui.note[0] ? PALE : SAND);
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
    static const char *const OUT[RO_LANES] = { "THE KICK IS OUT: BLACK 8", "THE STRINGS ARE OUT: BLACK 9", "THE RATTLE IS OUT: BLACK 10", "THE PIPE IS OUT: BLACK 11" };
    int l = id >= T_LKICK ? id - T_LKICK : id >= T_KTUNE && id <= T_FALLS ? L_KICK : (id >= T_TONE && id <= T_BREATH) || id == T_GRIP ? L_STRING : id >= T_LOOSE && id <= T_DDIRT ? L_DOG : id >= T_PIPE && id <= T_POFTEN ? L_PIPE : -1;
    if (ui.stop)
        return "STOPPED.  PLAY STARTS IT";
    if (l >= 0 && ui.mute >> l & 1)
        return OUT[l];
    if (id >= T_PIPE && id <= T_POFTEN)
        return "HEARD THE NEXT TIME IT IS KNOCKED";
    return 0;
}

static void draw_line(void)
{
    char t[72];
    const char *s;
    int w;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (ui.turned >= 0) {
        put_value(put_s(put_s(t, LABEL[ui.turned]), "  "), ui.turned, want[ui.turned]);
        s = ui.woke[0] ? ui.woke : quiet(ui.turned);
        if (!s && ui.edge)
            s = ui.edge < 0 ? "ALL THE WAY DOWN" : "ALL THE WAY UP";
        wrap(X0, 1, 226, &FONT_XS, 14, s ? s : SK_PAR[ui.turned].say, s ? WARN : PALE);
    } else {                             /* what is in the wheel */
        cv_rect(X0, 13, 224, 5, FAINT);
        w = (int)(224.0f * p_clamp(core.sp, 0.0f, 1.0f));
        cv_rect(X0, 13, w < 3 ? 3 : w, 5, BLOOD);
    }
    cv_blit(0, Y_LINE);
}

static float th_pos(int id, int v)       /* 0..1 along its dial */
{
    const sk_par *q = &SK_PAR[id];
    if (q->lo > 0 && q->hi > 8 * q->lo)
        return fm_log2f((float)v / (float)q->lo) / fm_log2f((float)q->hi / (float)q->lo);
    return (float)(v - q->lo) / (float)(q->hi - q->lo);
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
    int k, i, r;
    cv_begin(240, 240 - Y_DIAL, GROUND);
    for (k = 0; k < 4; k++) {
        int id = PAGE[ui.page].k[k], hot, at, mid = 0, to;
        const char *name;
        int32_t cx = 30 + 60 * k;
        if (id == -1)
            continue;
        if (id == CRANK) {
            hot = since(ui.crank_at) < 600 && ui.crank_at;
            at = to = (int)(135.0f * p_clamp(core.sp, 0.0f, 1.0f));
            name = "CRANK";
            put_n(t, (int32_t)(core.bpm * core.run + 0.5f), 0);
        } else {
            float x = (float)want[id] + ro_leans(&core, id);
            hot = ui.turned == id;
            at = (int)(135.0f * th_pos(id, want[id]) + 0.5f);
            x = p_clamp(x, (float)SK_PAR[id].lo, (float)SK_PAR[id].hi);
            to = (int)(135.0f * th_pos(id, (int)(x + (x < 0.0f ? -0.5f : 0.5f))) + 0.5f);
            mid = SK_PAR[id].lo == -SK_PAR[id].hi ? (int)(135.0f * th_pos(id, 0) + 0.5f) : 0;   /* one with a middle is lit from there */
            name = LABEL[id];
            put_value(t, id, want[id]);
        }
        cv_text(cx - text_w(&FONT_T, name) / 2, 0, &FONT_T, name, hot ? PALE : SAND);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, (i <= at && i >= mid) || (i >= at && i <= mid) ? (hot ? PALE : BLOOD) : RIM);
        if (to != at)                    /* where the drift has it just now: a thin line outside */
            for (i = at < to ? at : to; i <= (at < to ? to : at); i++)
                dial_dot(cx, 28, i, 29, 1, WARN);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, PALE);
        cv_text(cx - text_w(&FONT_T, t) / 2, 48, &FONT_T, t, PALE);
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
        cv_text(X0 + 76 * ((i + 1) % 3), 1 + 15 * ((i + 1) / 3), &FONT_T, t, i == 5 || i == 6 ? WARN : PALE);
    }
    cv_text(X0, 63, &FONT_XS, "ALGO: THE CRANK, ON EVERY PAGE", WARN);
    cv_text(X0, 81, &FONT_XS, "WHITE: THE OTHER STRING.  SEQ: THE RIM", PALE);
    cv_text(X0, 97, &FONT_XS, "REC: WHERE IT DRIFTED IS HOME NOW", PALE);
    for (i = 0; i < 14; i++) {
        int32_t x = X0 + 76 * (i % 3), y = 122 + 15 * (i / 3);
        cv_text(x, y, &FONT_T, BTN_IS[i], SAND);
        cv_text(x + text_w(&FONT_T, BTN_IS[i]) + 5, y, &FONT_T, btn_says(i), PALE);
    }
    cv_blit(0, Y_PIC);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, GROUND);
    ui.turned = -1;
    ui.redraw = 1;
    ui.hand_at = plat_ms();
}

void app_frame(void)
{
    input();
    ann_tick(plat_ms());
    if (ui.turned >= 0 && since(ui.turned_at) > 4000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.whole && since(ui.hand_at) > LOOK_MS && PAGE[ui.page].sect != S_EDIT && PAGE[ui.page].sect != S_SEQ) {
        ui.whole = 1;
        ui.redraw = 1;
    }
    if (since(ui.fresh) > 200) {         /* the words, the speed and what has drifted */
        ui.fresh = plat_ms();
        ui.redraw |= 2u;
    }
    if (!(ui.redraw & 1u) && since(ui.drawn_at) < 33)
        return;
    if (ui.redraw)
        draw_head();
    if (PAGE[ui.page].sect == S_EDIT) {
        if (ui.redraw & 1u)
            draw_keys();
        ui.drawn_at = plat_ms();
    } else if (ui.whole)
        draw_picture(206);
    else {
        draw_picture(Y_LINE - Y_PIC);
        if (ui.redraw) {
            draw_line();
            draw_dials();
        }
    }
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name; step; energy, speed (%); bpm; turns; page (from 1); whole; mute; stopped; skin; rim1..16; jumped (rattles so far, 0 or 1);
 * reach (values with a dial); wide (words too wide for their place); sound, clips, bad */
static int too_wide(void)
{
    int i, m, n = 0;
    char t[96];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++)
        if (text_w(&FONT_XS, SECT[PAGE[i].sect]) + 15 + text_w(&FONT_B, PAGE[i].name) + 22 > 224)
            WIDE(&FONT_B, PAGE[i].name, 0);
    for (i = 0; i < SK_DEEP; i++) {
        WIDE(&FONT_T, LABEL[i], 59);
        for (m = SK_PAR[i].lo; m <= SK_PAR[i].hi; m++) {
            put_value(t, i, m);
            if (text_w(&FONT_T, t) > 59) {
                WIDE(&FONT_T, t, 59);
                break;
            }
        }
        if (text_w(&FONT_XS, SK_PAR[i].say) > 420)   /* two lines, less what wrapping loses */
            WIDE(&FONT_XS, SK_PAR[i].say, 420);
    }
    for (i = 0; i < 11; i++)
        WIDE(&FONT_T, BLACK_IS[i], 58);
    WIDE(&FONT_XS, "THIS IS HOME NOW.  IT DRIFTS ON FROM HERE", 230);
    WIDE(&FONT_XS, "WHITE KEYS: HOW EASILY EACH PLACE RATTLES", 230);
    WIDE(&FONT_XS, "KEPT.  IT STARTS LIKE THIS NEXT TIME", 230);
    WIDE(&FONT_XS, "WHITE: THE OTHER STRING.  SEQ: THE RIM", 230);
    return n;
}

int app_expect(const char *what, int *got)
{
    int p, i, k, n = 0;
    for (p = 0; p < SK_DEEP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = core.v[p];
            return 1;
        }
    if (!strcmp(what, "step")) *got = shown_step;
    else if (!strcmp(what, "energy")) *got = (int)(100.0f * core.e + 0.5f);
    else if (!strcmp(what, "speed")) *got = (int)(100.0f * core.sp + 0.5f);
    else if (!strcmp(what, "running")) *got = core.run > 0.0f;
    else if (!strcmp(what, "bpm")) *got = (int)(core.bpm + 0.5f);
    else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "whole")) *got = ui.whole;
    else if (!strcmp(what, "mute")) *got = core.mute;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "skin")) *got = ui.skin;
    else if (!strcmp(what, "rim4")) *got = core.rim[3];
    else if (!strcmp(what, "jumped")) *got = core.struck[L_DOG] != 0;
    else if (!strcmp(what, "wide")) *got = too_wide();
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else if (!strcmp(what, "reach")) {
        for (p = 0; p < SK_DEEP; p++) {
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
