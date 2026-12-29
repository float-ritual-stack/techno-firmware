/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS' app. The screen is the four panes: a dot in each, the path its take goes round, and which two knobs have hold of it.
 *   K1 K2         the pane under the left hand: across, and up.  K3 K4: the one under the right
 *   SELECT        the two on top, or the two below.  BLACK 1-4: that pane, under the hand on its side
 *   REC           waits for the first turn, and records; again: it goes round. Or hold it, fiddle, and let go
 *   ALGO          how fast the last touched pane goes round.  PRESET: what is in it
 *   BLACK 5-8     each pane's loop: stand still, go on.  9: all start over on the one.  10, 11: all of them slower, faster
 *   WHITE KEYS    hold the last touched pane at that 16th of its take
 *   OCT-, OCT+    undo the last take; let go of a loop.  ARP: a take thrown for you.  SAVE: keep it all; held: as it came
 *   HOME panes  LFO the loop  EDIT what the pane moves  SEL levels  FX room  GLO time, groove  PLAY stop, start  SEQ the keys
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants and orders, app_render takes them at its block's start. It reads
 * the tape only on the side that plays; the interrupt writes the other. The words and the dials' drawing are sketches/scab/app.c's. */
#include "app.h"
#include "fastmath.h"

#define SET_MAGIC 0x32525451u            /* "QTR2" */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];
#define ORDERS 128u
static volatile struct { uint8_t what; int8_t a; int16_t b; } order[ORDERS];
static volatile uint32_t order_in, order_out;
enum { Q_DIAL = Q_CMDS };                /* value a to b, not a turn */
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

#define KEPT 256                         /* points of a take in the store: a longer one is thinned out */
static struct {
    uint32_t magic;
    int16_t v[SK_DEEP];
    struct { uint8_t what[2], speed, way, size, smooth, loop, held; uint16_t len; int8_t off[2]; uint8_t pt[KEPT][2]; } p[QT_PANES];
    uint8_t fit, hand[2];
} set;

