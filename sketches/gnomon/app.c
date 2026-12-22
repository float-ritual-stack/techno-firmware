/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON's app. The screen is one beat as it just sounded, the kick, the rumble and the murk on the same time, and under it
 * the four knobs as dials: always the picked sound's.
 *   SELECT        up and down through the three sounds (the button SEL steps down too)
 *   HOME          the picked sound's first four
 *   ENV LFO FX    more of the same sound: its shape over time, what moves it, its dirt and colour. Again for the next page
 *                 LFO, on every sound, is what moves it: TARGET, any of its values; DEPTH, how far to each side of where that
 *                 value's own dial stands; EVERY; SHAPE. Two at once. A moved dial shows how far (the amber ring) and where it is
 *   GLO           what belongs to all of them: the tempo. Again: what is not at its default, to read a sound off the screen
 *   EDIT          hear the picked sound alone; again for all of them
 *   SAVE          then a white key: this sound is kept there. A white key by itself brings its sound back; the first black
 *                 key goes back to what was being turned before that, and forth again. Keys 1..5 start as the five takes,
 *                 15 and 16 as the two Low End Lab patches, 13 and 14 as two whose kick moves
 * A knob turned slowly goes a step a click; spun, it covers ground: a flick or two is its whole range (quick).
 * While a knob turns, the line over the dials says its value and what it does, or why it can't be heard.
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start. */
#define NP SK_DEEP
#define NSLOT 16
#define FAINT 20                         /* at or under this, MURK and RUMBLE are buried under the kick (measured, not heard) */
#define SET_MAGIC 0x314E4E47u            /* "GNN1" */

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile int32_t want_solo;
static int32_t applied_solo;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;
static float gain_now;

/* The sounds people keep. A sound is its values in SK_PAR's order, and the record's size says how many each has: one from before
 * a value was added loads whole, with the new value at its default. So: a new value goes at SK_PAR's end, none is taken out or
 * moved, and a default may change only for a value that was always saved (set_load). */
#define SET_HEAD 8                       /* bytes before the sounds */
static struct {
    uint32_t magic;
    uint16_t used;                       /* bit k: white key k holds a sound */
    int16_t at;                          /* the sound it starts on */
    int16_t slot[NSLOT][NP];
} set;
_Static_assert(sizeof set == SET_HEAD + 2u * NSLOT * NP, "the record's size is how set_load reads it");
static uint8_t set_foreign;              /* what is stored is from a build that knows more than this one: it is left alone */

/* ------------------------------------------------------------------- pages --- */
enum { V_KICK, V_RUMBLE, V_MURK, NVOICE, V_ALL = NVOICE };   /* V_ALL: GLO's */
enum { S_HOME, S_ENV, S_LFO, S_FX, NSECT };
static const char *const VOICE[NVOICE + 1] = { "KICK", "RUMBLE", "MURK", "ALL" };
static const char *const SECT[NSECT] = { "", " ENV", " LFO", " FX" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_LFO, B_FX };

