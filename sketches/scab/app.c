/* SPDX-License-Identifier: MPL-2.0 */
/* SCAB's app. The picture is the bar that plays: five sounds, each its own shape, sixteen columns. What sits where a remembered bar has it is
 * red; what was knocked loose is pale, with a thread to the place it is going back to. The strip under it is the memory: how much what
 * plays is like each of the four bars. Leave the dials alone for a while and the picture has the whole screen.
 *   WHITE KEYS    pick at that column. While one is held nothing heals. On SEQ: write that sound's bar by hand
 *   ALGO          right: one more hit loose. Left: one healed. On every page
 *   BLACK 1-4     the four bars: go there. SAVE, then one of them: remember what plays now there
 *   BLACK 5       held: a big knock. It heals when you let go.  6: heal now.  7-11: the five sounds, in and out
 *   HOME          the four big dials; again: how it hurts.  LFO memory  ENV kick  SEL bass, backbeat, hats, bell  FX walls  GLO time, levels
 *   PRESET        five skins: the same bars in another room.  SELECT: every page
 *   OCT-, OCT+    the bar before, the next one.  REC: stay like this.  ARP: the dials as they came.  PLAY: stop, start.  EDIT: the keys
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants and orders, app_render takes them at its block's start.
 * The words and the dials' drawing are sketches/thump/app.c's. */
#include "app.h"
#include "fastmath.h"

#define SET_MAGIC 0x31424353u            /* "SCB1" */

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