/* ------------------------------------------------------------------- pages --- */
enum { D_SPEED = 100, D_WAY, D_SIZE, D_SMOOTH, D_X, D_Y, D_THING, D_FIT, D_END };   /* the dials that are not values of the sound: the pane's */
enum { S_HOME, S_LFO, S_EDIT, S_SEL, S_FX, S_GLO, S_SEQ, NSECT };
static const char *const SECT[NSECT] = { "HOME", "LFO", "EDIT", "SEL", "FX", "GLO", "SEQ" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_LFO, B_EDIT, B_SEL, B_FX, B_GLO, B_SEQ };
typedef struct { uint8_t sect; const char *name; int8_t k[4]; } page_t;   /* -1: no dial */
static const page_t PAGE[] = {
    { S_HOME, "THE PANES", { -1, -1, -1, -1 } },
    { S_LFO, "THIS LOOP", { D_SPEED, D_WAY, D_SIZE, D_SMOOTH } },
    { S_EDIT, "IN THIS PANE", { D_X, D_Y, D_THING, -1 } },
    { S_SEL, "HOW LOUD", { T_LKICK, T_LLOW, T_LHATS, T_LVOICE } },
    { S_SEL, "HOW LOUD", { T_LPIPE, T_LAIR, T_MANY, -1 } },
    { S_FX, "ROOM AND LID", { T_ROOM, T_AGAIN, T_LID, T_RING } },
    { S_GLO, "TIME", { T_TEMPO, T_KEY, T_GROOVE, D_FIT } },
    { S_SEQ, "THE KEYS", { -1, -1, -1, -1 } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define P_KEYS (NPAGE - 1)
static const char *const LABEL[SK_DEEP] = {   /* on a dial; WHOLE, below, says whose */
    "LID", "RING", "LOW TONE", "LOW PUSH", "HAT TONE", "HAT LEN", "HATS", "HAT TURN", "NOTE", "VOICE LEN", "VOICES", "VOICE TURN",
    "METAL", "METAL RING", "HITS", "AIR TONE", "KICK LEN", "KICK PUSH", "KICK TUNE", "ROOM", "ECHO",
    "KICK", "LOW", "HATS", "VOICE", "METAL", "AIR", "TEMPO", "KEY", "GROOVE", "AT ONCE" };
static const char *const WHOLE[SK_DEEP] = {
    "LID", "LID RING", "LOW TONE", "LOW PUSH", "HAT TONE", "HAT LENGTH", "HOW MANY HATS", "HATS START AT", "VOICE NOTE", "VOICE LENGTH",
    "HOW MANY NOTES", "VOICE STARTS AT", "METAL PITCH", "METAL RING", "HOW MANY HITS", "AIR TONE", "KICK LENGTH", "KICK PUSH", "KICK TUNE",
    "ROOM", "ECHO", "KICK LEVEL", "LOW LEVEL", "HATS LEVEL", "VOICE LEVEL", "METAL LEVEL", "AIR LEVEL", "TEMPO", "KEY", "GROOVE", "HOW MANY AT ONCE" };
static const char *const SHORT[QT_PANED] = {   /* along a pane's edges */
    "OPEN", "RING", "TONE", "PUSH", "TONE", "LENGTH", "MANY", "START", "NOTE", "LENGTH", "MANY", "START", "PITCH", "RING", "MANY", "TONE",
    "LENGTH", "PUSH", "TUNE", "ROOM", "ECHO", "KICK", "LOW", "HATS", "VOICE", "METAL", "AIR" };
static const char *const PLABEL[D_END - D_SPEED] = { "SPEED", "GOES", "SIZE", "SMOOTH", "ACROSS", "UP", "BOTH", "LOOPS" };
static const char *const PSAY[D_END - D_SPEED] = {
    "HOW FAST THIS PANE GOES ROUND WHAT YOUR HAND DID", "FORWARD, BACKWARD, THERE AND BACK, OR IN JUMPS",
    "HOW BIG THE MOVE IS.  100 IS WHAT YOUR HAND DID", "ROUNDS THE CORNERS OFF THE MOVE", "WHAT LEFT AND RIGHT MOVES IN THIS PANE",
    "WHAT UP AND DOWN MOVES IN THIS PANE", "ACROSS AND UP TOGETHER, IN PAIRS THAT GO WELL",
    "FREE: LOOPS DRIFT APART.  BARS: WHOLE BARS EACH" };
static const char *const WAY[QT_WAYS] = { "FORWARD", "BACKWARD", "TO AND FRO", "IN JUMPS" };

#define X0 8
#define Y_NOTE 17
#define Y_PIC 34
#define PANE_W 116
#define PANE_H 86
#define Y_LINE 212
#define Y_DIAL 180
#define GROUND RGB(18, 15, 20)
#define PALE RGB(255, 242, 222)
#define SAND RGB(196, 180, 170)
#define RIM RGB(80, 68, 78)
#define FAINT RGB(36, 30, 38)
#define RED RGB(255, 74, 58)
#define WARN RGB(255, 168, 96)
static const uint8_t HUE[QT_PANES][3] = { { 255, 176, 84 }, { 255, 112, 92 }, { 196, 214, 112 }, { 200, 172, 255 } };   /* amber, coral, moss, lilac */

static struct {
    int32_t page, turned, tpane, at, tried;
    uint32_t turned_at, note_at, drawn_at, spun_at, btn, keys, rec_at, save_at;
    uint8_t hand[2], redraw, stop, edge, rec_was, rec_new, finger, saving;
    char note[56];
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
    order[i % ORDERS].b = (int16_t)b;
    order_in = i + 1u;
}

static int within(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

void app_init(void)
{
    static qt_pt back[KEPT];
    int i, k, ok = plat_store_size(OBJ_SETTINGS) == (int)sizeof set && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && set.magic == SET_MAGIC;
    sk_init(&core, 1u, sk_mem);
    ui.hand[0] = 0;
    ui.hand[1] = 1;
    if (!ok)
        return;
    for (i = 0; i < QT_PANES; i++) {     /* (the panes first: a value then finds the one that has it) */
        qt_do(&core, Q_ERASE, i, 0);
        for (k = 0; k < 2; k++)
            qt_do(&core, Q_WHAT, 2 * i + k, set.p[i].what[k]);
        qt_do(&core, Q_SPEED, i, set.p[i].speed);
        qt_do(&core, Q_WAY, i, set.p[i].way);
        qt_do(&core, Q_SIZE, i, within(set.p[i].size, 0, 200));
        qt_do(&core, Q_SMOOTH, i, within(set.p[i].smooth, 0, 100));
    }
    for (i = 0; i < SK_DEEP; i++)
        sk_deep(&core, i, set.v[i]);
    for (i = 0; i < QT_PANES; i++) {
        int n = within(set.p[i].len, 0, QT_MAX), m = n < KEPT ? n : KEPT, j;
        if (!set.p[i].loop || n < QT_LEAST)
            continue;
        for (j = 0; j < m; j++) {
            back[j].x = (int16_t)(set.p[i].pt[j][0] * 80);
            back[j].y = (int16_t)(set.p[i].pt[j][1] * 80);
        }
        qt_stretch(&core, i, back, m, n);
        for (k = 0; k < 2; k++)
            core.p[i].off[k] = 0.01f * (float)set.p[i].off[k];
        qt_do(&core, Q_HOLD, i, set.p[i].held);
    }
    for (i = 0; i < QT_PANES; i++)
        core.p[i].had = 0;
    qt_do(&core, Q_FIT, set.fit, 0);
    for (i = 0; i < 2; i++)
        ui.hand[i] = (uint8_t)((set.hand[i] & 2u) + (uint32_t)i);
    ui.at = ui.hand[0];
}

static void keep_all(void)
{
    int i, j, k;
    set.magic = SET_MAGIC;
    for (i = 0; i < SK_DEEP; i++)
        set.v[i] = (int16_t)(core.want[i] + (core.want[i] < 0.0f ? -0.5f : 0.5f));
    for (i = 0; i < QT_PANES; i++) {
        const qt_pane *q = &core.p[i];
        int side = q->side & 1, n = q->len[side], m = n < KEPT ? n : KEPT;
        for (k = 0; k < 2; k++) {
            set.p[i].what[k] = q->what[k];
            set.p[i].off[k] = (int8_t)(100.0f * q->off[k]);
        }
        set.p[i].speed = q->speed; set.p[i].way = q->way; set.p[i].size = q->size; set.p[i].smooth = q->smooth;
        set.p[i].loop = q->loop; set.p[i].held = q->held;
        set.p[i].len = (uint16_t)n;
        for (j = 0; j < m; j++) {
            const qt_pt *t = &core.tape[i][side][m > 1 ? j * (n - 1) / (m - 1) : 0];
            set.p[i].pt[j][0] = (uint8_t)((t->x + 40) / 80);
            set.p[i].pt[j][1] = (uint8_t)((t->y + 40) / 80);
        }
    }
    set.fit = core.fit;
    set.hand[0] = ui.hand[0];
    set.hand[1] = ui.hand[1];
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    while (order_out != order_in) {
        i = order_out % ORDERS;
        if (order[i].what == Q_DIAL)
            sk_deep(&core, order[i].a, order[i].b);
        else
            qt_do(&core, order[i].what, order[i].a, order[i].b);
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

static void note(const char *a, const char *b)
{
    put_s(put_s(ui.note, a), b);         /* (55 letters at most) */
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

static char *put_speed(char *b, int s)
{
    b = put_n(b, QT_SPEED[s].num, 0);
    return QT_SPEED[s].den > 1 ? put_n(put_s(b, "/"), QT_SPEED[s].den, 0) : put_s(b, "X");
}

static const char *thing_of(int pane)    /* the pair in it, or its two when they are no pair */
{
    static char t[28];
    const qt_pane *q = &core.p[pane];
    int i;
    for (i = 0; i < QT_THINGS; i++)
        if (QT_THING[i].x == q->what[0] && QT_THING[i].y == q->what[1])
            return QT_THING[i].name;
    put_s(put_s(put_s(t, LABEL[q->what[0]]), "+"), LABEL[q->what[1]]);
    return text_w(&FONT_T, t) <= PANE_W - 30 ? t : "YOUR OWN";
}

static int dial(int id)                  /* where a dial stands */
{
    const qt_pane *q = &core.p[ui.at];
    int i;
    switch (id) {
    case D_SPEED: return q->speed;
    case D_WAY: return q->way;
    case D_SIZE: return q->size;
    case D_SMOOTH: return q->smooth;
    case D_X: case D_Y: return q->what[id - D_X];
    case D_THING:
        for (i = 0; i < QT_THINGS && (QT_THING[i].x != q->what[0] || QT_THING[i].y != q->what[1]); i++) { }
        return i < QT_THINGS ? i : -1;
    case D_FIT: return core.fit;
    default: return (int)(core.want[id] + (core.want[id] < 0.0f ? -0.5f : 0.5f));
    }
}
static int lo_of(int id) { return id >= 100 ? 0 : SK_PAR[id].lo; }
static int hi_of(int id)
{
    static const uint8_t HI[D_END - D_SPEED] = { QT_SPEEDS - 1, QT_WAYS - 1, 200, 100, QT_PANED - 1, QT_PANED - 1, QT_THINGS - 1, 1 };
    return id >= 100 ? HI[id - 100] : SK_PAR[id].hi;
}
static const char *label(int id) { return id >= 100 ? PLABEL[id - 100] : LABEL[id]; }

static char *put_value(char *b, int id, float v)
{
    const char *unit;
    int n, dec, i = (int)(v + 0.5f);
    switch (id) {
    case D_SPEED: return put_speed(b, i);
    case D_WAY: return put_s(b, WAY[i & 3]);
    case D_SIZE: case D_SMOOTH: return put_s(put_n(b, i, 0), "%");
    case D_X: case D_Y: return put_s(b, LABEL[i]);
    case D_THING: return put_s(b, v < 0.0f ? "YOUR OWN" : QT_THING[i].name);
    case D_FIT: return put_s(b, i ? "BARS" : "FREE");
    case T_GROOVE: return put_s(b, QT_GROOVE[i - 1].name);
    default: break;
    }
    if (id == T_MANY && v > 4.5f)
        return put_s(b, "ALL");
    if (id >= T_LKICK && id <= T_LAIR && v < 0.5f)
        return put_s(b, "OFF");
    n = qt_shows(&core, id, v, &unit, &dec);
    if (unit[0] == 'H' && n >= 1000 && !dec)
        return put_s(put_n(b, n / 100, 1), " KHZ");
    if (n > 0 && unit[0] == 'S' && unit[1] == 'T')
        *b++ = '+';
    b = put_n(b, n, dec);
    return unit[0] ? put_s(put_s(b, unit[0] == '%' ? "" : " "), unit) : b;
}

static char *put_lasts(char *b, int pane)
{
    float s = qt_lasts(&core, pane);
    if (core.fit) {
        int n = (int)(s * core.v[T_TEMPO] * (1.0f / 240.0f) + 0.5f);
        return put_s(put_n(b, n, 0), n == 1 ? " BAR" : " BARS");
    }
    return s < 10.0f ? put_s(put_n(b, (int32_t)(10.0f * s + 0.5f), 1), " S") : put_s(put_n(b, (int32_t)(s + 0.5f), 0), " S");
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

static void go(int page)
{
    ui.page = page;
    ui.turned = -1;
    ui.note[0] = 0;
    ui.redraw = 1;
    app_say(SECT[PAGE[page].sect], PAGE[page].name);
}

static void turned(int id)
{
    ui.turned = id;
    ui.tpane = -1;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
}

static int steps(int32_t e)              /* hundredths for a knob's detents: one, or more when it is spun */
{
    int32_t dt = since(ui.spun_at);
    ui.spun_at = plat_ms();
    return (int)e * (dt < 30 ? 4 : dt < 60 ? 2 : 1);
}

static void turn_pane(int k, int32_t e)  /* knob k on the panes */
{
    int pane = ui.hand[k >> 1], a = k & 1, was = core.rec;
    const qt_pane *q = &core.p[pane];
    float at = q->loop ? q->mid[q->side & 1][a] + q->off[a] : q->hand[a];
    ui.at = pane;
    ask(Q_TURN, 2 * pane + a, steps(e));
    ui.tried = 1;
    turned(q->what[a]);
    ui.tpane = pane;
    ui.edge = (at <= 0.0f && e < 0) || (at >= 1.0f && e > 0);
    if (was == 1)
        note("RECORDING.  REC: STOP, AND IT GOES ROUND", "");
}

static void set_dial(int id, int v)
{
    int lo = lo_of(id), hi = hi_of(id), i;
    ui.edge = v < lo || v > hi;
    v = within(v, lo, hi);
    switch (id) {
    case D_SPEED: ask(Q_SPEED, ui.at, v); break;
    case D_WAY: ask(Q_WAY, ui.at, v); break;
    case D_SIZE: ask(Q_SIZE, ui.at, v); break;
    case D_SMOOTH: ask(Q_SMOOTH, ui.at, v); break;
    case D_X: case D_Y: ask(Q_WHAT, 2 * ui.at + id - D_X, v); break;
    case D_THING:
        ask(Q_WHAT, 2 * ui.at, QT_THING[v].x);
        ask(Q_WHAT, 2 * ui.at + 1, QT_THING[v].y);
        break;
    case D_FIT: ask(Q_FIT, v, 0); break;
    case T_GROOVE:
        i = QT_GROOVE[v - 1].bpm;
        if (v != dial(id))
            ask(Q_DIAL, T_TEMPO, i);     /* (its own tempo comes with it) */
        ask(Q_DIAL, id, v);
        break;
    default:
        ask(Q_DIAL, id, v);
        break;
    }
}

static void turn_dial(int id, int32_t e)
{
    int by;
    if (id < 0) {
        note(ui.page == P_KEYS ? "HOME: BACK TO THE PANES" : "NO DIAL ON THIS KNOB", "");
        return;
    }
    by = steps(e);
    if (id == T_TEMPO || id == T_KEY || id == T_GROOVE || id == T_MANY || (id >= 100 && id != D_SIZE && id != D_SMOOTH))
        by = (int)e;                     /* one with a few places goes a place a detent */
    if (id == D_THING)                   /* the wheel goes round, this too */
        set_dial(id, (dial(id) + (e > 0 ? 1 : QT_THINGS - (dial(id) < 0 ? 0 : 1))) % QT_THINGS);
    else
        set_dial(id, dial(id) + by);
    turned(id);
}

static void rec(int down)                /* REC: a press, or its letting go */
{
    if (down) {
        ui.rec_at = plat_ms();
        ui.rec_new = 0;
        if (core.rec) {
            ask(Q_REC, 0, 0);
            if (core.rec == 1)
                note("NOT RECORDING", "");
        } else {
            ask(Q_REC, 1, 0);
            ui.rec_new = 1;
            ui.turned = -1;
            if (ui.page != 0)
                go(0);
            note("READY.  IT STARTS WHEN YOU TURN A KNOB", "");
        }
    } else if (ui.rec_new && core.rec == 2 && since(ui.rec_at) > 350)
        ask(Q_REC, 0, 0);                /* held down over the whole fiddle */
}

static void button(int b)
{
    int s, i, n, first = 0;
    ui.redraw = 1;
    for (s = 0; s < NSECT; s++)
        if (SECT_BTN[s] == b) {          /* its first page; again: its next */
            n = pages(s, &first);
            go(PAGE[ui.page].sect == s ? first + (ui.page - first + 1) % n : first);
            return;
        }
    switch (b) {
    case B_REC: rec(1); break;
    case B_PLAY:
        ui.stop = !ui.stop;
        ask(Q_STOP, ui.stop, 0);
        note(ui.stop ? "STOPPED" : "PLAYING", "");
        break;
    case B_OCTDN:
        for (i = n = 0; i < QT_PANES; i++)
            n |= core.p[i].had;
        if (core.rec == 2)
            note("FIRST STOP RECORDING: REC", "");
        else if (!n)
            note("NOTHING TO UNDO", "");
        else {
            ask(Q_UNDO, 0, 0);
            note("AS IT WAS BEFORE.  AGAIN: PUT IT BACK", "");
        }
        break;
    case B_OCTUP:
        if (core.rec == 2)
            note("FIRST STOP RECORDING: REC", "");
        else if (!core.p[ui.at].loop)
            note("THIS PANE HAS NO LOOP", "");
        else {
            ask(Q_ERASE, ui.at, 0);
            note("LOOP GONE, THE DOT STAYS.  OCT-: UNDO", "");
        }
        break;
    case B_ARP:
        if (core.rec == 2) {
            note("FIRST STOP RECORDING: REC", "");
            break;
        }
        ask(Q_DICE, ui.at, 0);
        note("A FIDDLE FROM THE MACHINE.  OCT-: UNDO", "");
        break;
    case B_SAVE:
        ui.save_at = plat_ms();
        ui.saving = 1;
        break;
    default:
        note("NOTHING ON THIS BUTTON", "");
        break;
    }
}

static void save_key(int down)           /* SAVE: let go soon, it keeps all of it; held on, all is as it came */
{
    if (!ui.saving)
        return;
    if (down) {
        if (since(ui.save_at) > 2000) {
            ui.saving = 0;
            set.magic = 0;
            note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0 ? "IT COULD NOT BE SAVED" : "NEXT TIME IT IS SWITCHED ON: AS IT CAME", "");
        } else if (since(ui.save_at) > 600 && !ui.note[0])
            note("KEEP HOLDING TO FORGET WHAT YOU KEPT", "");
        return;
    }
    ui.saving = 0;
    if (since(ui.save_at) > 600) {
        note("NOTHING CHANGED", "");
        return;
    }
    keep_all();
    note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0 ? "IT COULD NOT BE SAVED" : "KEPT: PANES, LOOPS AND DIALS", "");
}

static void under(int pane)              /* that pane, under the hand on its side */
{
    static const char *const K[2] = { "KNOBS 1 AND 2: ", "KNOBS 3 AND 4: " };
    ui.hand[pane & 1] = (uint8_t)pane;
    ui.at = pane;
    ui.turned = -1;
    if (ui.page == P_KEYS)
        go(0);
    note(K[pane & 1], thing_of(pane));
}

/* --------------------------------------------------- what each key does now --- */
static const uint8_t BTN_AT[13] = { B_REC, B_PLAY, B_HOME, B_LFO, B_EDIT, B_SEL, B_FX, B_GLO, B_SEQ, B_OCTDN, B_OCTUP, B_ARP, B_SAVE };
static const char *const BTN_IS[13] = { "REC", "PLAY", "HOME", "LFO", "EDIT", "SEL", "FX", "GLO", "SEQ", "OCT-", "OCT+", "ARP", "SAVE" };
static const char *btn_says(int i)
{
    static const char *const SAYS[13] = { "RECORD", "STOP", "PANES", "LOOP", "WHAT", "LEVELS", "ROOM", "TIME", "KEYS", "UNDO", "NO LOOP", "THROW", "KEEP" };
    return BTN_AT[i] == B_PLAY && ui.stop ? "START" : BTN_AT[i] == B_REC && core.rec ? "STOP" : SAYS[i];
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
    static const char *const REST[3] = { "ALL FROM|THE TOP", "ALL|SLOWER", "ALL|FASTER" };
    static char all[2560];
    char *b = all;
    int i, on = core.p[ui.at].loop;
    for (i = 0; i < 16; i++)
        b = put_s(put_s(put_n(put_who(b, 'w', i, on), i + 1, 0), on ? "|HOLD" : "|-"), "\n");
    for (i = 0; i < 11; i++) {
        const qt_pane *q = &core.p[i & 3];
        b = put_who(b, 'k', i, i < 4 ? (ui.hand[i & 1] == i ? 2 : 1) : i < 8 ? q->loop + (q->loop && !q->held) : 1);
        if (i < 4)
            b = put_s(put_s(b, "TAKE|"), thing_of(i));
        else if (i < 8)
            b = put_s(b, !q->loop ? "NO|LOOP" : q->held ? "LOOP|GO ON" : "LOOP|WAIT");
        else
            b = put_s(b, REST[i - 8]);
        *b++ = '\n';
    }
    for (i = 0; i < 13; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), "TOP / BELOW\n");
    b = put_s(put_speed(put_s(put_who(b, 'e', EN_ALGO, 1), "SPEED: "), core.p[ui.at].speed), "\n");
    b = put_s(put_s(put_s(put_who(b, 'e', EN_PRESET, 1), "PANE: "), thing_of(ui.at)), "\n");
    for (i = 0; i < 4; i++) {
        int id = ui.page ? PAGE[ui.page].k[i] : core.p[ui.hand[i >> 1]].what[i & 1];
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id >= 0)
            b = put_value(put_s(put_s(b, label(id)), ": "), id, (float)dial(id));
        *b++ = '\n';
    }
    *b = 0;
    return all;
}
#endif

static void lights(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t lit = 1u << SECT_BTN[PAGE[ui.page].sect], keys = 0, dim = 0, blink = plat_ms() / 250u & 1u;
    const qt_pane *q = &core.p[ui.at];
    int k, s = shown_step, n = q->len[q->side & 1], place = q->loop && n ? (int)(16u * (q->pos >> QT_FRAC) / (uint32_t)n) : -1;
    if (ui.stop ? blink : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    if (core.rec == 2 || (core.rec == 1 && blink))
        lit |= 1u << B_REC;
    for (k = 0; k < 16; k++)             /* the white keys show where the loop is */
        if (k == place)
            keys |= 1u << WHITE[k];
        else if (place >= 0)
            dim |= 1u << WHITE[k];
    for (k = 0; k < 11; k++)
        if (k < 4 ? ui.hand[k & 1] == k : k < 8 ? core.p[k - 4].loop && (!core.p[k - 4].held || blink) : 0)
            keys |= 1u << BLACK[k];
        else if (k < 4 || k >= 8)
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, off = ui.btn & ~btn, down = keys & ~ui.keys;
    int32_t e;
    int k, i, finger = -1;
    ui.btn = btn;
    for (k = 0; k < 4; k++)              /* the knobs first: a turn and REC in one look are in that order */
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            if (ui.page == 0)
                turn_pane(k, e);
            else
                turn_dial(PAGE[ui.page].k[k], e);
        }
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    if (off >> B_REC & 1u)
        rec(0);
    save_key((int)(btn >> B_SAVE & 1u));
    for (k = 0; k < 16; k++)
        if (keys >> WHITE[k] & 1u && (finger < 0 || down >> WHITE[k] & 1u))
            finger = k;
    if (finger + 1 != ui.finger) {
        if (finger < 0 || core.p[ui.at].loop) {
            for (i = 0; i < QT_PANES; i++)
                if (i == ui.at || core.p[i].at >= 0)
                    ask(Q_AT, i, i == ui.at ? finger : -1);
            if (finger >= 0)
                note("HELD THERE.  LET GO: IT GOES ON", "");
        } else if (down)
            note("NO LOOP IN THIS PANE YET.  REC, THEN TURN", "");
        ui.finger = (uint8_t)(finger + 1);
    }
    ui.keys = keys;
    for (k = 0; k < 11; k++) {
        if (!(down >> BLACK[k] & 1u))
            continue;
        if (k < 4)
            under(k);
        else if (k < 8) {
            const qt_pane *q = &core.p[k - 4];
            if (!q->loop)
                note("NO LOOP IN THAT PANE YET", "");
            else {
                ask(Q_HOLD, k - 4, !q->held);
                note(thing_of(k - 4), q->held ? ": GOES ON" : ": STANDS STILL");
            }
        } else if (k == 8) {
            ask(Q_TOP, 0, 0);
            note("ALL START OVER, ON THE NEXT ONE", "");
        } else {
            for (i = 0; i < QT_PANES; i++)
                ask(Q_SPEED, i, core.p[i].speed + (k == 9 ? -1 : 1));
            note(k == 9 ? "ALL FOUR SLOWER" : "ALL FOUR FASTER", "");
        }
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {   /* a detent: the other row */
        i = ui.at >= 2 ? 0 : 2;
        ui.hand[0] = (uint8_t)i;
        ui.hand[1] = (uint8_t)(i + 1);
        ui.at = i + (ui.at & 1);
        if (ui.page == P_KEYS)
            go(0);
        ui.turned = -1;
        note(i ? "THE KNOBS HAVE THE TWO BELOW" : "THE KNOBS HAVE THE TWO ON TOP", "");
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        set_dial(D_SPEED, dial(D_SPEED) + (e > 0 ? 1 : -1));
        turned(D_SPEED);
        ui.tpane = ui.at;
        ui.note[0] = 0;                  /* it may say the speed it had */
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        turn_dial(D_THING, e > 0 ? 1 : -1);
        ui.tpane = ui.at;
    }
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static uint16_t hue(int pane, int pct)   /* a pane's colour, so much of it over the ground */
{
    const uint8_t *h = HUE[pane & 3];
    return RGB(18 + (h[0] - 18) * pct / 100, 15 + (h[1] - 15) * pct / 100, 20 + (h[2] - 20) * pct / 100);
}

static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, n = ax > ay ? ax : ay, i;
    if (!n)
        cv_rect(x0, y0, w, w, c);
    for (i = 0; i < n; i++)
        cv_rect(x0 + (dx * i * 2 + (dx < 0 ? -n : n)) / (2 * n), y0 + (dy * i * 2 + (dy < 0 ? -n : n)) / (2 * n), w, w, c);
}

static void ball(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t w = (int32_t)p_sqrt((float)(r * r + r - y * y));
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

#define TRAIL 96
static int rests(int i)                  /* its sound sits out for now (parts/k_rest.h): a hand on the pane brings it back */
{
    int a, l;
    for (a = 0; a < 2; a++)
        if ((l = qt_lane(core.p[i].what[a])) < 0 || core.rest.g[l] > 0.0f)
            return 0;
    return 1;
}

static void draw_pane(int i, int32_t x, int32_t y, int32_t w, int32_t h)
{
    char t[40];
    const qt_pane *q = &core.p[i];
    int under_k = ui.hand[i & 1] == i, live = core.rec == 2 && core.touched >> i & 1, n = q->len[q->side & 1], k, lane = qt_lane(q->what[0]);
    int32_t ix = x + 9, iy = y + 19, iw = w - 19, ih = h - 41, px = 0, py = 0, cx, cy;
    int out = rests(i) && !live, dim = out ? 45 : 100;   /* out: it goes round, unheard */
    float ax, ay, lit;
    uint16_t edge = live ? RED : ui.at == i ? hue(i, 100) : under_k ? hue(i, 55) : RIM;
    cv_rect(x, y, w, h, FAINT);
    cv_rect(x, y, w, ui.at == i || live ? 2 : 1, edge);
    cv_rect(x, y + h - 1, w, 1, edge);
    cv_rect(x, y, 1, h, edge);
    cv_rect(x + w - 1, y, 1, h, edge);
    cv_text(x + 6, y + 3, &FONT_T, thing_of(i), under_k ? PALE : SAND);
    if (under_k) {
        const char *who = i & 1 ? "K3 K4" : "K1 K2";
        cv_text(x + w - 5 - text_w(&FONT_T, who), y + 3, &FONT_T, who, hue(i, 100));
    }
    for (k = 0; k <= 4; k++) {           /* a quiet grid: the middle is easy to find */
        cv_rect(ix + iw * k / 4, iy, 1, ih + 1, k == 2 ? RGB(66, 56, 66) : RGB(46, 39, 48));
        cv_rect(ix, iy + ih * k / 4, iw, 1, k == 2 ? RGB(66, 56, 66) : RGB(46, 39, 48));
    }
    if (live) {                          /* what the hand is doing, as it goes on the tape */
        int m = core.rec_n;
        for (k = 0; k < TRAIL && m > 1; k++) {
            const qt_pt *p = &core.tape[i][!q->side][(m - 1) * k / (TRAIL - 1)];
            cx = ix + iw * p->x / QT_FULL;
            cy = iy + ih - ih * p->y / QT_FULL;
            if (k)
                line(px, py, cx, cy, 2, hue(i, 70));
            px = cx;
            py = cy;
        }
    } else if (q->loop && n > 1) {
        uint32_t pos = q->pos >> QT_FRAC;
        int here = (int)(pos * (uint32_t)(TRAIL - 1) / (uint32_t)n), tail;
        for (k = 0; k < TRAIL; k++) {
            qt_point(&core, i, (uint32_t)((n - 1) * k / (TRAIL - 1)) << QT_FRAC, &ax, &ay);
            cx = ix + (int32_t)((float)iw * ax);
            cy = iy + ih - (int32_t)((float)ih * ay);
            tail = q->way == QT_BACK || q->back ? k - here : here - k;   /* where it has just been is brighter */
            if (k)
                line(px, py, cx, cy, tail >= 0 && tail < 12 ? 2 : 1, hue(i, (q->held ? 35 : tail >= 0 && tail < 12 ? 95 - 4 * tail : 40) * dim / 100));
            px = cx;
            py = cy;
        }
    }
    lit = lane < 0 ? core.b.lane[KL_FLOOR].lit : core.b.lane[lane].lit;
    lit = out ? 0.0f : lit;
    cx = ix + (int32_t)((float)iw * q->now[0]);
    cy = iy + ih - (int32_t)((float)ih * q->now[1]);
    if (under_k && !q->loop) {           /* the hand's: a cross to the edges */
        cv_rect(cx, iy, 1, ih, hue(i, 45));
        cv_rect(ix, cy, iw, 1, hue(i, 45));
    }
    ball(cx, cy, 3 + (int32_t)(4.0f * lit), hue(i, dim));   /* as big as its sound is loud */
    ball(cx, cy, 1, out ? SAND : PALE);
    cy = y + h - 20;
    cv_rect(x + 1, cy, w - 2, 19, FAINT);
    if (live)
        put_s(put_n(put_s(t, "REC "), (int32_t)(core.rec_n * QT_POINT / (SK_SR / 10)), 1), " S");
    else if (out)
        put_s(t, under_k ? "RESTS. TURN: BACK" : "RESTS A WHILE");
    else if (q->loop) {
        put_lasts(put_s(put_speed(t, q->speed), "  "), i);
        if (q->held)
            put_s(t, "STANDS STILL");
    } else
        put_s(put_s(put_s(t, SHORT[q->what[0]]), " X "), SHORT[q->what[1]]);
    cv_text(x + 6, cy + 2, &FONT_T, t, live ? RED : q->loop && !out ? hue(i, 100) : SAND);
    if (q->loop && !live && n) {         /* how far round it is */
        cv_rect(x + 6, y + h - 5, w - 12, 2, RIM);
        cv_rect(x + 6, y + h - 5, (int32_t)((float)(w - 12) * (float)(q->pos >> 10) / (float)((uint32_t)n << (QT_FRAC - 10))), 2, hue(i, dim));
    }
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

static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    int first = 0, n = pages(g->sect, &first), loops = 0, i;
    int32_t x;
    const char *s = t, *btn = SECT[g->sect];
    uint16_t c = SAND;
    cv_begin(240, Y_PIC, GROUND);
    if (core.rec) {
        cv_rect(X0, 1, 224, 15, core.rec == 2 ? RED : RIM);
        cv_text(X0 + 5, 0, &FONT_B, core.rec == 2 ? "RECORDING" : "READY TO RECORD", core.rec == 2 ? GROUND : PALE);
        if (core.rec == 2) {
            put_s(put_n(t, (int32_t)(core.rec_n * QT_POINT / (SK_SR / 10)), 1), " S");
            cv_text(228 - text_w(&FONT_B, t), 0, &FONT_B, t, GROUND);
        }
        s = core.rec == 2 ? "REC: STOP, AND IT GOES ROUND" : "IT STARTS WHEN YOU TURN A KNOB";
        c = PALE;
    } else {
        x = text_w(&FONT_XS, btn) + 8;
        cv_rect(X0, 1, x, 15, PALE);
        cv_text(X0 + 4, 1, &FONT_XS, btn, GROUND);
        cv_text(X0 + x + 7, 0, &FONT_B, ui.page ? g->name : QT_GROOVE[within(core.groove, 0, QT_GROOVES - 1)].name, PALE);
        if (n > 1)
            put_n(put_s(put_n(t, ui.page - first + 1, 0), "/"), n, 0);
        else
            put_s(put_n(t, (int32_t)(core.v[T_TEMPO] + 0.5f), 0), " BPM");
        cv_text(232 - text_w(&FONT_T, t), 2, &FONT_T, t, SAND);
        for (i = 0; i < QT_PANES; i++)
            loops += core.p[i].loop;
        if (ui.note[0]) {
            s = ui.note;
            c = PALE;
        } else if (ui.stop)
            s = "STOPPED.  PLAY STARTS IT";
        else if (g->sect == S_GLO && plat_cpu_pct())
            put_s(put_n(put_s(t, "CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
        else if (ui.page == P_KEYS)
            s = "THEY WORK FROM HERE TOO";
        else if (g->sect == S_LFO || g->sect == S_EDIT)
            put_s(put_n(put_s(t, "PANE "), ui.at + 1, 0), ".  BLACK 1 TO 4: ANOTHER");
        else
            s = "REC, THEN FIDDLE: IT GOES ROUND AT 1/4";
    }
    cv_text(X0, Y_NOTE + 1, &FONT_XS, s, c);
    cv_blit(0, 0);
}

static void draw_line(int32_t y0, int32_t h)   /* what is being turned, or what to try */
{
    char t[72];
    const char *s = 0;
    int id = ui.turned;
    cv_begin(240, (uint32_t)h, GROUND);
    if (id >= 0) {
        float v = (float)dial(id);
        if (id < 100 && ui.tpane >= 0)   /* as it sounds now */
            v = core.v[id];
        put_value(put_s(put_s(t, id >= 100 ? label(id) : WHOLE[id]), "  "), id, v);
        if (id < 100 && ui.tpane < 0 && core.moved[id]) {
            for (int i = 0; i < QT_PANES && !s; i++)
                if (core.moved[id] >> i & 1 && core.p[i].loop)
                    s = "A LOOP IS MOVING THIS TOO: YOU MOVE THE LOOP";
        }
        if (!s && id < 100 && SK_PAR[id].need && core.want[SK_PAR[id].need - 1] <= (float)SK_PAR[id].need_not)
            s = "NOT HEARD: ITS SOUND IS TURNED OFF (SEL)";
        if (!s && ui.stop)
            s = "STOPPED.  PLAY STARTS IT";
        if (!s && ui.edge)
            s = "THAT IS AS FAR AS IT GOES";
        if (!s && ui.tpane >= 0 && id < 100 && core.p[ui.tpane].loop && core.rec != 2)
            s = "YOU MOVE THE WHOLE LOOP";
        cv_text(X0, 0, &FONT_XS, t, PALE);
        cv_text(X0, 14, &FONT_T, s ? s : id >= 100 ? PSAY[id - 100] : SK_PAR[id].say, s ? WARN : SAND);
    } else {
        cv_text(X0, 0, &FONT_T, "SELECT: OTHER TWO PANES   ALGO: SPEED", SAND);
        cv_text(X0, 14, &FONT_T, "PRESET: WHAT IS IN THIS PANE   SEQ: KEYS", SAND);
    }
    cv_blit(0, (uint32_t)y0);
}

static void draw_panes(void)
{
    int i;
    cv_begin(240, 2 * PANE_H + 6, GROUND);
    for (i = 0; i < QT_PANES; i++)
        draw_pane(i, 2 + (i & 1) * (PANE_W + 4), (i >> 1) * (PANE_H + 3), PANE_W, PANE_H);
    cv_blit(0, Y_PIC);
}

static float th_pos(int id, int v) { return (float)(v - lo_of(id)) / (float)(hi_of(id) - lo_of(id)); }   /* 0..1 along its dial */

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
        int id = PAGE[ui.page].k[k], hot, at, v;
        int32_t cx = 30 + 60 * k;
        uint16_t c = PAGE[ui.page].sect == S_LFO || PAGE[ui.page].sect == S_EDIT ? hue(ui.at, 100) : WARN;
        if (id < 0)
            continue;
        hot = ui.turned == id;
        v = dial(id);
        at = (int)(135.0f * p_clamp(th_pos(id, v), 0.0f, 1.0f) + 0.5f);
        cv_text(cx - text_w(&FONT_T, label(id)) / 2, 0, &FONT_T, label(id), hot ? PALE : SAND);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, i <= at ? (hot ? PALE : c) : RIM);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, PALE);
        put_value(t, id, (float)v);
        cv_text(within(cx - text_w(&FONT_T, t) / 2, 1, 239 - text_w(&FONT_T, t)), 48, &FONT_T, t, PALE);
    }
    cv_blit(0, Y_DIAL);
}

static void draw_keys(void)              /* THE KEYS: all of them, and they do it here too */
{
    int i;
    cv_begin(240, 240 - Y_PIC, GROUND);
    cv_text(X0, 0, &FONT_XS, "BLACK 1-4   THAT PANE, IN YOUR HAND", PALE);
    cv_text(X0, 15, &FONT_XS, "BLACK 5-8   ITS LOOP: WAIT, GO ON", PALE);
    cv_text(X0, 30, &FONT_XS, "BLACK 9   ALL OVER AGAIN, ON THE ONE", PALE);
    cv_text(X0, 45, &FONT_XS, "BLACK 10, 11   ALL SLOWER, FASTER", PALE);
    cv_text(X0, 60, &FONT_XS, "WHITE   HOLD THE LOOP AT THAT PLACE", PALE);
    cv_text(X0, 79, &FONT_XS, "HOLD REC, FIDDLE, LET GO: A LOOP", WARN);
    cv_text(X0, 94, &FONT_XS, "OR TAP REC, FIDDLE, TAP REC", WARN);
    for (i = 0; i < 13; i++) {
        int32_t x = X0 + 76 * (i % 3), y = 116 + 15 * (i / 3);
        cv_text(x, y, &FONT_T, BTN_IS[i], SAND);
        cv_text(x + text_w(&FONT_T, BTN_IS[i]) + 5, y, &FONT_T, btn_says(i), PALE);
    }
    cv_text(X0 + 76, 176, &FONT_T, "HOLD SAVE: AS IT CAME", SAND);
    cv_blit(0, Y_PIC);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, GROUND);
    ui.turned = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    input();
    ann_tick(plat_ms());
    if (core.rec != ui.rec_was) {
        if (ui.rec_was == 2 && !core.rec) {   /* a take is done */
            int i, n = 0;
            char t[24];
            for (i = 0; i < QT_PANES; i++)
                n += core.touched >> i & 1 && core.p[i].loop;
            if (core.rec_n < QT_LEAST || !n)
                note("TOO SHORT TO GO ROUND.  ONCE MORE", "");
            else {
                put_speed(t, core.p[ui.at].speed);
                note("ROUND IT GOES, AT ", t);
            }
        }
        ui.rec_was = core.rec;
        ui.redraw = 1;
    }
    if (ui.turned >= 0 && since(ui.turned_at) > 4000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.redraw && since(ui.drawn_at) < 40)
        return;
    if (ui.redraw && since(ui.drawn_at) < 16)
        return;                          /* (a spun knob asks more often than a screen can show) */
    if (ui.redraw || core.rec == 2)
        draw_head();
    if (ui.page == P_KEYS) {
        if (ui.redraw)
            draw_keys();
    } else if (ui.page == 0) {
        draw_panes();
        if (ui.redraw || ui.turned >= 0)
            draw_line(Y_LINE, 240 - Y_LINE);
    } else {
        cv_begin(240, 114, GROUND);
        draw_pane(ui.at, 2, 0, 236, 112);
        cv_blit(0, Y_PIC);
        if (ui.redraw) {
            draw_line(Y_PIC + 114, Y_DIAL - Y_PIC - 114);
            draw_dials();
        }
    }
    ui.redraw = 0;
    ui.drawn_at = plat_ms();
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name; page (from 1); at, left, right (panes from 1); rec; loops (a bit each); held; speed, way, size,
 * smooth, thing (from 1, 0: your own) of the pane last touched; len (points); had; x, y (hundredths, of that pane); fit; stopped; reach (values
 * with a pane or a dial); wide (words too wide for their place); sound, clips, bad */
static int too_wide(void)
{
    int i, k, m, n = 0;
    char t[96];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++)
        for (k = 0; k < 4; k++) {
            int id = PAGE[i].k[k];
            if (id < 0)
                continue;
            WIDE(&FONT_T, label(id), 59);
            for (m = lo_of(id); m <= hi_of(id); m++) {
                put_value(t, id, (float)m);
                if (text_w(&FONT_T, t) > (id == D_THING ? 100 : 59)) {   /* (nothing beside that one) */
                    WIDE(&FONT_T, t, id == D_THING ? 100 : 59);
                    break;
                }
            }
        }
    for (i = 0; i < QT_THINGS; i++)
        WIDE(&FONT_T, QT_THING[i].name, PANE_W - 14 - text_w(&FONT_T, "K1 K2"));
    for (i = 0; i < SK_DEEP; i++) {
        WIDE(&FONT_T, SK_PAR[i].say, 230);
        put_value(put_s(put_s(t, WHOLE[i]), "  "), i, (float)SK_PAR[i].hi);
        WIDE(&FONT_XS, t, 230);
    }
    for (i = 0; i < D_END - D_SPEED; i++)
        WIDE(&FONT_T, PSAY[i], 230);
    for (i = 0; i < 13; i++) {
        put_s(put_s(put_s(t, BTN_IS[i]), "  "), btn_says(i));
        WIDE(&FONT_T, t, 74);
    }
    return n;
}

int app_expect(const char *what, int *got)
{
    const qt_pane *q = &core.p[ui.at];
    int p, i, k, n = 0;
    for (p = 0; p < SK_DEEP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = (int)(core.v[p] + (core.v[p] < 0.0f ? -0.5f : 0.5f));
            return 1;
        }
    if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "at")) *got = ui.at + 1;
    else if (!strcmp(what, "left")) *got = ui.hand[0] + 1;
    else if (!strcmp(what, "right")) *got = ui.hand[1] + 1;
    else if (!strcmp(what, "rec")) *got = core.rec;
    else if (!strcmp(what, "loops")) {
        for (i = 0; i < QT_PANES; i++)
            n |= core.p[i].loop << i;
        *got = n;
    } else if (!strcmp(what, "held")) *got = q->held;
    else if (!strcmp(what, "speed")) *got = q->speed;
    else if (!strcmp(what, "way")) *got = q->way;
    else if (!strcmp(what, "size")) *got = q->size;
    else if (!strcmp(what, "smooth")) *got = q->smooth;
    else if (!strcmp(what, "thing")) *got = dial(D_THING) + 1;
    else if (!strcmp(what, "len")) *got = q->len[q->side & 1];
    else if (!strcmp(what, "had")) *got = q->had;
    else if (!strcmp(what, "finger")) *got = q->at + 1;
    else if (!strcmp(what, "x")) *got = (int)(100.0f * q->now[0] + 0.5f);
    else if (!strcmp(what, "y")) *got = (int)(100.0f * q->now[1] + 0.5f);
    else if (!strcmp(what, "fit")) *got = core.fit;
    else if (!strcmp(what, "resting")) {   /* a bit a sound: 2 the low, 4 the hats, 8 the voice, 16 the metal, 32 the air */
        for (i = 1; i < KL_N; i++)
            n |= !(core.rest.in >> i & 1) << i;
        *got = n;
    } else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "wide")) *got = too_wide();
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else if (!strcmp(what, "reach")) {
        for (p = 0; p < SK_DEEP; p++) {
            int has = p < QT_PANED;      /* (EDIT puts any of them in a pane) */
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