/* four dials: which value, and its name where there is room for 9 letters. NULL: no dial. One value may be on two pages */
typedef struct { uint8_t voice, sect; struct { uint8_t p; const char *label; } k[4]; } page_t;
static const page_t PAGE[] = {
    { V_KICK, S_HOME, { { K_CLICK, "CLICK" }, { K_START, "START" }, { K_LENGTH, "LENGTH" }, { K_LEVEL, "LEVEL" } } },
    { V_KICK, S_ENV, { { K_ATTACK, "ATTACK" }, { K_HOLD, "HOLD" }, { K_DROP, "DROP" }, { K_REST, "REST" } } },
    { V_KICK, S_ENV, { { K_CLICK, "CLICK" }, { K_CLEN, "CLICK LEN" }, { K_CLATE, "CLICK LATE" }, { 0, 0 } } },
    { V_KICK, S_LFO, { { K_AT, "TARGET" }, { K_AD, "DEPTH" }, { K_AE, "EVERY" }, { K_AS, "SHAPE" } } },
    { V_KICK, S_LFO, { { K_BT, "TARGET" }, { K_BD, "DEPTH" }, { K_BE, "EVERY" }, { K_BS, "SHAPE" } } },
    { V_KICK, S_FX, { { K_DRIVE, "DRIVE" }, { K_TONE, "CLICK TONE" }, { 0, 0 }, { 0, 0 } } },
    { V_RUMBLE, S_HOME, { { GN_RUMBLE, "AMOUNT" }, { R_TONE, "TONE" }, { R_LENGTH, "LENGTH" }, { R_DUCK, "DUCK" } } },
    { V_RUMBLE, S_ENV, { { R_LATE, "LATE" }, { R_LENGTH, "LENGTH" }, { R_DUCK, "DUCK" }, { R_BACK, "BACK" } } },
    { V_RUMBLE, S_FX, { { R_DRIVE, "DRIVE" }, { R_TONE, "TONE" }, { R_LOW, "LOW CUT" }, { R_LEVEL, "LEVEL" } } },
    { V_RUMBLE, S_ENV, { { R_ROLL, "ROLL" }, { R_RTIME, "ROLL TIME" }, { 0, 0 }, { 0, 0 } } },
    { V_RUMBLE, S_LFO, { { R_AT, "TARGET" }, { R_SWEEP, "DEPTH" }, { R_EVERY, "EVERY" }, { R_SHAPE, "SHAPE" } } },
    { V_RUMBLE, S_LFO, { { R_BT, "TARGET" }, { R_BD, "DEPTH" }, { R_BE, "EVERY" }, { R_BS, "SHAPE" } } },
    { V_MURK, S_HOME, { { GN_MURK, "AMOUNT" }, { GN_LINK, "BY KICK" }, { L_DEPTH, "DEPTH" }, { L_OPENS, "RISE" } } },
    { V_MURK, S_ENV, { { M_ATTACK, "ATTACK" }, { M_LENGTH, "LENGTH" }, { M_PLUCK, "PLUCK" }, { M_DUCK, "DUCK" } } },
    { V_MURK, S_LFO, { { GN_LINK, "BY KICK" }, { L_SWAY, "SWAY" }, { L_OPENS, "RISE" }, { L_FALL, "FALL" } } },
    { V_MURK, S_LFO, { { M_AT, "TARGET" }, { M_BEND, "DEPTH" }, { M_EVERY, "EVERY" }, { M_SHAPE, "SHAPE" } } },
    { V_MURK, S_LFO, { { M_BT, "TARGET" }, { M_BD, "DEPTH" }, { M_BE, "EVERY" }, { M_BS, "SHAPE" } } },
    { V_MURK, S_FX, { { M_CUT, "CUTOFF" }, { M_OPENS, "OPENS" }, { M_RES, "RESO" }, { M_DRIVE, "DRIVE" } } },
    { V_MURK, S_FX, { { M_LEVEL, "LEVEL" }, { M_CEIL, "LID" }, { M_LOW, "LOW CUT" }, { M_DETUNE, "DETUNE" } } },
    { V_MURK, S_FX, { { M_BED, "DRONE" }, { M_BCUT, "CUTOFF" }, { M_BOPENS, "OPENS" }, { M_TUNE, "TUNE" } } },
    { V_ALL, S_HOME, { { GN_TEMPO, "TEMPO" }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define V_X0 10                          /* the beat on the screen: two pixels a bin, the kick a little way in */
#define V_PRE 10

enum { SCR_PAGE, SCR_CHANGED, SCR_SAVE };

static struct {
    int32_t voice, sect, page, scr, list;   /* page: within its section */
    int32_t home;                        /* the sound to come back to from GLO */
    uint32_t drawn_at, bin;              /* when the beat was drawn, and the bin it was drawn to */
    int32_t turned;                      /* the value being turned, or -1 */
    uint32_t turned_at, note_at, btn, keys;
    uint32_t spun_at;                    /* the last click of a dial, which value's, how fast (clicks a second), and the part of a step owed */
    int32_t spun;
    float speed, owed;
    int32_t mid;                         /* the value a spin has stopped in the middle of; 0 none */
    int32_t live;                        /* where the moving dials were drawn */
    int32_t at, sure;                    /* the sound we are on, or -1; the key asked twice before it is replaced */
    int16_t was[NP];                     /* what was being turned before a sound was brought back */
    int32_t was_at;
    uint8_t edited, was_ok, was_edited, redraw;
    char note[32];                       /* a word at the top, for two seconds */
} ui;

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }

/* a key as it is out of the box: the five takes, and the two Low End Lab patches on the last two */
static int factory(int k) { return k < GN_TAKES ? k : k == 12 ? GN_WALK : k == 13 ? GN_CLIMB : k == 14 ? GN_SINISTER : k == 15 ? GN_LAB : -1; }

static void stock(int k)
{
    int p, t = factory(k);
    for (p = 0; p < NP; p++)
        set.slot[k][p] = (int16_t)(t >= 0 ? gn_take(t, p) : SK_PAR[p].def);
    if (t >= 0)
        set.used |= (uint16_t)(1u << k);
}

/* the stored sounds into set, however few values each has; 0 when there are none to read */
static int set_load(void)
{
    int size = plat_store_size(OBJ_SETTINGS), n = (size - SET_HEAD) / (2 * NSLOT), k, p;
    int16_t *all = set.slot[0];
    if (size <= 0)
        return 0;
    if (n < 1 || n > NP || size != SET_HEAD + 2 * NSLOT * n) {
        set_foreign = 1;
        return 0;
    }
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != size)
        return 0;
    if (set.magic != SET_MAGIC) {
        set_foreign = 1;
        return 0;
    }
    for (k = NSLOT - 1; k >= 0; k--)     /* spread out in place: from the end, so nothing is written over before it is read */
        for (p = NP - 1; p >= 0; p--)
            set.slot[k][p] = p < n ? all[k * n + p] : (int16_t)SK_PAR[p].def;
    if (set.at < 0 || set.at >= NSLOT || !(set.used >> set.at & 1u))
        set.at = 1;
    return 1;
}

void app_init(void)
{
    int k, p;
    if (!set_load()) {
        set.magic = SET_MAGIC;
        set.used = 0;
        set.at = 1;                      /* take 2 */
    }
    for (k = 0; k < NSLOT; k++)
        if (!(set.used >> k & 1u))       /* only where no one has put a sound */
            stock(k);
    for (k = 0; k < NSLOT; k++)
        for (p = 0; p < NP; p++)
            set.slot[k][p] = (int16_t)hold_in(p, set.slot[k][p]);
    sk_init(&core, 1u, sk_mem);
    for (p = 0; p < NP; p++) {
        want[p] = applied[p] = set.slot[set.at][p];
        sk_deep(&core, p, applied[p]);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int p;
    for (p = 0; p < NP; p++) {
        int16_t w = want[p];
        if (w != applied[p]) {
            applied[p] = w;
            sk_deep(&core, p, w);
        }
    }
    if (want_solo != applied_solo)
        gn_solo(&core, applied_solo = want_solo);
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

/* "kick.click-tone": CLICK TONE, or KICK CLICK TONE when whole */
static char *put_name(char *b, int p, int whole)
{
    const char *s = SK_PAR[p].name, *q;
    if (!whole)
        for (q = s; *q; q++)
            if (*q == '.')
                s = q + 1;
    for (; *s; s++)
        *b++ = *s == '.' || *s == '-' ? ' ' : *s >= 'a' && *s <= 'z' ? (char)(*s - 32) : *s;
    *b = 0;
    return b;
}

/* the movement p belongs to, or -1 */
static int move_of(int p)
{
    int m;
    for (m = 0; m < GN_MOVES; m++)
        if (GN_MOVE[m].at == p || GN_MOVE[m].depth == p || GN_MOVE[m].every == p || GN_MOVE[m].shape == p)
            return m;
    return -1;
}

static int aim(int m) { return gn_target(GN_MOVE[m].voice, want[GN_MOVE[m].at]); }

static char *put_target(char *b, int p)
{
    int i, k;
    if (p == M_BCUT || p == M_BOPENS)    /* (the notes have a CUTOFF and OPENS too) */
        return put_s(b, p == M_BCUT ? "DRONE CUT" : "DRONE OPN");
    for (i = 0; i < NPAGE; i++)
        for (k = 0; k < 4; k++)
            if (PAGE[i].k[k].label && PAGE[i].k[k].p == p)
                return put_s(b, PAGE[i].k[k].label);
    return b;
}

static char *put_value(char *b, int p, int v, int capitals)
{
    static const char *const SHAPE[GN_SHAPES] = { "SINE", "TRI", "RAMP", "STEP", "RANDOM", "RISE", "FALL" };
    const char *u = SK_PAR[p].unit;
    int m = move_of(p);
    if (m >= 0 && GN_MOVE[m].at == p)
        return put_target(b, gn_target(GN_MOVE[m].voice, v));
    if (m >= 0 && GN_MOVE[m].shape == p)
        return put_s(b, SHAPE[v]);
    if (m >= 0 && GN_MOVE[m].every == p) {
        int one = v % 16 ? 4 : 16;
        if (v % 4)
            return put_s(put_n(b, v, 0), "/16");
        return put_s(put_n(b, v / one, 0), one == 16 ? v == 16 ? " BAR" : " BARS" : v == 4 ? " BEAT" : " BEATS");
    }
    if ((p == R_SWEEP || p == M_BEND) && want[GN_MOVE[m].at]) {   /* in semitones on the tone and the tune, else a part of the dial */
        v = v * 100 / SK_PAR[p].hi;
        u = "%";
    }
    b = put_n(b, v, SK_PAR[p].dec);
    if (*u)
        *b++ = ' ';
    for (; *u; u++)
        *b++ = capitals && *u >= 'a' && *u <= 'z' ? (char)(*u - 32) : *u;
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

static void note(const char *a, int n)   /* a: 24 letters at most */
{
    char *b = put_s(ui.note, a);
    if (n > 0)
        put_n(b, n, 0);
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

/* ------------------------------------------------------------------- hands --- */
/* the page in PAGE for a voice's section, or -1 when it has none; how many it has in *n */
static int page_at(int voice, int sect, int page, int *n)
{
    int i, at = -1, c = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].voice == voice && PAGE[i].sect == sect && c++ == page)
            at = i;
    if (n)
        *n = c;
    return at;
}

static void go(int voice, int sect, int page)
{
    char t[24];
    ui.voice = voice;
    ui.sect = sect;
    ui.page = page;
    ui.scr = SCR_PAGE;
    ui.turned = -1;
    ui.redraw = 1;
    if (voice != V_ALL) {
        ui.home = voice;
        if (want_solo)                   /* alone stays alone, on the sound now in hand */
            want_solo = voice + 1;
    }
    put_s(put_s(t, VOICE[voice]), SECT[sect]);
    app_say(t, "");
}

/* SELECT: up and down the three, a lane a movement however fast, the section kept where this one has it */
static void pick(int d)
{
    int v = ui.voice == V_ALL ? ui.home : ui.voice + (d > 0 ? 1 : -1);
    go(v < 0 ? 0 : v >= NVOICE ? NVOICE - 1 : v, ui.voice == V_ALL ? S_HOME : ui.sect, 0);
}

static void recall(int k)
{
    int p;
    if (!(set.used >> k & 1u)) {
        note("NOTHING ON KEY ", k + 1);
        return;
    }
    if (ui.edited) {                     /* what a hand made is not lost: the first black key has it */
        for (p = 0; p < NP; p++)
            ui.was[p] = want[p];
        ui.was_at = ui.at;
        ui.was_ok = ui.was_edited = 1;
    }
    for (p = 0; p < NP; p++)
        want[p] = set.slot[k][p];
    ui.at = k;
    ui.edited = 0;
    note("SOUND ", k + 1);
}

static void back(void)                   /* to what it was before a sound was brought back; again: forth */
{
    int p, at = ui.at, ed = ui.edited;
    if (!ui.was_ok) {
        note("NOTHING TO GO BACK TO", 0);
        return;
    }
    for (p = 0; p < NP; p++) {
        int16_t v = want[p];
        want[p] = ui.was[p];
        ui.was[p] = v;
    }
    ui.at = ui.was_at;
    ui.edited = ui.was_edited;
    ui.was_at = at;
    ui.was_edited = (uint8_t)ed;
    note(ui.edited ? "BACK TO YOURS" : "BACK TO SOUND ", ui.edited ? 0 : ui.at + 1);
}

static void keep(int k)
{
    int p;
    if (set_foreign) {
        note("NOT SAVED: NEWER SOUNDS", 0);   /* (saving would wipe them) */
        return;
    }
    if (set.used >> k & 1u && ui.sure != k) {
        ui.sure = k;
        ui.redraw = 1;
        app_say("AGAIN TO REPLACE IT", "");
        return;
    }
    for (p = 0; p < NP; p++)
        set.slot[k][p] = want[p];
    set.used |= (uint16_t)(1u << k);
    set.at = (int16_t)k;
    ui.at = k;
    ui.edited = 0;
    ui.scr = SCR_PAGE;
    note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "SAVED ON KEY " : "NOT SAVED: KEY ", k + 1);
}

static int changed(void)
{
    int p, n = 0;
    for (p = 0; p < NP; p++)
        n += want[p] != SK_PAR[p].def;
    return n;
}
#define LIST 9                           /* lines of it on a screen */

static int lists(void) { return (changed() + LIST - 1) / LIST; }

static void button(int b)
{
    int k, n;
    for (k = 0; k < NSECT; k++)
        if (SECT_BTN[k] == b) {
            (void)page_at(ui.home, k, 0, &n);
            go(ui.home, k, n && ui.scr == SCR_PAGE && ui.voice != V_ALL && ui.sect == k ? (ui.page + 1) % n : 0);
        }
    if (b == B_SEL)
        go(ui.voice == V_ALL ? ui.home : (ui.voice + 1) % NVOICE, ui.voice == V_ALL ? S_HOME : ui.sect, 0);
    else if (b == B_EDIT) {
        want_solo = want_solo ? 0 : ui.home + 1;
        app_say(want_solo ? "ALONE" : "ALL", "");
    } else if (b == B_GLO) {             /* the tempo, then what is changed, a list at a time, then the tempo */
        if (ui.voice != V_ALL || ui.scr == SCR_SAVE)
            go(V_ALL, S_HOME, 0);
        else {
            ui.list = ui.scr == SCR_CHANGED ? ui.list + 1 : 0;
            ui.scr = ui.scr == SCR_CHANGED && ui.list >= lists() ? SCR_PAGE : SCR_CHANGED;
            app_say(ui.scr == SCR_CHANGED ? "WHAT IS CHANGED" : "ALL", "");
        }
    } else if (b == B_SAVE) {
        ui.scr = ui.scr == SCR_SAVE ? SCR_PAGE : SCR_SAVE;
        ui.sure = -1;
        app_say(ui.scr == SCR_SAVE ? "SAVE: PRESS A WHITE KEY" : "NOT SAVED", "");
    }
    else {
        for (k = 0; k < NSECT && SECT_BTN[k] != b; k++)
            ;
        if (k == NSECT) {
            note("NOTHING ON THIS BUTTON", 0);
            return;
        }
    }
    ui.turned = -1;
    ui.redraw = 1;
}

/* e clicks as steps. A slow hand (under 35 clicks a second) gets one for one. A fast one gets more, up to where some 36 clicks are
 * the value's whole range; a value with few places never hurries. The speed is clicks over time, not the size of e: the
 * same spin comes as many single clicks or as a few big ones, by how often this is called. (From lf1m's session of 2026-12-22,
 * where KICK START took 346 clicks: a deliberate turn is 10 to 30 a second, a swipe across the knob 47 in 0.2 to 0.5 s.) */
static int32_t quick(int p, int32_t e)
{
    uint32_t now = plat_ms(), dt = now - ui.spun_at;
    int32_t v, all = 0, n;
    float most, x;
    if (ui.spun != p || dt > 120u || (float)e * ui.speed < 0.0f) {   /* another value, a rest, a turn back: from slow */
        ui.speed = ui.owed = 0.0f;
    } else
        ui.speed += 0.5f * ((float)e * 1000.0f / (float)(dt < 8u ? 8u : dt) - ui.speed);
    ui.spun = p;
    ui.spun_at = now;
    for (v = SK_PAR[p].lo; v < SK_PAR[p].hi && all < 1000; all++)
        v = gn_step(p, v, 1);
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
    int at = page_at(ui.voice, ui.sect, ui.page, 0), p, v;
    char t[48];
    if (at < 0 || !PAGE[at].k[k].label) {
        note("NO DIAL ON THIS KNOB", 0);
        return;
    }
    p = PAGE[at].k[k].p;
    if (p == ui.spun && plat_ms() - ui.spun_at > 150u)
        ui.mid = 0;
    v = gn_step(p, want[p], quick(p, e));
    if (p == ui.mid && !want[p])
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (SK_PAR[p].lo < 0 && ((v < 0 && want[p] > 0) || (v > 0 && want[p] < 0)))
        v = 0, ui.mid = p;               /* a spin stops in the middle, until the hand rests */
    ui.scr = SCR_PAGE;
    ui.turned = p;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (v == want[p])
        return;
    want[p] = (int16_t)v;
    ui.edited = 1;
    t[0] = 0;
    put_name(t, p, 1);
    {
        char u[24];
        put_value(u, p, v, 0);
        app_say(t, u);
    }
}

static void input(void)
{
    static const uint8_t WHITE[NSLOT] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, lit = 0, klit = 0;
    int32_t e;
    int k;
    ui.btn = btn;
    ui.keys = keys;
    if (plat_enc(EN_ALGO) | plat_enc(EN_PRESET))
        note("NOTHING ON THIS KNOB", 0);
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    if ((e = plat_enc(EN_SELECT)) != 0)
        pick(e);
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(k, e);
    for (k = 0; k < NSLOT; k++)
        if (down >> WHITE[k] & 1u) {
            if (ui.scr == SCR_SAVE)
                keep(k);
            else
                recall(k);
        }
    if (down >> BLACK[0] & 1u && ui.scr != SCR_SAVE)
        back();
    for (k = 1; k < 11; k++)
        if (down >> BLACK[k] & 1u)
            note("NOTHING ON THIS KEY", 0);
    if (shown_step >= 0 && shown_step % 4 == 0)
        lit |= 1u << B_PLAY;             /* on the beat */
    lit |= 1u << (ui.scr == SCR_SAVE ? B_SAVE : ui.voice == V_ALL ? B_GLO : SECT_BTN[ui.sect]);
    if (want_solo)
        lit |= 1u << B_EDIT;
    for (k = 0; k < NSLOT; k++)
        if (ui.scr == SCR_SAVE ? set.used >> k & 1u : k == ui.at)
            klit |= 1u << WHITE[k];
    plat_glow(1);
    plat_leds(lit, klit);
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ screen --- */
/* s in lines no wider than w, from y; where the next line would go */
static int32_t wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, int32_t h, const char *s, uint16_t c)
{
    char t[64];
    while (*s) {
        int n = 0, cut = 0;
        while (s[n] && n < 62) {
            t[n] = s[n];
            t[++n] = 0;
            if (s[n] == ' ' || !s[n]) {
                if (text_w(f, t) > w)
                    break;
                cut = n;
            }
        }
        cut = cut ? cut : n;             /* (a word wider than the line goes over it) */
        t[cut] = 0;
        cv_text(x, y, f, t, c);
        y += h;
        s += cut;
        while (*s == ' ')
            s++;
    }
    return y;
}

/* the kick is read when it lands, once a beat: a swing can come round to the same place every time, or push only against the end of a
 * dial. 1: movement m gives every kick the same */
static int frozen(int m)
{
    const gn_move *v = &GN_MOVE[m];
    int p = aim(m), every = want[v->every], h, by = every > 64 ? every / 64 : 1;
    float first = 0.0f, x;
    if (!gn_per_hit(p))
        return 0;
    for (h = 0; h < 64; h++) {
        x = gn_moved(p, (float)want[p], (float)want[v->depth] / (float)SK_PAR[v->depth].hi *
                     gn_shape(want[v->shape], (uint32_t)(4 * h * by), (uint32_t)every, 0.0f, (uint32_t)m));
        if (!h)
            first = x;
        else if (x - first > 0.4f || first - x > 0.4f)
            return 0;
    }
    return 1;
}

/* whether turning p can be heard as things stand: 0 yes, 1 no, 2 hardly, 3 it moves nothing (frozen); q: the value in its way */
static int quiet(int p, int *q)
{
    int notes = p >= M_ATTACK && p <= M_DRIVE && p != M_LEVEL, edge = p >= M_CEIL && p <= M_DETUNE;
    int opening = p == GN_LINK || (p >= L_DEPTH && p <= L_SWAY), drone = want[M_BED] > 0;
    int rum = (p > R_LEVEL && p <= R_LATE) || (p >= R_ROLL && p <= R_SHAPE), pitch = p == M_TUNE;
    int m = move_of(p), on = m >= 0 ? GN_MOVE[m].voice : -1;
    rum |= on == V_RUMBLE;
    pitch |= on == V_MURK;
    if (SK_PAR[p].need && want[*q = SK_PAR[p].need - 1] == SK_PAR[p].need_not)
        return 1;
    if (m >= 0 && want[GN_MOVE[m].depth] && frozen(m))
        return 3;
    if (((p >= K_START && p <= K_CLATE) || on == V_KICK || p == GN_RUMBLE || p == R_LEVEL || rum) && p != K_LEVEL &&
        want[*q = K_LEVEL] == 0)         /* (the rumble is the kick: none of one, none of the other) */
        return 1;
    if ((p == GN_RUMBLE || rum) && want[*q = R_LEVEL] == 0)
        return 1;
    if ((notes || edge) && want[*q = M_LEVEL] == 0)
        return 1;
    if ((p == GN_MURK || p == M_DUCK || pitch || opening) && want[*q = M_LEVEL] == 0 && !drone)
        return 1;
    if (opening && want[*q = M_OPENS] == 0 && !(drone && want[M_BOPENS] > 0))
        return 1;
    if (((p >= M_ATTACK && p <= M_TUNE) || pitch || opening) && want[*q = GN_MURK] <= FAINT)
        return 2;
    if ((p == R_LEVEL || rum) && want[*q = GN_RUMBLE] <= FAINT)
        return 2;
    return 0;
}

/* the layout: a head, the beat (or a list over it), the line, the dials */
#define Y_BEAT 22
#define H_LANE 37
#define Y_LINE (Y_BEAT + 3 * H_LANE)
#define Y_DIAL 180

static void draw_head(void)
{
    char t[32], *b;
    int n = 0, at = ui.page;
    cv_begin(240, Y_BEAT, C_BLACK);
    if (ui.scr == SCR_SAVE)
        b = put_s(t, "SAVE");
    else if (ui.scr == SCR_CHANGED) {
        b = put_s(t, "CHANGED");
        n = lists();
        at = ui.list;
    } else {
        b = put_s(put_s(t, VOICE[ui.voice]), SECT[ui.sect]);
        (void)page_at(ui.voice, ui.sect, 0, &n);
    }
    if (n > 1)                           /* "MURK FX 1/3" */
        put_n(put_s(put_n(put_s(b, " "), at + 1, 0), "/"), n, 0);
    cv_text(V_X0, 3, &FONT_B, t, C_WHITE);
    if (ui.note[0])
        put_s(t, ui.note);
    else if (want_solo)
        put_s(put_s(t, VOICE[want_solo - 1]), " ALONE");
    else {
        b = put_n(put_s(t, "SOUND "), ui.at + 1, 0);
        if (ui.edited)
            put_s(b, " +");              /* turned since */
    }
    cv_text(230 - text_w(&FONT_XS, t), 4, &FONT_XS, t, ui.note[0] || want_solo ? C_WHITE : C_GRAY);
    cv_blit(0, 0);
}

#define C_OPEN RGB(255, 170, 60)         /* the kick's hand on the murk: the one warm thing on the screen */

/* one beat, as it sounded: what is left of the playhead is this one, what is right of it the one before */
static void draw_beat(void)
{
    static const uint8_t OF[NVOICE] = { SC_KICK, SC_RUMBLE, SC_MURK };
    uint32_t i, now = core.sc_at;        /* (bytes the interrupt writes: one of them a beat late is no harm) */
    int v, last = -1;
    int32_t y;
    cv_begin(240, 3 * H_LANE, C_BLACK);
    for (v = 0; v < NVOICE; v++) {
        int32_t base = (v + 1) * H_LANE - 2, h = H_LANE - 5;
        int in = ui.voice == v || ui.voice == V_ALL, off = want_solo && want_solo != v + 1;
        uint16_t body = off ? C_LINE : in ? C_AMB : C_DIM, edge = off ? C_DIM : in ? C_WHITE : C_GRAY;
        int32_t was = 0;
        for (i = 0; i < GN_BINS - 2u; i++) {
            uint32_t bin = (i + GN_BINS - V_PRE) % GN_BINS;
            int32_t a = core.sc[OF[v]][bin] * h / 255, x = V_X0 + 2 * (int32_t)i;
            cv_rect(x, base - a, 2, a, body);
            if (i)                       /* the outline: also over a sheer side */
                cv_line(x, base - was, x, base - a, edge);
            cv_rect(x, base - a, 2, 1, edge);
            was = a;
            if (v == V_KICK) {           /* the click over the body */
                int32_t c = core.sc[SC_CLICK][bin] * h / 255;
                if (c > 0)
                    cv_rect(x, base - c, 2, c, off ? C_DIM : C_HI);
            }
        }
        cv_rect(V_X0, base, 220, 1, in ? C_GRAY : C_LINE);
    }
    for (i = 0; i < GN_BINS - 2u; i++) {   /* how open the murk is, over it */
        uint32_t bin = (i + GN_BINS - V_PRE) % GN_BINS;
        int32_t a = 3 * H_LANE - 2 - core.sc[SC_OPEN][bin] * (H_LANE - 5) / 255, x = V_X0 + 2 * (int32_t)i;
        if (last >= 0)
            cv_line(x - 2, last, x, a, C_OPEN);
        last = a;
    }
    for (y = 0; y < 3 * H_LANE; y += 4)  /* the kick lands, through all three */
        cv_rect(V_X0 + 2 * V_PRE, y, 1, 2, C_OPEN);
    i = (now + V_PRE) % GN_BINS;
    if (i < GN_BINS - 2u)
        cv_rect(V_X0 + 2 * (int32_t)i, 0, 1, 3 * H_LANE, C_GRAY);
    for (v = 0; v < NVOICE; v++) {       /* names at the right, clear of the kick */
        int in = ui.voice == v;
        cv_rect(227 - text_w(&FONT_XS, VOICE[v]), v * H_LANE, 6 + text_w(&FONT_XS, VOICE[v]), 13, C_BLACK);   /* a loud sound passes behind its name */
        cv_text(230 - text_w(&FONT_XS, VOICE[v]), v * H_LANE + 1, &FONT_XS, VOICE[v], in ? C_WHITE : C_GRAY);
    }
    cv_blit(0, Y_BEAT);
    ui.bin = now;
    ui.drawn_at = plat_ms();
}

/* what a movement does, in words */
static const char *moves(char *t, int m)
{
    const gn_move *v = &GN_MOVE[m];
    char *b;
    if (!want[v->depth])
        return "NOTHING MOVES YET. TURN DEPTH UP";
    b = put_s(put_target(put_s(put_s(t, VOICE[v->voice]), " "), aim(m)), " MOVES, ");
    put_value(put_s(b, "EVERY "), v->every, want[v->every], 1);
    return t;
}

/* over the dials: the value in hand and what it does; with nothing in hand, how this sound hangs on the others */
static void draw_line(void)
{
    char t[64], *b;
    int q = -1, how;
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, C_BLACK);
    if (ui.scr == SCR_SAVE) {
        if (ui.sure >= 0)
            put_s(put_n(put_s(t, "KEY "), ui.sure + 1, 0), " HAS A SOUND. AGAIN REPLACES IT");
        else
            put_s(t, "PRESS A WHITE KEY TO KEEP IT THERE");
        wrap(V_X0, 6, 220, &FONT_B, 18, t, C_WHITE);
    } else if (ui.turned >= 0) {
        b = put_s(put_name(t, ui.turned, 1), "  ");
        put_value(b, ui.turned, want[ui.turned], 0);
        cv_text(V_X0, 2, &FONT_B, t, C_WHITE);
        how = quiet(ui.turned, &q);
        if (how == 3)
            put_s(t, "EVERY KICK GETS THE SAME. TRY 3 BEATS");
        else if (how) {
            b = put_name(put_s(t, how == 1 ? "SILENT NOW: " : "HARD TO HEAR: "), q, 1);
            put_n(put_s(b, " IS AT "), want[q], 0);
        }
        wrap(V_X0, 18, 222, &FONT_XS, 14, how ? t : SK_PAR[ui.turned].say, how ? C_OPEN : C_HI);
    } else {
        s = ui.voice == V_ALL ? "ONE CLOCK FOR ALL THREE"
          : (q = page_at(ui.voice, ui.sect, ui.page, 0)) >= 0 && (how = move_of(PAGE[q].k[0].p)) >= 0 ? moves(t, how)
          : ui.voice == V_KICK ? "THE KICK DRIVES THE OTHER TWO"
          : ui.voice == V_RUMBLE ? (want[R_SWEEP] ? "THE KICK IN A DARK ROOM, ITS TONE MOVING" : "THE RUMBLE IS THE KICK IN A DARK ROOM")
          : want[GN_LINK] >= 67 ? "EACH KICK OPENS THE MURK"
          : want[GN_LINK] <= 33 ? "THE MURK SWAYS BY ITSELF" : "THE MURK SWAYS, AND THE KICK OPENS IT";
        cv_text(V_X0, 4, &FONT_XS, s, ui.voice == V_MURK && want[GN_LINK] > 33 ? C_OPEN : C_HI);   /* the line that shows it */
        cv_text(V_X0, 24, &FONT_T, ui.voice == V_ALL ? "GLO AGAIN: WHAT IS CHANGED"
                : ui.sect == S_LFO && page_at(ui.voice, S_LFO, 1, 0) >= 0 ? "LFO AGAIN: MORE THAT MOVES IT" : "SELECT: SOUND    ENV  LFO  FX: MORE OF IT", C_GRAY);
    }
    cv_blit(0, Y_LINE);
}

/* how far the movements can push p to each side of its dial, parts of the dial; 0: nothing moves it */
static int pushed(int p, float *down, float *up)
{
    int m, any = 0;
    *down = *up = 0.0f;
    for (m = 0; m < GN_MOVES; m++) {
        const gn_move *v = &GN_MOVE[m];
        float d;
        int sh = want[v->shape];
        if (!want[v->depth] || aim(m) != p)
            continue;
        d = (float)want[v->depth] / (float)SK_PAR[v->depth].hi;
        if (p == R_TONE && m == 2)       /* semitones, not a part of the dial: 36 of them are most of it */
            d *= 0.85f;
        any = 1;
        if (sh == SH_RISE || sh == SH_FALL) {
            *(d > 0.0f ? up : down) += d;
        } else {
            *up += d < 0.0f ? -d : d;
            *down -= d < 0.0f ? -d : d;
        }
    }
    return any;
}

/* where p is now, 0..135: what sounds, not where the dial stands */
static int live_at(int p)
{
    float v = core.val[p];               /* (written by the interrupt; a word) */
    if (p == R_TONE && want[R_SWEEP] && !want[R_AT])
        v = core.tone_now;
    if (p == M_TUNE && want[M_BEND] && !want[M_AT])
        v += core.bend_now;
    return (int)(135.0f * gn_place(p, v) + 0.5f);
}

/* a dot on a dial of radius r half pixels, at i of 0..135 */
static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

static void draw_dial(int32_t cx, int32_t cy, int p, int hot)
{
    const sk_par *q = &SK_PAR[p];
    int32_t i, n = 0, all = 0, v, at;
    for (v = q->lo, i = 0; v < q->hi && i < 1000; i++) {   /* as many detents as the hand would turn */
        n += v < want[p];
        v = gn_step(p, v, 1);
        all++;
    }
    at = 135 * n / all;
    for (i = 0; i <= 135; i++) {         /* 270 degrees from the lower left, 2 a step */
        uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;   /* a degree of a 32-bit turn, from the top */
        float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
        int32_t r;
        for (r = 20; r <= 26; r++)       /* half pixels: no holes */
            cv_pset(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64,
                    i <= at ? (hot ? C_WHITE : C_HI) : C_LINE);
        if (i == at)
            for (r = 6; r <= 21; r++)
                cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64, 2, 2, C_WHITE);
    }
    {
        float down, up;
        if (pushed(p, &down, &up)) {     /* the amber ring: how far it is pushed; the amber dot: where it is now */
            int32_t a = at + (int32_t)(135.0f * down), b = at + (int32_t)(135.0f * up);
            for (i = a < 0 ? 0 : a; i <= (b > 135 ? 135 : b); i++)
                dial_dot(cx, cy, i, 31, 1, C_OPEN);
            dial_dot(cx, cy, live_at(p), 25, 5, C_OPEN);
        }
    }
}