static struct { uint32_t magic; uint32_t taught; sc_bar bar[SC_MEM]; int16_t v[SK_DEEP]; uint8_t mute, skin; } set;

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_LFO, S_ENV, S_SEL, S_FX, S_GLO, S_SEQ, S_EDIT, NSECT };
static const char *const SECT[NSECT] = { "HOME", "LFO", "ENV", "SEL", "FX", "GLO", "SEQ", "EDIT" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_LFO, B_ENV, B_SEL, B_FX, B_GLO, B_SEQ, B_EDIT };
typedef struct { uint8_t sect; const char *name, *say; int8_t k[4]; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "THE BIG FOUR", "PICK AT IT WITH THE WHITE KEYS", { T_HEALS, T_ITCH, T_MURK, T_ROOM } },
    { S_HOME, "HOW IT HURTS", "WHAT A KNOCK DOES TO A HIT", { T_KNOCK, T_SORE, T_WANDER, T_SLIPS } },
    { S_LFO, "MEMORY", "WHAT IT DOES WHEN LEFT ALONE", { T_STAYS, T_SCARS, T_FORGETS, T_SWELLS } },
    { S_ENV, "KICK", "THE ONE THAT DOES NOT MOVE", { T_KTUNE, T_KKNOCK, T_KLENGTH, T_RUMBLE } },
    { S_SEL, "BASS", "TWO PARTS: LOW, AND GRAINY", { T_BTONE, T_BLENGTH, T_BBODY, T_BGLIDE } },
    { S_SEL, "BACKBEAT", "MOSTLY THE ROOM IT HITS", { T_STONE, T_SLENGTH, T_SWET, T_STHUD } },
    { S_SEL, "HATS", "OFF THE TILES, NO TWO ALIKE", { T_HTONE, T_HLENGTH, T_HWET, T_HVARY } },
    { S_SEL, "BELL", "DULL, WITH AN ECHO", { T_CTUNE, T_CLENGTH, T_CECHO, T_CMETAL } },
    { S_FX, "WALLS", "THE TILED ROOM, AND THE ECHO", { T_SIZE, T_RING, T_DUCK, T_AGAIN } },
    { S_GLO, "TIME", "HOW FAST, HOW CROOKED, HOW HIGH", { T_TEMPO, T_SWING, T_KEY, -1 } },
    { S_GLO, "LEVELS", "HOW LOUD EACH ONE IS", { T_LKICK, T_LBASS, T_LSNARE, T_LHAT } },
    { S_GLO, "MORE LEVELS", "THE BELL, AND THE HUM UNDER IT ALL", { T_LBELL, T_LHUM, -1, -1 } },
    { S_SEQ, "WRITE KICK", "WHITE KEYS: ON, LOUD, SOFT, OFF", { T_LKICK, T_KTUNE, T_KKNOCK, T_KLENGTH } },
    { S_SEQ, "WRITE BASS", "WHITE KEYS: ON, LOUD, SOFT, OFF", { T_LBASS, T_BTONE, T_BLENGTH, T_BGLIDE } },
    { S_SEQ, "WRITE BACKBEAT", "WHITE KEYS: ON, LOUD, SOFT, OFF", { T_LSNARE, T_STONE, T_SLENGTH, T_SWET } },
    { S_SEQ, "WRITE HATS", "WHITE KEYS: ON, LOUD, SOFT, OFF", { T_LHAT, T_HTONE, T_HLENGTH, T_HWET } },
    { S_SEQ, "WRITE BELL", "WHITE KEYS: ON, LOUD, SOFT, OFF", { T_LBELL, T_CTUNE, T_CLENGTH, T_CECHO } },
    { S_EDIT, "THE KEYS", "WHAT EVERY KEY DOES", { -1, -1, -1, -1 } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
static const char *const LABEL[SK_DEEP] = {
    "HEALS", "ITCH", "MURK", "ROOM", "KNOCK", "SORE", "STAYS", "SCARS", "FORGETS", "SWELLS", "SLIPS", "WANDER",
    "TUNE", "KNOCK", "LENGTH", "RUMBLE", "TONE", "LENGTH", "BODY", "GLIDE", "TONE", "LENGTH", "WET", "THUD",
    "TONE", "LENGTH", "WET", "VARY", "TUNE", "LENGTH", "ECHO", "METAL", "SIZE", "RING", "DUCK", "AGAIN",
    "KICK", "BASS", "BACKBEAT", "HATS", "BELL", "HUM", "TEMPO", "SWING", "KEY" };
static const char *const LANE[SC_LANES] = { "KICK", "BASS", "BACKBEAT", "HATS", "BELL" };

/* skins: what else the same bars can wear. The dials a skin doesn't name go back to where they came */
typedef struct { const char *name; struct { int8_t p; int16_t v; } d[14]; } skin_t;
static const skin_t SKIN[] = {
    { "SCAB", { { 0, 0 } } },
    { "BARE", { { T_MURK, 34 }, { T_ROOM, 14 }, { T_RING, 380 }, { T_SIZE, 60 }, { T_RUMBLE, 25 }, { T_SLENGTH, 60 }, { T_HLENGTH, 28 }, { T_BLENGTH, 60 }, { T_CECHO, 30 }, { T_LHUM, -300 }, { T_KKNOCK, 66 }, { T_LKICK, 20 }, { T_LBASS, 20 }, { 0, 0 } } },
    { "BRUISE", { { T_MURK, 78 }, { T_ROOM, 70 }, { T_RING, 2600 }, { T_SIZE, 150 }, { T_RUMBLE, 85 }, { T_LKICK, -20 }, { T_TEMPO, 108 }, { T_KTUNE, 340 }, { T_STHUD, 70 }, { T_SWELLS, 80 }, { T_KEY, -2 }, { T_LHUM, 40 }, { T_CMETAL, 10 }, { 0, 0 } } },
    { "GRISTLE", { { T_BBODY, 180 }, { T_BTONE, 720 }, { T_BGLIDE, 70 }, { T_CMETAL, 150 }, { T_CLENGTH, 90 }, { T_HVARY, 170 }, { T_HTONE, 3600 }, { T_STHUD, 0 }, { T_ROOM, 36 }, { T_SWING, 60 }, { T_KKNOCK, 72 }, { 0, 0 } } },
    { "FEVER", { { T_ROOM, 82 }, { T_RING, 4200 }, { T_CECHO, 130 }, { T_AGAIN, 72 }, { T_CLENGTH, 900 }, { T_SWET, 100 }, { T_HWET, 92 }, { T_SWELLS, 100 }, { T_BLENGTH, 190 }, { T_BGLIDE, 60 }, { T_TEMPO, 112 }, { T_SORE, 100 }, { 0, 0 } } },
};
#define NSKIN ((int)(sizeof SKIN / sizeof SKIN[0]))

#define X0 8
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 150
#define Y_DIAL 180
#define GROUND RGB(24, 13, 12)           /* warm and nearly black (lf1m, of black and cyan on the FM-1's own screen: "/really/ hard on the eyes") */
#define PALE RGB(255, 240, 218)
#define SAND RGB(206, 178, 156)
#define RIM RGB(78, 48, 44)
#define FAINT RGB(44, 25, 23)
#define BLOOD RGB(206, 32, 34)
#define DRY RGB(128, 26, 28)
#define WARN RGB(255, 138, 92)
#define LOOK_MS 9000                     /* the dials go after so long without a hand on one */

static struct {
    int32_t page, save, turned, skin, last_bar;
    uint32_t turned_at, note_at, drawn_at, spun_at, hand_at, btn, keys, ev_n, fresh;
    uint8_t redraw, seq_wait, wait, keep, stop, mute, knocking, whole;
    int8_t edge;
    char note[48], woke[48];
    uint8_t was[SC_LANES][16];           /* the bar as last drawn: what moved since is seen to move */
    float off[SC_LANES][16];             /* how far a hit still is from its place, columns */
    uint32_t hit[SC_LANES][16];
    sc_op op[80];
    int32_t ops, teach;                  /* teach: this bar goes to the store once the sound has it, or -1 */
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
        set.taught = 0;
        set.mute = 0;
        set.skin = 0;
        for (i = 0; i < SK_DEEP; i++)
            set.v[i] = SK_PAR[i].def;
    }
    sk_init(&core, 1u, sk_mem);
    for (i = 0; i < SK_DEEP; i++) {
        want[i] = (int16_t)(set.v[i] < SK_PAR[i].lo ? SK_PAR[i].lo : set.v[i] > SK_PAR[i].hi ? SK_PAR[i].hi : set.v[i]);
        applied[i] = -32768;
    }
    for (i = 0; i < SC_MEM; i++)
        if (set.taught >> i & 1u)
            sc_restore(&core, i, &set.bar[i]);
    ui.mute = set.mute & 31u;
    ui.skin = set.skin < NSKIN ? set.skin : 0;
    sc_do(&core, SC_MUTE, ui.mute, 0);
    ui.teach = -1;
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
        sc_do(&core, order[i].what, order[i].a, order[i].b);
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

static const char *every(int v, const uint8_t *in_bars)   /* a choice dial's place, in words */
{
    static char t[16];
    int n = in_bars ? in_bars[v] : SC_HEAL16[v];
    if (!n)
        return "NEVER";
    if (in_bars || n >= 16) {
        n = in_bars ? n : n / 16;
        put_s(put_n(t, n, 0), n == 1 ? " BAR" : " BARS");
    } else
        put_s(put_n(put_s(t, "1/"), 16 / n, 0), " BAR");
    return t;
}

static char *put_value(char *b, int id, int v)
{
    const sk_par *q = &SK_PAR[id];
    if (id == T_HEALS || id == T_ITCH)
        return put_s(b, every(v, id == T_ITCH ? SC_ITCHBARS : 0));
    if (id == T_SLIPS)
        return put_s(b, v ? "YES" : "NO");
    if (id == T_STAYS && !v)
        return put_s(b, "FOREVER");
    if ((id == T_FORGETS && !v) || (id == T_SCARS && !v))
        return put_s(b, id == T_SCARS ? "NONE" : "NEVER");
    if (id >= T_LKICK && id <= T_LHUM && v <= q->lo)
        return put_s(b, "OFF");
    if (id == T_RING && v >= 1000)
        return put_s(put_n(b, v / 100, 1), " S");
    if (id == T_BTONE || id == T_STONE || id == T_HTONE) {
        if (v >= 1000)
            return put_s(put_n(b, v / 100, 1), " KHZ");
    }
    if (q->lo < 0 && v > 0)
        *b++ = '+';
    b = put_n(b, v, q->dec);
    if (q->unit[0])
        b = put_s(put_s(b, q->unit[0] == '%' ? "" : " "), q->unit);
    if ((id == T_KNOCK || id == T_SCARS || id == T_STAYS || id == T_FORGETS) && v == 1)
        *--b = 0;                        /* "1 HIT" */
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
    if (ui.whole)
        ui.whole = 0;
    ui.redraw = 1;
}

static void go(int page)
{
    ui.page = (page + NPAGE) % NPAGE;
    ui.turned = -1;
    ui.save = 0;
    ui.note[0] = 0;
    touched();
    if (PAGE[ui.page].sect == S_SEQ)
        note("NOTHING HEALS WHILE YOU WRITE.  SAVE KEEPS", "");
    app_say(SECT[PAGE[ui.page].sect], PAGE[ui.page].name);
}

static void section(int s)               /* its first page; again: its next */
{
    int first = 0, n = pages(s, &first);
    go(PAGE[ui.page].sect == s && !ui.save && !ui.whole ? first + (ui.page - first + 1) % n : PAGE[ui.page].sect == s && !ui.save ? ui.page : first);
}

static void set_to(int id, int v)
{
    const sk_par *q = &SK_PAR[id];
    ui.edge = v < q->lo ? -1 : v > q->hi ? 1 : 0;
    want[id] = (int16_t)(v < q->lo ? q->lo : v > q->hi ? q->hi : v);
}

static void turn(int id, int32_t e)
{
    const sk_par *q;
    char t[48];
    int32_t dt = since(ui.spun_at);
    float most = dt < 30 ? 3.0f : dt < 60 ? 1.8f : 1.0f, w;
    int v, span, to;
    touched();
    if (id < 0) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    q = &SK_PAR[id];
    v = want[id];
    span = q->hi - q->lo;
    ui.woke[0] = 0;
    if (q->need && want[q->need - 1] == q->need_not) {   /* its sound hangs on another dial that is off: that comes up too */
        want[q->need - 1] = q->need_use;
        put_s(put_s(put_s(ui.woke, LABEL[q->need - 1]), " UP TOO"), ", SO YOU HEAR THIS");
    }
    if (span < 40 || id == T_TEMPO || id == T_SWING)
        to = v + (int)e;                 /* one with a few places goes a place a detent */
    else if (q->lo > 0 && q->hi > 8 * q->lo)   /* hertz and milliseconds: a part of what they are */
        w = (float)v * p_exp2(0.05f * most * (float)e), to = (int)(w + 0.5f), to = to == v ? v + (int)e : to;
    else
        w = 0.01f * (float)span * most * (float)e, to = v + (w > 0.0f ? w < 1.0f ? 1 : (int)w : w > -1.0f ? -1 : (int)w);
    if (q->lo < 0 && q->hi > 0 && ((v < 0 && to > 0) || (v > 0 && to < 0)))
        to = 0;                          /* the middle is where it came: not to be missed */
    set_to(id, to);
    ui.turned = id;
    ui.turned_at = ui.spun_at = plat_ms();
    ui.redraw = 1;
    put_value(t, id, want[id]);
    app_say(LABEL[id], t);
}

static void wear(int k)                  /* a skin */
{
    int i;
    ui.skin = k;
    for (i = T_MURK; i < SK_DEEP; i++)   /* (how it heals and itches stays as the hand has it) */
        if (!(i >= T_KNOCK && i <= T_FORGETS) && i != T_SLIPS && i != T_WANDER)
            want[i] = SK_PAR[i].def;
    want[T_SORE] = SK_PAR[T_SORE].def;
    for (i = 0; SKIN[k].d[i].p; i++)
        want[SKIN[k].d[i].p] = SKIN[k].d[i].v;
    ui.turned = -1;
}

static void keep_all(void)
{
    int i;
    for (i = 0; i < SK_DEEP; i++)
        set.v[i] = want[i];
    set.mute = ui.mute;
    set.skin = (uint8_t)ui.skin;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0)
        note("IT COULD NOT BE SAVED", "");
}

static void to_bar(int k)
{
    ui.keep = 0;
    ask(SC_PULL, k & 3, 0);
    if (core.at == k)
        note("IT IS IN ", sc_name(&core, k));
    else
        note("HEALING INTO ", sc_name(&core, k));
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
        ask(SC_STOP, ui.stop, 0);
        note(ui.stop ? "STOPPED" : "PLAYING", "");
        break;
    case B_REC:
        ui.keep = !ui.keep;
        ask(SC_KEEP, ui.keep, 0);
        note(ui.keep ? "IT STAYS LIKE THIS.  REC: LET IT GO ON" : "IT MOVES AGAIN", "");
        break;
    case B_ARP:
        if (ui.save) {                   /* on SAVE: yours are forgotten */
            for (i = 0; i < SC_MEM; i++)
                set.bar[i].from = -1;
            set.taught = 0;
            keep_all();
            ui.save = 0;
            note("YOUR BARS GO WHEN IT IS NEXT SWITCHED ON", "");
            break;
        }
        for (i = 0; i < SK_DEEP; i++)
            want[i] = SK_PAR[i].def;
        ui.skin = 0;
        ui.turned = -1;
        note("ALL THE DIALS AS THEY CAME", "");
        break;
    case B_OCTDN: to_bar(((core.at >= 0 ? core.at : core.to) + 3) % 4); break;
    case B_OCTUP: ui.keep = 0; ask(SC_ON, 0, 0); note("ON TO ANOTHER BAR", ""); break;
    case B_SAVE: ui.save = !ui.save; ui.turned = -1; ui.note[0] = 0; break;
    default: break;
    }
}