static void draw_dials(void)
{
    int k, at = page_at(ui.voice, ui.sect, ui.page, 0);
    char t[24];
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    for (k = 0; k < 4 && at >= 0; k++) {
        const char *l = PAGE[at].k[k].label;
        int p = PAGE[at].k[k].p, hot = ui.turned == p && l;
        int32_t cx = 30 + 60 * k;
        if (!l)
            continue;
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, hot ? C_WHITE : C_GRAY);
        draw_dial(cx, 28, p, hot);
        put_value(t, p, want[p], 0);
        cv_text(cx - text_w(&FONT_XS, t) / 2, 44, &FONT_XS, t, want[p] == SK_PAR[p].def ? C_HI : C_WHITE);   /* white: moved */
    }
    cv_blit(0, Y_DIAL);
}

/* the dials again, when something on them has moved */
static void draw_moving(void)
{
    int k, sum = 0, at = page_at(ui.voice, ui.sect, ui.page, 0);
    float a, b;
    for (k = 0; k < 4 && at >= 0; k++)
        if (PAGE[at].k[k].label && pushed(PAGE[at].k[k].p, &a, &b))
            sum = sum * 137 + live_at(PAGE[at].k[k].p) + 1;
    if (sum != ui.live) {
        ui.live = sum;
        draw_dials();
    }
}

static void draw_changed(void)
{
    int p, n = 0;
    char t[32];
    cv_begin(240, 9 * 16, C_BLACK);
    for (p = 0; p < NP; p++) {
        if (want[p] == SK_PAR[p].def)
            continue;
        if (n / LIST == ui.list) {
            int32_t y = 16 * (n % LIST);
            put_name(t, p, 1);
            cv_text(V_X0, y, &FONT_XS, t, C_GRAY);
            put_value(t, p, want[p], 0);
            cv_text(230 - text_w(&FONT_XS, t), y, &FONT_XS, t, C_WHITE);
        }
        n++;
    }
    if (!n)
        wrap(V_X0, 20, 220, &FONT_B, 20, "NOTHING. EVERY VALUE IS WHERE IT STARTED.", C_HI);
    cv_blit(0, Y_BEAT);
}

static void draw_save(void)
{
    int k;
    char t[8];
    cv_begin(240, 3 * H_LANE, C_BLACK);
    for (k = 0; k < NSLOT; k++) {
        int32_t x = V_X0 + 28 * (k % 8), y = 24 + 30 * (k / 8);
        int full = (int)(set.used >> k & 1u);
        cv_rect(x, y, 24, 26, k == ui.sure ? C_WHITE : full ? C_AMB : C_LINE);
        put_n(t, k + 1, 0);
        cv_text(x + (24 - text_w(&FONT_XS, t)) / 2, y + 6, &FONT_XS, t, full || k == ui.sure ? C_BLACK : C_GRAY);
    }
    cv_blit(0, Y_BEAT);
}