/* --------------------------------------------------- what each key does now --- */
static const char *const BLACK_IS[11] = { "BAR 1", "BAR 2", "BAR 3", "BAR 4", "KNOCK", "HEAL", "KICK", "BASS", "BACK", "HATS", "BELL" };
static const uint8_t BTN_AT[14] = { B_HOME, B_ENV, B_SEL, B_FX, B_LFO, B_GLO, B_SEQ, B_OCTDN, B_OCTUP, B_REC, B_ARP, B_SAVE, B_PLAY, B_EDIT };
static const char *const BTN_IS[14] = { "HOME", "ENV", "SEL", "FX", "LFO", "GLO", "SEQ", "OCT-", "OCT+", "REC", "ARP", "SAVE", "PLAY", "EDIT" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "BIG FOUR", "KICK", "SOUNDS", "WALLS", "MEMORY", "LEVELS", "WRITE", "BEFORE", "ONWARD", "STAY", "RESET", "KEEP IT", "STOP", "KEYS" };
    return BTN_AT[i] == B_PLAY && ui.stop ? "START" : BTN_AT[i] == B_REC && ui.keep ? "LET GO" : BTN_AT[i] == B_ARP && ui.save ? "FORGET" : SAYS[i];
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
    int i, seq = PAGE[ui.page].sect == S_SEQ && !ui.save, lane = ui.page - 12;
    for (i = 0; i < 16; i++) {
        int v = seq ? core.now.v[lane][i] : 0;
        b = put_who(b, 'w', i, seq ? (v > 0) + (v == 3) : 1);
        b = put_s(put_n(b, i + 1, 0), !seq ? "|PICK" : v == 0 ? "|-" : v == 1 ? "|SOFT" : v == 2 ? "|ON" : "|LOUD");
        *b++ = '\n';
    }
    for (i = 0; i < 11; i++) {
        b = put_who(b, 'k', i, i < 4 ? (core.at == i ? 2 : 1) : i < 6 ? 1 : !(ui.mute >> (i - 6) & 1u));
        if (i < 4)
            b = put_s(put_s(b, ui.save ? "KEEP IN|" : "GO TO|"), sc_name(&core, i));
        else if (i < 6)
            b = put_s(b, i == 4 ? "HOLD|KNOCK" : "HEAL|NOW");
        else
            b = put_s(put_s(b, BLACK_IS[i]), ui.mute >> (i - 6) & 1u ? "|OUT" : "|IN");
        *b++ = '\n';
    }
    for (i = 0; i < 14; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "PAGE\n");
    b = put_s(put_who(b, 'e', EN_ALGO, 1), "HEAL / LOOSEN\n");
    b = put_s(put_s(put_s(put_who(b, 'e', EN_PRESET, 1), "SKIN: "), SKIN[ui.skin].name), "\n");
    for (i = 0; i < 4; i++) {
        int id = PAGE[ui.page].k[i];
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id >= 0 && !ui.save)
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
    uint32_t lit = 1u << (ui.save ? B_SAVE : SECT_BTN[PAGE[ui.page].sect]), keys = 0, dim = 0;
    int k, l, s = shown_step, seq = PAGE[ui.page].sect == S_SEQ && !ui.save, lane = ui.page - 12;
    if (ui.stop ? plat_ms() / 400u & 1u : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    if (ui.keep)
        lit |= 1u << B_REC;
    for (k = 0; k < 16; k++) {
        int sore = 0, any = seq ? core.now.v[lane][k] > 0 : 0;
        for (l = 0; l < SC_LANES; l++)
            sore |= core.sore[l][k] > 0.0f;
        if (k == s || (!seq && sore))    /* the white keys show what is loose */
            keys |= 1u << WHITE[k];
        else if (seq ? any : 1)
            dim |= 1u << WHITE[k];
    }
    for (k = 0; k < 11; k++)
        if (k < 4 ? core.at == k || (core.at < 0 && core.to == k && plat_ms() / 200u & 1u) : k == 4 ? ui.knocking : k > 5 && !(ui.mute >> (k - 6) & 1u))
            keys |= 1u << BLACK[k];
        else if (k < 6)
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys;
    int32_t e;
    int k, seq, held = 0;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    seq = PAGE[ui.page].sect == S_SEQ && !ui.save;
    for (k = 0; k < 16; k++) {
        if (down >> WHITE[k] & 1u) {
            if (seq) {
                static const char *const NOW[4] = { "ON.  AGAIN: LOUD, SOFT, OFF", "OFF", "LOUD", "SOFT" };
                touched();
                note(NOW[core.now.v[ui.page - 12][k] & 3u], "");
                ask(SC_CELL, ui.page - 12, k);
            } else {
                ask(SC_POKE, k, -1);
                note("PICKED.  LET GO AND IT HEALS", "");
            }
        }
        held |= !seq && (keys >> WHITE[k] & 1u);
    }
    for (k = 0; k < 4; k++)
        if (down >> BLACK[k] & 1u) {
            if (ui.save) {
                ask(SC_TEACH, k, 0);
                ui.teach = k;
                ui.save = 0;
                touched();
            } else
                to_bar(k);
        }
    if (down >> BLACK[4] & 1u) {
        ask(SC_KNOCK, want[T_KNOCK], 0);
        note("KNOCKED.  IT HEALS WHEN YOU LET GO", "");
    }
    ui.knocking = (uint8_t)(keys >> BLACK[4] & 1u);
    held |= ui.knocking;
    if (down >> BLACK[5] & 1u) {
        ask(SC_HEAL_ALL, 0, 0);
        note("HEALED", "");
    }
    for (k = 0; k < SC_LANES; k++)
        if (down >> BLACK[6 + k] & 1u) {
            ui.mute ^= (uint8_t)(1u << k);
            ask(SC_MUTE, ui.mute, 0);
            note(LANE[k], ui.mute >> k & 1u ? " OUT" : " IN");
        }
    if ((held || seq) != ui.wait) {      /* a hand holds it open, or is writing */
        ui.wait = (uint8_t)(held || seq);
        ask(SC_WAIT, ui.wait, 0);
    }
    if ((e = plat_enc(EN_SELECT)) != 0)
        go(ui.whole ? ui.page : ui.page + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_ALGO)) != 0) {  /* the one wheel that is the whole idea */
        k = e > 0 ? (int)e : (int)-e;
        k = k > 8 ? 8 : k;
        ask(e > 0 ? SC_KNOCK : SC_HEAL, k, 0);
        note(e > 0 ? "ONE MORE HIT LOOSE" : core.left ? "ONE HEALED" : "NOTHING LEFT TO HEAL", "");
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        touched();
        wear((ui.skin + (e > 0 ? 1 : NSKIN - 1)) % NSKIN);
        note("SKIN: ", SKIN[ui.skin].name);
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(ui.save ? -1 : PAGE[ui.page].k[k], e);
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static uint16_t blend(uint16_t a, uint16_t b, float t)   /* 565, however its bytes lie: the platform's own order is only undone here */
{
    static const uint8_t C[4][3] = { { 128, 26, 28 }, { 206, 32, 34 }, { 255, 96, 70 }, { 255, 240, 218 } };   /* dry, blood, struck, pale */
    const uint8_t *p = C[a & 3u], *q = C[b & 3u];
    t = p_clamp(t, 0.0f, 1.0f);
    return RGB((int)((float)p[0] + t * (float)(q[0] - p[0])), (int)((float)p[1] + t * (float)(q[1] - p[1])), (int)((float)p[2] + t * (float)(q[2] - p[2])));
}

/* each sound its own solid shape, r its half height */
static void shape(int lane, int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y, w, k;
    float rr = (float)(r * r);
    for (y = -r; y <= r; y++) {
        float d = p_sqrt(rr + 0.6f * (float)r - (float)(y * y) > 0.0f ? rr + 0.6f * (float)r - (float)(y * y) : 0.0f);
        w = (int32_t)d;
        switch (lane) {
        case L_KICK:                     /* a ball */
            cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
            break;
        case L_BASS:                     /* a drop: the lower half a ball, over it a point */
            if (y < 0)
                w = (y + r) * 95 / 100;
            w = (int32_t)(0.8f * (float)w);
            cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
            break;
        case L_SNARE:                    /* a ring */
            k = r * 55 / 100;
            if (y > -k && y < k) {
                int32_t in = (int32_t)p_sqrt((float)(k * k - y * y));
                cv_rect(cx - w, cy + y, w - in + 1, 1, c);
                cv_rect(cx + in, cy + y, w - in + 1, 1, c);
            } else
                cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
            break;
        case L_HAT:                      /* a thin disc, tilted */
            w = (int32_t)(0.30f * d) + 1;
            cv_rect(cx - w - y * 55 / 100, cy + y, 2 * w, 1, c);
            break;
        default:                         /* a plate, on its corner */
            w = r - (y < 0 ? -y : y);
            cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
            break;
        }
    }
}

static void moved(void)                  /* what has gone and what has come in a lane since the last picture: that hit went from there to here */
{
    int l, s, k;
    for (l = 0; l < SC_LANES; l++) {
        uint32_t gone = 0, come = 0;
        for (s = 0; s < 16; s++) {
            uint8_t v = core.now.v[l][s];
            if (v && !ui.was[l][s]) come |= 1u << s;
            if (!v && ui.was[l][s]) gone |= 1u << s;
            ui.was[l][s] = v;
        }
        for (s = 0; s < 16; s++)
            if (come >> s & 1u) {
                int best = -1;
                for (k = 0; k < 16; k++)
                    if (gone >> k & 1u && (best < 0 || (k > s ? k - s : s - k) < (best > s ? best - s : s - best)))
                        best = k;
                ui.off[l][s] = best < 0 ? 0.0f : (float)(best - s) + (gone >> best & 1u ? ui.off[l][best] : 0.0f);
                if (best >= 0)
                    gone &= ~(1u << best), ui.off[l][best] = 0.0f;
            }
        for (s = 0; s < 16; s++)
            ui.off[l][s] = ui.off[l][s] > -0.04f && ui.off[l][s] < 0.04f ? 0.0f : 0.72f * ui.off[l][s];
    }
}

static int32_t gauge(float like) { return (int32_t)(52.0f * p_clamp(0.15f + 0.85f * like, 0.03f, 1.0f)); }

static void strip(int32_t y)             /* the memory: the four bars, and how much this is like each */
{
    int m, to = core.to & 3, at = core.at;
    for (m = 0; m < SC_MEM; m++) {
        int32_t x = 60 * m + 4;
        const char *n = sc_name(&core, m);
        uint16_t c = m == at ? PALE : m == to ? WARN : SAND;
        cv_text(x + 26 - text_w(&FONT_T, n) / 2, y, &FONT_T, n, c);
        cv_rect(x, y + 16, 52, 5, FAINT);
        cv_rect(x, y + 16, gauge(core.like[m]), 5, m == at ? BLOOD : m == to ? WARN : DRY);
    }
}

static void draw_picture(int32_t h, int32_t foot)   /* h: the lanes' height; foot: the strip's under them, or 0 */
{
    int l, s, i, step = shown_step;
    int32_t lane = h / SC_LANES, r0 = lane * 40 / 100;
    uint32_t now = core.now_n;
    cv_begin(240, (uint32_t)(h + foot), GROUND);
    if (step >= 0)                       /* where it is */
        cv_rect(X0 + 14 * step, 0, 14, h, FAINT);
    for (s = 0; s < 4; s++)
        cv_rect(X0 + 56 * s, h - 2, 1, 2, RIM);
    ui.ops = sc_plan(&core, core.to & 3, ui.op, 80);
    moved();
    for (i = 0; i < ui.ops; i++) {       /* where the loose ones belong, and the thread there */
        const sc_op *q = &ui.op[i];
        int32_t y = lane * q->lane + lane / 2, a = X0 + 14 * q->from + 7, b = X0 + 14 * q->to + 7, x;
        if (q->kind >= 2)
            continue;
        if (q->kind == 0 && a != b)
            for (x = a < b ? a : b; x < (a < b ? b : a); x += 4)
                cv_rect(x, y, 2, 1, RIM);
        cv_rect(b - 3, y - 3, 7, 1, RIM); cv_rect(b - 3, y + 3, 7, 1, RIM);
        cv_rect(b - 3, y - 3, 1, 7, RIM); cv_rect(b + 3, y - 3, 1, 7, RIM);
    }
    for (l = 0; l < SC_LANES; l++) {
        int out = ui.mute >> l & 1;
        for (s = 0; s < 16; s++) {
            int v = core.now.v[l][s];
            int32_t age, r, x, y;
            float a, sore = core.sore[l][s];
            if (!v)
                continue;
            age = core.struck[l][s] ? (int32_t)(now - core.struck[l][s]) : 1 << 30;
            a = age < 8000 ? 1.0f - (float)age * (1.0f / 8000.0f) : 0.0f;
            r = r0 * (v == 1 ? 62 : v == 2 ? 84 : 100) / 100 + (int32_t)(a * (0.25f * (float)r0 + 1.0f));
            r = l == L_HAT ? r : r > 9 + (h > 130 ? 2 : 0) ? 9 + (h > 130 ? 2 : 0) + (int32_t)(3.0f * a) : r;
            x = X0 + 7 + (int32_t)(14.0f * ((float)s + ui.off[l][s]) + 0.5f);
            y = lane * l + lane / 2;
            if (l == L_BASS)             /* a drop hangs as high as its note */
                y -= core.now.note[s] * lane / 48;
            if (sore > 0.0f)             /* and a loose one doesn't sit still */
                y += (int32_t)(2.6f * p_sin((plat_ms() + (uint32_t)(977 * s + 431 * l)) * 7000000u));
            shape(l, x, y, r, out ? RIM : sore > 0.0f ? blend(3, 2, a) : blend(a > 0.0f ? 1 : 0, 2, a > 0.0f ? a : 0.0f));
        }
    }
    if (foot)
        strip(h + 6);
    cv_blit(0, Y_PIC);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------ values --- */
static char *put_next(char *t)           /* where it is going, and when */
{
    int bars, n = sc_next(&core, &bars);
    if (ui.stop)
        return put_s(t, "STOPPED.  PLAY STARTS IT");
    if (ui.keep)
        return put_s(t, "STAYS LIKE THIS.  REC LETS GO");
    if (ui.wait)
        return put_s(t, "HELD OPEN");
    if (core.at < 0) {
        t = put_s(put_s(put_s(t, "HEALING INTO "), sc_name(&core, core.to & 3)), ", ");
        return put_s(put_n(t, core.left, 0), " TO GO");
    }
    if (n < 0)
        return put_s(t, "IT STAYS HERE");
    t = put_s(put_s(t, "NEXT "), sc_name(&core, n));
    if (bars < 1)
        return put_s(t, " NOW");
    return put_s(put_n(put_s(t, " IN "), bars, 0), bars == 1 ? " BAR" : " BARS");
}

static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    const char *btn = ui.save ? "SAVE" : SECT[g->sect];
    int first = 0, n = pages(g->sect, &first), pg = ui.page - first;
    int32_t x;
    cv_begin(240, Y_PIC, GROUND);
    if (ui.whole) {
        cv_text(X0, 0, &FONT_B, core.at >= 0 ? sc_name(&core, core.at) : "LOOSE", core.at >= 0 ? PALE : WARN);
        cv_text(232 - text_w(&FONT_T, SKIN[ui.skin].name), 2, &FONT_T, SKIN[ui.skin].name, RIM);
        put_next(t);
        cv_text(X0, Y_WHERE + 1, &FONT_XS, ui.note[0] ? ui.note : t, ui.note[0] ? PALE : SAND);
        cv_blit(0, 0);
        return;
    }
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, 1, x, 15, PALE);
    cv_text(X0 + 4, 1, &FONT_XS, btn, GROUND);
    cv_text(X0 + x + 7, 0, &FONT_B, ui.save ? "REMEMBER THIS" : g->name, PALE);
    if (n > 1 && !ui.save) {
        put_n(put_s(put_n(t, pg + 1, 0), "/"), n, 0);
        cv_text(232 - text_w(&FONT_T, t), 2, &FONT_T, t, SAND);
    }
    if (ui.save)
        put_s(t, "BLACK 1 TO 4: WHERE.  SAVE: CANCEL");
    else if (g->sect == S_GLO && plat_cpu_pct())
        put_s(put_n(put_s(t, "CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
    else
        put_next(t);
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
    static const uint8_t WHO[] = { T_KTUNE, T_BTONE, T_STONE, T_HTONE, T_CTUNE, T_SIZE };
    static const char *const OUT[SC_LANES] = { "THE KICK IS OUT: BLACK 7", "THE BASS IS OUT: BLACK 8", "THE BACKBEAT IS OUT: BLACK 9", "THE HATS ARE OUT: BLACK 10", "THE BELL IS OUT: BLACK 11" };
    int l;
    if (ui.stop)
        return "STOPPED.  PLAY STARTS IT";
    for (l = 0; l < SC_LANES; l++)
        if (ui.mute >> l & 1 && ((id >= WHO[l] && id < WHO[l + 1]) || id == T_LKICK + l))
            return OUT[l];
    if (id == T_SLIPS || id == T_KNOCK || id == T_WANDER || id == T_SORE)
        return "HEARD AT THE NEXT KNOCK: HOLD BLACK 5";
    return 0;
}

static void draw_line(void)
{
    char t[72];
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (ui.turned >= 0 && !ui.save) {
        put_value(put_s(put_s(t, LABEL[ui.turned]), "  "), ui.turned, want[ui.turned]);
        s = ui.woke[0] ? ui.woke : quiet(ui.turned);
        if (!s && ui.edge)
            s = ui.edge < 0 ? "ALL THE WAY DOWN" : "ALL THE WAY UP";
        wrap(X0, 0, 226, &FONT_XS, 14, s ? s : SK_PAR[ui.turned].say, s ? WARN : PALE);
    } else
        strip(3);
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
    if (ui.save) {
        wrap(X0, 2, 226, &FONT_XS, 16, "THE BAR AS IT PLAYS NOW, LOOSE HITS AND ALL, AND EVERY DIAL. ARP: FORGET THE ONES YOU KEPT", PALE);
        cv_blit(0, Y_DIAL);
        return;
    }
    for (k = 0; k < 4; k++) {
        int id = PAGE[ui.page].k[k], hot, at, mid;
        int32_t cx = 30 + 60 * k;
        if (id < 0)
            continue;
        hot = ui.turned == id;
        at = (int)(135.0f * th_pos(id, want[id]) + 0.5f);
        mid = SK_PAR[id].lo == -SK_PAR[id].hi || id == T_CTUNE ? (int)(135.0f * th_pos(id, 0) + 0.5f) : 0;   /* one with a middle is lit from there */
        cv_text(cx - text_w(&FONT_T, LABEL[id]) / 2, 0, &FONT_T, LABEL[id], hot ? PALE : SAND);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, (i <= at && i >= mid) || (i >= at && i <= mid) ? (hot ? PALE : BLOOD) : RIM);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, PALE);
        put_value(t, id, want[id]);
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
        cv_text(X0 + 76 * ((i + 1) % 3), 1 + 15 * ((i + 1) / 3), &FONT_T, t, i == 4 ? WARN : PALE);
    }
    cv_text(X0, 63, &FONT_XS, "HOLD 5: IT HEALS WHEN YOU LET GO", WARN);
    cv_text(X0, 81, &FONT_XS, "WHITE: PICK THERE.  ON SEQ: WRITE", PALE);
    cv_text(X0, 97, &FONT_XS, "ALGO: LOOSEN, HEAL.  PRESET: SKIN", PALE);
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
    if (ui.teach >= 0 && order_out == order_in) {   /* the sound has learned it: now it can be kept */
        int k = ui.teach, i, l;
        ui.teach = -1;
        for (i = 0; i < 16; i++) {
            for (l = 0; l < SC_LANES; l++)
                set.bar[k].v[l][i] = core.base[k].v[l][i];
            set.bar[k].note[i] = core.base[k].note[i];
        }
        for (i = 0; i < 4; i++)
            set.bar[k].tint[i] = core.base[k].tint[i];
        set.bar[k].from = -1;
        set.taught |= 1u << k;
        note("REMEMBERED AS BAR ", k == 0 ? "1" : k == 1 ? "2" : k == 2 ? "3" : "4");
        keep_all();
    }
    if (ui.turned >= 0 && since(ui.turned_at) > 4000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.whole && !ui.save && since(ui.hand_at) > LOOK_MS && PAGE[ui.page].sect != S_EDIT && PAGE[ui.page].sect != S_SEQ) {
        ui.whole = 1;
        ui.redraw = 1;
    }
    if (ui.ev_n != core.ev_n || since(ui.fresh) > 500) {   /* the words and the strip follow the healing */
        ui.ev_n = core.ev_n;
        ui.fresh = plat_ms();
        ui.redraw |= 2u;
    }
    if (!(ui.redraw & 1u) && since(ui.drawn_at) < 33)
        return;
    if (ui.redraw)
        draw_head();
    if (PAGE[ui.page].k[0] < 0 && !ui.save) {
        if (ui.redraw & 1u)
            draw_keys();
        ui.drawn_at = plat_ms();
    } else if (ui.whole)
        draw_picture(172, 34);
    else {
        draw_picture(Y_LINE - Y_PIC, 0);
        if (ui.redraw)
            draw_line();
        if (ui.redraw & 1u)
            draw_dials();
    }
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name; step; bar (the one it is in, 1..4, 0: on its way); to; left; loose (hits knocked and not back); page
 * (from 1); whole; mute; stopped; keep; taught; skin; reach (values with a dial); wide (words too wide for their place); sound, clips, bad */
static int too_wide(void)
{
    int i, m, n = 0;
    char t[96];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++)
        if (text_w(&FONT_XS, SECT[PAGE[i].sect]) + 15 + text_w(&FONT_B, PAGE[i].name) + 22 > 224)
            WIDE(&FONT_B, PAGE[i].name, 0);
    for (i = 0; i < SC_POOLN; i++) {
        WIDE(&FONT_T, SC_POOL[i].name, 56);
        put_s(put_s(put_s(t, "NEXT "), SC_POOL[i].name), " IN 128 BARS");
        WIDE(&FONT_XS, t, 230);
        put_s(put_s(put_s(t, "HEALING INTO "), SC_POOL[i].name), ", 24 TO GO");
        WIDE(&FONT_XS, t, 230);
    }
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
        WIDE(&FONT_T, BLACK_IS[i], 60);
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
    else if (!strcmp(what, "bar")) *got = core.at + 1;
    else if (!strcmp(what, "to")) *got = core.to + 1;
    else if (!strcmp(what, "left")) *got = core.left;
    else if (!strcmp(what, "loose")) {
        for (i = 0; i < SC_LANES; i++)
            for (k = 0; k < 16; k++)
                n += core.sore[i][k] > 0.0f;
        *got = n;
    } else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "whole")) *got = ui.whole;
    else if (!strcmp(what, "mute")) *got = core.mute;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "keep")) *got = core.keep;
    else if (!strcmp(what, "waiting")) *got = core.waiting;
    else if (!strcmp(what, "taught")) *got = (int)set.taught;
    else if (!strcmp(what, "skin")) *got = ui.skin;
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