static void draw(void)
{
    draw_head();
    if (ui.scr == SCR_CHANGED) {
        cv_begin(240, Y_DIAL - Y_BEAT - 9 * 16, C_BLACK);   /* the list ends short of the dials */
        cv_blit(0, Y_BEAT + 9 * 16);
        draw_changed();
    } else {
        if (ui.scr == SCR_SAVE)
            draw_save();
        else
            draw_beat();
        draw_line();
    }
    draw_dials();
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.turned = ui.sure = ui.spun = -1;
    ui.at = set.at;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    input();
    ann_tick(now);
    if (ui.turned >= 0 && now - ui.turned_at > 1600u) {   /* let go: the page again */
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && now - ui.note_at > 2000u) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    } else if (ui.scr == SCR_PAGE && core.sc_at != ui.bin && now - ui.drawn_at >= 33u) {
        draw_beat();                     /* it moves: some 30 times a second */
        draw_moving();
    }
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name (tempo, kick.start) as the audio side has it; sound, clips, bad, step as every
 * sketch; solo; at (the sound we are on, 1..16); edited; changed (how many values are not at their default); quiet (0 what is turned
 * can be heard, 1 not, 2 hardly); reach (how many values have a dial) */
int app_expect(const char *what, int *got)
{
    int p;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
            return 1;
        }
    if (!strncmp(what, "now.", 4))       /* a value as it sounds, moved or not */
        for (p = 0; p < NP; p++)
            if (!strcmp(what + 4, SK_PAR[p].name)) {
                *got = (int)(core.val[p] + 0.5f);
                return 1;
            }
    if (!strcmp(what, "step"))
        *got = shown_step;
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "solo"))
        *got = applied_solo;
    else if (!strcmp(what, "at"))
        *got = ui.at + 1;
    else if (!strcmp(what, "edited"))
        *got = ui.edited;
    else if (!strcmp(what, "changed"))
        *got = changed();
    else if (!strcmp(what, "reach")) {   /* how many of the values have a dial somewhere */
        int i, k, n = 0;
        for (p = 0; p < NP; p++) {
            int has = 0;
            for (i = 0; i < NPAGE; i++)
                for (k = 0; k < 4; k++)
                    has |= PAGE[i].k[k].label && PAGE[i].k[k].p == p;
            n += has;
        }
        *got = n;
    } else if (!strcmp(what, "quiet"))
        *got = ui.turned >= 0 ? quiet(ui.turned, &p) : 0;
    else
        return 0;
    return 1;
}
#endif
